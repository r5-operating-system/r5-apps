/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Draws scaled pictures over each other, on all processors. No Haiku
 * headers. Colors are 32 bits: blue, green, red, alpha, as B_RGBA32; in a
 * Picture with alpha the color is multiplied by it.
 */
#ifndef CANVAS_H
#define CANVAS_H


#include <stdint.h>

#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>


// A picture at its size, and at a half, a quarter and so on
struct Picture {
	struct Level {
		int						width;
		int						height;
		std::vector<uint32_t>	pixels;
	};

	bool				cut;		// parts of it let through what is behind
	float				width;		// of the whole picture, not of a level
	float				height;
	int					finest;		// the size of levels[0]: 0 full, 1 half...
	std::vector<Level>	levels;

	size_t				Bytes() const;
};

typedef std::shared_ptr<const Picture> PictureRef;

// `pixels` with the alpha apart, as a translator gives them. Sizes above
// `finest` are left out; `scale` is how much smaller than the whole picture
// these pixels are, as a power of 2.
PictureRef		make_picture(const uint32_t* pixels, int width, int height,
					int bytesPerRow, bool cut, int scale, int finest);


struct Frame {
	float				left;
	float				top;
	float				right;
	float				bottom;

	bool				operator==(const Frame& other) const
							{ return left == other.left && top == other.top
								&& right == other.right
								&& bottom == other.bottom; }
};


enum ItemKind {
	kDrawPicture = 0,
	kDrawFill,			// `color`, to `color2` at the lower edge
	kDrawGlow,			// round: `color` in the middle, nothing at the edge
	kDrawFrame			// a line of `size` pixels along the inside
};


struct Item {
	ItemKind	kind;
	Frame		to;			// in pixels of the canvas
	Frame		from;		// in the picture, in its own pixels
	PictureRef	picture;
	PictureRef	second;		// fades over the first, for `mix`
	float		mix;		// 0 to 1
	float		light[3];	// blue, green, red: 1 as it is
	float		alpha;
	bool		mirror;
	uint32_t	color;		// not multiplied by its alpha
	uint32_t	color2;
	float		size;

				Item();
	bool		operator==(const Item& other) const;
};


class Canvas {
public:
								// `threads` beside the caller; -1: one for each
								// processor
								Canvas(int threads = -1);
								~Canvas();

			// The pixels are the caller's.
			void				SetTarget(uint32_t* pixels, int width,
									int height, int pixelsPerRow);
			// Only within `clip`.
			void				Draw(const std::vector<Item>& items,
									const Frame& clip);
			void				DrawAll(const std::vector<Item>& items);

			// Runs `work` for 0 to count - 1 on all processors.
			void				Run(int count,
									const std::function<void(int)>& work);

private:
								Canvas(const Canvas&);
			Canvas&				operator=(const Canvas&);

			void				_Work();

			uint32_t*			fPixels;
			int					fWidth;
			int					fHeight;
			int					fRow;

			std::vector<std::thread> fThreads;
			std::mutex			fLock;
			std::condition_variable fStart;
			std::condition_variable fDone;
			const std::function<void(int)>* fJob;
			int					fNext;
			int					fCount;
			int					fBusy;
			bool				fQuit;
};


#endif	// CANVAS_H
