/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower and everyone in it.
 */


#include "World.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <queue>
#include <set>
#include <sstream>

#include "People.h"
#include "Places.h"


static const float kNever = 1e9f;
static const float kWalkSpeed = 0.3f;
	// meters in a tick
static const int kStreetNode = 0;
static const int kNoFloor = kLowestFloor - 1;
static const int kPatience = 900;
	// ticks before someone gives up on a lift
static const int kBrigadeTicks = 60;
	// before the fire brigade is there
static const int kMostIds = 2000000000;
static const int kMostTicks = 1000000000;
// The lowest floor near the sea
static const int kWetBelow = -5;
// The minute at which the party of a new title begins
static const int kPartyFrom = 1140;
// How well hotel rooms fill, against the city
static const float kSiteGuests[kSites] = { 1, 1, 1.2f, 1.25f, 1.1f };
static const float kGoodEnough = 0.45f;
static const float kTooBad = 0.32f;


static const RoomType kRoomTypes[kRoomKinds] = {
	// picture, cells, floors, stars, cost, looks, people, income, visitors,
	// upkeep, lowest, highest, noise
	{ "floor", 1, 1, 1, 400, 1, 0, 0, 0, 0, kLowestFloor, 163, 0 },
	{ "lobby", 1, 1, 1, 1000, 4, 0, 0, 0, 0, 0, 150, 0 },
	{ "bridge", 1, 1, 3, 3000, 1, 0, 0, 0, 0, 1, 163, 0 },
	{ "stairs", 4, 1, 1, 5000, 1, 0, 0, 0, 0, kLowestFloor, 162, 0 },
	{ "escalator", 7, 1, 2, 20000, 1, 0, 0, 0, 1500, kLowestFloor, 162, 0 },
	{ "home-small", 7, 1, 1, 60000, 10, 1, 95000, 0, 0, 1, 163, 0 },
	{ "home-medium", 9, 1, 1, 90000, 10, 3, 145000, 0, 0, 1, 163, 0 },
	{ "home-large", 13, 1, 2, 140000, 10, 4, 235000, 0, 0, 1, 163, 0 },
	{ "office", 8, 1, 1, 40000, 18, 4, 10000, 0, 0, 1, 163, 0 },
	{ "hotel-single", 4, 1, 2, 20000, 9, 1, 2000, 0, 0, 1, 163, 0 },
	{ "hotel-double", 6, 1, 2, 45000, 9, 2, 3500, 0, 0, 1, 163, 0 },
	{ "hotel-suite", 10, 1, 3, 100000, 7, 2, 8000, 0, 0, 1, 163, 0 },
	{ "fast-food", 14, 1, 1, 90000, 14, 0, 65, 60, 0, kLowestFloor, 163, 7 },
	{ "coffee-bar", 9, 1, 1, 50000, 10, 0, 55, 40, 0, kLowestFloor, 163, 4 },
	{ "restaurant", 15, 1, 2, 150000, 13, 0, 140, 50, 0, kLowestFloor, 163, 6 },
	{ "shop", 8, 1, 2, 70000, 20, 0, 110, 30, 0, kLowestFloor, 163, 3 },
	{ "cinema", 18, 2, 3, 400000, 3, 0, 130, 120, 0, kLowestFloor, 162, 10 },
	{ "party-hall", 18, 2, 3, 300000, 3, 0, 160, 80, 0, kLowestFloor, 162, 14 },
	{ "housekeeping", 8, 1, 2, 50000, 1, 3, 0, 0, 5000, kLowestFloor, 163, 0 },
	{ "security", 8, 1, 2, 100000, 1, 3, 0, 0, 8000, kLowestFloor, 163, 0 },
	{ "medical", 12, 1, 3, 200000, 1, 0, 0, 0, 10000, kLowestFloor, 163, 0 },
	{ "recycling", 12, 2, 3, 250000, 1, 0, 0, 0, 8000, kLowestFloor, -2, 8 },
	{ "parking", 3, 1, 3, 4000, 1, 0, 0, 0, 100, kLowestFloor, -1, 0 },
	{ "ramp", 9, 1, 3, 40000, 1, 0, 0, 0, 0, kLowestFloor, 9, 0 },
	{ "metro", 30, 2, 4, 900000, 1, 0, 0, 0, 30000, kLowestFloor, -4, 0 },
	{ "roof-garden", 10, 1, 2, 60000, 3, 0, 0, 25, 1500, 1, 163, 0 },
	{ "tram-stop", 14, 1, 3, 250000, 1, 0, 0, 0, 6000, 0, 0, 0 },
	{ "crown", 14, 2, 5, 3000000, 1, 0, 200, 80, 0, 60, 162, 0 },
	{ "gallery", 8, 1, 1, 15000, 1, 0, 0, 0, 0, 1, 152, 0 },
	{ "pub", 12, 1, 1, 80000, 10, 0, 90, 60, 0, kLowestFloor, 163, 9 },
	{ "solar", 8, 1, 2, 40000, 1, 0, 0, 0, 300, 1, 163, 0 },
	{ "helipad", 12, 1, 5, 5000000, 1, 0, 0, 0, 20000, 100, 163, 0 },
	{ "passage", 8, 1, 3, 16000, 3, 0, 0, 0, 500, kLowestFloor, -1, 0 },
	{ "museum", 18, 2, 3, 500000, 3, 0, 110, 120, 12000, kLowestFloor, -2, 0 },
	{ "aquarium", 18, 2, 4, 800000, 2, 0, 150, 140, 20000, kLowestFloor, -2, 0 },
	{ "spa", 14, 1, 3, 350000, 3, 0, 130, 50, 8000, kLowestFloor, -1, 0 },
	{ "archive", 10, 1, 2, 60000, 2, 0, 0, 0, 500, kLowestFloor, -1, 0 },
	{ "wine-cellar", 10, 1, 2, 90000, 2, 0, 0, 0, 1000, kLowestFloor, -1, 0 },
	{ "storage", 8, 1, 1, 50000, 3, 0, 0, 0, 500, kLowestFloor, -1, 0 },
	{ "machine-room", 12, 1, 2, 150000, 1, 0, 0, 0, 3000, kLowestFloor, -1, 0 },
	{ "station-hall", 30, 1, 4, 300000, 2, 0, 0, 0, 6000, kLowestFloor, -1, 0 },
	{ "metro", 30, 2, 4, 450000, 1, 0, 0, 0, 10000, kLowestFloor, -2, 0 },
	{ "metro", 30, 2, 4, 900000, 1, 0, 0, 0, 20000, kLowestFloor, -2, 0 },
	{ "garage", 3, 1, 3, 6000, 1, 0, 0, 0, 100, 1, 9, 0 },
	{ "theater", 22, 2, 3, 600000, 2, 0, 150, 160, 10000, kLowestFloor, 162, 6 },
	{ "disco", 14, 1, 2, 250000, 2, 0, 110, 90, 5000, kLowestFloor, 163, 14 },
	{ "library", 14, 1, 2, 180000, 2, 0, 0, 50, 4000, kLowestFloor, 163, 0 },
	{ "art-gallery", 14, 1, 3, 220000, 2, 0, 120, 50, 4000, kLowestFloor, 163, 0 },
	{ "conference", 20, 1, 3, 350000, 2, 0, 250, 90, 8000, kLowestFloor, 163, 0 },
	{ "shared-office", 16, 1, 2, 180000, 2, 0, 250, 30, 2000, kLowestFloor, 163, 0 },
	{ "panorama-bar", 14, 1, 3, 400000, 1, 0, 120, 70, 5000, 1, 163, 0 },
	{ "observatory", 12, 2, 4, 700000, 1, 0, 200, 40, 8000, 1, 162, 0 },
	{ "turbine", 4, 2, 2, 120000, 1, 0, 0, 0, 500, 1, 162, 0 },
	{ "lobby-art", 8, 1, 1, 25000, 4, 0, 0, 0, 0, 0, 150, 0 },
	{ "old-station", 24, 2, 1, 350000, 2, 0, 80, 100, 4000, kLowestFloor, -2, 0 },
	{ "vault", 14, 1, 1, 150000, 2, 0, 90, 50, 2000, kLowestFloor, -1, 0 },
	{ "bath", 18, 2, 1, 300000, 2, 0, 90, 110, 5000, kLowestFloor, -2, 0 },
	{ "cave", 18, 2, 1, 250000, 2, 0, 100, 120, 3000, kLowestFloor, -2, 0 }
};

static const LiftType kLiftTypes[kLiftKinds] = {
	{ 2, 1, 80000, 30000, 1000, 30, 12, 0.25f },
	{ 3, 3, 200000, 60000, 2000, 174, 24, 0.95f },
	{ 2, 2, 60000, 25000, 1000, 40, 12, 0.22f }
};

static const int kPeopleFor[] = { 0, 0, 80, 250, 700, 1500, 2400 };


bool World::sAtOnce = false;


const RoomType&
room_type(RoomKind kind)
{
	return kRoomTypes[kind];
}


// Where water is near below the ground
bool
is_wet(Site site)
{
	return site == kCoastSite || site == kIslandSite;
}


bool
has_metro(Site site)
{
	return site != kMountainSite && site != kIslandSite;
}


int
looks_of(RoomKind kind, bool fine)
{
	return fine ? 2 : kRoomTypes[kind].looks;
}


bool
has_reviews(RoomKind kind)
{
	return is_venue(kind) || is_hotel(kind);
}


bool
can_be_fine(RoomKind kind)
{
	return is_home(kind) || is_hotel(kind) || kind == kOffice;
}


bool
has_price(RoomKind kind)
{
	return is_venue(kind) && kRoomTypes[kind].income > 0;
}


const LiftType&
lift_type(LiftKind kind)
{
	return kLiftTypes[kind];
}


bool
is_home(RoomKind kind)
{
	return kind >= kHomeSmall && kind <= kHomeLarge;
}


bool
is_hotel(RoomKind kind)
{
	return kind >= kHotelSingle && kind <= kHotelSuite;
}


bool
is_food(RoomKind kind)
{
	return (kind >= kFastFood && kind <= kRestaurant) || kind == kPub;
}


bool
is_roof(RoomKind kind)
{
	return kind == kRoofGarden || kind == kCrown || kind == kSolar
		|| kind == kHelipad || kind == kPanoramaBar || kind == kObservatory
		|| kind == kTurbine;
}


bool
is_ground(RoomKind kind)
{
	return kind <= kBridge;
}


bool
is_venue(RoomKind kind)
{
	return kRoomTypes[kind].visitors > 0;
}


static bool
is_shop(RoomKind kind)
{
	return kind == kShop;
}


static bool
is_fun(RoomKind kind)
{
	return kind == kCinema || kind == kRoofGarden || kind == kPartyHall
		|| kind == kCrown || kind == kPub || kind == kMuseum
		|| kind == kAquarium || kind == kSpa || kind == kTheater
		|| kind == kDisco || kind == kLibrary || kind == kArtGallery
		|| kind == kPanoramaBar || kind == kObservatory || is_find(kind);
}


// Without customers it does badly.
static bool
needs_customers(RoomKind kind)
{
	return is_shop(kind) || is_food(kind);
}


// Nobody goes there.
static bool
makes_power(RoomKind kind)
{
	return kind == kSolar || kind == kTurbine;
}


// How far the neighbors hear it, in cells
static int
noise_of(const Room& room)
{
	// Music goes through more walls than a play.
	return kRoomTypes[room.kind].noise
		+ (room.kind == kTheater && room.look == 1 ? 5 : 0);
}


static const int kTheaterSeats = 22;	// with the balcony


// What visitors pay, and how many still come
static const float kPrices[] = { 0.7f, 1, 1.3f, 1.6f };
static const float kDrawn[] = { 1.25f, 1, 0.8f, 0.55f };


bool
is_find(RoomKind kind)
{
	return kind >= kOldStation && kind <= kCave;
}


bool
is_station(RoomKind kind)
{
	return kind == kMetro || kind == kPlatform || kind == kTrack;
}


// In Person::errand: came with the helicopter and pays much more
static const int kRich = 8;
// A visitor who comes by car
static const int kByCar = 32;
// Was at the doctor today, and waits there for a turn
static const int kTreated = 64;
static const int kWaits = 128;
// The VIP, when there is a helipad
static const int kByAir = 256;

// How far a lift that stands still seems to those who look for a way, in ticks
static const float kBrokenCost = 600;


// Of the looks of art/figures.py
static bool
is_old(int look)
{
	return look == 6 || look == 7 || look == 13 || look == 14;
}


// When a venue opens and closes, in minutes
static void
opening_hours(RoomKind kind, bool weekend, int minute, int& from, int& to)
{
	from = 600;
	to = 1320;
	switch (kind) {
		case kCoffeeBar:
			from = 420;
			to = 1140;
			break;
		case kPub:
			from = weekend ? 840 : 960;
			to = 1435;
			break;
		case kRestaurant:
			from = 1020;
			to = 1430;
			break;
		case kShop:
			to = 1200;
			break;
		case kCinema:
			from = 840;
			to = 1430;
			break;
		case kPartyHall:
			// two parties a day
			from = minute < 1020 ? 780 : 1140;
			to = minute < 1020 ? 1020 : 1430;
			break;
		case kRoofGarden:
		case kCrown:
			from = 480;
			break;
		case kMuseum:
		case kOldStation:
		case kVault:
		case kBath:
		case kCave:
			to = 1080;
			break;
		case kAquarium:
		case kLibrary:
			from = 540;
			to = 1200;
			break;
		case kTheater:
			from = weekend ? 840 : 1140;
			to = 1410;
			break;
		case kDisco:
			from = weekend ? 1200 : 1260;
			to = 1435;
			break;
		case kArtGallery:
			to = 1080;
			break;
		case kConference:
		case kSharedOffice:
			// on working days
			from = weekend ? 0 : 480;
			to = weekend ? 0 : 1080;
			break;
		case kPanoramaBar:
			from = 960;
			to = 1435;
			break;
		case kObservatory:
			from = 1140;
			to = 1430;
			break;
		default:
			break;
	}
}


// #pragma mark - chance


World::World(uint32_t seed, Site site, GameKind game, bool tasks)
	:
	fSeed(seed == 0 ? 1 : seed),
	fTick(kDayTicks * 7 / 24),
	fMoney(game == kRelaxedGame ? 10000000 : 2000000),
	fStars(1),
	fPopulation(0),
	fNextId(1),
	fChanges(0),
	fGround(kFloors * kCells, 0),
	fRoomAt(kFloors * kCells, 0),
	fCounts(),
	fBalance(),
	fLast(),
	fWeather(kClear),
	fFires(0),
	fFightAt(0),
	fThreat(0),
	fThreatRoom(-1),
	fThreatMoney(0),
	fSearching(false),
	fJudge(-1),
	fJudgeDay(-1),
	fJudged(false),
	fByMetro(),
	fByCar(),
	fSite(site),
	fGame(game),
	fCharacter(kNoCharacter),
	fFeast(kNoFeast),
	fPartyDay(-1),
	fGuide(0),
	fSoFar(),
	fDays(0),
	fWaitDays(0),
	fLastVisitors(0),
	fLastWait(0),
	fHasTasks(tasks),
	fSwapDay(-1),
	fFreeCars(0),
	fTakesBack(false),
	fSteps(0),
	fJoins(false),
	fNewStep(false),
	fBreak(),
	fWaits(kFloors, 0),
	fTrash(-1),
	fWaysOld(true)
{
	for (Story& story : fStories)
		story = { -1, 0, -1 };
	_HideFinds();
}


float
World::_Random()
{
	// xorshift: the same tower on every computer
	fSeed ^= fSeed << 13;
	fSeed ^= fSeed >> 17;
	fSeed ^= fSeed << 5;
	return (fSeed & 0xffffff) / (float)0x1000000;
}


int
World::_Random(int below)
{
	return std::min(below - 1, (int)(_Random() * below));
}


void
World::_Tell(NewsKind kind, int room, int person, int value, int64_t money,
	RoomKind what, int floor)
{
	const Room* const about = FindRoom(room);
	if (about != NULL) {
		what = about->kind;
		floor = about->floor;
	}
	const News news = { kind, fTick, room, person, value, money, what, floor,
		about != NULL ? about->ownName : std::string() };
	fNews.push_back(news);
}


std::vector<News>
World::TakeNews()
{
	std::vector<News> news;
	news.swap(fNews);
	return news;
}


void
World::_Pay(int64_t money, int64_t Balance::*where)
{
	// It never runs out there, but what is earned and spent still counts.
	if (fGame != kFreeGame)
		fMoney += money;
	fBalance.*where += money;
}


// #pragma mark - what there is


bool
World::HasGround(int floor, int x) const
{
	return GroundAt(floor, x) != kRoomKinds;
}


RoomKind
World::GroundAt(int floor, int x) const
{
	if (floor < kLowestFloor || floor > kHighestFloor || x < 0
		|| x >= kCells) {
		return kRoomKinds;
	}
	const uint8_t ground = fGround[_Index(floor, x)];
	return ground == 0 ? kRoomKinds : (RoomKind)(ground - 1);
}


const Room*
World::RoomAt(int floor, int x) const
{
	if (floor < kLowestFloor || floor > kHighestFloor || x < 0
		|| x >= kCells) {
		return NULL;
	}
	const int id = fRoomAt[_Index(floor, x)];
	return id > 0 ? FindRoom(id) : NULL;
}


Room*
World::RoomAt(int floor, int x)
{
	return const_cast<Room*>(const_cast<const World*>(this)->RoomAt(floor, x));
}


Lift*
World::LiftAt(int floor, int x)
{
	if (floor < kLowestFloor || floor > kHighestFloor || x < 0
		|| x >= kCells) {
		return NULL;
	}
	const int id = fRoomAt[_Index(floor, x)];
	return id < 0 ? FindLift(-id) : NULL;
}


const Room*
World::FindRoom(int id) const
{
	const auto found = fRooms.find(id);
	return found == fRooms.end() ? NULL : &found->second;
}


Room*
World::FindRoom(int id)
{
	const auto found = fRooms.find(id);
	return found == fRooms.end() ? NULL : &found->second;
}


const Lift*
World::FindLift(int id) const
{
	const auto found = fLifts.find(id);
	return found == fLifts.end() ? NULL : &found->second;
}


Lift*
World::FindLift(int id)
{
	const auto found = fLifts.find(id);
	return found == fLifts.end() ? NULL : &found->second;
}


const Person*
World::FindPerson(int id) const
{
	const auto found = fPeople.find(id);
	return found == fPeople.end() ? NULL : &found->second;
}


Person*
World::FindPerson(int id)
{
	const auto found = fPeople.find(id);
	return found == fPeople.end() ? NULL : &found->second;
}


int
World::TopFloor() const
{
	for (int floor = kHighestFloor; floor >= 0; floor--) {
		for (int x = 0; x < kCells; x++) {
			if (fGround[_Index(floor, x)] != 0)
				return floor;
		}
	}
	return -1;
}


// #pragma mark - building


bool
World::_Holds(int floor, int x) const
{
	if (floor == 0)
		return true;
	const RoomKind below = GroundAt(floor > 0 ? floor - 1 : floor + 1, x);
	if (below == kRoomKinds || below == kBridge)
		return false;
	// Nothing goes on top of a garden, solar panels or the crown.
	const Room* const room = floor > 0 ? RoomAt(floor - 1, x) : NULL;
	return room == NULL || !is_roof(room->kind);
}


bool
World::_IsFree(int floor, int x, int cells) const
{
	for (int i = x; i < x + cells; i++) {
		if (fRoomAt[_Index(floor, i)] != 0)
			return false;
	}
	return true;
}


void
World::_Changed()
{
	fWaysOld = true;
	fChanges++;
}


// Up to floor 40 as wide as there is room for, and then less and less
int
World::MostCells(int floor)
{
	return floor <= 40 ? kCells : 120 - (floor - 40) * 3 / 4;
}


static float
height_factor(int floor)
{
	return floor <= 40 ? 1 : 1 + 5 * powf((floor - 40) / 123.0f, 1.5f);
}


int64_t
World::RoomCost(RoomKind kind, int floor, int look)
{
	const int64_t cost = kind == kLobbyArt ? ArtCost(look)
		: room_type(kind).cost;
	return kind == kHelipad ? cost : (int64_t)(cost * height_factor(floor));
}


int64_t
World::MoveCost(const Room& room, int floor)
{
	return RoomCost(room.kind, floor, room.look) / 10;
}


float
World::ViewOf(int floor)
{
	return 1 + std::max(0, floor) * 0.008f;
}


// A bridge does not make a tower wider.
bool
World::_TooWide(int floor, int x, int cells) const
{
	const int most = MostCells(floor);
	if (most >= kCells)
		return false;
	const auto is_tower = [this, floor](int at) {
		return HasGround(floor, at) && GroundAt(floor, at) != kBridge;
	};
	int left = x;
	while (is_tower(left - 1))
		left--;
	int right = x + cells;
	while (is_tower(right))
		right++;
	return right - left > most;
}


int64_t
World::GroundCost(RoomKind kind, int floor, int x, int cells) const
{
	int64_t cost = 0;
	for (int i = std::max(0, x); i < std::min(kCells, x + cells); i++) {
		if (GroundAt(floor, i) == kRoomKinds)
			cost += room_type(floor == 0 ? kLobby : kind).cost;
		else if (kind == kLobby && GroundAt(floor, i) == kFloor)
			cost += room_type(kLobby).cost - room_type(kFloor).cost;
	}
	// Digging costs more the deeper it is.
	return floor < 0 ? cost * (4 - floor) / 2
		: (int64_t)(cost * height_factor(floor));
}


