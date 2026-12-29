/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Plays TowerUp's world without a screen.
 */


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>

#include "../towerup/Chosen.h"
#include "../towerup/DemoTower.h"
#include "../towerup/Grip.h"
#include "../towerup/People.h"
#include "../towerup/Preferences.h"
#include "../towerup/World.h"


#define CHECK(what) \
	do { \
		if (!(what)) { \
			printf("line %d: %s\n", __LINE__, #what); \
			exit(1); \
		} \
	} while (0)


static bool
restyle(World& world, int room, int look, bool fine = false)
{
	const Room* const now = world.FindRoom(room);
	return now != NULL && world.Remodel(room, now->fine == fine ? kStyleWork
		: fine ? kLuxuryWork : kStandardWork, look, false);
}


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
		for (int f = room.floor; f < room.floor + room.Floors(); f++) {
			for (int i = room.x; i < room.x + room.Cells(); i++)
				CHECK(world.HasGround(f, i) || room.kind == kTramStop);
		}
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
	size_t cars = 0;
	int broken = 0;
	for (const auto& pair : world.Lifts()) {
		broken += pair.second.broken > 0;
		CHECK(pair.second.served <= world.Day());
	}
	CHECK(broken <= 1 && (broken == 0) == (world.BrokenLift() < 0));
	for (const auto& pair : world.People()) {
		if (pair.second.car == 0)
			continue;
		const Room* const space = world.FindRoom(pair.second.car);
		CHECK(space != NULL && (space->kind == kParking
				|| space->kind == kGarage) && pair.second.state != kOutside);
		cars++;
	}
	CHECK(world.TakenSpaces().size() == cars);
	std::set<int> homes;
	for (const auto& pair : world.Pets()) {
		const Pet& pet = pair.second;
		const Person* const person = world.FindPerson(pet.person);
		CHECK(person != NULL && person->room == pet.room
			&& person->kind == kResident && homes.insert(pet.room).second);
		CHECK(!pet.out || pet.look < kDogLooks);
	}
	for (const int id : world.Works()) {
		CHECK(world.FindRoom(id) != NULL && !world.FindRoom(id)->IsReady()
			&& world.FindRoom(id)->inside.empty());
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
	CHECK(world.Build(kFastFood, -1, 125) == kNeedsAbove);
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
	CHECK(world.BuildGround(kBridge, 4, 130, 19) == kNeedsTowers);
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
	CHECK(world.Build(kRamp, -2, 112) == kNeedsRampAbove);
	CHECK(world.Build(kRamp, -1, 112) == kBuilt);
	CHECK(world.Build(kParking, -1, 121) == kBuilt);
	CHECK(!world.Remove(-1, 113) && world.RoomAt(-1, 113) != NULL);
	CHECK(world.Build(kRoofGarden, 6, 90) == kBuilt);
	// It has steps to the floor below.
	CHECK(world.CanReach(6, 90) && world.CanReach(5, 90));
	CHECK(world.BuildGround(kFloor, 7, 90, 4) == kNoSupport);
	CHECK(world.Build(kTramStop, 0, 132) == kBuilt);
	CHECK(world.Build(kTramStop, 0, 10) == kOnlyOne);
	// Nothing goes through it.
	CHECK(world.BuildGround(kLobby, 0, 130, 20) == kInTheWay);
	CHECK(world.Build(kStairs, -1, 134) != kBuilt);
	CHECK(world.Build(kCrown, 6, 104) == kWrongFloor);

	// The lobby can be three floors high.
	CHECK(world.Build(kGallery, 2, 151) == kWrongFloor);
	CHECK(world.Build(kGallery, 1, 151) == kBuilt);
	CHECK(world.Build(kGallery, 2, 152) == kWrongFloor);
	CHECK(world.Build(kGallery, 2, 151) == kBuilt);
	CHECK(world.Build(kGallery, 3, 151) == kWrongFloor);
	CHECK(!world.Remove(1, 152));

	CHECK(world.BuildLift(kNormalLift, 0, 31, 120) == kTooFar);
	Lift* const lift = world.LiftAt(3, 101);
	CHECK(lift != NULL);
	// The fast food is below it.
	CHECK(world.StretchLift(lift->id, -1, 9) == kInTheWay);
	int64_t cost = 0;
	const int64_t had = world.Money();
	CHECK(world.StretchLift(lift->id, 0, 9, true, &cost) == kBuilt);
	CHECK(world.Money() == had && cost > 0);
	CHECK(world.StretchLift(lift->id, 0, 9) == kBuilt);
	CHECK(world.Money() == had - cost);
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
	CHECK(!restyle(world, shop->id, room_type(kShop).looks)
		&& !restyle(world, shop->id, shop->look));
	CHECK(restyle(world, shop->id, (shop->look + 1) % 14));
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


static int
count_news(World& world, NewsKind kind, RoomKind what, int floor)
{
	int count = 0;
	for (const News& news : world.TakeNews()) {
		count += news.kind == kind && news.what == what
			&& news.floor == floor;
	}
	return count;
}


// Nobody goes up and down for ever, wherever the stairs are.
static void
test_trips()
{
	for (int i = 0; i < 6; i++) {
		World world(20 + i);
		world.SetMoney(60000000);
		world.SetStars(2);
		CHECK(world.BuildGround(kLobby, 0, 40, 100) == kBuilt);
		CHECK(world.BuildLift(kNormalLift, 0, 8, 103) == kBuilt);
		for (int floor = 0; floor < 8; floor++) {
			CHECK(world.BuildGround(kFloor, floor + 1, 40, 100) == kBuilt);
			const int away[] = { 7, 9, 14, 19, 40, 60 };
			CHECK(world.Build(i % 2 == 0 ? kEscalator : kStairs, floor,
				103 - away[i]) == kBuilt);
			for (int x = 108; x < 140 && floor > 0; x += 8)
				CHECK(world.Build(kOffice, floor, x) == kBuilt);
		}
		std::map<int, int> climbs;
		std::map<int, int> since;
		std::map<int, PersonState> before;
		int most = 0;
		int longest = 0;
		for (int tick = 0; tick < 3 * kDayTicks; tick++) {
			world.Tick();
			for (const auto& pair : world.People()) {
				const PersonState state = pair.second.state;
				if (state == kInside || state == kOutside) {
					climbs[pair.first] = 0;
					since[pair.first] = tick;
				} else if (state == kClimbing
					&& before[pair.first] != kClimbing) {
					most = std::max(most, ++climbs[pair.first]);
				}
				longest = std::max(longest, tick - since[pair.first]);
				before[pair.first] = state;
			}
		}
		printf("trips %d: %d climbs at most, %d ticks under way\n", i, most,
			longest);
		CHECK(most <= 9 && longest < kDayTicks / 2);
	}
	std::unique_ptr<World> demo(make_demo_tower());
	std::map<int, int> climbs;
	std::map<int, int> since;
	std::map<int, PersonState> before;
	int most = 0;
	int longest = 0;
	for (int tick = 0; tick < 5 * kDayTicks; tick++) {
		demo->Tick();
		for (const auto& pair : demo->People()) {
			const PersonState state = pair.second.state;
			if (state == kInside || state == kOutside) {
				climbs[pair.first] = 0;
				since[pair.first] = tick;
			} else if (since.count(pair.first) == 0)
				since[pair.first] = tick;
			if (state == kClimbing && before[pair.first] != kClimbing)
				most = std::max(most, ++climbs[pair.first]);
			longest = std::max(longest, tick - since[pair.first]);
			before[pair.first] = state;
		}
	}
	int under = 0;
	for (const auto& pair : demo->People()) {
		under += pair.second.state != kInside
			&& pair.second.state != kOutside;
	}
	printf("demo tower: %d people, %d under way, %d climbs and %d ticks at "
		"most\n", (int)demo->People().size(), under, most, longest);
	// At most up to a place that is full, and back again, each with a long
	// queue at the lift
	CHECK(most <= 9 && longest < kDayTicks);
	CHECK(demo->People().size() < 4000 && under < 1400);
}


// What was saved can always be opened, and is then the same.
static void
check_kept(const World& world)
{
	const std::string kept = world.Save();
	World other(1);
	CHECK(other.Load(kept));
	CHECK(other.Save() == kept);
	check_world(other);
}


static void
test_keeping()
{
	World world(23);
	world.SetMoney(600000000);
	world.SetStars(3);
	build_tower(world, 10);
	run(world, 2 * kDayTicks);
	// At every part of the day, with people who have just checked out, during
	// a fire, and after each demolition while the time stands still
	for (int i = 0; i < 60; i++) {
		run(world, kDayTicks / 47);
		check_kept(world);
		if (i == 20)
			world.StartFire(world.RoomAt(5, 60)->id);
		if (i == 30)
			world.StartThreat();
		if (i > 35) {
			auto room = world.Rooms().begin();
			std::advance(room, (i * 37) % world.Rooms().size());
			world.Remove(room->second.floor, room->second.x);
			check_kept(world);
			run(world, 2);
			check_kept(world);
		}
	}
}


// What stands where, who belongs there, and the money
static std::string
built_text(const World& world)
{
	std::ostringstream text;
	text << world.Money() << '\n';
	for (int floor = kLowestFloor; floor <= kHighestFloor; floor++) {
		for (int x = 0; x < kCells; x++)
			text << (char)('0' + world.GroundAt(floor, x));
	}
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		text << "\nroom " << room.id << ' ' << room.kind << ' ' << room.floor
			<< ' ' << room.x << ' ' << room.look << ' ' << room.state << ' '
			<< room.paid << ' ' << room.fine << room.rented << ' '
			<< room.ownName << ':';
		std::set<int> people(room.people.begin(), room.people.end());
		for (const int id : people)
			text << ' ' << id;
	}
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		text << "\nlift " << lift.id << ' ' << lift.kind << ' ' << lift.x << ' '
			<< lift.bottom << ' ' << lift.top << ' ' << lift.cars.size() << ':';
		for (int f = lift.bottom; f <= lift.top; f++)
			text << lift.StopsAt(f);
		for (const Car& car : lift.cars)
			text << ' ' << car.home;
	}
	return text.str();
}

// Someone who does anything at any moment. Whatever happens, it can be saved
// and opened again, and the opened one plays on just as well.
static void
test_random()
{
	int built = 0;
	int removed = 0;
	int kept = 0;
	int undone = 0;
	int moved = 0;
	for (int seed = 1; seed <= 6; seed++) {
		srand(seed);
		World world(seed);
		world.SetMoney(600000000);
		world.SetStars(5);
		build_tower(world, 6 + seed);
		run(world, kDayTicks);
		for (int step = 0; step < 250; step++) {
			// Nothing left to play with
			if (world.Rooms().empty())
				break;
			const int floor = rand() % 16 - 3;
			const int x = 55 + rand() % 100;
			switch (rand() % 15) {
				case 0:
				case 1:
				case 2:
					built += world.Build((RoomKind)(rand() % kRoomKinds),
						floor, x) == kBuilt;
					break;
				case 3:
					built += world.BuildGround(kFloor, floor, x,
						1 + rand() % 40) == kBuilt;
					break;
				case 4:
					built += world.BuildLift((LiftKind)(rand() % 3), floor,
						floor + rand() % 12, x) == kBuilt;
					break;
				case 5:
					if (world.LiftAt(floor, x) != NULL) {
						world.StretchLift(world.LiftAt(floor, x)->id,
							floor - rand() % 3, floor + rand() % 9);
					}
					break;
				case 6:
				case 7:
				case 8:
				{
					auto room = world.Rooms().begin();
					std::advance(room, rand() % world.Rooms().size());
					removed += world.Remove(room->second.floor,
						room->second.x);
					break;
				}
				case 9:
					if (world.RoomAt(floor, x) != NULL)
						world.StartFire(world.RoomAt(floor, x)->id);
					break;
				case 10:
					if (rand() % 2 == 0)
						world.StartThreat();
					else
						world.CallBrigade();
					break;
				case 11:
				{
					auto room = world.Rooms().begin();
					std::advance(room, rand() % world.Rooms().size());
					moved += world.Move(room->first, floor, x) == kBuilt;
					break;
				}
				case 12:
				{
					auto at = world.Rooms().begin();
					std::advance(at, rand() % world.Rooms().size());
					const int id = at->first;
					world.SetRent(id, rand() % 4);
					world.Remodel(id, (WorkKind)(rand() % kWorkKinds),
						rand() % 5, rand() % 3 == 0);
					world.StopPlan((RoomKind)(rand() % 60));
					world.ShowPlay(id, rand() % 2 == 0);
					break;
				}
				case 13:
				{
					auto at = world.Rooms().begin();
					std::advance(at, rand() % world.Rooms().size());
					world.AddPet(at->first, rand() % kPetLooks);
					for (const auto& pair : world.Rooms()) {
						if (is_find(pair.second.kind) && rand() % 4 == 0) {
							if (!world.SellGold(pair.first))
								world.OpenFind(pair.first);
							break;
						}
					}
					break;
				}
				default:
					removed += world.Remove(floor, x);
					break;
			}
			// Now and then the time stands still.
			const std::string data = world.Save();
			if (step % 3 == 0) {
				const World same(world);
				const std::string was = built_text(world);
				const int64_t money = world.Money();
				const int which = rand() % 5;
				bool done;
				if (which == 0) {
					done = world.Build((RoomKind)(rand() % kRoomKinds), floor,
						x, false, NULL, -1, rand() % 2 == 0) == kBuilt;
				} else if (which == 4) {
					auto room = world.Rooms().begin();
					std::advance(room, rand() % world.Rooms().size());
					done = world.Move(room->first, floor, x) == kBuilt;
				} else if (which == 1)
					done = world.Remove(floor, x);
				else if (which == 2) {
					done = world.BuildLift((LiftKind)(rand() % 3), floor,
						floor + rand() % 9, x) == kBuilt;
				} else {
					done = world.LiftAt(floor, x) != NULL
						&& world.StretchLift(world.LiftAt(floor, x)->id,
							floor - rand() % 3, floor + 1 + rand() % 5)
								== kBuilt;
				}
				if (done && world.CanUndo()) {
					bool found = false;
					bool judge = false;
					for (const News& news : world.TakeNews()) {
						found = found || news.kind == kNewsTreasure;
						judge = judge || news.kind == kNewsJudgeUnhappy;
					}
					const std::string then = built_text(world);
					CHECK(world.Undo());
					check_world(world);
					check_kept(world);
					if (!judge) {
						World again(world);
						CHECK(again.Redo());
						check_world(again);
						check_kept(again);
						CHECK(found || built_text(again) == then);
					}
					if (found)
						CHECK(world.Money() > money);
					else if (!judge)
						CHECK(built_text(world) == was);
					undone++;
				}
				world = same;
			}
			World other(1);
			bool mended = true;
			CHECK(other.Load(data, &mended) && !mended);
			CHECK(other.Save() == data);
			kept++;
			if (step % 10 == 0) {
				check_world(other);
				world.Load(data);
			}
			run(world, rand() % 3 * (rand() % 60));
		}
	}
	printf("random play: %d built, %d demolished, %d moved, %d undone, %d "
		"times saved and opened\n", built, removed, moved, undone, kept);
}


