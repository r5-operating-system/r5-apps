/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Draws scaled pictures over each other, on all processors.
 */


#include "Canvas.h"

#include <math.h>
#include <string.h>

#include <algorithm>


static const uint32_t kPair = 0x00ff00ff;
static const int kBand = 32;
	// lines that a processor draws at a time


size_t
Picture::Bytes() const
{
	size_t bytes = 0;
	for (const Level& level : levels)
		bytes += level.pixels.size() * 4;
	return bytes;
}


// `a` to `b`, for 0 to 256
static inline uint32_t
between(uint32_t a, uint32_t b, uint32_t part)
{
	const uint32_t low = ((a & kPair) * (256 - part) + (b & kPair) * part) >> 8;
	const uint32_t high = ((a >> 8) & kPair) * (256 - part)
		+ ((b >> 8) & kPair) * part;
	return (low & kPair) | (high & ~kPair);
}


static inline uint32_t
times(uint32_t color, uint32_t part)
{
	return (((color & kPair) * part >> 8) & kPair)
		| (((color >> 8) & kPair) * part & ~kPair);
}


PictureRef
make_picture(const uint32_t* pixels, int width, int height, int bytesPerRow,
	bool cut, int scale, int finest)
{
	std::shared_ptr<Picture> picture(new Picture());
	picture->cut = cut;
	picture->width = (float)(width << scale);
	picture->height = (float)(height << scale);
	Picture::Level level;
	level.width = width;
	level.height = height;
	level.pixels.resize((size_t)width * height);
	for (int y = 0; y < height; y++) {
		const uint32_t* const row = (const uint32_t*)((const uint8_t*)pixels
			+ (size_t)y * bytesPerRow);
		uint32_t* const out = &level.pixels[(size_t)y * width];
		for (int x = 0; x < width; x++) {
			const uint32_t alpha = cut ? row[x] >> 24 : 255;
			out[x] = alpha == 255 ? row[x] | 0xff000000
				: (times(row[x], alpha + (alpha >> 7)) & 0xffffff)
					| alpha << 24;
		}
	}
	for (int size = scale; ; size++) {
		const int w = std::max(1, level.width / 2);
		const int h = std::max(1, level.height / 2);
		const bool last = level.width < 4 || level.height < 4;
		Picture::Level next;
		if (!last) {
			next.width = w;
			next.height = h;
			next.pixels.resize((size_t)w * h);
			for (int y = 0; y < h; y++) {
				const uint32_t* const a = &level.pixels[(size_t)2 * y
					* level.width];
				const uint32_t* const b = a + level.width;
				uint32_t* const out = &next.pixels[(size_t)y * w];
				for (int x = 0; x < w; x++) {
					const uint32_t four[] = { a[2 * x], a[2 * x + 1],
						b[2 * x], b[2 * x + 1] };
					uint32_t low = 0x00020002;
					uint32_t high = 0x00020002;
					for (const uint32_t one : four) {
						low += one & kPair;
						high += (one >> 8) & kPair;
					}
					out[x] = ((low >> 2) & kPair)
						| (((high >> 2) & kPair) << 8);
				}
			}
		}
		if (size >= finest || last) {
			if (picture->levels.empty())
				picture->finest = size;
			picture->levels.push_back(Picture::Level());
			std::swap(picture->levels.back(), level);
		}
		if (last)
			break;
		std::swap(level, next);
	}
	return picture;
}


Item::Item()
	:
	kind(kDrawPicture),
	to(),
	from(),
	mix(0),
	light{ 1, 1, 1 },
	alpha(1),
	mirror(false),
	color(0),
	color2(0),
	size(1)
{
}


bool
Item::operator==(const Item& other) const
{
	return kind == other.kind && to == other.to && from == other.from
		&& picture == other.picture && second == other.second
		&& mix == other.mix && light[0] == other.light[0]
		&& light[1] == other.light[1] && light[2] == other.light[2]
		&& alpha == other.alpha && mirror == other.mirror
		&& color == other.color && color2 == other.color2
		&& size == other.size;
}