BuildResult
World::BuildGround(RoomKind kind, int floor, int x, int cells, bool tryOnly,
	bool tunnel)
{
	if (x < 0 || x + cells > kCells || cells < 1)
		return kTooFar;
	if (floor < kLowestFloor || floor > kHighestFloor)
		return kWrongFloor;
	if (is_wet(fSite) && floor < kWetBelow)
		return kTooWet;
	if (room_type(kind).stars > fStars)
		return kNoStar;
	if (floor == 0)
		kind = kLobby;
	if (kind == kLobby && (floor < 0 || floor % 15 != 0))
		return kWrongFloor;
	if (kind == kBridge) {
		if (floor < 1)
			return kWrongFloor;
		if (cells > 40)
			return kTooFar;
		if (GroundAt(floor, x - 1) == kRoomKinds
			|| GroundAt(floor, x + cells) == kRoomKinds) {
			return kNeedsTowers;
		}
	}
	bool any = false;
	for (int i = x; i < x + cells; i++) {
		const RoomKind there = GroundAt(floor, i);
		if (there != kRoomKinds) {
			if (kind == kBridge || there == kBridge)
				return kInTheWay;
			any = any || (kind == kLobby && there == kFloor);
			continue;
		}
		any = true;
		// The tram stop has no ground under it.
		if (fRoomAt[_Index(floor, i)] != 0)
			return kInTheWay;
		if (kind != kBridge && !tunnel && !_Holds(floor, i))
			return floor < 0 ? kNeedsAbove : kNoSupport;
	}
	if (!any)
		return kInTheWay;
	if (kind != kBridge && _TooWide(floor, x, cells))
		return kTooWide;
	const int64_t cost = GroundCost(kind, floor, x, cells);
	if (!CanPay(cost))
		return kNoMoney;
	if (tryOnly)
		return kBuilt;
	const Step step(*this);
	Change change = Change();
	change.kind = kGroundChanged;
	change.paid = cost;
	bool digs = false;
	int fresh = 0;
	int dug = 0;
	for (int i = x; i < x + cells; i++) {
		const int index = _Index(floor, i);
		uint8_t& ground = fGround[index];
		digs = digs || (ground == 0 && floor < 0);
		fresh += fSearched.count(index) == 0;
		dug += ground == 0 && floor < 0 && fSearched.count(index) == 0;
		if (ground == 0 || kind == kLobby) {
			change.ground.push_back(std::make_pair(index, ground));
			ground = kind + 1;
		}
	}
	_Note(change);
	_Pay(-cost, &Balance::building);
	if (digs && _Random() < 0.02f * fresh / 8) {
		const int64_t found = 20000 * (1 + _Random(8)) * (1 - floor);
		_Pay(found, &Balance::other);
		_Tell(kNewsTreasure, -1, -1, floor, found);
	}
	if (dug > 0 && !fFinds.empty() && floor <= fFinds[0].depth) {
		fFinds[0].left -= dug;
		// They are there with the next tick: this may be a part of something
		// larger, which has to be complete first.
		if (fFinds[0].left <= 0) {
			fFinds[0].left = 1;
			fBreak = { floor, x, cells };
		}
	}
	_Changed();
	return kBuilt;
}


void
World::_Mark(const Room& room, int id)
{
	for (int floor = 0; floor < room.Floors(); floor++) {
		for (int i = 0; i < room.Cells(); i++)
			fRoomAt[_Index(room.floor + floor, room.x + i)] = id;
	}
}


// Whether a room fits there, and what the floors that come with it cost
BuildResult
World::_Check(RoomKind kind, int floor, int x, int64_t& cost) const
{
	const RoomType& type = room_type(kind);
	if (is_find(kind))
		return kWrongFloor;
	if (type.stars > fStars)
		return kNoStar;
	if (x < 0 || x + type.cells > kCells)
		return kTooFar;
	if (floor < type.lowest || floor + type.floors - 1 > kHighestFloor
		|| floor > type.highest || (floor < 0 && floor + type.floors > 0)) {
		return kWrongFloor;
	}
	if (is_wet(fSite) && floor < kWetBelow)
		return kTooWet;
	if (!has_metro(fSite) && (is_station(kind) || kind == kStationHall))
		return kNotHere;
	if (kind == kMetro || kind == kTramStop || kind == kCrown
		|| kind == kHelipad) {
		if (Count(kind) > 0)
			return kOnlyOne;
	}
	if (kind == kTramStop) {
		// On the street, beside the tower
		for (int i = x; i < x + type.cells; i++) {
			if (HasGround(0, i))
				return kInTheWay;
		}
		return kBuilt;
	}
	if (kind == kLobbyArt) {
		for (int i = x; i < x + type.cells; i++) {
			if (GroundAt(floor, i) != kLobby)
				return kNeedsLobby;
		}
	}
	if (kind == kRamp && floor == 0)
		return kWrongFloor;
	if (kind == kParking || kind == kGarage
		|| (kind == kRamp && abs(floor) > 1)) {
		// The cars come from the ramp of this floor, or of the one nearer to
		// the street.
		const int from = kind != kRamp ? floor : floor < 0 ? floor + 1
			: floor - 1;
		bool ramp = false;
		for (const auto& pair : fRooms) {
			ramp = ramp || (pair.second.kind == kRamp
				&& pair.second.floor == from);
		}
		if (!ramp) {
			return kind != kRamp ? kNeedsRamp : floor < 0 ? kNeedsRampAbove
				: kNeedsRampBelow;
		}
	}
	if (kind == kStationHall || kind == kTrack || kind == kPlatform) {
		if (kind != kPlatform && Count(kind) > 0)
			return kOnlyOne;
		// A platform beside the station or in line with another platform
		const auto is = [this](RoomKind which, int f, int at) {
			const Room* const room = RoomAt(f, at);
			return room != NULL && room->kind == which && room->floor == f
				&& room->x == at;
		};
		int hallFloor = 0;
		int hallX = 0;
		const bool fits = kind == kStationHall
			? HallPlace(hallFloor, hallX) && hallFloor == floor && hallX == x
			: kind == kTrack
				? is(kMetro, floor + 2, x) || is(kMetro, floor - 2, x)
			: _StationAt(floor, x - type.cells)
				|| _StationAt(floor, x + type.cells)
				|| is(kPlatform, floor + 2, x) || is(kPlatform, floor - 2, x);
		if (!fits)
			return kNeedsStation;
	}
	if (kind == kGallery) {
		// Over a lobby, or over a gallery that is over one
		const int lobby = floor - floor % 15;
		if (floor - lobby < 1 || floor - lobby > 2)
			return kWrongFloor;
		for (int i = x; i < x + type.cells; i++) {
			if (GroundAt(lobby, i) != kLobby)
				return kWrongFloor;
			const Room* const below = RoomAt(floor - 1, i);
			if (floor - lobby == 2
				&& (below == NULL || below->kind != kGallery)) {
				return kWrongFloor;
			}
		}
	}
	const bool climbs = kind == kStairs || kind == kEscalator;
	// These are bored through the ground.
	const bool tunnel = kind == kPlatform || kind == kTrack;
	const int highest = floor + type.floors - 1 + (climbs ? 1 : 0);
	if (highest > kHighestFloor)
		return kWrongFloor;
	for (int f = floor; f <= highest; f++) {
		for (int i = x; i < x + type.cells; i++) {
			const int there = fRoomAt[_Index(f, i)];
			if (there != 0 && (f < highest || !climbs))
				return kInTheWay;
			if (GroundAt(f, i) == kBridge)
				return kInTheWay;
			if (HasGround(f, i))
				continue;
			if (there != 0)
				return kInTheWay;
			// The floors that are built with it hold each other.
			const bool held = tunnel || (floor >= 0
				? f > floor || _Holds(f, i)
				: _Holds(highest, i) || HasGround(highest, i));
			if (!held)
				return floor < 0 ? kNeedsAbove : kNoSupport;
		}
		if (_TooWide(f, x, type.cells))
			return kTooWide;
		cost += GroundCost(kFloor, f, x, type.cells);
	}
	if (is_roof(kind)) {
		for (int i = x; i < x + type.cells; i++) {
			if (HasGround(highest + 1, i))
				return kInTheWay;
		}
	}
	return kBuilt;
}


// The floors that a room stands on, and that stairs go to; the room itself is
// not there yet, or no longer
bool
World::_BuildFloors(RoomKind kind, int floor, int x)
{
	if (kind == kTramStop)
		return true;
	const RoomType& type = room_type(kind);
	const bool climbs = kind == kStairs || kind == kEscalator;
	const int highest = floor + type.floors - 1 + (climbs ? 1 : 0);
	for (int i = 0; i <= highest - floor; i++) {
		const int f = floor >= 0 ? floor + i : highest - i;
		BuildGround(f == 0 ? kLobby : kFloor, f, x, type.cells, false,
			kind == kPlatform || kind == kTrack);
		for (int cell = x; cell < x + type.cells; cell++) {
			if (!HasGround(f, cell))
				return false;
		}
	}
	return true;
}


int
World::CountReady(RoomKind kind) const
{
	int count = fCounts[kind];
	for (const int id : fWorks)
		count -= FindRoom(id)->kind == kind;
	return count;
}


// Two hours for a small room, half a day for a cinema. What others need to get
// somewhere is there at once, and so is a parking space.
int
World::BuildTicks(RoomKind kind)
{
	switch (kind) {
		case kStairs:
		case kEscalator:
		case kRamp:
		case kParking:
		case kGarage:
		case kGallery:
		case kPassage:
		case kTramStop:
		case kLobbyArt:
			return 0;
		default:
			break;
	}
	if (is_ground(kind))
		return 0;
	const int cells = room_type(kind).cells * room_type(kind).floors;
	const int minutes = std::min(720, 120 + 22 * std::max(0, cells - 8));
	return minutes * kDayTicks / 1440;
}


float
World::Progress(const Room& room, float part) const
{
	if (room.IsReady())
		return 1;
	const float left = (room.ready - fTick - part)
		/ WorkTicks(room.kind, room.work);
	return 1 - std::max(0.0f, std::min(1.0f, left));
}


// Who works for the tower lives in the room.
void
World::_Hire(Room& room)
{
	if ((room.kind != kHousekeeping && room.kind != kSecurity)
		|| !room.people.empty()) {
		return;
	}
	const RoomType& type = room_type(room.kind);
	for (int i = 0; i < type.people; i++) {
		Person& person = _Add(room.kind == kSecurity ? kGuard : kCleaner,
			room.id);
		room.people.push_back(person.id);
		room.inside.push_back(person.id);
		person.state = kInside;
		person.toRoom = room.id;
		person.place = i;
		person.floor = room.floor;
		person.x = room.x + type.cells / 2;
		person.staff = true;
	}
}


// The builders leave.
void
World::_FinishRooms()
{
	for (auto at = fWorks.begin(); at != fWorks.end();) {
		Room& room = fRooms[*at];
		if (room.ready > fTick) {
			++at;
			continue;
		}
		at = fWorks.erase(at);
		room.ready = 0;
		if (room.work != kNewWork) {
			_EndWork(room);
			continue;
		}
		room.rises = false;
		room.since = Day();
		_Hire(room);
		_Changed();
	}
	if (!fPlans.empty())
		_ContinuePlans();
}


BuildResult
World::Build(RoomKind kind, int floor, int x, bool tryOnly, int64_t* _cost,
	int look, bool rented)
{
	const RoomType& type = room_type(kind);
	// What it costs depends on which one it is.
	if (kind == kLobbyArt && look < 0)
		look = _FreshLook(kind);
	const int64_t price = RoomCost(kind, floor, look);
	if (_cost != NULL)
		*_cost = price;
	if (is_ground(kind))
		return BuildGround(kind, floor, x, type.cells, tryOnly);
	int64_t cost = price;
	const BuildResult result = _Check(kind, floor, x, cost);
	if (result != kBuilt)
		return result;
	if (_cost != NULL)
		*_cost = cost;
	if (!CanPay(cost))
		return kNoMoney;
	if (tryOnly)
		return kBuilt;

	const Step step(*this);
	bool rises = false;
	for (int f = floor; f < floor + type.floors; f++) {
		for (int i = x; i < x + type.cells; i++)
			rises = rises || !HasGround(f, i);
	}
	if (!_BuildFloors(kind, floor, x))
		return kNoSupport;
	_Pay(-price, &Balance::building);
	Room room = Room();
	room.id = fNextId++;
	room.kind = kind;
	room.floor = floor;
	room.x = x;
	room.look = look < 0 ? _FreshLook(kind)
		: std::min(look, type.looks - 1);
	room.rented = rented && is_home(kind);
	room.state = is_home(kind) || kind == kOffice || is_hotel(kind)
		? kEmpty : kUsed;
	room.since = Day();
	room.rent = 1;
	room.mood = 0.8f;
	if (!sAtOnce && BuildTicks(kind) > 0) {
		room.ready = fTick + BuildTicks(kind);
		room.rises = rises;
		fWorks.insert(room.id);
	}
	fRooms[room.id] = room;
	_Mark(room, room.id);
	fCounts[kind]++;
	Change change = Change();
	change.kind = kRoomBuilt;
	change.id = room.id;
	change.paid = price;
	_Note(change);
	_Changed();
	if (room.IsReady())
		_Hire(fRooms[room.id]);
	return kBuilt;
}


const Room*
World::_First(RoomKind kind) const
{
	if (Count(kind) == 0)
		return NULL;
	const auto found = std::find_if(fRooms.begin(), fRooms.end(),
		[kind](const auto& pair) { return pair.second.kind == kind; });
	return found == fRooms.end() ? NULL : &found->second;
}


// The part with the track that begins there
bool
World::_StationAt(int floor, int x) const
{
	const Room* const room = RoomAt(floor, x);
	return room != NULL && (room->kind == kMetro || room->kind == kTrack)
		&& room->floor == floor && room->x == x;
}


bool
World::HallPlace(int& floor, int& x) const
{
	const Room* const metro = _First(kMetro);
	if (metro == NULL)
		return false;
	const Room* const track = _First(kTrack);
	floor = std::max(metro->floor, track != NULL ? track->floor
		: metro->floor) + metro->Floors();
	x = metro->x;
	return true;
}


BuildResult
World::ExtendStation(bool track, bool tryOnly, int64_t* _cost)
{
	if (_cost != NULL)
		*_cost = 0;
	const Room* const metro = _First(kMetro);
	if (metro == NULL)
		return kNeedsStation;
	const Room* const second = _First(kTrack);
	const Room* const platform = _First(kPlatform);
	if (track && second != NULL)
		return kOnlyOne;

	struct Part {
		RoomKind	kind;
		int			floor;
		int			x;
	};
	std::vector<std::vector<Part>> ways;
	if (track) {
		// Below the station, or else above it
		for (const int floor : { metro->floor - 2, metro->floor + 2 }) {
			std::vector<Part> parts;
			parts.push_back({ kTrack, floor, metro->x });
			if (platform != NULL)
				parts.push_back({ kPlatform, floor, platform->x });
			ways.push_back(parts);
		}
	} else {
		const int cells = metro->Cells();
		std::vector<int> sides;
		if (platform != NULL)
			sides.push_back(platform->x);
		else
			sides = { metro->x + cells, metro->x - cells };
		for (const int x : sides) {
			std::vector<Part> parts;
			for (const Room* const level : { metro, second }) {
				const Room* const there = level == NULL ? NULL
					: RoomAt(level->floor, std::max(0, x));
				if (level != NULL && (there == NULL
						|| there->kind != kPlatform)) {
					parts.push_back({ kPlatform, level->floor, x });
				}
			}
			if (parts.empty())
				return kOnlyOne;
			ways.push_back(parts);
		}
	}

	BuildResult result = kInTheWay;
	for (const std::vector<Part>& parts : ways) {
		int64_t all = 0;
		result = kBuilt;
		for (const Part& part : parts) {
			int64_t cost = 0;
			const BuildResult one = Build(part.kind, part.floor, part.x, true,
				&cost);
			all += cost;
			if (one != kBuilt && one != kNoMoney) {
				result = one;
				break;
			}
		}
		if (result != kBuilt)
			continue;
		if (_cost != NULL)
			*_cost = all;
		if (!CanPay(all))
			return kNoMoney;
		if (tryOnly)
			return kBuilt;
		const Step step(*this);
		for (const Part& part : parts)
			Build(part.kind, part.floor, part.x);
		return kBuilt;
	}
	return result;
}


BuildResult
World::BuildLift(LiftKind kind, int bottom, int top, int x, bool tryOnly,
	int64_t* _cost)
{
	const LiftType& type = lift_type(kind);
	if (type.stars > fStars)
		return kNoStar;
	if (x < 0 || x + type.cells > kCells)
		return kTooFar;
	if (bottom < kLowestFloor || top > kHighestFloor || top < bottom)
		return kWrongFloor;
	if (is_wet(fSite) && bottom < kWetBelow)
		return kTooWet;
	if (top - bottom + 1 > type.most)
		return kTooFar;
	int64_t cost = type.cost + type.carCost;
	for (int f = bottom; f <= top; f++) {
		if (!_IsFree(f, x, type.cells))
			return kInTheWay;
		for (int i = x; i < x + type.cells; i++) {
			if (GroundAt(f, i) == kBridge)
				return kInTheWay;
			if (!HasGround(f, i) && !(f > std::max(bottom, 0)
					|| (f < 0 && f < top) || _Holds(f, i))) {
				return f < 0 ? kNeedsAbove : kNoSupport;
			}
		}
		if (_TooWide(f, x, type.cells))
			return kTooWide;
		cost += GroundCost(kFloor, f, x, type.cells);
	}
	if (_cost != NULL)
		*_cost = cost;
	if (!CanPay(cost))
		return kNoMoney;
	if (tryOnly)
		return kBuilt;
	const Step step(*this);
	for (int f = std::max(0, bottom); f <= top; f++)
		BuildGround(kFloor, f, x, type.cells);
	for (int f = std::min(-1, top); f >= bottom; f--)
		BuildGround(kFloor, f, x, type.cells);
	_Pay(-(type.cost + type.carCost), &Balance::building);
	Lift lift = Lift();
	lift.id = fNextId++;
	lift.served = Day();
	lift.kind = kind;
	lift.x = x;
	lift.bottom = bottom;
	lift.top = top;
	const int floors = top - bottom + 1;
	for (int f = bottom; f <= top; f++)
		lift.stops.push_back(kind != kExpressLift || f <= 0 || f % 15 == 0);
	lift.up.resize(floors);
	lift.down.resize(floors);
	Car car = Car();
	car.home = std::max(bottom, std::min(top, 0));
	car.at = car.home;
	car.goal = kNoFloor;
	lift.cars.push_back(car);
	for (int part = 0; part < kDayParts; part++)
		lift.plan[0][part] = lift.plan[1][part] = 8;
	for (int f = bottom; f <= top; f++) {
		for (int i = 0; i < type.cells; i++)
			fRoomAt[_Index(f, x + i)] = -lift.id;
	}
	fLifts[lift.id] = lift;
	Change change = Change();
	change.kind = kLiftBuilt;
	change.id = lift.id;
	change.paid = type.cost + type.carCost;
	_Note(change);
	_Changed();
	return kBuilt;
}


bool
World::_IsFreeForLift(const Lift& lift, int floor) const
{
	return _IsFree(floor, lift.x, lift_type(lift.kind).cells);
}


// Who rode or waited for a floor that goes looks for another way.
void
World::_SetEnds(Lift& lift, int bottom, int top)
{
	const Lift before = lift;
	const int floors = top - bottom + 1;
	lift.bottom = bottom;
	lift.top = top;
	lift.stops.assign(floors, false);
	lift.up.assign(floors, std::vector<int>());
	lift.down.assign(floors, std::vector<int>());
	const auto stays = [bottom, top](int floor) {
		return floor >= bottom && floor <= top;
	};
	std::vector<int> lost;
	for (int f = std::min(bottom, before.bottom);
			f <= std::max(top, before.top); f++) {
		const bool was = f >= before.bottom && f <= before.top;
		if (stays(f)) {
			lift.stops[f - bottom] = was ? before.StopsAt(f)
				: lift.kind != kExpressLift || f <= 0 || f % 15 == 0;
		}
		for (int i = 0; i < lift_type(lift.kind).cells; i++)
			fRoomAt[_Index(f, lift.x + i)] = stays(f) ? -lift.id : 0;
		if (!was)
			continue;
		for (const bool up : { true, false }) {
			for (const int id : (up ? before.up : before.down)
					[f - before.bottom]) {
				if (stays(f) && stays(FindPerson(id)->exitFloor))
					(up ? lift.up : lift.down)[f - bottom].push_back(id);
				else
					lost.push_back(id);
			}
		}
	}
	for (Car& car : lift.cars) {
		car.at = std::max((float)bottom, std::min((float)top, car.at));
		if (!stays(car.goal))
			car.goal = kNoFloor;
		car.home = std::max(bottom, std::min(top, car.home));
		while (car.home > bottom && !lift.StopsAt(car.home))
			car.home--;
		std::vector<int> riders;
		for (const int id : car.riders) {
			Person& person = *FindPerson(id);
			if (stays(person.exitFloor))
				riders.push_back(id);
			else {
				person.floor = roundf(car.at);
				lost.push_back(id);
			}
		}
		car.riders = riders;
	}
	_Changed();
	for (const int id : lost)
		_NextLeg(*FindPerson(id));
}


BuildResult
World::StretchLift(int id, int bottom, int top, bool tryOnly, int64_t* _cost)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL)
		return kInTheWay;
	const LiftType& type = lift_type(lift->kind);
	if (bottom < kLowestFloor || top > kHighestFloor)
		return kWrongFloor;
	if (is_wet(fSite) && bottom < kWetBelow)
		return kTooWet;
	// One floor is no lift, and it stays where it is.
	if ((top <= bottom && lift->top > lift->bottom) || top < lift->bottom
		|| bottom > lift->top) {
		return kWrongFloor;
	}
	if (top - bottom + 1 > type.most)
		return kTooFar;
	int64_t cost = 0;
	for (int f = bottom; f <= top; f++) {
		if (f >= lift->bottom && f <= lift->top)
			continue;
		if (!_IsFree(f, lift->x, type.cells))
			return kInTheWay;
		if (_TooWide(f, lift->x, type.cells))
			return kTooWide;
		cost += GroundCost(kFloor, f, lift->x, type.cells);
		for (int i = 0; i < type.cells; i++) {
			if (GroundAt(f, lift->x + i) == kBridge)
				return kInTheWay;
		}
	}
	if (_cost != NULL)
		*_cost = cost;
	if (!CanPay(cost))
		return kNoMoney;
	if (tryOnly || (bottom == lift->bottom && top == lift->top))
		return kBuilt;
	const Step step(*this);
	for (int f = lift->top + 1; f <= top; f++)
		BuildGround(kFloor, f, lift->x, type.cells);
	for (int f = lift->bottom - 1; f >= bottom; f--)
		BuildGround(kFloor, f, lift->x, type.cells);
	Change change = Change();
	change.kind = kLiftEnds;
	change.id = id;
	change.lift = *lift;
	_Note(change);
	_SetEnds(*lift, bottom, top);
	return kBuilt;
}


