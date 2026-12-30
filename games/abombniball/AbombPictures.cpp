/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of Abombniball.
 */


#include "AbombPictures.h"

#include <math.h>

#include <algorithm>

#include <PictureCanvas.h>

#include "AbombGame.h"


namespace AbombPictures {


using namespace PictureCanvas;


namespace {


const float kUnits = 32;
	// a picture is this wide, in both looks
const int kSamples = 4;
	// for a pixel of the smooth ball, in each direction

const uint32_t kWhite = 0xffffffff;
const uint32_t kPearl = 0xfff4f7fb;
const uint32_t kBand = 0xff1f3f77;
const uint32_t kSpot = 0xffffb800;
const uint32_t kIron = 0xff232b3a;
const uint32_t kIronLight = 0xff5b6780;
const uint32_t kIronDark = 0xff10151f;
const uint32_t kSteel = 0xff9aa5b8;
const uint32_t kRope = 0xffb98a4b;
const uint32_t kFlame = 0xffff7a1a;
const uint32_t kSpark = 0xffffd633;


// Room for the smooth picture, or 32 squares for the old one
Canvas
new_canvas(bool old, int side)
{
	return old ? Canvas((int)kUnits, 1)
		: Canvas(side * kSmooth, side * kSmooth / kUnits);
}


// The color of the ball at a place on it: three bands around, and a spot
// where two of them cross. A quarter turn brings it back to itself.
uint32_t
ball_color(float x, float y, float z)
{
	const float a = std::min(fabsf(x), std::min(fabsf(y), fabsf(z)));
	const float most = std::max(fabsf(x), std::max(fabsf(y), fabsf(z)));
	return most > 0.94f ? kSpot : a < 0.13f ? kBand : kPearl;
}


// One place of the ball, -1 to 1 both ways, or 0 beside it
uint32_t
ball_at(float x, float y, bool down, float turn)
{
	const float square = x * x + y * y;
	if (square > 1)
		return 0;
	const float z = sqrtf(1 - square);
	const float along = down ? y : x;
	const float across = down ? x : y;
	// Where this place was before the ball turned
	const float before = along * cosf(turn) - z * sinf(turn);
	const float high = along * sinf(turn) + z * cosf(turn);
	const uint32_t color = ball_color(before, across, high);
	// The light comes from the left top.
	const float light = -0.45f * x - 0.6f * y + 0.66f * z;
	if (light > 0.965f)
		return kWhite;
	return light < 0.55f
		? mix(color, 0xff27364f, std::min(0.62f, (0.55f - light) * 0.6f))
		: color;
}


void
fill_arrow(Canvas& canvas, int direction, bool jump, uint32_t color,
	float width)
{
	const float dx = AbombGame::DX(direction);
	const float dy = AbombGame::DY(direction);
	const int count = jump ? 2 : 1;
	for (int i = 0; i < count; i++) {
		// The point of the arrow, and its two ends
		const float ahead = jump ? 1.5f + 8 * (i == 0 ? -0.35f : 0.65f) : 4;
		const float x = 16 + dx * ahead;
		const float y = 16 + dy * ahead;
		for (int hand = -1; hand <= 1; hand += 2) {
			canvas.Line(x, y, x - 8 * dx + hand * 8 * dy,
				y - 8 * dy + hand * 8 * dx, width, color);
		}
	}
}


}	// namespace


Pixels
draw_ball(bool down, int frame, bool old, int side)
{
	const float turn = frame * (float)M_PI / 2 / kRollFrames;
	if (old) {
		Canvas canvas((int)kUnits, 1);
		for (int y = 0; y < (int)kUnits; y++) {
			for (int x = 0; x < (int)kUnits; x++) {
				canvas.At(x, y) = ball_at((x - 15.5f) / 11.5f,
					(y - 15.5f) / 11.5f, down, turn);
			}
		}
		canvas.Edge(1);
		return canvas.Finish(side);
	}
	const int size = side * kSamples;
	Canvas canvas(size, size / kUnits);
	for (int y = 0; y < size; y++) {
		for (int x = 0; x < size; x++) {
			canvas.At(x, y) = ball_at((x + 0.5f) * 2 / size - 1,
				(y + 0.5f) * 2 / size - 1, down, turn);
		}
	}
	return canvas.Finish(side);
}


Pixels
draw_bomb(bool lit, bool old, int side)
{
	Canvas canvas = new_canvas(old, side);
	// The rope goes up from the neck and bends to the right.
	canvas.Line(19, 9, 22, 5, old ? 1.5f : 2, kRope);
	canvas.Line(22, 5, 26, 5, old ? 1.5f : 2, kRope);
	if (lit) {
		canvas.Oval(27, 5, 4.5f, 4.5f, kFlame);
		canvas.Oval(27, 5, 2.5f, 2.5f, kSpark);
	}
	canvas.Line(17, 11, 19.5f, 8, 6, kSteel);
	canvas.Oval(15, 19, 11.5f, 11.5f, kIronDark);
	canvas.Oval(14.6f, 18.4f, 10.8f, 10.8f, kIron);
	canvas.Oval(10.5f, 13.5f, 2.6f, 2, kIronLight);
	// Two bolts at the sides: this one can be opened.
	canvas.Oval(4.5f, 20, 1.8f, 2.6f, kSteel);
	canvas.Oval(25.5f, 20, 1.8f, 2.6f, kSteel);
	canvas.Edge(old ? 1 : 0.7f);
	return canvas.Finish(side);
}


Pixels
draw_blast(int frame, bool old, int side)
{
	Canvas canvas = new_canvas(old, side);
	const float grown = (frame + 1) / (float)kBlastFrames;
	const float reach = 15.5f * sqrtf(grown);
	const struct {
		float		share;
		uint32_t	color;
	} kLayers[] = { { 1, 0xffd6332f }, { 0.78f, kFlame }, { 0.55f, kSpark },
		{ 0.3f, kWhite } };
	for (size_t i = 0; i < sizeof(kLayers) / sizeof(kLayers[0]); i++) {
		// A star with eleven points of two lengths
		std::vector<Point> star;
		for (int j = 0; j < 22; j++) {
			const float angle = j * (float)M_PI / 11 + frame * 0.09f;
			const float length = reach * kLayers[i].share
				* (j % 2 == 1 ? 0.62f : j % 4 == 0 ? 1 : 0.84f);
			star.push_back({ 16 + length * cosf(angle),
				16 + length * sinf(angle) });
		}
		canvas.Shape(star, kLayers[i].color);
	}
	// At the end only a ring is left.
	const float hollow = std::max(0.0f, (grown - 0.45f) * 25);
	if (hollow > 0)
		canvas.Oval(16, 16, hollow, hollow, 0);
	return canvas.Finish(side);
}


Pixels
draw_arrow(int direction, bool jump, uint32_t color, int side)
{
	Canvas canvas = new_canvas(false, side);
	fill_arrow(canvas, direction, jump, color, 4);
	return canvas.Finish(side);
}


Pixels
draw_plate(int tile, int side)
{
	const bool pushes = tile >= AbombGame::kPush && tile < AbombGame::kFling;
	const bool flings = tile >= AbombGame::kFling;
	uint32_t color = 0xffa4a8ae;
	if (tile == AbombGame::kBlue)
		color = 0xff2b4be0;
	else if (tile == AbombGame::kGreen)
		color = 0xff1fa53a;
	else if (tile == AbombGame::kRed)
		color = 0xffd42a2a;
	else if (tile == AbombGame::kTwice || tile == AbombGame::kOnce)
		color = 0xff8a3fc4;
	const uint32_t light = mix(color, kWhite, 0.45f);
	const uint32_t dark = mix(color, 0xff000000, 0.45f);

	Canvas canvas((int)kUnits, 1);
	canvas.Box(0, 0, 31, 31, 0xff000000);
	canvas.Box(0, 0, 30, 30, light);
	canvas.Box(2, 2, 30, 30, dark);
	canvas.Box(2, 2, 28, 28, color);
	if (tile == AbombGame::kSolid) {
		// The small ridges of a steel floor
		for (int y = 0; y < 4; y++) {
			for (int x = 0; x < 4; x++) {
				const float left = 5 + x * 6;
				const float top = 5 + y * 6;
				const bool rises = (x + y) % 2 == 0;
				for (int i = 0; i < 4; i++) {
					canvas.Dot(left + i, top + (rises ? 3 - i : i), light);
					canvas.Dot(left + i, top + (rises ? 4 - i : i + 1),
						dark);
				}
			}
		}
	} else if (pushes || flings) {
		const int direction = tile
			- (flings ? AbombGame::kFling : AbombGame::kPush);
		const uint32_t paint = flings ? 0xffc81e1e : 0xff1c39c8;
		canvas.Box(4, 4, 26, 26, dark);
		canvas.Box(5, 5, 26, 26, mix(color, kWhite, 0.6f));
		fill_arrow(canvas, direction, flings, paint, 4);
	} else {
		// A diamond pressed into the plate
		const std::vector<Point> outside = { { 15.5f, 5 }, { 26, 15.5f },
			{ 15.5f, 26 }, { 5, 15.5f } };
		const std::vector<Point> inside = { { 15.5f, 8 }, { 23, 15.5f },
			{ 15.5f, 23 }, { 8, 15.5f } };
		canvas.Shape(outside, dark);
		canvas.Shape(inside, mix(color, kWhite, 0.18f));
		if (tile == AbombGame::kTwice || tile == AbombGame::kOnce) {
			// How often it still holds
			const int dots = tile == AbombGame::kTwice ? 2 : 1;
			for (int i = 0; i < dots; i++) {
				const float x = dots == 1 ? 15.5f : 12 + 7 * i;
				canvas.Oval(x, 15.5f, 2.6f, 2.6f, kSpark);
			}
		}
	}
	return canvas.Finish(side);
}


}	// namespace AbombPictures
