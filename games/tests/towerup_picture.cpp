/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Makes pictures of TowerUp without R5, and says how long that takes:
 *   towerup_picture <folder with .raw pictures> <out.ppm> <minute> <zoom>
 *       <x> <floor> [width height [what]]
 * With -DWITH_VULKAN it also draws with Vulkan, says how far that is from
 * the same picture, and writes it beside the first.
 */


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <chrono>
#include <set>

#include "../towerup/DemoTower.h"
#include "../towerup/Photo.h"
#include "../towerup/Scene.h"
#ifdef WITH_VULKAN
#	include "../towerup/VulkanPainter.h"
#endif


// width, height, then the pixels, all in 32 bits; see tests/run.sh
class RawReader : public PictureReader {
public:
	RawReader(const std::string& folder) : fFolder(folder) {}

	virtual PictureRef Read(const std::string& path, bool cut, int scale,
		int finest)
	{
		FILE* const file = fopen((fFolder + "/" + path + ".raw").c_str(),
			"rb");
		if (file == NULL)
			return PictureRef();
		uint32_t size[2] = { 0, 0 };
		std::vector<uint32_t> pixels;
		bool good = fread(size, 4, 2, file) == 2 && size[0] < 10000
			&& size[1] < 10000;
		if (good) {
			pixels.resize(size[0] * size[1]);
			good = fread(&pixels[0], 4, pixels.size(), file)
				== pixels.size();
		}
		fclose(file);
		return good ? make_picture(&pixels[0], size[0], size[1], size[0] * 4,
			cut, scale, finest) : PictureRef();
	}

private:
	std::string		fFolder;
};


#define NEED(what) need(what, __LINE__)


static void
need(bool good, int line)
{
	if (!good) {
		printf("towerup_picture: line %d\n", line);
		exit(1);
	}
}