int
World::CutOff(int id, int bottom, int top, int closed)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL)
		return 0;
	std::vector<int> reached;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if (NeedsWay(room.kind) && IsReached(room))
			reached.push_back(pair.first);
	}
	const std::vector<bool> stops = lift->stops;
	for (int f = lift->bottom; f <= lift->top; f++) {
		if (f < bottom || f > top || f == closed)
			lift->stops[f - lift->bottom] = false;
	}
	fWaysOld = true;
	int count = 0;
	for (const int other : reached)
		count += !IsReached(*FindRoom(other));
	lift->stops = stops;
	fWaysOld = true;
	return count;
}


bool
World::NeedsWay(RoomKind kind)
{
	return kind != kTramStop && kind != kParking && kind != kRamp
		&& kind != kGarage && kind != kStairs && kind != kEscalator
		&& !makes_power(kind) && kind != kLobbyArt;
}


bool
World::OnlyStaff(RoomKind kind)
{
	return kind == kHousekeeping || kind == kSecurity || kind == kRecycling
		|| kind == kArchive || kind == kMachines;
}


bool
World::IsReached(const Room& room)
{
	return !NeedsWay(room.kind) || room.IsClosedFind()
		|| CanReach(room.floor, room.x, OnlyStaff(room.kind));
}


BuildResult
World::AddCar(int id)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL || lift->cars.size() >= 8)
		return kTooFar;
	const bool reward = fFreeCars > 0;
	const int cost = reward ? 0 : lift_type(lift->kind).carCost;
	if (!CanPay(cost))
		return kNoMoney;
	const Step step(*this);
	if (reward)
		fFreeCars--;
	Change change = Change();
	change.kind = kCarAdded;
	change.id = id;
	change.reward = reward;
	change.paid = cost;
	_Note(change);
	_Pay(-cost, &Balance::building);
	Car car = Car();
	// The cars wait at different heights.
	car.home = lift->bottom + (lift->top - lift->bottom)
		* (int)lift->cars.size() / 8;
	while (car.home > lift->bottom && !lift->StopsAt(car.home))
		car.home--;
	car.at = car.home;
	car.goal = kNoFloor;
	lift->cars.push_back(car);
	fChanges++;
	return kBuilt;
}


void
World::RemoveCar(int id)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL || lift->cars.size() < 2)
		return;
	const Step step(*this);
	Change change = Change();
	change.kind = kCarGone;
	change.id = id;
	change.lift.cars.push_back(lift->cars.back());
	_Note(change);
	const Car car = lift->cars.back();
	lift->cars.pop_back();
	const int floor = (int)roundf(car.at);
	for (const int rider : car.riders) {
		Person& person = *FindPerson(rider);
		person.floor = floor;
		_NextLeg(person);
	}
	fChanges++;
}


void
World::SetStop(int id, int floor, bool stop)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL || floor < lift->bottom || floor > lift->top
		|| lift->StopsAt(floor) == stop) {
		return;
	}
	if (stop && lift->kind == kExpressLift && floor > 0 && floor % 15 != 0)
		return;
	lift->stops[floor - lift->bottom] = stop;
	_Changed();
	// Who waits there, or was on the way there, looks for another way.
	std::vector<int> all;
	for (const auto& queue : { lift->up, lift->down }) {
		for (const auto& people : queue)
			all.insert(all.end(), people.begin(), people.end());
	}
	for (const int waiting : all) {
		Person& person = *FindPerson(waiting);
		if (!stop && ((int)person.floor == floor
				|| person.exitFloor == floor)) {
			_LeaveQueue(person);
			_NextLeg(person);
		}
	}
}


bool
World::Remove(int floor, int x)
{
	if (floor < kLowestFloor || floor > kHighestFloor || x < 0
		|| x >= kCells) {
		return false;
	}
	const Step step(*this);
	Change change = Change();
	const int id = fRoomAt[_Index(floor, x)];
	if (id > 0) {
		const Room& room = *FindRoom(id);
		if (_IsNeeded(room))
			return false;
		change = _Gone(room);
		const bool burns = room.fire > 0;
		_Note(change);
		// It would be a way to put out a fire.
		if (burns)
			fUndo.clear();
		_RemoveRoom(id);
		return true;
	}
	if (id < 0) {
		change.kind = kLiftGone;
		change.id = -id;
		change.lift = fLifts[-id];
		_Note(change);
		_RemoveLift(-id);
		return true;
	}
	if (!HasGround(floor, x))
		return false;
	if (GroundAt(floor, x) == kBridge) {
		// All of it
		int from = x;
		int to = x;
		while (GroundAt(floor, from - 1) == kBridge)
			from--;
		while (GroundAt(floor, to + 1) == kBridge)
			to++;
		for (int i = from; i <= to; i++) {
			change.ground.push_back(std::make_pair(_Index(floor, i),
				fGround[_Index(floor, i)]));
			fGround[_Index(floor, i)] = 0;
		}
	} else {
		const RoomKind above = GroundAt(floor >= 0 ? floor + 1 : floor - 1, x);
		if (above != kRoomKinds && above != kBridge)
			return false;
		if (floor == 0 && HasGround(-1, x))
			return false;
		if (GroundAt(floor, x - 1) == kBridge
			|| GroundAt(floor, x + 1) == kBridge) {
			return false;
		}
		change.ground.push_back(std::make_pair(_Index(floor, x),
			fGround[_Index(floor, x)]));
		fGround[_Index(floor, x)] = 0;
	}
	change.kind = kGroundChanged;
	_Note(change);
	_Changed();
	// Who walked there
	for (auto& pair : fPeople) {
		Person& person = pair.second;
		if (person.state == kWalking && (int)person.floor == floor)
			_NextLeg(person);
	}
	return true;
}


void
World::_RemoveLift(int id)
{
	Lift lift = fLifts[id];
	for (int f = lift.bottom; f <= lift.top; f++) {
		for (int i = 0; i < lift_type(lift.kind).cells; i++)
			fRoomAt[_Index(f, lift.x + i)] = 0;
	}
	fLifts.erase(id);
	_Changed();
	for (Car& car : lift.cars) {
		for (const int rider : car.riders)
			FindPerson(rider)->floor = roundf(car.at);
		lift.up[0].insert(lift.up[0].end(), car.riders.begin(),
			car.riders.end());
	}
	for (const auto& queues : { lift.up, lift.down }) {
		for (const auto& queue : queues) {
			for (const int person : queue)
				_NextLeg(*FindPerson(person));
		}
	}
}


// #pragma mark - taking it back


World::Step::Step(World& world)
	:
	fWorld(world)
{
	if (world.fSteps++ == 0 && !world.fJoins)
		world.fNewStep = true;
}


void
World::JoinChanges(bool join)
{
	fJoins = join;
	fNewStep = true;
}


void
World::_Note(const Change& change)
{
	// Not what taking back changes
	if (fTakesBack)
		return;
	if (fNewStep || !CanUndo()) {
		if (fUndo.size() >= kMostSteps)
			fUndo.erase(fUndo.begin());
		fUndo.push_back(Done());
	}
	fNewStep = false;
	fRedo.clear();
	fUndo.back().changes.push_back(change);
	fUndo.back().until = fTick + kDayTicks;
}


bool
World::_TakeStep(std::vector<Done>& from, std::vector<Done>& to,
	BuildResult* _why)
{
	if (_why != NULL)
		*_why = kBuilt;
	if (from.empty() || fTick > from.back().until)
		return false;
	const World before(*this);
	const Done done = from.back();
	from.pop_back();
	Done back = Done();
	back.until = done.until;
	std::set<int> floors;
	fTakesBack = true;
	for (size_t i = done.changes.size(); i > 0; i--) {
		const Change& change = done.changes[i - 1];
		back.changes.push_back(Change());
		if (!_TakeBack(change, back.changes.back())) {
			// A fire or a threat was faster.
			*this = before;
			if (fFires == 0)
				from.clear();
			return false;
		}
		for (const auto& cell : change.ground)
			floors.insert(cell.first / kCells + kLowestFloor);
	}
	// Building again what was undone costs money, and so does undoing a sale.
	// The step stays, for when there is enough.
	const int64_t cost = before.fMoney - fMoney;
	if (cost > 0 && !before.CanPay(cost)) {
		*this = before;
		if (_why != NULL)
			*_why = kNoMoney;
		return false;
	}
	fTakesBack = false;
	to.push_back(back);
	_Changed();
	// Who walked there
	for (auto& pair : fPeople) {
		Person& person = pair.second;
		if (person.state == kWalking && floors.count((int)person.floor) > 0)
			_NextLeg(person);
	}
	return true;
}


// What brings a room back with everyone in it
World::Change
World::_Gone(const Room& room) const
{
	Change change = Change();
	change.kind = kRoomGone;
	change.id = room.id;
	change.room = room;
	change.tick = fTick;
	for (const int id : room.people) {
		const Person* const person = FindPerson(id);
		if (person != NULL)
			change.people.push_back(*person);
	}
	const Pet* const pet = PetIn(room.id);
	if (pet != NULL)
		change.pets.push_back(*pet);
	return change;
}


bool
World::_TakeBack(const Change& change, Change& back)
{
	back.kind = change.kind;
	back.id = change.id;
	switch (change.kind) {
		case kGroundChanged:
			for (const auto& cell : change.ground) {
				if (cell.second == 0 && fRoomAt[cell.first] != 0)
					return false;
				// A treasure stays found, and is not looked for again.
				if (cell.second == 0)
					fSearched.insert(cell.first);
				back.ground.push_back(std::make_pair(cell.first,
					fGround[cell.first]));
				fGround[cell.first] = cell.second;
			}
			break;

		case kRoomBuilt:
		{
			const Room* const room = FindRoom(change.id);
			if (room == NULL || room->fire > 0)
				return false;
			back = _Gone(*room);
			_RemoveRoom(change.id);
			break;
		}

		case kRoomGone:
			back.kind = kRoomBuilt;
			if (!_ReturnRoom(change))
				return false;
			break;

		case kRoomMoved:
		{
			Room* const room = FindRoom(change.id);
			if (room == NULL || room->fire > 0)
				return false;
			const int floor = change.room.floor;
			const int x = change.room.x;
			for (int f = floor; f < floor + room->Floors(); f++) {
				for (int i = x; i < x + room->Cells(); i++) {
					const int there = fRoomAt[_Index(f, i)];
					if ((there != 0 && there != room->id) || !HasGround(f, i))
						return false;
				}
			}
			back.room.floor = room->floor;
			back.room.x = room->x;
			_Place(*room, floor, x);
			break;
		}

		case kLiftBuilt:
		{
			const Lift* const lift = FindLift(change.id);
			if (lift == NULL)
				return false;
			back.kind = kLiftGone;
			back.lift = *lift;
			_RemoveLift(change.id);
			break;
		}

		case kLiftGone:
			back.kind = kLiftBuilt;
			if (!_ReturnLift(change.lift))
				return false;
			break;

		case kLiftEnds:
		{
			Lift* const lift = FindLift(change.id);
			if (lift == NULL)
				return false;
			back.lift = *lift;
			const Lift& before = change.lift;
			for (int f = before.bottom; f <= before.top; f++) {
				if ((f < lift->bottom || f > lift->top)
					&& (!_IsFreeForLift(before, f)
						|| !HasGround(f, before.x))) {
					return false;
				}
			}
			const int oldBottom = lift->bottom;
			const int oldTop = lift->top;
			_SetEnds(*lift, before.bottom, before.top);
			for (int f = before.bottom; f <= before.top; f++) {
				if (f < oldBottom || f > oldTop) {
					lift->stops[f - before.bottom]
						= before.stops[f - before.bottom];
				}
			}
			for (size_t i = 0; i < lift->cars.size()
					&& i < before.cars.size(); i++) {
				if (lift->StopsAt(before.cars[i].home))
					lift->cars[i].home = before.cars[i].home;
			}
			break;
		}

		case kCarAdded:
		{
			const Lift* const lift = FindLift(change.id);
			if (lift == NULL || lift->cars.size() < 2)
				return false;
			back.kind = kCarGone;
			back.lift.cars.push_back(lift->cars.back());
			back.reward = change.reward;
			if (change.reward)
				fFreeCars++;
			RemoveCar(change.id);
			break;
		}

		case kCarGone:
		{
			Lift* const lift = FindLift(change.id);
			if (lift == NULL || lift->cars.size() >= 8
				|| (change.reward && fFreeCars == 0)) {
				return false;
			}
			back.kind = kCarAdded;
			back.reward = change.reward;
			if (change.reward)
				fFreeCars--;
			Car car = change.lift.cars[0];
			car.riders.clear();
			car.goal = kNoFloor;
			lift->cars.push_back(car);
			fChanges++;
			break;
		}
	}
	back.paid = -change.paid;
	back.gold = change.gold;
	if (change.paid != 0) {
		_Pay(change.paid, change.gold ? &Balance::other
			: &Balance::building);
	}
	return true;
}


bool
World::_ReturnRoom(const Change& change)
{
	Room room = change.room;
	// The builders have as much to do as when it went.
	if (!room.IsReady())
		room.ready += fTick - change.tick;
	for (int f = room.floor; f < room.floor + room.Floors(); f++) {
		for (int i = room.x; i < room.x + room.Cells(); i++) {
			if (fRoomAt[_Index(f, i)] != 0
				|| HasGround(f, i) == (room.kind == kTramStop)) {
				return false;
			}
		}
	}
	room.inside.clear();
	room.people.clear();
	for (const Person& before : change.people) {
		// The judge has left for good.
		if (before.kind == kJudge)
			continue;
		Person person = before;
		if (person.state == kInside && person.toRoom == room.id)
			room.inside.push_back(person.id);
		else {
			if (person.state != kOutside)
				person.until = fTick + 40;
			person.state = kOutside;
			person.toRoom = -1;
			person.link = -1;
			person.place = -1;
		}
		person.room = room.id;
		// The space may be another's by now.
		person.car = 0;
		room.people.push_back(person.id);
		// Perhaps still there: who goes is taken out at the end of a tick.
		fGone.erase(std::remove(fGone.begin(), fGone.end(), person.id),
			fGone.end());
		fPeople[person.id] = person;
	}
	for (Pet pet : change.pets) {
		pet.out = false;
		fPets[pet.id] = pet;
	}
	if (is_hotel(room.kind) && room.state == kUsed && room.people.empty())
		room.state = kDirty;
	if (is_home(room.kind) && room.state == kUsed)
		_Pay(room.paid, &Balance::homes);
	fRooms[room.id] = room;
	_Mark(room, room.id);
	fCounts[room.kind]++;
	if (!room.IsReady())
		fWorks.insert(room.id);
	_Changed();
	return true;
}


bool
World::_ReturnLift(const Lift& before)
{
	for (int f = before.bottom; f <= before.top; f++) {
		if (!_IsFreeForLift(before, f) || !HasGround(f, before.x))
			return false;
	}
	Lift lift = before;
	for (auto* const queues : { &lift.up, &lift.down }) {
		for (std::vector<int>& queue : *queues)
			queue.clear();
	}
	for (Car& car : lift.cars) {
		car.riders.clear();
		car.goal = kNoFloor;
	}
	for (int f = lift.bottom; f <= lift.top; f++) {
		for (int i = 0; i < lift_type(lift.kind).cells; i++)
			fRoomAt[_Index(f, lift.x + i)] = -lift.id;
	}
	fLifts[lift.id] = lift;
	_Changed();
	return true;
}


// Something else has no use without it, as with a floor below another.
bool
World::_IsNeeded(const Room& room) const
{
	if (room.kind == kGallery) {
		for (int i = room.x; i < room.x + room.Cells(); i++) {
			const Room* const above = RoomAt(room.floor + 1, i);
			if (above != NULL && above->kind == kGallery)
				return true;
		}
	}
	if (room.kind == kMetro)
		return Count(kPlatform) + Count(kTrack) + Count(kStationHall) > 0;
	if (room.kind == kTrack) {
		const Room* const hall = _First(kStationHall);
		if (hall != NULL && hall->floor == room.floor + room.Floors())
			return true;
		for (const auto& pair : fRooms) {
			if (pair.second.kind == kPlatform
				&& pair.second.floor == room.floor) {
				return true;
			}
		}
	}
	if (room.kind != kRamp)
		return false;
	const int next = room.floor < 0 ? room.floor - 1 : room.floor + 1;
	bool needed = false;
	for (const auto& pair : fRooms) {
		const Room& other = pair.second;
		if (other.kind == kRamp && other.id != room.id
			&& other.floor == room.floor) {
			return false;
		}
		needed = needed
			|| ((other.kind == kParking || other.kind == kGarage)
				&& other.floor == room.floor)
			|| (other.kind == kRamp && other.floor == next);
	}
	return needed;
}


void
World::_SendHome(Room& room)
{
	const std::vector<int> inside = room.inside;
	for (const int id : inside) {
		Person* const person = FindPerson(id);
		if (person != NULL && person->room == room.id)
			person->errand |= kSentOut;
		if (person != NULL && person->state == kInside) {
			const bool own = person->room == room.id;
			// What this one would do next in the room does not matter now.
			if (own)
				person->until = fTick;
			_Go(*person, own ? -1 : person->room);
		}
	}
	room.inside.clear();
}


void
World::_RemoveRoom(int id)
{
	Room& room = fRooms[id];
	if (is_home(room.kind) && room.state == kUsed)
		_Pay(-room.paid, &Balance::homes);
	_SendHome(room);
	for (const int person : room.people)
		_Forget(person);
	_ForgetPets(id);
	for (Plan& plan : fPlans) {
		plan.busy.erase(std::remove(plan.busy.begin(), plan.busy.end(), id),
			plan.busy.end());
		const auto waits = std::find(plan.rest.begin(), plan.rest.end(), id);
		if (waits != plan.rest.end()) {
			plan.rest.erase(waits);
			_Pay(plan.price, &Balance::building);
		}
	}
	fCounts[room.kind]--;
	fWorks.erase(id);
	_Mark(room, 0);
	const bool burned = room.fire > 0;
	fRooms.erase(id);
	// Also a guest who has checked out and is on the way outside
	for (auto& pair : fPeople) {
		if (pair.second.car == id)
			pair.second.car = 0;
		if (pair.second.room == id)
			pair.second.room = -1;
	}
	const Person* const judge = FindPerson(fJudge);
	if (fJudge >= 0 && (judge == NULL || judge->room < 0)) {
		fJudge = -1;
		fJudgeDay = Day() + 3;
		_Tell(kNewsJudgeUnhappy, -1, -1, kJudgeNoSuite);
	}
	if (burned) {
		fFires = 0;
		for (const auto& pair : fRooms)
			fFires += pair.second.fire > 0;
		if (fFires == 0)
			_EndFire();
	}
	_Changed();
	_Reroute(id, true);
}


// Who was on the way to a room that is gone, or somewhere else now
void
World::_Reroute(int id, bool isGone)
{
	for (auto& pair : fPeople) {
		Person& person = pair.second;
		if (person.state == kInside || person.state == kOutside)
			continue;
		if (person.toRoom == id) {
			_Go(person, !isGone ? id : person.room == id ? -1 : person.room);
		} else if (person.state == kClimbing && person.link == id) {
			person.floor = roundf(person.floor);
			_NextLeg(person);
		}
	}
}


bool
World::CanMove(RoomKind kind)
{
	return !is_ground(kind) && kind != kStairs && kind != kEscalator
		&& kind != kRamp && kind != kTramStop && kind != kGallery
		&& !is_station(kind) && kind != kStationHall && !is_find(kind);
}


bool
World::CanMove(const Room& room) const
{
	return CanMove(room.kind) && room.fire == 0 && !_IsNeeded(room);
}


// Everyone inside goes along.
void
World::_Place(Room& room, int floor, int x)
{
	_Mark(room, 0);
	for (const int id : room.inside) {
		Person* const person = FindPerson(id);
		if (person == NULL)
			continue;
		person->x += x - room.x;
		person->floor = floor;
		person->toFloor = floor;
	}
	room.floor = floor;
	room.x = x;
	_Mark(room, room.id);
	_Changed();
	_Reroute(room.id, false);
}


BuildResult
World::Move(int id, int floor, int x, bool tryOnly, int64_t* _cost)
{
	Room* const room = FindRoom(id);
	if (room == NULL || !CanMove(*room))
		return kInTheWay;
	const int64_t price = MoveCost(*room, floor);
	if (_cost != NULL)
		*_cost = price;
	if (floor == room->floor && x == room->x)
		return kInTheWay;
	// As if it is not there
	_Mark(*room, 0);
	fCounts[room->kind]--;
	int64_t cost = price;
	const BuildResult result = _Check(room->kind, floor, x, cost);
	_Mark(*room, id);
	fCounts[room->kind]++;
	if (result != kBuilt)
		return result;
	if (_cost != NULL)
		*_cost = cost;
	if (!CanPay(cost))
		return kNoMoney;
	if (tryOnly)
		return kBuilt;

	const Step step(*this);
	// Its old place is empty: the new floors may rest on what is there.
	_Mark(*room, 0);
	if (!_BuildFloors(room->kind, floor, x)) {
		_Mark(*room, id);
		return kNoSupport;
	}
	_Pay(-price, &Balance::building);
	Change change = Change();
	change.kind = kRoomMoved;
	change.id = id;
	change.paid = price;
	change.room.floor = room->floor;
	change.room.x = room->x;
	_Note(change);
	_Place(*room, floor, x);
	return kBuilt;
}


bool
World::SetRent(int id, int rent)
{
	Room* const room = FindRoom(id);
	if (room == NULL || (is_home(room->kind) && !room->rented
			&& room->state == kUsed)) {
		return false;
	}
	room->rent = std::max(0, std::min(3, rent));
	return true;
}


bool
World::ShowFilm(int id, bool grand)
{
	Room* const room = FindRoom(id);
	if (room == NULL || room->kind != kCinema || !CanPay(FilmCost(grand)))
		return false;
	_Pay(-FilmCost(grand), &Balance::upkeep);
	room->grandFilm = grand;
	room->since = Day();
	return true;
}


bool
World::ShowPlay(int id, bool concert)
{
	Room* const room = FindRoom(id);
	if (room == NULL || room->kind != kTheater || !CanPay(PlayCost()))
		return false;
	_Pay(-PlayCost(), &Balance::upkeep);
	_Dress(*room, concert ? 1 : 0, false);
	room->since = Day();
	return true;
}