static void
test_undo()
{
	World world(5);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 9);
	run(world, 3 * kDayTicks / 2);
	const Lift& lift = world.Lifts().begin()->second;
	const int id = lift.id;

	// A room and its people come back, also a day later, and not after it.
	int home = -1;
	for (const auto& pair : world.Rooms()) {
		if (is_home(pair.second.kind) && pair.second.people.size() > 1)
			home = pair.first;
	}
	CHECK(home > 0);
	world.FindRoom(home)->ownName = "Seaview 9";
	std::string before = built_text(world);
	const Room was = *world.FindRoom(home);
	CHECK(world.Remove(was.floor, was.x) && world.FindRoom(home) == NULL);
	CHECK(world.Undo() && built_text(world) == before && !world.CanUndo());
	CHECK(world.Remove(was.floor, was.x));
	run(world, kDayTicks / 2);
	CHECK(world.FindPerson(was.people[0]) == NULL && world.Undo());
	CHECK(world.FindRoom(home)->people == was.people);
	check_world(world);
	check_kept(world);
	run(world, kDayTicks / 2);
	check_world(world);
	CHECK(world.Remove(was.floor, was.x));
	run(world, kDayTicks + 1);
	CHECK(!world.CanUndo() && !world.Undo());

	// Only the last one, but a row that was dragged is one.
	const int top = world.TopFloor();
	before = built_text(world);
	world.JoinChanges(true);
	CHECK(world.BuildGround(kFloor, top + 1, lift.x - 9, 9) == kBuilt);
	CHECK(world.Build(kOffice, top + 1, lift.x - 9) == kBuilt);
	world.JoinChanges(false);
	CHECK(world.Undo() && built_text(world) == before && !world.Undo());

	// Demolishing does not put out a fire for free.
	const Room office = world.Rooms().rbegin()->second;
	world.StartFire(office.id);
	CHECK(world.Remove(office.floor, office.x) && !world.CanUndo());

	// Cars, and the whole lift with who is in it
	before = built_text(world);
	CHECK(world.AddCar(id) == kBuilt && world.Undo());
	CHECK(built_text(world) == before);
	CHECK(world.Remove(lift.bottom, lift.x) && world.FindLift(id) == NULL);
	check_world(world);
	CHECK(world.Undo() && built_text(world) == before);
	check_world(world);
	check_kept(world);
	run(world, kDayTicks / 4);
	check_world(world);
	printf("undo: ok\n");
}


// Where only staff work, the service lift is the only way that is needed.
static void
test_staff()
{
	World world(8);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 6);
	CHECK(world.BuildGround(kFloor, -2, 105, 30) == kBuilt);
	CHECK(world.BuildGround(kFloor, -3, 105, 30) == kBuilt);
	const Lift* const lift = world.LiftAt(-1, 105);
	CHECK(lift != NULL && lift->kind == kServiceLift);
	const int id = lift->id;
	const int top = lift->top;
	CHECK(world.StretchLift(id, -3, top) == kBuilt);
	CHECK(world.Build(kRecycling, -3, 108) == kBuilt);
	const int x = 108 + room_type(kRecycling).cells;
	CHECK(world.Build(kMedical, -2, x) == kBuilt);
	int staff = 0;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (room.floor >= 0 || !World::NeedsWay(room.kind))
			continue;
		// Patients cannot use the service lift.
		CHECK(!world.CanReach(room.floor, room.x));
		CHECK(world.IsReached(room) == (room.kind != kMedical));
		staff += World::OnlyStaff(room.kind);
	}
	CHECK(staff == 4);
	// Two housekeeping, security and recycling; then only recycling
	CHECK(world.CutOff(id, 0, top) == 4);
	CHECK(world.CutOff(id, -1, top) == 1);
	CHECK(world.CutOff(id, -3, top, -1) == 3);
	CHECK(world.CutOff(id, -3, top) == 0);
	CHECK(world.StretchLift(id, 0, top) == kBuilt);
	for (const auto& pair : world.Rooms()) {
		CHECK(world.IsReached(pair.second) == (pair.second.floor >= 0
			|| !World::NeedsWay(pair.second.kind)));
	}
	CHECK(world.Undo() && world.CutOff(id, 0, top) == 4);
	// A lift for everyone is a way for staff and patients too.
	for (int floor = -1; floor >= -3; floor--)
		CHECK(world.BuildGround(kFloor, floor, 96, 9) == kBuilt);
	CHECK(world.StretchLift(world.LiftAt(0, 96)->id, -3, top) == kBuilt);
	for (const auto& pair : world.Rooms())
		CHECK(world.IsReached(pair.second));
	CHECK(world.CutOff(id, 0, top) == 0);
	check_world(world);
	printf("staff: %d rooms that only they reach\n", staff);
}


static void
test_shorter()
{
	World world(8);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 12);
	// In the busy morning
	while (world.Day() < 2 || world.IsWeekend() || world.Minute() < 520)
		world.Tick();
	int id = -1;
	for (const auto& pair : world.Lifts()) {
		if (pair.second.kind == kNormalLift && (id < 0
				|| pair.second.top > world.FindLift(id)->top)) {
			id = pair.first;
		}
	}
	// The only way up for visitors
	for (const int x : { 96, 99, 102 }) {
		if (world.LiftAt(1, x)->id != id)
			CHECK(world.Remove(1, x));
	}
	Lift& lift = *world.FindLift(id);
	const int bottom = lift.bottom;
	const int top = lift.top;
	const std::string before = built_text(world);
	CHECK(world.StretchLift(id, top + 1, top + 4) == kWrongFloor);
	CHECK(world.StretchLift(id, bottom, bottom) == kWrongFloor);
	const std::string all = world.Save();
	CHECK(world.CutOff(id, bottom, top) == 0);
	const int cut = world.CutOff(id, bottom, 4);
	const int stop = world.CutOff(id, bottom, top, top);
	CHECK(world.Save() == all);
	int out = 0;
	for (const auto& pair : world.Rooms()) {
		out -= !world.IsReached(pair.second);
	}
	int64_t cost = 1;
	CHECK(world.StretchLift(id, bottom, 4, true, &cost) == kBuilt && cost == 0);
	CHECK(world.StretchLift(id, bottom, 4) == kBuilt);
	CHECK(lift.top == 4 && world.LiftAt(5, lift.x) == NULL
		&& world.HasGround(5, lift.x));
	for (const auto& pair : world.Rooms()) {
		out += !world.IsReached(pair.second);
	}
	CHECK(out == cut && cut > 20 && stop == 8);
	check_world(world);
	check_kept(world);
	CHECK(world.Undo() && built_text(world) == before);
	check_world(world);
	CHECK(world.StretchLift(id, bottom, 4) == kBuilt);
	run(world, kDayTicks / 2);
	check_world(world);
	check_kept(world);
	printf("a shorter lift: %d rooms cut off, %d without the highest stop\n",
		cut, stop);
}


static void
test_names()
{
	World world(4);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 6);
	Room* const room = world.FindRoom(world.Rooms().rbegin()->first);
	room->ownName = "Caf\xC3\xA9 7 end";
	const int id = room->id;
	const std::string data = world.Save();
	CHECK(data.compare(0, 9, "TowerUp8 ") == 0);
	World other(1);
	bool mended = true;
	CHECK(other.Load(data, &mended) && !mended);
	CHECK(other.FindRoom(id)->ownName == room->ownName);
	// What burns down is called by its name.
	CHECK(other.Remove(-1, 116));
	other.TakeNews();
	other.StartFire(id);
	bool named = false;
	for (int i = 0; i < 400 && !named; i++) {
		other.Tick();
		for (const News& news : other.TakeNews()) {
			named = named || (news.kind == kNewsBurned
				&& news.name == room->ownName);
		}
	}
	CHECK(named);
	// A newer one is not opened, and not changed.
	std::string newer(data);
	newer[7] = '9';
	CHECK(!other.Load(newer));
	printf("names: ok\n");
}


// Cars on both sides of the street, and trash
static void
test_cars()
{
	World world(6);
	world.SetMoney(600000000);
	world.SetStars(4);
	build_tower(world, 9);
	CHECK(world.Build(kRamp, 0, 151) == kWrongFloor);
	CHECK(world.Build(kRamp, 2, 151) == kNeedsRampBelow);
	CHECK(world.Build(kGarage, 1, 151) == kNeedsRamp);
	CHECK(world.Build(kParking, 1, 151) == kWrongFloor);
	CHECK(world.Build(kGarage, -1, 69) == kWrongFloor);
	CHECK(world.Build(kRamp, -1, 60) == kBuilt);
	CHECK(world.Build(kRamp, 1, 151) == kNoSupport
		|| world.RoomAt(1, 151) != NULL);
	CHECK(world.BuildGround(kLobby, 0, 150, 40) == kBuilt);
	if (world.RoomAt(1, 151) == NULL)
		CHECK(world.Build(kRamp, 1, 151) == kBuilt);
	CHECK(world.BuildGround(kFloor, 1, 150, 40) == kBuilt);
	CHECK(world.BuildGround(kFloor, 2, 150, 40) == kBuilt);
	CHECK(world.Build(kRamp, 2, 151) == kBuilt);
	for (int i = 0; i < 3; i++) {
		CHECK(world.Build(kParking, -1, 69 + 3 * i) == kBuilt);
		CHECK(world.Build(kGarage, 2, 160 + 3 * i) == kBuilt);
	}
	// What the cars drive over stays.
	CHECK(!world.Remove(1, 151) && !world.Remove(2, 151));
	CHECK(world.BuildGround(kFloor, -1, 78, 27) == kBuilt);
	CHECK(world.Spaces() == 6);

	// The service lift is not for people with a car.
	run(world, kDayTicks);
	CHECK(!world.CanReach(-1, 69));
	CHECK(world.Build(kStairs, -1, 90) == kBuilt);
	CHECK(world.CanReach(-1, 69) && world.CanReach(2, 160));
	size_t most = 0;
	std::set<int> used;
	for (int i = 0; i < 4 * kDayTicks; i++) {
		world.Tick();
		const std::set<int> taken = world.TakenSpaces();
		most = std::max(most, taken.size());
		used.insert(taken.begin(), taken.end());
		if (i % 97 == 0)
			check_world(world);
	}
	check_kept(world);
	const Flow& cars = world.ByCar();
	printf("cars: %d at most, %d yesterday, most of them at %d\n", (int)most,
		cars.yesterday, cars.busiest);
	CHECK(most == 6 && used.size() == 6 && cars.yesterday >= 6);
	int all = 0;
	for (const int hour : cars.hours)
		all += hour;
	CHECK(all == cars.today);
	CHECK(world.Remove(-1, 69) && world.Remove(2, 160));
	check_world(world);
	CHECK(world.Spaces() == 4);

	// One center is enough for 1500 people.
	CHECK(world.BuildGround(kFloor, -2, 60, 60) == kBuilt);
	CHECK(world.BuildGround(kFloor, -3, 60, 60) == kBuilt);
	CHECK(world.Build(kRecycling, -3, 60) == kBuilt);
	const float load = world.RecyclingLoad();
	CHECK(load > 0.1f && load < 1);
	CHECK(world.BuildGround(kFloor, -2, 72, 12) != kNoSupport);
	CHECK(world.Build(kRecycling, -3, 72) == kBuilt);
	CHECK(fabsf(world.RecyclingLoad() - load / 2) < 0.001f);
}


// The station: a hall, a longer platform and a second track
static void
test_station()
{
	World world(9);
	world.SetMoney(600000000);
	world.SetStars(3);
	CHECK(world.ExtendStation(true) == kNeedsStation);
	build_tower(world, 9);
	world.SetStars(4);
	for (int floor = -1; floor >= -6; floor--)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	CHECK(world.Build(kStationHall, -2, 60) == kNeedsStation);
	CHECK(world.Build(kMetro, -4, 60) == kBuilt);
	int floor = 0;
	int x = 0;
	CHECK(world.HallPlace(floor, x) && floor == -2 && x == 60);
	CHECK(world.Build(kStationHall, -2, 61) == kNeedsStation);
	CHECK(world.Build(kStationHall, -1, 60) == kNeedsStation);
	CHECK(world.Build(kStationHall, -2, 60) == kBuilt);
	CHECK(world.Build(kStationHall, -2, 90) == kOnlyOne);
	CHECK(world.Build(kPlatform, -4, 92) == kNeedsStation);
	CHECK(world.Build(kTrack, -6, 62) == kNeedsStation);

	// The office is where the platform would go, and to the left it is free.
	CHECK(world.Build(kShop, -4, 92) == kBuilt);
	int64_t cost = 0;
	CHECK(world.ExtendStation(false, true, &cost) == kBuilt && cost > 0);
	int64_t money = world.Money();
	CHECK(world.ExtendStation(false) == kBuilt);
	CHECK(world.Money() == money - cost && world.Count(kPlatform) == 1);
	CHECK(world.RoomAt(-4, 30)->kind == kPlatform);
	CHECK(world.ExtendStation(false) == kOnlyOne);
	// Everything of it at once
	CHECK(world.Undo() && world.Count(kPlatform) == 0
		&& world.Money() == money);
	CHECK(world.ExtendStation(false) == kBuilt);
	// Below, with as long a platform
	money = world.Money();
	CHECK(world.ExtendStation(true, false, &cost) == kBuilt);
	CHECK(world.Money() == money - cost && world.Count(kPlatform) == 2);
	CHECK(world.RoomAt(-6, 60)->kind == kTrack
		&& world.RoomAt(-6, 30)->kind == kPlatform);
	CHECK(world.ExtendStation(true) == kOnlyOne);
	CHECK(world.Undo() && world.Count(kTrack) == 0
		&& world.Count(kPlatform) == 1);
	CHECK(world.ExtendStation(true) == kBuilt);
	CHECK(!world.Remove(-4, 60));
	world.SetMoney(1000);
	CHECK(world.Remove(-6, 30) && world.Remove(-6, 60));
	CHECK(world.ExtendStation(true) == kNoMoney && world.Money() < 1000000);
	world.SetMoney(600000000);
	CHECK(world.ExtendStation(true) == kBuilt);
	check_kept(world);

	// Travelers come out at each part that they can leave.
	CHECK(world.BuildLift(kNormalLift, -6, 0, 140) == kBuilt);
	CHECK(world.AddCar(world.LiftAt(-6, 140)->id) == kBuilt);
	CHECK(world.CanReach(-6, 60) && world.CanReach(-4, 30));
	// Shops at a passage that leads to the hall
	CHECK(world.Build(kPassage, -2, 108) == kBuilt);
	CHECK(world.Build(kPassage, -2, 116) == kBuilt);
	CHECK(world.Build(kShop, -2, 124) == kBuilt);
	CHECK(world.Build(kShop, -5, 124) == kBuilt);
	const int near = world.RoomAt(-2, 124)->id;
	const int far = world.RoomAt(-5, 124)->id;
	CHECK(world.IsAtPassage(*world.FindRoom(near)));
	CHECK(!world.IsAtPassage(*world.FindRoom(far)));
	int walkers[2] = {};
	std::set<int> from;
	std::set<int> before;
	for (int i = 0; i < 4 * kDayTicks; i++) {
		world.Tick();
		std::set<int> now;
		for (const auto& pair : world.People()) {
			if (pair.second.state == kOutside)
				continue;
			now.insert(pair.first);
			if (before.count(pair.first) == 0 && pair.second.floor < 0)
				from.insert(pair.second.floor * 1000 + (pair.second.x >= 60));
		}
		before = now;
		if (i % kDayTicks == kDayTicks - 1) {
			walkers[0] += world.FindRoom(near)->yesterday;
			walkers[1] += world.FindRoom(far)->yesterday;
		}
		if (i % 97 == 0)
			check_world(world);
	}
	printf("station: %d yesterday, busiest at %d, %d places; at the passage "
		"%d, elsewhere %d\n", world.ByMetro().yesterday,
		world.ByMetro().busiest, (int)from.size(), walkers[0], walkers[1]);
	CHECK(from.count(-4 * 1000 + 1) == 1 && from.count(-4 * 1000) == 1
		&& from.count(-6 * 1000 + 1) == 1 && from.count(-6 * 1000) == 1);
	CHECK(world.ByMetro().yesterday > 50);
	// Between 1.25 and 1.55 with twelve other cities
	CHECK(walkers[0] > 1.15f * walkers[1]);
}


