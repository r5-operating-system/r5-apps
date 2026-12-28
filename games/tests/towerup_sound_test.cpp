/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to hear in TowerUp, the mixer, and the portraits of people.
 * Run by run.sh.
 */


#include "../towerup/Atmosphere.h"
#include "../towerup/Chase.h"
#include "../towerup/DemoTower.h"
#include "../towerup/Mixer.h"
#include "../towerup/People.h"
#include "../towerup/Shelf.h"

#include <algorithm>
#include <math.h>
#include <memory>
#include <set>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define CHECK(what) \
	do { \
		if (!(what)) { \
			printf("line %d: %s\n", __LINE__, #what); \
			exit(1); \
		} \
	} while (false)


static Wave
constant(int count, int rate, int16_t value)
{
	Wave wave;
	wave.rate = rate;
	wave.samples.assign(count, value);
	return wave;
}


static void
test_mixer()
{
	Mixer mixer(44100);
	const int round = mixer.Add(constant(1000, 22050, 16384));
	const int once = mixer.Add(constant(441, 44100, 8192));
	mixer.Add(Wave());		// a file that is missing
	std::vector<float> out(2 * 4410);
	mixer.Fill(out.data(), 4410);
	CHECK(*std::max_element(out.begin(), out.end()) == 0);
	CHECK(mixer.IsSilent());

	// It comes up without a jump, and goes round without a gap.
	mixer.SetLoud(round, 0.5f);
	mixer.SetLoud(2, 1);
	CHECK(!mixer.IsSilent());
	float before = 0;
	for (int i = 0; i < 40; i++) {
		mixer.Fill(out.data(), 4410);
		for (size_t j = 0; j < out.size(); j += 2) {
			CHECK(out[j] >= before - 0.00001f && out[j] - before < 0.001f);
			before = out[j];
		}
	}
	CHECK(fabsf(before - 0.25f) < 0.001f);

	// Once, at the left
	mixer.Play(once, 1, -1);
	mixer.Fill(out.data(), 4410);
	CHECK(fabsf(out[2 * 200] - 0.5f) < 0.002f);
	CHECK(fabsf(out[2 * 200 + 1] - 0.25f) < 0.002f);
	CHECK(fabsf(out[2 * 1000] - 0.25f) < 0.002f);

	// Too loud together: still below the edge
	for (int i = 0; i < 20; i++)
		mixer.Play(once, 3, 0);
	mixer.Fill(out.data(), 441);
	for (int i = 0; i < 2 * 441; i++)
		CHECK(fabsf(out[i]) <= 1);
	// It is not silent before it has faded away.
	mixer.SetLoud(round, 0);
	mixer.SetLoud(2, 0);
	CHECK(!mixer.IsSilent());
	mixer.Fill(out.data(), 44);
	CHECK(!mixer.IsSilent());
	for (int i = 0; i < 60; i++)
		mixer.Fill(out.data(), 4410);
	CHECK(out[0] == 0 && mixer.IsSilent());

	// For a player with twice the rate a sound has twice the samples.
	mixer.SetRate(88200);
	mixer.Play(once, 1, 0);
	mixer.Fill(out.data(), 1000);
	CHECK(out[2 * 860] > 0.1f && out[2 * 900] == 0);
}


static void
test_files()
{
	std::vector<uint8_t> file = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A',
		'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0, 0x22, 0x56,
		0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 8, 0, 0, 0, 1, 0,
		255, 255, 2, 0, 254, 255 };
	Wave wave;
	CHECK(read_wave(file, wave));
	CHECK(wave.channels == 2 && wave.rate == 22050);
	CHECK(wave.samples == std::vector<int16_t>({ 1, -1, 2, -2 }));
	// Every shorter file, and every other byte, without a crash
	for (size_t i = 0; i < file.size(); i++) {
		CHECK(!read_wave(std::vector<uint8_t>(file.begin(),
			file.begin() + i), wave));
		for (int value = 0; value < 256; value++) {
			std::vector<uint8_t> other(file);
			other[i] = value;
			read_wave(other, wave);
		}
	}
}


