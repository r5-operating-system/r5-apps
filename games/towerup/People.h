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


// Those who build have sheets of their own, with some more pictures. Their
// looks come after the others.
enum {
	kFirstBuilder = kLooks,
	kBuilders = 4,

	kWorksPicture = 13,		// with the back to us
	kStrikePicture,
	kStruckPicture,
	kWeldPicture,
	kReachPicture,
	kCarryPicture,
	kSignalPicture
};


// Those who clean the windows come after them, with two more pictures.
enum {
	kFirstCleaner = kFirstBuilder + kBuilders,
	kCleaners = 2,

	kWipePicture = kPictures,
	kBucketPicture
};


// The pictures of a dog or a cat, beside each other: a step, and then
enum {
	kPetStands = kStepPictures,
	kPetSits,
	kPetLies
};


const std::vector<Place>&	places_of(const Room& room);
// Who stands at a place for the staff
int							staff_look(const Room& room, int place);
int							picture_of(Doing doing);
// The first name for the number of a person
const char*					person_name(const Person& person);
const char*					pet_name(const Pet& pet);


#endif	// PEOPLE_H
