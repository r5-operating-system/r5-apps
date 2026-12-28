/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Follows a person: the middle of the view goes to where he or she is.
 */


#include "Chase.h"

#include <algorithm>
#include <math.h>


// Pixels for a meter. From further away it comes closer.
static const float kSeesPeople = 40;
static const float kNearPeople = 60;


bool
place_in(const World& world, int id, float& x, float& floor)
{
	const Pet* const pet = world.FindPet(id);
	if (pet != NULL) {
		if (pet->out)
			return place_in(world, pet->person, x, floor);
		const Room* const home = world.FindRoom(pet->room);
		if (home == NULL)
			return false;
		x = home->x + home->Cells() / 2.0f;
		floor = home->floor;
		return true;
	}
	const Person* const person = world.FindPerson(id);
	if (person == NULL || person->state == kOutside)
		return false;
	x = person->x;
	floor = person->floor;
	if (person->state == kInside) {
		const Room* const room = world.FindRoom(person->toRoom);
		if (room != NULL) {
			x = room->x + room->Cells() / 2.0f;
			floor = room->floor;
		}
	} else if (person->state == kRiding) {
		for (const auto& pair : world.Lifts()) {
			const Lift& lift = pair.second;
			for (const Car& car : lift.cars) {
				if (std::find(car.riders.begin(), car.riders.end(), id)
						== car.riders.end()) {
					continue;
				}
				x = lift.x + lift_type(lift.kind).cells / 2.0f;
				floor = car.at;
				return true;
			}
		}
	}
	return true;
}


void
Chase::Start(float zoom, float scale)
{
	fZoom = zoom < kSeesPeople * scale ? kNearPeople * scale : zoom;
}


void
Chase::Step(View& view, float x, float floor, int width, int height,
	float near)
{
	// The middle, which stays the same when only the zoom changes
	float middleX = view.x + width / 2.0f / view.zoom;
	float middleFloor = view.floor + height / 2.0f / view.zoom / kFloorMeters;
	middleX += (x - middleX) * near;
	middleFloor += (floor + 0.4f - middleFloor) * near;
	if (fZoom > 0) {
		view.zoom *= powf(fZoom / view.zoom, near);
		if (fabsf(fZoom / view.zoom - 1) < 0.002f) {
			view.zoom = fZoom;
			fZoom = 0;
		}
	}
	view.x = middleX - width / 2.0f / view.zoom;
	view.floor = middleFloor - height / 2.0f / view.zoom / kFloorMeters;
}
