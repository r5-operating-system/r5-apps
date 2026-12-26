/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower in words.
 */


#include "Texts.h"

#include <Catalog.h>
#include <NumberFormat.h>

#include <math.h>
#include <stdlib.h>

#include "People.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Texts"


struct KindTexts {
	const char*	name;
	const char*	note;
};

// In the order of RoomKind
static const KindTexts kRooms[kRoomKinds] = {
	{ B_TRANSLATE_MARK("Floor"),
		B_TRANSLATE_MARK("Drag along a floor to make it longer") },
	{ B_TRANSLATE_MARK("Lobby"),
		B_TRANSLATE_MARK("On the ground, and on every 15th floor") },
	{ B_TRANSLATE_MARK("Sky bridge"),
		B_TRANSLATE_MARK("Drag from one tower to the other") },
	{ B_TRANSLATE_MARK("Stairs"), B_TRANSLATE_MARK("One floor up") },
	{ B_TRANSLATE_MARK("Escalator"),
		B_TRANSLATE_MARK("One floor up, for many people") },
	{ B_TRANSLATE_MARK("Small home"),
		B_TRANSLATE_MARK("For one or two people. Sold once") },
	{ B_TRANSLATE_MARK("Home"),
		B_TRANSLATE_MARK("For a couple, a family or friends. Sold once") },
	{ B_TRANSLATE_MARK("Large home"),
		B_TRANSLATE_MARK("For a large family. Sold once") },
	{ B_TRANSLATE_MARK("Office"),
		B_TRANSLATE_MARK("Pays rent every season") },
	{ B_TRANSLATE_MARK("Single room"),
		B_TRANSLATE_MARK("A hotel room, paid for each night") },
	{ B_TRANSLATE_MARK("Double room"),
		B_TRANSLATE_MARK("A hotel room, paid for each night") },
	{ B_TRANSLATE_MARK("Suite"),
		B_TRANSLATE_MARK("The best hotel room. The judge sleeps in one") },
	{ B_TRANSLATE_MARK("Fast food"),
		B_TRANSLATE_MARK("Busiest at lunch") },
	{ B_TRANSLATE_MARK("Coffee bar"),
		B_TRANSLATE_MARK("Busiest in the morning") },
	{ B_TRANSLATE_MARK("Restaurant"),
		B_TRANSLATE_MARK("Busiest in the evening") },
	{ B_TRANSLATE_MARK("Shop"),
		B_TRANSLATE_MARK("Brings visitors from the city") },
	{ B_TRANSLATE_MARK("Cinema"),
		B_TRANSLATE_MARK("Needs a new film now and then") },
	{ B_TRANSLATE_MARK("Party hall"),
		B_TRANSLATE_MARK("Two parties a day. Neighbors hear them") },
	{ B_TRANSLATE_MARK("Housekeeping"),
		B_TRANSLATE_MARK("Cleans the hotel rooms") },
	{ B_TRANSLATE_MARK("Security"),
		B_TRANSLATE_MARK("Fights fires and finds threats") },
	{ B_TRANSLATE_MARK("Medical center"),
		B_TRANSLATE_MARK("Offices ask for it in a large tower") },
	{ B_TRANSLATE_MARK("Recycling"),
		B_TRANSLATE_MARK("For the waste of a large tower") },
	{ B_TRANSLATE_MARK("Parking space"),
		B_TRANSLATE_MARK("On a floor with a ramp") },
	{ B_TRANSLATE_MARK("Ramp"),
		B_TRANSLATE_MARK("The way in for cars. Start on basement 1") },
	{ B_TRANSLATE_MARK("Metro station"),
		B_TRANSLATE_MARK("Deep below. Brings many visitors") },
	{ B_TRANSLATE_MARK("Roof garden"),
		B_TRANSLATE_MARK("On a roof. People like to live near it") },
	{ B_TRANSLATE_MARK("Tram stop"),
		B_TRANSLATE_MARK("On the street beside the tower") },
	{ B_TRANSLATE_MARK("Crown"),
		B_TRANSLATE_MARK("The top of the tower, from floor 60") },
	{ B_TRANSLATE_MARK("High ceiling"),
		B_TRANSLATE_MARK("Over a lobby: up to three floors high") },
	{ B_TRANSLATE_MARK("Pub"),
		B_TRANSLATE_MARK("Open until midnight. Neighbors hear it") },
	{ B_TRANSLATE_MARK("Solar panels"),
		B_TRANSLATE_MARK("On a roof. Much power in summer") },
	{ B_TRANSLATE_MARK("Helipad"),
		B_TRANSLATE_MARK("On a roof from floor 100, for rich visitors") }
};

