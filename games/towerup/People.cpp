/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Who the people of TowerUp are.
 */


#include "People.h"

#include <string.h>


const std::vector<Place>&
places_of(const Room& room)
{
	static const std::vector<Place> kNone;
	static const std::vector<std::vector<std::vector<Place>>> kAll = [] {
		std::vector<std::vector<std::vector<Place>>> all(kRoomKinds);
		for (int i = 0; i < kRoomKinds; i++) {
			const RoomType& type = room_type((RoomKind)i);
			// Those of the finer class come after the usual ones.
			const int usual = type.looks;
			const int looks = usual + (can_be_fine((RoomKind)i)
				? looks_of((RoomKind)i, true) : 0);
			const std::string fine = std::string(type.picture) + "-fine";
			all[i].resize(looks);
			for (const auto& list : kPlaceLists) {
				const int look = list.look + (list.picture == fine ? usual : 0);
				if ((list.picture == fine || strcmp(list.picture,
						type.picture) == 0) && look < looks) {
					all[i][look].assign(list.places, list.places + list.count);
				}
			}
		}
		return all;
	}();
	const RoomKind kind = room.kind;
	const int look = room.look + (room.fine ? room_type(kind).looks : 0);
	return look >= 0 && look < (int)kAll[kind].size() ? kAll[kind][look]
		: kNone;
}


int
staff_look(const Room& room, int place)
{
	switch (room.kind) {
		case kFastFood:
			return kCookLook;
		case kRestaurant:
			return place % 2 == 0 ? kCookLook : kWaiterLook;
		case kMedical:
			return kNurseLook;
		case kRecycling:
		case kMachines:
		case kStorage:
			return kMechanicLook;
		case kSecurity:
			return kGuardLook;
		case kHousekeeping:
			return kCleanerLook;
		case kTheater:
			// Actors; those who play in a concert wear black and white.
			if (room.look == 1)
				return kWaiterLook;
			// fall through
		case kDisco:
		case kLibrary:
		case kConference:
		case kObservatory:
			return (room.id * 3 + place * 7) % kCleanerLook;
		default:
			return kWaiterLook;
	}
}


int
picture_of(Doing doing)
{
	switch (doing) {
		case kStand:
			return 8;
		case kTalk:
			return 9;
		case kHold:
			return 10;
		case kSit:
			return 11;
		case kFront:
			return 12;
		case kWork:
			return 9;
		case kBack:
			return 13;
	}
	return 8;
}


const char*
person_name(const Person& person)
{
	if (!person.ownName.empty())
		return person.ownName.c_str();
	// The guests who come back, in the order of KnownGuest
	static const char* const kKnown[kKnownGuests] = { "Ada Winter",
		"Bas Moreno", "Nora Field" };
	if (person.known > 0 && person.known <= kKnownGuests)
		return kKnown[person.known - 1];
	// In the order of the looks: a name for the first 20, three for each
	static const char* const kNames[][6] = {
		{ "Emma", "Clara", "Julia", "Hanna", "Marie", "Nora" },
		{ "Kofi", "Daniel", "Samuel", "Malik", "Jonas", "Elijah" },
		{ "Mei", "Yuki", "Lin", "Sora", "Hana", "Anh" },
		{ "Lucas", "Thomas", "Pieter", "Martin", "Oscar", "Felix" },
		{ "Amara", "Zola", "Naomi", "Imani", "Grace", "Ada" },
		{ "Kenji", "Wei", "Minh", "Jun", "Hiro", "Tao" },
		{ "Greta", "Ingrid", "Rosa", "Agnes", "Helene", "Wilma" },
		{ "Joseph", "Isaac", "Abel", "George", "Moses", "Henry" },
		{ "Sophie", "Lena", "Iris", "Vera", "Alice", "Eva" },
		{ "Marcus", "Noah", "Idris", "Omar", "Leon", "Theo" },
		{ "Aiko", "Suki", "Jia", "Mina", "Rin", "Lan" },
		{ "Sven", "Erik", "Tim", "Bram", "Paul", "Hugo" },
		{ "Nia", "Zara", "Leila", "Maya", "Eshe", "Ruth" },
		{ "Walter", "Karel", "Albert", "Frank", "Victor", "Arthur" },
		{ "Keiko", "Fumi", "Hua", "Tomo", "Ling", "Michi" },
		{ "Ren", "Akira", "Long", "Ken", "Bao", "Shin" },
		{ "Lotte", "Elise", "Anna", "Fleur", "Mila", "Tess" },
		{ "Tariq", "Ben", "Kai", "Milo", "Jamal", "Ezra" },
		{ "Yui", "Mai", "Kim", "Sana", "Nori", "Xia" },
		{ "Finn", "Max", "Otto", "Emil", "Luca", "Sam" }
	};
	static const int kWithNames = sizeof(kNames) / sizeof(kNames[0]);
	const int look = person.look < kWithNames ? person.look
		: person.look == kCleanerLook || person.look == kNurseLook ? 0 : 3;
	return kNames[look][person.name % 6];
}


const char*
pet_name(const Pet& pet)
{
	if (!pet.ownName.empty())
		return pet.ownName.c_str();
	static const char* const kDogs[] = { "Pip", "Moose", "Biscuit", "Otis",
		"Bella", "Rocky", "Waffle", "Juno", "Banjo", "Daisy", "Hugo", "Noodle",
		"Bruno", "Lola", "Teddy", "Olive" };
	static const char* const kCats[] = { "Miso", "Luna", "Tiger", "Pepper",
		"Cleo", "Mochi", "Felix", "Nala", "Simba", "Olive", "Poppy", "Ziggy" };
	return pet.look < kDogLooks
		? kDogs[pet.name % (sizeof(kDogs) / sizeof(kDogs[0]))]
		: kCats[pet.name % (sizeof(kCats) / sizeof(kCats[0]))];
}