// What the rooms under the street do for the others
static void
test_cellar()
{
	World world(12);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 9);
	for (int floor = -1; floor >= -4; floor--)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, -4, 0, 99 - 6) == kBuilt);
	CHECK(world.BuildLift(kServiceLift, -4, 0, 140) == kBuilt);
	run(world, 2 * kDayTicks);
	const Room* home = NULL;
	const Room* hotel = NULL;
	for (const auto& pair : world.Rooms()) {
		if (is_home(pair.second.kind) && pair.second.state == kUsed)
			home = &pair.second;
		if (is_hotel(pair.second.kind))
			hotel = &pair.second;
	}
	CHECK(home != NULL && hotel != NULL);
	const float before = world.Quality(*home, NULL, NULL);
	const float rest = world.Quality(*hotel, NULL, NULL);
	CHECK(world.Build(kStorage, 1, 60) != kBuilt);
	CHECK(world.Build(kStorage, -2, 60) == kBuilt);
	CHECK(world.Build(kStorage, -2, 68) == kBuilt);
	CHECK(world.Serving(kStorage) == 2 && world.Demand(kStorage) > 0);
	const float after = world.Quality(*home, NULL, NULL);
	CHECK(after > before + 0.02f && after < before + 0.07f);
	CHECK(world.Build(kSpa, -2, 108) == kBuilt);
	CHECK(world.Quality(*hotel, NULL, NULL) > rest + 0.04f);
	// The staff's lift is enough for a machine room and an archive.
	const World::Energy energy = world.EnergyOf(kWinter, kCloudy);
	CHECK(world.Build(kMachines, -3, 60) == kBuilt);
	CHECK(world.Serving(kMachines) == 1);
	const World::Energy less = world.EnergyOf(kWinter, kCloudy);
	CHECK(less.gas < energy.gas * 0.95f && less.power < energy.power);
	CHECK(world.Build(kArchive, -3, 72) == kBuilt);
	CHECK(world.Build(kWineCellar, -3, 108) == kBuilt);
	CHECK(world.Serving(kArchive) == 1 && world.Serving(kWineCellar) == 1);
	CHECK(world.Build(kMuseum, -4, 60) != kBuilt);
	CHECK(world.BuildGround(kFloor, -5, 60, 90) == kBuilt);
	CHECK(world.BuildGround(kFloor, -6, 60, 90) == kBuilt);
	CHECK(world.Build(kMuseum, -6, 60) == kBuilt);
	CHECK(world.Build(kAquarium, -6, 108) == kBuilt);
	CHECK(world.StretchLift(world.LiftAt(-4, 93)->id, -6, 0) == kBuilt);
	int visitors[kRoomKinds] = {};
	int children = 0;
	int64_t earned[2] = {};
	for (int i = 0; i < 6 * kDayTicks; i++) {
		world.Tick();
		if (i % kDayTicks == kDayTicks - 1) {
			for (const auto& pair : world.Rooms()) {
				visitors[pair.second.kind] += pair.second.yesterday;
				if (pair.second.kind == kArchive)
					earned[0] = std::max(earned[0],
						(int64_t)pair.second.earned);
			}
		}
		if (i % 97 != 0)
			continue;
		check_world(world);
		for (const auto& pair : world.Rooms()) {
			if (pair.second.kind != kAquarium)
				continue;
			for (const int id : pair.second.inside)
				children += world.FindPerson(id)->kind == kVisitor
					&& world.FindPerson(id)->look >= kFirstChild;
		}
	}
	printf("cellar: museum %d, aquarium %d with %d children, spa %d in six "
		"days, archive %d\n", visitors[kMuseum], visitors[kAquarium],
		children, visitors[kSpa], (int)earned[0]);
	CHECK(visitors[kMuseum] > 200 && visitors[kAquarium] > 250
		&& visitors[kSpa] > 60 && children > 20 && earned[0] > 0);
	check_kept(world);
}


// Lifts stand still only without maintenance, one at a time.
static void
test_lifts()
{
	for (int machines = 0; machines < 2; machines++) {
		World world(3);
		world.SetMoney(600000000);
		world.SetStars(3);
		build_tower(world, 6);
		if (machines > 0)
			CHECK(world.Build(kMachines, -1, 134) == kBuilt);
		int stopped = 0;
		int first = -1;
		const int start = world.Day();
		// The night has no visitors, so this is quick enough.
		for (int day = 0; day < 22; day++) {
			for (int i = 0; i < kDayTicks / 40; i++) {
				run(world, 40);
				check_world(world);
			}
			for (const News& news : world.TakeNews()) {
				stopped += news.kind == kNewsLiftStopped;
				if (stopped > 0 && first < 0)
					first = world.Day() - start;
			}
		}
		printf("lifts: %d stopped%s, the first on day %d\n", stopped,
			machines > 0 ? " with a machine room" : "", first);
		CHECK(machines > 0 ? stopped == 0
			: stopped >= 1 && stopped <= 8 && first > World::kServiceDays);
	}

	// While it stands still nobody is in it, and it can be saved.
	World world(3);
	world.SetMoney(600000000);
	world.SetStars(3);
	build_tower(world, 9);
	run(world, kDayTicks + kDayTicks * 9 / 24);
	const int id = world.LiftAt(0, 96)->id;
	const int other = world.LiftAt(0, 99)->id;
	world.StopLift(id);
	world.StopLift(other);
	CHECK(world.BrokenLift() == id);
	check_world(world);
	check_kept(world);
	const int64_t money = world.Money();
	for (int i = 0; i < 200; i++) {
		world.Tick();
		for (const Car& car : world.FindLift(id)->cars)
			CHECK(car.riders.empty());
	}
	check_world(world);
	CHECK(world.RepairLift() && world.BrokenLift() < 0);
	CHECK(!world.RepairLift());
	CHECK(world.LastQuarter().upkeep <= 0 && world.Money() != money);
	world.StopLift(other);
	run(world, 599);
	CHECK(world.BrokenLift() == other);
	run(world, 2);
	CHECK(world.BrokenLift() < 0
		&& world.FindLift(other)->served == world.Day());
	int told[2] = {};
	for (const News& news : world.TakeNews()) {
		told[0] += news.kind == kNewsLiftStopped;
		told[1] += news.kind == kNewsLiftRuns;
	}
	CHECK(told[0] == 2 && told[1] == 2);
	CHECK(world.Remove(0, 99) || world.LiftAt(0, 99) != NULL);

	// Up first or down first: no one is left behind, and it is kept.
	for (int part = 0; part < kDayParts; part++) {
		world.SetFirst(id, false, part, 1);
		world.SetFirst(id, true, part, -1);
	}
	world.SetFirst(id, false, 0, 7);
	CHECK(world.FindLift(id)->first[0][0] == 1);
	check_kept(world);
	run(world, 3 * kDayTicks);
	check_world(world);

	// One lift that is too small for all who go up in the morning
	World small(3);
	small.SetMoney(600000000);
	small.SetStars(3);
	CHECK(small.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	CHECK(small.BuildLift(kNormalLift, 0, 12, 96) == kBuilt);
	for (int floor = 1; floor <= 12; floor++) {
		CHECK(small.BuildGround(kFloor, floor, 60, 90) == kBuilt);
		for (int i = 0; i < 4; i++)
			CHECK(small.Build(kOffice, floor, 60 + 8 * i) == kBuilt);
	}
	float worst = 0;
	int least = kHighestFloor;
	for (int i = 0; i < 3 * kDayTicks; i++) {
		small.Tick();
		for (int floor = 0; floor <= 12; floor++) {
			if (small.WaitAt(floor) > worst) {
				worst = small.WaitAt(floor);
				least = floor;
			}
		}
	}
	printf("waiting: %.0f at most, on floor %d\n", worst, least);
	CHECK(worst > 150 && small.WaitAt(-3) == 0 && small.WaitAt(999) == 0);
	// At night it is over.
	while (small.Minute() != 4 * 60)
		small.Tick();
	for (int floor = 0; floor <= 12; floor++)
		CHECK(small.WaitAt(floor) < 50);
}


// Towers that 1.0.1 wrote and could not open: one after demolishing while
// the time stood still, one after a guest had checked out of the room. And one
// of 1.1, with a room that has a name.
static void
test_older()
{
	for (const char* const name : { "games/tests/data/1.0.1-paused.tower",
			"games/tests/data/1.0.1-checked-out.tower",
			"games/tests/data/version-2-names.tower",
			"games/tests/data/version-3.tower",
			"games/tests/data/version-4.tower",
			"games/tests/data/version-5.tower",
			"games/tests/data/version-6.tower",
			"games/tests/data/version-7.tower" }) {
		std::ifstream file(name, std::ios::binary);
		std::stringstream data;
		data << file.rdbuf();
		CHECK(!data.str().empty());
		World world(1);
		bool mended = false;
		CHECK(world.Load(data.str(), &mended)
			&& mended == (strstr(name, "1.0.1") != NULL));
		// There is something under every tower.
		CHECK(world.HiddenFinds() == 3 && world.Plans().empty()
			&& world.Pets().empty());
		// Nothing breaks down at once.
		const bool isFive = strstr(name, "version-5") != NULL
			|| strstr(name, "version-6") != NULL
			|| strstr(name, "version-7") != NULL;
		const bool isFour = isFive || strstr(name, "version-4") != NULL;
		const bool isNew = isFour || strstr(name, "version-3") != NULL;
		for (const auto& pair : world.Lifts())
			CHECK(isNew || pair.second.served == world.Day());
		// Condos were sold, rooms had one class and prices were normal.
		int homes = 0;
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			CHECK(isFour || (!room.fine && !room.rented && room.slow == 0));
			CHECK(isFour || !has_price(room.kind) || room.rent == 1);
			CHECK(isFive || (room.rated == 0 && room.reviews.empty()));
			homes += is_home(room.kind) && room.paid > 0;
		}
		CHECK(isFive || homes > 0);
		// Every tower from before 1.4 stands in the city, without tasks.
		if (isFive) {
			CHECK(world.TheSite() == kCoastSite
				&& world.Game() == kRelaxedGame && world.HasTasks()
				&& world.TheCharacter() == kNightTower
				&& world.History().size() == 1);
		} else {
			CHECK(world.TheSite() == kCitySite && world.Game() == kNormalGame
				&& !world.HasTasks() && world.TheCharacter() == kNoCharacter
				&& world.GuideStep() == 0 && world.History().empty());
		}
		check_world(world);
		check_kept(world);
		printf("%s: %d rooms, %d people\n", name, (int)world.Rooms().size(),
			(int)world.People().size());
		CHECK(world.Rooms().size() >= 6 && world.People().size() > 10);
		run(world, 2 * kDayTicks);
		check_world(world);
	}
}


// The rooms of 1.3: when they open, who comes, what they bring
static void
test_rooms()
{
	World world(31);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 9);
	for (int floor = 10; floor <= 13; floor++)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	for (const int x : { 96, 99, 102 }) {
		CHECK(world.StretchLift(world.LiftAt(0, x)->id, 0, 13) == kBuilt);
	}
	std::map<RoomKind, int> ids;
	const auto build = [&](RoomKind kind, int floor, int x) {
		CHECK(world.Build(kind, floor, x) == kBuilt);
		ids[kind] = world.RoomAt(floor, x)->id;
	};
	build(kTheater, 10, 60);
	build(kDisco, 10, 110);
	build(kArtGallery, 10, 128);
	build(kConference, 11, 108);
	build(kSharedOffice, 11, 130);
	build(kPanoramaBar, 14, 60);
	build(kObservatory, 14, 80);
	CHECK(world.Build(kTurbine, 14, 112) == kBuilt);
	CHECK(world.Build(kFastFood, 15, 82) != kBuilt);
	CHECK(world.Build(kFastFood, 16, 82) != kBuilt);

	// A library makes homes nearby happier.
	const Room home = *world.RoomAt(7, 60);
	CHECK(is_home(home.kind));
	const float before = world.Quality(home, NULL, NULL);
	build(kLibrary, 12, 60);
	CHECK(world.IsReached(*world.FindRoom(ids[kLibrary])));
	CHECK(fabsf(world.Quality(home, NULL, NULL) - before - 0.06f) < 0.001f);

	std::map<RoomKind, int> most;
	std::map<RoomKind, int64_t> earned;
	bool dark = false;
	std::set<int> visitors;
	std::set<int> stayed;
	for (int tick = 0; tick < 9 * kDayTicks; tick++) {
		world.Tick();
		if (tick % 25 != 0)
			continue;
		for (const auto& pair : ids) {
			const Room& room = *world.FindRoom(pair.second);
			most[pair.first] = std::max(most[pair.first],
				std::max(room.today, room.yesterday));
			earned[pair.first] = std::max(earned[pair.first], room.earned);
			const bool open = world.IsOpen(room);
			if (pair.first == kConference || pair.first == kSharedOffice)
				CHECK(!open || !world.IsWeekend());
			if (pair.first == kObservatory) {
				CHECK(!open || world.TheWeather() == kClear);
				dark = dark || open;
				CHECK(!open || world.Minute() >= 1140);
			}
		}
		for (const auto& pair : world.People()) {
			// Who came to the conference center and has a hotel room now
			if (pair.second.kind == kVisitor)
				visitors.insert(pair.first);
			else if (visitors.count(pair.first) > 0)
				stayed.insert(pair.first);
		}
	}
	CHECK(dark && !stayed.empty());
	for (const auto& pair : ids) {
		printf("%s: %d visitors, %d earned\n", room_type(pair.first).picture,
			most[pair.first], (int)earned[pair.first]);
		CHECK(most[pair.first] >= 5);
		CHECK((earned[pair.first] > 0) == (pair.first != kLibrary));
	}
	check_world(world);
	check_kept(world);

	// A new play draws more, until everyone has seen it.
	const int theater = ids[kTheater];
	const float old = world.FilmPull(*world.FindRoom(theater));
	const int64_t money = world.Money();
	CHECK(world.ShowPlay(theater, true));
	CHECK(world.Money() == money - World::PlayCost());
	CHECK(world.FindRoom(theater)->look == 1);
	CHECK(world.FilmPull(*world.FindRoom(theater)) > old);
	CHECK(!restyle(world, theater, 0) && !world.ShowPlay(ids[kDisco], true));

	// Wind brings power in every season, and more on a higher roof.
	World wind(1);
	wind.SetMoney(600000000);
	wind.SetStars(5);
	build_tower(wind, 5);
	CHECK(wind.Build(kTurbine, 6, 70) == kBuilt);
	for (int season = kSpring; season <= kWinter; season++) {
		const World::Energy energy = wind.EnergyOf((Season)season, kCloudy);
		CHECK(energy.wind > 0 && energy.sun == 0);
	}
	const int64_t low = wind.EnergyOf(kWinter, kRain).wind;
	World high(world);
	const int64_t top = high.EnergyOf(kWinter, kRain).wind;
	CHECK(top > low);
	printf("rooms: %d guests stayed for the night\n", (int)stayed.size());
}