// Two towers with a bit of everything
static void
build(World& world)
{
	world.SetMoney(90000000);
	world.SetStars(5);
	NEED(world.BuildGround(kLobby, 0, 60, 74) == kBuilt);
	NEED(world.BuildGround(kLobby, 0, 150, 30) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 17, 92) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 17, 95) == kBuilt);
	NEED(world.BuildLift(kExpressLift, -5, 15, 98) == kBuilt);
	NEED(world.BuildLift(kServiceLift, -2, 17, 102) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 9, 163) == kBuilt);
	for (const int x : { 92, 95, 98, 163 }) {
		for (int i = 0; i < 3; i++)
			NEED(world.AddCar(world.LiftAt(0, x)->id) == kBuilt);
	}
	for (int floor = 1; floor <= 15; floor++)
		NEED(world.BuildGround(kFloor, floor, 62, 72) == kBuilt);
	for (int floor = 16; floor <= 17; floor++)
		NEED(world.BuildGround(kFloor, floor, 70, 56) == kBuilt);
	NEED(world.BuildGround(kLobby, 15, 62, 72) == kBuilt);
	for (int floor = 1; floor <= 9; floor++)
		NEED(world.BuildGround(kFloor, floor, 150, 30) == kBuilt);
	NEED(world.Build(kEscalator, 0, 72) == kBuilt);
	NEED(world.Build(kStairs, 0, 110) == kBuilt);
	NEED(world.Build(kStairs, 1, 64) == kBuilt);
	NEED(world.Build(kCoffeeBar, 1, 82) == kBuilt);
	NEED(world.Build(kRestaurant, 1, 115) == kBuilt);
	NEED(world.Build(kShop, 2, 72) == kBuilt);
	NEED(world.Build(kShop, 2, 80) == kBuilt);
	NEED(world.Build(kFastFood, 2, 105) == kBuilt);
	NEED(world.Build(kShop, 2, 120) == kBuilt);
	NEED(world.Build(kCinema, 3, 106) == kBuilt);
	const RoomKind kinds[] = { kOffice, kHomeSmall, kHomeMedium,
		kHotelDouble, kHotelSingle, kHomeLarge, kHotelSuite, kOffice };
	for (int floor = 3; floor <= 17; floor++) {
		if (floor == 15)
			continue;
		const RoomKind kind = kinds[floor % 8];
		const int cells = room_type(kind).cells;
		const int from = floor > 15 ? 70 : 62;
		for (int x = from; x + cells <= 92; x += cells)
			NEED(world.Build(kind, floor, x) == kBuilt);
		const int to = floor > 15 ? 126 : 134;
		for (int x = floor < 5 ? 124 : 105; x + cells <= to; x += cells)
			NEED(world.Build(kind, floor, x) == kBuilt);
	}
	NEED(world.Build(kRoofGarden, 18, 72) == kBuilt);
	NEED(world.Build(kRoofGarden, 18, 114) == kBuilt);
	for (int floor = 1; floor <= 9; floor++) {
		const RoomKind kind = floor % 2 ? kOffice : kHomeSmall;
		const int cells = room_type(kind).cells;
		for (int x = 150; x + cells <= 163; x += cells)
			NEED(world.Build(kind, floor, x) == kBuilt);
		for (int x = 166; x + cells <= 180; x += cells)
			NEED(world.Build(kind, floor, x) == kBuilt);
	}
	NEED(world.BuildGround(kBridge, 8, 134, 16) == kBuilt);
	NEED(world.BuildGround(kFloor, -1, 60, 74) == kBuilt);
	NEED(world.BuildGround(kFloor, -2, 60, 74) == kBuilt);
	NEED(world.Build(kHousekeeping, -1, 105) == kBuilt);
	NEED(world.Build(kHousekeeping, -1, 113) == kBuilt);
	NEED(world.Build(kSecurity, -1, 121) == kBuilt);
	NEED(world.Build(kMedical, -1, 80) == kBuilt);
	NEED(world.Build(kRamp, -1, 60) == kBuilt);
	for (int x = 69; x < 78; x += 3)
		NEED(world.Build(kParking, -1, x) == kBuilt);
	NEED(world.Build(kRecycling, -3, 106) == kBuilt);
	NEED(world.Build(kPartyHall, -3, 74) == kBuilt);
	world.BuildGround(kFloor, -3, 60, 74);
	NEED(world.Build(kMetro, -5, 66) == (world.TheSite() == kMountainSite
			|| world.TheSite() == kIslandSite ? kNotHere : kBuilt));
	for (int floor = -4; floor >= -5; floor--)
		NEED(world.BuildGround(kFloor, floor, 96, 2) == kBuilt);
	NEED(world.Build(kPub, 2, 134 - 12) == kInTheWay);
	NEED(world.Build(kSolar, 10, 150) == kBuilt);
	NEED(world.Build(kTramStop, 0, 30) == kBuilt);
}


// A thin one, with pubs below and a helipad on it
static void
build_high(World& world)
{
	world.SetMoney(900000000);
	NEED(world.BuildGround(kLobby, 0, 186, 30) == kBuilt);
	for (int floor = 1; floor <= 104; floor++) {
		NEED(world.BuildGround(floor % 15 == 0 ? kLobby : kFloor, floor,
			194, 14) == kBuilt);
		if (floor % 15 == 0)
			continue;
		NEED(world.Build(floor < 7 ? kPub : floor % 2 ? kHomeLarge
			: kCoffeeBar, floor, 194) == kBuilt);
	}
	NEED(world.Build(kHelipad, 105, 195) == kBuilt);
}


