/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower in words.
 */


#include "Texts.h"

#include <Catalog.h>
#include <NumberFormat.h>
#include <StringFormat.h>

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
		B_TRANSLATE_MARK("Drag to make a floor longer") },
	{ B_TRANSLATE_MARK("Lobby"),
		B_TRANSLATE_MARK("On the ground floor and every 15th floor") },
	{ B_TRANSLATE_MARK("Sky bridge"),
		B_TRANSLATE_MARK("Connects two towers. Drag from one to the other") },
	{ B_TRANSLATE_MARK("Stairs"), B_TRANSLATE_MARK("Connects two floors") },
	{ B_TRANSLATE_MARK("Escalator"),
		B_TRANSLATE_MARK("Connects two floors, even when it's busy") },
	{ B_TRANSLATE_MARK("Studio"),
		B_TRANSLATE_MARK("For one or two people. You sell it once") },
	{ B_TRANSLATE_MARK("Condo"),
		B_TRANSLATE_MARK("For couples, families and roommates. You sell it "
			"once") },
	{ B_TRANSLATE_MARK("Family condo"),
		B_TRANSLATE_MARK("For large families. You sell it once") },
	{ B_TRANSLATE_MARK("Office"),
		B_TRANSLATE_MARK("Pays rent every season") },
	{ B_TRANSLATE_MARK("Single room"),
		B_TRANSLATE_MARK("Guests pay per night") },
	{ B_TRANSLATE_MARK("Twin room"),
		B_TRANSLATE_MARK("Guests pay per night") },
	{ B_TRANSLATE_MARK("Hotel suite"),
		B_TRANSLATE_MARK("The best room in the hotel. VIPs stay here") },
	{ B_TRANSLATE_MARK("Fast food"),
		B_TRANSLATE_MARK("Busiest at lunch") },
	{ B_TRANSLATE_MARK("Coffee bar"),
		B_TRANSLATE_MARK("Busiest in the morning") },
	{ B_TRANSLATE_MARK("Restaurant"),
		B_TRANSLATE_MARK("Busiest in the evening") },
	{ B_TRANSLATE_MARK("Shop"),
		B_TRANSLATE_MARK("Attracts shoppers from the city") },
	{ B_TRANSLATE_MARK("Movie theater"),
		B_TRANSLATE_MARK("Needs a new movie now and then") },
	{ B_TRANSLATE_MARK("Party hall"),
		B_TRANSLATE_MARK("Two parties a day. Loud for the neighbors") },
	{ B_TRANSLATE_MARK("Housekeeping"),
		B_TRANSLATE_MARK("Cleans the hotel rooms") },
	{ B_TRANSLATE_MARK("Security"),
		B_TRANSLATE_MARK("Puts out fires and finds bombs") },
	{ B_TRANSLATE_MARK("Medical center"),
		B_TRANSLATE_MARK("Calms people who had a hard day. Office workers "
			"want one") },
	{ B_TRANSLATE_MARK("Recycling center"),
		B_TRANSLATE_MARK("Handles the trash of a large tower") },
	{ B_TRANSLATE_MARK("Parking space"),
		B_TRANSLATE_MARK("Needs a parking ramp on the same floor") },
	{ B_TRANSLATE_MARK("Parking ramp"),
		B_TRANSLATE_MARK("Lets cars in. Start in basement 1") },
	{ B_TRANSLATE_MARK("Metro station"),
		B_TRANSLATE_MARK("Deep underground. Brings lots of visitors") },
	{ B_TRANSLATE_MARK("Roof garden"),
		B_TRANSLATE_MARK("On a roof. Residents love it") },
	{ B_TRANSLATE_MARK("Tram stop"),
		B_TRANSLATE_MARK("On the street next to the tower") },
	{ B_TRANSLATE_MARK("Crown"),
		B_TRANSLATE_MARK("Finishes the top of the tower, from floor 60") },
	{ B_TRANSLATE_MARK("Grand lobby"),
		B_TRANSLATE_MARK("On top of a lobby, up to three floors high") },
	{ B_TRANSLATE_MARK("Pub"),
		B_TRANSLATE_MARK("Open until midnight. Loud for the neighbors") },
	{ B_TRANSLATE_MARK("Solar panels"),
		B_TRANSLATE_MARK("On a roof. Makes the most power in summer") },
	{ B_TRANSLATE_MARK("Helipad"),
		B_TRANSLATE_MARK("For wealthy visitors. On a roof from floor 100") },
	{ B_TRANSLATE_MARK("Shopping passage"),
		B_TRANSLATE_MARK("Leads travelers from the station past the shops on "
			"the same floor") },
	{ B_TRANSLATE_MARK("Museum"),
		B_TRANSLATE_MARK("Sells tickets. Below the street, two floors high") },
	{ B_TRANSLATE_MARK("Aquarium"),
		B_TRANSLATE_MARK("Sells tickets. Below the street, two floors high") },
	{ B_TRANSLATE_MARK("Spa"),
		B_TRANSLATE_MARK("For residents, hotel guests and visitors") },
	{ B_TRANSLATE_MARK("Archive"),
		B_TRANSLATE_MARK("Offices pay to keep their files here. One is "
			"enough for 6 offices") },
	{ B_TRANSLATE_MARK("Wine cellar"),
		B_TRANSLATE_MARK("Restaurants and pubs earn more. One is enough for "
			"4 of them") },
	{ B_TRANSLATE_MARK("Storage units"),
		B_TRANSLATE_MARK("Residents are happier. One is enough for 8 "
			"condos") },
	{ B_TRANSLATE_MARK("Machine room"),
		B_TRANSLATE_MARK("Saves gas and power, and keeps elevators "
			"running") },
	{ B_TRANSLATE_MARK("Station hall"),
		B_TRANSLATE_MARK("Goes on top of the metro station. Brings more "
			"travelers") },
	{ B_TRANSLATE_MARK("Metro platform"),
		B_TRANSLATE_MARK("Makes the metro station longer") },
	{ B_TRANSLATE_MARK("Second track"),
		B_TRANSLATE_MARK("Brings more travelers to the metro station") },
	{ B_TRANSLATE_MARK("Parking garage"),
		B_TRANSLATE_MARK("On floors 1 to 9. Needs a parking ramp on the same "
			"floor") },
	{ B_TRANSLATE_MARK("Theater"),
		B_TRANSLATE_MARK("Open in the evening. You choose a play or a "
			"concert") },
	{ B_TRANSLATE_MARK("Disco"),
		B_TRANSLATE_MARK("Opens at night. Very loud for the neighbors") },
	{ B_TRANSLATE_MARK("Library"),
		B_TRANSLATE_MARK("Free for everyone. Residents up to 10 floors away "
			"are happier") },
	{ B_TRANSLATE_MARK("Art gallery"),
		B_TRANSLATE_MARK("Sells tickets. Quiet for the neighbors") },
	{ B_TRANSLATE_MARK("Conference center"),
		B_TRANSLATE_MARK("Busy on workdays. Some visitors stay in your "
			"hotel") },
	{ B_TRANSLATE_MARK("Shared office"),
		B_TRANSLATE_MARK("People pay per day. Closed at the weekend") },
	{ B_TRANSLATE_MARK("Panorama bar"),
		B_TRANSLATE_MARK("On a roof. The higher it is, the more it earns") },
	{ B_TRANSLATE_MARK("Observatory"),
		B_TRANSLATE_MARK("On a roof. Opens in the evening when the sky is "
			"clear") },
	{ B_TRANSLATE_MARK("Wind turbine"),
		B_TRANSLATE_MARK("On a roof. Makes power in every season") },
	{ B_TRANSLATE_MARK("Art"),
		B_TRANSLATE_MARK("In a lobby. Everyone in the tower likes it") }
};