// Condos for rent, the finer class, prices, and art in the lobby
static void
test_income()
{
	World world(8);
	world.SetMoney(600000000);
	world.SetStars(2);
	CHECK(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, 0, 6, 100) == kBuilt);
	for (int floor = 1; floor <= 6; floor++)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	CHECK(world.Build(kHomeMedium, 2, 60, false, NULL, -1, true) == kBuilt);
	CHECK(world.Build(kHomeMedium, 2, 69, false, NULL, 3) == kBuilt);
	CHECK(world.Build(kOffice, 2, 110, false, NULL, -1, true) == kBuilt);
	CHECK(!world.RoomAt(2, 110)->rented && world.RoomAt(2, 60)->rented);
	CHECK(world.RoomAt(2, 69)->look == 3);
	const int let = world.RoomAt(2, 60)->id;
	const int sold = world.RoomAt(2, 69)->id;
	const int office = world.RoomAt(2, 110)->id;
	for (int i = 0; i < 4 * kDayTicks && (world.FindRoom(let)->state != kUsed
			|| world.FindRoom(sold)->state != kUsed
			|| world.FindRoom(office)->state != kUsed); i++) {
		world.Tick();
	}
	CHECK(world.FindRoom(let)->state == kUsed
		&& world.FindRoom(sold)->state == kUsed);
	// The rent comes each season and can change, the price came once.
	CHECK(world.FindRoom(let)->paid == 0 && world.FindRoom(sold)->paid > 0);
	CHECK(world.SetRent(let, 2) && !world.SetRent(sold, 2));
	const int64_t rent = world.IncomeOf(*world.FindRoom(let));
	CHECK(rent > World::HomeRent(kHomeMedium) * 3 / 2);
	run(world, 3 * kDayTicks - world.Now() % (3 * kDayTicks) + 1);
	CHECK(world.FindRoom(let)->earned == rent
		&& world.FindRoom(sold)->earned == 0);
	// Nothing is paid back when they leave.
	const int64_t money = world.Money();
	CHECK(world.Remove(2, 60) && world.Money() == money);
	CHECK(world.Undo() && world.Money() == money
		&& world.FindRoom(let)->rented);

	// The finer class, from three stars on
	CHECK(!restyle(world, let, 0, true));
	world.SetStars(3);
	const float mood = world.Quality(*world.FindRoom(let), NULL, NULL);
	CHECK(restyle(world, let, 0, true) && !restyle(world, let, 0, true));
	CHECK(world.Money() == money - World::FineCost(kHomeMedium));
	CHECK(world.Quality(*world.FindRoom(let), NULL, NULL) > mood);
	CHECK(world.IncomeOf(*world.FindRoom(let)) > rent * 14 / 10);
	CHECK(world.FindRoom(let)->look == 0 && !restyle(world, let, 2, true)
		&& restyle(world, let, 1, true));
	CHECK(!restyle(world, sold, 0, true) && restyle(world, office, 1, true));
	CHECK(world.Build(kShop, 1, 60) == kBuilt);
	CHECK(!restyle(world, world.RoomAt(1, 60)->id, 0, true));
	check_kept(world);
	run(world, kDayTicks);
	check_world(world);
	CHECK(restyle(world, let, 3) && !world.FindRoom(let)->fine);

	// Art stands in a lobby, and only there.
	const float plain = world.Quality(*world.FindRoom(let), NULL, NULL);
	int64_t cost = 0;
	CHECK(world.Build(kLobbyArt, 1, 80, true) == kNeedsLobby);
	CHECK(world.Build(kLobbyArt, 0, 98, true) == kInTheWay);
	CHECK(world.Build(kLobbyArt, 0, 70, true, &cost, 1) == kBuilt
		&& cost == World::ArtCost(1));
	const int64_t had = world.Money();
	CHECK(world.Build(kLobbyArt, 0, 70, false, NULL, 1) == kBuilt);
	CHECK(world.Money() == had - cost && world.ArtPieces() == 1);
	CHECK(world.Build(kLobbyArt, 0, 80, false, NULL, 1) == kBuilt
		&& world.ArtPieces() == 1);
	CHECK(world.Build(kLobbyArt, 0, 110, false, NULL, 2) == kBuilt
		&& world.ArtPieces() == 2);
	CHECK(fabsf(world.Quality(*world.FindRoom(let), NULL, NULL) - plain
		- 0.04f) < 0.001f);
	CHECK(world.Undo() && world.Undo() && world.Undo()
		&& world.Money() == had);

	// A lower price draws more visitors, and a high one fewer.
	int visitors[4] = {};
	for (int price = 0; price < 4; price++) {
		World shop(77);
		shop.SetMoney(600000000);
		// Without fires
		shop.SetStars(1);
		CHECK(shop.BuildGround(kLobby, 0, 60, 90) == kBuilt);
		CHECK(shop.Build(kFastFood, 0, 70) == kBuilt);
		const int id = shop.RoomAt(0, 70)->id;
		CHECK(shop.SetRent(id, price));
		for (int day = 0; day < 9; day++) {
			run(shop, kDayTicks);
			visitors[price] += shop.FindRoom(id)->yesterday;
		}
	}
	printf("prices: %d, %d, %d and %d visitors\n", visitors[0], visitors[1],
		visitors[2], visitors[3]);
	CHECK(visitors[0] > visitors[1] && visitors[1] > visitors[2]
		&& visitors[2] > visitors[3]);
}


// Rooms go to another place with everyone in them.
static void
test_moving()
{
	World world(9);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 9);
	for (int floor = 10; floor <= 11; floor++)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	for (const int x : { 96, 99, 102 })
		CHECK(world.StretchLift(world.LiftAt(0, x)->id, 0, 11) == kBuilt);
	run(world, 3 * kDayTicks / 2);
	int moved = 0;
	std::vector<int> ids;
	for (const auto& pair : world.Rooms())
		ids.push_back(pair.first);
	for (int i = 0; i < 40; i++) {
		const Room was = *world.FindRoom(ids[i * 7 % ids.size()]);
		const int floor = i % 2 == 0 ? 10 : 2 + i % 9;
		int x = 60;
		while (x < 150 && world.Move(was.id, floor, x, true) != kBuilt)
			x++;
		if (x == 150)
			continue;
		const std::string before = built_text(world);
		const int64_t money = world.Money();
		int64_t cost = 0;
		CHECK(world.Move(was.id, floor, x, true, &cost) == kBuilt);
		CHECK(built_text(world) == before);
		CHECK(cost == World::RoomCost(was.kind, floor) / 10);
		CHECK(world.Move(was.id, floor, x) == kBuilt);
		CHECK(world.Money() == money - cost);
		const Room& now = *world.FindRoom(was.id);
		CHECK(now.floor == floor && now.x == x && now.people == was.people
			&& now.inside == was.inside && now.state == was.state);
		check_world(world);
		check_kept(world);
		const std::string after = built_text(world);
		CHECK(world.Undo() && built_text(world) == before);
		CHECK(world.Redo() && built_text(world) == after);
		check_world(world);
		moved++;
		run(world, 97);
		check_world(world);
	}
	CHECK(moved > 25);
	// Partly over itself, but not to where it is
	CHECK(world.Build(kFastFood, 12, 60) == kBuilt);
	const int food = world.RoomAt(12, 60)->id;
	CHECK(world.Move(food, 12, 63) == kBuilt
		&& world.RoomAt(12, 63)->id == food && world.RoomAt(12, 62) == NULL);
	CHECK(world.Move(food, 12, 63) != kBuilt);
	check_world(world);
	// Not what burns, or what others hold on to
	world.StartFire(food);
	CHECK(!world.CanMove(*world.FindRoom(food))
		&& world.Move(food, 11, 60) != kBuilt);
	CHECK(!World::CanMove(kMetro) && !World::CanMove(kStairs)
		&& !World::CanMove(kRamp) && World::CanMove(kCinema));
	CHECK(world.Move(-5, 1, 1) != kBuilt);
	printf("moving: %d rooms\n", moved);

	// Straight up from a roof: the floor below it is built first.
	int up = 0;
	for (int i = 0; i < kRoomKinds; i++) {
		const RoomKind kind = (RoomKind)i;
		if (!is_roof(kind) || !World::CanMove(kind))
			continue;
		World roof(4);
		roof.SetMoney(2000000000);
		roof.SetStars(5);
		const int floor = std::max(3, room_type(kind).lowest);
		const int cells = room_type(kind).cells;
		CHECK(roof.BuildGround(kLobby, 0, 60, cells + 20) == kBuilt);
		for (int f = 1; f < floor; f++)
			CHECK(roof.BuildGround(kFloor, f, 60, cells + 20) == kBuilt);
		if (roof.Build(kind, floor, 64) != kBuilt)
			continue;
		const int id = roof.RoomAt(floor, 64)->id;
		const int places[][2] = { { 1, 64 }, { 2, 64 }, { 3, 64 } };
		for (const auto& place : places) {
			const std::string before = built_text(roof);
			const int64_t money = roof.Money();
			int64_t cost = 0;
			const BuildResult result = roof.Move(id, floor + place[0],
				place[1], false, &cost);
			if (result != kBuilt)
				printf("%s, %d higher: %d\n", room_type(kind).picture, place[0], result);
			CHECK(result == kBuilt);
			CHECK(roof.Money() == money - cost);
			check_world(roof);
			check_kept(roof);
			const std::string after = built_text(roof);
			CHECK(roof.Undo() && built_text(roof) == before);
			check_world(roof);
			CHECK(roof.Redo() && built_text(roof) == after);
			check_world(roof);
		}
		up++;
	}
	printf("moving: %d kinds of roof room straight up\n", up);
	CHECK(up >= 5);

	// A tower in which TowerUp 1.4 did that without the floor
	World mended(1);
	bool isMended = false;
	std::ifstream file("games/tests/data/floating.tower", std::ios::binary);
	std::stringstream floating;
	floating << file.rdbuf();
	CHECK(mended.Load(floating.str(), &isMended) && isMended);
	check_world(mended);
	run(mended, kDayTicks / 4);
	check_world(mended);
}


// Building again costs money, and so does undoing a sale.
static void
test_debt()
{
	for (const GameKind game : { kNormalGame, kFreeGame }) {
		World world(6, kCitySite, game);
		world.SetMoney(10000000);
		world.SetStars(3);
		CHECK(world.BuildGround(kLobby, 0, 60, 60) == kBuilt);
		CHECK(world.BuildGround(kFloor, 1, 60, 60) == kBuilt);
		CHECK(world.Build(kShop, 1, 60) == kBuilt);
		for (int i = 0; i < 3; i++)
			CHECK(world.Build(kOffice, 1, 80 + i * 8) == kBuilt);
		for (int i = 0; i < 3; i++)
			CHECK(world.Undo());
		// Spent on what cannot be undone
		world.SetMoney(10000);
		const std::string before = built_text(world);
		BuildResult why = kBuilt;
		CHECK(world.Redo(&why) == (game == kFreeGame));
		if (game == kFreeGame) {
			CHECK(why == kBuilt);
			continue;
		}
		CHECK(why == kNoMoney && built_text(world) == before
			&& world.Money() == 10000 && world.CanRedo());
		check_world(world);
		// The step is still there when there is enough.
		world.SetMoney(1000000);
		CHECK(world.Redo(&why) && why == kBuilt);
		CHECK(world.Undo() && world.Undo());
		// Taking back a step that brings money never needs any.
		world.SetMoney(-500);
		CHECK(world.Undo(&why));
	}

	// Art: the same price on the button, when it moves, and when it is built
	World art(6);
	art.SetMoney(10000000);
	art.SetStars(5);
	for (int floor = 0; floor <= 15; floor++) {
		CHECK(art.BuildGround(floor % 15 == 0 ? kLobby : kFloor, floor, 60,
			60) == kBuilt);
	}
	for (const int floor : { 0, 15 }) {
		for (int i = 0; i < 2; i++) {
			const int x = 60 + i * 20;
			int64_t asked = 0;
			CHECK(art.Build(kLobbyArt, floor, x, true, &asked) == kBuilt);
			const int64_t money = art.Money();
			CHECK(art.Build(kLobbyArt, floor, x) == kBuilt);
			const Room& built = *art.RoomAt(floor, x);
			CHECK(art.Money() == money - asked && asked
				== World::RoomCost(kLobbyArt, floor, built.look));
		}
	}
	const Room& fountain = *art.RoomAt(0, 60);
	const int64_t money = art.Money();
	const int64_t price = World::MoveCost(fountain, 15);
	CHECK(price == World::ArtCost(fountain.look) / 10);
	CHECK(World::RoomCost(kLobbyArt, 90, 1)
		> World::RoomCost(kLobbyArt, 15, 1));
	CHECK(art.Move(fountain.id, 15, 100) == kBuilt
		&& art.Money() == money - price);

	// Each result by the sea and in the mountains
	World coast(6, kCoastSite);
	coast.SetMoney(100000000);
	coast.SetStars(5);
	World mountains(6, kMountainSite);
	mountains.SetMoney(100000000);
	mountains.SetStars(5);
	for (World* const world : { &coast, &mountains }) {
		CHECK(world->BuildGround(kLobby, 0, 60, 60) == kBuilt);
		for (int floor = -1; floor >= -5; floor--)
			CHECK(world->BuildGround(kFloor, floor, 60, 60) == kBuilt);
	}
	CHECK(coast.BuildGround(kFloor, -6, 60, 10) == kTooWet);
	CHECK(mountains.Build(kMetro, -5, 60) == kNotHere);
}


