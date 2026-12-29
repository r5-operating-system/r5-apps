/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower in words.
 */
#ifndef TEXTS_H
#define TEXTS_H


#include <String.h>
#include <StringFormat.h>

#include "World.h"


BString		number_text(int64 number);
BString		money_text(int64 money);
BString		degrees_text(int celsius);
BString		meters_text(int meters);
BString		floor_text(int floor);
BString		people_text(int people);
BString		time_text(int minute);
// How long it takes: "4 min"
BString		minutes_text(float ticks);
BString		day_text(const World& world);
	// "Tue, spring, year 2"
const char*	season_name(Season season);
const char*	weather_name(Weather weather);
const char*	room_name(RoomKind kind);
// One line for the tool tip
const char*	room_note(RoomKind kind);
const char*	art_name(int look);
const char*	lift_name(LiftKind kind);
const char*	lift_note(LiftKind kind);
const char*	household_name(Household household);
const char*	rent_name(int rent);
const char*	day_part_name(int part);
const char*	result_text(BuildResult result);

// A BStringFormat, whose "#" is written as number_text() writes it: by itself
// it follows the language, and amounts follow the format settings.
class CountFormat {
public:
								CountFormat(const char* pattern);
			status_t			Format(BString& text, int64 count) const;

private:
			BStringFormat		fFormat;
};

BString		stars_text(int stars);
// Who someone is: "Lives here with a family"
BString		person_text(const World& world, const Person& person);
BString		state_text(const World& world, const Person& person);
BString		full_name(const Person& person);
// "Dog of Noor Visser"
BString		pet_text(const World& world, const Pet& pet);
BString		pet_state_text(const World& world, const Pet& pet);
// A place that the player can name
bool		can_have_name(RoomKind kind);
// Its own name, or what it is
BString		full_name(const Room& room);
// False when there is nothing to tell.
bool		news_text(const World& world, const News& news, BString& text);


#endif	// TEXTS_H
