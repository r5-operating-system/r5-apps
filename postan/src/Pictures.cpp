/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Loads and keeps pictures.
 */


#include "Pictures.h"

#include <Autolock.h>
#include <DataIO.h>
#include <Locker.h>
#include <OS.h>
#include <TranslationUtils.h>
#include <View.h>

#include <R5UI.h>

#include <math.h>

#include <map>

#include "Net.h"


static const uint32 kLongestSide = 8192;
static const uint64 kMostPixels = 16 * 1000 * 1000;
static const size_t kRoom = 64 * 1024 * 1024;
static const size_t kMostEntries = 2000;
static const bigtime_t kTryAgain = 5 * 60 * 1000000LL;


namespace {


struct Entry {
	PictureRef	picture;
	bool		loading = false;
	bigtime_t	used = 0;
	bigtime_t	failed = 0;
	size_t		size = 0;
};


}	// namespace


// One store for all windows, so that a picture is loaded once.
static BLocker sLock("pictures");
static std::map<BString, Entry> sEntries;
static size_t sSize = 0;


static void
make_room()
{
	while (sSize > kRoom || sEntries.size() > kMostEntries) {
		std::map<BString, Entry>::iterator oldest = sEntries.end();
		std::map<BString, Entry>::iterator i = sEntries.begin();
		for (; i != sEntries.end(); ++i) {
			if (!i->second.loading && (oldest == sEntries.end()
					|| i->second.used < oldest->second.used)) {
				oldest = i;
			}
		}
		if (oldest == sEntries.end())
			break;
		sSize -= oldest->second.size;
		sEntries.erase(oldest);
	}
}


BBitmap*
decode_picture(const void* data, size_t size, float width, float height)
{
	uint32 pictureWidth;
	uint32 pictureHeight;
	if (!read_picture_size(static_cast<const uint8*>(data), size,
			&pictureWidth, &pictureHeight)
		|| pictureWidth > kLongestSide || pictureHeight > kLongestSide
		|| (uint64)pictureWidth * pictureHeight > kMostPixels) {
		return NULL;
	}
	BMemoryIO input(data, size);
	BBitmap* const picture = BTranslationUtils::GetBitmap(&input);
	if (picture == NULL || !picture->IsValid()) {
		delete picture;
		return NULL;
	}
	const BRect bounds = picture->Bounds();
	const float scale = fmaxf(width / (bounds.Width() + 1),
		height / (bounds.Height() + 1));
	if (scale >= 1)
		return picture;
	// by halves first: scaled down in one step a picture gets rough
	BRect frame(0, 0, ceilf((bounds.Width() + 1) * scale) - 1,
		ceilf((bounds.Height() + 1) * scale) - 1);
	BBitmap* result = picture;
	while (true) {
		const BRect now = result->Bounds();
		BRect next(0, 0, floorf((now.Width() + 1) / 2) - 1,
			floorf((now.Height() + 1) / 2) - 1);
		const bool last = next.Width() <= frame.Width()
			|| next.Height() <= frame.Height();
		if (last)
			next = frame;
		BBitmap* const smaller = new BBitmap(next, B_RGBA32, true);
		BView* const view = new BView(next, NULL, B_FOLLOW_NONE, B_WILL_DRAW);
		smaller->AddChild(view);
		if (!smaller->IsValid() || !smaller->Lock()) {
			delete smaller;
			delete result;
			return NULL;
		}
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(0, 0, 0, 0);
		view->FillRect(next);
		// not B_OP_COPY: with this filter it leaves the picture with alpha 0
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		view->DrawBitmap(result, now, next, B_FILTER_BITMAP_BILINEAR);
		view->Sync();
		smaller->Unlock();
		delete result;
		result = smaller;
		if (last)
			return result;
	}
}


void
free_pictures()
{
	BAutolock locker(sLock);
	sEntries.clear();
	sSize = 0;
}


Pictures::Pictures(BHandler* window, const std::function<void()>& changed)
	:
	fChanged(changed),
	fCourier(window)
{
}


PictureRef
Pictures::Person(const BString& address, const BString& server, float side)
{
	return _Get(address, server, side, side, true, NULL);
}


PictureRef
Pictures::Preview(const BString& address, const BString& server, float width,
	float height, picture_state* _state)
{
	// a few sizes only, so that a window that is resized does not load anew
	return _Get(address, server, ceilf(width / 256) * 256,
		ceilf(height / 256) * 256, false, _state);
}


PictureRef
Pictures::_Get(const BString& address, const BString& server, float width,
	float height, bool round, picture_state* _state)
{
	picture_state state = PICTURE_MISSING;
	if (_state == NULL)
		_state = &state;
	*_state = PICTURE_MISSING;
	if (address.IsEmpty())
		return NULL;
	BString key(address);
	key << ' ' << (int32)width << ' ' << (int32)height << (round ? 'r' : 'p');
	BAutolock locker(sLock);
	Entry& entry = sEntries[key];
	entry.used = system_time();
	if (entry.picture != NULL) {
		*_state = PICTURE_READY;
		return entry.picture;
	}
	if (entry.failed != 0 && entry.used - entry.failed < kTryAgain)
		return NULL;
	*_state = PICTURE_LOADING;
	if (entry.loading)
		return NULL;
	entry.loading = true;
	const std::function<void()> changed(fChanged);
	// Work that is thrown away because its window closed leaves the entry to
	// the next one that asks.
	const std::shared_ptr<void> guard(NULL, [key](void*) {
		BAutolock locker(sLock);
		const std::map<BString, Entry>::iterator found = sEntries.find(key);
		if (found != sEntries.end())
			found->second.loading = false;
	});
	fCourier.Do([=](int32* cancelled) -> Finish {
		(void)guard;
		BMallocIO data;
		status_t status = load_picture_data(address, server, cancelled,
			&data);
		PictureRef picture;
		if (status == B_OK) {
			picture.reset(decode_picture(data.Buffer(), data.BufferLength(),
				width, height));
			if (picture != NULL && round) {
				picture.reset(r5_account_picture_round(picture.get(),
					width));
			}
		}
		BAutolock locker(sLock);
		Entry& entry = sEntries[key];
		entry.loading = false;
		entry.picture = picture;
		entry.failed = picture == NULL && status != B_CANCELED
			? system_time() : 0;
		entry.size = picture != NULL ? picture->BitsLength() : 0;
		sSize += entry.size;
		make_room();
		return changed;
	});
	return NULL;
}
