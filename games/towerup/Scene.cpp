/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the tower looks like.
 */


#include "Scene.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <chrono>


// The rooms are seen from 9 degrees above.
static const float kClimbs = 1.8f;	// meters before a high seat
// Who waits longer than that is angry; see Person::stress.
static const float kAngry = 0.55f;
static const float kCos = 0.98769f;
static const float kSin = 0.15643f;
static const float kSlab = 0.32f;
static const float kStep = kFloorMeters / kCos;
	// a floor in meters, upright
static const float kPlatformHigh = 1.05f;
	// of the metro
static const int kTilePixels = 128;
	// for a meter
static const int kPersonWidth = 192;
static const int kPersonHeight = 272;
static const int kPersonFoot = 24;
static const int kPetWidth = 176;
static const int kPetHeight = 144;
static const int kPetFoot = 16;
static const int kStreetCells = 24;
static const int kSoilCells = 12;


static uint32_t
color_of(int red, int green, int blue, int alpha = 255)
{
	return (uint32_t)alpha << 24 | red << 16 | green << 8 | blue;
}


static uint32_t
color_between(uint32_t a, uint32_t b, float part)
{
	uint32_t color = 0;
	for (int shift = 0; shift < 32; shift += 8) {
		const float from = a >> shift & 255;
		const float to = b >> shift & 255;
		color |= (uint32_t)(from + (to - from) * part) << shift;
	}
	return color;
}


// The same number for the same two, 0 to 1
static float
chance_of(int a, int b)
{
	uint32_t hash = (uint32_t)a * 2654435761u ^ (uint32_t)b * 40503u;
	hash ^= hash >> 15;
	hash *= 2246822519u;
	hash ^= hash >> 13;
	return (hash & 0xffff) / 65536.0f;
}


static float
within(float value, float least, float most)
{
	return std::max(least, std::min(most, value));
}


Hand::Hand()
	:
	shows(kShowAll),
	room(-1),
	lift(-1),
	person(-1),
	builds(false),
	buildsLift(false),
	kind(0),
	floor(0),
	top(0),
	x(0),
	cells(1),
	allowed(true),
	removes(false),
	look(-1),
	moves(-1),
	points(false),
	contrast(false),
	spot({ 0, 0, 0, 0 }),
	tipX(0),
	tipY(0),
	tipHeight(0),
	tipColor(0)
{
}


// #pragma mark -


// A soft cloud of noise
static PictureRef
make_cloud(int seed)
{
	const int kWidth = 256;
	const int kHeight = 80;
	std::vector<uint32_t> pixels(kWidth * kHeight);
	const auto noise = [seed](float x, float y) {
		const int left = (int)floorf(x);
		const int top = (int)floorf(y);
		float a = x - left;
		float b = y - top;
		a = a * a * (3 - 2 * a);
		b = b * b * (3 - 2 * b);
		const auto at = [seed](int i, int j) {
			return chance_of(i + seed * 91, j * 57 + seed);
		};
		return (at(left, top) * (1 - a) + at(left + 1, top) * a) * (1 - b)
			+ (at(left, top + 1) * (1 - a) + at(left + 1, top + 1) * a) * b;
	};
	for (int y = 0; y < kHeight; y++) {
		for (int x = 0; x < kWidth; x++) {
			float sum = 0;
			float size = 0.5f;
			for (float scale = 1 / 34.0f; scale < 0.4f; scale *= 2) {
				sum += noise(x * scale, y * scale * 1.5f) * size;
				size /= 2;
			}
			const float dx = (x - kWidth / 2) / (kWidth / 2.0f);
			const float dy = (y - kHeight * 0.6f) / (kHeight
				* (y > kHeight * 0.6f ? 0.38f : 0.58f));
			const float shape = 1 - dx * dx - dy * dy;
			const float alpha = within((sum - 0.62f + shape * 0.55f) * 2.6f,
				0, 1);
			const int tone = 236 + (int)(19 * within(1 - (float)y / kHeight
				+ sum - 0.5f, 0, 1));
			pixels[y * kWidth + x] = color_of(tone, tone, tone,
				(int)(alpha * alpha * 225));
		}
	}
	return make_picture(&pixels[0], kWidth, kHeight, kWidth * 4, true, 0, 0);
}


// The upper part of a large circle in six colors
static PictureRef
make_rainbow()
{
	static const uint32_t kColors[] = { color_of(140, 100, 215),
		color_of(80, 150, 235), color_of(100, 200, 110),
		color_of(245, 225, 90), color_of(240, 150, 60),
		color_of(220, 70, 70) };
	const int kWidth = 1024;
	const int kHeight = 512;
	const float kInner = 420;
	const float kBand = 14;
	std::vector<uint32_t> pixels(kWidth * kHeight);
	for (int y = 0; y < kHeight; y++) {
		for (int x = 0; x < kWidth; x++) {
			const float dx = x + 0.5f - kWidth / 2;
			const float dy = kHeight - 0.5f - y;
			const float at = (sqrtf(dx * dx + dy * dy) - kInner) / kBand;
			if (at <= 0 || at >= 6)
				continue;
			const float between = within(at - 0.5f, 0, 4.999f);
			const int color = (int)between;
			// Softer at both sides, and where it nears the ground
			const float alpha = within(at, 0, 1) * within(6 - at, 0, 1)
				* within(dy / 160, 0, 1);
			pixels[y * kWidth + x] = (color_between(kColors[color],
				kColors[color + 1], between - color) & 0xffffff)
				| (uint32_t)(alpha * 120) << 24;
		}
	}
	return make_picture(&pixels[0], kWidth, kHeight, kWidth * 4, true, 0, 0);
}


// How far the beams of light lean, in degrees, and where they begin
static const float kLeans[] = { -24, -9, 8, 22 };
static const int kBeamSize = 512;


// A beam that goes up from the middle of the lower edge
static PictureRef
make_beam(float lean, uint32_t color)
{
	std::vector<uint32_t> pixels(kBeamSize * kBeamSize);
	const float angle = lean * (float)M_PI / 180;
	for (int y = 0; y < kBeamSize; y++) {
		for (int x = 0; x < kBeamSize; x++) {
			const float dx = x + 0.5f - kBeamSize / 2;
			const float dy = kBeamSize - 0.5f - y;
			const float along = dx * sinf(angle) + dy * cosf(angle);
			const float beside = fabsf(dx * cosf(angle) - dy * sinf(angle));
			if (along <= 0)
				continue;
			const float wide = 1.5f + along * 0.055f;
			const float alpha = within((wide - beside) / (wide * 0.5f), 0, 1)
				* within((kBeamSize * 0.96f - along) / (kBeamSize * 0.7f), 0,
					1);
			pixels[y * kBeamSize + x] = (color & 0xffffff)
				| (uint32_t)(alpha * 170) << 24;
		}
	}
	return make_picture(&pixels[0], kBeamSize, kBeamSize, kBeamSize * 4,
		true, 0, 0);
}


static double
seconds_now()
{
	return std::chrono::duration<double>(
		std::chrono::steady_clock::now().time_since_epoch()).count();
}


Scene::Scene(Shelf& shelf)
	:
	fShelf(shelf),
	fView(),
	fWidth(0),
	fHeight(0),
	fFinest(Shelf::kSmallScale),
	fDay(1),
	fTime(0),
	fImage(0),
	fName(shelf.Find("title-0-evening")),
	fTitle(0),
	fScale(1),
	fPhoto(kNoPhoto),
	fLayerWidth(0),
	fLayerHeight(0),
	fChanges(-1)
{
	const auto find = [&shelf](const std::string& name, int pictures[2]) {
		pictures[0] = shelf.Find(name + "-day");
		pictures[1] = shelf.Find(name + "-evening");
		if (pictures[1] < 0)
			pictures[1] = pictures[0];
	};
	for (int kind = 0; kind < kRoomKinds; kind++) {
		const int usual = room_type((RoomKind)kind).looks;
		const int fine = can_be_fine((RoomKind)kind)
			? looks_of((RoomKind)kind, true) : 0;
		for (int look = 0; look < usual + fine; look++) {
			const std::string name = look < usual
				? picture_name((RoomKind)kind, look)
				: picture_name((RoomKind)kind, look - usual, true);
			Pictures pictures;
			find(name, pictures.usual);
			find(name + (is_hotel((RoomKind)kind) ? "-messy" : ""),
				pictures.messy);
			for (int i = 0; i < 4; i++) {
				find(name + (is_seasonal((RoomKind)kind)
					? "-" + std::to_string(i) : ""), pictures.seasons[i]);
			}
			fRooms[kind].push_back(pictures);
		}
	}
	find("empty-0", fEmpty);
	for (int i = 0; i < kLiftKinds; i++) {
		fShafts[i] = shelf.Find("shaft-" + std::to_string(i) + "-day");
		fCabins[i] = shelf.Find("cabin-" + std::to_string(i) + "-day");
	}
	for (int i = 0; i < 4; i++)
		fCars[i] = shelf.Find("car-" + std::to_string(i) + "-day");
	fTrain = shelf.Find("train-0-day");
	for (int i = 0; i < 3; i++) {
		fHelicopters[i] = shelf.Find("helicopter-" + std::to_string(i)
			+ "-day");
	}
	for (int i = 0; i < 6; i++)
		fBlades[i] = shelf.Find("blades-" + std::to_string(i) + "-day");
	fTram = shelf.Find("tram-0-day");
	fSleigh = shelf.Find("sleigh-0-day");
	// Which picture each season has: at the coast the beach chairs go away in
	// autumn, and in the mountains snow lies on everything in winter.
	static const int kCoast[] = { 0, 0, 1, 2 };
	// Flowers on the island and people at the well, but not in summer
	static const int kWarm[] = { 1, 0, 1, 1 };
	for (int i = 0; i < 4; i++) {
		const bool white = i == kWinter;
		find("street-" + std::to_string(i), fStreet[kCitySite][i]);
		find("street-sea-" + std::to_string(kCoast[i]),
			fStreet[kCoastSite][i]);
		find(white ? "street-alps-1" : "street-alps-0",
			fStreet[kMountainSite][i]);
		find("skyline-0", fSkyline[kCitySite][i][0]);
		find("skyline-1", fSkyline[kCitySite][i][1]);
		find("skyline-sea-0", fSkyline[kCoastSite][i][0]);
		find("skyline-sea-1", fSkyline[kCoastSite][i][1]);
		find(white ? "skyline-alps-2" : "skyline-alps-0",
			fSkyline[kMountainSite][i][0]);
		find("skyline-alps-1", fSkyline[kMountainSite][i][1]);
		const std::string warm = std::to_string(kWarm[i]);
		find("street-isle-" + warm, fStreet[kIslandSite][i]);
		find("street-desert-" + warm, fStreet[kDesertSite][i]);
		for (int far = 0; far < 2; far++) {
			const std::string which = std::to_string(far);
			find("skyline-isle-" + which, fSkyline[kIslandSite][i][far]);
			find("skyline-desert-" + which, fSkyline[kDesertSite][i][far]);
		}
		find("feast-" + std::to_string(i), fFeasts[i]);
	}
	fSoil = shelf.Find("soil-0-day");
	for (int i = 0; i < kLooks; i++) {
		char name[20];
		snprintf(name, sizeof(name), "person-%02d", i);
		fLooks[i] = shelf.Find(name);
	}
	for (int i = 0; i < kBuilders; i++) {
		fLooks[kFirstBuilder + i]
			= shelf.Find("builder-" + std::to_string(i));
	}
	for (int i = 0; i < kCleaners; i++) {
		fLooks[kFirstCleaner + i]
			= shelf.Find("cleaner-" + std::to_string(i));
	}
	for (int i = 0; i < kPetLooks; i++)
		fPets[i] = shelf.Find(pet_picture(i));
	fSites[0] = shelf.Find("site-0-day");
	fSites[1] = shelf.Find("site-1-day");
	fScaffold = shelf.Find("scaffold-0-day");
	fMast = shelf.Find("crane-mast-0-day");
	fJib = shelf.Find("crane-jib-0-day");
	fBack = shelf.Find("crane-back-0-day");
	fHead = shelf.Find("crane-head-0-day");
	for (int i = 0; i < 3; i++) {
		fLoads[i] = shelf.Find("crane-load-" + std::to_string(i) + "-day");
	}
	fCradle = shelf.Find("cradle-0-day");
	for (int i = 0; i < 3; i++)
		fClouds[i] = make_cloud(i + 1);
	fRainbow = make_rainbow();
	for (int i = 0; i < 4; i++) {
		fBeams[i] = make_beam(kLeans[i], i % 2 == 0
			? color_of(255, 236, 190) : color_of(190, 220, 255));
	}
}


float
Scene::Daylight(int minute, Season season)
{
	// When the sun begins to come up and when it is gone
	static const int kFrom[] = { 380, 320, 410, 460 };
	static const int kTo[] = { 1230, 1340, 1150, 1060 };
	const float light = std::max(0.0f, std::min(1.0f, std::min(
		(minute - kFrom[season]) / 100.0f, (kTo[season] - minute) / 140.0f)));
	// In steps, so that the rooms are not drawn anew for every minute
	return roundf(light * 48) / 48;
}


PictureRef
Scene::_Get(int index)
{
	return fShelf.Get(index, fFinest);
}


void
Scene::_Light(Item& item, float light) const
{
	// What is dark is a little blue.
	item.light[0] = 0.24f + 0.76f * light;
	item.light[1] = 0.17f + 0.83f * light;
	item.light[2] = 0.15f + 0.85f * light;
}


bool
Scene::_Sees(float x, float floor, float cells, float floors) const
{
	return fView.Left(x + cells) > 0 && fView.Left(x) < fWidth
		&& fView.Bottom(floor + floors, fHeight) < fHeight
		&& fView.Bottom(floor, fHeight) > 0;
}


Item
Scene::_Tile(int day, int evening, float x, float floor, float cells,
	float floors, float light, float from) const
{
	Item item;
	Scene* const self = const_cast<Scene*>(this);
	item.to.left = fView.Left(x);
	item.to.right = fView.Left(x + cells);
	item.to.top = fView.Bottom(floor + floors, fHeight);
	item.to.bottom = fView.Bottom(floor, fHeight);
	const bool below = floor < 0;
	const float daylight = below ? 0 : fDay;
	if (day == evening || daylight >= 1)
		item.picture = self->_Get(day);
	else if (daylight <= 0)
		item.picture = self->_Get(evening);
	else {
		item.picture = self->_Get(evening);
		item.second = self->_Get(day);
		item.mix = daylight;
	}
	if (item.picture == NULL)
		return item;
	item.from.left = from * kTilePixels;
	item.from.right = (from + cells) * kTilePixels;
	item.from.top = item.picture->height - floors * 432;
	item.from.bottom = item.picture->height;
	_Light(item, light);
	return item;
}


// How much of its picture shows: the trees at the tram stop are higher than
// the stop.
static int
picture_floors(const Room& room)
{
	return room.kind == kTramStop ? 2 : room.Floors();
}


