/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The icons in the resources of Postan.
 */


#include "Icons.h"

#include <Application.h>
#include <Autolock.h>
#include <Bitmap.h>
#include <Locker.h>
#include <Resources.h>
#include <View.h>

#include <R5Icons.h>

#include <map>
#include <memory>
#include <vector>


static BLocker sLock("icons");
static std::map<int32, std::unique_ptr<BBitmap>> sIcons;
static std::vector<std::unique_ptr<BBitmap>> sOld;


static BBitmap*
fade(const BBitmap* source)
{
	BBitmap* const result = new BBitmap(source->Bounds(), B_RGBA32, true);
	BView* const view = new BView(source->Bounds(), NULL, B_FOLLOW_NONE,
		B_WILL_DRAW);
	result->AddChild(view);
	if (result->Lock()) {
		view->SetDrawingMode(B_OP_COPY);
		view->DrawBitmap(source, B_ORIGIN);
		view->Sync();
		result->Unlock();
	}
	uint8* const bits = static_cast<uint8*>(result->Bits());
	for (int32 i = 3; i < (int32)result->BitsLength(); i += 4)
		bits[i] = bits[i] * 45 / 100;
	return result;
}


const BBitmap*
icon(icon_id id, float side, bool faded)
{
	if (id == ICON_NONE)
		return NULL;
	BAutolock locker(sLock);
	const int32 key = (int32)id << 16 | (int32)side << 1 | (faded ? 1 : 0);
	const std::map<int32, std::unique_ptr<BBitmap>>::const_iterator found
		= sIcons.find(key);
	if (found != sIcons.end())
		return found->second.get();
	BBitmap* bitmap = NULL;
	if (faded) {
		const BBitmap* const full = icon(id, side);
		if (full != NULL)
			bitmap = fade(full);
	} else {
		size_t size;
		const void* const data = BApplication::AppResources()->LoadResource(
			'VICN', id, &size);
		if (data != NULL) {
			bitmap = r5_vector_icon_bitmap(static_cast<const uint8*>(data),
				size, side);
		}
	}
	sIcons[key].reset(bitmap);
	return bitmap;
}


void
forget_icons()
{
	BAutolock locker(sLock);
	for (std::map<int32, std::unique_ptr<BBitmap>>::iterator i
			= sIcons.begin(); i != sIcons.end(); ++i) {
		sOld.push_back(std::move(i->second));
	}
	sIcons.clear();
}


void
free_icons()
{
	BAutolock locker(sLock);
	sIcons.clear();
	sOld.clear();
}