float
World::FilmPull(const Room& room) const
{
	if (room.kind == kTheater) {
		return 1.2f * std::max(0.35f, 1 - 0.06f * (Day() - room.since));
	}
	if (room.kind != kCinema)
		return 1;
	// After a while everyone has seen it.
	return (room.grandFilm ? 1.6f : 1)
		* std::max(0.25f, 1 - 0.08f * (Day() - room.since));
}


// The look that the tower has the least of
int
World::_FreshLook(RoomKind kind)
{
	const int looks = room_type(kind).looks;
	std::vector<int> have(looks, 0);
	for (const auto& pair : fRooms) {
		if (pair.second.kind == kind)
			have[pair.second.look]++;
	}
	const int least = *std::min_element(have.begin(), have.end());
	// Art always in the same order: its price is asked before it is built.
	int look = kind == kLobbyArt ? 0 : _Random(looks);
	while (have[look] != least)
		look = (look + 1) % looks;
	return look;
}


void
World::_Dress(Room& room, int look, bool fine)
{
	room.look = look;
	room.fine = fine;
	// Each look has its own places.
	const size_t places = places_of(room).size();
	for (const int inside : room.inside) {
		Person* const person = FindPerson(inside);
		if (person != NULL && person->place >= (int)places)
			person->place = -1;
	}
	_Changed();
}


// A home that is sold is not ours any more.
bool
World::CanSetFine(const Room& room) const
{
	return can_be_fine(room.kind) && fStars >= 3 && room.fire == 0
		&& (!is_home(room.kind) || room.rented || room.state != kUsed);
}


int64_t
World::ArtCost(int look)
{
	static const int kCosts[] = { 25000, 60000, 40000, 30000 };
	return kCosts[std::max(0, std::min(3, look))];
}


int
World::ArtPieces() const
{
	if (Count(kLobbyArt) == 0)
		return 0;
	std::set<int> pieces;
	for (const auto& pair : fRooms) {
		if (pair.second.kind == kLobbyArt)
			pieces.insert(pair.second.look);
	}
	return pieces.size();
}


int64_t
World::HomeRent(RoomKind kind)
{
	return kind == kHomeSmall ? 5200 : kind == kHomeMedium ? 8000 : 13000;
}


int64_t
World::IncomeOf(const Room& room) const
{
	const float fine = (room.fine ? 1.5f : 1) * ViewOf(room.floor);
	if (is_home(room.kind) && !room.rented) {
		return (int64_t)(room_type(room.kind).income * fine)
			* (room.rent + 3) / 4;
	}
	const int64_t income = (int64_t)((is_home(room.kind)
		? HomeRent(room.kind) : room_type(room.kind).income) * fine)
			* (room.rent + 1) / 2;
	return room.kind == kOffice && fCharacter == kBusinessTower
		? income * 11 / 10 : income;
}


void
World::Renew(int id)
{
	Room* const room = FindRoom(id);
	const int cost = 5000;
	if (room == NULL || room->state != kVermin || !CanPay(cost))
		return;
	_Pay(-cost, &Balance::upkeep);
	room->state = kEmpty;
	room->since = Day();
}


// #pragma mark - ways


// A node is a row of cells beside each other on one floor. The street is one
// node with the whole of floor 0. A lift has a node for each of its floors.
// Each end of a stair and each stop of a lift is a node too, a port, with the
// walk to the next one on its row. So the way that is left gets shorter with
// every step, and nobody goes back to where they came from.


int
World::_NodeAt(int floor, int x) const
{
	if (floor == 0)
		return kStreetNode;
	if (x < 0 || x >= kCells || floor < kLowestFloor || floor > kHighestFloor)
		return -1;
	return fNodeAt[_Index(floor, x)];
}


void
World::_AddWay(int from, int to, float cost, bool staffOnly)
{
	// From where one arrives, as the search goes back from the goal
	const Edge edge = { from, cost };
	if (!staffOnly)
		fEdges[0][to].push_back(edge);
	fEdges[1][to].push_back(edge);
}


void
World::_MakeWays()
{
	fWaysOld = false;
	fNodeAt.assign(kFloors * kCells, -1);
	int nodes = 1;
	for (int floor = kLowestFloor; floor <= kHighestFloor; floor++) {
		if (floor == 0)
			continue;
		for (int x = 0; x < kCells; x++) {
			if (!HasGround(floor, x))
				continue;
			fNodeAt[_Index(floor, x)] = x > 0 && HasGround(floor, x - 1)
				? fNodeAt[_Index(floor, x - 1)] : nodes++;
		}
	}
	const int floorNodes = nodes;
	int port = nodes;
	for (const auto& pair : fRooms) {
		const RoomKind kind = pair.second.kind;
		if (kind == kStairs || kind == kEscalator
			|| (is_roof(kind) && !makes_power(kind))) {
			nodes += 2;
		}
	}
	for (const auto& pair : fLifts)
		nodes += pair.second.top - pair.second.bottom + 1;
	// Of each row: where, and which
	std::vector<std::vector<std::pair<float, int>>> ports(floorNodes);
	fPorts.clear();
	fLiftNodes.clear();
	for (const auto& pair : fLifts) {
		fLiftNodes[pair.first] = nodes;
		nodes += pair.second.top - pair.second.bottom + 1;
	}
	for (int staff = 0; staff < 2; staff++) {
		fEdges[staff].assign(nodes, std::vector<Edge>());
		fDistances[staff].assign(nodes, std::vector<float>());
	}
	fLinks.assign(floorNodes, std::vector<Link>());

	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		// What is on a roof has steps to the floor below it.
		const bool roof = is_roof(room.kind)
			&& !makes_power(room.kind);
		if (room.kind != kStairs && room.kind != kEscalator && !roof)
			continue;
		const float low = room.x + 0.8f;
		const float high = room.kind == kEscalator ? room.x + 5.7f : low;
		const float cost = room.kind == kEscalator ? 24 : 42;
		const int from = _NodeAt(room.floor - roof, room.x);
		const int to = _NodeAt(room.floor + !roof, room.x);
		if (from < 0 || to < 0)
			continue;
		const int below = port++;
		const int above = port++;
		const Link up = { false, room.id, above, low, cost, below };
		const Link down = { false, room.id, below, high, cost, above };
		ports[from].push_back(std::make_pair(low, below));
		ports[to].push_back(std::make_pair(high, above));
		fLinks[from].push_back(up);
		fLinks[to].push_back(down);
		_AddWay(below, above, cost, false);
		_AddWay(above, below, cost, false);
	}
	for (const auto& pair : fLifts) {
		const Lift& lift = pair.second;
		const LiftType& type = lift_type(lift.kind);
		const bool service = lift.kind == kServiceLift;
		const int first = fLiftNodes[pair.first];
		for (int f = lift.bottom; f <= lift.top; f++) {
			const int inside = first + f - lift.bottom;
			if (f > lift.bottom) {
				_AddWay(inside, inside - 1, 1 / type.speed, service);
				_AddWay(inside - 1, inside, 1 / type.speed, service);
			}
			const int node = _NodeAt(f, lift.x);
			if (!lift.StopsAt(f) || node < 0)
				continue;
			const float cost = (service ? 20 : 45)
				+ (lift.broken > 0 ? kBrokenCost : 0);
			const int here = port++;
			const float x = lift.x + type.cells / 2.0f;
			const Link link = { true, lift.id, inside, x, cost, here };
			fPorts[std::make_pair(lift.id, f)] = here;
			ports[node].push_back(std::make_pair(x, here));
			fLinks[node].push_back(link);
			_AddWay(here, inside, cost, service);
			_AddWay(inside, here, 15, service);
		}
	}
	for (int row = 0; row < floorNodes; row++) {
		std::sort(ports[row].begin(), ports[row].end());
		for (size_t i = 0; i < ports[row].size(); i++) {
			const int here = ports[row][i].second;
			_AddWay(here, row, 0, false);
			if (i == 0)
				continue;
			const int before = ports[row][i - 1].second;
			const float walk = (ports[row][i].first - ports[row][i - 1].first)
				/ kWalkSpeed;
			_AddWay(here, before, walk, false);
			_AddWay(before, here, walk, false);
		}
	}

	// Rows with a station and a passage
	std::set<int> stations;
	for (const auto& pair : fRooms) {
		if (is_station(pair.second.kind) || pair.second.kind == kStationHall)
			stations.insert(_NodeAt(pair.second.floor, pair.second.x));
	}
	fPassages.clear();
	for (const auto& pair : fRooms) {
		const int row = _NodeAt(pair.second.floor, pair.second.x);
		if (pair.second.kind == kPassage && stations.count(row) > 0)
			fPassages[row]++;
	}
	_CountServing();
}


bool
World::IsAtPassage(const Room& room)
{
	if (fWaysOld)
		_MakeWays();
	return fPassages.count(_NodeAt(room.floor, room.x)) > 0;
}


// How long it takes from every node to this one
const std::vector<float>&
World::_Distances(int node, bool staff)
{
	std::vector<float>& distances = fDistances[staff][node];
	if (!distances.empty())
		return distances;
	const std::vector<std::vector<Edge>>& edges = fEdges[staff];
	distances.assign(edges.size(), kNever);
	typedef std::pair<float, int> Step;
	std::priority_queue<Step, std::vector<Step>, std::greater<Step>> next;
	distances[node] = 0;
	next.push(Step(0, node));
	while (!next.empty()) {
		const Step step = next.top();
		next.pop();
		if (step.first > distances[step.second])
			continue;
		for (const Edge& edge : edges[step.second]) {
			const float cost = step.first + edge.cost;
			if (cost < distances[edge.to]) {
				distances[edge.to] = cost;
				next.push(Step(cost, edge.to));
			}
		}
	}
	return distances;
}


bool
World::CanReach(int floor, int x, bool staff)
{
	if (fWaysOld)
		_MakeWays();
	const int node = _NodeAt(floor, x);
	if (node <= kStreetNode)
		return node == kStreetNode;
	const std::vector<float>& rest = _Distances(kStreetNode, staff);
	for (const Link& link : fLinks[node]) {
		if (rest[link.port] < kNever)
			return true;
	}
	return false;
}


void
World::_NextLeg(Person& person)
{
	if (fWaysOld)
		_MakeWays();
	const int floor = (int)roundf(person.floor);
	person.floor = floor;
	person.link = -1;
	person.state = kWalking;
	const int node = _NodeAt(floor, (int)person.x);
	const int goal = _NodeAt(person.toFloor, (int)person.goalX);
	if (node >= 0 && node == goal) {
		person.stopX = person.goalX;
		return;
	}
	const Link* best = NULL;
	float least = kNever;
	if (node >= 0 && goal >= 0) {
		const std::vector<float>& rest = _Distances(goal, person.staff);
		for (const Link& link : fLinks[node]) {
			const Lift* const lift = link.lift ? FindLift(link.id) : NULL;
			if (lift != NULL && lift->kind == kServiceLift && !person.staff)
				continue;
			float cost = rest[link.to] + link.cost
				+ fabsf(link.x - person.x) / kWalkSpeed;
			if (lift != NULL) {
				const int at = floor - lift->bottom;
				cost += 3.0f * (lift->up[at].size() + lift->down[at].size())
					/ lift->cars.size();
			}
			if (cost < least) {
				least = cost;
				best = &link;
			}
		}
	}
	if (best == NULL || --person.legs < 0) {
		// There is no way, or the queues sent someone to and fro: whoever it
		// is finds a way out, but not happily.
		person.stress = std::min(1.0f, person.stress + 0.3f);
		_GiveUp(person);
		return;
	}
	person.link = best->id;
	person.stopX = best->x;
	if (!best->lift) {
		const Room& stairs = *FindRoom(best->id);
		const int lower = stairs.floor - is_roof(stairs.kind);
		person.exitFloor = lower == floor ? floor + 1 : floor - 1;
		return;
	}
	const Lift& lift = *FindLift(best->id);
	const std::vector<float>& rest = _Distances(goal, person.staff);
	least = kNever;
	person.exitFloor = floor;
	for (int f = lift.bottom; f <= lift.top; f++) {
		const auto there = fPorts.find(std::make_pair(lift.id, f));
		if (f == floor || !lift.StopsAt(f) || there == fPorts.end())
			continue;
		const float cost = rest[there->second]
			+ abs(f - floor) / lift_type(lift.kind).speed;
		if (cost < least) {
			least = cost;
			person.exitFloor = f;
		}
	}
	// A stair is nearer to where the lift would go than the lift itself.
	if (person.exitFloor == floor)
		person.stress = std::min(1.0f, person.stress + 0.3f);
}


// Outside at once
void
World::_GiveUp(Person& person)
{
	person.toRoom = -1;
	person.floor = 0;
	_Arrive(person);
}


// More than anyone needs, also with only stairs
static int
most_legs(const Person& person)
{
	return 40 + abs(person.toFloor - (int)person.floor);
}


// Where the street is, on one side of the tower
float
World::_ExitX()
{
	int left = kCells / 2;
	int right = kCells / 2;
	for (int x = 0; x < kCells; x++) {
		if (HasGround(0, x)) {
			left = std::min(left, x);
			right = std::max(right, x);
		}
	}
	for (const auto& pair : fRooms) {
		if (pair.second.kind == kTramStop && _Random() < 0.6f)
			return pair.second.x + 7;
	}
	return _Random() < 0.5f ? left - 7 : right + 8;
}


void
World::_LeaveRoom(Person& person)
{
	Room* const room = FindRoom(person.toRoom);
	if (person.state != kInside || room == NULL)
		return;
	room->inside.erase(std::remove(room->inside.begin(), room->inside.end(),
		person.id), room->inside.end());
}


void
World::_LeaveQueue(Person& person)
{
	Lift* const lift = FindLift(person.link);
	if (lift == NULL)
		return;
	for (auto* const queues : { &lift->up, &lift->down }) {
		for (std::vector<int>& queue : *queues) {
			queue.erase(std::remove(queue.begin(), queue.end(), person.id),
				queue.end());
		}
	}
	for (Car& car : lift->cars) {
		const auto found = std::find(car.riders.begin(), car.riders.end(),
			person.id);
		if (found != car.riders.end()) {
			person.floor = roundf(car.at);
			car.riders.erase(found);
		}
	}
}


void
World::_Go(Person& person, int id)
{
	if (person.state == kInside)
		_LeaveRoom(person);
	else if (person.state == kWaiting || person.state == kRiding)
		_LeaveQueue(person);
	const Room* room = id < 0 ? NULL : FindRoom(id);
	const bool wasOutside = person.state == kOutside;
	// To and from the city: over the street, or by metro
	float gate = 0;
	int gateFloor = 0;
	if (wasOutside && room != NULL && _Drives(person)) {
		person.car = _FreeSpace();
		if (person.car > 0)
			_Count(fByCar);
	}
	if (wasOutside || room == NULL) {
		gate = _ExitX();
		const Room* const space = person.car > 0 ? FindRoom(person.car) : NULL;
		const Room* pad = NULL;
		if ((person.errand & (kRich | kByAir)) != 0) {
			for (const auto& pair : fRooms) {
				if (pair.second.kind == kHelipad && pair.second.IsReady())
					pad = &pair.second;
			}
		}
		if (pad != NULL && CanReach(pad->floor, pad->x)) {
			gate = pad->x + 5;
			gateFloor = pad->floor;
		} else if (space != NULL && CanReach(space->floor, space->x)) {
			gate = space->x + 1.5f;
			gateFloor = space->floor;
		} else if (CountReady(kMetro) > 0 && _Random() < 0.45f) {
			std::vector<const Room*> platforms;
			for (const auto& pair : fRooms) {
				if (is_station(pair.second.kind) && pair.second.IsReady()
					&& CanReach(pair.second.floor, pair.second.x)) {
					platforms.push_back(&pair.second);
				}
			}
			if (!platforms.empty()) {
				const Room& station = *platforms[platforms.size() == 1 ? 0
					: _Random(platforms.size())];
				gate = station.x + 3 + _Random(24);
				gateFloor = station.floor;
				_Count(fByMetro);
			}
		}
	}
	if (wasOutside) {
		person.x = gate;
		person.floor = gateFloor;
	}
	if (room == NULL) {
		person.toRoom = -1;
		person.toFloor = gateFloor;
		person.goalX = gate;
	} else {
		person.toRoom = id;
		person.toFloor = room->floor;
		person.goalX = room->x + room->Cells() / 2.0f
			+ (_Random() - 0.5f) * room->Cells() * 0.5f;
	}
	person.legs = most_legs(person);
	_NextLeg(person);
}


// How many people there is room for
int
World::_Room(const Room& room) const
{
	const RoomType& type = room_type(room.kind);
	switch (room.kind) {
		case kMedical:
			// Four who are helped, and some who wait
			return kPatients + 6;
		case kTheater:
			return kTheaterSeats;
		case kConference:
			return 40;
		case kSharedOffice:
			return 16;
		case kDisco:
			return 30;
		default:
			return std::max(type.people, std::max(2, type.visitors / 5));
	}
}


int
World::_FreePlace(const Room& room, bool staff) const
{
	const std::vector<Place>& places = places_of(room);
	std::vector<bool> taken(places.size(), false);
	for (const int id : room.inside) {
		const Person* const person = FindPerson(id);
		if (person != NULL && person->place >= 0
			&& person->place < (int)places.size()) {
			taken[person->place] = true;
		}
	}
	// Not always the same one first
	const int first = (int)((unsigned)(room.id * 7 + fTick / 60)
		% std::max((size_t)1, places.size()));
	for (size_t i = 0; i < places.size(); i++) {
		const int at = (first + i) % places.size();
		if (!taken[at] && places[at].staff == staff)
			return at;
	}
	return -1;
}


void
World::_Arrive(Person& person)
{
	person.link = -1;
	Room* const room = FindRoom(person.toRoom);
	if (room == NULL) {
		person.state = kOutside;
		person.toRoom = -1;
		person.car = 0;
		if (person.kind == kVisitor || person.kind == kGuest
			|| person.kind == kJudge) {
			// A guest who gave up on the way still has the room.
			const Room* const own = FindRoom(person.room);
			if (own == NULL || std::find(own->people.begin(),
					own->people.end(), person.id) == own->people.end()) {
				_Forget(person.id);
				return;
			}
		}
		// Residents and workers have set when they come back.
		person.until = std::max(person.until, fTick + 40);
		// For who walks a dog: how long it is already
		person.waitedSince = fTick;
		return;
	}
	const bool own = person.room == room->id;
	if (room->fire > 0 || !room->IsReady()) {
		// Back out
		person.toRoom = -1;
		_Go(person, own ? -1 : person.room);
		return;
	}
	// Who works here is no customer.
	if (!own && is_venue(room->kind) && !person.staff) {
		if ((int)room->inside.size() >= _Room(*room) || !IsOpen(*room)) {
			person.stress = std::min(1.0f, person.stress + 0.08f);
			person.toRoom = -1;
			_Go(person, person.kind == kVisitor ? -1 : person.room);
			return;
		}
		room->today++;
		int64_t paid = room_type(room->kind).income;
		// A good wine brings a fifth more.
		if (room->kind == kRestaurant || room->kind == kPub)
			paid += (int64_t)(paid * 0.2f * _Share(kWineCellar));
		// For the view
		if (room->kind == kPanoramaBar)
			paid += (int64_t)(paid * 0.02f * room->floor);
		if (has_price(room->kind))
			paid = (int64_t)(paid * kPrices[room->rent]);
		if ((person.errand & kRich) != 0)
			paid *= 25;
		room->earned += paid;
		_Pay(paid, is_food(room->kind) ? &Balance::food
			: room->kind == kShop ? &Balance::shops
			: room->kind == kConference || room->kind == kSharedOffice
				? &Balance::offices : &Balance::fun);
	}
	if (!own && room->kind == kMedical && !person.staff) {
		if ((int)room->inside.size() >= _Room(*room)) {
			person.toRoom = -1;
			_Go(person, person.room);
			return;
		}
		if (_Patients(*room) >= kPatients)
			person.errand |= kWaits;
		room->today++;
	}
	person.state = kInside;
	if (own && is_home(room->kind)) {
		for (auto& pair : fPets) {
			if (pair.second.person == person.id)
				pair.second.out = false;
		}
	}
	person.place = _FreePlace(*room,
		own && (person.kind == kCleaner || person.kind == kGuard));
	room->inside.push_back(person.id);
	// It is quiet there.
	if (room->kind == kSpa && !person.staff)
		person.stress *= 0.5f;
	int minutes = 60;
	switch (room->kind) {
		case kFastFood:
		case kCoffeeBar:
			minutes = 30 + _Random(25);
			break;
		case kRestaurant:
			minutes = 80 + _Random(50);
			break;
		case kPub:
			minutes = 60 + _Random(80);
			break;
		case kShop:
			minutes = 20 + _Random(35);
			break;
		case kCinema:
		case kTheater:
			minutes = 130;
			break;
		case kMedical:
			minutes = (person.errand & kWaits) != 0 ? 5 : 30 + _Random(30);
			break;
		case kDisco:
		case kLibrary:
		case kPanoramaBar:
			minutes = 60 + _Random(70);
			break;
		case kConference:
			minutes = 240 + _Random(120);
			break;
		case kSharedOffice:
			minutes = 200 + _Random(200);
			break;
		case kPartyHall:
			minutes = 150;
			break;
		case kRoofGarden:
		case kCrown:
		case kArtGallery:
		case kObservatory:
			minutes = 40 + _Random(40);
			break;
		case kMuseum:
		case kAquarium:
			minutes = 60 + _Random(60);
			break;
		case kSpa:
			minutes = 90 + _Random(50);
			break;
		default:
			break;
	}
	if (person.staff && !own)
		minutes = 25;
	else if (!own && is_venue(room->kind)) {
		// Until it closes, and then everyone leaves at about the same time.
		int from;
		int to;
		opening_hours(room->kind, IsWeekend(), Minute(), from, to);
		minutes = std::min(minutes, std::max(5, to - Minute()
			+ _Random(10)));
	}
	person.until = fTick + minutes * kDayTicks / 1440;
}


// #pragma mark - people


