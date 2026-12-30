/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A sheet to draw pictures on by program: smooth ones, and ones in large
 * pixels. No Haiku headers. GamePictures.h puts them on the field.
 */
#ifndef PICTURE_CANVAS_H
#define PICTURE_CANVAS_H


#include <math.h>
#include <stdint.h>

#include <algorithm>
#include <vector>


namespace PictureCanvas {


const int kSmooth = 4;
	// samples of a smooth pixel, in each direction
const uint32_t kNight = 0xff181828;
	// the edge around everything


struct Point {
	float			x;
	float			y;
};


inline uint32_t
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
	std::vector<uint32_t> Finish(int side) const
	{
		std::vector<uint32_t> pixels(side * side, 0);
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


}	// namespace PictureCanvas


#endif	// PICTURE_CANVAS_H