bool
Scene::_Clip(Item& item, const Frame& frame)
{
	const float width = item.to.right - item.to.left;
	const float height = item.to.bottom - item.to.top;
	Frame to = {
		std::max(item.to.left, frame.left),
		std::max(item.to.top, frame.top),
		std::min(item.to.right, frame.right),
		std::min(item.to.bottom, frame.bottom)
	};
	if (to.left >= to.right || to.top >= to.bottom)
		return false;
	const Frame from = item.from;
	const float perX = (from.right - from.left) / width;
	const float perY = (from.bottom - from.top) / height;
	const float cutLeft = to.left - item.to.left;
	const float cutRight = item.to.right - to.right;
	item.from.left = from.left + (item.mirror ? cutRight : cutLeft) * perX;
	item.from.right = from.right - (item.mirror ? cutLeft : cutRight) * perX;
	item.from.top = from.top + (to.top - item.to.top) * perY;
	item.from.bottom = from.bottom - (item.to.bottom - to.bottom) * perY;
	item.to = to;
	return true;
}


// #pragma mark - around the tower


void
Scene::_AddSky(const World& world)
{
	const float street = fView.Bottom(0, fHeight);
	const bool gray = world.TheWeather() != kClear;
	uint32_t high = color_between(color_of(14, 20, 42),
		gray ? color_of(142, 154, 168) : color_of(92, 146, 208), fDay);
	uint32_t low = color_between(color_of(44, 52, 84),
		gray ? color_of(196, 202, 208) : color_of(206, 226, 242), fDay);
	if (!gray) {
		// The sun is low.
		const float dusk = 1 - fabsf(fDay - 0.5f) * 2;
		low = color_between(low, color_of(240, 166, 112), dusk * 0.75f);
		high = color_between(high, color_of(96, 104, 156), dusk * 0.4f);
	}
	// High up the sky is darker.
	const float above = within((fView.floor - 40) / 140, 0, 1);
	high = color_between(high, color_of(22, 44, 104), above * 0.6f * fDay);
	Item sky;
	sky.kind = kDrawFill;
	sky.color = high;
	sky.color2 = low;
	// The light part stays above the street.
	sky.to = { 0, std::min(0.0f, street - fHeight * 1.0f), (float)fWidth,
		std::max(1.0f, street) };
	if (street > 0)
		fStill.push_back(sky);
	else
		return;

	if (fDay < 0.5f && !gray) {
		Item star;
		star.kind = kDrawFill;
		star.color = star.color2 = color_of(255, 250, 235);
		for (int i = 0; i < 140; i++) {
			const float x = chance_of(i, 1) * fWidth;
			const float y = chance_of(i, 2) * street;
			star.to = { x, y, x + 1, y + 1 };
			star.alpha = (0.5f - fDay) * 1.6f * chance_of(i, 3)
				* within((street - y) / 250, 0, 1);
			fStill.push_back(star);
		}
	}
	const int clouds = world.TheWeather() == kClear ? 3 : 9;
	for (int i = 0; i < clouds; i++) {
		const float size = 260 + 320 * chance_of(i, 5);
		const float all = fWidth + size * 2;
		const float speed = 0.04f + 0.05f * chance_of(i, 6);
		const float x = roundf(fmodf(chance_of(i, 7) * all + fMoves * speed
			- fView.x * fView.zoom * 0.08f + all * 64, all) - size);
		// Near the street above it, and higher up anywhere in the picture
		const float band = std::max(300.0f, fHeight * 0.9f);
		const float y = street < fHeight * 1.5f
			? roundf(street - 200 - chance_of(i, 8) * band)
			: roundf(fmodf(chance_of(i, 8) * band + street * 0.25f,
				fHeight + 200.0f) - 200);
		Item cloud;
		cloud.picture = fClouds[i % 3];
		cloud.from = { 0, 0, 256, 80 };
		cloud.to = { x, y, x + size, y + size * 0.31f };
		cloud.alpha = gray ? 0.75f : 0.6f;
		_Light(cloud, fDay * (gray ? 0.88f : 1));
		fStill.push_back(cloud);
	}
	if (world.HasRainbow() && street > 0) {
		// It comes and goes within a quarter of an hour.
		const int minute = world.Minute();
		const float wide = std::max(fWidth * 0.8f, 700 * fScale);
		const float left = roundf(fWidth * 0.62f - wide / 2
			- fmodf(fView.x * fView.zoom * 0.05f, fWidth * 0.2f));
		Item bow;
		bow.picture = fRainbow;
		bow.from = { 0, 0, fRainbow->width, fRainbow->height };
		bow.to = { left, roundf(street - wide / 2), left + wide, street };
		bow.alpha = within((minute - 900) / 15.0f, 0, 1)
			* within((1050 - minute) / 15.0f, 0, 1);
		fStill.push_back(bow);
	}
	// What is far behind moves less than the tower.
	const int (*const skyline)[2]
		= fSkyline[world.TheSite()][world.TheSeason()];
	for (int layer = 1; layer >= 0; layer--) {
		const float scale = fScale * powf(fView.zoom / fScale / 16, 0.6f)
			* (layer ? 0.7f : 1);
		const float width = 1536 * scale;
		const float height = 720 * scale;
		const float shift = fView.x * fView.zoom * (layer ? 0.18f : 0.34f);
		const float base = street - 1.1f * fView.zoom + height * 0.045f
			+ (street - fHeight) * (layer ? -0.10f : -0.05f) * (street
				> fHeight ? 1 : 0);
		for (float x = -fmodf(shift + width * 64, width); x < fWidth;
				x += width) {
			Item city;
			const int day = skyline[layer][0];
			const int evening = skyline[layer][1];
			city.picture = fShelf.Get(fDay >= 1 ? day : evening,
				Shelf::kSmallScale - (scale > 0.4f ? 1 : 0));
			if (fDay > 0 && fDay < 1) {
				city.second = fShelf.Get(day,
					Shelf::kSmallScale - (scale > 0.4f ? 1 : 0));
				city.mix = fDay;
			}
			city.from = { 0, 0, 1536, 720 };
			city.to = { x, base - height, x + width, base };
			fStill.push_back(city);
		}
	}
}


void
Scene::_AddGround(const World& world)
{
	const float street = fView.Bottom(0, fHeight);
	if (street < fHeight) {
		const int first = (int)floorf(fView.x / kSoilCells);
		const int last = (int)floorf(fView.MetersAt(fWidth) / kSoilCells);
		for (int row = -1; fView.Bottom(row * 2 + 2, fHeight) < fHeight;
				row--) {
			for (int i = first; i <= last; i++) {
				Item soil = _Tile(fSoil, fSoil, i * kSoilCells, row * 2,
					kSoilCells, 2, within(0.92f + row * 0.05f, 0.5f, 1));
				soil.mirror = ((i + row) & 1) != 0;
				if (fView.Bottom(row * 2, fHeight) > 0)
					fStill.push_back(soil);
			}
		}
	}
	const int first = (int)floorf(fView.x / kStreetCells);
	const int last = (int)floorf(fView.MetersAt(fWidth) / kStreetCells);
	for (int i = first; i <= last; i++) {
		if (_Sees(i * kStreetCells, 0, kStreetCells, 2)) {
			const int* const street
				= fStreet[world.TheSite()][world.TheSeason()];
			fStill.push_back(_Tile(street[0], street[1], i * kStreetCells,
				0, kStreetCells, 2, 1));
		}
	}
}


bool
Scene::_IsLit(const World& world, const Room& room) const
{
	switch (room.kind) {
		case kStairs:
		case kEscalator:
		case kHousekeeping:
		case kSecurity:
		case kMedical:
		case kRecycling:
		case kParking:
		case kRamp:
		case kMetro:
		case kTramStop:
		case kRoofGarden:
		case kCrown:
		case kSolar:
		case kHelipad:
		case kPassage:
		case kArchive:
		case kWineCellar:
		case kStorage:
		case kMachines:
		case kStationHall:
		case kPlatform:
		case kTrack:
		case kGarage:
		case kTurbine:
		case kLobbyArt:
			return true;
		default:
			break;
	}
	if (fPhoto == kPhotoEvening) {
		// Most of them, also those that are out in the city now
		return is_venue(room.kind) || (room.state == kUsed
			&& chance_of(room.id, 9) < 0.85f);
	}
	// What was found has the lamps of the builders.
	if (room.IsClosedFind())
		return true;
	if (is_venue(room.kind))
		return world.IsOpen(room);
	if (room.inside.empty())
		return false;
	if (is_home(room.kind) || is_hotel(room.kind)) {
		// They sleep.
		const int minute = world.Minute();
		return minute > 390 + room.id * 7 % 50
			&& minute < 1330 + room.id * 13 % 80;
	}
	return true;
}


float
Scene::_RoomLight(const World& world, const Room& room) const
{
	float light = _IsLit(world, room) ? 1
		: 0.22f + 0.78f * (room.floor < 0 ? 0.15f : fDay);
	if (room.fire > 0)
		light *= 1 - 0.6f * within(room.fire / 260.0f, 0, 1);
	return light;
}


const Scene::Pictures&
Scene::_PicturesOf(const Room& room) const
{
	return fRooms[room.kind][room.look
		+ (room.fine ? room_type(room.kind).looks : 0)];
}


// They turn a third of the way round in six pictures, and then look the same.
void
Scene::_AddBlades(const Room& room)
{
	const float turn = fMoves / 3 + chance_of(room.id, 3) * 6;
	const int blades = fBlades[(int)turn % 6];
	fMoving.push_back(_Tile(blades, blades, room.x, room.floor, room.Cells(),
		room.Floors(), 0.35f + 0.65f * fDay));
}


void
Scene::_AddRooms(World& world)
{
	if (world.Changes() != fChanges) {
		fChanges = world.Changes();
		fUnreached.clear();
		for (const auto& pair : world.Rooms()) {
			if (!world.IsReached(pair.second))
				fUnreached.insert(pair.first);
		}
		_FindFacade(world);
	}

	const int lowest = std::max(kLowestFloor, (int)floorf(fView.floor));
	const int highest = std::min(kHighestFloor + 1,
		(int)floorf(fView.FloorAt(0, fHeight)));
	const int left = std::max(0, (int)floorf(fView.x));
	const int right = std::min(kCells - 1, (int)floorf(fView.MetersAt(
		fWidth)));
	// The floors themselves, where nothing stands
	for (int floor = lowest; floor <= highest; floor++) {
		for (int x = left; x <= right;) {
			const RoomKind ground = world.GroundAt(floor, x);
			if (ground == kRoomKinds) {
				x++;
				continue;
			}
			const int part = x % 8;
			int cells = 1;
			while (part + cells < 8 && x + cells <= right
				&& world.GroundAt(floor, x + cells) == ground) {
				cells++;
			}
			bool shows = false;
			bool art = false;
			for (int i = 0; i < cells; i++) {
				const Room* const room = world.RoomAt(floor, x + i);
				// The lobby is behind what stands in it.
				const bool stands = room != NULL && room->kind == kLobbyArt;
				art = art || stands;
				shows = shows || stands || (room == NULL
					&& world.LiftAt(floor, x + i) == NULL);
			}
			if (shows) {
				// A desk now and then
				const int look = ground != kLobby ? 0
					: x / 8 % 3 == 1 && !art ? 0
					: 1 + (x / 8 + floor / 15) % 3;
				const int* const pictures = fRooms[ground][look].usual;
				fStill.push_back(_Tile(pictures[0], pictures[1], x, floor, cells, 1,
					ground == kFloor ? 0.72f : 1, part));
			}
			x += cells;
		}
	}

	const std::set<int> taken = world.TakenSpaces();
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (!_Sees(room.x, room.floor, room.Cells(),
				picture_floors(room) + 0.1f)) {
			continue;
		}
		// _AddWorks() draws what is being built.
		if (!room.IsReady())
			continue;
		const float light = _RoomLight(world, room);
		const int* const pictures = _ShownOf(world, room);
		fStill.push_back(_Tile(pictures[0], pictures[1], room.x, room.floor,
			room.Cells(), picture_floors(room), light));
		if (room.kind == kTurbine)
			_AddBlades(room);
		if (taken.count(room.id) > 0) {
			// Another car on another day
			const int car = fCars[(room.id + world.Day()) % 4];
			fStill.push_back(_Tile(car, car, room.x, room.floor, 3, 1,
				0.9f));
		}
	}
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		const int cells = lift_type(lift.kind).cells;
		for (int floor = std::max(lowest, lift.bottom);
				floor <= std::min(highest, lift.top); floor++) {
			if (_Sees(lift.x, floor, cells, 1)) {
				const int shaft = fShafts[lift.kind];
				fStill.push_back(_Tile(shaft, shaft, lift.x, floor, cells, 1,
					lift.broken > 0 ? 0.25f : lift.StopsAt(floor) ? 1
						: 0.45f));
			}
		}
	}

	// The roof and the walls at the sides
	const float edge = std::max(1.0f, 0.16f * fView.zoom);
	Item wall;
	wall.kind = kDrawFill;
	const uint32_t gray = color_between(color_of(66, 68, 80),
		color_of(196, 192, 184), fDay);
	wall.color = wall.color2 = gray;
	for (int floor = lowest; floor <= highest; floor++) {
		for (int x = left; x <= right + 1; x++) {
			const RoomKind here = world.GroundAt(floor, x);
			const RoomKind before = world.GroundAt(floor, x - 1);
			const bool ends = (here == kRoomKinds) != (before == kRoomKinds)
				&& here != kBridge && before != kBridge;
			if (ends) {
				const Room* const room = world.RoomAt(floor,
					here == kRoomKinds ? x - 1 : x);
				if (room != NULL && (is_roof(room->kind)
						|| _Rises(world, room))) {
					continue;
				}
				const float at = fView.Left(x);
				wall.to = { here == kRoomKinds ? at : at - edge,
					fView.Bottom(floor + 1, fHeight),
					here == kRoomKinds ? at + edge : at,
					fView.Bottom(floor, fHeight) };
				fStill.push_back(wall);
			}
		}
		for (int x = left; x <= right;) {
			if (floor < 1 || world.HasGround(floor, x)
				|| !world.HasGround(floor - 1, x)
				|| world.GroundAt(floor - 1, x) == kBridge) {
				x++;
				continue;
			}
			const Room* const room = world.RoomAt(floor - 1, x);
			const bool rises = _Rises(world, room);
			const int from = x;
			while (x <= right && !world.HasGround(floor, x)
				&& world.HasGround(floor - 1, x)
				&& world.GroundAt(floor - 1, x) != kBridge
				&& _Rises(world, world.RoomAt(floor - 1, x)) == rises) {
				x++;
			}
			if (rises || (room != NULL && is_roof(room->kind))) {
				continue;
			}
			const float bottom = fView.Bottom(floor, fHeight);
			wall.to = { fView.Left(from) - edge, bottom - 0.42f * fView.zoom,
				fView.Left(x) + edge, bottom };
			wall.color2 = color_between(gray, color_of(20, 24, 36), 0.25f);
			fStill.push_back(wall);
			wall.color2 = gray;
			if (world.TheSeason() == kWinter) {
				// Snow lies on it.
				Item snow = wall;
				snow.to.top = wall.to.top - 0.12f * fView.zoom;
				snow.to.bottom = wall.to.top + 0.04f * fView.zoom;
				snow.color = snow.color2 = color_between(
					color_of(70, 78, 104), color_of(238, 242, 248), fDay);
				fStill.push_back(snow);
			}
		}
	}
}


