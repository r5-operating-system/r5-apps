/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the player chose in Settings. Plain C++.
 */


#include "Preferences.h"

#include <algorithm>
#include <math.h>
#include <mutex>
#include <stdio.h>


static const CurrencyType kTypes[kCurrencies] = {
	{ "\xE2\x82\xAC", 1, false },
	{ "$", 1.1, false },
	{ "\xC2\xA3", 0.85, false },
	{ "\xC2\xA5", 160, false },
	{ "CHF", 0.95, false },
	{ "kr", 11.5, true },
	{ "\xE2\x82\xB9", 100, false },
	{ "\xE2\x82\xA9", 1700, false },
	{ "R$", 6, false },
	{ "\xE2\x82\xBA", 50, false },
	{ "z\xC5\x82", 4.3, true },
	{ "", 1, false }
};

static const PreferenceField kFields[] = {
	{ "currency", &Preferences::currency, 0, kCurrencies - 1, 0 },
	{ "currency after", &Preferences::ownAfter, 0, 1, 0 },
	{ "fahrenheit", &Preferences::fahrenheit, 0, 1, 0 },
	{ "feet", &Preferences::feet, 0, 1, 0 },
	{ "half days", &Preferences::halfDays, 0, 1, 0 },
	{ "dates", &Preferences::dates, 0, kYearFirst, 0 },
	{ "save minutes", &Preferences::saveMinutes, 0, 60, 0 },
	{ "copies", &Preferences::copies, 0, 10, 0 },
	{ "fire stops", &Preferences::fireStops, 0, 1, 0 },
	{ "away stops", &Preferences::awayStops, 0, 1, 0 },
	{ "asks first", &Preferences::asksFirst, 0, 1, 0 },
	{ "names", &Preferences::names, 0, 1, 0 },
	{ "loud", &Preferences::loud, 0, 100, 1 },
	{ "loud music", &Preferences::loudMusic, 0, 100, 1 },
	{ "loud tower", &Preferences::loudTower, 0, 100, 1 },
	{ "loud street", &Preferences::loudStreet, 0, 100, 1 },
	{ "loud news", &Preferences::loudNews, 0, 1, 1 },
	{ "away quiet", &Preferences::awayQuiet, 0, 1, 1 },
	{ "card", &Preferences::card, 0, 1, 2 },
	{ "full screen", &Preferences::fullScreen, 0, 1, 2 },
	{ "images", &Preferences::images, 15, 240, 2 },
	{ "high contrast", &Preferences::contrast, 0, 1, 2 },
	{ "calm", &Preferences::calm, 0, 1, 2 },
	{ "daylight", &Preferences::daylight, 0, 1, 2 },
	{ "weather", &Preferences::weather, 0, 1, 2 },
	{ "lightning", &Preferences::lightning, 0, 1, 2 },
	{ "amounts", &Preferences::amounts, 0, 1, 2 },
	{ "edges", &Preferences::edges, 0, 1, 3 },
	{ "edge speed", &Preferences::edgeSpeed, 0, 100, 3 },
	{ "zoom at mouse", &Preferences::zoomsAtMouse, 0, 1, 3 },
	{ "pull back", &Preferences::pullsBack, 0, 1, 3 },
	{ "explanation", &Preferences::guide, 0, 1, 3 },
	{ "assignments", &Preferences::tasks, 0, 1, 3 },
	{ "open last", &Preferences::opensLast, 0, 1, 3 }
};

static const double kLeastRate = 0.0001;
static const double kMostRate = 1000000;

static std::mutex sLock;
static Preferences sPreferences;


bool
Preferences::Mend()
{
	bool right = true;
	for (const PreferenceField& field : kFields) {
		int& value = this->*field.member;
		if (value >= field.least && value <= field.most)
			continue;
		value = Preferences().*field.member;
		right = false;
	}
	if (!(ownRate >= kLeastRate && ownRate <= kMostRate)) {
		ownRate = 1;
		right = false;
	}
	if (ownSign.empty() || ownSign.size() > 12) {
		ownSign = Preferences().ownSign;
		right = false;
	}
	return right;
}


const PreferenceField*
preference_fields(int& count)
{
	count = sizeof(kFields) / sizeof(kFields[0]);
	return kFields;
}


void
reset_page(Preferences& preferences, int page)
{
	const Preferences first;
	for (const PreferenceField& field : kFields) {
		if (field.page == page)
			preferences.*field.member = first.*field.member;
	}
	if (page == 0) {
		preferences.ownSign = first.ownSign;
		preferences.ownRate = first.ownRate;
	}
}


Preferences
current_preferences()
{
	std::lock_guard<std::mutex> lock(sLock);
	return sPreferences;
}


void
set_preferences(const Preferences& preferences)
{
	std::lock_guard<std::mutex> lock(sLock);
	sPreferences = preferences;
	sPreferences.Mend();
}


CurrencyType
currency_type(const Preferences& preferences)
{
	CurrencyType type = kTypes[preferences.currency];
	if (preferences.currency == kOwnCurrency) {
		type.rate = preferences.ownRate;
		type.after = preferences.ownAfter != 0;
	}
	return type;
}


int64_t
in_currency(int64_t euros, const CurrencyType& type)
{
	// As far as a double is exact
	const double most = 9007199254740992.0;
	return (int64_t)llround(std::max(-most, std::min(most,
		(double)euros * type.rate)));
}


bool
parse_rate(const std::string& text, double& rate)
{
	double value = 0;
	double part = 0;
	bool any = false;
	size_t end = text.find_last_not_of(' ');
	if (end == std::string::npos)
		return false;
	for (size_t i = text.find_first_not_of(' '); i <= end; i++) {
		const char letter = text[i];
		if (letter >= '0' && letter <= '9') {
			any = true;
			if (part > 0) {
				value += (letter - '0') * part;
				part /= 10;
			} else
				value = value * 10 + letter - '0';
		} else if ((letter == ',' || letter == '.') && part == 0)
			part = 0.1;
		else
			return false;
	}
	if (!any || !(value >= kLeastRate && value <= kMostRate))
		return false;
	rate = value;
	return true;
}


std::string
rate_text(double rate)
{
	char text[48];
	snprintf(text, sizeof(text), "%.8f", rate);
	std::string result(text);
	// The point follows the locale of the program.
	const size_t point = result.find_first_not_of("0123456789");
	if (point == std::string::npos)
		return result;
	result[point] = '.';
	result.erase(result.find_last_not_of('0') + 1);
	if (result.back() == '.')
		result.pop_back();
	return result;
}


int
in_fahrenheit(int celsius)
{
	return (int)lround(celsius * 1.8 + 32);
}


int
in_feet(double meters)
{
	return (int)lround(meters / 0.3048);
}


std::string
clock_text(int minute, bool halfDays)
{
	minute = ((minute % 1440) + 1440) % 1440;
	const int hour = minute / 60;
	char text[32];
	if (halfDays) {
		snprintf(text, sizeof(text), "%d:%02d %s",
			hour % 12 == 0 ? 12 : hour % 12, minute % 60,
			hour < 12 ? "am" : "pm");
	} else
		snprintf(text, sizeof(text), "%d:%02d", hour, minute % 60);
	return text;
}


std::string
date_text(int day, int month, int year, int order)
{
	char text[64];
	if (order == kMonthFirst)
		snprintf(text, sizeof(text), "%d/%d/%d", month, day, year);
	else if (order == kYearFirst)
		snprintf(text, sizeof(text), "%04d-%02d-%02d", year, month, day);
	else
		snprintf(text, sizeof(text), "%d-%d-%d", day, month, year);
	return text;
}
