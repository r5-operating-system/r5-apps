/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Pictures that a program draws itself (PictureCanvas.h), on the field.
 * They are made in pixels of the screen, so that they stay sharp.
 */
#ifndef GAME_PICTURES_H
#define GAME_PICTURES_H


#include <Point.h>
#include <Rect.h>
#include <String.h>

#include <stdint.h>

#include <vector>

#include <GlassTiles.h>


class Atlas;


namespace GamePictures {


// How many pixels of the screen `side` units are.
int						picture_side(const Atlas& atlas, float side);
// The place of a picture made before, or an invalid rectangle.
BRect					find_picture(const Atlas& atlas, const BString& key,
							int side);
// Keeps `side` by `side` pixels, 0xAARRGGBB and not premultiplied. An
// invalid rectangle when the atlas is full.
BRect					make_picture(Atlas& atlas, const BString& key,
							const std::vector<uint32_t>& pixels, int side);
// Any picture or text of the atlas, on whole pixels. False when `source`
// is not valid.
bool					add_picture(const Atlas& atlas,
							std::vector<Quad>& quads, BRect source,
							BPoint middle, float alpha);


}	// namespace GamePictures


#endif	// GAME_PICTURES_H