const int*
Scene::_ShownOf(const World& world, const Room& room) const
{
	if (is_seasonal(room.kind))
		return _PicturesOf(room).seasons[world.TheSeason()];
	if (is_hotel(room.kind))
		return room.state >= kDirty ? _PicturesOf(room).messy
			: _PicturesOf(room).usual;
	return room.state == kEmpty ? fEmpty : _PicturesOf(room).usual;
}


// #pragma mark - what is being built


// The parts of the work, in what Progress() counts
static const float kUp = 0.13f;				// the bare room stands
static const float kScaffoldFrom = 0.08f;
static const float kWallsFrom = 0.26f;
static const float kWallsTo = 0.46f;
static const float kInsideFrom = 0.52f;
static const float kInsideTo = 0.78f;
static const float kScaffoldGoes = 0.82f;
static const float kPlankHigh = 1.32f;		// of the scaffold, in meters
static const float kArm = 26;				// cells of its picture
static const float kReaches = 24;			// how far a room can be from it


static float
part_of(float value, float from, float to)
{
	return within((value - from) / (to - from), 0, 1);
}


static float
ease(float value)
{
	return value * value * (3 - 2 * value);
}


// Its own floors come up with it, and nothing stands on them yet.
bool
Scene::_Rises(const World& world, const Room* room) const
{
	if (room == NULL || !room->rises || world.Progress(*room) >= kUp)
		return false;
	for (int x = room->x; x < room->x + room->Cells(); x++) {
		if (world.HasGround(room->floor + room->Floors(), x))
			return false;
	}
	return true;
}


void
Scene::_AddBuilder(int who, int picture, float x, float floor, float y,
	float z, int way, float light)
{
	Pose pose = Pose();
	pose.x = x;
	pose.y = y;
	pose.z = z;
	pose.floor = floor;
	pose.picture = picture;
	pose.way = way;
	_AddPerson(fMoving, kFirstBuilder + (who & 3), pose, light);
}


// Of someone who welds
void
Scene::_AddSparks(float x, float floor, float y, float z, int seed)
{
	const float unit = fView.zoom;
	const float left = fView.Left(x);
	const float top = fView.Bottom(floor, fHeight)
		- (kSlab * kCos + y * kSin + z * kCos) * unit;
	Item glow;
	glow.kind = kDrawGlow;
	glow.color = color_of(150, 205, 255, 130);
	const float wide = (0.8f + 0.35f * chance_of(seed, 1)) * unit;
	glow.to = { left - wide, top - wide, left + wide, top + wide };
	fMoving.push_back(glow);
	Item spark;
	spark.kind = kDrawFill;
	const float size = std::max(1.0f, 0.045f * unit);
	spark.color = spark.color2 = color_of(255, 255, 255);
	spark.to = { left - size, top - size, left + size, top + size };
	fMoving.push_back(spark);
	if (unit < 12 * fScale)
		return;
	spark.color = spark.color2 = color_of(255, 216, 120);
	for (int i = 0; i < 9; i++) {
		const float angle = chance_of(seed, i + 2) * 3.6f - 0.2f;
		const float far = (0.15f + 0.7f * chance_of(seed, i + 20)) * unit;
		const float sx = left + far * cosf(angle);
		// They fall.
		const float sy = top - far * 0.7f * sinf(angle) + far * far
			/ unit * 0.8f;
		spark.to = { sx, sy, sx + size, sy + size };
		fMoving.push_back(spark);
	}
}


// Bare walls, and then what is in it from the left to the right
void
Scene::_AddNewRoom(const World& world, const Room& room, float done,
	float light)
{
	const int cells = room.Cells();
	const int floors = room.Floors();
	const bool roof = is_roof(room.kind);
	const bool street = room.kind == kTramStop;
	const size_t before = fMoving.size();
	const auto row = [&](int picture, float wide, int width) {
		for (int f = 0; f < floors; f++) {
			for (int x = 0; x < wide; x += width) {
				fMoving.push_back(_Tile(picture, picture, room.x + x,
					room.floor + f, std::min((float)width, wide - x), 1,
					light));
			}
		}
	};
	// Outside only the floor is there before what comes on it.
	if (!roof && !street)
		row(fSites[0], cells, 8);
	else if (roof) {
		const int ground = fRooms[kFloor][0].usual[0];
		row(ground, cells, 8);
		Frame low = { 0, fView.Bottom(room.floor, fHeight)
				- (kSlab * kCos + 4 * kSin) * fView.zoom, (float)fWidth,
			fView.Bottom(room.floor, fHeight) };
		size_t kept = before;
		for (size_t i = before; i < fMoving.size(); i++) {
			if (_Clip(fMoving[i], low))
				fMoving[kept++] = fMoving[i];
		}
		fMoving.resize(kept);
	}
	const float walls = cells * part_of(done, kWallsFrom, kWallsTo);
	if (walls > 0 && !roof && !street)
		row(fSites[1], walls, 8);
	const float inside = cells * part_of(done, kInsideFrom, kInsideTo);
	if (inside > 0) {
		const int* const pictures = _ShownOf(world, room);
		fMoving.push_back(_Tile(pictures[0], pictures[1], room.x, room.floor,
			inside, picture_floors(room), light));
	}
	if (_Rises(world, &room)) {
		// Only the lower part is there.
		Frame there = { 0, fView.Bottom(room.floor + floors * done / kUp,
				fHeight), (float)fWidth, fView.Bottom(room.floor, fHeight) };
		size_t kept = before;
		for (size_t i = before; i < fMoving.size(); i++) {
			if (_Clip(fMoving[i], there))
				fMoving[kept++] = fMoving[i];
		}
		fMoving.resize(kept);
	}
}


// The old interior goes from the left to the right, and the new one comes
// after it. Paint and what was found need no bare walls in between.
void
Scene::_AddRemodeling(const World& world, const Room& room, float done,
	float light)
{
	const int cells = room.Cells();
	const int* const old = _ShownOf(world, room);
	fMoving.push_back(_Tile(old[0], old[1], room.x, room.floor, cells,
		room.Floors(), light));
	if (room.work != kPaintWork && room.work != kOpeningWork
		&& !is_roof(room.kind)) {
		const float bare = cells * part_of(done, 0.12f, 0.45f);
		for (int f = 0; f < room.Floors(); f++) {
			for (int x = 0; x < bare; x += 8) {
				fMoving.push_back(_Tile(fSites[1], fSites[1], room.x + x,
					room.floor + f, std::min(8.0f, bare - x), 1, light));
			}
		}
	}
	const float inside = cells * part_of(done, 0.5f, 0.85f);
	if (inside > 0) {
		Room later = Room();
		later.kind = room.kind;
		later.look = room.toLook;
		later.fine = room.toFine;
		later.state = room.state;
		const int* const pictures = _ShownOf(world, later);
		fMoving.push_back(_Tile(pictures[0], pictures[1], room.x, room.floor,
			inside, room.Floors(), light));
	}
}


void
Scene::_AddWork(const World& world, const Room& room, float done)
{
	const int cells = room.Cells();
	const int floors = room.Floors();
	// They have lamps.
	const float light = room.floor < 0 ? 0.85f : 0.72f + 0.28f * fDay;
	if (room.IsNew())
		_AddNewRoom(world, room, done, light);
	else
		_AddRemodeling(world, room, done, light);

	const float up = done < kScaffoldGoes
		? part_of(done, kScaffoldFrom, kScaffoldFrom + 0.1f)
		: 1 - part_of(done, kScaffoldGoes, kScaffoldGoes + 0.1f);
	const int bays = std::max(1, (int)roundf(cells / 4.0f));
	const float wide = cells / (float)bays;
	for (int f = 0; f < floors; f++) {
		const int floor = room.floor + f;
		const int seed = room.id * 5 + f * 3;
		// Not all in the same step
		const float at = fMoves + chance_of(room.id, f) * 100;
		// In the room
		if (done > kUp && done < 0.9f) {
			const int picture = done < 0.6f ? (int)(at / 2.5f) % 2
				? kStrikePicture : kStruckPicture
				: (int)(at / 25) % 2 ? kWorksPicture : kReachPicture;
			_AddBuilder(seed, picture, room.x + cells * 0.3f, floor, 2.2f, 0,
				seed % 2 ? 1 : -1, light);
		}
		if (done > 0.2f && done < 0.55f && room.work != kPaintWork) {
			const float x = room.x + cells * 0.72f;
			_AddBuilder(seed + 1, kWeldPicture, x, floor, 1.6f, 0, 1, light);
			// Now and then the torch is out.
			if (!fCalm && (int)(at / 12) % 3 != 2 && (int)at % 5 != 4)
				_AddSparks(x + 0.62f, floor, 1.6f, 0.35f, (int)at);
		}
		if (up <= 0)
			continue;
		for (int i = 0; i < bays; i++) {
			Item bay = _Tile(fScaffold, fScaffold, room.x + i * wide, floor,
				4, 1, light);
			bay.to.right = fView.Left(room.x + (i + 1) * wide);
			const Frame there = { 0, fView.Bottom(floor + up, fHeight),
				(float)fWidth, (float)fHeight };
			if (up >= 1 || _Clip(bay, there))
				fMoving.push_back(bay);
		}
		if (done < 0.2f || done > 0.8f)
			continue;
		// One walks up and down on the planks, and one drills.
		const float way = cells - 2;
		const float along = fmodf(at * 0.09f, 2 * way);
		const bool back = along > way;
		const int pose = fCalm ? picture_of(kStand)
			: (int)(at * 0.09f / 1.45f * kStepPictures) % kStepPictures;
		_AddBuilder(seed + 2, pose, room.x + 1 + (back ? 2 * way - along
			: along), floor, 0.35f, kPlankHigh, back ? -1 : 1, light);
		if (cells >= 6) {
			_AddBuilder(seed + 3, (int)(at / 30) % 3 == 2 ? kWorksPicture
				: kReachPicture, room.x + cells * 0.55f, floor, 0.35f,
				kPlankHigh, 1, light);
		}
	}
}


void
Scene::_AddRope(float x, float top, float bottom)
{
	Item rope;
	rope.kind = kDrawFill;
	rope.color = rope.color2 = color_of(30, 32, 38);
	const float half = std::max(0.5f, 0.025f * fView.zoom);
	rope.to = { fView.Left(x) - half, top, fView.Left(x) + half, bottom };
	if (bottom > top)
		fMoving.push_back(rope);
}


// Over what is built with nothing above it stands a crane. It comes and goes
// behind the tower.
void
Scene::_AddCranes(const World& world, float ticks)
{
	static const int kLowest = 2;		// what can be lifted from the street
	static const float kAbove = 2.6f;	// floors between its arm and the roofs
	static const float kGoes = 60;		// ticks to come or to go
	static const float kTurn = 130;		// ticks for a load
	const bool jumps = fCalm || ticks > 25 || fCraneImage != fImage - 1;
	fCraneImage = fImage;

	std::vector<float> wanted;
	for (const int id : world.Works()) {
		const Room& room = *world.FindRoom(id);
		bool open = room.floor >= kLowest && room.IsNew();
		for (int x = room.x; x < room.x + room.Cells() && open; x++)
			open = !world.HasGround(room.floor + room.Floors(), x);
		if (open)
			wanted.push_back(room.x + room.Cells() / 2.0f);
	}
	std::vector<bool> stays(fCranes.size(), false);
	for (const float x : wanted) {
		bool found = false;
		for (size_t i = 0; i < fCranes.size(); i++) {
			if (fabsf(fCranes[i].x - x) <= kReaches) {
				stays[i] = true;
				found = true;
			}
		}
		if (!found) {
			fCranes.push_back({ x, -1, jumps ? 1.0f : 0.0f });
			stays.push_back(true);
		}
	}
	const float light = 0.42f + 0.58f * fDay;
	for (size_t i = 0; i < fCranes.size();) {
		Crane& crane = fCranes[i];
		const float step = ticks / kGoes;
		crane.up = jumps ? stays[i] : within(crane.up + (stays[i] ? step
			: -step), 0, 1);
		if (crane.up <= 0 && !stays[i]) {
			fCranes.erase(fCranes.begin() + i);
			stays.erase(stays.begin() + i);
			continue;
		}
		i++;
		// The roofs under its arm, and the one it stands behind
		int roof = 0;
		int foot = 0;
		const int from = std::max(0, (int)(crane.x - kArm));
		const int to = std::min(kCells - 1, (int)(crane.x + kArm));
		for (int f = kHighestFloor; f >= 0; f--) {
			for (int x = from; x <= to && roof == 0; x++) {
				if (world.HasGround(f, x))
					roof = f + 1;
			}
			// Behind walls that still come up it is seen as well, and behind
			// what is on a roof.
			const Room* const room = world.RoomAt(f, (int)crane.x);
			if (roof > 0 && world.HasGround(f, (int)crane.x)
				&& (room == NULL || !is_roof(room->kind))
				&& !_Rises(world, room)) {
				foot = f + 1;
				break;
			}
		}
		const float goal = roof + kAbove;
		// It grows with the tower.
		crane.high = crane.high < 0 || jumps ? goal
			: crane.high + within(goal - crane.high, -ticks * 0.05f,
				ticks * 0.05f);
		const float sinks = (1 - ease(crane.up)) * (crane.high - roof + 1.2f);
		const float high = crane.high - sinks;
		if (!_Sees(crane.x - kArm, foot, 2 * kArm, high - foot + 2))
			continue;
		const Frame mast = { 0, 0, (float)fWidth,
			fView.Bottom(foot, fHeight) };
		const Frame arm = { 0, 0, (float)fWidth, fView.Bottom(roof, fHeight) };
		for (float f = high - 0.88f; f + 1 > foot; f--) {
			Item item = _Tile(fMast, fMast, crane.x - 1, f, 2, 1, light);
			if (_Clip(item, mast))
				fMoving.push_back(item);
		}

		// With a load it turns to one side, lets it down and goes back.
		const float all = fMoves + crane.x * 7;
		const float u = fmodf(all, kTurn) / kTurn;
		const int load = (int)(all / kTurn);
		float angle = 3.14159f * (0.93f - 0.86f * ease(part_of(u, 0.12f, 0.47f))
			+ 0.86f * ease(part_of(u, 0.68f, 0.98f)));
		if ((int)crane.x % 2 == 1)
			angle = 3.14159f - angle;
		const float turn = cosf(angle);
		const bool left = turn < 0;
		const float flat = std::max(0.06f, fabsf(turn));
		// Very narrow it would be a stain: from half on it is cut off instead.
		const auto add = [&](int picture, float cells, float axis, float size,
				bool mirror) {
			const float drawn = std::max(0.5f, size);
			Item item = _Tile(picture, picture, crane.x - axis * drawn, high,
				cells, 1, light);
			item.to.right = fView.Left(crane.x + (cells - axis) * drawn);
			item.mirror = mirror;
			const Frame seen = {
				std::max(arm.left, fView.Left(crane.x - axis * size)), arm.top,
				std::min(arm.right,
					fView.Left(crane.x + (cells - axis) * size)), arm.bottom };
			if (_Clip(item, seen))
				fMoving.push_back(item);
		};
		add(fBack, 9, left ? 1 : 8, flat, left);
		add(fJib, kArm, left ? kArm - 1 : 1, flat, left);
		add(fHead, 4, 2, 1, left);
		if (crane.up < 1)
			continue;
		const float at = crane.x + (9 + crane.x - (int)crane.x) * turn;
		const float top = fView.Bottom(high, fHeight) - 0.97f * fView.zoom;
		const float length = 1.2f + 3.4f * ease(part_of(u, 0.44f, 0.56f))
			* (1 - ease(part_of(u, 0.62f, 0.72f)));
		const float bottom = top + length * fView.zoom;
		_AddRope(at, top, bottom);
		if (u > 0.08f && u < 0.6f) {
			const int picture = fLoads[load % 3];
			Item item = _Tile(picture, picture, at - 2.5f, high, 5, 1, light);
			const float down = bottom + 3.3f * kCos * fView.zoom
				- item.to.bottom;
			item.to.top += down;
			item.to.bottom += down;
			fMoving.push_back(item);
		}
	}
}


