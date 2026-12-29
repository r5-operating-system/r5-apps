/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures, small and large.
 */


#include "Shelf.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <atomic>

#include "People.h"
#include "World.h"


static const size_t kMostBytes = 160 << 20;
	// of the large pictures
static const int kLongAgo = 90;
// Of a portrait: how much of the height of a sheet it shows, and which part
// of it is above the head
static const float kPortrait = 0.25f;
static const float kOverHead = 0.12f;
	// images


PictureReader::~PictureReader()
{
}


bool
is_seasonal(RoomKind kind)
{
	return kind == kRoofGarden || kind == kTramStop;
}


std::string
picture_name(RoomKind kind, int look, bool fine)
{
	return std::string(room_type(kind).picture) + (fine ? "-fine-" : "-")
		+ std::to_string(look);
}


std::string
pet_picture(int look)
{
	return look < kDogLooks ? "dog-" + std::to_string(look)
		: "cat-" + std::to_string(look - kDogLooks);
}


std::vector<std::pair<std::string, bool>>
Shelf::Names()
{
	std::vector<std::pair<std::string, bool>> names;
	const auto add = [&names](const std::string& name, bool cut) {
		names.emplace_back(name, cut);
	};
	// Those that art/rooms.py makes once, for day and evening
	static const char* const kOneTime[] = { "housekeeping", "recycling",
		"parking", "ramp", "metro", "cinema", "stairs",
		"passage", "museum", "aquarium", "spa", "archive", "wine-cellar",
		"storage", "machine-room", "station-hall", "theater", "disco",
		"library", "art-gallery", "conference", "shared-office",
		"lobby-art", "old-station", "vault", "bath", "cave" };
	static const struct {
		const char*	name;
		int			looks;
		bool		cut;
		bool		evening;
	} kOthers[] = {
		{ "empty", 1, false, true },
		{ "shaft", 3, false, false },
		{ "cabin", 3, true, false },
		{ "car", 4, true, false },
		{ "train", 1, true, false },
		{ "helicopter", 3, true, false },
		{ "tram", 1, true, false },
		{ "street", 4, true, true },
		{ "soil", 1, false, false },
		{ "skyline", 2, true, true },
		{ "sleigh", 1, true, false },
		{ "skyline-sea", 2, true, true },
		{ "skyline-alps", 3, true, true },
		{ "street-sea", 3, true, true },
		{ "street-alps", 2, true, true },
		{ "skyline-isle", 2, true, true },
		{ "street-isle", 2, true, true },
		{ "skyline-desert", 2, true, true },
		{ "street-desert", 2, true, true },
		{ "feast", 4, true, true },
		{ "blades", 6, true, false },
		{ "site", 2, false, false },
		{ "scaffold", 1, true, false },
		{ "crane-mast", 1, true, false },
		{ "crane-jib", 1, true, false },
		{ "crane-back", 1, true, false },
		{ "crane-head", 1, true, false },
		{ "crane-load", 3, true, false },
		{ "cradle", 1, true, false }
	};
	for (int kind = 0; kind < kRoomKinds; kind++) {
		if (kind == kPlatform || kind == kTrack)
			continue;	// the picture of the station
		const RoomType& type = room_type((RoomKind)kind);
		bool evening = true;
		for (const char* const name : kOneTime)
			evening = evening && strcmp(name, type.picture) != 0;
		const bool cut = is_roof((RoomKind)kind)
			|| kind == kBridge || kind == kTramStop || kind == kLobbyArt;
		const int fine = can_be_fine((RoomKind)kind)
			? looks_of((RoomKind)kind, true) : 0;
		for (int i = 0; i < type.looks + fine; i++) {
			const std::string name = i < type.looks
				? picture_name((RoomKind)kind, i)
				: picture_name((RoomKind)kind, i - type.looks, true);
			std::vector<std::string> states;
			if (is_seasonal((RoomKind)kind))
				states = { "-0", "-1", "-2", "-3" };
			else if (is_hotel((RoomKind)kind))
				states = { "", "-messy" };
			else
				states = { "" };
			for (const std::string& state : states) {
				add(name + state + "-day", cut);
				if (evening)
					add(name + state + "-evening", cut);
			}
		}
	}
	for (const auto& other : kOthers) {
		for (int look = 0; look < other.looks; look++) {
			const std::string name = std::string(other.name) + "-"
				+ std::to_string(look);
			add(name + "-day", other.cut);
			if (other.evening)
				add(name + "-evening", other.cut);
		}
	}
	add("title-0-evening", true);
	for (int look = 0; look < kLooks; look++) {
		char name[20];
		snprintf(name, sizeof(name), "person-%02d", look);
		add(name, true);
	}
	for (int i = 0; i < kBuilders; i++)
		add("builder-" + std::to_string(i), true);
	for (int i = 0; i < kCleaners; i++)
		add("cleaner-" + std::to_string(i), true);
	for (int i = 0; i < kPetLooks; i++)
		add(pet_picture(i), true);
	return names;
}


