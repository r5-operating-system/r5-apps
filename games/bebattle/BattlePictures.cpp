/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of BeBattle.
 */


#include "BattlePictures.h"

#include <math.h>

#include <algorithm>

#include "BattleGame.h"


namespace BattlePictures {


namespace {


const int kGrid = 32;
	// squares of a figure of 1999
const int kSmooth = 4;
	// samples of a smooth pixel, in each direction

const uint32_t kNight = 0xff181828;
	// the edge around everything
const uint32_t kWhite = 0xffffffff;
const uint32_t kSteel = 0xffbec4d0;
const uint32_t kDarkSteel = 0xff808696;
const uint32_t kSkin = 0xfffacea0;
const uint32_t kBrown = 0xff8a542c;
const uint32_t kDarkBrown = 0xff62381c;
const uint32_t kYellow = 0xffffd228;
const uint32_t kOrange = 0xffff8c1e;
const uint32_t kIce = 0xff78e6f0;
const uint32_t kGreen = 0xff78c450;
const uint32_t kDarkGreen = 0xff488c30;
const uint32_t kPink = 0xfff08296;

// The colors of a player's clothes
struct Clothes {
	uint32_t		main;
	uint32_t		dark;
	uint32_t		light;
};

const Clothes kClothes[2] = {
	{ 0xffde282c, 0xff96101c, 0xffff7870 },
	{ 0xff285ce8, 0xff12309e, 0xff78aaff }
};
// On a piece of the same color they are lighter.
const Clothes kPieceClothes[2] = {
	{ 0xffffe0dc, 0xffeba8a4, 0xffffffff },
	{ 0xffdcebff, 0xffa4c6f0, 0xffffffff }
};
// The genie is all of its color, so its white eye has to stand out.
const Clothes kGenieClothes[2] = {
	{ 0xffffb4ac, 0xffeb8c84, 0xffffe0dc },
	{ 0xffa0ccff, 0xff70a8ec, 0xffdcebff }
};

struct Point {
	float			x;
	float			y;
};


uint32_t
mix(uint32_t a, uint32_t b, float share)
{
	uint32_t result = 0xff000000;
	for (int shift = 0; shift < 24; shift += 8) {
		const float from = (a >> shift) & 0xff;
		const float to = (b >> shift) & 0xff;
		result |= (uint32_t)lroundf(from + (to - from) * share) << shift;
	}
	return result;
}


// Samples with one full color each, or none: 0. Places are in units.
class Canvas {
public:
	Canvas(int size, float samplesPerUnit, float left = 0, float top = 0)
		:
		fSize(size),
		fScale(samplesPerUnit),
		fLeft(left),
		fTop(top),
		fSamples(size * size, 0)
	{
	}

	int Size() const
	{
		return fSize;
	}

	uint32_t& At(int x, int y)
	{
		return fSamples[y * fSize + x];
	}

	// The squares from `x0`, `y0` to `x1`, `y1`, those too
	void Box(float x0, float y0, float x1, float y1, uint32_t color)
	{
		x0 = floorf(x0);
		y0 = floorf(y0);
		x1 = floorf(x1) + 1;
		y1 = floorf(y1) + 1;
		_Fill(color, [=](float x, float y) {
			return x >= x0 && x < x1 && y >= y0 && y < y1;
		});
	}

	void Dot(float x, float y, uint32_t color)
	{
		Box(x, y, x, y, color);
	}

	void Oval(float cx, float cy, float rx, float ry, uint32_t color)
	{
		_Fill(color, [=](float x, float y) {
			const float dx = (x - cx) / rx;
			const float dy = (y - cy) / ry;
			return dx * dx + dy * dy <= 1;
		});
	}

	void Ring(float cx, float cy, float radius, float width, uint32_t color)
	{
		_Fill(color, [=](float x, float y) {
			return fabsf(hypotf(x - cx, y - cy) - radius) <= width / 2;
		});
	}

	void Line(float x0, float y0, float x1, float y1, float width,
		uint32_t color)
	{
		const float dx = x1 - x0;
		const float dy = y1 - y0;
		const float square = std::max(dx * dx + dy * dy, 0.000001f);
		_Fill(color, [=](float x, float y) {
			const float t = std::max(0.0f, std::min(1.0f,
				((x - x0) * dx + (y - y0) * dy) / square));
			return hypotf(x - x0 - t * dx, y - y0 - t * dy) <= width / 2;
		});
	}