static const KindTexts kLifts[kLiftKinds] = {
	{ B_TRANSLATE_MARK("Lift"),
		B_TRANSLATE_MARK("Up to 30 floors. Drag up from the lobby") },
	{ B_TRANSLATE_MARK("Express lift"),
		B_TRANSLATE_MARK("Fast, and stops at lobbies and below") },
	{ B_TRANSLATE_MARK("Service lift"),
		B_TRANSLATE_MARK("For housekeeping and security") }
};


BString
number_text(int64 number)
{
	BString text;
	BNumberFormat format;
	if (format.Format(text, (double)number) != B_OK)
		text << number;
	return text;
}


BString
money_text(int64 money)
{
	BString text(B_TRANSLATE_COMMENT("€ %amount%", "An amount of money"));
	text.ReplaceFirst("%amount%", number_text(money));
	return text;
}


BString
floor_text(int floor)
{
	if (floor == 0)
		return B_TRANSLATE("Ground floor");
	BString text(floor > 0 ? B_TRANSLATE("Floor %number%")
		: B_TRANSLATE("Basement %number%"));
	BString number;
	number << abs(floor);
	text.ReplaceFirst("%number%", number);
	return text;
}


// In a sentence
static BString
floor_words(int floor)
{
	if (floor == 0)
		return B_TRANSLATE_COMMENT("the ground floor", "in a sentence");
	BString text(floor > 0
		? B_TRANSLATE_COMMENT("floor %number%", "in a sentence")
		: B_TRANSLATE_COMMENT("basement %number%", "in a sentence"));
	BString number;
	number << abs(floor);
	text.ReplaceFirst("%number%", number);
	return text;
}


BString
time_text(int minute)
{
	BString text;
	text.SetToFormat("%d:%02d", minute / 60, minute % 60);
	return text;
}


const char*
season_name(Season season)
{
	switch (season) {
		case kSpring:
			return B_TRANSLATE("Spring");
		case kSummer:
			return B_TRANSLATE("Summer");
		case kAutumn:
			return B_TRANSLATE("Autumn");
		default:
			return B_TRANSLATE("Winter");
	}
}


const char*
weather_name(Weather weather)
{
	switch (weather) {
		case kClear:
			return B_TRANSLATE("Clear");
		case kCloudy:
			return B_TRANSLATE("Cloudy");
		case kRain:
			return B_TRANSLATE("Rain");
		default:
			return B_TRANSLATE("Snow");
	}
}


BString
day_text(const World& world)
{
	BString text(B_TRANSLATE("%season%, year %year%"));
	text.ReplaceFirst("%season%", season_name(world.TheSeason()));
	BString year;
	year << world.Year();
	text.ReplaceFirst("%year%", year);
	return text;
}


const char*
room_name(RoomKind kind)
{
	return kind >= 0 && kind < kRoomKinds
		? B_TRANSLATE_NOCOLLECT(kRooms[kind].name) : "";
}


const char*
room_note(RoomKind kind)
{
	return B_TRANSLATE_NOCOLLECT(kRooms[kind].note);
}


const char*
lift_name(LiftKind kind)
{
	return B_TRANSLATE_NOCOLLECT(kLifts[kind].name);
}


const char*
lift_note(LiftKind kind)
{
	return B_TRANSLATE_NOCOLLECT(kLifts[kind].note);
}


