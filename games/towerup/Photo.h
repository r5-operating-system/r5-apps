/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A picture of the tower to keep.
 */
#ifndef PHOTO_H
#define PHOTO_H


#include <stdint.h>

#include <vector>

#include "Scene.h"


struct PhotoChoice {
	bool		whole;		// the whole tower, or what the player sees
	PhotoLight	light;
};

// What such a picture of `width` by `height` shows. `seen` is what the
// player looks at, `seenWidth` by `seenHeight` pixels large.
View	photo_view(const World& world, bool whole, const View& seen,
			int seenWidth, int seenHeight, int width, int height);

// Draws it with every large picture that it needs, and without signs. The
// world is not changed; it takes a moment.
void	draw_photo(World& world, Shelf& shelf, const View& view,
			PhotoLight light, int width, int height,
			std::vector<uint32_t>& pixels);


#endif	// PHOTO_H