// All there is below the street
static void
build_basement(World& world)
{
	world.SetMoney(900000000);
	world.SetStars(5);
	NEED(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	for (int floor = 1; floor <= 4; floor++) {
		NEED(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
		NEED(world.Build(kRamp, floor, 60) == kBuilt);
		for (int x = 69; x < 90; x += 3)
			NEED(world.Build(kGarage, floor, x) == kBuilt);
		for (int x = 96; x < 144; x += 8)
			NEED(world.Build(kOffice, floor, x) == kBuilt);
	}
	for (int floor = -1; floor >= -8; floor--)
		NEED(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	NEED(world.BuildLift(kNormalLift, -8, 4, 92) == kBuilt);
	NEED(world.BuildLift(kNormalLift, -8, 4, 146) == kBuilt);
	NEED(world.Build(kArchive, -1, 60) == kBuilt);
	NEED(world.Build(kWineCellar, -1, 70) == kBuilt);
	NEED(world.Build(kStorage, -1, 80) == kBuilt);
	NEED(world.Build(kMachines, -1, 96) == kBuilt);
	NEED(world.Build(kSpa, -1, 108) == kBuilt);
	NEED(world.Build(kSpa, -1, 122) == kBuilt);
	NEED(world.Build(kMuseum, -3, 96) == kBuilt);
	NEED(world.Build(kAquarium, -3, 114) == kBuilt);
	NEED(world.Build(kMuseum, -3, 60) == kBuilt);
	NEED(world.Build(kMetro, -6, 62) == kBuilt);
	NEED(world.Build(kStationHall, -4, 62) == kBuilt);
	for (int x = 95; x + 8 <= 127; x += 8)
		NEED(world.Build(kPassage, -4, x) == kBuilt);
	NEED(world.Build(kShop, -4, 127) == kBuilt);
	NEED(world.Build(kShop, -4, 135) == kBuilt);
	NEED(world.ExtendStation(false) == kBuilt);
	NEED(world.ExtendStation(true) == kBuilt);
}


// What came with version 1.3: places to go out, the luxury class and art.
// In the evening the theater, the disco and the observatory are open.
static void
build_rooms(World& world)
{
	world.SetMoney(900000000);
	world.SetStars(5);
	NEED(world.BuildGround(kLobby, 0, 60, 90) == kBuilt);
	for (int floor = 1; floor <= 9; floor++)
		NEED(world.BuildGround(kFloor, floor, 60, 90) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 9, 84) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 9, 87) == kBuilt);
	NEED(world.BuildLift(kNormalLift, 0, 9, 122) == kBuilt);
	for (const int x : { 84, 87, 122 }) {
		for (int i = 0; i < 4; i++)
			NEED(world.AddCar(world.LiftAt(0, x)->id) == kBuilt);
	}
	for (int look = 0; look < 4; look++) {
		NEED(world.Build(kLobbyArt, 0, 62 + (look > 1 ? 14 : 0) + look * 12,
			false, NULL, look) == kBuilt);
	}
	const struct {
		RoomKind	kind;
		int			floor;
		int			x;
	} kRooms[] = {
		{ kTheater, 1, 60 }, { kDisco, 1, 91 }, { kPub, 1, 106 },
		{ kLibrary, 2, 91 }, { kRestaurant, 2, 106 }, { kTheater, 3, 60 },
		{ kArtGallery, 3, 91 }, { kMedical, 3, 106 }, { kConference, 4, 91 },
		{ kSharedOffice, 5, 60 }, { kShop, 5, 91 }, { kShop, 5, 100 },
		{ kObservatory, 10, 62 }, { kPanoramaBar, 10, 98 },
		{ kTurbine, 10, 126 }, { kTurbine, 10, 134 }
	};
	for (const auto& room : kRooms)
		NEED(world.Build(room.kind, room.floor, room.x) == kBuilt);
	NEED(world.ShowPlay(world.RoomAt(3, 60)->id, true));
	const RoomKind kinds[] = { kHomeSmall, kHomeMedium, kHomeLarge,
		kHotelSuite, kHotelDouble, kHotelSingle, kOffice };
	for (int floor = 5; floor <= 9; floor++) {
		int next = floor;
		for (int x = floor == 5 ? 126 : 60; x < 140; ) {
			const RoomKind kind = kinds[next++ % 7];
			if (world.Build(kind, floor, x) != kBuilt) {
				x++;
				continue;
			}
			if (floor > 6 && can_be_fine(kind))
				NEED(world.Remodel(world.RoomAt(floor, x)->id, kLuxuryWork,
					floor % 2, false));
			x += room_type(kind).cells;
		}
	}
}


// All that can be found, once as it was and once for visitors
static void
build_finds(World& world)
{
	world.SetMoney(500000000);
	world.SetStars(5);
	NEED(world.BuildGround(kLobby, 0, 60, 60) == kBuilt);
	world.SetFind(kVault, kLowestFloor, 1000);
	int floor = -1;
	for (const RoomKind kind : { kVault, kBath, kOldStation, kCave }) {
		const int lowest = floor - room_type(kind).floors + 1;
		for (int f = floor; f >= lowest; f--)
			NEED(world.BuildGround(kFloor, f, 60, 60) == kBuilt);
		// One at the right and one at the left
		for (int i = 0; i < 2; i++) {
			NEED(world.Remove(lowest, 60));
			world.SetFind(kind, -1, 1);
			NEED(world.BuildGround(kFloor, lowest, 60, 1) == kBuilt);
			world.Tick();
			NEED(world.Count(kind) == i + 1);
			world.SetFind(kVault, kLowestFloor, 1000);
		}
		floor = lowest - 1;
	}
	NEED(world.BuildLift(kNormalLift, -7, 0, 84) == kBuilt);
	// The second one of each kind
	std::set<int> seen;
	std::vector<int> open;
	for (const auto& pair : world.Rooms()) {
		if (is_find(pair.second.kind)
			&& !seen.insert(pair.second.kind).second) {
			open.push_back(pair.first);
		}
	}
	for (const int id : open)
		world.OpenFind(id);
}


static void
write_picture(const char* name, const std::vector<uint32_t>& pixels,
	int width, int height)
{
	FILE* const file = fopen(name, "wb");
	NEED(file != NULL);
	fprintf(file, "P6 %d %d 255\n", width, height);
	for (const uint32_t color : pixels) {
		const uint8_t bytes[] = { (uint8_t)(color >> 16),
			(uint8_t)(color >> 8), (uint8_t)color };
		fwrite(bytes, 1, 3, file);
	}
	fclose(file);
}


int
main(int argc, char** argv)
{
	if (argc < 7) {
		printf("usage: %s folder out.ppm minute zoom x floor"
			" [width height [fire|mood|build|summer|autumn|winter|high|title"
			"|basement|wait|stopped|rooms|move|photo|coast|coast-winter"
			"|mountains|mountains-winter|market|party|dinner|lights"
			"|celebration|rainbow|star|ghost|guide|keys"
			"|city-card|coast-card|mountains-card|island-card\n"
			"|desert-card|works<ticks>|remodel<ticks>|finds|pets]]\n", argv[0]);
		return 1;
	}
	Canvas canvas;
	Shelf shelf(new RawReader(argv[1]));
	typedef std::chrono::steady_clock Clock;
	Clock::time_point start = Clock::now();
	const auto passed = [&start]() {
		const float time = std::chrono::duration<float, std::milli>(
			Clock::now() - start).count();
		start = Clock::now();
		return time;
	};
	if (!shelf.ReadSmall(canvas))
		printf("missing: %s\n", shelf.Missing().c_str());
	printf("small pictures: %.0f ms\n", passed());

	const std::string what(argc > 9 ? argv[9] : "");
	World made(21, what.compare(0, 5, "coast") == 0 ? kCoastSite
		: what.compare(0, 9, "mountains") == 0 ? kMountainSite
		: what.compare(0, 6, "island") == 0 ? kIslandSite
		: what.compare(0, 6, "desert") == 0 ? kDesertSite : kCitySite);
	const bool below = what == "basement" || what == "wait"
		|| what == "stopped";
	const bool rooms = what == "rooms" || what == "move" || what == "photo";
	if (below)
		build_basement(made);
	else if (rooms)
		build_rooms(made);
	else if (what == "finds")
		build_finds(made);
	else if (what != "title")
		build(made);
	World* const demo = what == "title" ? make_demo_tower() : NULL;
	World& world = demo != NULL ? *demo : made;
	const int minute = atoi(argv[3]);
	const View view = { (float)atof(argv[4]), (float)atof(argv[5]),
		(float)atof(argv[6]) };
	const int width = argc > 8 ? atoi(argv[7]) : 1280;
	const int height = argc > 8 ? atoi(argv[8]) : 800;
	Scene scene(shelf);
	scene.SetTitle(what == "title" ? 1 : 0);
	RawReader signs(argv[1]);
	scene.SetSigns(signs.Read("small/sign-warning", true, 0, 0),
		signs.Read("small/sign-idea", true, 0, 0));
	if (what == "high")
		build_high(world);
	const int day = what == "summer" ? 4 : what == "autumn" ? 7
		: what == "winter" || what == "coast-winter"
			|| what == "mountains-winter" || what == "lights" ? 10
		: what == "market" ? 13 : what == "dinner" ? 7 : 4;
	while (demo == NULL && (world.Day() < day || world.Minute() < minute))
		world.Tick();
	// For the cards of a new tower
	while (what.size() > 5 && what.compare(what.size() - 5, 5, "-card") == 0
		&& (world.TheWeather() != kClear || world.TheSeason() != kSummer
			|| world.Minute() < minute || world.Minute() > minute + 5)) {
		world.Tick();
	}
	// What is there on some days only
	const int from = world.Day();
	int floor;
	float x;
	while ((what == "rainbow" && !world.HasRainbow())
		|| (what == "star" && world.ShootingStar() < 0.4f)
		|| (what == "ghost" && !world.Ghost(floor, x))) {
		world.Tick();
		NEED(world.Day() < from + 40);
	}
	if (what == "ghost")
		printf("the ghost is on floor %d, at %.0f\n", floor, x);
	if (what == "celebration")
		world.SetParty();
	printf("%d people, playing: %.0f ms\n", world.Population(), passed());
	Hand hand;
	if (what == "fire") {
		world.StartFire(world.RoomAt(8, 62)->id);
	} else if (what == "mood")
		hand.shows = kShowMood;
	else if (what == "wait")
		hand.shows = kShowWait;
	else if (what == "stopped")
		world.StopLift(world.LiftAt(-1, 92)->id);
	else if (what == "move") {
		const Room* const room = world.RoomAt(5, 91);
		hand.builds = true;
		hand.moves = room->id;
		hand.kind = room->kind;
		hand.look = room->look;
		hand.floor = hand.top = 5;
		hand.x = 112;
		hand.cells = room->Cells();
	} else if (what == "photo") {
		std::vector<uint32_t> photo;
		draw_photo(world, shelf, photo_view(world, true, view, width, height,
			width, height), kPhotoEvening, width, height, photo);
		printf("a photo: %.0f ms\n", passed());
		write_picture(argv[2], photo, width, height);
		return 0;
	} else if (what == "build" || what == "keys") {
		hand.contrast = what == "keys";
		hand.builds = true;
		hand.kind = kHomeLarge;
		hand.floor = hand.top = 16;
		hand.x = 134;
		hand.cells = 13;
	}
	if (what == "guide") {
		hand.spot = { 16, 16, 134, 13 };
		hand.tipX = 400;
		hand.tipY = 300;
		hand.tipHeight = 40;
		hand.tipColor = 0xffd0d0d0;
	}
	// "works90": so many ticks after the builders came
	if (what.compare(0, 5, "works") == 0) {
		while (world.TheWeather() != kClear || world.IsWeekend()
			|| world.Minute() != minute) {
			world.Tick();
		}
		NEED(world.Build(kHomeLarge, 18, 83) == kBuilt);
		NEED(world.Build(kPartyHall, 18, 96) == kBuilt);
		NEED(world.Build(kShop, 16, 126) == kBuilt);
		NEED(world.Build(kRoofGarden, 10, 162) == kBuilt);
		world.Build(kStorage, -2, 62);
		world.Build(kArchive, -2, 72);
		for (int i = atoi(what.c_str() + 5); i > 0; i--) {
			scene.Remember(world);
			world.Tick();
			scene.Build(world, view, width, height, 0, 1, hand);
		}
		NEED(world.Build(kHomeMedium, 19, 83) == kBuilt);
	}
	// The same rooms get another interior.
	if (what.compare(0, 7, "remodel") == 0) {
		const WorkKind kinds[] = { kStyleWork, kLuxuryWork, kPaintWork };
		int next = 0;
		std::vector<int> ids;
		for (const auto& pair : world.Rooms()) {
			if (pair.second.floor == (int)view.floor + 1)
				ids.push_back(pair.first);
		}
		for (const int id : ids)
			next += world.Remodel(id, kinds[next % 3], 1, false);
		printf("%d rooms\n", next);
		for (int i = atoi(what.c_str() + 7); i > 0; i--)
			world.Tick();
	}
	if (what == "pets") {
		int next = 0;
		for (const auto& pair : world.Rooms())
			next += world.AddPet(pair.first, next % kPetLooks) > 0;
		for (int i = 0; i < kDayTicks; i++)
			world.Tick();
		int out = 0;
		while (out < 3) {
			world.Tick();
			out = 0;
			for (const auto& pair : world.Pets()) {
				const Person& person = *world.FindPerson(pair.second.person);
				out += pair.second.out && person.state == kOutside;
			}
		}
		for (int i = 0; i < 5; i++)
			world.Tick();
		printf("%d pets, minute %d\n", next, world.Minute());
		for (const auto& pair : world.Pets()) {
			const Person& person = *world.FindPerson(pair.second.person);
			if (pair.second.out && person.state == kOutside) {
				printf("a dog on the street, from %.0f, %d ticks\n",
					person.x, world.Now() - person.waitedSince);
			}
		}
	}
	std::vector<uint32_t> pixels(width * height);
	// A shooting star is gone before that.
	const int kImages = what == "star" ? 6 : 60;
	float building = 0;
	float drawing = 0;
	for (int i = 0; i < kImages; i++) {
		if (i % 2 == 0) {
			scene.Remember(world);
			world.Tick();
		}
		passed();
		scene.Build(world, view, width, height, i % 2 * 0.5f, 0.5f, hand);
		building += passed();
		scene.Draw(canvas, &pixels[0], width);
		drawing += passed();
		if (i == kImages - 2)
			shelf.WaitForAll();
	}
	printf("an image: %.1f ms for the list, %.1f ms for drawing\n",
		building / kImages, drawing / kImages);
	drawing = 0;
	for (int i = 0; i < 20; i++) {
		View other(view);
		other.x += 0.01f * i;
		scene.Build(world, other, width, height, 0, 0, hand);
		passed();
		scene.Draw(canvas, &pixels[0], width);
		drawing += passed();
	}
	printf("while moving the view: %.1f ms\n", drawing / 20);

	write_picture(argv[2], pixels, width, height);
#ifdef WITH_VULKAN
	VulkanPainter painter;
	NEED(painter.Init(NULL, width, height, true));
	passed();
	for (int i = 0; i < 20; i++) {
		NEED(painter.Draw(scene.Still(), scene.Moving())
			== VulkanPainter::kDrawn);
	}
	std::vector<uint32_t> others;
	NEED(painter.ReadBack(others));
	printf("%s: %.1f ms an image\n", painter.DeviceName().c_str(),
		passed() / 20);
	int64_t all = 0;
	int far = 0;
	for (size_t i = 0; i < pixels.size(); i++) {
		int most = 0;
		for (int shift = 0; shift < 24; shift += 8) {
			const int off = abs((int)(pixels[i] >> shift & 255)
				- (int)(others[i] >> shift & 255));
			most = std::max(most, off);
			all += off;
		}
		far += most > 48;
	}
	const float mean = all / 3.0f / pixels.size();
	const float part = 100.0f * far / pixels.size();
	printf("mean difference %.2f of 255, %.2f%% of the pixels far off\n",
		mean, part);
	write_picture((std::string(argv[2]) + ".vulkan.ppm").c_str(), others,
		width, height);
	NEED(mean < 3 && part < 3);
#endif
	return 0;
}