// Fifty steps back, and forth again
static void
test_steps()
{
	World world(6);
	world.SetMoney(600000000);
	world.SetStars(5);
	std::vector<std::string> texts;
	texts.push_back(built_text(world));
	const auto note = [&](bool done) {
		if (done)
			texts.push_back(built_text(world));
	};
	note(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	for (int floor = 1; floor <= 8; floor++)
		note(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	note(world.BuildLift(kNormalLift, 0, 5, 100) == kBuilt);
	const int lift = world.LiftAt(0, 100)->id;
	note(world.AddCar(lift) == kBuilt);
	note(world.StretchLift(lift, 0, 8) == kBuilt);
	for (int i = 0; i < 20; i++) {
		note(world.Build(i % 3 == 0 ? kOffice : i % 3 == 1 ? kHomeSmall
			: kHotelDouble, 1 + i % 7, 60 + i % 4 * 8) == kBuilt);
		run(world, 60);
		texts.back() = built_text(world);
	}
	const Room some = world.Rooms().begin()->second;
	note(world.Move(some.id, 8, 110) == kBuilt);
	world.RemoveCar(lift);
	note(true);
	note(world.Remove(8, 110));
	note(world.Remove(0, 100));
	const int steps = texts.size() - 1;
	CHECK(steps > 25 && steps <= World::kMostSteps && !world.CanRedo());
	// People have moved in since: only what stands where is compared.
	const auto stands = [](const World& of) {
		std::ostringstream text;
		for (int floor = 0; floor < 10; floor++) {
			for (int x = 60; x < 150; x++) {
				const Room* const room = of.RoomAt(floor, x);
				text << (room == NULL ? 0 : room->id) << ' '
					<< (int)of.GroundAt(floor, x) << ' ';
			}
		}
		for (const auto& pair : of.Lifts()) {
			text << pair.second.id << ' ' << pair.second.bottom << ' '
				<< pair.second.top << ' ' << pair.second.cars.size();
		}
		return text.str();
	};
	std::vector<std::string> back;
	const std::string end = stands(world);
	const int64_t money = world.Money();
	for (int i = 0; i < steps; i++) {
		back.push_back(stands(world));
		CHECK(world.CanUndo() && world.Undo());
		check_world(world);
		check_kept(world);
	}
	CHECK(!world.CanUndo() && !world.Undo() && world.Rooms().empty()
		&& world.TopFloor() < 0);
	CHECK(built_text(world) == texts[0]);
	for (int i = steps - 1; i >= 0; i--) {
		CHECK(world.CanRedo() && world.Redo());
		CHECK(stands(world) == back[i]);
		check_world(world);
		check_kept(world);
	}
	CHECK(!world.CanRedo() && stands(world) == end
		&& world.Money() == money);
	run(world, kDayTicks / 4);
	check_world(world);
	// Something new, and there is nothing to do again.
	CHECK(world.Undo() && world.CanRedo());
	CHECK(world.BuildGround(kFloor, 9, 60, 10) == kBuilt && !world.CanRedo());
	// No more than fifty
	for (int i = 0; i < 60; i++)
		CHECK(world.BuildGround(kFloor, 9, 71 + i, 1) == kBuilt);
	int count = 0;
	while (world.Undo())
		count++;
	CHECK(count == World::kMostSteps);
	printf("steps: %d back and forth\n", steps);
}


// Patients of the medical center, and shops without customers
static void
test_customers()
{
	World world(14);
	world.SetMoney(600000000);
	world.SetStars(3);
	CHECK(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	// One slow lift for many people
	CHECK(world.BuildLift(kNormalLift, -1, 12, 100) == kBuilt);
	for (int floor = 1; floor <= 12; floor++) {
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
		for (int i = 0; i < 4; i++) {
			CHECK(world.Build(kOffice, floor, 60 + i * 8) == kBuilt);
			CHECK(world.Build(kOffice, floor, 104 + i * 8) == kBuilt);
		}
	}
	CHECK(world.BuildGround(kFloor, -1, 60, 90) == kBuilt);
	CHECK(world.Build(kMedical, -1, 110) == kBuilt);
	const int medical = world.RoomAt(-1, 110)->id;
	// Nobody can get to this one.
	CHECK(world.BuildGround(kLobby, 0, 180, 20) == kBuilt);
	CHECK(world.Build(kShop, 1, 180) == kBuilt);
	const int lonely = world.RoomAt(1, 180)->id;
	int patients = 0;
	int waiting = 0;
	int complained = 0;
	int64_t earned = 0;
	for (int tick = 0; tick < 12 * kDayTicks; tick++) {
		world.Tick();
		const Room& room = *world.FindRoom(medical);
		patients = std::max(patients, room.today);
		int with = 0;
		int waits = 0;
		for (const int id : room.inside) {
			if (world.WaitsForDoctor(*world.FindPerson(id)))
				waits++;
			else
				with++;
		}
		CHECK(waits + with <= World::kPatients + 6);
		// At midnight the day of those who wait begins anew.
		if (world.Minute() > 60)
			CHECK(with <= World::kPatients);
		waiting = std::max(waiting, waits);
		for (const News& news : world.TakeNews()) {
			if (news.kind == kNewsFewCustomers && news.room == lonely) {
				complained++;
				CHECK(world.IsSlow(*world.FindRoom(lonely)));
			}
		}
	}
	printf("customers: %d patients on a day, %d waiting\n", patients, waiting);
	CHECK(patients > 4 && complained == 1);
	// It complains, and it stays.
	const Room& shop = *world.FindRoom(lonely);
	earned = shop.earned;
	CHECK(shop.state == kUsed && world.IsSlow(shop) && earned == 0
		&& shop.slow > 6);
	check_kept(world);
	World other(1);
	CHECK(other.Load(world.Save()));
	CHECK(other.FindRoom(lonely)->slow == shop.slow);
}


// A file with one other number. "at" counts the numbers after the magic.
static std::string
with_number(const std::string& kept, int at, const std::string& number)
{
	size_t from = 9;
	while (at-- > 0)
		from = kept.find(' ', from) + 1;
	std::string other(kept);
	other.replace(from, kept.find(' ', from) - from, number);
	return other;
}


static void
test_vip()
{
	World world(31);
	world.SetMoney(600000000);
	world.SetStars(3);
	build_tower(world, 29);
	const auto has = [&world](int kind) {
		const std::vector<int> missing = world.Missing();
		return std::find(missing.begin(), missing.end(), kind)
			!= missing.end();
	};
	CHECK(!has(kRestaurant));
	world.Remove(1, 110);
	CHECK(has(kRestaurant));
	CHECK(world.Build(kRestaurant, 1, 108) == kBuilt);
	CHECK(world.BuildGround(kFloor, -1, 60, 40) == kBuilt);
	CHECK(world.BuildGround(kFloor, -2, 60, 40) == kBuilt);
	CHECK(world.Build(kRamp, -1, 60) == kBuilt);
	CHECK(world.Build(kParking, -1, 70) == kBuilt);
	CHECK(world.Build(kMedical, -1, 80) == kBuilt);
	CHECK(world.Build(kRecycling, -3, 60) == kBuilt);
	// One that is taken away while the VIP sleeps in it, three times
	int came = 0;
	int gone = 0;
	for (int day = 0; day < 60 && came < 3; day++) {
		// Housekeeping has more than it can do here.
		const Room* const suite = world.RoomAt(29, 85);
		if (suite != NULL && suite->state != kEmpty)
			world.Remove(29, 85);
		if (world.Count(kHotelSuite) == 0)
			CHECK(world.Build(kHotelSuite, 29, 85) == kBuilt);
		for (int i = 0; i < kDayTicks / 20; i++) {
			run(world, 20);
			bool comes = false;
			for (const News& news : world.TakeNews()) {
				comes = comes || news.kind == kNewsJudgeComes;
				gone += news.kind == kNewsJudgeUnhappy
					&& news.value == kJudgeNoSuite;
			}
			if (!comes)
				continue;
			came++;
			for (const auto& pair : world.Rooms()) {
				if (pair.second.kind == kHotelSuite) {
					world.Remove(pair.second.floor, pair.second.x);
					break;
				}
			}
			check_kept(world);
		}
	}
	for (const News& news : world.TakeNews()) {
		gone += news.kind == kNewsJudgeUnhappy
			&& news.value == kJudgeNoSuite;
	}
	printf("VIP: %d people, came %d times, %d without a suite\n",
		world.Population(), came, gone);
	CHECK(came == 3 && gone == 3);

	// The price of a home is a choice until it is sold.
	int sold = -1;
	for (const auto& pair : world.Rooms()) {
		if (is_home(pair.second.kind) && pair.second.state == kUsed)
			sold = pair.first;
	}
	CHECK(sold >= 0 && !world.SetRent(sold, 3));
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
	world.TakeNews();
	run(world, 400);
	CHECK(world.FindRoom(room) == NULL);
	// The office beside it may have caught fire too.
	CHECK(count_news(world, kNewsBurned, kOffice, 3) >= 1);
	// The player demolishes what burns, in a tower without another fire.
	world = World(5);
	world.SetMoney(60000000);
	world.SetStars(3);
	build_tower(world, 10);
	run(world, kDayTicks);
	const int next = world.RoomAt(3, 70)->id;
	world.StartFire(next);
	CHECK(world.CanCallBrigade());
	const int64_t before = world.Money();
	CHECK(world.CallBrigade() && !world.CallBrigade());
	CHECK(world.Money() == before - world.BrigadeCost());
	world.TakeNews();
	CHECK(world.Remove(3, 70) && world.FireCount() == 0);
	CHECK(count_news(world, kNewsFireOut, kRoomKinds, 0) == 1);
	check_world(world);
	world.StartThreat();
	CHECK(world.IsThreatened() && world.PayThreat());
	CHECK(!world.IsThreatened());
	const size_t rooms = world.Rooms().size();
	world.StartThreat();
	run(world, 1300);
	CHECK(world.Rooms().size() < rooms);
	bool told = false;
	for (const News& news : world.TakeNews())
		told = told || (news.kind == kNewsThreatDone
			&& news.what != kRoomKinds && news.floor != 0);
	CHECK(told);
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
			check_world(other);
			run(other, 60);
			check_world(other);
		}
	}

	// Each number by itself, with what is worst
	int numbers = -1;
	for (const char c : kept)
		numbers += c == ' ';
	numbers--;
	int single = 0;
	for (int i = 0; i < numbers; i++) {
		// Most of them are the ground and people alike.
		if (i > 700 && i % 7 != 0)
			continue;
		for (const char* const number : { "-1", "2147483640", "-2147483640",
				"99999", "0", "nan" }) {
			World other(1);
			if (!other.Load(with_number(kept, i, number)))
				continue;
			single++;
			check_world(other);
			for (const auto& pair : other.People())
				CHECK(person_name(pair.second) != NULL);
			for (const auto& pair : other.Rooms())
				CHECK(other.Quality(pair.second, NULL, NULL) <= 1);
			run(other, i % 20 == 0 ? kDayTicks / 4 : 30);
			check_world(other);
			check_kept(other);
		}
	}
	printf("one other number: %d of %d could be read\n", single, numbers);
	World other(1);
	CHECK(!other.Load(kept.substr(0, kept.size() - 3) + "7 end"));
	printf("damaged files: %d of 1500 could be read\n", read);
}


// The place, the kind of game and what is new to do in 1.4
static void
test_play()
{
	// The ground near the sea is wet, and there is no metro in the mountains.
	World coast(3, kCoastSite);
	coast.SetMoney(60000000);
	coast.SetStars(5);
	CHECK(coast.BuildGround(kLobby, 0, 90, 50) == kBuilt);
	for (int floor = -1; floor >= -5; floor--)
		CHECK(coast.BuildGround(kFloor, floor, 90, 50) == kBuilt);
	CHECK(coast.BuildGround(kFloor, -6, 90, 50) == kTooWet);
	CHECK(coast.Build(kStorage, -6, 90) == kTooWet);
	CHECK(coast.BuildLift(kNormalLift, -6, 0, 100) == kTooWet);
	CHECK(coast.BuildLift(kNormalLift, -5, 0, 100) == kBuilt);
	CHECK(coast.StretchLift(coast.LiftAt(0, 100)->id, -6, 0) == kTooWet);
	CHECK(coast.Build(kMetro, -5, 104) == kBuilt);
	World alps(3, kMountainSite);
	alps.SetMoney(60000000);
	alps.SetStars(4);
	CHECK(alps.BuildGround(kLobby, 0, 90, 50) == kBuilt);
	CHECK(alps.Build(kMetro, -5, 104) == kNotHere);
	CHECK(alps.TheSeason() == kSpring);
	const std::vector<int> missing = alps.Missing();
	CHECK(std::find(missing.begin(), missing.end(), (int)kTramStop)
		!= missing.end());
	CHECK(std::find(missing.begin(), missing.end(), (int)kMetro)
		== missing.end());
	run(alps, 6 * kDayTicks);
	CHECK(alps.TheSeason() == kWinter);
	run(alps, 3 * kDayTicks);
	CHECK(alps.TheSeason() == kWinter);
	run(alps, 3 * kDayTicks);
	CHECK(alps.TheSeason() == kSpring && alps.Year() == 2);
	CHECK(alps.History().size() == 4);

	// The island is wet and has no metro; the desert has dry ground. Neither
	// ever has snow, and each has assignments that are nowhere else.
	int rainy[kSites] = { 0, 0, 0, 0, 0 };
	for (const Site site : { kCitySite, kIslandSite, kDesertSite }) {
		World warm(3, site, kFreeGame, true);
		warm.SetStars(4);
		build_tower(warm, 9);
		CHECK(warm.TheSite() == site);
		CHECK((warm.BuildGround(kFloor, -6, 90, 1, true) == kTooWet)
			== (site == kIslandSite));
		CHECK((warm.Build(kMetro, -5, 4, true) == kNotHere)
			== (site == kIslandSite));
		std::set<int> given;
		for (int i = 0; i < 48; i++) {
			run(warm, kDayTicks);
			rainy[site] += warm.TheWeather() >= kRain;
			CHECK(site == kCitySite || warm.TheWeather() != kSnow);
			for (const Task& task : warm.Tasks())
				given.insert(task.kind);
			warm.SwapTask(i % 3);
		}
		CHECK((given.count(kTaskBeach) > 0) == (site == kIslandSite));
		CHECK((given.count(kTaskOasis) > 0) == (site == kDesertSite));
		CHECK(given.count(kTaskTerrace) == 0 || site == kIslandSite);
		CHECK(given.count(kTaskCool) == 0 || site == kDesertSite);
		check_kept(warm);
		// Cooling costs more there, and heating less.
		World city(3, kCitySite, kFreeGame);
		city.SetStars(4);
		build_tower(city, 9);
		World same(3, site, kFreeGame);
		same.SetStars(4);
		build_tower(same, 9);
		if (site == kIslandSite || site == kDesertSite) {
			CHECK(same.EnergyOf(kSummer, kClear).power
				> city.EnergyOf(kSummer, kClear).power
				* (site == kDesertSite ? 1.1f : 1.02f));
			CHECK(same.EnergyOf(kWinter, kClear).gas
				< city.EnergyOf(kWinter, kClear).gas / 3);
		}
	}
	CHECK(rainy[kDesertSite] < rainy[kCitySite]);

	// Only a day of summer counts for staying cool.
	World cool(3, kDesertSite, kFreeGame, true);
	cool.SetStars(3);
	CHECK(cool.BuildGround(kLobby, 0, 60, 60) == kBuilt);
	CHECK(cool.BuildGround(kFloor, 1, 60, 60) == kBuilt);
	CHECK(cool.Build(kSolar, 1, 60) == kBuilt);
	run(cool, kDayTicks);
	cool.SetTask(0, kTaskCool, 2);
	while (cool.TheSeason() != kSummer) {
		CHECK(!cool.Tasks()[0].done);
		run(cool, kDayTicks);
	}
	run(cool, kDayTicks / 2);
	CHECK(cool.Tasks()[0].kind == kTaskCool && !cool.Tasks()[0].done);
	bool cooled = false;
	cool.TakeNews();
	for (int i = 0; i < 3 * kDayTicks; i++) {
		cool.Tick();
		// Another assignment takes its place on the same day.
		for (const News& news : cool.TakeNews()) {
			cooled = cooled || (news.kind == kNewsTaskDone
				&& news.value == kTaskCool);
		}
	}
	CHECK(cooled);

	// Money that does not run out is still counted.
	World rich(3, kCitySite, kFreeGame);
	const int64_t had = rich.Money();
	CHECK(rich.BuildGround(kLobby, 0, 60, 120) == kBuilt);
	for (int floor = 1; floor <= 60; floor++)
		CHECK(rich.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	CHECK(rich.Money() == had && rich.ThisQuarter().building < -2000000);
	CHECK(World(3, kCitySite, kRelaxedGame).Money() == 10000000);
	World poor(3);
	CHECK(!poor.CanPay(2000001) && rich.CanPay(2000001));
	World calm(5, kCitySite, kRelaxedGame);
	calm.SetMoney(600000000);
	calm.SetStars(5);
	build_tower(calm, 9);
	for (int i = 0; i < 60; i++) {
		run(calm, kDayTicks);
		CHECK(calm.FireCount() == 0 && !calm.IsThreatened());
	}

	// What the tower is known for: once, from three stars
	World world(31, kCitySite, kNormalGame, true);
	world.SetMoney(600000000);
	world.SetStars(2);
	build_tower(world, 9);
	CHECK(!world.Choose(kBusinessTower));
	world.SetStars(3);
	const Room* office = NULL;
	for (const auto& pair : world.Rooms()) {
		if (pair.second.kind == kOffice)
			office = &pair.second;
	}
	const int64_t before = world.IncomeOf(*office);
	CHECK(!world.Choose(kNoCharacter) && world.Choose(kBusinessTower));
	CHECK(world.IncomeOf(*office) == before * 11 / 10);
	CHECK(!world.Choose(kHotelTower)
		&& world.TheCharacter() == kBusinessTower);

	// Tasks: three different ones, and one done brings its reward once.
	run(world, kDayTicks);
	CHECK(world.HasTasks() && world.Tasks().size() == 3);
	CHECK(world.Tasks()[0].kind != world.Tasks()[1].kind
		&& world.Tasks()[1].kind != world.Tasks()[2].kind
		&& world.Tasks()[0].kind != world.Tasks()[2].kind);
	const TaskKind old = world.Tasks()[1].kind;
	CHECK(world.CanSwapTask() && world.SwapTask(1)
		&& world.Tasks()[1].kind != old);
	CHECK(!world.CanSwapTask() && !world.SwapTask(0));
	world.TakeNews();
	world.SetTask(0, kTaskOffices, 1);
	world.SetTask(1, kTaskQuick, 1);
	world.SetTask(2, kTaskArt, 4);
	run(world, 300);
	CHECK(world.Tasks()[0].done && !world.Tasks()[2].done);
	int rewards = 0;
	for (const News& news : world.TakeNews()) {
		rewards += news.kind == kNewsTaskDone && news.value == kTaskOffices
			&& news.money == 22000;
	}
	CHECK(rewards == 1);
	check_kept(world);
	run(world, kDayTicks);
	CHECK(world.Tasks().size() == 3);
	for (const Task& task : world.Tasks())
		CHECK(task.kind != kTaskOffices || !task.done);

	// A car that was a reward costs nothing, also when it is taken back.
	World lift(3, kCitySite, kNormalGame, true);
	lift.SetMoney(60000000);
	lift.SetStars(2);
	build_tower(lift, 9);
	int waits = 0;
	for (int day = 0; day < 30 && lift.FreeCars() == 0; day++) {
		lift.SetTask(0, kTaskQuick, 1);
		run(lift, kDayTicks);
		waits++;
	}
	printf("a free car after %d days\n", waits);
	CHECK(lift.FreeCars() > 0);
	const int cars = lift.FreeCars();
	const int64_t money = lift.Money();
	const int id = lift.Lifts().begin()->first;
	CHECK(lift.AddCar(id) == kBuilt);
	CHECK(lift.Money() == money && lift.FreeCars() == cars - 1);
	CHECK(lift.Undo() && lift.FreeCars() == cars && lift.Money() == money);
	CHECK(lift.Redo() && lift.FreeCars() == cars - 1);

	// The explanation goes on when what it asks is there.
	World first(3);
	first.SetGuide(1);
	CHECK(!first.CheckGuide());
	CHECK(first.BuildGround(kLobby, 0, 100, 24) == kBuilt);
	CHECK(first.CheckGuide() && first.GuideStep() == 2);
	{
		// Without the lobby it asks for one again, and goes on after that.
		World back = first;
		CHECK(back.Undo());
		CHECK(!back.CheckGuide() && back.GuideStep() == 1);
		CHECK(back.Redo());
		CHECK(back.CheckGuide() && back.GuideStep() == 2);
	}
	CHECK(first.Build(kOffice, 1, 104) == kBuilt);
	CHECK(first.CheckGuide() && !first.CheckGuide());
	CHECK(first.Build(kStairs, 0, 100) == kBuilt);
	CHECK(first.CheckGuide() && first.GuideStep() == 4);
	CHECK(first.Build(kHomeSmall, 1, 112) == kBuilt);
	CHECK(first.CheckGuide());
	CHECK(first.Build(kCoffeeBar, 2, 104) == kBuilt);
	CHECK(first.CheckGuide() && first.GuideStep() == 6);
	CHECK(!first.CheckGuide());
	check_kept(first);

	// Where it points at, the step can be done, up to the end.
	World second(4);
	second.SetGuide(1);
	for (int step = 1; step < kGuideSteps; step++) {
		CHECK(second.GuideStep() == step);
		const GuideSpot spot = second.TheGuideSpot();
		CHECK(spot.cells > 0 && spot.top >= spot.floor);
		const BuildResult result = step == 1
			? second.BuildGround(kLobby, spot.floor, spot.x, spot.cells)
			: second.Build(step == 2 ? kOffice : step == 3 ? kStairs
				: step == 4 ? kHomeSmall : kFastFood, spot.floor, spot.x);
		CHECK(result == kBuilt);
		CHECK(second.CheckGuide());
	}
	CHECK(second.TheGuideSpot().cells == 0);
	check_kept(second);

	// Everything that a step offers fits in its frame, also when the player
	// skips steps.
	for (int skips = 0; skips < 32; skips++) {
		for (const int cells : { 24, 40 }) {
			World tour(4);
			tour.SetGuide(1);
			for (int step = 1; step < kGuideSteps; step++) {
				const GuideSpot spot = tour.TheGuideSpot();
				if (step == 1) {
					CHECK(tour.BuildGround(kLobby, 0, spot.x, cells)
						== kBuilt);
				} else {
					CHECK(spot.cells > 0);
				}
				const bool full = (skips & ~1) == 0;
				if (step == 2) {
					CHECK(tour.Build(kOffice, spot.floor, spot.x, true)
						== kBuilt);
				} else if (step == 3) {
					CHECK(tour.Build(kStairs, 0, spot.x, true) == kBuilt);
					CHECK(tour.BuildLift(kNormalLift, 0, 1, spot.x, true)
						== kBuilt);
				} else if (step == 4) {
					CHECK(tour.Build(kHomeSmall, spot.floor, spot.x, true)
						== kBuilt);
					CHECK(!full || (spot.floor == 1 && tour.Build(
						kHomeMedium, 1, spot.x, true) == kBuilt));
				} else if (step == 5) {
					CHECK(tour.Build(kCoffeeBar, spot.floor, spot.x, true)
						== kBuilt);
					CHECK(!full || tour.Build(kFastFood, spot.floor, spot.x,
						true) == kBuilt);
				}
				if (step > 1 && (skips & 1 << (step - 1)) != 0) {
					tour.SetGuide(step + 1);
					continue;
				}
				if (step == 2)
					CHECK(tour.Build(kOffice, spot.floor, spot.x) == kBuilt);
				if (step == 3 && skips % 2 == 0)
					CHECK(tour.Build(kStairs, 0, spot.x) == kBuilt);
				if (step == 3 && skips % 2 != 0) {
					CHECK(tour.BuildLift(kNormalLift, 0, 1, spot.x)
						== kBuilt);
				}
				if (step == 4) {
					CHECK(tour.Build(kHomeSmall, spot.floor, spot.x)
						== kBuilt);
				}
				if (step == 5) {
					CHECK(tour.Build(kCoffeeBar, spot.floor, spot.x)
						== kBuilt);
				}
				if (!tour.CheckGuide())
					tour.SetGuide(step + 1);
			}
		}
	}
}


// The guests who come back, reviews, feasts and surprises
static void
test_stories()
{
	World world(31);
	world.SetMoney(600000000);
	world.SetStars(5);
	build_tower(world, 12);
	for (int floor = 13; floor <= 15; floor++)
		CHECK(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	for (const int x : { 96, 99, 102 })
		CHECK(world.StretchLift(world.LiftAt(0, x)->id, 0, 15) == kBuilt);
	std::set<int> steps;
	std::set<int> feasts;
	int reviews = 0;
	int rainbows = 0;
	int stars = 0;
	int ghosts = 0;
	for (int day = 0; day < 60; day++) {
		if (day == 4)
			CHECK(world.Build(kLibrary, 13, 60) == kBuilt);
		if (day == 9)
			CHECK(world.Build(kHomeSmall, 15, 60) == kBuilt);
		if (day == 12) {
			CHECK(world.Build(kPub, 13, 80) == kBuilt);
			CHECK(world.Build(kTheater, 13, 108) == kBuilt);
			CHECK(world.Build(kRoofGarden, 16, 80) == kBuilt);
			CHECK(world.Build(kObservatory, 16, 110) == kBuilt);
		}
		if (day == 24)
			world.ShowPlay(world.RoomAt(13, 108)->id, true);
		bool rainbow = false;
		bool star = false;
		bool ghost = false;
		for (int i = 0; i < kDayTicks / 10; i++) {
			run(world, 10);
			rainbow = rainbow || world.HasRainbow();
			star = star || world.ShootingStar() >= 0;
			int floor = 0;
			float x = 0;
			if (world.Ghost(floor, x)) {
				ghost = true;
				CHECK(world.HasGround(floor, (int)x));
			}
			if (world.FeastNow() != kNoFeast) {
				feasts.insert(world.FeastNow());
				CHECK(world.FeastNow() == world.FeastToday()
					&& world.Day() % 3 == 1
					&& world.TheWeather() != kRain);
			}
		}
		rainbows += rainbow;
		stars += star;
		ghosts += ghost;
		for (const News& news : world.TakeNews()) {
			if (news.kind == kNewsStory)
				CHECK(steps.insert(news.value).second);
		}
		// Each of them is here once at most.
		int known[kKnownGuests] = {};
		for (const auto& pair : world.People()) {
			if (pair.second.known > 0)
				CHECK(++known[pair.second.known - 1] == 1);
		}
		check_world(world);
	}
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		CHECK(has_reviews(room.kind) || room.rated == 0);
		CHECK(room.reviews.size() <= 5 && (room.rated == 0
			? room.rating == 0 : room.rating >= 1 && room.rating <= 5));
		CHECK((World::MostSaid(room) >= 0) == (room.rated > 0));
		reviews += room.rated;
	}
	printf("%d steps of stories, %d feasts, %d reviews, %d rainbows, "
		"%d shooting stars, %d ghosts\n", (int)steps.size(),
		(int)feasts.size(), reviews, rainbows, stars, ghosts);
	for (int i = 0; i < kKnownGuests; i++)
		printf("story %d: step %d\n", i, world.StoryOf((KnownGuest)i).step);
	for (int i = 0; i < kKnownGuests; i++)
		CHECK(world.StoryOf((KnownGuest)i).step == 3);
	CHECK(steps.size() == 12 && feasts.size() == 4 && reviews > 500);
	CHECK(rainbows > 0 && stars > 3 && ghosts > 3);
	const int writer = world.FindKnown(kWriter);
	CHECK(writer >= 0 && world.FindPerson(writer)->kind == kResident
		&& strcmp(person_name(*world.FindPerson(writer)), "Ada Winter") == 0);
	check_kept(world);

	// Figures of each season, and of the one that goes on
	CHECK(world.History().size() == 20);
	CHECK(world.History().back().people > 100
		&& world.History().back().visitors > 100
		&& world.History().back().mood > 0.2f
		&& world.History().back().mood <= 1
		&& world.History().back().money.homes
			== world.LastQuarter().homes);
	CHECK(world.SoFar().money.homes == world.ThisQuarter().homes);
	bool carried = false;
	for (const auto& pair : world.Lifts())
		carried = carried || pair.second.lastCarried > 0;
	CHECK(carried);
}


// The VIP flies when there is a helipad, and the last star has its evening.
static void
test_title()
{
	World world(31);
	world.SetMoney(2000000000);
	world.SetStars(5);
	build_tower(world, 29);
	CHECK(world.BuildGround(kFloor, 30, 110, 40) == kBuilt);
	int byAir = 0;
	int happy = 0;
	bool seen = false;
	for (int floor = 31; floor <= 105; floor++) {
		CHECK(world.BuildGround(floor == 105 ? kLobby : kFloor, floor, 110, 40)
			== kBuilt);
	}
	CHECK(world.BuildLift(kExpressLift, 0, 105, 146) == kBuilt);
	CHECK(world.Build(kHelipad, 106, 120) == kBuilt);
	CHECK(world.Build(kHotelSuite, 29, 132) == kBuilt);
	CHECK(world.CanReach(106, 122));
	for (int day = 0; day < 60 && byAir < 2; day++) {
		// Housekeeping has more than it can do here.
		const Room* const suite = world.RoomAt(29, 132);
		if (suite->state != kEmpty && suite->people.empty()) {
			world.Remove(29, 132);
			CHECK(world.Build(kHotelSuite, 29, 132) == kBuilt);
		}
		for (int i = 0; i < kDayTicks / 20; i++) {
			run(world, 20);
			for (const News& news : world.TakeNews()) {
				if (news.kind == kNewsJudgeComes && news.value == 1) {
					byAir++;
					seen = world.FindPerson(news.person)->floor > 90;
				}
				happy += news.kind == kNewsJudgeHappy && news.money > 0;
			}
		}
	}
	printf("VIP by helicopter: %d times, %d happy\n", byAir, happy);
	CHECK(byAir == 2 && seen);
	check_kept(world);

	World small(4);
	small.SetMoney(60000000);
	small.SetStars(5);
	build_tower(small, 9);
	small.SetStars(6);
	CHECK(!small.Celebrates());
	run(small, kDayTicks);
	CHECK(!small.Celebrates());
}


static void
test_settings()
{
	// Each currency has a sign and a rate, and an own one those of the player.
	Preferences chosen;
	CHECK(in_currency(40000, currency_type(chosen)) == 40000);
	for (int i = 0; i < kCurrencies; i++) {
		chosen.currency = i;
		const CurrencyType type = currency_type(chosen);
		CHECK((type.sign[0] == 0) == (i == kOwnCurrency));
		CHECK(in_currency(1000, type) > 0);
		CHECK(in_currency(-1000, type) == -in_currency(1000, type));
	}
	chosen.currency = kYen;
	CHECK(in_currency(40000, currency_type(chosen)) == 6400000);
	chosen.currency = kOwnCurrency;
	chosen.ownRate = 2.5;
	chosen.ownAfter = 1;
	CHECK(in_currency(3, currency_type(chosen)) == 8);
	CHECK(currency_type(chosen).after);
	chosen.ownRate = 1000000;
	CHECK(in_currency(INT64_MAX, currency_type(chosen))
		== 9007199254740992LL);
	CHECK(in_currency(INT64_MIN, currency_type(chosen))
		== -9007199254740992LL);

	double rate = 7;
	CHECK(parse_rate("1,25", rate) && fabs(rate - 1.25) < 0.000001);
	// What the settings show comes back as the same rate.
	for (const char* const text : { "1000000", "0.0001", "1.25", "123456.789",
			"1.0856", "100", "161.72" }) {
		double again = 0;
		CHECK(parse_rate(text, rate) && rate_text(rate) == text
			&& parse_rate(rate_text(rate), again)
			&& fabs(again - rate) < 0.0000001);
	}
	CHECK(parse_rate(" 160 ", rate) && rate == 160);
	CHECK(parse_rate(".5", rate) && rate == 0.5);
	CHECK(parse_rate("0.0001", rate));
	rate = 7;
	for (const char* const wrong : { "", " ", ",", "0", "0,0", "-1", "1.2.3",
			"1,000.5", "1e5", "abc", "12 3", "99999999999999", "nan" }) {
		CHECK(!parse_rate(wrong, rate));
	}
	CHECK(rate == 7);

	CHECK(in_fahrenheit(0) == 32 && in_fahrenheit(100) == 212);
	CHECK(in_fahrenheit(-40) == -40);
	CHECK(in_feet(3.048) == 10);
	CHECK(clock_text(965, false) == "16:05");
	CHECK(clock_text(965, true) == "4:05 pm");
	CHECK(clock_text(0, true) == "12:00 am");
	CHECK(clock_text(720, true) == "12:00 pm");
	CHECK(clock_text(-1, false) == "23:59");
	CHECK(date_text(27, 12, 2026, kDayFirst) == "27-12-2026");
	CHECK(date_text(27, 12, 2026, kMonthFirst) == "12/27/2026");
	CHECK(date_text(7, 2, 2026, kYearFirst) == "2026-02-07");

	// What a file says is never more than what there is to choose.
	int count;
	const PreferenceField* const fields = preference_fields(count);
	Preferences first;
	CHECK(Preferences(first).Mend());
	for (int i = 0; i < count; i++) {
		for (int j = 0; j < i; j++) {
			CHECK(strcmp(fields[i].name, fields[j].name) != 0);
			CHECK(fields[i].member != fields[j].member);
		}
		for (const int value : { fields[i].least - 1, fields[i].most + 1,
				INT32_MIN, INT32_MAX }) {
			Preferences broken;
			broken.*fields[i].member = value;
			CHECK(!broken.Mend());
			CHECK(broken.*fields[i].member == first.*fields[i].member);
		}
		// Only that page goes back.
		for (int page = 0; page < 4; page++) {
			Preferences other;
			const int value = other.*fields[i].member == fields[i].least
				? fields[i].most : fields[i].least;
			other.*fields[i].member = value;
			reset_page(other, page);
			CHECK(other.*fields[i].member == (page == fields[i].page
				? first.*fields[i].member : value));
		}
	}
	first.ownRate = NAN;
	first.ownSign = "";
	CHECK(!first.Mend() && first.ownRate == 1 && !first.ownSign.empty());
	chosen = Preferences();
	chosen.images = 144;
	set_preferences(chosen);
	CHECK(current_preferences().images == 144);
	set_preferences(Preferences());

	// Warmer by day than at night, and as the place and the season are
	int warmest[kSites][4];
	int coldest[kSites][4];
	for (int site = 0; site < kSites; site++) {
		for (int i = 0; i < 4; i++) {
			warmest[site][i] = -100;
			coldest[site][i] = 100;
		}
		World world(5, (Site)site);
		while (world.Day() < 4 * kQuarterDays) {
			const int season = world.Day() / kQuarterDays;
			const int now = world.Temperature();
			warmest[site][season] = std::max(warmest[site][season], now);
			coldest[site][season] = std::min(coldest[site][season], now);
			CHECK(world.TheWeather() != kSnow || now <= 0);
			CHECK(world.TheWeather() != kRain || now > 0);
			world.Tick();
		}
	}
	for (int i = 0; i < 4; i++) {
		CHECK(warmest[kDesertSite][i] - coldest[kDesertSite][i] >= 12);
		CHECK(coldest[kIslandSite][i] >= 15);
	}
	CHECK(warmest[kDesertSite][1] > 38 && warmest[kDesertSite][1] < 52);
	CHECK(coldest[kMountainSite][3] < -3);
	CHECK(warmest[kCitySite][1] > warmest[kCitySite][3] + 10);
}


// A press on the map whose release got lost, and then a page that opens
static void
test_grip()
{
	Grip grip;
	CHECK(!grip.Holds(1));
	grip.Press();
	CHECK(grip.Holds(1));
	CHECK(!grip.Holds(0));
	CHECK(!grip.Holds(1));		// a later press elsewhere is not this one
	grip.Press();
	grip.Release();
	CHECK(!grip.Holds(1));

	// Beside the map it is the edge, not a place far away.
	const MapSpot far = map_spot(-470, -330, 170, 75, kCells, -12, 30);
	CHECK(far.cell == 0 && far.floor == 31);
	const MapSpot last = map_spot(900, 900, 170, 75, kCells, -12, 30);
	CHECK(last.cell == kCells && last.floor == -12);
	const MapSpot middle = map_spot(85, 37.5f, 170, 75, kCells, -12, 30);
	CHECK(middle.cell == kCells / 2.0f && middle.floor == 9.5f);
}


static void
test_chosen()
{
	struct Entry {
		int		person;
		int		known;
	};
	std::vector<Entry> entries = { { -1, 0 }, { 7, 1 }, { 9, -1 }, { 7, 1 } };
	int person = -1;
	CHECK(chosen_row(entries, person, -1) == -1);
	// Chosen on a page of her own, which only knows the guest
	CHECK(chosen_row(entries, person, 1) == 1 && person == 7);
	// She left, and came back as another person.
	entries[1].person = -1;
	CHECK(chosen_row(entries, person, 1) == 1 && person == -1);
	entries[1].person = 12;
	CHECK(chosen_row(entries, person, 1) == 1 && person == 12);
	person = 9;
	CHECK(chosen_row(entries, person, -1) == 2 && person == 9);
	person = 30;
	CHECK(chosen_row(entries, person, -1) == -1 && person == 30);

	// Enter after a search in which the one of before is not: the first
	int guest = -1;
	CHECK(row_to_open(entries, person, guest, false) == -1 && person == 30);
	CHECK(row_to_open(entries, person, guest, true) == 0 && person == -1
		&& guest == 0);
	person = 30;
	guest = 5;
	CHECK(row_to_open(entries, person, guest, false) == -1 && guest == 5);
	CHECK(row_to_open(entries, person, guest, true) == 0 && guest == 0);
	// The one that is chosen comes before the first, also with a new list.
	person = 9;
	guest = -1;
	CHECK(row_to_open(entries, person, guest, true) == 2 && person == 9);
	// Nothing chosen, and nobody found
	person = guest = -1;
	CHECK(row_to_open(entries, person, guest, false) == -1);
	person = 9;
	entries.clear();
	CHECK(row_to_open(entries, person, guest, true) == -1 && person == 9);
}


// Builders need time, and until they leave a room is of no use.
static void
test_works()
{
	CHECK(World::BuildTicks(kOffice) == kDayTicks / 12
		&& World::BuildTicks(kHotelSingle) == kDayTicks / 12
		&& World::BuildTicks(kCinema) == kDayTicks / 2
		&& World::BuildTicks(kMetro) == kDayTicks / 2
		&& World::BuildTicks(kHomeLarge) > World::BuildTicks(kOffice)
		&& World::BuildTicks(kStairs) == 0
		&& World::BuildTicks(kLobby) == 0);
	World world(5);
	world.SetMoney(600000000);
	world.SetStars(3);
	CHECK(world.BuildGround(kLobby, 0, 60, 60) == kBuilt);
	CHECK(world.BuildGround(kFloor, 1, 60, 30) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, 0, 1, 84) == kBuilt);
	while (world.Minute() < 540)
		world.Tick();
	CHECK(world.Build(kFastFood, 1, 60) == kBuilt);
	const int food = world.RoomAt(1, 60)->id;
	CHECK(world.Build(kHousekeeping, 1, 76) == kBuilt);
	const int staff = world.RoomAt(1, 76)->id;
	CHECK(world.Build(kOffice, 1, 90) == kBuilt);
	const int office = world.RoomAt(1, 90)->id;
	// The floor was there under the first ones, and not under the last.
	CHECK(!world.FindRoom(food)->rises && world.FindRoom(office)->rises);
	CHECK(world.Works().size() == 3 && world.Count(kOffice) == 1
		&& world.CountReady(kOffice) == 0);
	CHECK(world.Progress(*world.FindRoom(office)) == 0);
	CHECK(world.FindRoom(staff)->people.empty());
	CHECK(world.EnergyOf(kSummer, kClear).power > 0);
	run(world, 200);
	CHECK(world.Progress(*world.FindRoom(office)) > 0.6f
		&& world.Progress(*world.FindRoom(office)) < 0.7f);
	CHECK(!world.IsOpen(*world.FindRoom(food))
		&& world.FindRoom(food)->today == 0);
	world.StartFire(office);
	CHECK(world.FireCount() == 0);
	check_world(world);
	check_kept(world);

	// The builders go on in another place, after coming back, and in a file.
	CHECK(world.Move(office, 1, 98) == kBuilt);
	CHECK(world.Remove(1, 60) && world.Works().size() == 2);
	CHECK(world.Undo() && world.Works().size() == 3);
	World copy(1);
	bool mended = true;
	CHECK(copy.Load(world.Save(), &mended) && !mended
		&& copy.Works() == world.Works());
	run(world, 101);
	run(copy, 101);
	CHECK(world.Works() == copy.Works() && world.Works().size() == 1);
	CHECK(world.CountReady(kOffice) == 1
		&& world.CountReady(kHousekeeping) == 1
		&& world.FindRoom(staff)->people.size() == 3);
	check_world(world);
	run(world, World::BuildTicks(kFastFood));
	CHECK(world.Works().empty() && !world.FindRoom(office)->rises
		&& world.Progress(*world.FindRoom(food)) == 1
		&& world.IsOpen(*world.FindRoom(food)));
	run(world, 2 * kDayTicks);
	CHECK(world.FindRoom(food)->yesterday > 0
		&& world.FindRoom(office)->state == kUsed);

	// Undone and built again, or demolished and back, after a day part: the
	// builders have as much left as they had.
	CHECK(world.Build(kCinema, 2, 60) == kBuilt);
	const int cinema = world.RoomAt(2, 60)->id;
	run(world, 600);
	for (int i = 0; i < 2; i++) {
		const float done = world.Progress(*world.FindRoom(cinema));
		CHECK(done > 0.3f && done < 0.4f);
		CHECK(i == 0 ? world.Undo() : world.Remove(2, 60));
		CHECK(world.FindRoom(cinema) == NULL && world.Works().empty());
		run(world, World::BuildTicks(kCinema));
		CHECK(i == 0 ? world.Redo() : world.Undo());
		CHECK(world.Progress(*world.FindRoom(cinema)) == done
			&& world.Works().size() == 1);
		check_world(world);
		check_kept(world);
	}
	run(world, World::BuildTicks(kCinema) - 601);
	CHECK(world.Works().size() == 1);
	run(world, 1);
	CHECK(world.Works().empty() && world.CountReady(kCinema) == 1);
	CHECK(world.Remove(2, 60));

	// Demolished before it was ready, and what a file says that cannot be
	CHECK(world.Build(kCinema, 2, 60) == kBuilt && world.Remove(2, 60)
		&& world.Works().empty());
	check_world(world);
	check_kept(world);
}


// A room is closed while the builders are in it, and everyone comes back.
static void
test_remodel()
{
	World world(7);
	world.SetMoney(600000000);
	world.SetStars(3);
	CHECK(world.BuildGround(kLobby, 0, 60, 60) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, 0, 4, 84) == kBuilt);
	std::vector<int> offices;
	for (int floor = 1; floor <= 4; floor++) {
		CHECK(world.BuildGround(kFloor, floor, 60, 60) == kBuilt);
		for (const int x : { 60, 68 }) {
			CHECK(world.Build(kOffice, floor, x, false, NULL, floor) == kBuilt);
			offices.push_back(world.RoomAt(floor, x)->id);
		}
	}
	CHECK(world.Build(kHomeLarge, 1, 90, false, NULL, 2, true) == kBuilt);
	const int home = world.RoomAt(1, 90)->id;
	CHECK(world.Build(kFastFood, 2, 90) == kBuilt);
	const int food = world.RoomAt(2, 90)->id;
	// Not while it is being built
	CHECK(!world.Remodel(offices[0], kPaintWork, 0, false));
	run(world, 3 * kDayTicks);
	while (world.IsWeekend() || world.Minute() < 610)
		world.Tick();
	Room& office = *world.FindRoom(offices[0]);
	CHECK(office.state == kUsed && !office.inside.empty()
		&& world.FindRoom(home)->state == kUsed);

	// Paint: an hour, the same style, and fresh for a season
	const std::vector<int> workers = office.people;
	int64_t money = world.Money();
	CHECK(world.Remodel(office.id, kPaintWork, 0, false));
	CHECK(world.Money() == money - World::WorkCost(office, kPaintWork)
		&& World::WorkCost(office, kPaintWork) < World::LookCost(kOffice));
	CHECK(!office.IsReady() && !office.IsNew() && office.inside.empty()
		&& office.people == workers);
	CHECK(!world.Remodel(office.id, kStyleWork, 5, false));
	run(world, World::WorkTicks(kOffice, kPaintWork) - 1);
	CHECK(!office.IsReady());
	const int look = office.look;
	run(world, 1);
	CHECK(office.IsReady() && office.look == look && world.IsFresh(office));
	run(world, 120);
	CHECK(!office.inside.empty() && office.people == workers);
	check_world(world);

	// A venue is closed, a home is empty for some hours.
	money = world.Money();
	CHECK(world.Remodel(food, kStyleWork, 5, false)
		&& world.Remodel(home, kLuxuryWork, 1, false));
	CHECK(world.Money() == money - World::LookCost(kFastFood)
		- World::FineCost(kHomeLarge));
	const std::vector<int> family = world.FindRoom(home)->people;
	World copy(1);
	bool mended = true;
	CHECK(copy.Load(world.Save(), &mended) && !mended);
	for (int i = 0; i < World::WorkTicks(kFastFood, kStyleWork) - 1; i++) {
		world.Tick();
		copy.Tick();
		CHECK(!world.IsOpen(*world.FindRoom(food))
			&& world.FindRoom(food)->inside.empty()
			&& world.FindRoom(home)->inside.empty());
	}
	CHECK(copy.Save() == world.Save());
	check_world(world);
	run(world, 1);
	CHECK(world.FindRoom(food)->look == 5 && world.IsOpen(
		*world.FindRoom(food)));
	run(world, 3 * kDayTicks / 24);
	CHECK(world.FindRoom(home)->fine && world.FindRoom(home)->look == 1
		&& world.FindRoom(home)->people == family);
	run(world, 600);
	CHECK(!world.FindRoom(home)->inside.empty());
	// Another style: it stays a luxury room, and has the styles of those.
	money = world.Money();
	CHECK(!world.Remodel(home, kStyleWork, 6, false)
		&& !world.Remodel(home, kLuxuryWork, 0, false));
	CHECK(world.Remodel(home, kStyleWork, 0, false));
	CHECK(world.Money() == money - World::LookCost(kHomeLarge));
	run(world, World::WorkTicks(kHomeLarge, kStyleWork));
	CHECK(world.FindRoom(home)->fine && world.FindRoom(home)->look == 0);
	// Back to the usual class
	CHECK(world.Remodel(home, kStandardWork, 6, false));
	run(world, World::WorkTicks(kHomeLarge, kStandardWork));
	CHECK(!world.FindRoom(home)->fine && world.FindRoom(home)->look == 6
		&& !world.Remodel(home, kStandardWork, 5, false));

	// A style for all of them leaves the other class alone.
	CHECK(copy.Load(world.Save(), &mended) && !mended);
	CHECK(copy.Remodel(offices[0], kLuxuryWork, 1, false));
	run(copy, World::WorkTicks(kOffice, kLuxuryWork));
	CHECK(copy.FindRoom(offices[0])->fine);
	const std::vector<int> usual = copy.RoomsFor(offices[1], kStyleWork, 5,
		true);
	CHECK(!usual.empty() && std::find(usual.begin(), usual.end(), offices[0])
		== usual.end());
	CHECK(copy.RoomsFor(offices[0], kStyleWork, 0, true)
		== std::vector<int>({ offices[0] }));
	CHECK(copy.RoomsFor(offices[1], kLuxuryWork, 0, true).size() == 7);

	// All of them, from the lowest floor up; those that look like it already
	// are left out.
	CHECK(world.RoomsFor(offices[0], kStyleWork, 2, true).size() == 6);
	money = world.Money();
	CHECK(world.Remodel(offices[0], kStyleWork, 2, true));
	CHECK(world.Money() == money - 6 * World::LookCost(kOffice)
		&& world.Plans().size() == 1);
	CHECK(world.Works() == std::set<int>({ offices[0], offices[1] }));
	CHECK(world.PlanFor(offices[7]) == &world.Plans()[0]
		&& world.PlanFor(offices[2]) == NULL
		&& !world.Remodel(offices[7], kPaintWork, 0, false));
	// One of them goes: its part is paid back.
	CHECK(world.Remove(4, 60));
	const int ticks = World::WorkTicks(kOffice, kStyleWork);
	run(world, ticks);
	CHECK(world.Works() == std::set<int>({ offices[4], offices[5] })
		&& world.FindRoom(offices[1])->look == 2);
	CHECK(copy.Load(world.Save(), &mended) && !mended
		&& copy.Plans().size() == 1);
	run(copy, 2 * ticks);
	CHECK(copy.Plans().empty() && copy.FindRoom(offices[7])->look == 2);
	int told = 0;
	for (const News& news : copy.TakeNews())
		told += news.kind == kNewsPlanDone && news.value == 5;
	CHECK(told == 1);
	money = world.Money();
	world.StopPlan(kOffice);
	CHECK(world.Money() == money + World::LookCost(kOffice));
	run(world, ticks);
	CHECK(world.Plans().empty() && world.FindRoom(offices[4])->look == 2
		&& world.FindRoom(offices[7])->look == 4);
	check_world(world);
	check_kept(world);
	run(world, kDayTicks);
	check_world(world);

	// The builders leave with a room that goes, and come back with it.
	CHECK(world.Remodel(food, kStyleWork, 1, false));
	run(world, 100);
	CHECK(world.Remove(2, 90) && world.Works().empty());
	run(world, 100);
	CHECK(world.Undo() && world.Works().size() == 1);
	run(world, World::WorkTicks(kFastFood, kStyleWork) - 100);
	CHECK(world.FindRoom(food)->look == 1 && world.Works().empty());
	// Without money there are no builders.
	world.SetMoney(10);
	CHECK(!world.Remodel(food, kPaintWork, 0, false)
		&& world.FindRoom(food)->IsReady());
}


