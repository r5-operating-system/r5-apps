/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to hear in TowerUp, and the mixer. Run by run.sh.
 */


#include "../towerup/Atmosphere.h"
#include "../towerup/DemoTower.h"
#include "../towerup/Mixer.h"

#include <algorithm>
#include <math.h>
#include <memory>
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
	for (int floor = -4; floor >= -6; floor--)
		world.BuildGround(kFloor, floor, 68, 72);
	CHECK(world.Build(kMetro, -6, 68) == kBuilt);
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


int
main()
{
	test_mixer();
	test_files();
	test_places();
	printf("towerup_sound_test: ok\n");
	return 0;
}
