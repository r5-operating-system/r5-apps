/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A picture of the tower to keep.
 */


#include "Photo.h"

#include <algorithm>


View
photo_view(const World& world, bool whole, const View& seen, int seenWidth,
	int seenHeight, int width, int height)
{
	int left = kCells;
	int right = 0;
	int low = 0;
	int high = 0;
	for (int floor = kLowestFloor; whole && floor <= kHighestFloor; floor++) {
		for (int x = 0; x < kCells; x++) {
			if (!world.HasGround(floor, x) && world.RoomAt(floor, x) == NULL)
				continue;
			left = std::min(left, x);
			right = std::max(right, x + 1);
			low = std::min(low, floor);
			high = std::max(high, floor + 1);
		}
	}
	View view = seen;
	if (left >= right) {
		// As much of it as fits, round the same middle
		view.zoom = seen.zoom * std::min((float)width / seenWidth,
			(float)height / seenHeight);
		view.x = seen.x + (seenWidth / seen.zoom - width / view.zoom) / 2;
		view.floor = seen.floor + (seenHeight / seen.zoom
			- height / view.zoom) / 2 / kFloorMeters;
		return view;
	}
	// Some of the street at both sides, sky above it and ground below
	const float wide = (right - left) * 1.12f;
	const float below = 1 + (high - low) * 0.03f;
	const float tall = (below + (high - low) * 1.1f + 1.5f) * kFloorMeters;
	view.zoom = std::min(width / wide, height / tall);
	view.x = (left + right) / 2.0f - width / view.zoom / 2;
	view.floor = low - below;
	return view;
}


void
draw_photo(World& world, Shelf& shelf, const View& view, PhotoLight light,
	int width, int height, std::vector<uint32_t>& pixels)
{
	pixels.resize((size_t)width * height);
	Canvas canvas;
	Scene scene(shelf);
	scene.SetPhoto(light);
	const Hand hand;
	scene.Remember(world);
	// Again until every large picture that this asks for is there. The shelf
	// leaves out what nobody asked for in a while, so once may not do.
	int before;
	int turns = 0;
	do {
		before = shelf.Changes();
		scene.Build(world, view, width, height, 0, 0, hand);
		shelf.WaitForAll();
	} while (shelf.Changes() != before && ++turns < 10);
	scene.Build(world, view, width, height, 0, 0, hand);
	scene.Draw(canvas, &pixels[0], width);
}