Frame
portrait_frame(const Picture& sheet, float shape)
{
	const Picture::Level& level = sheet.levels[0];
	const int pose = picture_of(kStand);
	const int first = level.width * pose / kPictures;
	const int last = level.width * (pose + 1) / kPictures;
	int head = 0;
	for (bool found = false; !found && head < level.height; head++) {
		const uint32_t* const row = &level.pixels[(size_t)head * level.width];
		for (int x = first; !found && x < last; x++)
			found = row[x] >> 24 > 128;
	}
	const float one = sheet.width / kPictures;
	const float wide = std::min(one, sheet.height * kPortrait * shape);
	const float high = wide / shape;
	Frame frame;
	frame.left = one * pose + (one - wide) / 2;
	frame.right = frame.left + wide;
	frame.top = std::max(0.0f, (head - 1) * sheet.height / level.height
		- high * kOverHead);
	frame.bottom = frame.top + high;
	return frame;
}


Shelf::Shelf(PictureReader* reader)
	:
	fReader(reader),
	fTime(0),
	fChanges(0),
	fReading(false),
	fQuit(false)
{
	for (const auto& pair : Names())
		_Add(pair.first, pair.second);
	fThread = std::thread(&Shelf::_Read, this);
}


Shelf::~Shelf()
{
	{
		std::unique_lock<std::mutex> locker(fLock);
		fQuit = true;
	}
	fWork.notify_all();
	fThread.join();
	delete fReader;
}


void
Shelf::_Add(const std::string& name, bool cut)
{
	Entry entry;
	entry.name = name;
	entry.cut = cut;
	entry.wanted = -1;
	entry.used = 0;
	fNames[name] = fEntries.size();
	fEntries.push_back(entry);
}


int
Shelf::Find(const std::string& name) const
{
	const auto found = fNames.find(name);
	return found == fNames.end() ? -1 : found->second;
}


bool
Shelf::ReadSmall(Canvas& canvas)
{
	std::atomic<int> missing(-1);
	canvas.Run(fEntries.size(), [this, &missing](int i) {
		Entry& entry = fEntries[i];
		entry.small = fReader->Read("small/" + entry.name, entry.cut,
			kSmallScale, 0);
		if (entry.small == NULL)
			missing = i;
	});
	if (missing >= 0)
		fMissing = fEntries[missing].name;
	return missing < 0;
}


PictureRef
Shelf::Get(int index, int finest)
{
	if (index < 0)
		return PictureRef();
	std::unique_lock<std::mutex> locker(fLock);
	Entry& entry = fEntries[index];
	entry.used = fTime;
	if (finest >= kSmallScale)
		return entry.small;
	if ((entry.large == NULL || entry.large->finest > finest)
		&& (entry.wanted < 0 || entry.wanted > finest)) {
		if (entry.wanted < 0)
			fQueue.push_back(index);
		entry.wanted = finest;
		fWork.notify_one();
	}
	return entry.large != NULL ? entry.large : entry.small;
}


bool
Shelf::HasRead(int index, int finest)
{
	if (index < 0 || finest >= kSmallScale)
		return true;
	std::unique_lock<std::mutex> locker(fLock);
	const Entry& entry = fEntries[index];
	return entry.large != NULL && entry.large->finest <= finest;
}


void
Shelf::_Read()
{
	std::unique_lock<std::mutex> locker(fLock);
	while (true) {
		while (!fQuit && fQueue.empty()) {
			fReading = false;
			fIdle.notify_all();
			fWork.wait(locker);
		}
		if (fQuit)
			return;
		fReading = true;
		const int index = fQueue.front();
		fQueue.erase(fQueue.begin());
		Entry& entry = fEntries[index];
		const int finest = entry.wanted;
		// It went out of view before its turn came.
		if (entry.used + kLongAgo < fTime) {
			entry.wanted = -1;
			continue;
		}
		locker.unlock();
		const PictureRef large = fReader->Read("large/" + entry.name,
			entry.cut, 0, finest);
		locker.lock();
		if (entry.wanted < finest)
			fQueue.push_back(index);
		else if (large != NULL)
			entry.wanted = -1;
			// else: not again
		if (large != NULL) {
			entry.large = large;
			fChanges++;
		}
	}
}


void
Shelf::Tidy()
{
	std::unique_lock<std::mutex> locker(fLock);
	fTime++;
	if (fTime % 30 != 0)
		return;
	size_t bytes = 0;
	std::vector<std::pair<int, Entry*>> old;
	for (Entry& entry : fEntries) {
		if (entry.large == NULL)
			continue;
		bytes += entry.large->Bytes();
		if (entry.used + kLongAgo < fTime)
			old.push_back(std::make_pair(entry.used, &entry));
	}
	std::sort(old.begin(), old.end());
	for (size_t i = 0; i < old.size() && bytes > kMostBytes; i++) {
		bytes -= old[i].second->large->Bytes();
		old[i].second->large.reset();
	}
}


int
Shelf::Changes()
{
	std::unique_lock<std::mutex> locker(fLock);
	return fChanges;
}


void
Shelf::WaitForAll()
{
	std::unique_lock<std::mutex> locker(fLock);
	while (fReading || !fQueue.empty())
		fIdle.wait(locker);
}