const char*
household_name(Household household)
{
	switch (household) {
		case kSingle:
			return B_TRANSLATE("Lives alone");
		case kPair:
			return B_TRANSLATE("A couple");
		case kOneParent:
			return B_TRANSLATE("A parent and children");
		case kFamily:
			return B_TRANSLATE("A family");
		case kFriends:
			return B_TRANSLATE("Friends who share");
		case kSeniors:
			return B_TRANSLATE("Seniors");
		default:
			return B_TRANSLATE("A family with a grandparent");
	}
}


const char*
rent_name(int rent)
{
	switch (rent) {
		case 0:
			return B_TRANSLATE_COMMENT("Low", "rent");
		case 1:
			return B_TRANSLATE_COMMENT("Usual", "rent");
		case 2:
			return B_TRANSLATE_COMMENT("High", "rent");
		default:
			return B_TRANSLATE_COMMENT("Top", "rent, the highest");
	}
}


const char*
day_part_name(int part)
{
	switch (part) {
		case 0:
			return B_TRANSLATE("Night");
		case 1:
			return B_TRANSLATE("Early");
		case 2:
			return B_TRANSLATE("Morning");
		case 3:
			return B_TRANSLATE("Lunch");
		case 4:
			return B_TRANSLATE("Afternoon");
		default:
			return B_TRANSLATE("Evening");
	}
}


const char*
result_text(BuildResult result)
{
	switch (result) {
		case kNoMoney:
			return B_TRANSLATE("There is not enough money.");
		case kNoStar:
			return B_TRANSLATE("The tower needs more stars for this.");
		case kInTheWay:
			return B_TRANSLATE("There is something here already.");
		case kNoSupport:
			return B_TRANSLATE("It needs a floor to stand on.");
		case kWrongFloor:
			return B_TRANSLATE("It cannot be on this floor.");
		case kTooFar:
			return B_TRANSLATE("It does not reach that far.");
		case kOnlyOne:
			return B_TRANSLATE("There can be only one.");
		case kNeedsRamp:
			return B_TRANSLATE("Cars need a ramp on this floor first.");
		case kTooWide:
			return B_TRANSLATE("The tower must be narrower this high.");
		default:
			return "";
	}
}


BString
stars_text(int stars)
{
	BString text;
	for (int i = 0; i < 5; i++)
		text << (i < stars ? "\xE2\x98\x85" : "\xE2\x98\x86");
	return text;
}


BString
full_name(const Person& person)
{
	return person.ownName.empty() ? BString(person_name(person))
		: BString(person.ownName.c_str());
}


BString
person_text(const World& world, const Person& person)
{
	const Room* const room = world.FindRoom(person.room);
	BString text;
	switch (person.kind) {
		case kResident:
		case kChild:
			text = B_TRANSLATE("Lives on %floor%");
			break;
		case kWorker:
			text = B_TRANSLATE("Works on %floor%");
			break;
		case kGuest:
			text = B_TRANSLATE("Sleeps in the hotel, %floor%");
			break;
		case kCleaner:
			return B_TRANSLATE("Housekeeping");
		case kGuard:
			return B_TRANSLATE("Security");
		case kJudge:
			return B_TRANSLATE("Judges the tower");
		default:
			return B_TRANSLATE("Visits the tower");
	}
	if (room == NULL)
		return B_TRANSLATE("Visits the tower");
	text.ReplaceFirst("%floor%", floor_words(room->floor));
	return text;
}


BString
state_text(const World& world, const Person& person)
{
	switch (person.state) {
		case kOutside:
			return B_TRANSLATE("In the city");
		case kInside:
		{
			const Room* const room = world.FindRoom(person.toRoom);
			if (room == NULL)
				break;
			if (room->id == person.room && is_home(room->kind))
				return B_TRANSLATE("At home");
			if (room->id == person.room && room->kind == kOffice)
				return B_TRANSLATE("At work");
			BString text(B_TRANSLATE("In: %room%"));
			text.ReplaceFirst("%room%", room_name(room->kind));
			return text;
		}
		case kClimbing:
			return B_TRANSLATE("On the stairs");
		case kWaiting:
			return B_TRANSLATE("Waits for a lift");
		case kRiding:
			return B_TRANSLATE("In a lift");
		default:
			break;
	}
	if (person.toRoom >= 0) {
		const Room* const room = world.FindRoom(person.toRoom);
		if (room != NULL && room->id == person.room && is_home(room->kind))
			return B_TRANSLATE("Goes home");
		if (room != NULL) {
			BString text(B_TRANSLATE("On the way to: %room%"));
			text.ReplaceFirst("%room%", room_name(room->kind));
			return text;
		}
	}
	return B_TRANSLATE("Goes outside");
}


