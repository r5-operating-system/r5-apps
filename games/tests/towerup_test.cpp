/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Plays TowerUp's world without a screen.
 */


#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <set>
#include <string>

#include "../towerup/People.h"
#include "../towerup/World.h"


#define CHECK(what) \
	do { \
		if (!(what)) { \
			printf("line %d: %s\n", __LINE__, #what); \
			exit(1); \
		} \
	} while (0)


static void
run(World& world, int ticks)
{
	for (int i = 0; i < ticks; i++)
		world.Tick();
}


// Everything points at things that are there, and everyone is in one place.
static void
check_world(const World& world)
{
	std::map<int, int> seen;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		CHECK(world.RoomAt(room.floor, room.x) == &room);
		CHECK((int)room.people.size() <= (is_home(room.kind) ? 6
			: room_type(room.kind).people));
		for (const int id : room.people)
			CHECK(world.FindPerson(id) != NULL);
		for (const int id : room.inside) {
			const Person* const person = world.FindPerson(id);
			CHECK(person != NULL && person->state == kInside
				&& person->toRoom == room.id);
			seen[id]++;
		}
	}
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		for (const Car& car : lift.cars) {
			CHECK(car.at >= lift.bottom && car.at <= lift.top);
			CHECK((int)car.riders.size() <= lift_type(lift.kind).room);
			for (const int id : car.riders) {
				CHECK(world.FindPerson(id) != NULL
					&& world.FindPerson(id)->state == kRiding);
				seen[id]++;
			}
		}
		for (const auto& queues : { lift.up, lift.down }) {
			for (const auto& queue : queues) {
				for (const int id : queue) {
					CHECK(world.FindPerson(id) != NULL
						&& world.FindPerson(id)->state == kWaiting);
					seen[id]++;
				}
			}
		}
	}
	for (const auto& pair : world.People()) {
		const PersonState state = pair.second.state;
		CHECK(seen[pair.first] == (state == kInside || state == kWaiting
			|| state == kRiding ? 1 : 0));
	}
}