static void
test_places()
{
	const std::unique_ptr<World> demo(make_demo_tower());
	World& world = *demo;
	CHECK(world.TopFloor() >= kDemoTop);
	CHECK(world.Population() > 150);
	const View lobby = { 90, 92, -0.5f };
	const View far = { 8, 10, -2 };
	const View sky = { 40, 60, 130 };
	const View under = { 40, 66, -7 };
	const auto hear = [&world](const View& view, bool title = false) {
		return listen(world, view, 1360, 840, title, world.Now());
	};

	// It begins in the evening.
	Atmosphere what = hear(far, true);
	CHECK(what.loud[kEveningMusic] > 0.5f && what.loud[kMorningMusic] == 0);

	int crowds = 0;
	int mornings = 0;
	int nights = 0;
	int rides = 0;
	int gardens = 0;
	float train = 0;
	int last = world.Now();
	for (int i = 0; i < kDayTicks * 2; i++) {
		world.Tick();
		if (i % 3 != 0)
			continue;
		for (const auto& pair : world.Rooms()) {
			if (pair.second.kind == kRoofGarden)
				gardens += pair.second.inside.size();
		}
		what = listen(world, lobby, 1360, 840, false, last);
		last = world.Now();
		for (int j = 0; j < kSoundings; j++)
			CHECK(what.loud[j] >= 0 && what.loud[j] <= 1);
		crowds += what.loud[kCrowdSound] > 0.2f;
		rides += what.opened;
		CHECK(fabsf(what.side) <= 1);
		what = hear(far);
		// One piece at a time
		CHECK((what.loud[kEveningMusic] > 0)
			!= (what.loud[kMorningMusic] > 0));
		mornings += what.loud[kMorningMusic] > 0;
		nights += what.loud[kNightSound] > 0.1f;
		CHECK(hear(sky).loud[kCitySound] < 0.25f);
		CHECK(hear(under).loud[kWindSound] == 0
			&& hear(under).loud[kNightSound] == 0);
		CHECK(hear(sky).loud[kCrowdSound] == 0);
		train = std::max(train, hear(under).loud[kTrainSound]);
	}
	CHECK(crowds > 50 && rides > 20 && mornings > 200 && nights > 100);
	CHECK(gardens > 100);		// by the steps to the roof
	CHECK(train == 0);		// it has no metro
	CHECK(hear(sky).loud[kWindSound] > 0.3f);

	// Builders are heard as long as they are there, and best from near.
	CHECK(hear(lobby).loud[kWorksSound] == 0);
	world.SetMoney(100000000);
	for (int floor = -4; floor >= -6; floor--)
		world.BuildGround(kFloor, floor, 68, 72);
	CHECK(world.Build(kShop, -4, 68) == kBuilt);
	const View works = { 80, 67, -4.5f };
	CHECK(hear(works).loud[kWorksSound] > 0.35f
		&& hear(sky).loud[kWorksSound] < 0.05f);
	for (int i = 0; i <= World::BuildTicks(kShop); i++)
		world.Tick();
	CHECK(hear(works).loud[kWorksSound] == 0);
	CHECK(world.Remove(-4, 68));

	// The disco, the concert and the fountain, each from near
	const auto loudest = [&world](RoomKind kind, Sounding sound, bool all) {
		int id = -1;
		for (const auto& pair : world.Rooms()) {
			if (pair.second.kind == kind && id < 0)
				id = pair.first;
		}
		const Room* const room = world.FindRoom(id);
		CHECK(room != NULL);
		const View near = { 80, room->x - 1.0f, room->floor - 0.5f };
		float most = 0;
		float least = 1;
		for (int i = 0; i < kDayTicks; i++) {
			world.Tick();
			if (i % 20 != 0)
				continue;
			const float loud = listen(world, near, 1360, 840, false,
				world.Now()).loud[sound];
			most = std::max(most, loud);
			least = std::min(least, loud);
		}
		return all ? least : most - least;
	};
	for (const auto& pair : world.Rooms()) {
		if (pair.second.kind == kTheater)
			CHECK(world.ShowPlay(pair.first, true));
	}
	CHECK(loudest(kDisco, kDanceMusic, false) > 0.3f);
	CHECK(loudest(kTheater, kStageMusic, false) > 0.3f);
	CHECK(loudest(kLobbyArt, kWaterSound, true) > 0.2f);
	CHECK(hear(sky).loud[kDanceMusic] < 0.02f);

	// With one: the train comes and goes, loudest from near.
	CHECK(world.Build(kMetro, -6, 68) == kBuilt);
	for (int i = 0; i <= World::BuildTicks(kMetro); i++) {
		CHECK(hear(under).loud[kTrainSound] == 0);
		world.Tick();
	}
	float quiet = 1;
	float away = 0;
	for (int i = 0; i < 600; i++) {
		world.Tick();
		const float loud = hear(under).loud[kTrainSound];
		train = std::max(train, loud);
		quiet = std::min(quiet, loud);
		away = std::max(away, hear(sky).loud[kTrainSound]);
	}
	CHECK(train > 0.2f && quiet == 0 && away < 0.01f);

	// The gates are heard when a train has come, water while a spa is open.
	CHECK(world.Build(kStationHall, -4, 68) == kBuilt);
	for (int i = 0; i <= World::BuildTicks(kStationHall); i++)
		world.Tick();
	CHECK(world.Remove(0, kDemoLeft + 22));		// the fountain
	const View hall = { 40, 66, -5 };
	float gates = 0;
	quiet = 1;
	CHECK(hear(hall).loud[kWaterSound] == 0);
	for (int i = 0; i < 600; i++) {
		world.Tick();
		const float loud = hear(hall).loud[kGateSound];
		gates = std::max(gates, loud);
		quiet = std::min(quiet, loud);
	}
	CHECK(gates > 0.1f && quiet == 0);
	CHECK(world.Build(kSpa, -4, 98) == kBuilt);
	const View pool = { 40, 90, -5 };
	int hours = 0;
	for (int i = 0; i < kDayTicks; i += 25) {
		for (int j = 0; j < 25; j++)
			world.Tick();
		const bool open = world.IsOpen(*world.RoomAt(-4, 98));
		CHECK((hear(pool).loud[kWaterSound] > 0.1f) == open);
		hours += open;
	}
	CHECK(hours > 20 && hours < kDayTicks / 25);
}