// The longest straight side of the tower on the left and on the right with
// nothing beside it
void
Scene::_FindFacade(const World& world)
{
	static const int kFree = 4;			// cells
	static const int kFewest = 6;		// floors
	for (const int side : { -1, 1 }) {
		Facade best = {};
		Facade now = {};
		for (int f = 1; f <= kHighestFloor + 1; f++) {
			int edge = -1;
			for (int i = 0; i < kCells && edge < 0; i++) {
				const int x = side < 0 ? i : kCells - 1 - i;
				if (world.HasGround(f, x) && world.GroundAt(f, x) != kBridge)
					edge = side < 0 ? x : x + 1;
			}
			const Room* const room = edge < 0 ? NULL
				: world.RoomAt(f, side < 0 ? edge : edge - 1);
			// What is on a roof has no wall.
			if (room != NULL && is_roof(room->kind))
				edge = -1;
			if (edge >= 0 && now.side != 0 && now.x == edge) {
				now.top = f;
			} else {
				now.side = edge < kFree || edge > kCells - kFree ? 0 : side;
				now.x = edge;
				now.bottom = now.top = f;
			}
			if (now.side != 0 && now.top - now.bottom >= best.top - best.bottom)
				best = now;
		}
		if (best.top - best.bottom + 1 < kFewest)
			best.side = 0;
		fFacades[side > 0] = best;
	}
}


void
Scene::_AddCleaner(int which, int picture, float x, float floor, float y,
	int way, float light)
{
	Pose pose = Pose();
	pose.x = x;
	pose.y = y;
	pose.floor = floor;
	pose.picture = picture;
	pose.way = way;
	_AddPerson(fMoving, kFirstCleaner + which % kCleaners, pose, light);
}


// By day two people clean the windows from a cradle, one day at the left and
// one at the right, and someone on a rope does the other side.
void
Scene::_AddCradle(const World& world)
{
	static const int kMostFloors = 14;
	static const float kFloorTicks = 90;
	const int minute = world.Minute();
	if (minute < 540 || minute > 1020 || world.TheWeather() >= kRain
		|| world.IsWeekend() || fDay <= 0.5f) {
		return;
	}
	const Facade& first = fFacades[world.Day() % 2];
	const Facade& facade = first.side != 0 ? first
		: fFacades[1 - world.Day() % 2];
	if (facade.side == 0)
		return;
	const float light = 0.42f + 0.58f * fDay;
	// Wipes, looks and wipes again; not both at the same time
	const auto wipes = [this](float later) {
		return (int)(fMoves / 7 + later) % 5 < 3 ? kWipePicture
			: picture_of(kBack);
	};
	const Facade& other = &facade == &fFacades[0] ? fFacades[1] : fFacades[0];
	if (other.side != 0) {
		// Down only: a new rope begins at the top.
		const int floors = std::min(kMostFloors, other.top - other.bottom);
		const float all = fMoves / kFloorTicks + 0.4f;
		const float at = other.top - (int)all % (floors + 1)
			- ease(part_of(all - (int)all, 0.75f, 1));
		const float x = other.side < 0 ? other.x - 0.75f : other.x + 0.75f;
		if (at >= other.bottom && _Sees(x - 1, at - 1, 2, 4)) {
			_AddRope(x, fView.Bottom(other.top + 1, fHeight),
				fView.Bottom(at + 0.42f, fHeight));
			_AddRope(x + 0.12f * other.side, fView.Bottom(other.top + 1,
				fHeight), fView.Bottom(at - 0.7f, fHeight));
			_AddCleaner(world.Day() + 1, wipes(2.5f), x, at, 1.5f,
				-other.side, light);
		}
	}
	const int most = std::min(kMostFloors, facade.top - facade.bottom);
	const float x = facade.side < 0 ? facade.x - 3.2f : facade.x + 0.2f;
	if (!_Sees(x, facade.top - most, 3, most + 2))
		return;
	// A floor at a time, down and up again
	const float all = fMoves / kFloorTicks;
	const int steps = (int)all;
	const float down = steps % (2 * most) + ease(part_of(all - steps, 0.7f, 1));
	const float floor = facade.top - (down > most ? 2 * most - down : down);
	const float top = fView.Bottom(facade.top + 1, fHeight);
	for (const float side : { 0.15f, 2.85f })
		_AddRope(x + side, top, fView.Bottom(floor + 1, fHeight) + 1);
	const bool moves = all - steps > 0.7f;
	const int way = -facade.side;
	// The one at the wall wipes, the other one has the bucket.
	_AddCleaner(world.Day() + 1, !moves && (int)(fMoves / 40) % 3 == 2
		? picture_of(kTalk) : kBucketPicture, x + (way > 0 ? 0.8f : 2.2f),
		floor, 1.6f, way, light);
	_AddCleaner(world.Day(), moves ? picture_of(kStand) : wipes(0),
		x + (way > 0 ? 2.0f : 1.0f), floor, 1.4f, way, light);
	fMoving.push_back(_Tile(fCradle, fCradle, x, floor, 3, 1, light));
}


void
Scene::_AddWorks(const World& world, float part, float ticks)
{
	_AddCranes(world, ticks);
	_AddCradle(world);
	for (const int id : world.Works()) {
		const Room& room = *world.FindRoom(id);
		if (!_Sees(room.x, room.floor, room.Cells(), room.Floors() + 0.1f))
			continue;
		const float done = world.Progress(room, part);
		_AddWork(world, room, done);
		// Someone on the roof beside it shows the crane where to go.
		const int x = room.x + room.Cells();
		if (room.floor >= 2 && room.IsNew() && done > 0.05f && done < 0.7f
			&& world.HasGround(room.floor - 1, x)
			&& world.HasGround(room.floor - 1, x + 2)
			&& !world.HasGround(room.floor, x)
			&& !world.HasGround(room.floor, x + 2)) {
			_AddBuilder(id + 3, (int)(fMoves / 15) % 3 ? kSignalPicture
				: picture_of(kStand), x + 1.4f, room.floor, 0.4f, -0.1f, -1,
				0.42f + 0.58f * fDay);
		}
	}
}


void
Scene::_AddLifts(World& world, float part)
{
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		const LiftType& type = lift_type(lift.kind);
		for (const Car& car : lift.cars) {
			float at = car.at;
			// It is on its way for the part of the tick that has gone by.
			if (car.doors == 0 && car.way != 0 && lift.broken == 0)
				at += car.way * type.speed * (part - 1);
			at = within(at, lift.bottom, lift.top);
			if (!_Sees(lift.x, at, type.cells, 1))
				continue;
			const int cabin = fCabins[lift.kind];
			fMoving.push_back(_Tile(cabin, cabin, lift.x, at, type.cells, 1,
				lift.broken > 0 ? 0.35f : 1));
			const int count = car.riders.size();
			const Pet* dog = NULL;
			for (int i = 0; i < count; i++) {
				const Person* const person = world.FindPerson(car.riders[i]);
				if (person == NULL)
					continue;
				Pose pose = Pose();
				const int row = count > 4 ? i % 2 : 0;
				const int inRow = count > 4 ? (count + 1) / 2 : count;
				const int place = count > 4 ? i / 2 : i;
				pose.x = lift.x + type.cells / 2.0f + (place - (inRow - 1)
					/ 2.0f) * std::min(0.4f, (type.cells - 0.9f) / inRow);
				pose.y = 1.9f - row * 0.6f;
				pose.floor = at;
				pose.picture = picture_of(kStand);
				pose.way = person->id % 2 == 0 ? 1 : -1;
				_AddPerson(fMoving, person->look, pose, 1);
				Shown& shown = fShown[person->id];
				shown.x = shown.beforeX = pose.x;
				shown.floor = shown.beforeFloor = at;
				shown.y = pose.y;
				shown.z = 0;
				shown.seen = fImage;
				const Spot spot = { person->id, fMoving.back().to };
				fSpots.push_back(spot);
				const Pet* const pet = _DogWith(*person);
				if (pet != NULL)
					dog = pet;
			}
			// In front of everyone
			if (dog != NULL) {
				_AddPet(*dog, lift.x + type.cells / 2.0f, at, 0.7f, 0, kPetSits,
					dog->id % 2 == 0 ? 1 : -1, 1);
			}
		}
	}
}


// The dog that is out with this person
const Pet*
Scene::_DogWith(const Person& person) const
{
	if (person.kind != kResident)
		return NULL;
	const auto found = fWalked.find(person.id);
	return found != fWalked.end() ? found->second : NULL;
}


void
Scene::_AddPet(const Pet& pet, float x, float floor, float y, float z,
	int picture, int way, float light)
{
	const float scale = fView.zoom / kTilePixels;
	const float left = fView.Left(x);
	const float bottom = fView.Bottom(floor, fHeight)
		- (kSlab * kCos + y * kSin + z * kCos) * fView.zoom;
	if (left < -kPetWidth * scale || left > fWidth + kPetWidth * scale
		|| bottom < 0 || bottom > fHeight + kPetHeight * scale) {
		return;
	}
	if (fView.zoom > 14 * fScale) {
		Item shadow;
		shadow.kind = kDrawGlow;
		shadow.color = color_of(20, 18, 24, 110);
		shadow.to = { left - 0.42f * fView.zoom, bottom - 0.07f * fView.zoom,
			left + 0.42f * fView.zoom, bottom + 0.07f * fView.zoom };
		fMoving.push_back(shadow);
	}
	Item item;
	item.picture = _Get(fPets[pet.look]);
	item.from = { (float)picture * kPetWidth, 0,
		(float)(picture + 1) * kPetWidth, (float)kPetHeight };
	const float below = bottom + kPetFoot * scale;
	item.to = { left - kPetWidth / 2 * scale, below - kPetHeight * scale,
		left + kPetWidth / 2 * scale, below };
	item.mirror = way < 0;
	_Light(item, light);
	fMoving.push_back(item);
	const Spot spot = { pet.id, item.to };
	fSpots.push_back(spot);
	Shown& shown = fShown[pet.id];
	shown.x = x;
	shown.floor = floor;
	shown.seen = fImage;
}


void
Scene::_AddDog(const Pet& pet, const Pose& person, float light)
{
	const float before = 0.95f;		// it is ahead, and pulls
	const float x = person.x + person.way * before;
	const bool walks = person.picture < kStepPictures;
	const bool climbs = person.fixed;
	const int step = fCalm ? 0 : (int)(fTime / 1.6f) % kStepPictures;
	_AddPet(pet, climbs ? person.x + person.way * 0.55f : x, person.floor,
		std::max(0.2f, person.y - 0.1f), person.z, walks ? step
			: climbs ? (int)kPetStands : (int)kPetSits, person.way, light);
	if (fView.zoom < 20 * fScale || climbs)
		return;
	// The leash, from the hand to the collar
	const float base = fView.Bottom(person.floor, fHeight)
		- (kSlab * kCos + person.y * kSin + person.z * kCos) * fView.zoom;
	Item part;
	part.kind = kDrawFill;
	part.color = part.color2 = color_of(150, 40, 34);
	const float size = std::max(1.0f, 0.022f * fView.zoom);
	const float dogs = pet.look == 0 || pet.look == 3 ? 0.55f : 0.36f;
	const int parts = std::max(6, (int)(fView.zoom / size));
	for (int i = 0; i <= parts; i++) {
		const float at = i / (float)parts;
		const float high = 0.86f + (dogs - 0.86f) * at
			- 0.16f * 4 * at * (1 - at);
		const float left = fView.Left(person.x + person.way
			* (0.2f + (before - 0.02f) * at));
		const float top = base - high * kCos * fView.zoom;
		part.to = { left, top, left + size, top + size };
		fMoving.push_back(part);
	}
}


// On the street, away from the tower and back
void
Scene::_AddDogWalkers(const World& world, float part)
{
	static const float kPace = 0.16f;		// meters in a tick
	for (const auto& pair : world.Pets()) {
		const Pet& pet = pair.second;
		const Person* const person = world.FindPerson(pet.person);
		if (!pet.out || person == NULL || person->state != kOutside
			|| (int)person->floor != 0) {
			continue;
		}
		const float gone = world.Now() + part - person->waitedSince;
		const float left = person->until - world.Now() - part;
		const float far = kPace * std::max(0.0f, std::min(gone, left));
		const int from = (int)person->x;
		int way = -1;
		for (int i = 1; i < 12; i++) {
			if (world.HasGround(0, from - i))
				way = 1;
		}
		Pose pose = Pose();
		pose.x = person->x + way * far;
		pose.y = 2.8f + person->id % 6 * 0.14f;
		pose.z = 0.1f;
		pose.way = gone < left ? way : -way;
		pose.picture = fCalm ? picture_of(kStand)
			: (int)(gone * kPace / 1.45f * kStepPictures) % kStepPictures;
		if (!_Sees(pose.x - 2, 0, 4, 2))
			continue;
		const float light = 0.42f + 0.58f * fDay;
		const size_t before = fMoving.size();
		_AddDog(pet, pose, light);
		_AddPerson(fMoving, person->look, pose, light);
		if (fMoving.size() == before)
			continue;
		const Spot spot = { person->id, fMoving.back().to };
		fSpots.push_back(spot);
		Shown& shown = fShown[person->id];
		shown.x = shown.beforeX = pose.x;
		shown.floor = shown.beforeFloor = 0;
		shown.y = pose.y;
		shown.z = pose.z;
		shown.way = pose.way;
		shown.seen = fImage;
	}
}