Person&
World::_Add(PersonKind kind, int room)
{
	Person person = Person();
	person.id = fNextId++;
	person.kind = kind;
	person.room = room;
	person.name = _Random(1 << 20);
	person.toRoom = -1;
	person.place = -1;
	person.link = -1;
	person.mood = 0.8f;
	person.until = fTick;
	switch (kind) {
		case kChild:
			person.look = kFirstChild + _Random(kChildLooks);
			break;
		case kCleaner:
			person.look = kCleanerLook;
			break;
		case kGuard:
			person.look = kGuardLook;
			break;
		default:
			person.look = _Random(kAdultLooks);
			break;
	}
	return fPeople[person.id] = person;
}


void
World::_Forget(int id)
{
	Person* const person = FindPerson(id);
	if (person == NULL)
		return;
	if (person->state == kInside)
		_LeaveRoom(*person);
	else if (person->state == kWaiting || person->state == kRiding)
		_LeaveQueue(*person);
	person->state = kOutside;
	person->car = 0;
	person->until = fTick + kDayTicks * 1000;
	fGone.push_back(id);
}


// The next time that it is this minute of the day
int
World::_At(int minute) const
{
	int tick = Day() * kDayTicks + minute * kDayTicks / 1440;
	return tick <= fTick ? tick + kDayTicks : tick;
}


int
World::_Find(bool (*test)(RoomKind), const Person& person)
{
	std::vector<int> found;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if (test(room.kind) && room.id != person.toRoom && room.fire == 0
			&& IsOpen(room) && (int)room.inside.size() < _Room(room)
			&& CanReach(room.floor, room.x)) {
			// What is near is found more often, and what is cheap.
			const int far = abs(room.floor - (int)person.floor);
			const int cheap = has_price(room.kind) ? 5 - room.rent : 4;
			for (int i = 0; i < (far < 4 ? 4 : far < 12 ? 2 : 1) * cheap; i++)
				found.push_back(room.id);
		}
	}
	return found.empty() ? -1 : found[_Random(found.size())];
}


bool
World::HasJob(const Person& person)
{
	return person.kind == kWorker || person.kind == kChild
		|| (person.kind == kResident && person.id % 5 < 3
			&& !is_old(person.look));
}


void
World::_DecideResident(Person& person)
{
	const int minute = Minute();
	const bool home = person.state == kInside && person.toRoom == person.room;
	if (!home) {
		// Back from the city, or from a visit in the tower
		_Go(person, person.room);
		return;
	}
	if (minute < 400 || minute > 1380) {
		person.until = _At(400 + _Random(60));
		return;
	}
	if (_WalksDog(person))
		return;
	if (HasJob(person) && !IsWeekend() && (person.errand & 1) == 0 && minute < 570) {
		person.errand |= 1;
		person.until = _At(person.kind == kChild ? 900 + _Random(60)
			: 1010 + _Random(130));
		_Go(person, -1);
		return;
	}
	const float chance = IsWeekend() ? 0.4f : 0.22f;
	if (minute > 540 && minute < 1260 && _Random() < chance) {
		const int what = _Random(4);
		const int room = _Find(what == 0 ? is_shop : what == 1 ? is_fun
			: is_food, person);
		if (room >= 0) {
			_Go(person, room);
			return;
		}
	}
	// At another place in the room for a while
	Room& room = *FindRoom(person.room);
	const int place = _FreePlace(room, false);
	if (place >= 0)
		person.place = place;
	person.until = fTick + 100 + _Random(150);
}


// Who is with the doctor
int
World::_Patients(const Room& room) const
{
	int count = 0;
	for (const int id : room.inside) {
		const Person* const person = FindPerson(id);
		count += person != NULL && !person->staff && !WaitsForDoctor(*person);
	}
	return count;
}


bool
World::WaitsForDoctor(const Person& person) const
{
	return (person.errand & kWaits) != 0;
}


// Someone from the conference center takes a hotel room for the night.
bool
World::_StayOver(Person& person)
{
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		if (!is_hotel(room.kind) || room.state != kEmpty || room.fire > 0
			|| !room.IsReady()
			|| !CanReach(room.floor, room.x)
			|| Quality(room, NULL, NULL) < kGoodEnough) {
			continue;
		}
		room.state = kUsed;
		room.since = Day();
		room.people.push_back(person.id);
		person.kind = kGuest;
		person.room = room.id;
		_Go(person, room.id);
		return true;
	}
	return false;
}


void
World::_Decide(Person& person)
{
	const int minute = Minute();
	const bool inOwn = person.state == kInside && person.toRoom == person.room;
	const Room* const own = FindRoom(person.room);
	if (own != NULL && (own->fire > 0 || !own->IsReady()) && !inOwn) {
		// Not back before the fire is out, or the builders are done
		person.until = fTick + 40;
		return;
	}
	const Room* const there = FindRoom(person.toRoom);
	if (person.state == kInside && !person.staff && there != NULL
		&& there->kind == kMedical) {
		if (WaitsForDoctor(person)) {
			const bool turn = _Patients(*there) < kPatients;
			if (turn)
				person.errand &= ~kWaits;
			person.until = fTick + (turn ? 75 + _Random(75) : 10);
			return;
		}
		person.stress *= 0.5f;
	} else if (inOwn && CountReady(kMedical) > 0 && person.stress > 0.25f
		&& (person.errand & kTreated) == 0 && minute > 480
		&& minute < (person.kind == kWorker ? 950 : 1200)
		&& (person.kind == kResident || person.kind == kChild
			|| person.kind == kWorker)) {
		const int medical = _Find([](RoomKind kind) {
				return kind == kMedical;
			}, person);
		if (medical >= 0) {
			person.errand |= kTreated;
			_Go(person, medical);
			return;
		}
	}
	switch (person.kind) {
		case kResident:
		case kChild:
			_DecideResident(person);
			break;

		case kWorker:
			if (person.state == kOutside) {
				// Who had to go out for the builders comes back later too.
				if (!IsWeekend() && minute >= 470
					&& minute < ((person.errand & kSentOut) != 0 ? 960 : 720)) {
					_Go(person, person.room);
				} else
					person.until = _At(480 + _Random(100));
				break;
			}
			if (minute >= 1010) {
				_Go(person, -1);
				person.until = _At(480 + _Random(100));
				break;
			}
			if (!inOwn) {
				_Go(person, person.room);
				break;
			}
			if (minute >= 710 && minute < 810 && (person.errand & 2) == 0) {
				person.errand |= 2;
				const int room = _Find(is_food, person);
				if (room >= 0) {
					_Go(person, room);
					break;
				}
			}
			person.until = minute < 710 ? _At(710 + _Random(70))
				: _At(1015 + _Random(90));
			break;

		case kVisitor:
			if (person.state == kInside && !person.staff) {
				Room* const visited = FindRoom(person.toRoom);
				if (visited != NULL && has_reviews(visited->kind))
					_WriteReview(*visited, person);
			}
			if (person.state == kInside && there != NULL
				&& there->kind == kConference && _Random() < 0.3f
				&& _StayOver(person)) {
				break;
			}
			if (person.state == kInside && _Random() < 0.25f) {
				const int room = _Find(_Random(2) == 0 ? is_shop : is_food,
					person);
				if (room >= 0) {
					_Go(person, room);
					break;
				}
			}
			_Go(person, -1);
			break;

		case kGuest:
		case kJudge:
		{
			Room* const room = FindRoom(person.room);
			if (room == NULL) {
				_Go(person, -1);
				break;
			}
			const bool leaves = minute >= 470 && minute <= 720;
			if (!inOwn && (person.state != kOutside || !leaves)) {
				_Go(person, person.room);
				break;
			}
			if (minute > 1080 && (person.errand & 1) == 0) {
				person.errand |= 1;
				const int food = _Find(is_food, person);
				if (food >= 0 && _Random() < 0.6f) {
					_Go(person, food);
					break;
				}
			}
			if (!leaves) {
				person.until = _At(480 + _Random(130));
				break;
			}
			// They leave.
			if (person.kind == kJudge) {
				const bool waited = person.stress >= 0.35f;
				const bool bad = Quality(*room, NULL, NULL) <= 0.55f;
				fJudged = !waited && !bad && CountReady(kRestaurant) > 0;
				// Later ones have no star to give, but pay well.
				const int64_t thanks = fJudged && fStars > 3 ? 100000 : 0;
				if (thanks > 0)
					_Pay(thanks, &Balance::other);
				_Tell(fJudged ? kNewsJudgeHappy : kNewsJudgeUnhappy, -1, -1,
					CountReady(kRestaurant) == 0 ? kJudgeNoRestaurant
						: waited ? kJudgeWaited : kJudgeBadSuite, thanks);
				fJudge = -1;
				fJudgeDay = fJudged || fStars > 3 ? -1 : Day() + 3;
				if (_ComesByAir())
					person.errand |= kByAir;
			}
			room->people.erase(std::remove(room->people.begin(),
				room->people.end(), person.id), room->people.end());
			_WriteReview(*room, person);
			if (room->people.empty()) {
				const int64_t paid = IncomeOf(*room);
				room->earned += paid;
				room->state = kDirty;
				room->since = Day();
				_Pay(paid, &Balance::hotels);
			}
			_Go(person, -1);
			break;
		}

		case kCleaner:
		{
			if (!inOwn) {
				Room* const room = FindRoom(person.toRoom);
				if (room != NULL && room->state == kDirty) {
					room->state = kEmpty;
					room->since = Day();
				}
			}
			int next = -1;
			if (minute > 510 && minute < 1080) {
				std::set<int> claimed;
				for (const auto& pair : fPeople) {
					if (pair.second.kind == kCleaner)
						claimed.insert(pair.second.toRoom);
				}
				for (const auto& pair : fRooms) {
					if (pair.second.state == kDirty
						&& pair.second.IsReady()
						&& claimed.count(pair.first) == 0
						&& CanReach(pair.second.floor, pair.second.x, true)) {
						next = pair.first;
						break;
					}
				}
			}
			if (next >= 0)
				_Go(person, next);
			else if (!inOwn)
				_Go(person, person.room);
			else
				person.until = fTick + 60;
			break;
		}

		case kGuard:
			if (!inOwn)
				_Go(person, person.room);
			else if (_Random() < 0.15f && !fRooms.empty()) {
				// A round
				auto at = fRooms.begin();
				std::advance(at, _Random(fRooms.size()));
				if (is_venue(at->second.kind) && CanReach(at->second.floor,
						at->second.x, true) && IsOpen(at->second)) {
					person.toFloor = at->second.floor;
					_Go(person, at->first);
				} else
					person.until = fTick + 60;
			} else
				person.until = fTick + 120;
			break;
	}
}


void
World::_Move(Person& person)
{
	switch (person.state) {
		case kOutside:
		case kInside:
			if (fTick >= person.until)
				_Decide(person);
			break;

		case kWalking:
		{
			const float left = person.stopX - person.x;
			if (fabsf(left) > kWalkSpeed) {
				person.x += left > 0 ? kWalkSpeed : -kWalkSpeed;
				break;
			}
			person.x = person.stopX;
			if (person.link < 0) {
				_Arrive(person);
				break;
			}
			if (FindRoom(person.link) != NULL) {
				person.state = kClimbing;
				break;
			}
			Lift* const lift = FindLift(person.link);
			const int floor = (int)person.floor;
			if (lift == NULL || !lift->StopsAt(floor)
				|| !lift->StopsAt(person.exitFloor)
				|| person.exitFloor == floor) {
				if (lift != NULL && person.exitFloor == floor)
					_GiveUp(person);
				else
					_NextLeg(person);
				break;
			}
			person.state = kWaiting;
			person.waitedSince = fTick;
			(person.exitFloor > floor ? lift->up : lift->down)
				[floor - lift->bottom].push_back(person.id);
			break;
		}

		case kClimbing:
		{
			const Room* const stairs = FindRoom(person.link);
			const bool rolls = stairs->kind == kEscalator;
			const float step = rolls ? 0.045f : 0.026f;
			const int lower = stairs->floor - is_roof(stairs->kind);
			const bool up = person.exitFloor > lower;
			person.floor += up ? step : -step;
			const float part = std::max(0.0f, std::min(1.0f,
				person.floor - lower));
			if (rolls)
				person.x = stairs->x + 0.8f + 4.9f * part;
			if ((up && part >= 1) || (!up && part <= 0)) {
				person.floor = person.exitFloor;
				if (!rolls)
					person.stress = std::min(1.0f, person.stress + 0.012f);
				_NextLeg(person);
			}
			break;
		}

		case kWaiting:
		{
			const Lift* const lift = FindLift(person.link);
			if (lift != NULL && lift->broken > 0) {
				// They know that someone is at work on it.
				person.waitedSince++;
				person.stress = std::min(1.0f, person.stress + 0.0003f);
				break;
			}
			const int waited = fTick - person.waitedSince;
			if (waited > 50)
				person.stress = std::min(1.0f, person.stress + 0.0016f);
			if (waited > kPatience) {
				_LeaveQueue(person);
				person.stress = std::min(1.0f, person.stress + 0.2f);
				_GiveUp(person);
			}
			break;
		}

		case kRiding:
			break;
	}
}


// #pragma mark - lifts


bool
World::_IsCalled(const Lift& lift, int floor, int way) const
{
	const int at = floor - lift.bottom;
	return (way >= 0 && !lift.up[at].empty())
		|| (way <= 0 && !lift.down[at].empty());
}


// The next floor that way where someone waits and to which no other car
// goes, or kNoFloor
int
World::_CallAhead(const Lift& lift, const Car& car, int way) const
{
	const int from = way > 0 ? (int)floorf(car.at) + 1
		: (int)ceilf(car.at) - 1;
	for (int f = from; f >= lift.bottom && f <= lift.top; f += way) {
		if (!lift.StopsAt(f) || !_IsCalled(lift, f, 0))
			continue;
		size_t coming = 0;
		for (const Car& other : lift.cars)
			coming += &other != &car && other.goal == f;
		const int at = f - lift.bottom;
		if (coming * lift_type(lift.kind).room
				< lift.up[at].size() + lift.down[at].size()) {
			return f;
		}
	}
	return kNoFloor;
}


// For empty cars that take those who go up first, or down: the farthest floor
// on the other side where someone goes that way
int
World::_CallFirst(const Lift& lift, const Car& car, int way) const
{
	const int from = way > 0 ? lift.bottom : lift.top;
	for (int f = from; f >= lift.bottom && f <= lift.top; f += way) {
		if (!lift.StopsAt(f) || !_IsCalled(lift, f, way))
			continue;
		size_t coming = 0;
		for (const Car& other : lift.cars)
			coming += &other != &car && other.goal == f;
		if (coming * lift_type(lift.kind).room
				< (way > 0 ? lift.up : lift.down)[f - lift.bottom].size()) {
			return f;
		}
	}
	return kNoFloor;
}


void
World::SetFirst(int id, bool weekend, int part, int way)
{
	Lift* const lift = FindLift(id);
	if (lift != NULL && part >= 0 && part < kDayParts && way >= -1
		&& way <= 1) {
		lift->first[weekend][part] = way;
	}
}


void
World::_OpenDoors(Lift& lift, Car& car, bool works)
{
	const int floor = (int)roundf(car.at);
	const int at = floor - lift.bottom;
	car.doors = kDoorTicks;
	car.goal = kNoFloor;
	std::vector<int> stay;
	std::vector<int> leave;
	for (const int id : car.riders)
		(FindPerson(id)->exitFloor == floor ? leave : stay).push_back(id);
	car.riders = stay;
	for (const int id : leave) {
		Person& person = *FindPerson(id);
		person.floor = floor;
		_NextLeg(person);
	}
	if (!works)
		return;
	if (car.riders.empty()) {
		const bool goesOn = car.way != 0 && _IsCalled(lift, floor, car.way);
		if (!goesOn) {
			if (car.way != 0 && _CallAhead(lift, car, car.way) != kNoFloor)
				return;
			const bool up = !lift.up[at].empty();
			const bool down = !lift.down[at].empty();
			car.way = up && down
				? (lift.first[IsWeekend()][DayPart()] < 0 ? -1 : 1)
				: up ? 1 : down ? -1 : 0;
		}
	}
	if (car.way == 0)
		return;
	std::vector<int>& queue = (car.way > 0 ? lift.up : lift.down)[at];
	while (!queue.empty()
		&& (int)car.riders.size() < lift_type(lift.kind).room) {
		Person& person = *FindPerson(queue.front());
		queue.erase(queue.begin());
		person.state = kRiding;
		car.riders.push_back(person.id);
		lift.carried++;
		const int waited = fTick - person.waitedSince;
		lift.waited += waited;
		float& usual = fWaits[floor - kLowestFloor];
		usual += (waited - usual) * 0.15f;
	}
}


void
World::_MoveLift(Lift& lift)
{
	if (lift.broken > 0) {
		if (fTick >= lift.broken)
			_StartLift(lift);
		return;
	}
	const LiftType& type = lift_type(lift.kind);
	const int plan = lift.plan[IsWeekend()][DayPart()];
	const int first = lift.first[IsWeekend()][DayPart()];
	for (size_t i = 0; i < lift.cars.size(); i++) {
		Car& car = lift.cars[i];
		if (car.doors > 0) {
			car.doors--;
			continue;
		}
		// At least one works.
		const bool works = (int)i < std::max(1, plan);
		if (car.at == floorf(car.at)) {
			const int floor = (int)car.at;
			bool stops = false;
			bool ahead = false;
			for (const int id : car.riders) {
				const int exit = FindPerson(id)->exitFloor;
				stops = stops || exit == floor;
				ahead = ahead || (exit - floor) * car.way > 0;
			}
			const bool room = (int)car.riders.size() < type.room;
			if (works && room && lift.StopsAt(floor)) {
				stops = stops || (car.way != 0
					&& _IsCalled(lift, floor, car.way));
				if (!stops && car.riders.empty()
					&& _IsCalled(lift, floor, 0)) {
					stops = car.way == 0
						|| _CallAhead(lift, car, car.way) == kNoFloor;
				}
			}
			if (stops) {
				_OpenDoors(lift, car, works);
				continue;
			}
			if (!ahead) {
				if (!car.riders.empty()) {
					car.way = FindPerson(car.riders[0])->exitFloor > floor
						? 1 : -1;
				} else {
					int next = kNoFloor;
					if (works) {
						const int way = car.way == 0 ? 1 : car.way;
						if (first != 0)
							next = _CallFirst(lift, car, first);
						if (next == kNoFloor)
							next = _CallAhead(lift, car, way);
						if (next == kNoFloor)
							next = _CallAhead(lift, car, -way);
					}
					car.goal = next;
					if (next == kNoFloor)
						next = car.home;
					car.way = next > floor ? 1 : next < floor ? -1 : 0;
				}
			}
		}
		if (car.way == 0)
			continue;
		const float next = car.way > 0 ? floorf(car.at) + 1
			: ceilf(car.at) - 1;
		car.at += car.way * type.speed;
		if ((next - car.at) * car.way <= 0.001f)
			car.at = next;
		if (car.at >= lift.top || car.at <= lift.bottom)
			car.at = std::max(lift.bottom, std::min(lift.top,
				(int)roundf(car.at)));
	}
}


int
World::BrokenLift() const
{
	for (const auto& pair : fLifts) {
		if (pair.second.broken > 0)
			return pair.first;
	}
	return -1;
}


// Everyone gets out at a floor where it stops, and those who wait may know
// another way.
void
World::StopLift(int id)
{
	Lift* const lift = FindLift(id);
	if (lift == NULL || BrokenLift() >= 0)
		return;
	lift->broken = fTick + kRepairTicks;
	std::vector<int> all;
	for (Car& car : lift->cars) {
		int floor = (int)roundf(car.at);
		for (int away = 0; away < kFloors && !lift->StopsAt(floor); away++) {
			const int middle = (int)roundf(car.at);
			floor = lift->StopsAt(middle - away) ? middle - away
				: middle + away;
		}
		if (lift->StopsAt(floor))
			car.at = floor;
		car.way = 0;
		car.doors = 0;
		car.goal = kNoFloor;
		for (const int rider : car.riders) {
			FindPerson(rider)->floor = roundf(car.at);
			all.push_back(rider);
		}
		car.riders.clear();
	}
	for (auto* const queues : { &lift->up, &lift->down }) {
		for (std::vector<int>& queue : *queues) {
			all.insert(all.end(), queue.begin(), queue.end());
			queue.clear();
		}
	}
	_Changed();
	for (const int person : all)
		_NextLeg(*FindPerson(person));
	_Tell(kNewsLiftStopped, -1, -1, id);
}


void
World::_StartLift(Lift& lift)
{
	lift.broken = 0;
	lift.served = Day();
	_Changed();
	_Tell(kNewsLiftRuns, -1, -1, lift.id);
}


bool
World::RepairLift()
{
	Lift* const lift = FindLift(BrokenLift());
	if (lift == NULL || !CanPay(RepairCost()))
		return false;
	_Pay(-RepairCost(), &Balance::upkeep);
	_StartLift(*lift);
	return true;
}


// A machine room takes care of one lift a day: the one that waited longest.
void
World::_Maintain()
{
	for (int i = Serving(kMachines); i > 0; i--) {
		Lift* next = NULL;
		for (auto& pair : fLifts) {
			Lift& lift = pair.second;
			if (lift.broken == 0 && lift.served < Day()
				&& (next == NULL || lift.served < next->served)) {
				next = &lift;
			}
		}
		if (next == NULL)
			return;
		next->served = Day();
	}
}


// Only one that had no maintenance for more than a year stops now and then,
// by day, and never while another one stands still or there is a fire.
void
World::_CheckLifts()
{
	const int minute = Minute();
	if (minute < 480 || minute > 1200 || fFires > 0 || fThreat > 0
		|| BrokenLift() >= 0) {
		return;
	}
	for (const auto& pair : fLifts) {
		if (Day() - pair.second.served > kServiceDays && _Random() < 0.01f) {
			StopLift(pair.first);
			return;
		}
	}
}


// What people waited lately fades, and who still waits counts too.
void
World::_CountWaits()
{
	std::vector<std::pair<float, int>> now(kFloors);
	for (const auto& pair : fLifts) {
		const Lift& lift = pair.second;
		for (int f = lift.bottom; f <= lift.top; f++) {
			auto& floor = now[f - kLowestFloor];
			for (const auto* const queue : { &lift.up[f - lift.bottom],
					&lift.down[f - lift.bottom] }) {
				for (const int id : *queue) {
					floor.first += fTick - FindPerson(id)->waitedSince;
					floor.second++;
				}
			}
		}
	}
	for (int i = 0; i < kFloors; i++) {
		fWaits[i] *= 0.93f;
		if (now[i].second > 0)
			fWaits[i] = std::max(fWaits[i], now[i].first / now[i].second);
	}
}