static void
test_building()
{
	World world(3);
	// An empty piece of ground: nothing to save, and the first hint
	CHECK(world.TopFloor() == -1 && world.Changes() == 0);
	CHECK(world.Build(kOffice, 1, 100) == kNoSupport);
	CHECK(world.TopFloor() == -1 && world.Changes() == 0);
	CHECK(world.BuildGround(kLobby, 0, 90, 40) == kBuilt);
	CHECK(world.TopFloor() == 0 && world.Changes() > 0);
	CHECK(world.Build(kOffice, 1, 100, true) == kBuilt);
	CHECK(world.RoomAt(1, 100) == NULL);
	const int64_t money = world.Money();
	CHECK(world.Build(kOffice, 1, 100) == kBuilt);
	CHECK(world.Money() == money - 40000 - 8 * 400);
	CHECK(world.TopFloor() == 1);
	CHECK(world.Build(kOffice, 1, 104) == kInTheWay);
	CHECK(world.Build(kOffice, 3, 100) == kNoSupport);
	CHECK(world.Build(kHotelSuite, 1, 110) == kNoStar);
	CHECK(world.Build(kOffice, 0, 100) == kWrongFloor);
	CHECK(world.Build(kFastFood, -1, 95) == kBuilt);
	CHECK(world.Build(kFastFood, -1, 125) == kNoSupport);
	CHECK(!world.Remove(0, 100));
	CHECK(world.Remove(1, 103));
	CHECK(world.RoomAt(1, 100) == NULL && world.HasGround(1, 100));
	CHECK(world.Remove(1, 100) && !world.HasGround(1, 100));
	CHECK(world.BuildGround(kLobby, 7, 90, 5) == kWrongFloor);

	// Two towers and a bridge
	world.SetMoney(50000000);
	world.SetStars(5);
	CHECK(world.BuildGround(kLobby, 0, 150, 30) == kBuilt);
	for (int floor = 1; floor < 6; floor++) {
		CHECK(world.BuildGround(kFloor, floor, 90, 40) == kBuilt);
		CHECK(world.BuildGround(kFloor, floor, 150, 30) == kBuilt);
	}
	CHECK(world.BuildGround(kBridge, 4, 130, 20) == kBuilt);
	CHECK(world.BuildGround(kFloor, 5, 135, 4) == kNoSupport);
	CHECK(!world.CanReach(4, 160));
	CHECK(world.Build(kStairs, 0, 92) == kBuilt);
	CHECK(world.CanReach(1, 128) && !world.CanReach(1, 160));
	CHECK(world.BuildLift(kNormalLift, 0, 5, 100) == kBuilt);
	CHECK(world.CanReach(4, 160));
	CHECK(!world.CanReach(3, 160));
	CHECK(world.Remove(4, 140));
	CHECK(!world.CanReach(4, 160));

	CHECK(world.Build(kParking, -1, 112) == kNeedsRamp);
	CHECK(world.Build(kRamp, -2, 112) == kNeedsRamp);
	CHECK(world.Build(kRamp, -1, 112) == kBuilt);
	CHECK(world.Build(kParking, -1, 121) == kBuilt);
	CHECK(world.Build(kRoofGarden, 6, 90) == kBuilt);
	// It has steps to the floor below.
	CHECK(world.CanReach(6, 90) && world.CanReach(5, 90));
	CHECK(world.BuildGround(kFloor, 7, 90, 4) == kNoSupport);
	CHECK(world.Build(kTramStop, 0, 132) == kBuilt);
	CHECK(world.Build(kTramStop, 0, 10) == kOnlyOne);
	CHECK(world.Build(kCrown, 6, 104) == kWrongFloor);

	// The lobby can be three floors high.
	CHECK(world.Build(kGallery, 2, 151) == kWrongFloor);
	CHECK(world.Build(kGallery, 1, 151) == kBuilt);
	CHECK(world.Build(kGallery, 2, 152) == kWrongFloor);
	CHECK(world.Build(kGallery, 2, 151) == kBuilt);
	CHECK(world.Build(kGallery, 3, 151) == kWrongFloor);

	CHECK(world.BuildLift(kNormalLift, 0, 31, 120) == kTooFar);
	Lift* const lift = world.LiftAt(3, 101);
	CHECK(lift != NULL);
	// The fast food is below it.
	CHECK(world.StretchLift(lift->id, -1, 9) == kInTheWay);
	CHECK(world.StretchLift(lift->id, 0, 9) == kBuilt);
	CHECK(world.HasGround(9, 101) && lift->StopsAt(9));
	for (int i = 0; i < 7; i++)
		CHECK(world.AddCar(lift->id) == kBuilt);
	CHECK(world.AddCar(lift->id) == kTooFar);

	CHECK(world.Build(kCinema, 1, 159) == kBuilt);
	const int cinema = world.RoomAt(2, 160)->id;
	CHECK(world.FilmPull(*world.FindRoom(cinema)) == 1);
	run(world, 5 * kDayTicks);
	CHECK(world.FilmPull(*world.FindRoom(cinema)) < 0.7f);
	CHECK(world.ShowFilm(cinema, true));
	CHECK(world.FilmPull(*world.FindRoom(cinema)) > 1.5f);
	check_world(world);
}


