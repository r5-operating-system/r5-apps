/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to hear at a place in the tower. Plain C++.
 */
#ifndef ATMOSPHERE_H
#define ATMOSPHERE_H


#include "Scene.h"
#include "World.h"


// They go round; the files have the same order.
enum Sounding {
	kEveningMusic = 0,
	kMorningMusic,
	kCitySound,
	kNightSound,
	kRainSound,
	kWindSound,
	kCrowdSound,
	kTrainSound,
	kHelicopterSound,
	kWaterSound,		// of a spa, an aquarium or a fountain
	kGateSound,			// people go through the gates of the station
	kStageMusic,		// a concert
	kDanceMusic,		// a disco
	kWorksSound,		// builders
	kSoundings
};

struct Atmosphere {
	float	loud[kSoundings];
	int		opened;			// lifts in view that open their doors now
	float	side;			// where the first is, -1 left to 1 right
};

// `width` and `height` of the image in pixels. `lastTick`: when it was asked
// before. The start screen has the evening music and a quiet city.
Atmosphere	listen(const World& world, const View& view, int width,
	int height, bool title, int lastTick);


#endif	// ATMOSPHERE_H