bool
news_text(const World& world, const News& news, BString& text)
{
	switch (news.kind) {
		case kNewsStar:
			text = B_TRANSLATE("The tower has a new star. There is more "
				"to build now.");
			break;
		case kNewsMovedIn:
			text = B_TRANSLATE("%room%, %floor%: someone new moved in.");
			break;
		case kNewsMovedOut:
			text = B_TRANSLATE("%room%, %floor%: they moved out.");
			break;
		case kNewsGrew:
		{
			const Person* const person = world.FindPerson(news.person);
			text = person != NULL && person->kind == kChild
				? B_TRANSLATE("%person% was born on %floor%.")
				: B_TRANSLATE("%person% moved in with someone on %floor%.");
			break;
		}
		case kNewsQuarter:
			text = news.money >= 0
				? B_TRANSLATE("This season the tower earned %money%.")
				: B_TRANSLATE("This season the tower lost %money%.");
			break;
		case kNewsFire:
			text = B_TRANSLATE("There is a fire on %floor%!");
			break;
		case kNewsFireOut:
			text = B_TRANSLATE("The fire is out.");
			break;
		case kNewsBurned:
			text = B_TRANSLATE("%room%, %floor%: burned down.");
			break;
		case kNewsThreat:
			text = B_TRANSLATE("Someone threatens the tower and asks for "
				"%money%.");
			break;
		case kNewsThreatFound:
			text = B_TRANSLATE("Security found it in time.");
			break;
		case kNewsThreatDone:
			text = B_TRANSLATE("%room%, %floor%: damaged by the threat.");
			break;
		case kNewsTreasure:
			text = B_TRANSLATE("You found something old in the ground, "
				"worth %money%.");
			break;
		case kNewsVermin:
			text = B_TRANSLATE("%room%, %floor%: vermin. Nobody cleaned "
				"it.");
			break;
		case kNewsJudgeComes:
			text = B_TRANSLATE("A judge comes to sleep in a suite tonight.");
			break;
		case kNewsJudgeHappy:
			text = B_TRANSLATE("The judge liked the tower.");
			break;
		case kNewsJudgeUnhappy:
			text = B_TRANSLATE("The judge did not like it, and will come "
				"again.");
			break;
		case kNewsWish:
			text = B_TRANSLATE("%person% would like this in the tower: "
				"%wish%.");
			break;
		case kNewsWishDone:
			text = B_TRANSLATE("A wish came true, and brought %money%.");
			break;
		case kNewsNoMoney:
			text = B_TRANSLATE("The money is gone. Nothing can be built "
				"until there is some again.");
			break;
		case kNewsTower:
			text = B_TRANSLATE("This is the best that a building can be: "
				"a real Tower.");
			break;
		case kNewsSanta:
			text = B_TRANSLATE("Did you see that, above the roof?");
			break;
		case kNewsSeason:
			text = season_name((Season)news.value);
			break;
		default:
			return false;
	}
	const Room* const room = world.FindRoom(news.room);
	if ((text.FindFirst("%room%") >= 0 || text.FindFirst("%floor%") >= 0)
		&& room == NULL) {
		return false;
	}
	if (room != NULL) {
		text.ReplaceFirst("%room%", room_name(room->kind));
		text.ReplaceFirst("%floor%", floor_words(room->floor));
	}
	if (text.FindFirst("%person%") >= 0) {
		const Person* const person = world.FindPerson(news.person);
		if (person == NULL)
			return false;
		text.ReplaceFirst("%person%", full_name(*person));
	}
	text.ReplaceFirst("%money%", money_text(llabs(news.money)));
	if (news.kind == kNewsWish)
		text.ReplaceFirst("%wish%", room_name((RoomKind)news.value));
	return true;
}