// Everyone has a head in the portrait, however tall, in both sizes of the
// sheet: on a page, in a list and in a shape that is higher than it is wide.
static void
test_portraits()
{
	for (const int scale : { 0, 2 }) {
		const int width = (192 * kPictures) >> scale;
		const int height = 272 >> scale;
		const int one = width / kPictures;
		for (int head = 40 >> scale; head < 120 >> scale; head++) {
			// The others are lower or higher, and must not count.
			std::vector<uint32_t> pixels(width * height, 0);
			for (int pose = 0; pose < kPictures; pose++) {
				const int top = pose == picture_of(kStand) ? head
					: pose % 2 == 0 ? 2 : height - 10;
				for (int y = top; y < height; y++) {
					for (int x = one / 3; x < one * 2 / 3; x++)
						pixels[y * width + pose * one + x] = 0xff808080;
				}
			}
			const PictureRef sheet = make_picture(pixels.data(), width, height,
				width * 4, true, scale, 0);
			for (const float shape : { 289.0f / 104, 1.0f, 0.5f, 6.0f }) {
				const Frame frame = portrait_frame(*sheet, shape);
				const float wide = frame.right - frame.left;
				const float high = frame.bottom - frame.top;
				CHECK(fabsf(wide / high - shape) < 0.01f);
				CHECK(frame.left >= 192 * picture_of(kStand) - 0.01f);
				CHECK(frame.right <= 192 * (picture_of(kStand) + 1) + 0.01f);
				const float top = (float)(head << scale);
				CHECK(top > frame.top && top < frame.top + high / 4);
				CHECK(frame.bottom <= 272);
			}
		}
	}
}