float
World::WaitAt(int floor) const
{
	return floor < kLowestFloor || floor > kHighestFloor ? 0
		: fWaits[floor - kLowestFloor];
}


// #pragma mark - how it goes


int
World::ServedBy(RoomKind kind)
{
	switch (kind) {
		case kArchive:
			return 6;
		case kWineCellar:
			return 4;
		case kStorage:
			return 8;
		case kMachines:
			// One a day, and each once a year
			return kServiceDays;
		default:
			return 0;
	}
}


int
World::Demand(RoomKind kind) const
{
	if (kind == kMachines)
		return fLifts.size();
	if (kind == kWineCellar)
		return CountReady(kRestaurant) + CountReady(kPub);
	int count = 0;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		count += room.state == kUsed && ((kind == kArchive
				&& room.kind == kOffice)
			|| (kind == kStorage && is_home(room.kind)));
	}
	return count;
}


void
World::_CountServing()
{
	fServing.clear();
	fLibraries.clear();
	for (const auto& pair : fRooms) {
		if (!pair.second.IsReady())
			continue;
		if (pair.second.kind == kLibrary && IsReached(pair.second))
			fLibraries.push_back(pair.second.floor);
		if (ServedBy(pair.second.kind) > 0 && IsReached(pair.second))
			fServing[pair.second.kind]++;
	}
}


int
World::Serving(RoomKind kind)
{
	if (fWaysOld)
		_MakeWays();
	const auto found = fServing.find(kind);
	return found == fServing.end() ? 0 : found->second;
}


// For what part of those who need it there is enough
float
World::_Share(RoomKind kind) const
{
	const auto found = fServing.find(kind);
	if (found == fServing.end())
		return 0;
	return std::min(1.0f, found->second * ServedBy(kind)
		/ (float)std::max(1, Demand(kind)));
}


void
World::_Count(Flow& flow)
{
	flow.today++;
	flow.hours[Minute() / 60]++;
}


std::set<int>
World::TakenSpaces() const
{
	std::set<int> taken;
	if (Spaces() == 0)
		return taken;
	for (const auto& pair : fPeople) {
		if (pair.second.car > 0)
			taken.insert(pair.second.car);
	}
	return taken;
}


// The one nearest to the street, or 0. Without a way to walk from there it is
// of no use.
int
World::_FreeSpace()
{
	if (Spaces() == 0)
		return 0;
	const std::set<int> taken = TakenSpaces();
	const Room* best = NULL;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if ((room.kind == kParking || room.kind == kGarage)
			&& taken.count(room.id) == 0
			&& (best == NULL || abs(room.floor) < abs(best->floor))
			&& CanReach(room.floor, room.x)) {
			best = &room;
		}
	}
	return best == NULL ? 0 : best->id;
}


bool
World::_Drives(const Person& person)
{
	return (person.kind == kWorker && person.id % 4 == 0)
		|| (person.kind == kGuest && person.id % 3 == 0)
		|| (person.kind == kVisitor && (person.errand & kByCar) != 0);
}


float
World::RecyclingLoad() const
{
	return fPopulation / (float)kPeopleForRecycling
		/ std::max(1, CountReady(kRecycling));
}


int
World::DayPart() const
{
	const int minute = Minute();
	return minute < 390 ? 0 : minute < 570 ? 1 : minute < 700 ? 2
		: minute < 840 ? 3 : minute < 1000 ? 4 : 5;
}


int
World::DirtyRooms() const
{
	int count = 0;
	for (const auto& pair : fRooms)
		count += pair.second.state == kDirty;
	return count;
}


bool
World::IsOpen(const Room& room) const
{
	if (!room.IsReady() || room.IsClosedFind())
		return false;
	if (!is_venue(room.kind))
		return true;
	int from;
	int to;
	const int minute = Minute();
	opening_hours(room.kind, IsWeekend(), minute, from, to);
	return minute >= from && minute < to && room.fire == 0
		&& !(room.kind == kRoofGarden && fWeather >= kRain)
		&& !(room.kind == kObservatory && fWeather != kClear);
}


int
World::OpensAt(const Room& room) const
{
	int from = 0;
	int to = 0;
	opening_hours(room.kind, IsWeekend(), Minute(), from, to);
	return Minute() < from ? from : -1;
}


bool
World::NeedsCustomers(RoomKind kind)
{
	return needs_customers(kind);
}


bool
World::IsNearLibrary(const Room& room) const
{
	for (const int floor : fLibraries) {
		if (abs(floor - room.floor) <= 10)
			return true;
	}
	return false;
}


float
World::_StressOf(const Room& room) const
{
	float stress = 0;
	int count = 0;
	for (const int id : room.people) {
		const Person* const person = FindPerson(id);
		if (person != NULL) {
			stress += std::max(person->stress, 1 - person->mood);
			count++;
		}
	}
	return count == 0 ? 0 : stress / count;
}


float
World::Quality(const Room& room, float* _noise, float* _access) const
{
	float noise = 0;
	const bool quiet = is_home(room.kind) || is_hotel(room.kind)
		|| room.kind == kOffice;
	if (quiet) {
		for (int floor = room.floor - 1; floor <= room.floor + 1; floor++) {
			for (int x = room.x - 14; x < room.x + room.Cells() + 14; x++) {
				const Room* const near = RoomAt(floor, x);
				if (near == NULL || near->id == room.id || !near->IsReady())
					continue;
				const int range = noise_of(*near);
				const int away = x < room.x ? room.x - x
					: x >= room.x + room.Cells()
						? x - room.x - room.Cells() + 1 : 0;
				if (range == 0 || away > range
					|| (floor != room.floor && away > 0)) {
					continue;
				}
				noise = std::max(noise, floor == room.floor
					? 0.4f + 0.6f * range / 14 : 0.35f);
			}
		}
	}
	const float access = _StressOf(room);
	float quality = 0.86f - 0.55f * access - 0.35f * noise;
	if (quiet)
		quality -= 0.14f * (room.rent - 1);
	if (room.kind == kOffice && fStars >= 3) {
		quality -= (CountReady(kMedical) == 0 ? 0.08f : 0)
			+ (Spaces() * 3 < CountReady(kOffice) ? 0.08f : 0);
	}
	// The part of the trash that stays
	if (quiet && fStars >= 4) {
		quality -= 0.1f * (CountReady(kRecycling) == 0 ? 1
			: std::max(0.0f, 1 - 1 / std::max(1.0f, RecyclingLoad())));
	}
	if (is_home(room.kind)) {
		quality += 0.06f * _Share(kStorage)
			+ (IsNearLibrary(room) ? 0.06f : 0);
	}
	if (room.fine)
		quality += 0.08f;
	if (IsFresh(room))
		quality += 0.05f;
	if (quiet)
		quality += 0.02f * ArtPieces();
	if (is_hotel(room.kind) && CountReady(kSpa) > 0)
		quality += 0.05f;
	if (is_home(room.kind) && CountReady(kRoofGarden) > 0)
		quality += 0.05f;
	if (is_home(room.kind) && fCharacter == kLivingTower)
		quality += 0.06f;
	if (_noise != NULL)
		*_noise = noise;
	if (_access != NULL)
		*_access = access;
	return std::max(0.0f, std::min(1.0f, quality));
}


float
World::MeanWait() const
{
	float waited = 0;
	int carried = 0;
	for (const auto& pair : fLifts) {
		waited += pair.second.waited;
		carried += pair.second.carried;
	}
	return carried == 0 ? 0 : waited / carried;
}


int
World::PeopleFor(int stars) const
{
	return kPeopleFor[std::max(0, std::min(6, stars))];
}


std::vector<int>
World::Missing() const
{
	std::vector<int> missing;
	const auto need = [this, &missing](RoomKind kind) {
		if (CountReady(kind) == 0)
			missing.push_back(kind);
	};
	switch (fStars) {
		case 2:
			need(kSecurity);
			break;
		case 3:
			need(kMedical);
			need(kRecycling);
			if (Spaces() == 0)
				missing.push_back(kParking);
			need(kHotelSuite);
			need(kRestaurant);
			if (!fJudged)
				missing.push_back(kRoomKinds);
			break;
		case 4:
			need(has_metro(fSite) ? kMetro : kTramStop);
			need(kRoofGarden);
			break;
		case 5:
			need(kCrown);
			break;
	}
	return missing;
}


void
World::_CheckStars()
{
	if (fStars >= 6)
		return;
	const std::vector<int> missing = Missing();
	if (fStars == 3 && missing.size() == 1 && missing[0] == kRoomKinds
		&& fJudge < 0 && fJudgeDay < 0
		&& fPopulation >= PeopleFor(4) * 2 / 3) {
		fJudgeDay = Day() + 1;
	}
	if (fPopulation < PeopleFor(fStars + 1) || !missing.empty())
		return;
	fStars++;
	fChanges++;
	if (fStars == 6) {
		fPartyDay = Day() + (Minute() < kPartyFrom ? 0 : 1);
		_Tell(kNewsTower);
	} else
		_Tell(kNewsStar, -1, -1, fStars);
	if (fStars == 3 && fCharacter == kNoCharacter)
		_Tell(kNewsCharacter);
}


// #pragma mark - days


Person&
World::_AddToHome(Room& room, PersonKind kind, bool old)
{
	Person& person = _Add(kind, room.id);
	while (kind == kResident && is_old(person.look) != old)
		person.look = _Random(kAdultLooks);
	person.until = fTick + 20 * room.people.size();
	room.people.push_back(person.id);
	return person;
}


void
World::_ChooseHousehold(Room& room)
{
	// Of a hundred, for each size of home
	static const int kChances[3][kHouseholds] = {
		{ 55, 32, 0, 0, 0, 13, 0 },
		{ 5, 22, 18, 30, 10, 15, 0 },
		{ 0, 3, 14, 53, 15, 0, 15 }
	};
	const int size = room.kind - kHomeSmall;
	int chance = _Random(100);
	int which = 0;
	while (which < kHouseholds - 1 && chance >= kChances[size][which])
		chance -= kChances[size][which++];
	room.household = (Household)which;
	int adults = 2;
	int old = 0;
	int children = 0;
	switch (room.household) {
		case kSingle:
			adults = 1;
			break;
		case kOneParent:
			adults = 1;
			children = 1 + _Random(size + 1);
			break;
		case kFamily:
			children = 1 + _Random(size + 1);
			break;
		case kFriends:
			adults = size + 1 + _Random(2);
			break;
		case kSeniors:
			adults = 0;
			old = 1 + _Random(2);
			break;
		case kThreeAges:
			old = 1;
			children = 1 + _Random(2);
			break;
		default:
			break;
	}
	for (int i = 0; i < adults; i++)
		_AddToHome(room, kResident);
	for (int i = 0; i < old; i++)
		_AddToHome(room, kResident, true);
	for (int i = 0; i < children; i++)
		_AddToHome(room, kChild);
}


// Now and then someone finds a partner, or a child is born.
void
World::_GrowHouseholds()
{
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		if (!is_home(room.kind) || room.state != kUsed || room.mood < 0.5f
			|| _Random() > 0.12f) {
			continue;
		}
		// As many as there are places at the table and on the sofa
		const size_t most = 2 + 2 * (room.kind - kHomeSmall);
		if (room.people.size() >= most)
			continue;
		if (room.household == kSingle) {
			room.household = kPair;
			_Tell(kNewsGrew, room.id, _AddToHome(room, kResident).id);
		} else if ((room.household == kPair && room.kind != kHomeSmall)
			|| room.household == kFamily) {
			room.household = kFamily;
			_Tell(kNewsGrew, room.id, _AddToHome(room, kChild).id);
		}
	}
}


void
World::_MoveIn(Room& room)
{
	room.state = kUsed;
	room.since = Day();
	const RoomType& type = room_type(room.kind);
	if (is_home(room.kind)) {
		_ChooseHousehold(room);
		_MayGetPet(room);
	}
	for (int i = 0; i < type.people && !is_home(room.kind); i++) {
		const PersonKind kind = is_hotel(room.kind) ? kGuest : kWorker;
		Person& person = _Add(kind, room.id);
		room.people.push_back(person.id);
		if (kind == kWorker)
			person.until = _At(480 + _Random(100));
		else
			person.until = fTick + 20 * i;
	}
	if (is_home(room.kind) && !room.rented) {
		room.paid = IncomeOf(room);
		room.earned += room.paid;
		_Pay(room.paid, &Balance::homes);
	}
	if (!is_hotel(room.kind))
		_Tell(kNewsMovedIn, room.id);
}


void
World::_MoveOut(Room& room)
{
	for (size_t i = 0; i < fWishes.size();) {
		if (std::find(room.people.begin(), room.people.end(),
				fWishes[i].person) != room.people.end()) {
			fWishes.erase(fWishes.begin() + i);
		} else
			i++;
	}
	for (const int person : room.people)
		_Forget(person);
	room.people.clear();
	_ForgetPets(room.id);
	if (is_home(room.kind))
		_Pay(-room.paid, &Balance::homes);
	room.paid = 0;
	room.state = kEmpty;
	room.since = Day();
	_Tell(kNewsMovedOut, room.id);
}


void
World::_LetRooms()
{
	const int minute = Minute();
	const bool hotels = minute > 930 && minute < 1300;
	const bool others = minute > 480 && minute < 1200;
	std::vector<int> ids;
	for (const auto& pair : fRooms) {
		if (pair.second.state == kEmpty && pair.second.fire == 0
			&& pair.second.IsReady()) {
			ids.push_back(pair.first);
		}
	}
	for (const int id : ids) {
		Room& room = fRooms[id];
		const bool hotel = is_hotel(room.kind);
		if (!(hotel ? hotels : others)
			|| !(hotel || is_home(room.kind) || room.kind == kOffice)
			|| !CanReach(room.floor, room.x)) {
			continue;
		}
		const float quality = Quality(room, NULL, NULL);
		if (quality < kGoodEnough)
			continue;
		const bool judge = room.kind == kHotelSuite && fJudgeDay >= 0
			&& Day() >= fJudgeDay && fJudge < 0;
		// The VIP steps out when the helicopter stands on the helipad.
		const float flight = judge && _ComesByAir() ? HelicopterAt(fTick) : -1;
		const bool lands = flight >= 0.4f && flight < 0.7f;
		const float guests = (fCharacter == kHotelTower ? 1.2f : 1)
			* kSiteGuests[fSite];
		if (!lands && _Random() > (hotel ? 0.16f * guests : 0.12f) * quality)
			continue;
		if (judge && !lands && _ComesByAir())
			continue;
		if (judge) {
			room.state = kUsed;
			Person& judge = _Add(kJudge, id);
			room.people.push_back(judge.id);
			fJudge = judge.id;
			if (lands)
				judge.errand |= kByAir;
			_Tell(kNewsJudgeComes, id, judge.id, lands);
			continue;
		}
		if (!_WriterTakes(room))
			_MoveIn(room);
	}
}


// Ice cream and gardens are for summer, warm rooms for winter.
static float
season_pull(const Room& room, Season season, Site site)
{
	// It is never cold on the island, and in the desert nobody sits outside
	// in summer.
	static const float kOutside[kSites][4] = { { 1.1f, 1.4f, 0.8f, 0.3f },
		{ 1.1f, 1.4f, 0.8f, 0.3f }, { 1.1f, 1.4f, 0.8f, 0.3f },
		{ 1.3f, 1.4f, 1.2f, 1.1f }, { 1.3f, 0.5f, 1.2f, 1.2f } };
	static const float kWarm[] = { 1, 0.9f, 1.1f, 1.25f };
	static const int kIceCream = 4;
	if (room.kind == kRoofGarden
		|| (room.kind == kFastFood && room.look == kIceCream)) {
		return kOutside[site][season];
	}
	return room.kind == kCoffeeBar || room.kind == kPub
		|| room.kind == kCinema || room.kind == kMuseum
		|| room.kind == kAquarium || room.kind == kSpa
		|| room.kind == kTheater || room.kind == kDisco
		|| room.kind == kLibrary || room.kind == kArtGallery
		|| is_find(room.kind)
			? site == kIslandSite || site == kDesertSite ? 1 : kWarm[season]
			: 1;
}


World::Energy
World::EnergyOf(Season season, Weather weather) const
{
	// For each cell of a room, for a car of a lift, and for solar panels
	static const float kHeat[] = { 2, 0.3f, 2.5f, 6 };
	static const float kPower[] = { 2, 2.6f, 2.1f, 2.4f };
	static const float kSun[] = { 1000, 1700, 700, 300 };
	static const float kLight[] = { 1, 0.55f, 0.3f, 0.1f };
	static const int kCarPower = 60;
	// Hardly any heating where it is warm, and much cooling in summer. The
	// sun is strong in the desert.
	static const float kSiteHeat[kSites] = { 1, 1, 1.2f, 0.15f, 0.25f };
	static const float kSiteCool[kSites] = { 1, 1, 1, 1.2f, 1.6f };
	static const float kSiteSun[kSites] = { 1, 1, 1, 1.2f, 1.5f };
	const float cool = season == kSummer ? kSiteCool[fSite] : 1;
	// For a wind turbine: there is more wind higher up.
	static const float kWind[] = { 1100, 800, 1400, 1500 };
	static const float kBlows[] = { 0.7f, 1, 1.3f, 1.1f };
	float heated = 0;
	float used = 0;
	float wind = 0;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if (room.kind == kTurbine && room.IsReady()) {
			wind += kWind[season] * kBlows[weather]
				* (1 + room.floor * 0.01f);
		}
		if (is_roof(room.kind) || room.kind == kGallery
			|| room.kind == kTramStop || room.kind == kLobbyArt) {
			continue;
		}
		const float cells = room.Cells() * room.Floors();
		const bool out = !room.IsReady()
			|| (room.state == kEmpty && !is_hotel(room.kind));
		used += cells * (out ? 0.2f : 1);
		if (room.kind != kParking && room.kind != kRamp
			&& room.kind != kGarage) {
			heated += cells * (out ? 0.4f : 1);
		}
	}
	int cars = 0;
	for (const auto& pair : fLifts)
		cars += pair.second.cars.size();
	// Each of the first three machine rooms saves a part.
	const auto machines = fServing.find(kMachines);
	const float saved = 1 - 0.08f * (machines == fServing.end() ? 0
		: std::min(3, machines->second));
	Energy energy;
	energy.gas = heated * kHeat[season] * kSiteHeat[fSite] * saved;
	energy.power = (used * kPower[season] * cool + cars * kCarPower)
		* saved;
	const float sun = CountReady(kSolar) * kSun[season] * kLight[weather]
		* kSiteSun[fSite];
	const float made = sun + wind;
	// What is left over brings half of what power costs.
	const float worth = made <= energy.power ? 1
		: (energy.power + (made - energy.power) / 2) / made;
	energy.sun = sun * worth;
	energy.wind = wind * worth;
	return energy;
}


// More people come with a longer platform, a second track and a hall, when
// there is a way to them.
float
World::_StationPull()
{
	if (CountReady(kMetro) == 0)
		return 1;
	std::set<int> reached;
	for (const auto& pair : fRooms) {
		const RoomKind kind = pair.second.kind;
		if ((kind == kPlatform || kind == kTrack || kind == kStationHall)
			&& pair.second.IsReady() && IsReached(pair.second)) {
			reached.insert(kind);
		}
	}
	return 1.5f + 0.15f * reached.count(kPlatform)
		+ 0.2f * reached.count(kTrack) + 0.1f * reached.count(kStationHall);
}


// How many come in each season, against the city
static const float kSiteVisitors[kSites][4] = {
	{ 1, 1, 1, 1 }, { 1, 1.5f, 0.9f, 0.6f }, { 0.9f, 1, 0.9f, 1.2f },
	{ 1.1f, 1.3f, 1, 1.1f }, { 1.2f, 0.6f, 1.1f, 1.3f }
};


void
World::_SendVisitors()
{
	const float gates = _StationPull()
		* (Count(kTramStop) > 0 ? 1.2f : 1) * (IsWeekend() ? 1.4f : 1)
		* (fWeather >= kRain ? 0.8f : 1)
		* kSiteVisitors[fSite][TheSeason()]
		* (!has_metro(fSite) && Count(kTramStop) > 0 ? 1.4f : 1)
		* (fFeast != kNoFeast ? 1.3f : 1)
		* (fCharacter == kNightTower && Minute() >= 1080 ? 1.2f : 1);
	std::vector<int> ids;
	for (const auto& pair : fRooms) {
		if (is_venue(pair.second.kind) && IsOpen(pair.second))
			ids.push_back(pair.first);
	}
	for (const int id : ids) {
		const Room& room = fRooms[id];
		if (room.inside.size() >= (size_t)_Room(room)
			|| !CanReach(room.floor, room.x)) {
			continue;
		}
		int from;
		int to;
		opening_hours(room.kind, IsWeekend(), Minute(), from, to);
		if (Minute() > to - 60)
			continue;
		// The visitors of a day are for both parties.
		const int open = room.kind == kPartyHall ? 240 + 290 : to - from;
		// High up, fewer come from the street, but for the view.
		// The passage leads travelers past the shops.
		const auto passage = fPassages.find(_NodeAt(room.floor, room.x));
		const float travelers = passage == fPassages.end() ? 1
			: 1.2f + 0.1f * std::min(4, passage->second);
		const float far = is_fun(room.kind) || travelers > 1 ? 1
			: 1 / (1 + abs(room.floor) * 0.03f);
		const float chance = room_type(room.kind).visitors * gates * far
			* travelers
			* FilmPull(room) * season_pull(room, TheSeason(), fSite)
			* (IsFresh(room) ? 1.1f : 1)
			* (room.rated == 0 ? 1 : 0.85f + 0.05f * room.rating)
			* (has_price(room.kind) ? kDrawn[room.rent] : 1)
			* 0.8f / (open * kDayTicks / 1440 / 10.0f);
		if (_Random() < chance) {
			Person& person = _Add(kVisitor, -1);
			_Go(person, id);
			if (room.kind == kAquarium && _Random() < 0.5f) {
				Person& child = _Add(kVisitor, -1);
				child.look = kFirstChild + _Random(kChildLooks);
				_Go(child, id);
			}
		}
		// Some come only because they can park.
		if (Spaces() > 0 && _Random() < chance / 4 && _FreeSpace() > 0) {
			Person& person = _Add(kVisitor, -1);
			person.errand |= kByCar;
			_Go(person, id);
		}
	}
}