// In the order of the looks
static const char* const kArt[] = {
	B_TRANSLATE_MARK("Statue"),
	B_TRANSLATE_MARK("Fountain"),
	B_TRANSLATE_MARK_COMMENT("Mobile", "a work of art that hangs"),
	B_TRANSLATE_MARK("Tree with bench")
};

static const KindTexts kLifts[kLiftKinds] = {
	{ B_TRANSLATE_MARK("Elevator"),
		B_TRANSLATE_MARK("Up to 30 floors. Drag up from the lobby") },
	{ B_TRANSLATE_MARK("Express elevator"),
		B_TRANSLATE_MARK("Fast. Stops only at lobbies and basements") },
	{ B_TRANSLATE_MARK("Service elevator"),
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


// In a sentence: where
static BString
place_words(int floor)
{
	if (floor == 0)
		return B_TRANSLATE_COMMENT("on the ground floor", "in a sentence");
	BString text(floor > 0
		? B_TRANSLATE_COMMENT("on floor %number%", "in a sentence")
		: B_TRANSLATE_COMMENT("in basement %number%", "in a sentence"));
	BString number;
	number << abs(floor);
	text.ReplaceFirst("%number%", number);
	return text;
}


BString
minutes_text(float ticks)
{
	// A tick is 24 seconds of the day.
	BString text(B_TRANSLATE("%minutes% min"));
	text.ReplaceFirst("%minutes%", number_text((int64)roundf(ticks * 1440
		/ kDayTicks)));
	return text;
}


BString
people_text(int people)
{
	static BStringFormat format(B_TRANSLATE("{0, plural, one{# person} "
		"other{# people}}"));
	BString text;
	if (format.Format(text, people) != B_OK)
		text << people;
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
art_name(int look)
{
	return look == 2
		? B_TRANSLATE_NOCOLLECT_COMMENT(kArt[2], "a work of art that hangs")
		: B_TRANSLATE_NOCOLLECT(kArt[look]);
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
			return B_TRANSLATE("Single parent");
		case kFamily:
			return B_TRANSLATE("A family");
		case kFriends:
			return B_TRANSLATE("Roommates");
		case kSeniors:
			return B_TRANSLATE("Seniors");
		default:
			return B_TRANSLATE("Three generations");
	}
}


const char*
rent_name(int rent)
{
	switch (rent) {
		case 0:
			return B_TRANSLATE_COMMENT("Low", "rent");
		case 1:
			return B_TRANSLATE_COMMENT("Normal", "rent");
		case 2:
			return B_TRANSLATE_COMMENT("High", "rent");
		default:
			return B_TRANSLATE_COMMENT("Very high", "rent, the highest");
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
			return B_TRANSLATE("You can't afford this.");
		case kNoStar:
			return B_TRANSLATE("You need more stars to build this.");
		case kInTheWay:
			return B_TRANSLATE("This space is taken.");
		case kNoSupport:
			return B_TRANSLATE("Build a floor here first.");
		case kWrongFloor:
			return B_TRANSLATE("You can't build this on this floor.");
		case kTooFar:
			return B_TRANSLATE("It can't reach that far.");
		case kOnlyOne:
			return B_TRANSLATE("You can only have one.");
		case kNeedsRamp:
			return B_TRANSLATE("Build a parking ramp on this floor first.");
		case kTooWide:
			return B_TRANSLATE("The tower has to be narrower at this height.");
		case kNeedsAbove:
			return B_TRANSLATE("Build the floor above this first.");
		case kNeedsTowers:
			return B_TRANSLATE("A sky bridge needs a tower at both ends.");
		case kNeedsRampAbove:
			return B_TRANSLATE("Build a parking ramp on the floor above "
				"first.");
		case kNeedsRampBelow:
			return B_TRANSLATE("Build a parking ramp on the floor below "
				"first.");
		case kNeedsStation:
			return B_TRANSLATE("This goes on top of the metro station.");
		case kNeedsLobby:
			return B_TRANSLATE("This only goes in a lobby.");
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


bool
can_have_name(RoomKind kind)
{
	return kind == kOffice || kind == kShop || kind == kPub || kind == kCinema
		|| kind == kPartyHall || kind == kMuseum || kind == kAquarium
		|| kind == kSpa || kind == kTheater || kind == kDisco
		|| kind == kLibrary || kind == kArtGallery || kind == kConference
		|| kind == kSharedOffice || kind == kPanoramaBar
		|| kind == kObservatory || is_food(kind) || is_hotel(kind);
}


BString
full_name(const Room& room)
{
	return !room.ownName.empty() ? BString(room.ownName.c_str())
		: room.kind == kLobbyArt ? BString(art_name(room.look))
		: BString(room_name(room.kind));
}


BString
person_text(const World& world, const Person& person)
{
	const Room* const room = world.FindRoom(person.room);
	BString text;
	switch (person.kind) {
		case kResident:
		case kChild:
			text = B_TRANSLATE("Lives %place%");
			break;
		case kWorker:
			text = B_TRANSLATE("Works %place%");
			break;
		case kGuest:
			text = B_TRANSLATE("Hotel guest %place%");
			break;
		case kCleaner:
			return B_TRANSLATE("Housekeeping");
		case kGuard:
			return B_TRANSLATE("Security");
		case kJudge:
			return B_TRANSLATE("VIP");
		default:
			return B_TRANSLATE("Visitor");
	}
	if (room == NULL)
		return B_TRANSLATE("Visitor");
	if (!room->ownName.empty()) {
		text = person.kind == kGuest ? B_TRANSLATE("Hotel guest: %room%")
			: B_TRANSLATE("Works at: %room%");
		text.ReplaceFirst("%room%", full_name(*room));
		return text;
	}
	text.ReplaceFirst("%place%", place_words(room->floor));
	return text;
}


BString
state_text(const World& world, const Person& person)
{
	switch (person.state) {
		case kOutside:
			return B_TRANSLATE("Out in the city");
		case kInside:
		{
			const Room* const room = world.FindRoom(person.toRoom);
			if (room == NULL)
				break;
			if (room->id == person.room && is_home(room->kind))
				return B_TRANSLATE("At home");
			if (room->id == person.room && room->kind == kOffice)
				return B_TRANSLATE("At work");
			BString text(B_TRANSLATE("At: %room%"));
			text.ReplaceFirst("%room%", full_name(*room));
			return text;
		}
		case kClimbing:
			return B_TRANSLATE("On the stairs");
		case kWaiting:
			return B_TRANSLATE("Waiting for an elevator");
		case kRiding:
			return B_TRANSLATE("In an elevator");
		default:
			break;
	}
	if (person.toRoom >= 0) {
		const Room* const room = world.FindRoom(person.toRoom);
		if (room != NULL && room->id == person.room && is_home(room->kind))
			return B_TRANSLATE("Going home");
		if (room != NULL) {
			BString text(B_TRANSLATE("Going to: %room%"));
			text.ReplaceFirst("%room%", full_name(*room));
			return text;
		}
	}
	return B_TRANSLATE("Leaving the tower");
}


bool
news_text(const World& world, const News& news, BString& text)
{
	switch (news.kind) {
		case kNewsStar:
			text = B_TRANSLATE("Your tower earned a star! You can build new "
				"things.");
			break;
		case kNewsMovedIn:
			text = is_home(news.what)
				? B_TRANSLATE("%room% \xC2\xB7 %floor%: new residents moved in.")
				: B_TRANSLATE("%room% \xC2\xB7 %floor%: new tenants moved in.");
			break;
		case kNewsMovedOut:
			text = is_home(news.what)
				? B_TRANSLATE("%room% \xC2\xB7 %floor%: the residents moved "
					"out.")
				: B_TRANSLATE("%room% \xC2\xB7 %floor%: the tenants moved out.");
			break;
		case kNewsGrew:
		{
			const Person* const person = world.FindPerson(news.person);
			text = person != NULL && person->kind == kChild
				? B_TRANSLATE("%person% was born %place%.")
				: B_TRANSLATE("%person% moved in with someone %place%.");
			break;
		}
		case kNewsQuarter:
			text = news.money >= 0
				? B_TRANSLATE("Your tower earned %money% this season.")
				: B_TRANSLATE("Your tower lost %money% this season.");
			break;
		case kNewsFire:
			text = B_TRANSLATE("Fire %place%!");
			break;
		case kNewsFireOut:
			text = B_TRANSLATE("The fire is out.");
			break;
		case kNewsBurned:
			text = B_TRANSLATE("%room% \xC2\xB7 %floor%: destroyed by fire.");
			break;
		case kNewsThreat:
			text = B_TRANSLATE("Bomb threat! The caller wants %money%.");
			break;
		case kNewsThreatFound:
			text = B_TRANSLATE("Security found the bomb in time.");
			break;
		case kNewsThreatDone:
			text = B_TRANSLATE("%room% \xC2\xB7 %floor%: destroyed by the "
				"bomb.");
			break;
		case kNewsTreasure:
			text = B_TRANSLATE("Your workers dug up a treasure worth "
				"%money%!");
			break;
		case kNewsVermin:
			text = B_TRANSLATE("%room% \xC2\xB7 %floor%: pests! Nobody "
				"cleaned here.");
			break;
		case kNewsJudgeComes:
			text = B_TRANSLATE("A VIP is staying in a suite tonight.");
			break;
		case kNewsJudgeHappy:
			text = B_TRANSLATE("The VIP loved your tower.");
			break;
		case kNewsJudgeUnhappy:
			text = news.value == kJudgeNoRestaurant
				? B_TRANSLATE("The VIP found no restaurant, but will be back.")
				: news.value == kJudgeWaited
				? B_TRANSLATE("The VIP had to wait too long, but will be back.")
				: news.value == kJudgeNoSuite
				? B_TRANSLATE("The VIP's suite is gone, but the VIP will be "
					"back.")
				: B_TRANSLATE("The VIP did not like the suite, but will be "
					"back.");
			break;
		case kNewsWish:
			text = B_TRANSLATE("%person% is asking for: %wish%.");
			break;
		case kNewsWishDone:
			text = B_TRANSLATE("A wish came true! You earned %money%.");
			break;
		case kNewsNoMoney:
			text = B_TRANSLATE("You're out of money. Wait for new income "
				"before you build.");
			break;
		case kNewsTower:
			text = B_TRANSLATE("You did it! Your building is now a true "
				"Tower.");
			break;
		case kNewsSanta:
			text = B_TRANSLATE("Did something just fly over the roof?");
			break;
		case kNewsSeason:
			text = season_name((Season)news.value);
			break;
		case kNewsTrash:
			text = news.value == 1
				? B_TRANSLATE("The recycling center is almost full. Build "
					"another one in time.")
				: B_TRANSLATE("There is more trash than the recycling center "
					"can handle.");
			break;
		case kNewsLiftStopped:
			text = B_TRANSLATE("An elevator has stopped.");
			break;
		case kNewsLiftRuns:
			text = B_TRANSLATE("The elevator is running again.");
			break;
		case kNewsFewCustomers:
			text = B_TRANSLATE("%room% \xC2\xB7 %floor%: too few customers.");
			break;
		default:
			return false;
	}
	if (news.what != kRoomKinds) {
		text.ReplaceFirst("%room%", news.name.empty()
			? room_name(news.what) : news.name.c_str());
		text.ReplaceFirst("%floor%", floor_text(news.floor));
		text.ReplaceFirst("%place%", place_words(news.floor));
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