// What lies under the ground, and the tower that is dug into it
static void
test_finds()
{
	for (int site = 0; site < kSites; site++) {
		std::set<RoomKind> found;
		for (int seed = 1; seed <= 12; seed++) {
			World world(seed, (Site)site, kFreeGame);
			CHECK(world.HiddenFinds() == 3);
			const int lowest = is_wet((Site)site) ? -5 : kLowestFloor;
			CHECK(world.BuildGround(kLobby, 0, 70, 60) == kBuilt);
			int id = 0;
			for (int floor = -1; floor >= lowest; floor--) {
				CHECK(world.HiddenFinds() == 3 || floor < -1);
				for (int x = 70; x < 130; x += 10) {
					const BuildResult result = world.BuildGround(kFloor, floor,
						x, 10);
					CHECK(result == kBuilt || result == kInTheWay);
					world.Tick();
				}
				for (const News& news : world.TakeNews()) {
					if (news.kind != kNewsFind)
						continue;
					id = news.room;
					const Room& room = *world.FindRoom(id);
					CHECK(is_find(room.kind) && room.IsClosedFind()
						&& !world.IsOpen(room) && world.IsReached(room)
						&& room.floor >= lowest
						&& room.floor + room.Floors() <= 0
						&& found.insert(room.kind).second + 1);
				}
			}
			// Whoever digs everything finds them all.
			CHECK(world.HiddenFinds() == 0 && id > 0);
			check_world(world);
			check_kept(world);
		}
		CHECK(found.size() == (has_metro((Site)site) ? 4 : 3)
			&& (has_metro((Site)site) || found.count(kOldStation) == 0));
	}

	World world(3);
	world.SetMoney(10000000);
	world.SetFind(kVault, -2, 5);
	CHECK(world.BuildGround(kLobby, 0, 70, 60) == kBuilt);
	CHECK(world.BuildGround(kFloor, -1, 70, 60) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, -2, 0, 100) == kBuilt);
	CHECK(world.Count(kVault) == 0);
	// Not before enough is dug, and not from the menu
	run(world, 2);
	CHECK(world.HiddenFinds() == 1 && world.Build(kVault, -2, 80)
		== kWrongFloor);
	CHECK(world.BuildGround(kFloor, -2, 94, 6) == kBuilt);
	CHECK(world.HiddenFinds() == 1);
	run(world, 1);
	CHECK(world.HiddenFinds() == 0 && world.Count(kVault) == 1);
	const Room* vault = NULL;
	for (const auto& pair : world.Rooms()) {
		if (pair.second.kind == kVault)
			vault = &pair.second;
	}
	CHECK(vault != NULL && vault->floor == -2 && vault->x == 102);
	const int id = vault->id;
	CHECK(!world.CanMove(*vault) && !world.Remodel(id, kStyleWork, 1, false));
	// The gold: once, and with undo it is back
	int64_t money = world.Money();
	CHECK(world.SellGold(id) && world.Money() == money + World::GoldValue());
	CHECK(world.FindRoom(id) == NULL && world.HasGround(-2, 104));
	CHECK(world.Undo() && world.Money() == money && world.FindRoom(id)
		!= NULL);
	CHECK(world.Redo() && world.Money() == money + World::GoldValue());
	CHECK(world.Undo());
	check_kept(world);
	// Or for visitors
	run(world, kDayTicks);
	CHECK(world.FindRoom(id)->yesterday == 0);
	money = world.Money();
	CHECK(world.OpenFind(id) && !world.OpenFind(id) && !world.SellGold(id));
	CHECK(world.Money() == money - World::OpenCost(kVault));
	check_kept(world);
	run(world, World::WorkTicks(kVault, kOpeningWork));
	CHECK(world.FindRoom(id)->look == 1 && !world.SellGold(id));
	run(world, 3 * kDayTicks);
	CHECK(world.FindRoom(id)->yesterday > 0);
	check_world(world);

}