float
World::HelicopterAt(int tick) const
{
	const int kEvery = 900;
	const int kStays = 300;
	const int start = tick - tick % kEvery;
	const int minute = (int64_t)(start % kDayTicks) * 1440 / kDayTicks;
	if (tick - start >= kStays || minute < 480 || minute > 1260
		|| fWeather >= kRain) {
		return -1;
	}
	return (tick - start) / (float)kStays;
}


void
World::_Helicopter()
{
	// When it has landed
	if (HelicopterAt(fTick) != 0.4f)
		return;
	_Pay(6000, &Balance::other);
	int id = -1;
	for (const auto& pair : fRooms) {
		if (pair.second.kind == kHelipad)
			id = pair.first;
	}
	const Room& pad = fRooms[id];
	if (!CanReach(pad.floor, pad.x))
		return;
	for (int i = 0; i < 3; i++) {
		Person& person = _Add(kVisitor, -1);
		person.errand = kRich;
		const int room = _Find(i == 0 ? is_shop : i == 1 ? is_fun : is_food,
			person);
		if (room >= 0)
			_Go(person, room);
		else
			_Forget(person.id);
	}
}


void
World::_CheckWishes()
{
	static const RoomKind kWishes[] = { kCoffeeBar, kFastFood, kRestaurant,
		kShop, kRoofGarden, kCinema, kEscalator, kStairs,
		kPub, kMuseum, kAquarium, kSpa, kTheater, kDisco, kLibrary,
		kArtGallery, kLobbyArt };
	for (size_t i = 0; i < fWishes.size();) {
		const Wish wish = fWishes[i];
		if (CountReady(wish.kind) > wish.count) {
			const int64_t thanks = 10000 + room_type(wish.kind).cost / 5;
			_Pay(thanks, &Balance::other);
			_Tell(kNewsWishDone, -1, wish.person, wish.kind, thanks);
			Person* const person = FindPerson(wish.person);
			if (person != NULL)
				person->mood = 1;
			fWishes.erase(fWishes.begin() + i);
		} else if (Day() - wish.day > 9)
			fWishes.erase(fWishes.begin() + i);
		else
			i++;
	}
	if (fWishes.size() >= 3 || _Random() > 0.4f)
		return;
	std::vector<int> residents;
	for (const auto& pair : fPeople) {
		if (pair.second.kind == kResident)
			residents.push_back(pair.first);
	}
	const RoomKind kind = kWishes[_Random(sizeof(kWishes) / sizeof(kWishes[0]))];
	if (residents.empty() || room_type(kind).stars > fStars)
		return;
	for (const Wish& wish : fWishes) {
		if (wish.kind == kind)
			return;
	}
	const Wish wish = { residents[_Random(residents.size())], kind,
		CountReady(kind), Day() };
	fWishes.push_back(wish);
	_Tell(kNewsWish, -1, wish.person, kind);
}


void
World::_NewQuarter()
{
	int files = Demand(kArchive);
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		const RoomType& type = room_type(room.kind);
		if (room.kind == kOffice && room.state == kUsed) {
			room.earned = IncomeOf(room);
			_Pay(room.earned, &Balance::offices);
		} else if (is_home(room.kind) && room.rented && room.state == kUsed) {
			room.earned = IncomeOf(room);
			_Pay(room.earned, &Balance::homes);
		} else if (room.kind == kArchive && room.IsReady()
			&& IsReached(room)) {
			const int used = std::min(files, ServedBy(kArchive));
			files -= used;
			room.earned = used * 1500;
			_Pay(room.earned, &Balance::offices);
		} else
			room.earned = 0;
		if (!room.IsNew() && !room.IsClosedFind())
			_Pay(-type.upkeep, &Balance::upkeep);
	}
	for (const auto& pair : fLifts) {
		_Pay(-(int64_t)lift_type(pair.second.kind).upkeep
			* (int64_t)pair.second.cars.size(), &Balance::upkeep);
	}
	_Tell(kNewsQuarter, -1, -1, 0, fBalance.Total());
	_GrowHouseholds();
	_MorePets();
	// With a helipad someone important comes each season.
	if (fStars > 3 && fJudge < 0 && fJudgeDay < 0 && CountReady(kHelipad) > 0
		&& CountReady(kHotelSuite) > 0) {
		fJudgeDay = Day() + 1;
	}
	_KeepQuarter();
	fLast = fBalance;
	fBalance = Balance();
	if (fMoney < 0)
		_Tell(kNewsNoMoney);
}


// At the end of a day. It stays, but earns little.
void
World::_CountCustomers(Room& room)
{
	// Not the day on which it opened
	if (!needs_customers(room.kind) || room.fire > 0 || !room.IsReady()
		|| room.since >= Day() - 1) {
		return;
	}
	room.slow = room.today < kFewCustomers ? room.slow + 1 : 0;
	if (room.slow == kComplainsAfter)
		_Tell(kNewsFewCustomers, room.id);
}


void
World::_NewDay()
{
	// Of the day that ends
	const Energy energy = EnergyOf(_SeasonOf(Day() - 1), fWeather);
	_Pay(energy.sun + energy.wind - energy.gas - energy.power,
		&Balance::energy);
	int visitors = 0;
	int beds = 0;
	for (auto& pair : fPeople) {
		Person& person = pair.second;
		person.mood = 0.5f * person.mood + 0.5f * (1 - person.stress);
		person.stress = 0;
		person.errand = 0;
	}
	// They are glad with it.
	for (const auto& pair : fPets) {
		for (const int id : fRooms[pair.second.room].people) {
			Person& person = *FindPerson(id);
			person.mood = std::min(1.0f, person.mood + 0.05f);
		}
	}
	std::vector<int> leave;
	std::vector<int> spread;
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		if (is_venue(room.kind))
			visitors += room.today;
		_CountCustomers(room);
		for (int i = 4; i > 0; i--)
			room.past[i] = room.past[i - 1];
		room.past[0] = room.yesterday;
		room.yesterday = room.today;
		room.today = 0;
		room.mood = Quality(room, NULL, NULL);
		if (is_hotel(room.kind)) {
			beds += room.state == kUsed ? room_type(room.kind).people : 0;
			if (room.state == kDirty && Day() - room.since >= 3
				&& _Random() < 0.4f) {
				room.state = kVermin;
				_Tell(kNewsVermin, room.id);
			} else if (room.state == kVermin)
				spread.push_back(room.id);
		} else if ((is_home(room.kind) || room.kind == kOffice)
			&& room.state == kUsed && room.mood < kTooBad
			&& _Random() < 0.5f) {
			leave.push_back(room.id);
		}
	}
	for (const int id : spread) {
		const Room& room = fRooms[id];
		for (const int x : { room.x - 1, room.x + room.Cells() }) {
			Room* const near = RoomAt(room.floor, x);
			if (near != NULL && is_hotel(near->kind) && near->IsReady()
				&& near->state != kUsed
				&& near->state != kVermin && _Random() < 0.4f) {
				near->state = kVermin;
				_Tell(kNewsVermin, near->id);
			}
		}
	}
	for (const int id : leave)
		_MoveOut(fRooms[id]);
	int live = 0;
	for (const auto& pair : fPeople) {
		live += pair.second.kind == kResident || pair.second.kind == kChild
			|| pair.second.kind == kWorker;
	}
	fPopulation = live + beds + visitors / 8;
	fLastVisitors = visitors;
	fLastWait = MeanWait();
	fSoFar.visitors += visitors;
	fSoFar.byMetro += fByMetro.today;
	fSoFar.byCar += fByCar.today;
	fSoFar.mood += MeanMood();
	fDays++;
	if (fLastWait > 0) {
		fSoFar.wait += fLastWait;
		fWaitDays++;
	}
	// Before the lifts forget the day
	_CheckTasks(true);
	for (auto& pair : fLifts) {
		Lift& lift = pair.second;
		lift.lastCarried = lift.carried;
		lift.lastWaited = lift.waited;
		lift.carried = 0;
		lift.waited = 0;
	}
	_Maintain();
	for (Flow* const flow : { &fByMetro, &fByCar }) {
		const Flow day = *flow;
		*flow = Flow();
		flow->yesterday = day.today;
		flow->busiest = std::max_element(day.hours, day.hours + 24)
			- day.hours;
	}
	const float load = RecyclingLoad();
	const int trash = fStars < 4 || CountReady(kRecycling) == 0 ? 0
		: load > 1 ? 2 : load > 0.85f ? 1 : 0;
	if (fTrash >= 0 && trash > fTrash)
		_Tell(kNewsTrash, -1, -1, trash);
	fTrash = trash;

	const float rain = _Random();
	static const float kDry[] = { 0.75f, 0.88f, 0.65f, 0.7f };
	// Warm showers on the island, and hardly a cloud in the desert
	const float dry = fSite == kIslandSite ? 0.8f
		: fSite == kDesertSite ? 0.97f : kDry[TheSeason()];
	fWeather = rain < dry * 0.66f ? kClear : rain < dry ? kCloudy
		: TheSeason() == kWinter && fSite != kIslandSite
			&& fSite != kDesertSite ? kSnow : kRain;
	if (Day() % kQuarterDays == 0) {
		_NewQuarter();
		if (TheSeason() != _SeasonOf(Day() - 1))
			_Tell(kNewsSeason, -1, -1, TheSeason());
		if (Quarter() == 0 && fStars >= 2)
			_Tell(kNewsSanta);
	}
	_ChooseFeast();
	_CheckWishes();
	_CheckStories();
	if (fHasTasks)
		_NewTasks();
	if (fGame == kRelaxedGame)
		return;
	if (fStars >= 2 && fFires == 0 && _Random() < 0.025f) {
		std::vector<int> rooms;
		for (const auto& pair : fRooms) {
			const RoomKind kind = pair.second.kind;
			if (pair.second.IsReady() && kind != kStairs
				&& kind != kEscalator && kind != kTramStop && !is_station(kind) && kind != kStationHall
				&& kind != kParking && kind != kGarage && kind != kRamp
				&& kind != kCrown && kind != kLobbyArt && !is_find(kind)) {
				rooms.push_back(pair.first);
			}
		}
		if (!rooms.empty())
			StartFire(rooms[_Random(rooms.size())]);
	} else if (fStars >= 3 && fThreat == 0 && _Random() < 0.02f)
		StartThreat();
}


// #pragma mark - fire, and something dangerous


void
World::StartFire(int id)
{
	Room* const room = FindRoom(id);
	if (room == NULL || room->fire > 0 || !room->IsReady())
		return;
	room->fire = 10;
	fFires++;
	_SendHome(*room);
	if (fFires == 1) {
		fFightAt = CountReady(kSecurity) > 0
			? fTick + 200 / std::min(3, CountReady(kSecurity)) : 0;
	}
	_Tell(kNewsFire, id);
}


int64_t
World::BrigadeCost() const
{
	return 50000 + 20000 * fStars;
}


bool
World::CanCallBrigade() const
{
	return fFires > 0 && (fFightAt == 0 || fFightAt > fTick + kBrigadeTicks);
}


bool
World::CallBrigade()
{
	if (!CanCallBrigade() || !CanPay(BrigadeCost()))
		return false;
	_Pay(-BrigadeCost(), &Balance::other);
	fFightAt = fTick + kBrigadeTicks;
	return true;
}


void
World::_EndFire()
{
	fFightAt = 0;
	_Tell(kNewsFireOut);
}


void
World::_Burn()
{
	const bool fight = fFightAt > 0 && fTick >= fFightAt;
	std::vector<int> burned;
	std::vector<int> catches;
	int fires = 0;
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		if (room.fire == 0)
			continue;
		if (fight)
			room.fire = std::max(0, room.fire - 5);
		else if (room.fire < 1000)
			room.fire += 1;
		if (room.fire > 0)
			fires++;
		if (room.fire > 100 && room.fire % 40 == 0 && _Random() < 0.35f) {
			const int side = _Random(4);
			const Room* const near = RoomAt(room.floor
				+ (side == 0 ? 1 : side == 1 ? -1 : 0), side == 2
				? room.x - 1 : side == 3 ? room.x + room.Cells()
				: room.x + room.Cells() / 2);
			if (near != NULL && near->fire == 0 && near->IsReady()
				&& near->kind != kStairs
				&& near->kind != kLobbyArt && !is_find(near->kind)
				&& !is_station(near->kind)) {
				catches.push_back(near->id);
			}
		}
		if (room.fire > 260)
			burned.push_back(room.id);
	}
	fFires = fires;
	for (const int id : catches) {
		Room& room = fRooms[id];
		room.fire = 10;
		fFires++;
		_SendHome(room);
	}
	// When there is none left without those that burned down
	if (fFires == 0)
		_EndFire();
	for (const int id : burned) {
		const Room& room = fRooms[id];
		_Tell(kNewsBurned, -1, -1, 0, 0, room.kind, room.floor);
		fNews.back().name = room.ownName;
		_RemoveRoom(id);
	}
}


void
World::StartThreat()
{
	std::vector<int> rooms;
	for (const auto& pair : fRooms) {
		if (pair.second.IsReady() && !pair.second.IsClosedFind()
			&& (is_venue(pair.second.kind)
				|| pair.second.kind == kOffice)) {
			rooms.push_back(pair.first);
		}
	}
	if (rooms.empty())
		return;
	fThreat = 1200;
	fThreatRoom = rooms[_Random(rooms.size())];
	fThreatMoney = 100000 * fStars;
	fSearching = false;
	_Tell(kNewsThreat, -1, -1, 0, fThreatMoney);
}


bool
World::PayThreat()
{
	if (fThreat == 0 || !CanPay(fThreatMoney))
		return false;
	_Pay(-fThreatMoney, &Balance::other);
	fThreat = 0;
	return true;
}


void
World::SearchThreat()
{
	fSearching = true;
}


void
World::_ThreatTick()
{
	if (--fThreat > 0)
		return;
	const float chance = fSearching
		? 0.35f + 0.25f * std::min(2, CountReady(kSecurity)) : 0;
	if (CountReady(kSecurity) > 0 && _Random() < chance) {
		_Tell(kNewsThreatFound);
		return;
	}
	const Room* const room = FindRoom(fThreatRoom);
	if (room == NULL)
		return;
	// Everyone was out of the room in time.
	_Tell(kNewsThreatDone, -1, -1, 0, 0, room->kind, room->floor);
	fNews.back().name = room->ownName;
	_RemoveRoom(fThreatRoom);
}


float
World::TrainAt(int offset) const
{
	const int t = (fTick + offset) % 300;
	if (t < 70)
		return -(70 - t) * (70 - t) * 0.03f;
	if (t < 140)
		return 0;
	if (t < 210)
		return (t - 140) * (t - 140) * 0.03f;
	return 1000;
}


void
World::Tick()
{
	fTick++;
	if (fBreak.cells > 0)
		_BreakThrough();
	if (!fWorks.empty() || !fPlans.empty())
		_FinishRooms();
	if (fWaysOld)
		_MakeWays();
	if (fTick % kDayTicks == 0)
		_NewDay();
	for (auto& pair : fLifts)
		_MoveLift(pair.second);
	// _Move() may add nobody, and who goes is only taken out below.
	for (auto& pair : fPeople)
		_Move(pair.second);
	if (fTick % 10 == 0)
		_SendVisitors();
	if (fTick % 40 == 0)
		_LetRooms();
	if (CountReady(kHelipad) > 0)
		_Helicopter();
	if (fTick % 20 == 0)
		_CountWaits();
	if (fTick % 300 == 0) {
		_CheckStars();
		_CheckLifts();
		_CheckTasks(false);
		_SendKnown();
	}
	if (fFires > 0)
		_Burn();
	if (fThreat > 0)
		_ThreatTick();
	for (const int id : fGone)
		fPeople.erase(id);
	fGone.clear();
}


// #pragma mark - keeping it


namespace {


class Writer {
public:
	static const bool kReads = false;

	Writer(int version) : fVersion(version) {}

	int Version() const { return fVersion; }

	template<class T> void Number(T& value)
	{
		fOut << value << ' ';
	}
	void Text(std::string& text)
	{
		fOut << text.size() << ' ' << text << ' ';
	}
	bool Good() const { return true; }
	void Fail() {}
	std::string Data() const { return fOut.str(); }
	void Precise() { fOut.precision(9); }

private:
	int					fVersion;
	std::ostringstream	fOut;
};


class Reader {
public:
	static const bool kReads = true;

	Reader(const std::string& data, int version)
		: fVersion(version), fIn(data) {}

	int Version() const { return fVersion; }

	template<class T> void Number(T& value)
	{
		fIn >> value;
	}
	void Text(std::string& text)
	{
		size_t size = 0;
		fIn >> size;
		fIn.get();
		if (size > 200) {
			fIn.setstate(std::ios::failbit);
			return;
		}
		text.resize(size);
		if (size > 0)
			fIn.read(&text[0], size);
	}
	bool Good() const { return !fIn.fail(); }
	void Fail() { fIn.setstate(std::ios::failbit); }
	// All of it was read.
	bool IsAtEnd()
	{
		return Good() && (fIn >> std::ws).eof();
	}

private:
	int					fVersion;
	std::istringstream	fIn;
};


template<class Stream, class T>
void
enumeration(Stream& stream, T& value, int count)
{
	int number = value;
	stream.Number(number);
	// Perhaps from a newer version: better not opened than changed
	if (number < 0 || number >= count) {
		stream.Fail();
		return;
	}
	value = (T)number;
}


template<class Stream>
size_t
count(Stream& stream, size_t now, size_t most)
{
	stream.Number(now);
	if (now > most)
		stream.Fail();
	return stream.Good() ? now : 0;
}


template<class Stream>
void
numbers(Stream& stream, std::vector<int>& list, size_t most)
{
	list.resize(count(stream, list.size(), most));
	for (int& number : list)
		stream.Number(number);
}


template<class Stream>
void
flag(Stream& stream, bool& value)
{
	int number = value;
	stream.Number(number);
	value = number != 0;
}


template<class Stream>
void
stream_room(Stream& s, Room& room)
{
	s.Number(room.id);
	enumeration(s, room.kind, kRoomKinds);
	s.Number(room.floor);
	s.Number(room.x);
	s.Number(room.look);
	enumeration(s, room.state, 4);
	s.Number(room.since);
	s.Number(room.rent);
	s.Number(room.paid);
	s.Number(room.mood);
	s.Number(room.today);
	s.Number(room.yesterday);
	s.Number(room.earned);
	s.Number(room.fire);
	enumeration(s, room.household, kHouseholds);
	flag(s, room.grandFilm);
	if (s.Version() >= 2)
		s.Text(room.ownName);
	if (s.Version() >= 4) {
		flag(s, room.fine);
		flag(s, room.rented);
		s.Number(room.slow);
		for (int& day : room.past)
			s.Number(day);
	}
	if (s.Version() >= 5) {
		s.Number(room.rating);
		s.Number(room.rated);
		for (int& times : room.said)
			s.Number(times);
		room.reviews.resize(count(s, room.reviews.size(), 5));
		for (Review& review : room.reviews) {
			s.Number(review.name);
			s.Number(review.look);
			s.Number(review.stars);
			s.Number(review.reason);
			s.Number(review.day);
		}
	}
	if (s.Version() >= 7) {
		s.Number(room.ready);
		flag(s, room.rises);
	}
	if (s.Version() >= 8) {
		enumeration(s, room.work, kWorkKinds);
		s.Number(room.toLook);
		flag(s, room.toFine);
		s.Number(room.fresh);
	}
	numbers(s, room.people, 100);
	numbers(s, room.inside, 1000);
}


template<class Stream>
void
stream_person(Stream& s, Person& person)
{
	s.Number(person.id);
	enumeration(s, person.kind, kJudge + 1);
	s.Number(person.look);
	s.Number(person.name);
	s.Text(person.ownName);
	s.Number(person.room);
	enumeration(s, person.state, kRiding + 1);
	s.Number(person.until);
	s.Number(person.floor);
	s.Number(person.x);
	s.Number(person.toFloor);
	s.Number(person.toRoom);
	s.Number(person.place);
	s.Number(person.goalX);
	s.Number(person.stopX);
	s.Number(person.link);
	s.Number(person.exitFloor);
	s.Number(person.waitedSince);
	s.Number(person.stress);
	s.Number(person.mood);
	s.Number(person.errand);
	flag(s, person.staff);
	if (s.Version() >= 3)
		s.Number(person.car);
	if (s.Version() >= 5)
		s.Number(person.known);
}


template<class Stream>
void
stream_pet(Stream& s, Pet& pet)
{
	s.Number(pet.id);
	s.Number(pet.look);
	s.Number(pet.name);
	s.Text(pet.ownName);
	s.Number(pet.person);
	s.Number(pet.room);
	flag(s, pet.out);
}


template<class Stream>
void
stream_lift(Stream& s, Lift& lift)
{
	s.Number(lift.id);
	enumeration(s, lift.kind, kLiftKinds);
	s.Number(lift.x);
	s.Number(lift.bottom);
	s.Number(lift.top);
	if (lift.bottom < kLowestFloor || lift.top > kHighestFloor
		|| lift.top < lift.bottom) {
		s.Fail();
	}
	if (!s.Good())
		return;
	const int floors = lift.top - lift.bottom + 1;
	lift.stops.resize(floors);
	lift.up.resize(floors);
	lift.down.resize(floors);
	for (int i = 0; i < floors; i++) {
		bool stop = lift.stops[i];
		flag(s, stop);
		lift.stops[i] = stop;
		numbers(s, lift.up[i], 10000);
		numbers(s, lift.down[i], 10000);
	}
	lift.cars.resize(count(s, lift.cars.size(), 8));
	for (Car& car : lift.cars) {
		s.Number(car.at);
		s.Number(car.way);
		s.Number(car.doors);
		s.Number(car.goal);
		s.Number(car.home);
		numbers(s, car.riders, 100);
	}
	for (int i = 0; i < 2 * kDayParts; i++) {
		int cars = lift.plan[i / kDayParts][i % kDayParts];
		s.Number(cars);
		lift.plan[i / kDayParts][i % kDayParts]
			= std::max(0, std::min(8, cars));
	}
	s.Number(lift.carried);
	s.Number(lift.waited);
	// Not known in an older file: _MendRooms() says today.
	lift.served = Stream::kReads ? -1 : lift.served;
	if (s.Version() < 3)
		return;
	s.Number(lift.served);
	s.Number(lift.broken);
	for (int i = 0; i < 2 * kDayParts; i++) {
		int way = lift.first[i / kDayParts][i % kDayParts];
		s.Number(way);
		lift.first[i / kDayParts][i % kDayParts]
			= std::max(-1, std::min(1, way));
	}
	if (s.Version() >= 5) {
		s.Number(lift.lastCarried);
		s.Number(lift.lastWaited);
	}
}


template<class Stream>
void
stream_flow(Stream& s, Flow& flow)
{
	s.Number(flow.today);
	s.Number(flow.yesterday);
	s.Number(flow.busiest);
	for (int& hour : flow.hours)
		s.Number(hour);
}


template<class Stream, class Thing>
void
stream_map(Stream& s, std::map<int, Thing>& things,
	void (*one)(Stream&, Thing&))
{
	const size_t all = count(s, things.size(), 100000);
	if (Stream::kReads) {
		things.clear();
		for (size_t i = 0; i < all && s.Good(); i++) {
			Thing thing = Thing();
			one(s, thing);
			if (thing.id <= 0 || thing.id > kMostIds
				|| !things.insert(std::make_pair(thing.id, thing)).second) {
				s.Fail();
			}
		}
	} else {
		for (auto& pair : things)
			one(s, pair.second);
	}
}


template<class Stream>
void
stream_balance(Stream& s, World::Balance& balance)
{
	for (int64_t* const value : { &balance.homes, &balance.offices,
			&balance.hotels, &balance.food, &balance.shops, &balance.fun,
			&balance.building, &balance.upkeep, &balance.energy,
			&balance.other }) {
		s.Number(*value);
	}
}


template<class Stream>
void
stream_past(Stream& s, World::Past& past)
{
	stream_balance(s, past.money);
	s.Number(past.people);
	s.Number(past.visitors);
	s.Number(past.byMetro);
	s.Number(past.byCar);
	s.Number(past.mood);
	s.Number(past.wait);
}


}	// namespace