// At home it goes to another place now and then, and lies or sits there.
void
Scene::_AddPets(const World& world)
{
	static const int kStays = 170;		// ticks
	static const float kPace = 0.17f;
	for (const auto& pair : world.Pets()) {
		const Pet& pet = pair.second;
		const Room* const room = world.FindRoom(pet.room);
		if (pet.out || room == NULL || !room->IsReady() || room->fire > 0
			|| !_Sees(room->x, room->floor, room->Cells(), 1)) {
			continue;
		}
		const float light = std::max(0.35f, _RoomLight(world, *room));
		// Where it is in a part of the day; at night in one place
		const auto is_night = [](int turn) {
			const int minute = World::MinuteOf(turn * kStays);
			return minute < 390 || minute > 1350;
		};
		const auto place = [&](int turn) {
			const int night = (turn * kStays + kDayTicks / 2) / kDayTicks;
			return 0.8f + (room->Cells() - 1.6f)
				* chance_of(pet.id, is_night(turn) ? -night - 5 : turn);
		};
		const float at = fTime + pet.id * 37 % kStays;
		const int turn = (int)(at / kStays);
		const float from = place(turn - 1);
		const float to = place(turn);
		const float gone = (at - (float)turn * kStays) * kPace;
		const float far = fabsf(to - from);
		const bool walks = gone < far && !fCalm;
		const int way = to > from ? 1 : -1;
		const float mood = chance_of(pet.id + 7, turn);
		const int picture = walks ? (int)(gone / (pet.look < kDogLooks
				? 0.9f : 0.6f) * kStepPictures) % kStepPictures
			: is_night(turn) || mood < 0.5f ? kPetLies
			: mood < 0.85f ? kPetSits : kPetStands;
		_AddPet(pet, room->x + (walks ? from + way * gone : to), room->floor,
			0.3f, 0, picture, way, light);
	}
}


void
Scene::_AddHelicopter(const World& world, float part)
{
	const Room* pad = NULL;
	for (const auto& pair : world.Rooms()) {
		if (pair.second.kind == kHelipad)
			pad = &pair.second;
	}
	const float before = world.HelicopterAt(world.Now() - 1);
	const float now = world.HelicopterAt(world.Now());
	if (pad == NULL || now < 0 || before < 0)
		return;
	const float at = before + (now - before) * part;
	// It comes from the right and goes to the left, in a bow.
	const float far = at < 0.3f ? 1 - at / 0.3f
		: at > 0.7f ? (at - 0.7f) / 0.3f : 0;
	const float side = far * far * (3 - 2 * far) * (at < 0.5f ? 160 : -160);
	const float up = 12 * std::min(1.0f, far * 3) + 14 * far;
	const bool turns = at < 0.34f || at > 0.62f;
	const int picture = fHelicopters[turns ? (int)(fTime * 3) & 1 : 2];
	Item item = _Tile(picture, picture, pad->x + side, pad->floor, 12, 1,
		0.45f + 0.55f * fDay);
	const float lift = up * fView.zoom;
	item.to.top -= lift;
	item.to.bottom -= lift;
	const Frame all = { 0, 0, (float)fWidth, (float)fHeight };
	if (_Clip(item, all))
		fMoving.push_back(item);
}


void
Scene::_AddTrains(const World& world, float part)
{
	if (world.CountReady(kHelipad) > 0)
		_AddHelicopter(world, part);
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		const bool tram = room.kind == kTramStop;
		if ((!tram && !is_station(room.kind)) || !room.IsReady())
			continue;
		int cells = room.Cells();
		if (!tram) {
			// Platforms beside each other are one, with one train.
			const auto beside = [&](int x) {
				const Room* const other = world.RoomAt(room.floor, x);
				return other != NULL && is_station(other->kind)
					&& other->IsReady() && other->floor == room.floor ? other->Cells() : 0;
			};
			if (beside(room.x - 1) > 0)
				continue;
			while (const int more = beside(room.x + cells))
				cells += more;
		}
		// A train goes on from where it was in this tick.
		const float before = world.TrainAt(tram ? 149 : -1 + 300);
		const float now = world.TrainAt(tram ? 150 : 300);
		if (now > 500 || before > 500)
			continue;
		float away = before + (now - before) * part;
		// On the second track it goes the other way.
		const Room* const last = world.RoomAt(room.floor,
			room.x + cells - 1);
		if (room.kind == kTrack || (last != NULL && last->kind == kTrack))
			away = -away;
		const int wagons = tram ? 1 : (cells - 6) / 12;
		Frame frame = { 0, fView.Bottom(room.floor + 1, fHeight),
			(float)fWidth, fView.Bottom(room.floor, fHeight) };
		float x = room.x + away + (tram ? 1 : (cells - wagons * 12) / 2);
		if (tram) {
			// It comes from the side where the tower is not, and goes back.
			int left = room.x - 1;
			int right = room.x + room.Cells();
			while (left >= 0 && !world.HasGround(0, left))
				left--;
			while (right < kCells && !world.HasGround(0, right))
				right++;
			const bool fromLeft = left < 0 || (right < kCells
				&& right - room.x < room.x - left);
			x = room.x + 1 + (fromLeft ? -fabsf(away) : fabsf(away));
			if (left >= 0)
				frame.left = fView.Left(left + 1.2f);
			if (right < kCells)
				frame.right = fView.Left(right - 0.2f);
		} else {
			frame.left = fView.Left(room.x);
			frame.right = fView.Left(room.x + cells);
		}
		const int picture = tram ? fTram : fTrain;
		for (int wagon = 0; wagon < wagons; wagon++) {
			Item item = _Tile(picture, picture, x + wagon * 12, room.floor,
				12, 1, tram ? 0.45f + 0.55f * fDay : 1);
			if (_Clip(item, frame))
				fMoving.push_back(item);
		}
	}
}


// #pragma mark - people


void
Scene::Remember(const World& world)
{
	for (const auto& pair : world.People()) {
		const Person& person = pair.second;
		if (person.state == kOutside)
			continue;
		const auto found = fShown.find(pair.first);
		if (found != fShown.end()) {
			found->second.beforeX = person.x;
			found->second.beforeFloor = person.floor;
		}
	}
}


void
Scene::_AddPerson(std::vector<Item>& items, int look, const Pose& pose,
	float light)
{
	const float scale = fView.zoom / kTilePixels;
	const float x = fView.Left(pose.x);
	const float y = fView.Bottom(pose.floor, fHeight)
		- (kSlab * kCos + pose.y * kSin + pose.z * kCos) * fView.zoom;
	if (x < -80 * scale || x > fWidth + 80 * scale || y < 0
		|| y > fHeight + kPersonHeight * scale) {
		return;
	}
	const bool stands = pose.picture < 11 || pose.picture >= kWorksPicture;
	if (fView.zoom > 14 * fScale && pose.low <= 0 && stands) {
		Item shadow;
		shadow.kind = kDrawGlow;
		shadow.color = color_of(20, 18, 24, 120);
		shadow.to = { x - 0.36f * fView.zoom, y - 0.1f * fView.zoom,
			x + 0.36f * fView.zoom, y + 0.09f * fView.zoom };
		items.push_back(shadow);
	}
	Item item;
	item.picture = _Get(fLooks[look]);
	const float low = pose.low * kCos * kTilePixels;
	item.from.left = pose.picture * kPersonWidth;
	item.from.right = item.from.left + kPersonWidth;
	item.from.top = 0;
	item.from.bottom = low > 0 ? kPersonHeight - kPersonFoot - low
		: kPersonHeight;
	const float bottom = y + kPersonFoot * scale;
	item.to = { x - kPersonWidth / 2 * scale,
		bottom - kPersonHeight * scale, x + kPersonWidth / 2 * scale,
		bottom - (kPersonHeight - item.from.bottom) * scale };
	item.mirror = pose.way < 0;
	_Light(item, light);
	items.push_back(item);
}


void
Scene::_AddStaff(const Room& room, float light)
{
	const std::vector<Place>& places = places_of(room);
	for (size_t i = 0; i < places.size(); i++) {
		const Place& place = places[i];
		if (!place.staff)
			continue;
		Pose pose = Pose();
		pose.x = room.x + place.x;
		pose.y = place.y;
		pose.z = place.z;
		pose.floor = room.floor;
		pose.low = place.low;
		pose.way = place.side == 0 ? 1 : place.side == 2 ? 1 : place.side;
		// They do something else now and then.
		const int turn = (int)(fTime / 90 + i * 3 + room.id) % 4;
		Doing doing = place.doing;
		if (doing == kStand && turn == 1)
			doing = kTalk;
		if (doing == kWork && turn == 2)
			doing = kStand;
		if (doing == kStand && turn == 3 && place.side == 0)
			pose.way = -1;
		pose.picture = picture_of(doing);
		_AddPerson(fMoving, staff_look(room, i), pose, light);
	}
}