// A dog goes out with who it belongs to, and comes home again.
static void
test_pets()
{
	World world(9);
	world.SetMoney(600000000);
	world.SetStars(3);
	CHECK(world.BuildGround(kLobby, 0, 60, 70) == kBuilt);
	CHECK(world.BuildLift(kNormalLift, 0, 6, 84) == kBuilt);
	std::vector<int> homes;
	for (int floor = 1; floor <= 6; floor++) {
		CHECK(world.BuildGround(kFloor, floor, 60, 70) == kBuilt);
		for (const int x : { 62, 86, 100, 114 }) {
			CHECK(world.Build(kHomeLarge, floor, x) == kBuilt);
			homes.push_back(world.RoomAt(floor, x)->id);
		}
	}
	run(world, 4 * kDayTicks);
	int used = 0;
	for (const int id : homes)
		used += world.FindRoom(id)->state == kUsed;
	const int had = world.Pets().size();
	CHECK(used > 15 && had > used / 5 && had < used * 4 / 5);
	for (size_t i = 0; i < homes.size(); i++)
		world.AddPet(homes[i], i % kPetLooks);
	CHECK((int)world.Pets().size() == used);
	CHECK(world.AddPet(homes[0], 1) == -1);
	check_kept(world);
	std::set<int> out;
	int early = 0;
	for (int i = 0; i < 2 * kDayTicks; i++) {
		world.Tick();
		for (const auto& pair : world.Pets()) {
			if (pair.second.out && out.insert(pair.first).second)
				early += world.Minute() < 720;
		}
		if (i % 500 == 0) {
			check_world(world);
			check_kept(world);
		}
	}
	size_t dogs = 0;
	for (const auto& pair : world.Pets())
		dogs += pair.second.look < kDogLooks;
	CHECK(out.size() >= dogs * 3 / 4 && early > 0);
	while (world.Minute() != 200)
		world.Tick();
	for (const auto& pair : world.Pets())
		CHECK(!pair.second.out);

	// It goes with the home, and comes back with it.
	const Pet pet = world.Pets().begin()->second;
	const Room home = *world.FindRoom(pet.room);
	CHECK(world.PetIn(home.id)->id == pet.id);
	CHECK(world.Remove(home.floor, home.x) && world.FindPet(pet.id) == NULL);
	check_world(world);
	CHECK(world.Undo() && world.FindPet(pet.id) != NULL);
	check_world(world);
	check_kept(world);
}