template<class Stream>
void
World::_Stream(Stream& s)
{
	s.Number(fSeed);
	s.Number(fTick);
	s.Number(fMoney);
	s.Number(fStars);
	s.Number(fPopulation);
	s.Number(fNextId);
	// The ground as rows of the same
	for (size_t i = 0; i < fGround.size() && s.Good();) {
		size_t row = 1;
		while (!Stream::kReads && i + row < fGround.size()
			&& fGround[i + row] == fGround[i]) {
			row++;
		}
		int ground = fGround[i];
		s.Number(ground);
		s.Number(row);
		if (Stream::kReads) {
			if (row == 0 || row > fGround.size() - i || ground < 0
				|| ground > kBridge + 1) {
				s.Fail();
				return;
			}
			std::fill(fGround.begin() + i, fGround.begin() + i + row, ground);
		}
		i += row;
	}
	stream_map(s, fRooms, stream_room<Stream>);
	stream_map(s, fLifts, stream_lift<Stream>);
	stream_map(s, fPeople, stream_person<Stream>);
	fWishes.resize(count(s, fWishes.size(), 10));
	for (Wish& wish : fWishes) {
		s.Number(wish.person);
		enumeration(s, wish.kind, kRoomKinds);
		s.Number(wish.count);
		s.Number(wish.day);
	}
	stream_balance(s, fBalance);
	stream_balance(s, fLast);
	enumeration(s, fWeather, kSnow + 1);
	s.Number(fFightAt);
	s.Number(fThreat);
	s.Number(fThreatRoom);
	s.Number(fThreatMoney);
	flag(s, fSearching);
	s.Number(fJudge);
	s.Number(fJudgeDay);
	flag(s, fJudged);
	if (s.Version() >= 3) {
		stream_flow(s, fByMetro);
		stream_flow(s, fByCar);
	}
	if (s.Version() < 5)
		return;
	enumeration(s, fSite, kSites);
	enumeration(s, fGame, kGameKinds);
	enumeration(s, fCharacter, kCharacters);
	enumeration(s, fFeast, kFeasts);
	s.Number(fPartyDay);
	s.Number(fGuide);
	fHistory.resize(count(s, fHistory.size(), kMostPast));
	for (Past& past : fHistory)
		stream_past(s, past);
	stream_past(s, fSoFar);
	s.Number(fDays);
	s.Number(fWaitDays);
	s.Number(fLastVisitors);
	s.Number(fLastWait);
	flag(s, fHasTasks);
	fTasks.resize(count(s, fTasks.size(), kTasks));
	for (Task& task : fTasks) {
		enumeration(s, task.kind, kTaskKinds);
		s.Number(task.goal);
		s.Number(task.now);
		flag(s, task.done);
	}
	s.Number(fSwapDay);
	s.Number(fFreeCars);
	for (Story& story : fStories) {
		s.Number(story.step);
		s.Number(story.since);
		s.Number(story.came);
	}
	if (s.Version() < 8)
		return;
	stream_map(s, fPets, stream_pet<Stream>);
	fFinds.resize(count(s, fFinds.size(), 4));
	for (Find& find : fFinds) {
		enumeration(s, find.kind, kRoomKinds);
		s.Number(find.depth);
		s.Number(find.left);
	}
	fPlans.resize(count(s, fPlans.size(), kRoomKinds));
	for (Plan& plan : fPlans) {
		enumeration(s, plan.kind, kRoomKinds);
		enumeration(s, plan.work, kWorkKinds);
		s.Number(plan.look);
		s.Number(plan.price);
		numbers(s, plan.busy, kFloors * kCells);
		numbers(s, plan.rest, kFloors * kCells);
		s.Number(plan.done);
	}
}


// The first word of a file. Version 2, of TowerUp 1.1, has the names of rooms.
// Version 3, of 1.2, has where cars stand, the state of lifts and who comes
// by metro and by car. Version 4, of 1.3, has the class of rooms, homes that
// are let and the customers of a week. Version 5, of 1.4, has the place and the
// kind of game, tasks, stories, reviews and the figures of each season.
// Version 6, of 1.5, has the same fields: it says that there may be rooms,
// places and tasks in it that 1.4 does not know. Version 7, of 1.7, has rooms
// that are still being built. Version 8, of 1.8, has what the builders do in a
// room, plans for all rooms of a kind, pets, and what is still under the
// ground.
static const char* const kMagics[] = { "TowerUp1 ", "TowerUp2 ",
	"TowerUp3 ", "TowerUp4 ", "TowerUp5 ", "TowerUp6 ",
	"TowerUp7 ", "TowerUp8 " };
static const int kVersion = sizeof(kMagics) / sizeof(kMagics[0]);


const char*
World::Magic(int version)
{
	return version < 1 || version > kVersion ? NULL : kMagics[version - 1];
}


std::string
World::Save() const
{
	return _Save(kVersion);
}


std::string
World::_Save(int version) const
{
	World copy(*this);
	// Who goes is only taken out at the end of a tick, and there is none while
	// the game is paused.
	for (const int id : copy.fGone)
		copy.fPeople.erase(id);
	copy.fGone.clear();
	Writer writer(version);
	writer.Precise();
	copy._Stream(writer);
	return kMagics[version - 1] + writer.Data() + "end";
}


bool
World::Load(const std::string& data, bool* _mended)
{
	int version = kVersion;
	while (version > 0
		&& data.compare(0, strlen(kMagics[0]), kMagics[version - 1]) != 0) {
		version--;
	}
	const size_t start = strlen(kMagics[0]);
	if (version == 0 || data.size() < start + 3
		|| data.compare(data.size() - 3, 3, "end") != 0) {
		return false;
	}
	World world(1);
	Reader reader(data.substr(start, data.size() - start - 3), version);
	world._Stream(reader);
	if (!reader.IsAtEnd() || !world._IsSound())
		return false;
	// There may be something under an older tower too.
	if (version < 8)
		world._HideFinds();
	world._Mend();
	if (_mended != NULL)
		*_mended = world._Save(version) != data;
	const int changes = fChanges;
	*this = world;
	fWaysOld = true;
	fChanges = changes + 1;
	return true;
}


// Everything is somewhere where it can be.
bool
World::_IsSound() const
{
	if (fTick < 0 || fTick > kMostTicks || fStars < 1 || fStars > 6
		|| fNextId < 1 || fNextId > kMostIds
		|| llabs(fMoney) > (int64_t)1000000000000000) {
		return false;
	}
	std::vector<bool> taken(fRoomAt.size(), false);
	const auto take = [this, &taken](int floor, int x, int cells) {
		for (int i = x; i < x + cells; i++) {
			if (taken[_Index(floor, i)])
				return false;
			taken[_Index(floor, i)] = true;
		}
		return true;
	};
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if (room.floor < kLowestFloor
			|| room.floor > kHighestFloor + 1 - room.Floors() || room.x < 0
			|| room.x > kCells - room.Cells() || room.look < 0
			|| (room.fine && !can_be_fine(room.kind))
			|| (room.rented && !is_home(room.kind))
			|| room.look >= looks_of(room.kind, room.fine)) {
			return false;
		}
		for (int i = 0; i < room.Floors(); i++) {
			if (!take(room.floor + i, room.x, room.Cells()))
				return false;
		}
	}
	for (const auto& pair : fLifts) {
		const Lift& lift = pair.second;
		const int cells = lift_type(lift.kind).cells;
		if (lift.cars.empty() || lift.x < 0 || lift.x > kCells - cells
			|| fRooms.count(lift.id) > 0) {
			return false;
		}
		for (int f = lift.bottom; f <= lift.top; f++) {
			if (!take(f, lift.x, cells))
				return false;
		}
		for (const Car& car : lift.cars) {
			if (!(car.at >= lift.bottom && car.at <= lift.top)
				|| car.way < -1 || car.way > 1) {
				return false;
			}
		}
	}
	for (const auto& pair : fPeople) {
		const Person& person = pair.second;
		if (person.look < 0 || person.look >= kLooks
			|| !(person.x > -100 && person.x < kCells + 100)
			|| !(person.floor >= kLowestFloor
				&& person.floor <= kHighestFloor)) {
			return false;
		}
	}
	return true;
}


namespace {


template<class T>
void
keep_between(T& value, T least, T most)
{
	// Also for what is no number
	value = value >= least ? std::min(value, most) : least;
}


void
send_outside(Person& person, int tick)
{
	person.state = kOutside;
	person.toRoom = -1;
	person.link = -1;
	person.place = -1;
	person.car = 0;
	person.until = tick + 40;
}


}	// namespace


// The rest of what was read, so that everything points at something that is
// there and everyone is in one place. What the game wrote itself stays as it
// is; only versions before 1.0.2 could keep someone whose room was gone.
void
World::_Mend()
{
	if (fSeed == 0)
		fSeed = 1;
	keep_between(fPopulation, 0, 1000000);
	int last = 0;
	if (!fRooms.empty())
		last = std::max(last, fRooms.rbegin()->first);
	if (!fLifts.empty())
		last = std::max(last, fLifts.rbegin()->first);
	if (!fPeople.empty())
		last = std::max(last, fPeople.rbegin()->first);
	if (!fPets.empty())
		last = std::max(last, fPets.rbegin()->first);
	fNextId = std::max(fNextId, last + 1);
	_MendRooms();
	_MendPeople();
	_MendPlay();
	_MendMore();

	keep_between(fFightAt, 0, fFires == 0 ? 0 : fTick + 1000);
	keep_between(fThreat, 0, 1200);
	keep_between(fThreatMoney, (int64_t)0, (int64_t)1000000);
	keep_between(fJudgeDay, -1, Day() + 3);
	for (Wish& wish : fWishes) {
		keep_between(wish.day, 0, Day());
		keep_between(wish.count, 0, kFloors * kCells);
	}
	const Person* const judge = FindPerson(fJudge);
	const Room* const suite = judge == NULL ? NULL : FindRoom(judge->room);
	if (fJudge >= 0 && (judge == NULL || judge->kind != kJudge
			|| suite == NULL || std::find(suite->people.begin(),
				suite->people.end(), fJudge) == suite->people.end())) {
		fJudge = -1;
		fJudgeDay = Day() + 3;
	}
}


void
World::_MendRooms()
{
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		_Mark(room, room.id);
		fCounts[room.kind]++;
		// A roof room that TowerUp 1.4 moved straight up has no floor.
		for (int f = room.floor; f < room.floor + room.Floors()
				&& room.kind != kTramStop; f++) {
			for (int i = room.x; i < room.x + room.Cells(); i++) {
				uint8_t& ground = fGround[_Index(f, i)];
				if (ground == 0)
					ground = (f == 0 ? kLobby : kFloor) + 1;
			}
		}
		keep_between(room.rent, 0, 3);
		keep_between(room.fire, 0, 1000);
		fFires += room.fire > 0;
		// Nobody is in a room that is not ready.
		if (room.work == kNewWork) {
			keep_between(room.ready, 0, room.fire > 0 || !room.people.empty()
				|| !room.inside.empty() || room.state > kUsed
				|| (is_hotel(room.kind) && room.state == kUsed)
				|| BuildTicks(room.kind) == 0
					? 0 : fTick + BuildTicks(room.kind));
		} else {
			const bool fits = room.work == kOpeningWork
				? room.IsClosedFind() && room.toLook == 1 && !room.toFine
				: CanRemodel(room.kind) && room.toLook >= 0
					&& (!room.toFine || can_be_fine(room.kind))
					&& room.toLook < looks_of(room.kind, room.toFine);
			keep_between(room.ready, 0, !fits || room.fire > 0
				|| !room.inside.empty() ? 0
					: fTick + WorkTicks(room.kind, room.work));
		}
		if (room.IsReady())
			room.work = kNewWork;
		keep_between(room.fresh, 0, Day() + kQuarterDays);
		room.rises = room.rises && !room.IsReady();
		if (!room.IsReady())
			fWorks.insert(room.id);
		keep_between(room.since, 0, Day() + 1);
		keep_between(room.mood, 0.0f, 1.0f);
		keep_between(room.today, 0, 1000000);
		keep_between(room.yesterday, 0, 1000000);
		keep_between(room.slow, 0, 1000000000);
		for (int& day : room.past)
			keep_between(day, 0, 1000000);
		keep_between(room.rated, 0, 1000000000);
		if (room.rated == 0)
			room.rating = 0;
		else
			keep_between(room.rating, 1.0f, 5.0f);
		for (int& times : room.said)
			keep_between(times, 0, 1000);
		for (Review& review : room.reviews) {
			review.name &= 0x7fffffff;
			keep_between(review.look, 0, (int)kLooks - 1);
			keep_between(review.stars, 1, 5);
			keep_between(review.reason, 0, (int)kReviewReasons - 1);
			keep_between(review.day, 0, Day());
		}
	}
	for (Flow* const flow : { &fByMetro, &fByCar }) {
		keep_between(flow->today, 0, 1000000);
		keep_between(flow->yesterday, 0, 1000000);
		keep_between(flow->busiest, 0, 23);
		for (int& hour : flow->hours)
			keep_between(hour, 0, 1000000);
	}
	bool broken = false;
	for (auto& pair : fLifts) {
		Lift& lift = pair.second;
		for (int f = lift.bottom; f <= lift.top; f++) {
			for (int i = 0; i < lift_type(lift.kind).cells; i++)
				fRoomAt[_Index(f, lift.x + i)] = -lift.id;
		}
		for (Car& car : lift.cars) {
			keep_between(car.doors, 0, kDoorTicks);
			keep_between(car.home, lift.bottom, lift.top);
			if (car.goal < lift.bottom || car.goal > lift.top)
				car.goal = kNoFloor;
		}
		lift.served = lift.served < 0 ? Day() : std::min(lift.served, Day());
		// One at most
		keep_between(lift.broken, 0, broken ? 0 : fTick + kRepairTicks);
		broken = broken || lift.broken > 0;
		keep_between(lift.carried, 0, 100000000);
		keep_between(lift.waited, 0.0f, 1e12f);
		keep_between(lift.lastCarried, 0, 100000000);
		keep_between(lift.lastWaited, 0.0f, 1e12f);
	}
}


void
World::_MendPlay()
{
	keep_between(fPartyDay, -1, Day() + 1);
	keep_between(fGuide, 0, kGuideSteps);
	const auto mend = [](Past& past, float days) {
		for (int64_t* const value : { &past.money.homes, &past.money.offices,
				&past.money.hotels, &past.money.food, &past.money.shops,
				&past.money.fun, &past.money.building, &past.money.upkeep,
				&past.money.energy, &past.money.other }) {
			keep_between(*value, -(int64_t)1000000000000,
				(int64_t)1000000000000);
		}
		keep_between(past.people, 0, 1000000);
		keep_between(past.visitors, 0, 100000000);
		keep_between(past.byMetro, 0, 100000000);
		keep_between(past.byCar, 0, 100000000);
		keep_between(past.mood, 0.0f, days);
		keep_between(past.wait, 0.0f, 1e9f);
	};
	for (Past& past : fHistory)
		mend(past, 1);
	keep_between(fDays, 0, kQuarterDays);
	keep_between(fWaitDays, 0, fDays);
	mend(fSoFar, fDays);
	keep_between(fLastVisitors, 0, 100000000);
	keep_between(fLastWait, 0.0f, 1e9f);
	for (Task& task : fTasks) {
		keep_between(task.goal, 1, 1000000);
		keep_between(task.now, 0, 1000000);
	}
	keep_between(fSwapDay, -1, Day());
	keep_between(fFreeCars, 0, 100);
	for (Story& story : fStories) {
		keep_between(story.step, -1, 3);
		keep_between(story.since, 0, Day());
		keep_between(story.came, -1, Day());
	}
	// Each of them is one person.
	std::set<int> known;
	for (auto& pair : fPeople) {
		int& who = pair.second.known;
		if (who < 0 || who > kKnownGuests || (who > 0
				&& !known.insert(who).second)) {
			who = 0;
		}
	}
}


void
World::_MendPeople()
{
	const auto keep_only = [](std::vector<int>& list, auto test) {
		list.erase(std::remove_if(list.begin(), list.end(),
			[&test](int id) { return !test(id); }), list.end());
	};

	// Whose room is it?
	std::set<int> listed;
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		keep_only(room.people, [&](int id) {
			const Person* const person = FindPerson(id);
			return person != NULL && person->room == room.id
				&& listed.insert(id).second;
		});
		if (is_hotel(room.kind) && room.state == kUsed && room.people.empty())
			room.state = kDirty;
	}
	for (auto at = fPeople.begin(); at != fPeople.end();) {
		Person& person = at->second;
		const bool passes = person.kind == kVisitor || person.kind == kGuest
			|| person.kind == kJudge;
		if (!passes && listed.count(person.id) == 0) {
			at = fPeople.erase(at);
			continue;
		}
		if (FindRoom(person.room) == NULL)
			person.room = -1;
		++at;
	}

	// Who is in a room, a queue or a car?
	std::set<int> placed;
	for (auto& pair : fRooms) {
		Room& room = pair.second;
		keep_only(room.inside, [&](int id) {
			const Person* const person = FindPerson(id);
			return person != NULL && person->state == kInside
				&& person->toRoom == room.id && placed.insert(id).second;
		});
	}
	for (auto& pair : fLifts) {
		Lift& lift = pair.second;
		const auto goes = [&](int id, PersonState state) {
			const Person* const person = FindPerson(id);
			return person != NULL && person->state == state
				&& person->link == lift.id
				&& person->exitFloor >= lift.bottom
				&& person->exitFloor <= lift.top && placed.count(id) == 0;
		};
		for (int f = lift.bottom; f <= lift.top; f++) {
			for (const bool up : { true, false }) {
				keep_only((up ? lift.up : lift.down)[f - lift.bottom],
					[&](int id) {
						return goes(id, kWaiting)
							&& (int)FindPerson(id)->floor == f
							&& (up ? FindPerson(id)->exitFloor > f
								: FindPerson(id)->exitFloor < f)
							&& placed.insert(id).second;
					});
			}
		}
		for (Car& car : lift.cars) {
			int riders = 0;
			keep_only(car.riders, [&](int id) {
				return goes(id, kRiding)
					&& riders++ < lift_type(lift.kind).room
					&& placed.insert(id).second;
			});
		}
	}

	std::set<int> spaces;
	for (auto& pair : fPeople) {
		Person& person = pair.second;
		person.name &= 0x7fffffff;
		const Room* const space = FindRoom(person.car);
		if (space == NULL || (space->kind != kParking
				&& space->kind != kGarage) || person.state == kOutside
			|| !spaces.insert(person.car).second) {
			person.car = 0;
		}
		keep_between(person.until, 0, fTick + 2 * kDayTicks);
		keep_between(person.waitedSince, 0, fTick);
		keep_between(person.stress, 0.0f, 1.0f);
		keep_between(person.mood, 0.0f, 1.0f);
		keep_between(person.toFloor, (int)kLowestFloor, (int)kHighestFloor);
		keep_between(person.exitFloor, (int)kLowestFloor, (int)kHighestFloor);
		keep_between(person.goalX, -100.0f, kCells + 100.0f);
		keep_between(person.stopX, -100.0f, kCells + 100.0f);
		const Room* const room = FindRoom(person.toRoom);
		if (room == NULL)
			person.toRoom = -1;
		const int places = room == NULL ? 0
			: places_of(*room).size();
		if (person.place < 0 || (person.state == kInside
				&& person.place >= places)) {
			person.place = -1;
		}
		person.legs = most_legs(person);

		bool lost = false;
		if (person.state == kInside || person.state == kWaiting
			|| person.state == kRiding) {
			lost = placed.count(person.id) == 0;
		} else if (person.state == kClimbing || person.state == kWalking) {
			const Room* const stairs = FindRoom(person.link);
			if (stairs != NULL) {
				const int lower = stairs->floor - is_roof(stairs->kind);
				lost = (stairs->kind != kStairs && stairs->kind != kEscalator
						&& (!is_roof(stairs->kind) || makes_power(stairs->kind)))
					|| (person.exitFloor != lower
						&& person.exitFloor != lower + 1)
					|| !(person.floor >= lower && person.floor <= lower + 1);
			} else
				lost = person.state == kClimbing;
		}
		if (lost)
			send_outside(person, fTick);
	}
}