	void Shape(const std::vector<Point>& points, uint32_t color)
	{
		_Fill(color, [&](float x, float y) {
			bool inside = false;
			for (size_t i = 0; i < points.size(); i++) {
				const Point& a = points[i];
				const Point& b = points[(i + points.size() - 1)
					% points.size()];
				if ((a.y > y) != (b.y > y)
					&& x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
					inside = !inside;
			}
			return inside;
		});
	}

	// A dark edge around what was drawn, `width` units wide.
	void Edge(float width)
	{
		const std::vector<uint32_t> old(fSamples);
		const float reach = std::max(1.0f, width * fScale);
		const int most = (int)ceilf(reach);
		for (int y = 0; y < fSize; y++) {
			for (int x = 0; x < fSize; x++) {
				if (old[y * fSize + x] == 0
					&& _IsNear(old, x, y, reach, most))
					At(x, y) = kNight;
			}
		}
	}

	// To `side` pixels: the mean of the samples when each pixel has a whole
	// number of them, and else the nearest sample.
	Pixels Finish(int side) const
	{
		Pixels pixels(side * side, 0);
		for (int y = 0; y < side; y++) {
			for (int x = 0; x < side; x++)
				pixels[y * side + x] = _Pixel(x, y, side);
		}
		return pixels;
	}

private:
	template<typename Inside>
	void _Fill(uint32_t color, Inside inside)
	{
		for (int y = 0; y < fSize; y++) {
			for (int x = 0; x < fSize; x++) {
				if (inside(fLeft + (x + 0.5f) / fScale,
						fTop + (y + 0.5f) / fScale))
					At(x, y) = color;
			}
		}
	}

	bool _IsNear(const std::vector<uint32_t>& old, int x, int y, float reach,
		int most) const
	{
		for (int dy = -most; dy <= most; dy++) {
			for (int dx = -most; dx <= most; dx++) {
				if (dx * dx + dy * dy > reach * reach || x + dx < 0
					|| x + dx >= fSize || y + dy < 0 || y + dy >= fSize)
					continue;
				const uint32_t color = old[(y + dy) * fSize + x + dx];
				if (color != 0 && color != kNight)
					return true;
			}
		}
		return false;
	}

	uint32_t _Pixel(int x, int y, int side) const
	{
		if (side >= fSize || fSize % side != 0) {
			return fSamples[y * fSize / side * fSize + x * fSize / side];
		}
		const int step = fSize / side;
		uint32_t sum[3] = { 0, 0, 0 };
		uint32_t full = 0;
		for (int sy = y * step; sy < (y + 1) * step; sy++) {
			for (int sx = x * step; sx < (x + 1) * step; sx++) {
				const uint32_t color = fSamples[sy * fSize + sx];
				if (color == 0)
					continue;
				full++;
				for (int i = 0; i < 3; i++)
					sum[i] += (color >> (i * 8)) & 0xff;
			}
		}
		if (full == 0)
			return 0;
		uint32_t result = (full * 255 / (step * step)) << 24;
		for (int i = 0; i < 3; i++)
			result |= (sum[i] / full) << (i * 8);
		return result;
	}

	int						fSize;
	float					fScale;
	float					fLeft;
	float					fTop;
	std::vector<uint32_t>	fSamples;
};


// #pragma mark - the fighters


// How far the body leans forward and the feet are apart.
struct Pose {
	float			lean;
	float			step;
};


Pose
pose_of(Frame frame, float strike, float ready, float hit, float step)
{
	Pose pose = { 0, 0 };
	switch (frame) {
		case kStrike:
			pose.lean = strike;
			break;
		case kReady:
			pose.lean = ready;
			break;
		case kHit:
			pose.lean = hit;
			break;
		case kWalkOne:
			pose.step = step;
			break;
		case kWalkTwo:
			pose.step = -step;
			break;
		default:
			break;
	}
	return pose;
}


// Its head and its arms come off.
void
draw_robot(Canvas& c, Frame frame, const Clothes& in)
{
	if (frame == kDown) {
		c.Box(3, 24, 14, 29, in.main);
		c.Box(6, 26, 11, 27, kSteel);
		c.Box(20, 21, 28, 28, kSteel);
		c.Box(22, 23, 27, 25, kNight);
		c.Line(16, 29, 19, 28, 2, kDarkSteel);
		c.Line(24, 20, 26, 17, 1.2f, kDarkSteel);
		return;
	}
	const Pose pose = pose_of(frame, 2, -1, -2, 2);
	const float x = pose.lean;
	const float step = pose.step;
	c.Line(13, 23, 12 - step, 28, 3, kDarkSteel);
	c.Line(18, 23, 19 + step, 28, 3, kDarkSteel);
	c.Box(10 - step, 28, 13 - step, 29, in.dark);
	c.Box(18 + step, 28, 22 + step, 29, in.dark);
	c.Line(9 + x, 16, 6 + x, 22, 3, kDarkSteel);
	c.Oval(6 + x, 23, 2, 2, kSteel);
	c.Box(9 + x, 14, 21 + x, 23, in.main);
	c.Box(9 + x, 22, 21 + x, 23, in.dark);
	c.Box(9 + x, 14, 10 + x, 21, in.dark);
	c.Box(13 + x, 16, 19 + x, 19, kSteel);
	c.Box(14 + x, 17, 15 + x, 17, kYellow);
	c.Box(17 + x, 17, 18 + x, 17, kOrange);

	const float head = frame == kHit ? x * 2 : x;
	const uint32_t eyes = frame == kHit ? kOrange : kIce;
	c.Box(8 + head, 5, 22 + head, 12, kSteel);
	c.Box(8 + head, 5, 9 + head, 12, kDarkSteel);
	c.Box(8 + head, 5, 22 + head, 5, in.main);
	c.Box(12 + head, 7, 22 + head, 10, kNight);
	c.Box(14 + head, 8, 15 + head, 9, eyes);
	c.Box(19 + head, 8, 20 + head, 9, eyes);
	c.Box(15 + head, 2, 15 + head, 4, kDarkSteel);
	c.Box(14 + head, 1, 16 + head, 2, in.main);

	if (frame == kStrike) {
		c.Line(22, 16, 28, 14, 3, kDarkSteel);
		c.Oval(29, 14, 2.4f, 2.4f, kSteel);
	} else if (frame == kReady) {
		c.Line(20, 16, 24, 11, 3, kDarkSteel);
		c.Oval(25, 10, 2.4f, 2.4f, kSteel);
	} else {
		c.Line(22 + x, 16, 24 + x, 21, 3, kDarkSteel);
		c.Oval(24 + x, 23, 2, 2, kSteel);
	}
}


void
draw_glove(Canvas& c, float x, float y, const Clothes& in)
{
	c.Oval(x, y, 4, 3.8f, in.main);
	c.Oval(x - 0.6f, y - 1.4f, 1.6f, 1, in.light);
	c.Box(x - 3, y + 2, x + 1, y + 3, in.dark);
}


// The boxer
void
draw_bull(Canvas& c, Frame frame, const Clothes& in)
{
	if (frame == kDown) {
		c.Oval(13, 25, 10, 4.5f, kBrown);
		c.Box(11, 22, 16, 28, kWhite);
		c.Oval(24, 25, 5, 4, kBrown);
		c.Oval(27, 26, 2.5f, 2, kPink);
		c.Line(22, 21, 20, 18, 2, kWhite);
		c.Line(26, 21, 28, 18, 2, kWhite);
		c.Oval(6, 28, 3, 2.4f, in.main);
		c.Box(24, 24, 25, 24, kNight);
		return;
	}
	const Pose pose = pose_of(frame, 2, -1, -2, 2);
	const float x = pose.lean;
	const float step = pose.step;
	c.Line(12, 24, 11 - step, 28, 4, kDarkBrown);
	c.Line(19, 24, 20 + step, 28, 4, kDarkBrown);
	c.Oval(15 + x, 18, 8.5f, 7, kBrown);
	c.Box(9 + x, 22, 21 + x, 25, kWhite);
	c.Box(9 + x, 22, 21 + x, 22, in.dark);
	c.Oval(17 + x, 9, 6, 5, kBrown);
	c.Line(12 + x, 6, 9 + x, 2, 2.2f, kWhite);
	c.Line(21 + x, 6, 24 + x, 2, 2.2f, kWhite);
	c.Oval(20 + x, 11, 4, 2.8f, kPink);
	c.Dot(20 + x, 11, kNight);
	c.Dot(22 + x, 11, kNight);
	for (int i = 16; i <= 20; i += 4) {
		c.Dot(i + x, 7, frame == kHit ? kNight : kWhite);
		c.Dot(i + x, 8, kNight);
	}
	switch (frame) {
		case kStrike:
			draw_glove(c, 9, 18, in);
			draw_glove(c, 27, 14, in);
			break;
		case kReady:
			draw_glove(c, 25, 15, in);
			draw_glove(c, 13, 17, in);
			break;
		case kHit:
			draw_glove(c, 5, 20, in);
			draw_glove(c, 22, 22, in);
			break;
		default:
			draw_glove(c, 7, 18, in);
			draw_glove(c, 25, 17, in);
			break;
	}
}


// Small and round, with a hat that is too large
void
draw_wizard(Canvas& c, Frame frame, const Clothes& in)
{
	if (frame == kDown) {
		c.Shape({ { 5, 29 }, { 27, 29 }, { 23, 25 }, { 9, 25 } }, in.dark);
		c.Shape({ { 8, 26 }, { 24, 26 }, { 18, 19 }, { 9, 15 } }, in.main);
		c.Box(7, 25, 25, 26, in.light);
		c.Dot(15, 22, kYellow);
		c.Dot(18, 24, kYellow);
		return;
	}
	const Pose pose = pose_of(frame, 1, 0, -2, 1);
	const float x = pose.lean;
	const float step = pose.step;
	c.Oval(12 - step, 29, 3, 1.6f, kDarkBrown);
	c.Oval(20 + step, 29, 3, 1.6f, kDarkBrown);
	c.Oval(15 + x, 22, 8.5f, 7, in.main);
	c.Oval(12 + x, 24, 4, 4, in.dark);
	c.Oval(17 + x, 15, 5.5f, 4, kSkin);
	c.Shape({ { 11 + x, 17 }, { 23 + x, 17 }, { 21 + x, 23 }, { 16 + x, 27 } },
		kWhite);
	c.Oval(20 + x, 16.5f, 1.6f, 1.5f, kPink);
	c.Box(17 + x, 13, 17 + x, 14, kNight);
	c.Box(21 + x, 13, 21 + x, 14, kNight);
	c.Shape({ { 7 + x, 12 }, { 25 + x, 12 }, { 17 + x, 4 }, { 7 + x, 1 } },
		in.main);
	c.Shape({ { 7 + x, 1 }, { 12 + x, 3 }, { 10 + x, 12 }, { 8 + x, 12 } },
		in.dark);
	c.Box(4 + x, 11, 27 + x, 12, in.light);
	c.Dot(14 + x, 8, kYellow);
	c.Dot(18 + x, 9, kYellow);
	c.Dot(13 + x, 5, kYellow);
	if (frame == kReady) {
		c.Line(21, 20, 25, 7, 2.6f, in.main);
		c.Oval(26, 5, 3, 3, kIce);
		c.Dot(25, 4, kWhite);
	} else if (frame == kStrike) {
		c.Line(21, 20, 26, 19, 2.6f, in.main);
		c.Oval(28, 18, 3, 3, kYellow);
		c.Dot(27, 17, kWhite);
	} else if (frame != kHit) {
		c.Line(21, 20, 25, 22, 2.6f, in.main);
		c.Oval(26, 21, 2.4f, 2.4f, kIce);
		c.Dot(25, 20, kWhite);
	}
}


// Floats on its tail, and looks with one eye
void
draw_genie(Canvas& c, Frame frame, const Clothes& in)
{
	if (frame == kDown) {
		c.Oval(16, 27, 7, 3, kYellow);
		c.Line(22, 26, 28, 23, 2.4f, kYellow);
		c.Box(13, 22, 18, 23, kOrange);
		c.Line(9, 27, 6, 24, 1.6f, kOrange);
		c.Oval(15, 17, 2.4f, 2, in.light);
		c.Oval(18, 12, 1.8f, 1.8f, in.light);
		c.Oval(15, 8, 1.2f, 1.2f, in.light);
		return;
	}
	float x = 0;
	float y = 0;
	switch (frame) {
		case kWalkOne:
			x = 1;
			y = -1;
			break;
		case kWalkTwo:
			x = 1;
			y = 1;
			break;
		case kReady:
			y = -2;
			break;
		case kStrike:
			x = 2;
			break;
		case kHit:
			x = -3;
			break;
		default:
			break;
	}
	c.Line(15 + x, 20 + y, 11, 25 + y, 6, in.main);
	c.Line(11, 25 + y, 16, 28, 3.6f, in.dark);
	c.Line(16, 28, 20, 28, 1.8f, in.dark);
	c.Oval(15 + x, 18 + y, 6, 5.5f, in.main);
	c.Box(10 + x, 21 + y, 20 + x, 22 + y, kYellow);
	c.Line(12 + x, 4 + y, 8 + x, 2 + y, 2.2f, kNight);
	c.Oval(16 + x, 9 + y, 6.5f, 6, in.main);
	c.Oval(12 + x, 7 + y, 2, 2.4f, in.light);
	c.Oval(18 + x, 9 + y, 3.6f, 3.2f, kWhite);
	if (frame == kHit)
		c.Box(15 + x, 9 + y, 21 + x, 9 + y, kNight);
	else
		c.Box(19 + x, 8 + y, 20 + x, 10 + y, kNight);
	c.Oval(10 + x, 12 + y, 1.2f, 1.4f, kYellow);
	if (frame == kReady || frame == kStrike) {
		const float handY = frame == kReady ? 6 : 16;
		const float handX = frame == kReady ? 25 : 28;
		c.Line(20 + x, 16 + y, handX, handY, 3, in.main);
		c.Line(10 + x, 16 + y, 5 + x, handY, 3, in.main);
		c.Oval(handX, handY, 1.8f, 1.8f, in.light);
		c.Oval(5 + x, handY, 1.8f, 1.8f, in.light);
	} else {
		c.Line(10 + x, 16 + y, 19 + x, 18 + y, 2.8f, in.light);
		c.Line(21 + x, 16 + y, 12 + x, 18 + y, 2.8f, in.light);
	}
}


// The little one, with a club that is larger than itself
void
draw_gremlin(Canvas& c, Frame frame, const Clothes& in)
{
	if (frame == kDown) {
		c.Oval(12, 26, 6, 3, in.main);
		c.Oval(20, 25, 4.5f, 3.6f, kGreen);
		c.Box(17, 21, 23, 22, in.main);
		c.Line(17, 22, 14, 19, 2.6f, kGreen);
		c.Line(23, 22, 27, 19, 2.6f, kGreen);
		c.Line(3, 29, 9, 29, 2, kBrown);
		c.Dot(19, 25, kNight);
		c.Dot(22, 25, kNight);
		return;
	}
	const Pose pose = pose_of(frame, 2, 0, -2, 2);
	const float x = pose.lean;
	const float step = pose.step;
	Point end = { 5, 8 };
	Point hand = { 10, 22 };
	if (frame == kReady) {
		end = { 6, 5 };
		hand = { 12, 19 };
	} else if (frame == kStrike) {
		end = { 30, 24 };
		hand = { 20, 21 };
	}
	const Point thick = { (hand.x + 3 * end.x) / 4, (hand.y + 3 * end.y) / 4 };
	c.Line(hand.x, hand.y, end.x, end.y, 2.4f, kBrown);
	c.Line(thick.x, thick.y, end.x, end.y, 5, kBrown);
	c.Dot(end.x, end.y + 1, kSteel);
	c.Dot(thick.x, thick.y, kSteel);
	c.Line(13, 26, 12 - step, 29, 2.6f, kDarkGreen);
	c.Line(18, 26, 19 + step, 29, 2.6f, kDarkGreen);
	c.Oval(15.5f + x, 24, 4.5f, 4, in.main);
	c.Box(12 + x, 25, 18 + x, 25, kYellow);
	c.Shape({ { 12 + x, 18 }, { 4 + x, 12 }, { 12 + x, 14 } }, kGreen);
	c.Shape({ { 20 + x, 18 }, { 28 + x, 12 }, { 20 + x, 14 } }, kGreen);
	c.Oval(16 + x, 17, 5.5f, 4.6f, kGreen);
	c.Oval(13 + x, 18, 2, 3, kDarkGreen);
	c.Shape({ { 11 + x, 14 }, { 21 + x, 14 }, { 17 + x, 9 }, { 12 + x, 11 } },
		in.main);
	c.Box(11 + x, 13, 22 + x, 13, in.dark);
	const uint32_t eyes = frame == kHit ? kNight : kYellow;
	c.Box(15 + x, 15, 16 + x, 16, eyes);
	c.Box(19 + x, 15, 20 + x, 16, eyes);
	c.Dot(16 + x, 16, kNight);
	c.Dot(20 + x, 16, kNight);
	c.Box(16 + x, 19, 20 + x, 19, kNight);
	c.Dot(17 + x, 19, kWhite);
	c.Dot(19 + x, 19, kWhite);
	c.Oval(hand.x, hand.y, 1.8f, 1.8f, kGreen);
}


void
draw_fighter(Canvas& c, int kind, Frame frame, const Clothes& in)
{
	switch (kind) {
		case BattleGame::kRobot:
			draw_robot(c, frame, in);
			break;
		case BattleGame::kBull:
			draw_bull(c, frame, in);
			break;
		case BattleGame::kWizard:
			draw_wizard(c, frame, in);
			break;
		case BattleGame::kGenie:
			draw_genie(c, frame, in);
			break;
		default:
			draw_gremlin(c, frame, in);
			break;
	}
}


// The part of a fighter that a piece shows: the middle and half its side
struct Portrait {
	float			x;
	float			y;
	float			half;
};

const Portrait kPortraits[BattleGame::kKindCount] = {
	{ 15.5f, 8, 11 }, { 17, 9, 11 }, { 16, 11.5f, 14 }, { 15.5f, 9.5f, 10 },
	{ 16.5f, 16, 12.5f }
};


// #pragma mark - the signs


// Lines through these points, in a square of 24 units; `closed` goes back to
// the first one.
struct Stroke {
	std::vector<Point>	points;
	bool				closed;
};


std::vector<Stroke>
strokes_of(Sign sign)
{
	switch (sign) {
		case kSignMove:
			return { { { { 12, 3 }, { 12, 21 } }, false },
				{ { { 3, 12 }, { 21, 12 } }, false },
				{ { { 9, 6 }, { 12, 3 }, { 15, 6 } }, false },
				{ { { 9, 18 }, { 12, 21 }, { 15, 18 } }, false },
				{ { { 6, 9 }, { 3, 12 }, { 6, 15 } }, false },
				{ { { 18, 9 }, { 21, 12 }, { 18, 15 } }, false } };
		case kSignPunch:
			return { { { { 7, 4 }, { 15, 4 }, { 19, 8 }, { 19, 12 },
					{ 16, 16 }, { 16, 20 }, { 8, 20 }, { 8, 16 }, { 4, 12 },
					{ 4, 7 } }, true },
				{ { { 8, 16 }, { 16, 16 } }, false },
				{ { { 9, 8 }, { 9, 11 }, { 13, 11 } }, false } };
		case kSignHead:
			return { { { { 4, 9 }, { 20, 9 }, { 20, 20 }, { 4, 20 } }, true },
				{ { { 12, 9 }, { 12, 4 } }, false },
				{ { { 9, 14 }, { 9, 15 } }, false },
				{ { { 15, 14 }, { 15, 15 } }, false } };
		case kSignArm:
			return { { { { 4, 20 }, { 10, 10 }, { 16, 9 } }, false },
				{ { { 20, 5 }, { 16, 6 }, { 16, 12 }, { 20, 13 } }, false },
				{ { { 3, 3 }, { 8, 5 } }, false },
				{ { { 14, 20 }, { 19, 18 } }, false } };
		case kSignRepair:
			return { { { { 9, 4 }, { 15, 4 }, { 15, 9 }, { 20, 9 },
				{ 20, 15 }, { 15, 15 }, { 15, 20 }, { 9, 20 }, { 9, 15 },
				{ 4, 15 }, { 4, 9 }, { 9, 9 } }, true } };
		case kSignFury:
			return { { { { 13, 6 }, { 18, 6 }, { 21, 9 }, { 21, 15 },
					{ 18, 18 }, { 13, 18 }, { 11, 15 }, { 11, 9 } }, true },
				{ { { 3, 7 }, { 7, 7 } }, false },
				{ { { 2, 12 }, { 7, 12 } }, false },
				{ { { 3, 17 }, { 7, 17 } }, false } };
		case kSignShotgun:
			return { { { { 21, 8 }, { 8, 8 }, { 3, 13 }, { 3, 18 },
					{ 10, 12 }, { 21, 12 } }, true },
				{ { { 12, 12 }, { 11, 16 }, { 8, 15 } }, false } };
		case kSignSlow:
			return { { { { 5, 5 }, { 12, 11 }, { 19, 5 } }, false },
				{ { { 5, 13 }, { 12, 19 }, { 19, 13 } }, false } };
		case kSignSpeed:
			return { { { { 5, 11 }, { 12, 5 }, { 19, 11 } }, false },
				{ { { 5, 19 }, { 12, 13 }, { 19, 19 } }, false } };
		case kSignZap:
			return { { { { 13, 3 }, { 5, 14 }, { 11, 14 }, { 10, 21 },
				{ 18, 10 }, { 12, 10 } }, true } };
		case kSignFire:
			return { { { { 12, 3 }, { 15, 8 }, { 18, 12 }, { 18, 16 },
				{ 15, 20 }, { 9, 20 }, { 6, 16 }, { 6, 12 }, { 8.5f, 8 },
				{ 10, 11 }, { 12, 8 } }, true } };
		case kSignPoison:
			return { { { { 12, 3 }, { 16, 9 }, { 18, 14 }, { 16, 19 },
					{ 12, 21 }, { 8, 19 }, { 6, 14 }, { 8, 9 } }, true },
				{ { { 9, 14 }, { 12, 17 } }, false } };
		case kSignSwap:
			return { { { { 4, 8 }, { 18, 8 }, { 14, 4 } }, false },
				{ { { 20, 16 }, { 6, 16 }, { 10, 20 } }, false } };
		case kSignStar:
			return { { { { 12, 3 }, { 14.6f, 9 }, { 21, 9.6f }, { 16, 14 },
				{ 17.6f, 20.4f }, { 12, 17 }, { 6.4f, 20.4f }, { 8, 14 },
				{ 3, 9.6f }, { 9.4f, 9 } }, true } };
		case kSignHeart:
			return { { { { 12, 20 }, { 4, 12 }, { 4, 8 }, { 6, 5 }, { 9, 5 },
				{ 12, 8 }, { 15, 5 }, { 18, 5 }, { 20, 8 }, { 20, 12 } },
				true } };
		case kSignPurify:
			return { { { { 12, 3 }, { 14, 10 }, { 21, 12 }, { 14, 14 },
				{ 12, 21 }, { 10, 14 }, { 3, 12 }, { 10, 10 } }, true } };
		case kSignDrain:
			return { { { { 20, 4 }, { 9, 15 } }, false },
				{ { { 9, 8 }, { 9, 15 }, { 16, 15 } }, false },
				{ { { 4, 13 }, { 4, 20 }, { 11, 20 } }, false } };
		case kSignBat:
			return { { { { 4, 21 }, { 3, 18 }, { 13, 6 }, { 17, 3 },
				{ 21, 5 }, { 20, 10 }, { 16, 13 }, { 6, 21 } }, true } };
		case kSignBazooka:
			return { { { { 5, 9 }, { 15, 9 }, { 21, 12 }, { 15, 15 },
					{ 5, 15 } }, true },
				{ { { 5, 9 }, { 2, 5 } }, false },
				{ { { 5, 15 }, { 2, 19 } }, false } };
		case kSignDynamite:
			return { { { { 6, 11 }, { 16, 11 }, { 16, 21 }, { 6, 21 } },
					true },
				{ { { 11, 11 }, { 11, 11 }, { 12, 6 }, { 17, 6 } }, false },
				{ { { 20, 3 }, { 21, 3 } }, false },
				{ { { 6, 16 }, { 16, 16 } }, false } };
		default:
			return { { { { 12, 7 }, { 12, 12 }, { 15, 14 } }, false } };
	}
}


void
draw_strokes(Canvas& c, Sign sign, uint32_t inside, uint32_t color)
{
	if (sign == kSignWait) {
		if (inside != 0)
			c.Oval(12, 12, 9, 9, inside);
		c.Ring(12, 12, 8.5f, 2, color);
	}
	const std::vector<Stroke> strokes = strokes_of(sign);
	for (size_t i = 0; i < strokes.size(); i++) {
		const std::vector<Point>& points = strokes[i].points;
		if (strokes[i].closed && inside != 0)
			c.Shape(points, inside);
		const size_t count = strokes[i].closed ? points.size()
			: points.size() - 1;
		for (size_t j = 0; j < count; j++) {
			const Point& to = points[(j + 1) % points.size()];
			c.Line(points[j].x, points[j].y, to.x, to.y, 2, color);
		}
	}
}


// Inside, and the lines
const uint32_t kSignColors[kSignCount][2] = {
	{ kYellow, 0xfffff4c0 },		// move
	{ 0xffde282c, 0xffffb0a8 },		// punch
	{ kSteel, 0xff505a70 },			// head
	{ kSteel, kSteel },				// arm
	{ 0xff46a758, kWhite },			// repair
	{ 0xffde282c, kYellow },		// fury
	{ kBrown, kSteel },				// shotgun
	{ kIce, kIce },					// slow
	{ kYellow, kWhite },			// zap
	{ kOrange, kYellow },			// fire
	{ kGreen, 0xffc8f0a0 },			// poison
	{ kPink, kPink },				// change sides
	{ kYellow, kWhite },			// star
	{ 0xffe83040, 0xffffb0b8 },		// heart
	{ kIce, kWhite },				// purify
	{ kPink, kPink },				// drain
	{ kBrown, 0xffd09058 },			// bat
	{ kGreen, kSteel },				// bazooka
	{ 0xffde282c, kYellow },		// dynamite
	{ kGreen, kGreen },				// speed
	{ 0xff505a70, kWhite }			// wait
};


}	// namespace


Sign
sign_for(int kind, int action)
{
	static const Sign kSigns[BattleGame::kKindCount][4] = {
		{ kSignPunch, kSignHead, kSignArm, kSignRepair },
		{ kSignPunch, kSignFury, kSignShotgun, kSignSlow },
		{ kSignZap, kSignFire, kSignPoison, kSignSwap },
		{ kSignStar, kSignHeart, kSignPurify, kSignDrain },
		{ kSignBat, kSignBazooka, kSignDynamite, kSignSpeed }
	};
	if (action == BattleGame::kMove)
		return kSignMove;
	if (action == BattleGame::kWait)
		return kSignWait;
	return kSigns[kind][action - 1];
}


Pixels
draw_figure(int kind, Frame frame, int player, bool flipped, int side)
{
	Canvas canvas(kGrid, 1);
	draw_fighter(canvas, kind, frame, kClothes[player]);
	canvas.Edge(1);
	if (flipped) {
		for (int y = 0; y < kGrid; y++) {
			for (int x = 0; x < kGrid / 2; x++)
				std::swap(canvas.At(x, y), canvas.At(kGrid - 1 - x, y));
		}
	}
	return canvas.Finish(side);
}


Pixels
draw_piece(int kind, int player, int side)
{
	static const uint32_t kPieces[2][2] = {
		{ 0xfff2777b, 0xffd63b40 }, { 0xff4aa6ff, 0xff0074e4 }
	};
	const int size = side * kSmooth;
	const Portrait& portrait = kPortraits[kind];
	Canvas fighter(size, size / (2 * portrait.half),
		portrait.x - portrait.half, portrait.y - portrait.half);
	draw_fighter(fighter, kind, kIdle, kind == BattleGame::kGenie
		? kGenieClothes[player] : kPieceClothes[player]);
	fighter.Edge(0.8f);

	Canvas piece(size, 1);
	const float middle = size / 2.0f;
	for (int y = 0; y < size; y++) {
		const uint32_t color = mix(kPieces[player][0], kPieces[player][1],
			(float)y / size);
		for (int x = 0; x < size; x++) {
			const float away = hypotf(x + 0.5f - middle, y + 0.5f - middle);
			if (away > middle)
				continue;
			piece.At(x, y) = color;
			// The edge of the piece stays free.
			if (away < middle - kSmooth && fighter.At(x, y) != 0)
				piece.At(x, y) = fighter.At(x, y);
		}
	}
	return piece.Finish(side);
}


Pixels
draw_sign(Sign sign, uint32_t color, int side)
{
	Canvas canvas(side * kSmooth, side * kSmooth / 24.0f);
	draw_strokes(canvas, sign, 0, color);
	return canvas.Finish(side);
}


Pixels
draw_flying_sign(Sign sign, bool old, int side)
{
	const int size = old ? 26 : side * kSmooth;
	Canvas canvas(size, size / 26.0f, -1, -1);
	draw_strokes(canvas, sign, kSignColors[sign][0], kSignColors[sign][1]);
	canvas.Edge(1);
	return canvas.Finish(side);
}


Pixels
draw_button(Sign sign, bool pressed, int side)
{
	Canvas mark(kGrid, 1, -4, -4);
	draw_strokes(mark, sign, kSignColors[sign][0], kSignColors[sign][1]);
	mark.Edge(1);

	Canvas button(kGrid, 1);
	for (int y = 0; y < kGrid; y++) {
		for (int x = 0; x < kGrid; x++) {
			// Four steps of steel blue, from the left top on
			const int step = (x + y) * 4 / (2 * kGrid);
			uint32_t color = mix(0xffa8bce0, 0xff4868a8, step / 3.0f);
			if (x == 0 || y == 0)
				color = pressed ? 0xff283860 : 0xffe8f0ff;
			if (x == kGrid - 1 || y == kGrid - 1)
				color = pressed ? 0xffe8f0ff : 0xff283860;
			const bool inside = x > 0 && y > 0 && x < kGrid - 1
				&& y < kGrid - 1;
			const uint32_t over = mark.At(x, y);
			if (inside && over != 0)
				color = over;
			else if (inside && pressed)
				color = mix(color, kNight, 0.55f);
			button.At(x, y) = color;
		}
	}
	return button.Finish(side);
}


}	// namespace BattlePictures
