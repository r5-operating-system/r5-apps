/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of Atomic Tanks.
 */


#include "TankPictures.h"

#include <math.h>

#include <algorithm>

#include <PictureCanvas.h>

#include "TankGame.h"


namespace TankPictures {


using namespace PictureCanvas;


namespace {


const uint32_t kInk = 0xff1f2937;
const uint32_t kWheel = 0xff94a3b8;
const uint32_t kPaint = 0xff010203;
	// takes the color of the tank, from light at the top to dark
const uint32_t kIronBall = 0xff64748b;
const uint32_t kPearl = 0xffe5ebf3;
const uint32_t kGoldInk = 0xffffc21a;
const uint32_t kOrange = 0xffff9130;
const uint32_t kSkyBlue = 0xff4aa6ff;
const uint32_t kRose = 0xfff58084;
const uint32_t kLeaf = 0xff6fd085;

const uint32_t kTankColors[TankGame::kMostTanks][2] = {
	{ 0xff4aa6ff, 0xff0067cc },
	{ 0xfff58084, 0xffc9343a },
	{ 0xff6fd085, 0xff2f8f49 },
	{ 0xffffdc6b, 0xffe8a200 }
};

const uint32_t kSlopes[][3] = {
	{ 0xff5db4f5, 0xffa9dafb, 0xffeaf6ff },
	{ 0xff0d1733, 0xff23386b, 0xff5c5b93 },
	{ 0xff3b2a9c, 0xffa34fd0, 0xffffb37a },
	{ 0xff79cf72, 0xff50aa62, 0xff2f8a55 },
	{ 0xff2f7a4a, 0xff225b3e, 0xff173f33 },
	{ 0xffb8f090, 0xff2fa02f, 0xff063c06 }
};
const float kMiddles[] = { 0.6f, 0.6f, 0.5f, 0.5f, 0.5f, 0.25f };


// Gives what has the color kPaint the colors from `top` to `bottom`.
void
paint(Canvas& canvas, uint32_t light, uint32_t dark, float scale, float top,
	float bottom)
{
	for (int y = 0; y < canvas.Size(); y++) {
		const float share = std::max(0.0f, std::min(1.0f,
			((y + 0.5f) / scale - top) / (bottom - top)));
		const uint32_t color = mix(light, dark, share);
		for (int x = 0; x < canvas.Size(); x++) {
			if (canvas.At(x, y) == kPaint)
				canvas.At(x, y) = color;
		}
	}
}


// A missile that points to the right top, `size` units from end to end
void
rocket(Canvas& canvas, float x, float y, float size, uint32_t color)
{
	const float s = size / 22;
	const auto at = [=](float ahead, float aside) {
		const Point point = { x + (ahead * 0.71f + aside * 0.71f) * s,
			y + (-ahead * 0.71f + aside * 0.71f) * s };
		return point;
	};
	canvas.Shape({ at(-9, 0), at(-14, 2.5f), at(-14, -2.5f) }, kOrange);
	canvas.Shape({ at(-2, 4), at(-10, 9), at(-9, 3) }, kIronBall);
	canvas.Shape({ at(-2, -4), at(-10, -9), at(-9, -3) }, kIronBall);
	canvas.Shape({ at(-9, -4.5f), at(3, -4.5f), at(8, -3), at(11, 0),
		at(8, 3), at(3, 4.5f), at(-9, 4.5f) }, color);
}


}	// namespace


uint32_t
tank_color(int tank, bool dark)
{
	return kTankColors[tank][dark ? 1 : 0];
}


Pixels
draw_tank(int tank, bool old, int side)
{
	const uint32_t light = kTankColors[tank][0];
	const uint32_t dark = kTankColors[tank][1];
	if (old) {
		// Large squares, 32 of them in a row
		Canvas canvas(32, 1);
		canvas.Box(11, 17, 20, 18, light);
		canvas.Box(9, 19, 22, 22, dark);
		canvas.Box(4, 23, 27, 26, dark);
		canvas.Box(4, 23, 27, 23, light);
		canvas.Box(3, 27, 28, 31, 0xff202020);
		for (int i = 0; i < 5; i++)
			canvas.Box(5 + i * 5, 28, 6 + i * 5, 30, 0xff8c8c8c);
		return canvas.Finish(side);
	}

	const int size = side * kSmooth;
	const float scale = size / kTankUnits;
	Canvas canvas(size, scale);
	// The dome, the hull and the track
	canvas.Oval(32, 47, 12.5f, 12.5f, kPaint);
	canvas.Shape({ { 10, 47 }, { 54, 47 }, { 58, 56 }, { 6, 56 } }, kPaint);
	paint(canvas, light, dark, scale, 34, 56);
	canvas.Line(24.5f, 42, 28, 38, 2, mix(light, 0xffffffff, 0.7f));
	canvas.Line(12.5f, 58, 51.5f, 58, 11, kInk);
	for (int i = 0; i < 5; i++)
		canvas.Oval(14 + i * 9, 58, 3.1f, 3.1f, kWheel);
	canvas.Edge(1.3f);
	return canvas.Finish(side);
}


Pixels
draw_item(int item, int side)
{
	const int size = side * kSmooth;
	const float scale = size / 32.0f;
	Canvas canvas(size, scale);
	if (item == TankGame::kParachute) {
		canvas.Line(4.5f, 14, 16, 28, 1.3f, kWheel);
		canvas.Line(27.5f, 14, 16, 28, 1.3f, kWheel);
		canvas.Line(12, 14, 16, 28, 1.3f, kWheel);
		canvas.Line(20, 14, 16, 28, 1.3f, kWheel);
		std::vector<Point> dome;
		for (int i = 0; i <= 20; i++) {
			const float turn = (float)M_PI * i / 20;
			dome.push_back({ 16 - 12.5f * cosf(turn),
				15 - 11.5f * sinf(turn) });
		}
		canvas.Shape(dome, kRose);
		canvas.Oval(16, 27.5f, 2.5f, 2.5f, kGoldInk);
	} else if (item >= TankGame::kWeaponCount) {
		const int level = item - TankGame::kWeaponCount;
		const uint32_t kFaces[] = { 0xffd3ecff, 0xff9fd4ff, 0xff5fb2ff,
			0xffffd65c };
		canvas.Shape({ { 16, 3 }, { 27, 7 }, { 27, 16 }, { 24, 23 },
			{ 16, 29 }, { 8, 23 }, { 5, 16 }, { 5, 7 } }, kPaint);
		paint(canvas, 0xffffffff, kFaces[level], scale, 3, 14);
		if (level == 3) {
			// It throws back.
			canvas.Line(10.5f, 18.5f, 20.5f, 18.5f, 2.6f, kInk);
			canvas.Line(10.5f, 18.5f, 14.5f, 14, 2.6f, kInk);
			canvas.Line(10.5f, 18.5f, 14.5f, 23, 2.6f, kInk);
		} else {
			for (int i = 0; i <= level; i++) {
				canvas.Line(11, 21 - i * 5, 21, 21 - i * 5, 2.4f,
					0xff0067cc);
			}
		}
	} else {
		const TankGame::Weapon& weapon = TankGame::WeaponAt(item);
		int first = item;
		while (first > 0 && TankGame::WeaponAt(first - 1).kind == weapon.kind)
			first--;
		const int step = item - first;
			// in its group
		switch (weapon.kind) {
			case TankGame::kMissile:
				rocket(canvas, 16, 16, 15 + 2.6f * step,
					step < 3 ? kPearl : step < 5 ? kGoldInk : 0xffe5484d);
				break;
			case TankGame::kSpread:
				for (int i = 0; i < 3; i++) {
					rocket(canvas, 7.5f + i * 8, i == 1 ? 11 : 20,
						11 + step, step < 3 ? kSkyBlue
							: step < 5 ? kGoldInk : 0xffe5484d);
				}
				break;
			case TankGame::kRoller:
				canvas.Oval(16, 16, 8 + 2 * step, 8 + 2 * step, kIronBall);
				canvas.Oval(16, 16, 4 + step, 4 + step,
					step < 2 ? kGoldInk : 0xffe5484d);
				canvas.Oval(12.5f - step, 11.5f - step, 1.6f, 1.6f, kPearl);
				break;
			default:
			{
				const uint32_t kFour[] = { kRose, kSkyBlue, kLeaf,
					kGoldInk };
				const float kPlaces[][2] = { { 16, 8 }, { 8.5f, 21 },
					{ 23.5f, 21 }, { 16, 17 } };
				const bool funky = weapon.kind == TankGame::kFunky;
				const float radius = 4.6f + 1.4f * step;
				for (int i = 0; i < 4; i++) {
					canvas.Oval(kPlaces[i][0], kPlaces[i][1], radius + 1,
						radius + 1, kInk);
					canvas.Oval(kPlaces[i][0], kPlaces[i][1], radius,
						radius, funky ? kFour[i] : kOrange);
				}
				break;
			}
		}
	}
	canvas.Edge(1.2f);
	return canvas.Finish(side);
}


uint32_t
slope_color(Slope slope, float share)
{
	const float middle = kMiddles[slope];
	share = std::max(0.0f, std::min(share, 1.0f));
	return share < middle
		? mix(kSlopes[slope][0], kSlopes[slope][1], share / middle)
		: mix(kSlopes[slope][1], kSlopes[slope][2],
			(share - middle) / (1 - middle));
}


Pixels
draw_slope(Slope slope, int side)
{
	Pixels pixels(side * side);
	for (int y = 0; y < side; y++) {
		const uint32_t color = slope_color(slope, (float)y / (side - 1));
		std::fill(pixels.begin() + y * side,
			pixels.begin() + (y + 1) * side, color);
	}
	return pixels;
}


Pixels
draw_cloud(int side)
{
	const int size = side * kSmooth;
	Canvas canvas(size, size / 120.0f);
	canvas.Line(17, 72, 103, 72, 26, 0xffffffff);
	canvas.Oval(46, 58, 22, 22, 0xffffffff);
	canvas.Oval(77, 63, 16, 16, 0xffffffff);
	return canvas.Finish(side);
}


Pixels
draw_moon(int side)
{
	const int size = side * kSmooth;
	Canvas canvas(size, size / 56.0f);
	canvas.Oval(28, 28, 26, 26, 0xfff4f1dc);
	canvas.Oval(16, 20, 23, 23, 0);
	return canvas.Finish(side);
}


}	// namespace TankPictures
