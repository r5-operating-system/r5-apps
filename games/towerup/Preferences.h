/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the player chose in Settings. Plain C++.
 */
#ifndef PREFERENCES_H
#define PREFERENCES_H


#include <stdint.h>

#include <string>


// Saved by number, so that a new one goes at the end.
enum Currency {
	kEuro = 0,
	kDollar,
	kPound,
	kYen,
	kFranc,
	kKrone,
	kRupee,
	kWon,
	kReal,
	kLira,
	kZloty,
	kOwnCurrency,			// the sign, the rate and the place of the player
	kCurrencies
};

struct CurrencyType {
	const char*	sign;
	double		rate;		// of one euro; fixed, this is a game
	bool		after;		// "100 kr"
};

enum DateOrder {
	kDayFirst = 0,			// 27-12-2026
	kMonthFirst,			// 12/27/2026
	kYearFirst				// 2026-12-27
};

struct Preferences {
	// Game
	int			currency = kEuro;
	std::string	ownSign = "\xC2\xA4";
	double		ownRate = 1;
	int			ownAfter = 0;
	int			fahrenheit = 0;
	int			feet = 0;
	int			halfDays = 0;		// 4:05 pm
	int			dates = kDayFirst;
	int			saveMinutes = 5;	// 0: only when the game closes
	int			copies = 3;
	int			fireStops = 1;
	int			awayStops = 1;
	int			asksFirst = 1;		// before something is demolished
	int			names = 1;
	// Sound, in percent
	int			loud = 100;
	int			loudMusic = 100;
	int			loudTower = 100;
	int			loudStreet = 100;
	int			loudNews = 1;
	int			awayQuiet = 1;
	// Display
	int			card = 1;
	int			fullScreen = 0;
	int			images = 60;		// a second
	int			contrast = 0;
	int			calm = 0;			// less motion
	int			daylight = 1;		// day and night
	int			weather = 1;
	int			lightning = 0;
	int			amounts = 1;
	// Controls
	int			edges = 0;			// the tower moves at the edge
	int			edgeSpeed = 50;
	int			zoomsAtMouse = 1;
	int			pullsBack = 0;
	int			guide = 1;
	int			tasks = 1;
	int			opensLast = 0;

			// Every number inside what it may be; true when all were.
			bool		Mend();
};

// How it is saved, and to which tab of the window it belongs
struct PreferenceField {
	const char*	name;
	int			Preferences::*member;
	int			least;
	int			most;
	int			page;
};

const PreferenceField*	preference_fields(int& count);
// Puts what is on that tab back to how it was at first.
void				reset_page(Preferences& preferences, int page);

// Those of now, for any thread
Preferences			current_preferences();
void				set_preferences(const Preferences& preferences);

CurrencyType		currency_type(const Preferences& preferences);
// Of an amount in euros, rounded. Never more than fits.
int64_t				in_currency(int64_t euros, const CurrencyType& type);
// A number with a comma or a point; false when it is none, or useless
// How parse_rate() reads it back, without zeros at the end
std::string			rate_text(double rate);
bool				parse_rate(const std::string& text, double& rate);

int					in_fahrenheit(int celsius);
int					in_feet(double meters);
// 965 is "16:05" or "4:05 pm"
std::string			clock_text(int minute, bool halfDays);
std::string			date_text(int day, int month, int year, int order);


#endif	// PREFERENCES_H
