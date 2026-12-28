/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to hear at a place in the tower.
 */


#include "Atmosphere.h"

#include <algorithm>
#include <math.h>
#include <stdlib.h>


static const int kFountainLook = 1;		// of the art in a lobby


static float
between(float low, float high, float value)
{
	const float part = std::max(0.0f, std::min(1.0f,
		(value - low) / (high - low)));
	return part * part * (3 - 2 * part);
}


Atmosphere
listen(const World& world, const View& view, int width, int height,
	bool title, int lastTick)
{
	Atmosphere result = {};
	const float day = Scene::Daylight(world.Minute(), world.TheSeason());
	float* const loud = result.loud;
	loud[title || day < 0.5f ? kEveningMusic : kMorningMusic]
		= title ? 0.75f : 0.3f;

	// From far away the city, from near the people
	const float near = between(12, 70, view.zoom);
	const float left = view.x;
	const float right = view.MetersAt(width);
	const float top = view.FloorAt(0, height);
	const float bottom = view.FloorAt(height, height);
	const float middle = (top + bottom) / 2;
	const float above = between(-3, 1, middle);		// the ground
	const float high = between(15, 90, middle);
	const float outside = above * (1 - 0.65f * near) * (title ? 0.5f : 1);
	loud[kCitySound] = outside * (1 - 0.8f * high) * (0.2f + 0.4f * day);
	if (world.TheSeason() != kWinter && world.TheWeather() < kRain) {
		loud[kNightSound] = outside * (1 - high) * (1 - day)
			* (world.TheSeason() == kSummer ? 0.6f : 0.35f);
	}
	if (world.TheWeather() == kRain)
		loud[kRainSound] = 0.15f + 0.4f * outside;
	loud[kWindSound] = outside * (0.75f * high
		+ (world.TheWeather() >= kRain ? 0.2f : 0));

	// Those in view who are not at home, in bed or at work
	int people = 0;
	for (const auto& pair : world.People()) {
		const Person& person = pair.second;
		if (person.state == kOutside || person.x < left || person.x > right
			|| person.floor < bottom - 0.5f || person.floor > top) {
			continue;
		}
		if (person.state == kInside) {
			const Room* const room = world.FindRoom(person.toRoom);
			if (room == NULL || is_home(room->kind) || is_hotel(room->kind)
				|| room->kind == kOffice || room->kind == kCinema) {
				continue;
			}
		}
		people++;
	}
	loud[kCrowdSound] = near * std::min(1.0f, people / 40.0f)
		* (title ? 0.3f : 0.65f);

	// A place, and how well it is heard from here
	const auto heard = [&](float x, float floor) {
		const float dx = std::max(0.0f, std::max(left - x, x - right));
		const float dy = std::max(0.0f, std::max(bottom - floor,
			floor - top)) * kFloorMeters;
		return expf(-(dx + dy) / 18) * (0.35f + 0.65f * near);
	};
	const float at = world.TrainAt(300);
	if (at < 500) {
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			if (!is_station(room.kind) || !room.IsReady())
				continue;
			// It moves; it stands still quietly.
			const float goes = at == 0 ? 0 : between(0, 25, fabsf(at));
			loud[kTrainSound] = std::max(loud[kTrainSound], 0.7f * goes
				* expf(-fabsf(at) / 120)
				* heard(room.x + room.Cells() / 2.0f, room.floor + 0.5f));
		}
	}
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		const bool water = ((room.kind == kSpa || room.kind == kAquarium)
				&& world.IsOpen(room))
			|| (room.kind == kLobbyArt && room.look == kFountainLook);
		// Heard as soon as people have come for it
		const bool music = (room.kind == kDisco || (room.kind == kTheater
				&& room.look == 1))
			&& world.IsOpen(room) && !room.inside.empty();
		if (music) {
			float& sound = loud[room.kind == kDisco ? kDanceMusic
				: kStageMusic];
			sound = std::max(sound, 0.6f * near * (title ? 0.4f : 1)
				* heard(room.x + room.Cells() / 2.0f,
					room.floor + room.Floors() / 2.0f));
		}
		// They come up from a train that has just stopped.
		const bool gates = room.kind == kStationHall && room.IsReady()
			&& fabsf(at) < 60;
		if (!water && !gates)
			continue;
		float& sound = loud[water ? kWaterSound : kGateSound];
		sound = std::max(sound, 0.4f * near
			* heard(room.x + room.Cells() / 2.0f,
				room.floor + room.Floors() / 2.0f));
	}
	for (const int id : world.Works()) {
		const Room& room = *world.FindRoom(id);
		const float done = world.Progress(room);
		loud[kWorksSound] = std::max(loud[kWorksSound], (title ? 0.15f : 0.45f)
			* (1 - 0.7f * between(0.75f, 0.95f, done))
			* heard(room.x + room.Cells() / 2.0f,
				room.floor + room.Floors() / 2.0f));
	}
	// The music of the game gives way to it.
	const float plays = std::max(loud[kStageMusic], loud[kDanceMusic]);
	for (const int which : { kEveningMusic, kMorningMusic })
		loud[which] *= 1 - std::min(0.9f, 2 * plays);
	const float flies = world.HelicopterAt(world.Now());
	if (flies >= 0) {
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			if (room.kind != kHelipad || !room.IsReady())
				continue;
			// It comes, stands with a slow rotor and goes.
			const float here = flies < 0.3f ? flies / 0.3f
				: flies > 0.7f ? (1 - flies) / 0.3f : 0.35f;
			loud[kHelicopterSound] = std::max(loud[kHelicopterSound],
				0.7f * here * heard(room.x + room.Cells() / 2.0f,
					room.floor + 1.0f));
		}
	}

	if (near < 0.3f || title)
		return result;
	const int passed = world.Now() - lastTick;
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		if (lift.x > right || lift.x + 1 < left)
			continue;
		for (const Car& car : lift.cars) {
			if (car.doors <= 0 || car.doors + passed <= kDoorTicks
				|| car.at < bottom - 0.5f || car.at > top) {
				continue;
			}
			if (result.opened++ == 0)
				result.side = 2 * (lift.x - left) / (right - left) - 1;
		}
	}
	return result;
}
