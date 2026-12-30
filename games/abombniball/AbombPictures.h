/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of Abombniball: the ball, the bombs, the floor and what
 * happens to it. They are drawn by the program, smooth for the new look
 * and in large pixels for the look of 2001. R5's own drawing; nothing is
 * taken from the pictures of the first Abombniball. No Haiku headers.
 */
#ifndef ABOMB_PICTURES_H
#define ABOMB_PICTURES_H


#include <stdint.h>

#include <vector>


namespace AbombPictures {


const int kRollFrames = 12;
	// for a quarter turn; after that the ball looks as it did before
const int kBlastFrames = 6;

// `side` by `side` pixels, as 0xAARRGGBB, not premultiplied, from the left
// top on.
typedef std::vector<uint32_t> Pixels;

// The ball while it rolls to the right, or down when `down`.
Pixels					draw_ball(bool down, int frame, bool old,
							int side);
// `lit` is the one that counts down; the number goes on it.
Pixels					draw_bomb(bool lit, bool old, int side);
Pixels					draw_blast(int frame, bool old, int side);
// An arrow in the direction of AbombGame, two for a jump.
Pixels					draw_arrow(int direction, bool jump, uint32_t color,
							int side);
// A plate of the floor of 2001; `tile` is an AbombGame::Tile.
Pixels					draw_plate(int tile, int side);


}	// namespace AbombPictures


#endif	// ABOMB_PICTURES_H
