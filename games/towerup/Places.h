/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Where people can be in the rooms. Written by art/rooms.py.
 */
#ifndef PLACES_H
#define PLACES_H


enum Doing {
	kStand, kHold, kTalk, kWork, kBack, kSit, kFront
};


// x and y in meters from the left and the front of the room. "side": -1 left, 1
// right, 0 to us, 2 away from us. What is below "low" is behind a counter.
struct Place {
	float	x;
	float	y;
	Doing	doing;
	int		side;
	float	low;
	bool	staff;
	float	z;
};


static const Place kLobbyPlaces[] = {
	{ 5.8f, 3.4f, kStand, 0, 1.07f, true, 0.0f }
};

static const Place kHomeSmallPlaces[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMediumPlaces[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeLargePlaces[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOfficePlaces[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSinglePlaces[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDoublePlaces[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSuitePlaces[] = {
	{ 4.9f, 2.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.85f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 1.3f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kFastFoodPlaces[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kCoffeeBarPlaces[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kRestaurantPlaces[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kShopPlaces[] = {
	{ 6.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.2f, 1.7f, kHold, -1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kCinemaPlaces[] = {
	{ 5.48f, 0.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.48f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.23f, 0.95f, kSit, -1, 0.0f, false, 0.42f },
	{ 7.23f, 1.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 8.98f, 0.95f, kSit, -1, 0.0f, false, 0.84f },
	{ 8.98f, 1.85f, kSit, -1, 0.0f, false, 0.84f },
	{ 10.73f, 0.95f, kSit, -1, 0.0f, false, 1.26f },
	{ 10.73f, 1.85f, kSit, -1, 0.0f, false, 1.26f },
	{ 12.48f, 0.95f, kSit, -1, 0.0f, false, 1.68f },
	{ 12.48f, 1.85f, kSit, -1, 0.0f, false, 1.68f },
	{ 14.23f, 0.95f, kSit, -1, 0.0f, false, 2.1f },
	{ 14.23f, 1.85f, kSit, -1, 0.0f, false, 2.1f }
};

static const Place kPartyHallPlaces[] = {
	{ 5.15f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.65f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.75f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 12.25f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 14.35f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 16.85f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 9.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 13.0f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 14.1f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.9f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 3.1f, 2.0f, kTalk, 1, 0.0f, true, 0.45f }
};

static const Place kHousekeepingPlaces[] = {
	{ 1.6f, 2.5f, kBack, 2, 0.0f, true, 0.0f },
	{ 4.7f, 1.8f, kStand, 1, 0.0f, true, 0.0f },
	{ 3.4f, 1.5f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kSecurityPlaces[] = {
	{ 3.0f, 2.3f, kBack, 2, 0.0f, true, 0.0f },
	{ 5.2f, 1.6f, kStand, -1, 0.0f, true, 0.0f },
	{ 6.6f, 1.8f, kStand, 0, 0.0f, true, 0.0f }
};

static const Place kMedicalPlaces[] = {
	{ 1.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.35f, 1.6f, kWork, 1, 0.0f, true, 0.0f },
	{ 4.1f, 3.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.5f, 3.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 9.0f, 1.4f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRecyclingPlaces[] = {
	{ 5.1f, 1.4f, kWork, 1, 0.0f, true, 0.0f },
	{ 1.6f, 1.7f, kBack, 2, 0.0f, true, 0.0f }
};

static const Place kMetroPlaces[] = {
	{ 2.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 4.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 1.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f },
	{ 8.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 10.4f, 2.8f, kHold, 1, 0.0f, false, 1.05f },
	{ 7.1f, 2.8f, kStand, -1, 0.0f, false, 1.05f },
	{ 14.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 16.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 13.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f },
	{ 20.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 22.4f, 2.8f, kHold, 1, 0.0f, false, 1.05f },
	{ 19.1f, 2.8f, kStand, -1, 0.0f, false, 1.05f },
	{ 26.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 28.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 25.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f }
};

static const Place kRoofGardenPlaces[] = {
	{ 4.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 5.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.6f, 1.6f, kTalk, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kTalk, -1, 0.0f, false, 0.0f },
	{ 7.6f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kCrownPlaces[] = {
	{ 2.5f, 1.6f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.4f, 1.6f, kStand, 1, 0.0f, false, 0.0f },
	{ 9.6f, 1.6f, kStand, -1, 0.0f, false, 0.0f },
	{ 11.5f, 1.6f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kTramStopPlaces[] = {
	{ 5.8f, 3.4f, kFront, 0, 0.0f, false, 0.28f },
	{ 8.6f, 3.0f, kHold, -1, 0.0f, false, 0.28f },
	{ 9.4f, 3.0f, kStand, -1, 0.0f, false, 0.28f }
};


#endif	// PLACES_H
