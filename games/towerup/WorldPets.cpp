/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The dogs and cats of who live in the tower.
 */


#include <algorithm>

#include "World.h"


// In Person::errand: the dog was out this morning, and this evening
static const int kWalkedEarly = 512;
static const int kWalkedLate = 1024;


Pet*
World::FindPet(int id)
{
	const auto found = fPets.find(id);
	return found == fPets.end() ? NULL : &found->second;
}


const Pet*
World::FindPet(int id) const
{
	return const_cast<World*>(this)->FindPet(id);
}


const Pet*
World::PetIn(int room) const
{
	for (const auto& pair : fPets) {
		if (pair.second.room == room)
			return FindPet(pair.first);
	}
	return NULL;
}


// Of who is at home most, if there is someone
Pet&
World::_AddPet(Room& room)
{
	Pet pet = Pet();
	pet.id = fNextId++;
	pet.look = _Random(kPetLooks);
	pet.name = _Random(1000);
	pet.room = room.id;
	pet.person = room.people[0];
	for (const int id : room.people) {
		const Person& person = *FindPerson(id);
		if (person.kind == kResident && !HasJob(person)) {
			pet.person = id;
			break;
		}
	}
	return fPets[pet.id] = pet;
}


int
World::AddPet(int id, int look)
{
	Room* const room = FindRoom(id);
	if (room == NULL || !is_home(room->kind) || room->people.empty()
		|| PetIn(id) != NULL) {
		return -1;
	}
	Pet& pet = _AddPet(*room);
	pet.look = look;
	return pet.id;
}


void
World::_MayGetPet(Room& room)
{
	static const float kChances[] = { 0.2f, 0.35f, 0.45f };
	if (_Random() < kChances[room.kind - kHomeSmall] && !room.people.empty())
		_AddPet(room);
}


// Each season some who have none get one, also in a tower of before there were
// pets.
void
World::_MorePets()
{
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		if (!is_home(room.kind) || room.state != kUsed || room.people.empty()
			|| room.mood < 0.5f || PetIn(room.id) != NULL
			|| _Random() > 0.06f) {
			continue;
		}
		const Pet& pet = _AddPet(room);
		_Tell(kNewsPet, room.id, pet.person, pet.id);
	}
}


void
World::_ForgetPets(int room)
{
	for (auto at = fPets.begin(); at != fPets.end();) {
		if (at->second.room == room)
			at = fPets.erase(at);
		else
			++at;
	}
}


// In the morning, by who does not have to work, and in the evening
bool
World::_WalksDog(Person& person)
{
	const int minute = Minute();
	const int walk = minute < 600 && (!HasJob(person) || IsWeekend())
		? kWalkedEarly : minute >= 1080 && minute < 1320 ? kWalkedLate : 0;
	if (walk == 0 || (person.errand & walk) != 0)
		return false;
	for (auto& pair : fPets) {
		Pet& pet = pair.second;
		if (pet.person != person.id || pet.look >= kDogLooks)
			continue;
		person.errand |= walk;
		pet.out = true;
		person.until = fTick + 150 + _Random(100);
		_Go(person, -1);
		return true;
	}
	return false;
}


// Of what is new in version 8, after the rest
void
World::_MendMore()
{
	std::set<int> homes;
	for (auto at = fPets.begin(); at != fPets.end();) {
		const Pet& pet = at->second;
		const Room* const room = FindRoom(pet.room);
		const Person* const person = FindPerson(pet.person);
		if (room == NULL || !is_home(room->kind) || person == NULL
			|| person->room != pet.room || pet.look < 0
			|| pet.look >= kPetLooks || pet.name < 0
			|| std::find(room->people.begin(), room->people.end(), pet.person)
				== room->people.end()
			|| !homes.insert(pet.room).second) {
			at = fPets.erase(at);
		} else
			++at;
	}
	fFinds.erase(std::remove_if(fFinds.begin(), fFinds.end(),
		[](const Find& find) {
			return !is_find(find.kind) || find.depth > -1
				|| find.depth < kLowestFloor;
		}), fFinds.end());
	for (Find& find : fFinds)
		find.left = std::max(1, std::min(1000, find.left));
	fPlans.erase(std::remove_if(fPlans.begin(), fPlans.end(),
		[](const Plan& plan) {
			return !CanRemodel(plan.kind) || plan.price < 0
				|| plan.price > FineCost(plan.kind) || plan.look < 0
				|| plan.work == kNewWork || plan.work == kOpeningWork
				|| ((plan.work == kLuxuryWork || plan.work == kStandardWork)
					&& !can_be_fine(plan.kind));
		}), fPlans.end());
	std::set<int> listed;
	for (Plan& plan : fPlans) {
		plan.done = std::max(0, std::min(kFloors * kCells, plan.done));
		for (std::vector<int>* const rooms : { &plan.busy, &plan.rest }) {
			rooms->erase(std::remove_if(rooms->begin(), rooms->end(),
				[&](int id) {
					const Room* const room = FindRoom(id);
					return room == NULL || room->kind != plan.kind
						|| (plan.work != kPaintWork
							&& plan.look >= looks_of(plan.kind,
								IsFineAfter(*room, plan.work)))
						|| !listed.insert(id).second;
				}), rooms->end());
		}
	}
}