// #pragma mark -


Canvas::Canvas(int threads)
	:
	fPixels(NULL),
	fWidth(0),
	fHeight(0),
	fRow(0),
	fJob(NULL),
	fNext(0),
	fCount(0),
	fBusy(0),
	fQuit(false)
{
	if (threads < 0) {
		threads = std::min(15,
			(int)std::thread::hardware_concurrency() - 1);
	}
	for (int i = 0; i < threads; i++)
		fThreads.push_back(std::thread(&Canvas::_Work, this));
}


Canvas::~Canvas()
{
	{
		std::unique_lock<std::mutex> locker(fLock);
		fQuit = true;
	}
	fStart.notify_all();
	for (std::thread& thread : fThreads)
		thread.join();
}


void
Canvas::_Work()
{
	std::unique_lock<std::mutex> locker(fLock);
	while (true) {
		while (!fQuit && fNext >= fCount)
			fStart.wait(locker);
		if (fQuit)
			return;
		const int part = fNext++;
		const std::function<void(int)>* const job = fJob;
		fBusy++;
		locker.unlock();
		(*job)(part);
		locker.lock();
		if (--fBusy == 0 && fNext >= fCount)
			fDone.notify_all();
	}
}


void
Canvas::Run(int count, const std::function<void(int)>& work)
{
	std::unique_lock<std::mutex> locker(fLock);
	fJob = &work;
	fNext = 0;
	fCount = count;
	if (count > 1)
		fStart.notify_all();
	while (fNext < fCount) {
		const int part = fNext++;
		fBusy++;
		locker.unlock();
		work(part);
		locker.lock();
		fBusy--;
	}
	while (fBusy > 0)
		fDone.wait(locker);
	fCount = fNext = 0;
	fJob = NULL;
}


void
Canvas::SetTarget(uint32_t* pixels, int width, int height, int pixelsPerRow)
{
	fPixels = pixels;
	fWidth = width;
	fHeight = height;
	fRow = pixelsPerRow;
}


void
Canvas::DrawAll(const std::vector<Item>& items)
{
	const Frame all = { 0, 0, (float)fWidth, (float)fHeight };
	Draw(items, all);
}


namespace {


struct Area {
	int		left;
	int		top;
	int		right;
	int		bottom;
};


// How the pixels of a line are found in one level of a picture, in 65536ths
struct Reader {
	const Picture::Level*	level;
	int64_t					u;		// at the left edge of the item
	int64_t					stepU;
	const uint32_t*			above;
	const uint32_t*			below;
	uint32_t				down;

	void SetUp(const Picture& picture, const Item& item, float left,
		float width)
	{
		const float scale = fabsf(item.from.right - item.from.left) / width;
		// The level of which a pixel is nearest to one on the screen
		int at = (int)floorf(log2f(std::max(0.001f, scale)) + 0.35f)
			- picture.finest;
		at = std::max(0, std::min((int)picture.levels.size() - 1, at));
		level = &picture.levels[at];
		const float size = level->width / picture.width;
		const float step = scale * size;
		stepU = (int64_t)(step * 65536);
		u = (int64_t)((item.from.left * size - left * step + step / 2 - 0.5f)
			* 65536);
	}

	void SetLine(const Picture& picture, const Item& item, float part)
	{
		const float size = level->height / picture.height;
		const float v = (item.from.top + (item.from.bottom - item.from.top)
			* part) * size - 0.5f;
		const int line = (int)floorf(v);
		down = (uint32_t)((v - line) * 256);
		const int last = level->height - 1;
		above = &level->pixels[(size_t)std::max(0, std::min(last, line))
			* level->width];
		below = &level->pixels[(size_t)std::max(0, std::min(last, line + 1))
			* level->width];
	}