// A tower for "floors" floors, with everything that makes people come
static void
build_tower(World& world, int floors)
{
	CHECK(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	CHECK(world.BuildGround(kFloor, 1, 60, 90) == kBuilt);
	const int top = std::min(29, floors);
	for (const int x : { 96, 99, 102 }) {
		CHECK(world.BuildLift(kNormalLift, 0, top, x) == kBuilt);
		for (int i = 0; i < 5; i++)
			CHECK(world.AddCar(world.LiftAt(0, x)->id) == kBuilt);
	}
	CHECK(world.BuildLift(kServiceLift, -1, top, 105) == kBuilt);
	CHECK(world.Build(kFastFood, 1, 60) == kBuilt);
	CHECK(world.Build(kCoffeeBar, 1, 74) == kBuilt);
	CHECK(world.Build(kRestaurant, 1, 108) == kBuilt);
	CHECK(world.Build(kShop, 1, 123) == kBuilt);
	CHECK(world.Build(kPub, 1, 131) == kBuilt);
	CHECK(world.Build(kEscalator, 0, 84) == kBuilt);
	CHECK(world.BuildGround(kFloor, -1, 105, 30) == kBuilt);
	CHECK(world.Build(kHousekeeping, -1, 108) == kBuilt);
	CHECK(world.Build(kSecurity, -1, 116) == kBuilt);
	CHECK(world.Build(kHousekeeping, -1, 124) == kBuilt);
	for (int floor = 2; floor <= top; floor++) {
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
		for (int i = 0; i < 4; i++) {
			const RoomKind kind = floor % 3 == 0 ? kOffice
				: floor % 3 == 1 ? kHomeMedium : kHotelDouble;
			const int cells = room_type(kind).cells;
			CHECK(world.Build(kind, floor, 60 + i * cells) == kBuilt);
			CHECK(world.Build(kind, floor, 108 + i * cells) == kBuilt);
		}
	}
}


// As high as it goes, with a helipad and solar panels on top
static void
test_height()
{
	World world(5);
	world.SetMoney(2000000000);
	world.SetStars(5);
	CHECK(World::MostCells(40) == kCells && World::MostCells(163) == 28);
	CHECK(World::RoomCost(kOffice, 163) > 5 * World::RoomCost(kOffice, 40));
	for (int floor = 0; floor <= kHighestFloor; floor++) {
		const int wide = std::min(110, World::MostCells(floor));
		CHECK(world.BuildGround(kFloor, floor, 100 - wide / 2, wide)
			== kBuilt);
	}
	CHECK(world.BuildGround(kFloor, 163, 114, 1) == kTooWide);
	CHECK(world.BuildGround(kFloor, 100, 62, 1) == kTooWide);
	for (int floor = 15; floor <= 150; floor += 15)
		CHECK(world.BuildGround(kLobby, floor, 90, 20) == kBuilt);
	CHECK(world.BuildLift(kExpressLift, 0, 163, 100) == kBuilt);
	for (int i = 0; i < 4; i++)
		CHECK(world.AddCar(world.LiftAt(0, 100)->id) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, 150, 163, 103) == kBuilt);
	CHECK(world.Build(kHelipad, 80, 88) == kWrongFloor);
	CHECK(world.Build(kHelipad, 163, 88) == kBuilt);
	CHECK(world.Build(kHelipad, 163, 88) == kOnlyOne);
	CHECK(world.CanReach(163, 90));
	CHECK(world.Build(kPub, 151, 86) == kBuilt);
	CHECK(world.Build(kRestaurant, 152, 85) == kBuilt);
	CHECK(world.Build(kShop, 153, 86) == kBuilt);
	int rich = 0;
	int comes = 0;
	const int64_t shops = world.ThisQuarter().shops;
	for (int i = 0; i < 2 * kDayTicks; i++) {
		world.Tick();
		comes += world.HelicopterAt(world.Now()) == 0.5f;
		for (const auto& pair : world.People())
			rich += (pair.second.errand & 8) != 0;
		if (i % 100 == 0)
			check_world(world);
	}
	CHECK(comes > 0 && rich > 0);
	CHECK(world.ThisQuarter().shops > shops);

	// The sun pays most in summer, the gas costs most in winter.
	const World::Energy summer = world.EnergyOf(kSummer, kClear);
	const World::Energy winter = world.EnergyOf(kWinter, kSnow);
	CHECK(winter.gas > 10 * summer.gas && summer.gas > 0);
	CHECK(summer.sun == 0);
	CHECK(world.Build(kSolar, 40, 45) == kInTheWay);
	CHECK(world.BuildGround(kLobby, 0, 180, 20) == kBuilt);
	CHECK(world.Build(kSolar, 1, 180) == kBuilt);
	CHECK(world.Build(kOffice, 2, 180) == kNoSupport);
	CHECK(world.EnergyOf(kSummer, kClear).sun
		> 10 * world.EnergyOf(kWinter, kSnow).sun);
}


