/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Pictures of rooms, lifts and people for the panels.
 */


#include "PictureBits.h"

#include <Bitmap.h>

#include <stdio.h>

#include <algorithm>
#include <memory>

#include "People.h"


static const uint32_t kSky = 0xffbcd6ec;


static BBitmap*
draw(const std::vector<Item>& items, int width, int height)
{
	std::unique_ptr<BBitmap> bitmap(new BBitmap(BRect(0, 0, width - 1,
		height - 1), 0, B_RGB32));
	if (bitmap->InitCheck() != B_OK)
		return NULL;
	Canvas canvas(0);
	canvas.SetTarget((uint32_t*)bitmap->Bits(), width, height,
		bitmap->BytesPerRow() / 4);
	Item back;
	back.kind = kDrawFill;
	back.to = { 0, 0, (float)width, (float)height };
	back.color = back.color2 = kSky;
	std::vector<Item> all(1, back);
	all.insert(all.end(), items.begin(), items.end());
	canvas.DrawAll(all);
	return bitmap.release();
}


// The middle of `picture`, as large as fits
static Item
filled(const PictureRef& picture, int width, int height)
{
	Item item;
	item.picture = picture;
	item.to = { 0, 0, (float)width, (float)height };
	const float shape = (float)width / height;
	float w = picture->width;
	float h = w / shape;
	if (h > picture->height) {
		h = picture->height;
		w = h * shape;
	}
	item.from.left = (picture->width - w) / 2;
	item.from.right = item.from.left + w;
	item.from.bottom = picture->height;
	item.from.top = item.from.bottom - h;
	return item;
}


BBitmap*
room_bitmap(Shelf& shelf, RoomKind kind, int look, int season, int width,
	int height, bool* _sharp)
{
	std::string name = std::string(room_type(kind).picture) + "-"
		+ std::to_string(look);
	if (is_seasonal(kind))
		name += "-" + std::to_string(season);
	const int index = shelf.Find(name + "-day");
	const PictureRef picture = shelf.Get(index, 1);
	if (picture == NULL)
		return NULL;
	if (_sharp != NULL)
		*_sharp = shelf.HasRead(index, 1);
	return draw(std::vector<Item>(1, filled(picture, width, height)), width,
		height);
}


BBitmap*
lift_bitmap(Shelf& shelf, LiftKind kind, int width, int height, bool* _sharp)
{
	const std::string number = std::to_string(kind);
	const int shafts = shelf.Find("shaft-" + number + "-day");
	const int cabins = shelf.Find("cabin-" + number + "-day");
	const PictureRef shaft = shelf.Get(shafts, 1);
	const PictureRef cabin = shelf.Get(cabins, 1);
	if (shaft == NULL || cabin == NULL)
		return NULL;
	if (_sharp != NULL)
		*_sharp = shelf.HasRead(shafts, 1) && shelf.HasRead(cabins, 1);
	std::vector<Item> items;
	// Shafts beside each other, with a cabin in every second one
	const float wide = height * shaft->width / shaft->height;
	const float start = (width - ceilf(width / wide) * wide) / 2;
	int at = 0;
	for (float x = start; x < width; x += wide, at++) {
		Item item;
		item.to = { x, 0, x + wide, (float)height };
		item.picture = shaft;
		item.from = { 0, 0, shaft->width, shaft->height };
		items.push_back(item);
		if (at % 2 == 0) {
			item.picture = cabin;
			item.from = { 0, 0, cabin->width, cabin->height };
			items.push_back(item);
		}
	}
	return draw(items, width, height);
}


BBitmap*
person_bitmap(Shelf& shelf, int look, int width, int height, bool* _sharp)
{
	char name[20];
	snprintf(name, sizeof(name), "person-%02d", look);
	const int index = shelf.Find(name);
	const PictureRef sheet = shelf.Get(index, 0);
	if (sheet == NULL)
		return NULL;
	if (_sharp != NULL)
		*_sharp = shelf.HasRead(index, 0);
	const float one = sheet->width / kPictures;
	const float left = one * picture_of(kFront);
	Item item;
	item.picture = sheet;
	item.to = { 0, 0, (float)width, (float)height };
	const float w = one * 0.62f;
	const float h = w * height / width;
	const bool child = look >= kFirstChild
		&& look < kFirstChild + kChildLooks;
	item.from.left = left + (one - w) / 2;
	item.from.right = item.from.left + w;
	item.from.top = sheet->height * (child ? 0.34f : 0.02f);
	item.from.bottom = item.from.top + h;
	return draw(std::vector<Item>(1, item), width, height);
}
