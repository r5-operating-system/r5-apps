/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Pictures that a program draws itself, on the field.
 */


#include "GamePictures.h"

#include <Bitmap.h>

#include <math.h>
#include <string.h>

#include <algorithm>

#include <Atlas.h>


using namespace GlassTiles;


namespace GamePictures {


static BString
name_of(const BString& key, int side)
{
	BString name(key);
	name << "|" << side;
	return name;
}


int
picture_side(const Atlas& atlas, float side)
{
	return std::max(1, (int)roundf(side * atlas.Scale()));
}


BRect
find_picture(const Atlas& atlas, const BString& key, int side)
{
	return atlas.Find(name_of(key, side));
}


BRect
make_picture(Atlas& atlas, const BString& key,
	const std::vector<uint32_t>& pixels, int side)
{
	BBitmap bitmap(BRect(0, 0, side - 1, side - 1), B_RGBA32);
	if (bitmap.InitCheck() != B_OK)
		return BRect();
	for (int y = 0; y < side; y++) {
		memcpy((uint8*)bitmap.Bits() + y * bitmap.BytesPerRow(),
			&pixels[y * side], side * sizeof(uint32_t));
	}
	return atlas.AddPicture(name_of(key, side), &bitmap);
}


bool
add_picture(const Atlas& atlas, std::vector<Quad>& quads, BRect source,
	BPoint middle, float alpha)
{
	if (!source.IsValid())
		return false;
	const float scale = atlas.Scale();
	const BSize size = atlas.SizeOf(source);
	const float left = roundf((middle.x - size.width / 2) * scale) / scale;
	const float top = roundf((middle.y - size.height / 2) * scale) / scale;
	quads.push_back(image_quad(atlas, source, left + size.width / 2,
		top + size.height / 2, 1, alpha));
	return true;
}


}	// namespace GamePictures