	inline uint32_t At(int64_t at) const
	{
		int x = (int)(at >> 16);
		const uint32_t right = (uint32_t)(at >> 8) & 255;
		int next = x + 1;
		const int last = level->width - 1;
		if (x < 0)
			x = 0;
		if (next < 0)
			next = 0;
		if (x > last)
			x = last;
		if (next > last)
			next = last;
		return between(between(above[x], above[next], right),
			between(below[x], below[next], right), down);
	}
};


inline uint32_t
lit(uint32_t color, const uint32_t light[3])
{
	const uint32_t blue = (color & 255) * light[0] >> 8;
	const uint32_t green = (color >> 8 & 255) * light[1] >> 8;
	const uint32_t red = (color >> 16 & 255) * light[2] >> 8;
	return std::min(blue, 255u) | std::min(green, 255u) << 8
		| std::min(red, 255u) << 16 | (color & 0xff000000);
}


// "color" is multiplied by its alpha.
inline uint32_t
over(uint32_t below, uint32_t color)
{
	const uint32_t alpha = color >> 24;
	if (alpha == 255)
		return color;
	if (alpha == 0)
		return below;
	return color + times(below, 256 - alpha - (alpha >> 7));
}


void
draw_picture(const Item& item, const Area& area, uint32_t* pixels, int row)
{
	if (item.picture == NULL)
		return;
	const float width = item.to.right - item.to.left;
	const float height = item.to.bottom - item.to.top;
	const Picture& first = *item.picture;
	const bool blends = item.second != NULL && item.mix > 0;
	const uint32_t mix = (uint32_t)(item.mix * 256);
	const uint32_t alpha = (uint32_t)(item.alpha * 256);
	const bool see = first.cut || alpha < 256;
	uint32_t light[3];
	bool plain = true;
	for (int i = 0; i < 3; i++) {
		light[i] = (uint32_t)(item.light[i] * 256);
		plain = plain && light[i] == 256;
	}
	Reader reader;
	Reader second;
	reader.SetUp(first, item, item.to.left, width);
	if (blends)
		second.SetUp(*item.second, item, item.to.left, width);
	// From the other side
	const int64_t turn = (int64_t)floorf(item.to.left + item.to.right);
	for (int y = area.top; y < area.bottom; y++) {
		const float part = (y + 0.5f - item.to.top) / height;
		reader.SetLine(first, item, part);
		if (blends)
			second.SetLine(*item.second, item, part);
		uint32_t* out = pixels + (size_t)y * row + area.left;
		int64_t from = area.left;
		int way = 1;
		if (item.mirror) {
			from = turn - 1 - area.left;
			way = -1;
		}
		int64_t u = reader.u + reader.stepU * from;
		const int64_t step = reader.stepU * way;
		int64_t u2 = 0;
		int64_t step2 = 0;
		if (blends) {
			u2 = second.u + second.stepU * from;
			step2 = second.stepU * way;
		}
		for (int x = area.left; x < area.right; x++, out++, u += step,
				u2 += step2) {
			uint32_t color = reader.At(u);
			if (blends)
				color = between(color, second.At(u2), mix);
			if (see && color >> 24 == 0)
				continue;
			if (!plain)
				color = lit(color, light);
			if (!see) {
				*out = color | 0xff000000;
				continue;
			}
			if (alpha < 256)
				color = times(color, alpha);
			*out = over(*out, color) | 0xff000000;
		}
	}
}


inline uint32_t
multiplied(uint32_t color, uint32_t alpha)
{
	// alpha: 0 to 256
	return (times(color, alpha) & 0xffffff) | std::min(alpha, 255u) << 24;
}


void
draw_fill(const Item& item, const Area& area, uint32_t* pixels, int row)
{
	const float height = item.to.bottom - item.to.top;
	for (int y = area.top; y < area.bottom; y++) {
		const float part = (y + 0.5f - item.to.top) / height;
		const uint32_t color = between(item.color, item.color2,
			(uint32_t)(std::max(0.0f, std::min(1.0f, part)) * 256));
		const uint32_t alpha = (uint32_t)((color >> 24) / 255.0f * item.alpha
			* 256);
		const uint32_t ready = multiplied(color, alpha);
		uint32_t* const out = pixels + (size_t)y * row;
		if (alpha >= 256)
			std::fill(out + area.left, out + area.right, color | 0xff000000);
		else {
			for (int x = area.left; x < area.right; x++)
				out[x] = over(out[x], ready) | 0xff000000;
		}
	}
}


void
draw_glow(const Item& item, const Area& area, uint32_t* pixels, int row)
{
	const float middleX = (item.to.left + item.to.right) / 2;
	const float middleY = (item.to.top + item.to.bottom) / 2;
	const float halfX = (item.to.right - item.to.left) / 2;
	const float halfY = (item.to.bottom - item.to.top) / 2;
	const float strength = (item.color >> 24) / 255.0f * item.alpha * 256;
	for (int y = area.top; y < area.bottom; y++) {
		const float dy = (y + 0.5f - middleY) / halfY;
		uint32_t* const out = pixels + (size_t)y * row;
		for (int x = area.left; x < area.right; x++) {
			const float dx = (x + 0.5f - middleX) / halfX;
			const float left = 1 - dx * dx - dy * dy;
			if (left <= 0)
				continue;
			// "size" above 1 makes a disk with a soft edge.
			const float part = item.size > 1 ? std::min(1.0f,
				left * item.size) : left * left;
			out[x] = over(out[x], multiplied(item.color,
				(uint32_t)(strength * part))) | 0xff000000;
		}
	}
}


void
draw_item(const Item& item, const Area& clip, uint32_t* pixels, int row)
{
	Area area = {
		std::max(clip.left, (int)floorf(item.to.left + 0.5f)),
		std::max(clip.top, (int)floorf(item.to.top + 0.5f)),
		std::min(clip.right, (int)floorf(item.to.right + 0.5f)),
		std::min(clip.bottom, (int)floorf(item.to.bottom + 0.5f))
	};
	if (area.left >= area.right || area.top >= area.bottom)
		return;
	switch (item.kind) {
		case kDrawPicture:
			draw_picture(item, area, pixels, row);
			break;
		case kDrawFill:
			draw_fill(item, area, pixels, row);
			break;
		case kDrawGlow:
			draw_glow(item, area, pixels, row);
			break;
		case kDrawFrame:
		{
			Item line(item);
			line.kind = kDrawFill;
			line.color2 = line.color;
			const Frame& to = item.to;
			const float w = item.size;
			const Frame sides[] = {
				{ to.left, to.top, to.right, to.top + w },
				{ to.left, to.bottom - w, to.right, to.bottom },
				{ to.left, to.top + w, to.left + w, to.bottom - w },
				{ to.right - w, to.top + w, to.right, to.bottom - w }
			};
			for (const Frame& side : sides) {
				line.to = side;
				draw_item(line, clip, pixels, row);
			}
			break;
		}
	}
}


}	// namespace


void
Canvas::Draw(const std::vector<Item>& items, const Frame& clip)
{
	const Area all = {
		std::max(0, (int)floorf(clip.left)),
		std::max(0, (int)floorf(clip.top)),
		std::min(fWidth, (int)ceilf(clip.right)),
		std::min(fHeight, (int)ceilf(clip.bottom))
	};
	if (all.left >= all.right || all.top >= all.bottom)
		return;
	const int bands = (all.bottom - all.top + kBand - 1) / kBand;
	const std::function<void(int)> work = [&](int band) {
		Area area = all;
		area.top = all.top + band * kBand;
		area.bottom = std::min(all.bottom, area.top + kBand);
		for (const Item& item : items) {
			if (item.to.bottom + 1 < area.top || item.to.top > area.bottom)
				continue;
			draw_item(item, area, fPixels, fRow);
		}
	};
	Run(bands, work);
}
