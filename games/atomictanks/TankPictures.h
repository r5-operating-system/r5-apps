/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of Atomic Tanks, made here: 0xAARRGGBB, not premultiplied,
 * `side` by `side` pixels.
 */
#ifndef TANK_PICTURES_H
#define TANK_PICTURES_H


#include <stdint.h>

#include <vector>


namespace TankPictures {


typedef std::vector<uint32_t> Pixels;


// A tank without its barrel is in a square of this many units; its tracks
// stand on the lower edge, in the middle.
const float kTankUnits = 64;

// The light color of a tank and its dark one
uint32_t				tank_color(int tank, bool dark);
Pixels					draw_tank(int tank, bool old, int side);
// What the shop has, in a square of 32 units
Pixels					draw_item(int item, int side);
// From the top color to the bottom one: stretched, it is a sky or the ground.
enum Slope {
	kSky = 0,
	kNightSky,
	kOldSky,
	kGround,
	kNightGround,
	kOldGround
};
uint32_t				slope_color(Slope slope, float share);
Pixels					draw_slope(Slope slope, int side);
Pixels					draw_cloud(int side);
Pixels					draw_moon(int side);


}	// namespace TankPictures


#endif	// TANK_PICTURES_H
