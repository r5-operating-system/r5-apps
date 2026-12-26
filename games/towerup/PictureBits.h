/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Pictures of rooms, lifts and people for the panels.
 */
#ifndef PICTURE_BITS_H
#define PICTURE_BITS_H


#include "Shelf.h"
#include "World.h"


class BBitmap;


// `width` by `height` pixels, filled by the middle of the room; the caller
// owns it. NULL without the picture.
BBitmap*	room_bitmap(Shelf& shelf, RoomKind kind, int look, int season,
				int width, int height);
BBitmap*	lift_bitmap(Shelf& shelf, LiftKind kind, int width, int height);
// Standing, the upper part
BBitmap*	person_bitmap(Shelf& shelf, int look, int width, int height);


#endif	// PICTURE_BITS_H
