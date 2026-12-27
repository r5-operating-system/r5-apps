/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower behind the start screen.
 */


#include "DemoTower.h"

#include <vector>

#include "World.h"


// Rooms beside each other, each kind in its turn, until it is full
static void
fill(World& world, int floor, int from, int to,
	const std::vector<RoomKind>& kinds)
{
	size_t next = 0;
	int misses = 0;
	while (misses < (int)kinds.size()) {
		const RoomKind kind = kinds[next++ % kinds.size()];
		const int cells = room_type(kind).cells;
		if (from + cells <= to && world.Build(kind, floor, from) == kBuilt) {
			from += cells;
			misses = 0;
		} else
			misses++;
	}
}


World*
make_demo_tower()
{
	World* const world = new World(1995);
	world->SetMoney(900000000);
	world->SetStars(5);

	// The large tower: 72 cells wide, with the lifts in the middle
	const int left = kDemoLeft;
	const int right = 140;
	const int core = 98;
	const int beside = core + 13;
	world->BuildGround(kLobby, 0, left, right - left);
	for (int floor = 1; floor <= kDemoTop; floor++) {
		const int in = floor > 18 ? 12 : floor > 12 ? 6 : 0;
		world->BuildGround(floor == 15 ? kLobby : kFloor, floor, left + in,
			right - left - 2 * in);
	}
	for (int floor = -1; floor >= -3; floor--)
		world->BuildGround(kFloor, floor, left, right - left);
	world->BuildLift(kNormalLift, 0, kDemoTop, core);
	world->BuildLift(kNormalLift, 0, kDemoTop, core + 2);
	world->BuildLift(kExpressLift, -3, 15, core + 4);
	world->BuildLift(kNormalLift, 0, kDemoTop, core + 7);
	world->BuildLift(kServiceLift, -1, kDemoTop, core + 9);
	for (const int x : { core, core + 2, core + 4, core + 7, core + 9 }) {
		const Lift* const lift = world->LiftAt(0, x);
		for (int i = 0; lift != NULL && i < 5; i++)
			world->AddCar(lift->id);
	}
	world->Build(kEscalator, 0, left + 4);
	world->Build(kEscalator, 0, right - 14);

	static const std::vector<RoomKind> kFloors[] = {
		{ kRestaurant, kShop, kCoffeeBar },
		{ kShop, kPub, kDisco, kFastFood },
		{ kOffice },
		{ kHotelDouble, kHotelSingle },
		{ kHomeLarge, kHomeMedium, kHomeSmall },
		{ kOffice },
		{ kHotelSuite, kHotelDouble, kHotelSingle },
		{ kHomeMedium, kHomeSmall },
		{ kPub, kCoffeeBar, kRestaurant },
		{ kHomeLarge, kHomeSmall }
	};
	world->Build(kCinema, 3, beside);
	world->Build(kPartyHall, 6, left);
	world->Build(kTheater, 8, beside);
	world->Build(kLobbyArt, 0, left + 20, false, NULL, 1);
	world->Build(kLobbyArt, 0, beside + 1, false, NULL, 3);
	for (int floor = 1; floor <= kDemoTop; floor++) {
		if (floor == 15)
			continue;
		const int in = floor > 18 ? 12 : floor > 12 ? 6 : 0;
		const std::vector<RoomKind>& kinds = kFloors[(floor - 1) % 10];
		const bool hall = floor == 6 || floor == 7;
		const bool cinema = floor == 3 || floor == 4;
		const bool theater = floor == 8 || floor == 9;
		fill(*world, floor, left + in + (hall ? 18 : 0), core, kinds);
		fill(*world, floor, beside + (cinema ? 18 : theater ? 22 : 0),
			right - in, kinds);
	}
	fill(*world, -1, left, core, { kMedical, kSecurity, kHousekeeping });
	fill(*world, -1, beside, right, { kHousekeeping, kSecurity });
	world->Build(kRecycling, -3, left);
	world->Build(kRoofGarden, kDemoTop + 1, left + 14);
	world->Build(kObservatory, kDemoTop + 1, beside + 3);
	world->Build(kSolar, 19, left + 6 - 2);
	world->Build(kTramStop, 0, 40);

	// The small one
	const int second = 160;
	world->BuildGround(kLobby, 0, second, 32);
	for (int floor = 1; floor <= 11; floor++)
		world->BuildGround(kFloor, floor, second, 32);
	world->BuildLift(kNormalLift, 0, 11, second + 15);
	const Lift* const lift = world->LiftAt(0, second + 15);
	for (int i = 0; lift != NULL && i < 5; i++)
		world->AddCar(lift->id);
	for (int floor = 1; floor <= 11; floor++) {
		const std::vector<RoomKind>& kinds = kFloors[(floor + 3) % 10];
		fill(*world, floor, second, second + 15, kinds);
		fill(*world, floor, second + 17, second + 32, kinds);
	}
	world->Build(kRoofGarden, 12, second + 3);
	world->Build(kTurbine, 12, second + 19);
	world->Build(kTurbine, 12, second + 25);
	world->BuildGround(kBridge, 9, right, second - right);

	// Some days, until people live there, and then until the lights go on
	while (world->Day() < 3 || world->Minute() < 1245)
		world->Tick();
	world->TakeNews();
	return world;
}