void
Scene::_AddPeople(World& world, float part, float ticks)
{
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (room.fire == 0 && room.kind != kSecurity
			&& room.kind != kHousekeeping && world.IsOpen(room)
			&& _Sees(room.x, room.floor, room.Cells(), room.Floors())) {
			_AddStaff(room, 1);
		}
	}
	_AddDogWalkers(world, part);
	// Someone is at the desks in the lobbies.
	const int left = std::max(0, (int)fView.x) / 24;
	const int right = std::min(kCells - 1, (int)fView.MetersAt(fWidth)) / 24;
	for (int floor = 0; floor <= 90; floor += 15) {
		for (int i = left; i <= right; i++) {
			const int x = i * 24 + 8;
			bool free = true;
			for (int cell = x; cell < x + 8 && free; cell++) {
				free = world.GroundAt(floor, cell) == kLobby
					&& world.RoomAt(floor, cell) == NULL
					&& world.LiftAt(floor, cell) == NULL;
			}
			if (!free || !_Sees(x, floor, 8, 1))
				continue;
			const Place& place = kLobby0[0];
			Pose pose = Pose();
			pose.x = x + place.x;
			pose.y = place.y;
			pose.low = place.low;
			pose.floor = floor;
			pose.way = (int)(fTime / 150 + i) % 2 ? 1 : -1;
			pose.picture = picture_of((int)(fTime / 110 + i) % 3 == 0
				? kTalk : kStand);
			_AddPerson(fMoving, kWaiterLook, pose, 1);
		}
	}

	// Where they are in the rows for the lifts
	std::unordered_map<int, int> rows;
	const auto is_angry = [&world](int id) {
		const Person* const person = world.FindPerson(id);
		return person != NULL && person->stress > kAngry;
	};
	struct Row {
		int		count;
		float	x;
		int		floor;
	};
	std::vector<Row> angry;
	fWantedRow = 0;
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		for (size_t floor = 0; floor < lift.up.size(); floor++) {
			int number = 0;
			for (const int id : lift.up[floor])
				rows[id] = number++;
			for (const int id : lift.down[floor])
				rows[id] = number++;
			if (number > 1 && (std::any_of(lift.up[floor].begin(),
						lift.up[floor].end(), is_angry)
					|| std::any_of(lift.down[floor].begin(),
						lift.down[floor].end(), is_angry))) {
				// Above the middle of them, as they stand below
				const float away = 1.1f + std::min(number, 24) / 4 * 0.42f;
				const int at = lift.bottom + (int)floor;
				const int cells = lift_type(lift.kind).cells;
				const Row row = { number, world.HasGround(at, lift.x - 2)
					? lift.x - away : lift.x + cells + away, at };
				angry.push_back(row);
			}
		}
	}

	std::set<int> wishing;
	for (const Wish& wish : world.Wishes())
		wishing.insert(wish.person);
	struct Drawn {
		const Person*	person;
		Pose			pose;
		float			light;
	};
	std::vector<Drawn> all;
	for (const auto& pair : world.People()) {
		const Person& person = pair.second;
		if (person.state == kOutside || person.state == kRiding)
			continue;
		Shown& shown = fShown[person.id];
		const bool isNew = shown.seen == 0;
		if (isNew || fabsf(person.floor - shown.beforeFloor) > 1.5f) {
			shown.beforeX = person.x;
			shown.beforeFloor = person.floor;
		}
		Pose pose = Pose();
		pose.x = shown.beforeX + (person.x - shown.beforeX) * part;
		pose.floor = shown.beforeFloor + (person.floor - shown.beforeFloor)
			* part;
		pose.picture = picture_of(kStand);
		// Not all in one line
		pose.y = 0.35f + person.id % 7 * 0.1f;
		float light = 1;
		const int cell = (int)floorf(person.x);
		const Room* const room = person.state == kInside
			? world.FindRoom(person.toRoom) : NULL;
		if (room != NULL) {
			light = _RoomLight(world, *room);
			pose.floor = room->floor;
			const std::vector<Place>& places = places_of(*room);
			const bool sleeps = (is_home(room->kind) || is_hotel(room->kind))
				&& light < 1;
			if (sleeps && fDay < 0.6f) {
				shown.seen = 0;
				continue;
			}
			if (person.place >= 0 && person.place < (int)places.size()) {
				const Place& place = places[person.place];
				pose.x = room->x + place.x;
				pose.y = place.y;
				pose.z = place.z;
				pose.low = place.low;
				pose.way = place.side == 0 || place.side == 2 ? 0
					: place.side;
				Doing doing = place.doing;
				const int turn = (int)(fTime / 120 + person.id) % 5;
				if (doing == kStand && turn == 2)
					doing = kTalk;
				if (doing == kHold && turn == 3)
					doing = kStand;
				pose.picture = picture_of(doing);
			} else {
				pose.x = room->x + 1 + chance_of(person.id, room->id)
					* (room->Cells() - 2);
				pose.y = 0.5f + chance_of(person.id, 4) * 0.8f;
				if ((int)(fTime / 100 + person.id) % 3 == 0)
					pose.picture = picture_of(kTalk);
				if (is_station(room->kind)) {
					pose.y = 3;
					pose.z = kPlatformHigh;
				}
			}
			if (room->kind == kMedical || person.kind != kCleaner)
				light = std::max(light, 0.35f);
			else if (person.room != room->id) {
				// At work
				pose.picture = picture_of((int)(fTime / 40) % 2 ? kWork
					: kBack);
				light = 1;
			}
		} else if (person.state == kClimbing) {
			const Room* const stairs = world.FindRoom(person.link);
			// The steps to a roof are behind a door.
			if (stairs != NULL && is_roof(stairs->kind))
				continue;
			if (stairs != NULL) {
				const float up = within(pose.floor - stairs->floor, 0, 1);
				pose.floor = stairs->floor;
				pose.fixed = true;
				const bool climbs = person.exitFloor > stairs->floor;
				if (stairs->kind == kStairs) {
					const bool second = up > 0.5f;
					const float along = second ? 2 - 2 * up : 2 * up;
					pose.x = stairs->x + 0.8f + 2.4f * along;
					pose.y = second ? 2.8f : 1.3f;
					pose.z = up * kStep;
					pose.way = second == climbs ? -1 : 1;
					pose.picture = (int)(up * 18) % kStepPictures;
				} else {
					pose.x = stairs->x + 0.9f + 4.8f * up;
					pose.y = climbs ? 1.45f : 2.95f;
					pose.z = up * kStep + 0.12f;
					pose.way = climbs ? 1 : -1;
				}
			}
		} else if (person.state == kWaiting) {
			const auto found = rows.find(person.id);
			const int number = found == rows.end() ? 0 : found->second;
			const Lift* const lift = world.FindLift(person.link);
			const int floor = (int)person.floor;
			const float away = 1.1f + std::min(number, 24) / 2 * 0.42f
				+ number % 2 * 0.15f;
			const bool leftSide = lift == NULL
				|| world.HasGround(floor, lift->x - 2);
			pose.x = person.x + (leftSide ? -away : away);
			pose.y = 0.4f + number % 2 * 0.55f;
			pose.way = leftSide ? 1 : -1;
			if ((int)(fTime / 80 + person.id) % 6 == 0)
				pose.picture = picture_of(kHold);
		} else {
			const Room* const at = world.RoomAt((int)person.floor, cell);
			if (at != NULL && is_station(at->kind)
				&& at->floor == (int)person.floor) {
				pose.y = 2.7f + person.id % 5 * 0.1f;
				pose.z = kPlatformHigh;
			}
		}
		const bool outside = pose.floor == 0 && !world.HasGround(0,
			(int)floorf(pose.x));
		if (outside && room == NULL) {
			pose.y = 2.8f + person.id % 6 * 0.14f;
			pose.z = 0.1f;
			light = 0.42f + 0.58f * fDay;
		}

		// They walk to where they should be, at a walking pace.
		const float speed = 0.55f * ticks;
		const float dx = pose.x - shown.x;
		const float dy = pose.y - shown.y;
		const float far = sqrtf(dx * dx + dy * dy);
		// To a balcony goes a way that nobody sees.
		if (isNew || pose.fixed || far > 14 || ticks > 25
			|| fabsf(pose.z - shown.z) > 2
			|| fabsf(pose.floor - shown.floor) > 0.3f) {
			shown.x = pose.x;
			shown.y = pose.y;
			shown.z = pose.z;
		} else if (far > speed || person.state == kWalking) {
			const float step = far <= speed || far < 0.0001f ? 1 : speed / far;
			shown.x += dx * step;
			shown.y += dy * step;
			shown.walked += far * step;
			if (fabsf(dx) > 0.002f)
				shown.way = dx > 0 ? 1 : -1;
			// To a high seat or a platform on the last steps, and down again
			// on the first ones: not through the air.
			if (pose.z < shown.z)
				shown.z = std::max(pose.z, shown.z - speed);
			else if (far < kClimbs)
				shown.z += (pose.z - shown.z) * step;
			const bool child = person.kind == kChild;
			if (far * step > 0.0005f || person.state == kWalking) {
				pose.picture = (int)(shown.walked / (child ? 1.0f : 1.45f)
					* kStepPictures) % kStepPictures;
			} else
				pose.picture = picture_of(kStand);
			pose.low = 0;
			pose.way = shown.way;
		} else {
			shown.x = pose.x;
			shown.y = pose.y;
			shown.z = pose.z;
		}
		if (pose.way == 0)
			pose.way = shown.way == 0 ? 1 : shown.way;
		else
			shown.way = pose.way;
		shown.floor = pose.floor;
		shown.seen = fImage;
		pose.x = shown.x;
		pose.y = shown.y;
		pose.z = shown.z;
		// Who passes the upper part of a high room goes behind it.
		const Room* const high = room != NULL || person.state == kClimbing
			? NULL : world.RoomAt((int)pose.floor, (int)floorf(pose.x));
		const bool behind = high != NULL && high->floor < (int)pose.floor
			&& high->kind != kStairs && high->kind != kEscalator;
		if (!behind && _Sees(pose.x - 1, pose.floor, 2, 2)) {
			const Drawn drawn = { &person, pose, light };
			all.push_back(drawn);
		}
	}
	// Who is in front is drawn last.
	std::stable_sort(all.begin(), all.end(), [](const Drawn& a,
			const Drawn& b) {
		return a.pose.y > b.pose.y;
	});
	for (const Drawn& drawn : all) {
		const Pet* const dog = _DogWith(*drawn.person);
		if (dog != NULL)
			_AddDog(*dog, drawn.pose, drawn.light);
		const size_t before = fMoving.size();
		_AddPerson(fMoving, drawn.person->look, drawn.pose, drawn.light);
		if (fMoving.size() == before)
			continue;
		const Spot spot = { drawn.person->id, fMoving.back().to };
		fSpots.push_back(spot);
		if (wishing.count(drawn.person->id) == 0)
			continue;
		// A sign above the head
		const float size = within(0.2f * fView.zoom, 5 * fScale,
			16 * fScale);
		const float x = (spot.frame.left + spot.frame.right) / 2;
		const float top = fView.Bottom(drawn.pose.floor, fHeight)
			- (kSlab * kCos + drawn.pose.y * kSin + (drawn.pose.z + 1.98f)
				* kCos) * fView.zoom;
		_AddSign(fIdea, x, top - size / 2, size, color_of(238, 176, 32));
	}
	_AddPets(world);
	// One label for lifts beside each other, where two would overlap
	std::sort(angry.begin(), angry.end(), [](const Row& a, const Row& b) {
		return a.floor != b.floor ? a.floor < b.floor : a.x < b.x;
	});
	const float room = kFloorMeters * fView.zoom < 30 * fScale ? 6 * fScale
		: std::max(fRowWide, 90 * fScale) + 6 * fScale;
	for (size_t i = 0; i < angry.size();) {
		Row row = angry[i];
		const float first = row.x;
		while (++i < angry.size() && angry[i].floor == row.floor
			&& fView.Left(angry[i].x) - fView.Left(row.x) < room) {
			row.count += angry[i].count;
			// In the middle of all of them
			row.x = (first + angry[i].x) / 2;
		}
		fLabels.push_back({ row.count, (float)row.x, (int)row.floor });
	}
	if (fImage % 600 == 0) {
		for (auto shown = fShown.begin(); shown != fShown.end();) {
			if (world.FindPerson(shown->first) == NULL
				&& world.FindPet(shown->first) == NULL) {
				shown = fShown.erase(shown);
			} else
				shown++;
		}
	}
}


// #pragma mark - feasts and surprises


void
Scene::_AddCrowd(float x, float cells, int floor, int count, bool sits,
	float light, int seed)
{
	struct Guest {
		int		look;
		Pose	pose;
	};
	std::vector<Guest> guests;
	for (int i = 0; i < count; i++) {
		Guest guest;
		guest.look = (int)(chance_of(i, seed) * 97) % (kAdultLooks
			+ (sits ? 0 : kChildLooks));
		Pose& pose = guest.pose;
		pose = Pose();
		pose.floor = floor;
		const float place = (i + 0.5f + (sits ? 0
			: chance_of(i, seed + 1) - 0.5f)) / count;
		pose.x = x + place * cells;
		if (sits) {
			// At the far side of the table
			pose.y = 3.35f;
			pose.picture = picture_of(kFront);
			pose.way = 1;
		} else {
			pose.y = (floor == 0 ? 1.7f : 0.3f) + chance_of(i, seed + 2);
			pose.z = floor == 0 ? 0.1f : 0;
			// They move a little, and not all at the same time.
			const int turn = (int)(fTime / 70 + chance_of(i, seed + 3) * 40);
			const int doing = turn % 5;
			pose.picture = picture_of(doing == 0 ? kHold
				: doing < 3 ? kTalk : kStand);
			pose.way = chance_of(turn, i + seed) < 0.5f ? -1 : 1;
		}
		guests.push_back(guest);
	}
	std::stable_sort(guests.begin(), guests.end(), [](const Guest& a,
			const Guest& b) {
		return a.pose.y > b.pose.y;
	});
	for (const Guest& guest : guests)
		_AddPerson(fMoving, guest.look, guest.pose, light);
}


void
Scene::_AddFeast(World& world)
{
	const Feast feast = world.FeastNow();
	if (feast == kNoFeast)
		return;
	const int* const picture = fFeasts[feast == kSpringMarket ? 1
		: feast == kSummerParty ? 0 : feast == kHarvestDinner ? 3 : 2];
	const float light = 0.45f + 0.55f * fDay;
	const float kWide = 13;
	if (feast == kSummerParty) {
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			if (room.kind != kRoofGarden || !room.IsReady()
				|| !_Sees(room.x, room.floor, room.Cells(), 2)) {
				continue;
			}
			fMoving.push_back(_Tile(picture[0], picture[1], room.x,
				room.floor, room.Cells(), 2, 1));
			_AddCrowd(room.x + 3.4f, room.Cells() - 4, room.floor, 9, false,
				0.9f, room.id);
		}
		return;
	}
	if (feast == kHarvestDinner) {
		// In the widest free part of the lobby on the street
		int best = 0;
		int from = 0;
		int length = 0;
		for (int x = 0; x <= kCells; x++) {
			if (x < kCells && world.GroundAt(0, x) == kLobby
				&& world.RoomAt(0, x) == NULL
				&& world.LiftAt(0, x) == NULL) {
				length++;
				continue;
			}
			if (length > best) {
				best = length;
				from = x - length;
			}
			length = 0;
		}
		if (best < kWide || !_Sees(from, 0, best, 1))
			return;
		const float x = from + (int)((best - kWide) / 2);
		_AddCrowd(x + 1, kWide - 2, 0, 11, true, 1, 5);
		// One floor high: the picture has room above it.
		fMoving.push_back(_Tile(picture[1], picture[1], x, 0, kWide, 1, 1));
		return;
	}
	// On the street, beside what stands there
	const auto isFree = [&world](int x) {
		for (int cell = x; cell < x + 13; cell++) {
			if (world.HasGround(0, cell) || world.RoomAt(0, cell) != NULL)
				return false;
		}
		return true;
	};
	int left = 0;
	while (left < kCells && !world.HasGround(0, left))
		left++;
	int right = kCells - 1;
	while (right >= 0 && !world.HasGround(0, right))
		right--;
	const int places[] = { left - 15, right + 3 };
	for (int i = 0; i < 2; i++) {
		if (left > right || !isFree(places[i])
			|| !_Sees(places[i], 0, kWide, 2)) {
			continue;
		}
		fMoving.push_back(_Tile(picture[0], picture[1], places[i], 0, kWide,
			2, 1));
		_AddCrowd(places[i] + 0.5f, kWide - 1, 0, 10, false, light, i + 60);
	}
}


void
Scene::_AddCelebration(const World& world)
{
	const int top = world.TopFloor();
	int left = kCells;
	int right = -1;
	for (int x = 0; x < kCells; x++) {
		if (world.HasGround(top, x)) {
			left = std::min(left, x);
			right = x;
		}
	}
	if (right < left)
		return;
	// Beams of light from the roof. They sway a little.
	const float size = std::max(fHeight * 1.1f, 60 * fView.zoom);
	const float base = fView.Bottom(top + 1, fHeight);
	for (int i = 0; i < 4 && base > 0; i++) {
		const float x = fView.Left(left + (right + 1 - left)
			* (0.1f + 0.267f * i)) + sinf(fMoves * 0.02f + i * 1.7f) * 0.02f
			* size;
		Item beam;
		beam.picture = fBeams[i];
		beam.from = { 0, 0, (float)kBeamSize, (float)kBeamSize };
		beam.to = { x - size / 2, base - size, x + size / 2, base };
		beam.alpha = within(1 - fDay, 0.6f, 1);
		const Frame all = { 0, 0, (float)fWidth, (float)fHeight };
		if (_Clip(beam, all))
			fMoving.push_back(beam);
	}
	left = 0;
	while (left < kCells && !world.HasGround(0, left))
		left++;
	right = kCells - 1;
	while (right >= 0 && !world.HasGround(0, right))
		right--;
	const float light = 0.7f + 0.3f * fDay;
	if (_Sees(left - 33, 0, 32, 1))
		_AddCrowd(left - 33, 32, 0, 46, false, light, 70);
	if (_Sees(right + 2, 0, 32, 1))
		_AddCrowd(right + 2, 32, 0, 46, false, light, 71);
}


// What can be seen on some nights only
void
Scene::_AddNight(const World& world)
{
	const float star = world.ShootingStar();
	const float street = fView.Bottom(0, fHeight);
	if (star >= 0 && street > 0) {
		const float wide = 0.3f * fWidth;
		const float x = fWidth * (0.15f + 0.4f * chance_of(world.Day(), 1))
			+ star * wide;
		const float y = std::min(street * 0.5f, fHeight * (0.08f
			+ 0.14f * chance_of(world.Day(), 2))) + star * wide * 0.4f;
		Item spark;
		spark.kind = kDrawGlow;
		spark.color = color_of(255, 250, 225);
		const int kSparks = 40;
		for (int i = 0; i < kSparks; i++) {
			const float along = (float)i / kSparks;
			const float px = x - (1 - along) * 0.09f * fWidth;
			const float py = y - (1 - along) * 0.036f * fWidth;
			// Behind the tower
			if (world.HasGround((int)floorf(fView.FloorAt(py, fHeight)),
					(int)floorf(fView.MetersAt(px)))) {
				continue;
			}
			const float size = (0.6f + 1.9f * along) * fScale;
			spark.alpha = along * std::min(1.0f, (1 - star) * 4);
			spark.to = { px - size, py - size, px + size, py + size };
			fMoving.push_back(spark);
		}
	}

	int floor = 0;
	float x = 0;
	int way = 1;
	if (!world.Ghost(floor, x, &way) || !_Sees(x - 1, floor, 2, 1))
		return;
	Item glow;
	glow.kind = kDrawGlow;
	glow.color = color_of(170, 205, 255, 110);
	const float middle = fView.Left(x);
	const float y = fView.Bottom(floor, fHeight) - 1.3f * fView.zoom;
	const float size = 1.5f * fView.zoom;
	glow.to = { middle - size, y - size, middle + size, y + size };
	fMoving.push_back(glow);
	Pose pose = Pose();
	pose.x = x;
	pose.y = 1.2f;
	pose.z = 0.12f + 0.05f * sinf(fMoves * 0.06f);
	pose.floor = floor;
	pose.low = 0.001f;		// no shadow
	pose.way = way;
	pose.picture = picture_of(kStand);
	const size_t before = fMoving.size();
	_AddPerson(fMoving, 10, pose, 1);
	if (fMoving.size() > before) {
		Item& ghost = fMoving.back();
		ghost.alpha = 0.55f;
		ghost.light[1] = 0.95f;
		ghost.light[2] = 0.85f;
	}
}


