/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The people of art/figures.py, in the same order, and where they can be in
 * the rooms of art/rooms.py.
 */
#ifndef PEOPLE_H
#define PEOPLE_H


#include <vector>

#include "Places.h"
#include "World.h"


enum {
	kAdultLooks = 16,
	kFirstChild = 16,
	kChildLooks = 4,
	kCleanerLook = 20,
	kGuardLook,
	kNurseLook,
	kMechanicLook,
	kCookLook,
	kWaiterLook,
	kLooks
};

// The pictures of each, beside each other: eight of a step and one for each
// value of Doing
enum {
	kStepPictures = 8,
	kPictures = 14
};


const std::vector<Place>&	places_of(RoomKind kind, int look);
// Who stands at a place for the staff
int							staff_look(RoomKind kind, int place);
int							picture_of(Doing doing);
// The first name for the number of a person
const char*					person_name(const Person& person);


#endif	// PEOPLE_H