static void
test_life()
{
	World world(11);
	world.SetMoney(60000000);
	world.SetStars(2);
	build_tower(world, 13);
	std::set<int> states;
	std::set<int> visited;
	int cleaned = 0;
	bool wishes = false;
	for (int day = 0; day < 12; day++) {
		for (int i = 0; i < kDayTicks / 40; i++) {
			run(world, 40);
			check_world(world);
			for (const auto& pair : world.People())
				states.insert(pair.second.state);
			for (const auto& pair : world.Rooms()) {
				if (!pair.second.inside.empty())
					visited.insert(pair.second.kind);
			}
		}
		for (const News& news : world.TakeNews())
			wishes = wishes || news.kind == kNewsWish;
		printf("day %d: %d people, %d stars, %.1f million, wait %.0f\n",
			world.Day(), world.Population(), world.Stars(),
			world.Money() / 1e6, world.MeanWait());
	}
	for (const auto& pair : world.Rooms())
		cleaned += pair.second.state == kVermin;
	CHECK(states.size() == 6);
	CHECK(world.Population() > 150);
	CHECK(world.Stars() >= 3);
	CHECK(wishes);
	CHECK(cleaned == 0);

	// All kinds of people live there, and no two homes beside each other
	// look the same.
	std::set<int> households;
	std::set<int> looks;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (room.kind != kHomeMedium || room.state != kUsed)
			continue;
		households.insert(room.household);
		looks.insert(room.look);
		int children = 0;
		for (const int id : room.people)
			children += world.FindPerson(id)->kind == kChild;
		CHECK(!room.people.empty() && room.people.size() <= 5);
		CHECK((children > 0) == (room.household == kOneParent
			|| room.household == kFamily));
	}
	CHECK(households.size() >= 4);
	CHECK((int)looks.size() == room_type(kHomeMedium).looks);
	Room* const shop = world.RoomAt(1, 124);
	const int64_t money = world.Money();
	CHECK(!world.SetLook(shop->id, room_type(kShop).looks));
	CHECK(world.SetLook(shop->id, (shop->look + 1) % 14));
	CHECK(world.Money() == money - World::LookCost(kShop));
	for (const RoomKind kind : { kFastFood, kCoffeeBar, kRestaurant, kShop,
			kPub, kOffice, kHomeMedium, kHotelDouble }) {
		CHECK(visited.count(kind) == 1);
	}
	CHECK(world.LastQuarter().offices > 0 && world.LastQuarter().hotels > 0
		&& world.LastQuarter().food > 0);

	// The same after it was kept and read again
	const std::string kept = world.Save();
	World other(1);
	CHECK(other.Load(kept));
	CHECK(other.Save() == kept);
	check_world(other);
	run(other, 3000);
	check_world(other);
	CHECK(!other.Load("TowerUp1 5 5 end"));
	CHECK(!other.Load(kept.substr(0, kept.size() / 2)));
	CHECK(!other.Load(""));

	// Tearing down while everyone is on the way
	run(world, kDayTicks / 3);
	world.Remove(4, 99);
	check_world(world);
	run(world, 300);
	check_world(world);
	for (int floor = 13; floor > 0; floor--) {
		for (int x = 60; x < 150; x += 3) {
			world.Remove(floor, x);
			check_world(world);
		}
		run(world, 20);
		check_world(world);
	}
	run(world, kDayTicks);
	check_world(world);
}


static void
test_dangers()
{
	World world(5);
	world.SetMoney(60000000);
	world.SetStars(3);
	build_tower(world, 10);
	run(world, kDayTicks);
	const int room = world.RoomAt(3, 60)->id;
	world.StartFire(room);
	CHECK(world.FireCount() == 1);
	run(world, 400);
	// The guards were in time.
	CHECK(world.FireCount() == 0 && world.FindRoom(room) != NULL);
	world.Remove(-1, 117);
	world.StartFire(room);
	run(world, 100);
	CHECK(world.FireCount() > 0);
	CHECK(world.CallBrigade());
	run(world, 200);
	CHECK(world.FireCount() == 0);
	world.StartFire(room);
	run(world, 400);
	CHECK(world.FindRoom(room) == NULL);
	check_world(world);
	world.StartThreat();
	CHECK(world.IsThreatened() && world.PayThreat());
	CHECK(!world.IsThreatened());
	const size_t rooms = world.Rooms().size();
	world.StartThreat();
	run(world, 1300);
	CHECK(world.Rooms().size() < rooms);
	check_world(world);
}


// Damaged files must not do any harm.
static void
test_damaged()
{
	World world(8);
	world.SetMoney(9000000);
	world.BuildGround(kLobby, 0, 100, 30);
	world.Build(kStairs, 0, 100);
	world.Build(kOffice, 1, 108);
	world.BuildLift(kNormalLift, 0, 1, 105);
	run(world, 2 * kDayTicks);
	const std::string kept = world.Save();
	srand(7);
	int read = 0;
	for (int i = 0; i < 1500; i++) {
		std::string damaged(kept);
		for (int j = 0; j < 1 + i % 4; j++) {
			damaged[9 + rand() % (damaged.size() - 12)]
				= "0123456789 -."[rand() % 13];
		}
		World other(1);
		if (other.Load(damaged)) {
			read++;
			run(other, 60);
		}
	}
	printf("damaged files: %d of 1500 could be read\n", read);
}


int
main(int argc, char** argv)
{
	// Without a name: all of them
	const std::string only(argc > 1 ? argv[1] : "");
	if (only.empty() || only == "building")
		test_building();
	if (only.empty() || only == "height")
		test_height();
	if (only.empty() || only == "life")
		test_life();
	if (only.empty() || only == "dangers")
		test_dangers();
	if (only.empty() || only == "damaged")
		test_damaged();
	printf("towerup_test: ok\n");
	return 0;
}