void
Scene::Forget()
{
	fCranes.clear();
	fShown.clear();
	fSpots.clear();
	fUnreached.clear();
	fChanges = -1;
}


int
Scene::PersonAt(float left, float top) const
{
	for (size_t i = fSpots.size(); i > 0; i--) {
		const Frame& frame = fSpots[i - 1].frame;
		// The people are narrower than their pictures.
		const float third = (frame.right - frame.left) * 0.32f;
		if (left >= frame.left + third && left < frame.right - third
			&& top >= frame.top && top < frame.bottom) {
			return fSpots[i - 1].person;
		}
	}
	return -1;
}


bool
Scene::PlaceOf(int person, float& x, float& floor) const
{
	const auto found = fShown.find(person);
	if (found == fShown.end() || found->second.seen != fImage)
		return false;
	x = found->second.x;
	floor = found->second.floor;
	return true;
}


// #pragma mark - what happens


void
Scene::_AddFires(const World& world)
{
	const float unit = fView.zoom;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (!_Sees(room.x, room.floor, room.Cells(), room.Floors()))
			continue;
		const float bottom = fView.Bottom(room.floor, fHeight)
			- (kSlab + 0.05f) * unit;
		if (room.state == kVermin) {
			Item bug;
			bug.kind = kDrawGlow;
			bug.size = 4;
			bug.color = color_of(48, 30, 18);
			for (int i = 0; i < 9; i++) {
				const float at = room.x + 0.4f + (room.Cells() - 0.8f)
					* (0.5f + 0.5f * sinf(fMoves * (0.01f + 0.012f
						* chance_of(i, room.id)) + i * 2.1f));
				const float size = std::max(1.0f, 0.05f * unit);
				const float x = fView.Left(at);
				const float y = bottom - chance_of(i, 3) * 0.5f * unit;
				bug.to = { x - size * 1.6f, y - size, x + size * 1.6f,
					y + size };
				fMoving.push_back(bug);
			}
		}
		if (room.fire == 0)
			continue;
		const float strength = within(room.fire / 90.0f, 0.15f, 1);
		Item glow;
		glow.kind = kDrawGlow;
		const float middle = fView.Left(room.x + room.Cells() / 2.0f);
		glow.color = color_of(255, 120, 30, 90);
		glow.to = { middle - room.Cells() * unit * 0.7f,
			bottom - 3.6f * unit, middle + room.Cells() * unit * 0.7f,
			bottom + 1.4f * unit };
		glow.alpha = strength;
		fMoving.push_back(glow);
		const int flames = room.Cells() * 4;
		for (int i = 0; i < flames; i++) {
			const float life = fmodf(fMoves * 0.045f * (1 + chance_of(i, 1))
				+ chance_of(i, 2), 1);
			const float x = fView.Left(room.x + 0.3f + (room.Cells() - 0.6f)
				* chance_of(i, 5)) + sinf(fMoves * 0.1f + i) * 0.08f * unit;
			const float y = bottom - life * (0.7f + 1.5f * strength) * unit;
			const float size = (1 - life * 0.7f) * (0.2f + 0.34f * strength)
				* unit;
			glow.color = color_between(color_of(255, 226, 120, 235),
				color_of(226, 62, 16, 150), life);
			glow.alpha = 1 - life * life;
			glow.to = { x - size * 0.75f, y - size * 1.5f, x + size * 0.75f,
				y + size * 0.8f };
			fMoving.push_back(glow);
			if (i % 3 == 0) {
				const float high = bottom - (1.6f + life * 1.2f) * unit;
				glow.color = color_of(36, 32, 32, 110);
				glow.to = { x - size * 2, high - size * 1.6f, x + size * 2,
					high + size * 1.6f };
				fMoving.push_back(glow);
			}
		}
		if (world.IsFighting()) {
			// Two guards with water
			for (int i = 0; i < 2; i++) {
				Pose pose = Pose();
				pose.x = i == 0 ? room.x - 0.4f : room.x + room.Cells()
					+ 0.4f;
				pose.y = 0.6f;
				pose.floor = room.floor;
				pose.way = i == 0 ? 1 : -1;
				pose.picture = picture_of(kHold);
				_AddPerson(fMoving, kGuardLook, pose, 1);
				for (int j = 0; j < 26; j++) {
					const float life = fmodf(fMoves * 0.09f + j / 26.0f, 1);
					const float x = fView.Left(pose.x + pose.way * (0.5f
						+ life * room.Cells() * 0.5f));
					const float y = bottom - (1.15f + life * 1.3f
						- life * life * 2.3f) * unit;
					const float size = (0.05f + life * 0.16f) * unit;
					glow.color = color_of(214, 234, 250, 150);
					glow.alpha = 1 - life * 0.5f;
					glow.to = { x - size, y - size, x + size, y + size };
					fMoving.push_back(glow);
				}
			}
		}
	}
}


void
Scene::_AddWeather(const World& world)
{
	const Weather weather = world.TheWeather();
	const float street = std::min((float)fHeight, fView.Bottom(0, fHeight));
	// In the last night of the year someone lands on the roof.
	const int night = kDayTicks * 12;
	if (world.Stars() >= 2 && world.Now() % night > night - 220) {
		const float t = (world.Now() % night - night + 220) / 220.0f;
		int middle = 0;
		int count = 0;
		const int top = std::max(0, world.TopFloor());
		for (int x = 0; x < kCells; x++) {
			if (world.HasGround(top, x)) {
				middle += x;
				count++;
			}
		}
		const float across = (t - 0.5f) * 2;
		Item sleigh = _Tile(fSleigh, fSleigh, middle / std::max(1, count) - 5
			+ across * fabsf(across) * 70, top + 1.1f + across * across * 5,
			10, 1, 0.8f);
		fMoving.push_back(sleigh);
	}
	if (weather < kRain || street <= 0 || !fWeather || fCalm)
		return;
	if (weather == kRain && fLightning && fPhoto == kNoPhoto) {
		// One soft flash, and never two within four seconds
		const double now = seconds_now();
		if (now - fFlashed > 4
			&& chance_of((int)(fTime / 40), 77) > 0.86f)
			fFlashed = now;
		const float left = 1 - (float)(now - fFlashed) / 0.35f;
		if (left > 0) {
			Item flash;
			flash.kind = kDrawFill;
			flash.color = flash.color2 = color_of(235, 240, 255,
				(int)(90 * left));
			flash.to = { 0, 0, (float)fWidth, street };
			fMoving.push_back(flash);
		}
	}
	Item drop;
	drop.kind = weather == kRain ? kDrawFill : kDrawGlow;
	drop.size = 3;
	drop.color = drop.color2 = weather == kRain
		? color_of(214, 226, 240, 110) : color_of(255, 255, 255, 230);
	const int count = fWidth * (int)street / (weather == kRain ? 3600 : 5200);
	for (int i = 0; i < count; i++) {
		const float speed = (weather == kRain ? 26 : 3.0f)
			* (0.7f + 0.6f * chance_of(i, 1));
		const float y = fmodf(chance_of(i, 2) * street + fTime * speed,
			street);
		float x = chance_of(i, 3) * fWidth;
		if (weather == kSnow)
			x += sinf(fTime * 0.05f + i) * 12;
		// Not in the tower
		const int floor = (int)floorf(fView.FloorAt(y, fHeight));
		if (world.HasGround(floor, (int)floorf(fView.MetersAt(x))))
			continue;
		if (weather == kRain)
			drop.to = { x, y, x + 1, y + 13 };
		else {
			const float size = 1.2f + 1.6f * chance_of(i, 4);
			drop.to = { x - size, y - size, x + size, y + size };
		}
		fMoving.push_back(drop);
	}
}


void
Scene::SetSigns(const PictureRef& warning, const PictureRef& idea)
{
	fWarning = warning;
	fIdea = idea;
}


// At the left, beside the tower
void
Scene::_AddTitle()
{
	// The sky a little darker, so that the letters stand out by day too
	Item shade;
	shade.kind = kDrawFill;
	shade.color = color_of(10, 16, 44, (int)(90 * fTitle));
	shade.color2 = color_of(10, 16, 44, 0);
	shade.to = { 0, 0, (float)fWidth, roundf(fHeight * 0.55f) };
	fMoving.push_back(shade);

	Item name;
	const float full = 1344;
	const Frame place = TitlePlace(fWidth, fHeight);
	const float width = place.right - place.left;
	name.picture = fShelf.Get(fName, width > 0.6f * full ? 0 : 1);
	if (name.picture == NULL)
		return;
	name.from = { 0, 0, name.picture->width, name.picture->height };
	name.to = place;
	const float away = roundf((1 - fTitle) * width * 0.3f);
	name.to.left -= away;
	name.to.right -= away;
	name.alpha = fTitle;
	fMoving.push_back(name);
}


Frame
Scene::TitlePlace(int width, int height)
{
	const float wide = roundf(std::min(0.42f * width, 1.15f * height));
	Frame place;
	place.left = roundf(0.035f * width);
	place.right = place.left + wide;
	place.top = roundf(0.13f * height);
	place.bottom = place.top + roundf(wide * 480 / 1344);
	return place;
}


void
Scene::SetRow(int count, const PictureRef& label)
{
	// A picture for each number that there was
	if (fRows.size() > 200)
		fRows.clear();
	fRows[count] = label;
	if (label != NULL)
		fRowWide = std::max(fRowWide, (float)label->width);
}


void
Scene::_AddRow(int count, float x, int floor)
{
	if (!_Sees(x - 6, floor, 12, 1) || fTitle > 0 || fPhoto != kNoPhoto)
		return;
	const float middle = fView.Left(x);
	const float top = fView.Bottom(floor, fHeight)
		- (kSlab * kCos + 0.4f * kSin + 1.98f * kCos) * fView.zoom;
	// From far away the words would hide the floor.
	if (kFloorMeters * fView.zoom < 30 * fScale) {
		const float size = 5 * fScale;
		_AddSign(PictureRef(), middle, top - size, size,
			color_of(214, 56, 44));
		return;
	}
	const auto found = fRows.find(count);
	if (found == fRows.end()) {
		fWantedRow = count;
		return;
	}
	if (found->second == NULL)
		return;
	Item label;
	label.picture = found->second;
	label.from = { 0, 0, label.picture->width, label.picture->height };
	label.to.left = roundf(middle - label.picture->width / 2);
	label.to.top = roundf(top - label.picture->height - 2 * fScale);
	label.to.right = label.to.left + label.picture->width;
	label.to.bottom = label.to.top + label.picture->height;
	fMoving.push_back(label);
}


// Over the tints of the views, the evening and the mark of a tool
void
Scene::_AddLabels()
{
	for (const Label& label : fLabels)
		_AddRow(label.count, label.x, label.floor);
}


// `size` is half of its width.
void
Scene::_AddSign(const PictureRef& picture, float x, float y, float size,
	uint32_t color)
{
	if (fTitle > 0 || fPhoto != kNoPhoto)
		return;
	// One is enough for people who stand close together.
	for (const auto& other : fSigns) {
		if (fabsf(other.first - x) < 2.4f * size
			&& fabsf(other.second - y) < 1.2f * size) {
			return;
		}
	}
	fSigns.push_back({ x, y });
	Item sign;
	if (picture == NULL) {
		sign.kind = kDrawGlow;
		sign.size = 6;
		sign.color = color_of(255, 255, 255, 230);
		sign.to = { x - size * 1.3f, y - size * 1.3f, x + size * 1.3f,
			y + size * 1.3f };
		fMoving.push_back(sign);
		sign.color = color;
		sign.to = { x - size, y - size, x + size, y + size };
		fMoving.push_back(sign);
		return;
	}
	// Whole pixels, so that it is as sharp as on a button
	sign.picture = picture;
	sign.from = { 0, 0, picture->width, picture->height };
	size = roundf(2 * size);
	sign.to.left = roundf(x - size / 2);
	sign.to.top = roundf(y - size / 2);
	sign.to.right = sign.to.left + size;
	sign.to.bottom = sign.to.top + size;
	fMoving.push_back(sign);
}


uint32_t
overlay_color(const World& world, const Room& room, Shows shows)
{
	static const uint32_t kRents[] = { color_of(70, 150, 214, 150),
		color_of(80, 176, 104, 150), color_of(236, 178, 48, 150),
		color_of(210, 74, 52, 150) };
	const bool lets = is_home(room.kind) || is_hotel(room.kind)
		|| room.kind == kOffice;
	if (shows == kShowRent && (lets || has_price(room.kind)))
		return kRents[room.rent];
	if (shows != kShowMood || !lets)
		return 0;
	if (room.state == kEmpty)
		return 0;
	if (room.state == kDirty)
		return color_of(70, 150, 214, 160);
	const float mood = world.Quality(room, NULL, NULL);
	const uint32_t middle = color_of(236, 178, 48, 160);
	return mood < 0.55f ? color_between(color_of(210, 60, 44, 160), middle,
			within((mood - 0.2f) / 0.35f, 0, 1))
		: color_between(middle, color_of(70, 176, 96, 160),
			within((mood - 0.55f) / 0.2f, 0, 1));
}


uint32_t
wait_color(const World& world, int floor)
{
	// In ticks: 20 minutes, and an hour of the game
	const float wait = world.WaitAt(floor);
	return wait < 50 ? color_of(70, 176, 96, 120)
		: wait < 150 ? color_of(236, 178, 48, 130)
		: color_of(210, 60, 44, 140);
}


void
Scene::SetShown(bool nights, bool weather, bool lightning, bool amounts,
	bool calm)
{
	fNights = nights;
	fWeather = weather;
	fLightning = lightning;
	fShowsAmounts = amounts;
	fCalm = calm;
	fPaid.clear();
}


void
Scene::SetAmount(int64_t money, const PictureRef& label)
{
	// Not a picture for every amount of a year
	if (fAmounts.size() >= 200)
		fAmounts.clear();
	fAmounts[money] = label;
}