int
main(int argc, char** argv)
{
	// Without a name: all of them
	const std::string only(argc > 1 ? argv[1] : "");
	// These have their rooms at once, the others wait for the builders.
	const std::set<std::string> atOnce = { "building", "height", "cars",
		"cellar", "rooms", "income", "moving", "vip", "names" };
	World::BuildAtOnce(only.empty() || atOnce.count(only) > 0);
	if (only.empty() || only == "building")
		test_building();
	if (only.empty() || only == "height")
		test_height();
	if (only.empty() || only == "life")
		test_life();
	if (only.empty() || only == "trips")
		test_trips();
	if (only.empty() || only == "keeping")
		test_keeping();
	if (only.empty() || only == "random")
		test_random();
	if (only.empty() || only == "undo")
		test_undo();
	if (only.empty() || only == "staff")
		test_staff();
	if (only.empty() || only == "shorter")
		test_shorter();
	if (only.empty() || only == "names")
		test_names();
	if (only.empty() || only == "cars")
		test_cars();
	if (only.empty() || only == "station")
		test_station();
	if (only.empty() || only == "cellar")
		test_cellar();
	if (only.empty() || only == "lifts")
		test_lifts();
	if (only.empty() || only == "rooms")
		test_rooms();
	if (only.empty() || only == "income")
		test_income();
	if (only.empty() || only == "moving")
		test_moving();
	if (only.empty() || only == "debt")
		test_debt();
	if (only.empty() || only == "steps")
		test_steps();
	if (only.empty() || only == "customers")
		test_customers();
	if (only.empty() || only == "older")
		test_older();
	if (only.empty() || only == "vip")
		test_vip();
	if (only.empty() || only == "dangers")
		test_dangers();
	if (only.empty() || only == "damaged")
		test_damaged();
	if (only.empty() || only == "play")
		test_play();
	if (only.empty() || only == "stories")
		test_stories();
	if (only.empty() || only == "title")
		test_title();
	if (only.empty() || only == "settings")
		test_settings();
	if (only.empty() || only == "chosen")
		test_chosen();
	if (only.empty() || only == "grip")
		test_grip();
	World::BuildAtOnce(false);
	if (only.empty() || only == "works")
		test_works();
	if (only.empty() || only == "remodel")
		test_remodel();
	if (only.empty() || only == "finds")
		test_finds();
	if (only.empty() || only == "pets")
		test_pets();
	printf("towerup_test: ok\n");
	return 0;
}
