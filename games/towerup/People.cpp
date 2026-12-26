/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Who the people of TowerUp are.
 */


#include "People.h"


template<size_t kCount>
static std::vector<Place>
list_of(const Place (&places)[kCount])
{
	return std::vector<Place>(places, places + kCount);
}


const std::vector<Place>&
places_of(RoomKind kind)
{
	static const std::vector<Place> kNone;
	static const std::vector<Place> kHomes[] = { list_of(kHomeSmallPlaces),
		list_of(kHomeMediumPlaces), list_of(kHomeLargePlaces) };
	static const std::vector<Place> kOffices = list_of(kOfficePlaces);
	static const std::vector<Place> kHotels[] = { list_of(kHotelSinglePlaces),
		list_of(kHotelDoublePlaces), list_of(kHotelSuitePlaces) };
	static const std::vector<Place> kVenues[] = { list_of(kFastFoodPlaces),
		list_of(kCoffeeBarPlaces), list_of(kRestaurantPlaces),
		list_of(kShopPlaces), list_of(kCinemaPlaces),
		list_of(kPartyHallPlaces) };
	static const std::vector<Place> kServices[] = {
		list_of(kHousekeepingPlaces), list_of(kSecurityPlaces),
		list_of(kMedicalPlaces), list_of(kRecyclingPlaces) };
	static const std::vector<Place> kMetros = list_of(kMetroPlaces);
	static const std::vector<Place> kGardens = list_of(kRoofGardenPlaces);
	static const std::vector<Place> kTrams = list_of(kTramStopPlaces);
	static const std::vector<Place> kCrowns = list_of(kCrownPlaces);

	if (is_home(kind))
		return kHomes[kind - kHomeSmall];
	if (is_hotel(kind))
		return kHotels[kind - kHotelSingle];
	if (kind >= kFastFood && kind <= kPartyHall)
		return kVenues[kind - kFastFood];
	if (kind >= kHousekeeping && kind <= kRecycling)
		return kServices[kind - kHousekeeping];
	switch (kind) {
		case kOffice:
			return kOffices;
		case kMetro:
			return kMetros;
		case kRoofGarden:
			return kGardens;
		case kTramStop:
			return kTrams;
		case kCrown:
			return kCrowns;
		default:
			return kNone;
	}
}


int
staff_look(RoomKind kind, int place)
{
	switch (kind) {
		case kFastFood:
			return kCookLook;
		case kRestaurant:
			return place % 2 == 0 ? kCookLook : kWaiterLook;
		case kMedical:
			return kNurseLook;
		case kRecycling:
			return kMechanicLook;
		case kSecurity:
			return kGuardLook;
		case kHousekeeping:
			return kCleanerLook;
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