void
Scene::_AddAmounts(const World& world)
{
	fWantedAmount = 0;
	if (!fShowsAmounts || fTitle > 0 || fPhoto != kNoPhoto
		|| kFloorMeters * fView.zoom < 30 * fScale) {
		fPaid.clear();
		return;
	}
	static const double kLasts = 1.4;
	const double now = seconds_now();
	int shows = 0;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (!World::NeedsCustomers(room.kind)
			|| !_Sees(room.x, room.floor, room.Cells(), room.Floors())) {
			continue;
		}
		const auto found = fPaid.find(room.id);
		if (found == fPaid.end() || found->second.image < fImage - 1
			|| room.earned < found->second.earned) {
			// It just came into view, or a season began.
			fPaid[room.id] = { room.earned, 0, 0, fImage };
			continue;
		}
		Paid& paid = found->second;
		paid.image = fImage;
		if (paid.shows > 0 && now - paid.since >= kLasts)
			paid.shows = 0;
		if (paid.shows == 0 && room.earned > paid.earned && shows < 12) {
			paid.shows = room.earned - paid.earned;
			paid.earned = room.earned;
			paid.since = now;
		}
		if (paid.shows == 0)
			continue;
		shows++;
		const auto label = fAmounts.find(paid.shows);
		if (label == fAmounts.end()) {
			fWantedAmount = paid.shows;
			continue;
		}
		if (label->second == NULL)
			continue;
		const float part = (float)((now - paid.since) / kLasts);
		Item item;
		item.picture = label->second;
		item.from = { 0, 0, item.picture->width, item.picture->height };
		item.alpha = part < 0.7f ? 1 : (1 - part) / 0.3f;
		item.to.left = roundf(fView.Left(room.x + room.Cells() / 2.0f)
			- item.picture->width / 2);
		item.to.top = roundf(fView.Bottom(room.floor + room.Floors(), fHeight)
			+ (fCalm ? 4 : 16 * (1 - part)) * fScale);
		item.to.right = item.to.left + item.picture->width;
		item.to.bottom = item.to.top + item.picture->height;
		fMoving.push_back(item);
	}
}


void
Scene::_AddWaits(const World& world)
{
	const int lowest = std::max(kLowestFloor, (int)floorf(fView.floor));
	const int highest = std::min(kHighestFloor,
		(int)floorf(fView.FloorAt(0, fHeight)));
	Item mark;
	mark.kind = kDrawFill;
	for (int floor = lowest; floor <= highest; floor++) {
		mark.color = mark.color2 = wait_color(world, floor);
		for (int x = 0; x < kCells;) {
			const int from = x;
			while (x < kCells && world.HasGround(floor, x))
				x++;
			if (x == from) {
				x++;
				continue;
			}
			mark.to = { std::max(0.0f, fView.Left(from)),
				fView.Bottom(floor + 1, fHeight) + 1,
				std::min((float)fWidth, fView.Left(x)),
				fView.Bottom(floor, fHeight) - 1 };
			if (mark.to.left < mark.to.right)
				fMoving.push_back(mark);
		}
	}
}


// A blue place with a white line of dashes round it
void
Scene::_AddSpot(const GuideSpot& spot)
{
	if (spot.cells <= 0)
		return;
	const Frame at = { fView.Left(spot.x), fView.Bottom(spot.top + 1, fHeight),
		fView.Left(spot.x + spot.cells), fView.Bottom(spot.floor, fHeight) };
	Item item;
	item.kind = kDrawFill;
	item.color = item.color2 = color_of(0, 110, 230, 110);
	item.to = at;
	fMoving.push_back(item);
	item.color = item.color2 = color_of(255, 255, 255);
	const float line = roundf(2 * fScale);
	const float dash = roundf(6 * fScale);
	const float step = dash + roundf(4 * fScale);
	for (float x = at.left + std::max(0.0f, floorf(-at.left / step)) * step;
			x < std::min(at.right, (float)fWidth); x += step) {
		const float end = std::min(x + dash, at.right);
		item.to = { x, at.top, end, at.top + line };
		fMoving.push_back(item);
		item.to = { x, at.bottom - line, end, at.bottom };
		fMoving.push_back(item);
	}
	for (float y = at.top + std::max(0.0f, floorf(-at.top / step)) * step;
			y < std::min(at.bottom, (float)fHeight); y += step) {
		const float end = std::min(y + dash, at.bottom);
		item.to = { at.left, y, at.left + line, end };
		fMoving.push_back(item);
		item.to = { at.right - line, y, at.right, end };
		fMoving.push_back(item);
	}
}


void
Scene::_AddHand(const World& world, const Hand& hand)
{
	_AddSpot(hand.spot);
	// The point of the panel that explains it, a row at a time
	const int rows = (int)fabsf(hand.tipHeight);
	for (int i = 0; i < rows; i++) {
		Item row;
		row.kind = kDrawFill;
		row.color = row.color2 = hand.tipColor;
		const float half = rows - i;
		const float y = hand.tipHeight > 0 ? hand.tipY + i
			: hand.tipY - i - 1;
		row.to = { hand.tipX - half, y, hand.tipX + half, y + 1 };
		fMoving.push_back(row);
	}
	Item mark;
	mark.kind = kDrawFill;
	if (hand.shows == kShowWait)
		_AddWaits(world);
	else if (hand.shows != kShowAll) {
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			if (!_Sees(room.x, room.floor, room.Cells(), room.Floors()))
				continue;
			mark.color = overlay_color(world, room, hand.shows);
			if (mark.color == 0)
				mark.color = color_of(40, 44, 56, 110);
			mark.color2 = mark.color;
			mark.to = { fView.Left(room.x) + 1,
				fView.Bottom(room.floor + room.Floors(), fHeight) + 1,
				fView.Left(room.x + room.Cells()) - 1,
				fView.Bottom(room.floor, fHeight) - 1 };
			fMoving.push_back(mark);
		}
	}

	// Rooms that cannot be reached, and shops with too few customers
	std::set<int> signs(fUnreached);
	for (const auto& pair : world.Rooms()) {
		if (world.IsSlow(pair.second))
			signs.insert(pair.first);
	}
	for (const int id : signs) {
		const Room* const room = world.FindRoom(id);
		if (room == NULL || !_Sees(room->x, room->floor, room->Cells(),
				room->Floors())) {
			continue;
		}
		// Not larger than the icon was made
		const float size = within(0.6f * fView.zoom, 8 * fScale,
			fWarning != NULL ? fWarning->width / 2 : 24 * fScale);
		const float x = fView.Left(room->x + room->Cells() / 2.0f);
		const float y = fView.Bottom(room->floor + 0.55f, fHeight);
		_AddSign(fWarning, x, y, size, color_of(238, 170, 24));
	}
	// A lift that stands still: in the middle of what can be seen of it
	const Lift* const broken = world.FindLift(world.BrokenLift());
	if (broken != NULL) {
		const int cells = lift_type(broken->kind).cells;
		const float top = std::max(0.0f, fView.Bottom(broken->top + 1,
			fHeight));
		const float bottom = std::min((float)fHeight,
			fView.Bottom(broken->bottom, fHeight));
		if (top < bottom && _Sees(broken->x, broken->bottom, cells,
				broken->top + 1 - broken->bottom)) {
			_AddSign(fWarning, fView.Left(broken->x + cells / 2.0f),
				(top + bottom) / 2, within(0.6f * fView.zoom, 8 * fScale,
					fWarning != NULL ? fWarning->width / 2 : 24 * fScale),
				color_of(238, 170, 24));
		}
	}

	Item frame;
	frame.kind = kDrawFrame;
	const float line = roundf(2 * fScale);
	frame.size = line;
	frame.color = color_of(255, 255, 255);
	const Room* const room = world.FindRoom(hand.room);
	const Lift* const lift = world.FindLift(hand.lift);
	if (room != NULL) {
		frame.to = { fView.Left(room->x),
			fView.Bottom(room->floor + room->Floors(), fHeight),
			fView.Left(room->x + room->Cells()),
			fView.Bottom(room->floor, fHeight) };
	} else if (lift != NULL) {
		frame.to = { fView.Left(lift->x),
			fView.Bottom(lift->top + 1, fHeight),
			fView.Left(lift->x + lift_type(lift->kind).cells),
			fView.Bottom(lift->bottom, fHeight) };
	}
	if (room != NULL || lift != NULL) {
		Item outer(frame);
		outer.color = color_of(20, 90, 190);
		outer.to.left -= line;
		outer.to.top -= line;
		outer.to.right += line;
		outer.to.bottom += line;
		fMoving.push_back(outer);
		fMoving.push_back(frame);
	}
	for (const Spot& spot : fSpots) {
		if (spot.person != hand.person)
			continue;
		const float x = (spot.frame.left + spot.frame.right) / 2;
		const float size = std::max(4 * fScale, 0.13f * fView.zoom);
		const float y = spot.frame.top - size + (spot.frame.bottom
			- spot.frame.top) * 0.02f;
		_AddSign(PictureRef(), x, y, size, color_of(28, 110, 220));
		break;
	}

	// Where a room that is moved still is
	const Room* const moved = world.FindRoom(hand.moves);
	if (moved != NULL) {
		frame.color = color_of(255, 255, 255);
		frame.to = { fView.Left(moved->x),
			fView.Bottom(moved->floor + moved->Floors(), fHeight),
			fView.Left(moved->x + moved->Cells()),
			fView.Bottom(moved->floor, fHeight) };
		mark.color = mark.color2 = color_of(20, 24, 32, 153);
		mark.to = frame.to;
		fMoving.push_back(mark);
		fMoving.push_back(frame);
	}

	if (!hand.builds && !hand.removes && !hand.points)
		return;
	const bool wrong = hand.removes || !hand.allowed;
	const uint32_t color = hand.points ? color_of(255, 255, 255)
		: hand.contrast ? wrong ? color_of(255, 90, 70)
			: color_of(255, 216, 0)
		: wrong ? color_of(224, 64, 48) : color_of(70, 190, 110);
	const int floors = hand.top - hand.floor + 1;
	if (hand.builds) {
		std::vector<Item> ghost;
		if (hand.buildsLift) {
			const int shaft = fShafts[hand.kind];
			for (int floor = hand.floor; floor <= hand.top; floor++) {
				if (_Sees(hand.x, floor, hand.cells, 1)) {
					ghost.push_back(_Tile(shaft, shaft, hand.x, floor,
						hand.cells, 1, 1));
				}
			}
		} else {
			const Pictures& look = moved != NULL ? _PicturesOf(*moved)
				: fRooms[hand.kind][std::max(0, hand.look)];
			const int* const pictures = is_seasonal((RoomKind)hand.kind)
				? look.seasons[world.TheSeason()] : look.usual;
			const int wide = is_ground((RoomKind)hand.kind) ? 8 : hand.cells;
			for (int at = 0; at < hand.cells; at += wide) {
				ghost.push_back(_Tile(pictures[0], pictures[1], hand.x + at,
					hand.floor, std::min(wide, hand.cells - at), floors, 1));
			}
		}
		for (Item& item : ghost) {
			item.alpha = 0.72f;
			if (!hand.allowed)
				item.light[0] = item.light[1] = 0.55f;
			fMoving.push_back(item);
		}
	}
	frame.color = color;
	frame.to = { fView.Left(hand.x), fView.Bottom(hand.top + 1, fHeight),
		fView.Left(hand.x + hand.cells), fView.Bottom(hand.floor, fHeight) };
	if (hand.removes || (hand.contrast && !hand.points)) {
		mark.color = mark.color2 = (color & 0xffffff) | 0x60000000;
		mark.to = frame.to;
		fMoving.push_back(mark);
	}
	if (hand.contrast) {
		// Black outside, so that it is seen on anything
		frame.size = 2 * line;
		Item outer(frame);
		outer.color = color_of(0, 0, 0);
		outer.size = line;
		outer.to.left -= line;
		outer.to.top -= line;
		outer.to.right += line;
		outer.to.bottom += line;
		fMoving.push_back(outer);
	}
	fMoving.push_back(frame);
}


void
Scene::Build(World& world, const View& view, int width, int height,
	float part, float ticks, const Hand& hand)
{
	fView = view;
	// On whole pixels, so that nothing trembles while it moves
	fView.x = roundf(view.x * view.zoom) / view.zoom;
	fView.floor = roundf(view.floor * kFloorMeters * view.zoom)
		/ kFloorMeters / view.zoom;
	fWidth = width;
	fHeight = height;
	fFinest = std::max(0, (int)floorf(log2f(kTilePixels / view.zoom)
		+ 0.35f));
	fDay = fPhoto == kPhotoDay ? 1 : fPhoto == kPhotoEvening ? 0.125f
		: fNights ? Daylight(world.Minute(), world.TheSeason()) : 1;
	fTime = world.Now() + part;
	fMoves = fCalm ? 0 : fTime;
	fImage++;
	fShelf.Tidy();
	fStill.clear();
	fMoving.clear();
	fSpots.clear();
	fWalked.clear();
	for (const auto& pair : world.Pets()) {
		if (pair.second.out)
			fWalked.emplace(pair.second.person, world.FindPet(pair.first));
	}
	fSigns.clear();
	fLabels.clear();
	_AddSky(world);
	_AddGround(world);
	_AddRooms(world);
	_AddWorks(world, part, ticks);
	_AddLifts(world, part);
	_AddPeople(world, part, ticks);
	_AddTrains(world, part);
	if (fTitle <= 0) {
		_AddFeast(world);
		if (world.Celebrates())
			_AddCelebration(world);
	}
	_AddNight(world);
	_AddFires(world);
	_AddWeather(world);
	_AddAmounts(world);
	if (fPhoto == kNoPhoto)
		_AddHand(world, hand);
	_AddLabels();
	if (fTitle > 0)
		_AddTitle();
}


void
Scene::Draw(Canvas& canvas, uint32_t* pixels, int pixelsPerRow)
{
	const bool same = fLayerWidth == fWidth && fLayerHeight == fHeight
		&& fBefore.size() == fStill.size();
	fLayer.resize((size_t)fWidth * fHeight);
	fLayerWidth = fWidth;
	fLayerHeight = fHeight;
	canvas.SetTarget(&fLayer[0], fWidth, fHeight, fWidth);
	std::vector<Frame> changed;
	float area = 0;
	if (same) {
		for (size_t i = 0; i < fStill.size() && area < fWidth * fHeight / 3;
				i++) {
			if (fStill[i] == fBefore[i])
				continue;
			const Frame& a = fStill[i].to;
			const Frame& b = fBefore[i].to;
			const Frame both = {
				floorf(within(std::min(a.left, b.left) - 1, 0, fWidth)),
				floorf(within(std::min(a.top, b.top) - 1, 0, fHeight)),
				ceilf(within(std::max(a.right, b.right) + 1, 0, fWidth)),
				ceilf(within(std::max(a.bottom, b.bottom) + 1, 0, fHeight))
			};
			changed.push_back(both);
			area += (both.right - both.left) * (both.bottom - both.top);
		}
	}
	if (!same || area >= fWidth * fHeight / 3)
		canvas.DrawAll(fStill);
	else {
		for (const Frame& frame : changed)
			canvas.Draw(fStill, frame);
	}
	fBefore = fStill;

	const int kRows = 64;
	canvas.Run((fHeight + kRows - 1) / kRows, [&](int band) {
		for (int y = band * kRows; y < std::min(fHeight, (band + 1) * kRows);
				y++) {
			memcpy(pixels + (size_t)y * pixelsPerRow,
				&fLayer[(size_t)y * fWidth], fWidth * 4);
		}
	});
	canvas.SetTarget(pixels, fWidth, fHeight, pixelsPerRow);
	canvas.DrawAll(fMoving);
}