// How far the middle of the view is from someone, in meters
static float
distance(const View& view, float x, float floor)
{
	return hypotf(view.x + 640 / view.zoom - x, (view.floor + 400 / view.zoom
		/ kFloorMeters - floor - 0.4f) * kFloorMeters);
}


// The view comes to a person from far away and stays there: while he or she
// walks, rides and is in a room, at each zoom that it may begin with.
static void
test_chase()
{
	const std::unique_ptr<World> demo(make_demo_tower());
	World& world = *demo;
	// Until someone goes with a lift
	int who = -1;
	for (int i = 0; i < kDayTicks && who < 0; i++) {
		world.Tick();
		for (const auto& pair : world.People()) {
			if (pair.second.state == kWaiting && who < 0)
				who = pair.first;
		}
	}
	CHECK(who >= 0);
	const float near = 1 - expf(-12 / 60.0f);
	for (const float zoom : { 8.0f, 39.0f, 40.0f, 200.0f }) {
		View view = { zoom, 20, 90 };
		Chase chase;
		chase.Start(zoom, 1);
		float x;
		float floor;
		CHECK(place_in(world, who, x, floor));
		CHECK(distance(view, x, floor) > 100);
		// Two seconds of 60 images
		for (int i = 0; i < 120; i++)
			chase.Step(view, x, floor, 1280, 800, near);
		CHECK(distance(view, x, floor) < 0.1f);
		CHECK(fabsf(view.zoom - (zoom < 40 ? 60 : zoom)) < 0.5f);
		// The player zooms: that stays.
		chase.KeepZoom();
		view.zoom = 100;
		for (int i = 0; i < 120; i++)
			chase.Step(view, x, floor, 1280, 800, near);
		CHECK(view.zoom == 100 && distance(view, x, floor) < 0.1f);
	}

	View view = { 40, 20, 90 };
	Chase chase;
	chase.Start(view.zoom, 1);
	std::set<int> states;
	float rode = 0;
	float lastX = 0;
	float lastFloor = 0;
	int calm = 0;
	for (int i = 0; i < kDayTicks * 2 && world.FindPerson(who) != NULL; i++) {
		world.Tick();
		float x;
		float floor;
		const bool there = place_in(world, who, x, floor);
		const Person* const person = world.FindPerson(who);
		if (person == NULL)
			break;
		CHECK(there == (person->state != kOutside));
		if (!there) {
			calm = 0;
			continue;
		}
		states.insert(person->state);
		// Two seconds after a door or the like, where the place jumps
		const float step = hypotf(x - lastX, (floor - lastFloor)
			* kFloorMeters);
		calm = step > 3 ? 0 : calm + 1;
		if (person->state == kRiding)
			rode += fabsf(floor - lastFloor);
		lastX = x;
		lastFloor = floor;
		for (int j = 0; j < 6; j++)
			chase.Step(view, x, floor, 1280, 800, near);
		if (calm > 20)
			CHECK(distance(view, x, floor) < 2);
	}
	CHECK(states.count(kRiding) > 0 && states.count(kInside) > 0
		&& states.count(kWalking) > 0);
	CHECK(rode > 1);
	float x;
	float floor;
	CHECK(!place_in(world, 1 << 30, x, floor));
}


int
main()
{
	test_portraits();
	test_mixer();
	test_files();
	test_places();
	test_chase();
	printf("towerup_sound_test: ok\n");
	return 0;
}
