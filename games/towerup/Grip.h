/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Whether the pointer still holds what was pressed. A release can get lost,
 * and app_server also sends a move when only a window changed. Such a move
 * says that no button is down.
 */
#ifndef GRIP_H
#define GRIP_H


#include <algorithm>


class Grip {
public:
	void		Press() { fHeld = true; }
	void		Release() { fHeld = false; }
	// At a move, with the buttons of its message
	bool		Holds(unsigned buttons)
					{ return fHeld = fHeld && buttons != 0; }
	bool		Held() const { return fHeld; }

private:
	bool		fHeld = false;
};


// Where on the ground a point of the map is. Beside the map it is the edge.
struct MapSpot {
	float		cell;
	float		floor;
};

inline MapSpot
map_spot(float x, float y, float width, float height, int cells, int low,
	int top)
{
	x = std::max(0.0f, std::min(width, x));
	y = std::max(0.0f, std::min(height, y));
	return { x / width * cells, top + 1 - y / height * (top - low + 1) };
}


#endif	// GRIP_H
