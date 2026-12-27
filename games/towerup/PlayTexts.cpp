/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "PlayTexts.h"

#include <Catalog.h>
#include <NumberFormat.h>
#include <StringFormat.h>

#include <math.h>
#include <stdlib.h>

#include "People.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PlayTexts"


// #pragma mark - a new tower


const char*
site_name(Site site)
{
	return site == kCoastSite ? B_TRANSLATE("By the sea")
		: site == kMountainSite ? B_TRANSLATE("In the mountains")
		: site == kIslandSite ? B_TRANSLATE("On an island")
		: site == kDesertSite ? B_TRANSLATE("In the desert")
		: B_TRANSLATE("In the city");
}


const char*
site_note(Site site)
{
	return site == kCoastSite ? B_TRANSLATE("Busy summers")
		: site == kMountainSite ? B_TRANSLATE("Long winters, no metro")
		: site == kIslandSite ? B_TRANSLATE("Always warm, no metro")
		: site == kDesertSite ? B_TRANSLATE("Hot, and lots of sun")
		: B_TRANSLATE("Many travelers");
}


const char*
game_name(GameKind game)
{
	return game == kRelaxedGame ? B_TRANSLATE_COMMENT("Relaxed", "a game")
		: game == kFreeGame ? B_TRANSLATE("Free building")
		: B_TRANSLATE_COMMENT("Normal", "a game");
}


BString
game_note(GameKind game)
{
	if (game == kFreeGame)
		return B_TRANSLATE("The money never runs out");
	BString text(game == kRelaxedGame
		? B_TRANSLATE("Start with %money%, no fire or bomb")
		: B_TRANSLATE("Start with %money%"));
	text.ReplaceFirst("%money%", money_text(game == kRelaxedGame
		? 10000000 : 2000000));
	return text;
}


// #pragma mark - the character


const char*
character_name(Character character)
{
	switch (character) {
		case kLivingTower:
			return B_TRANSLATE("Residential tower");
		case kBusinessTower:
			return B_TRANSLATE("Business tower");
		case kHotelTower:
			return B_TRANSLATE("Hotel tower");
		case kNightTower:
			return B_TRANSLATE("Nightlife tower");
		default:
			return "";
	}
}


const char*
character_note(Character character)
{
	switch (character) {
		case kLivingTower:
			return B_TRANSLATE("Residents are happy sooner and stay longer");
		case kBusinessTower:
			return B_TRANSLATE("Offices pay a tenth more");
		case kHotelTower:
			return B_TRANSLATE("Hotel rooms fill up faster");
		case kNightTower:
			return B_TRANSLATE("A fifth more visitors in the evening");
		default:
			return "";
	}
}


const char*
character_choice(Character character)
{
	switch (character) {
		case kLivingTower:
			return B_TRANSLATE("Choose residential tower");
		case kBusinessTower:
			return B_TRANSLATE("Choose business tower");
		case kHotelTower:
			return B_TRANSLATE("Choose hotel tower");
		case kNightTower:
			return B_TRANSLATE("Choose nightlife tower");
		default:
			return B_TRANSLATE("Choose");
	}
}


// #pragma mark - assignments


const char*
task_name(TaskKind kind)
{
	switch (kind) {
		case kTaskGuests:
			return B_TRANSLATE("Full house tonight");
		case kTaskQuick:
			return B_TRANSLATE("Quick ride up");
		case kTaskGreen:
			return B_TRANSLATE("Green power");
		case kTaskShops:
			return B_TRANSLATE("Shopping street");
		case kTaskVisitors:
			return B_TRANSLATE("Everyone is coming");
		case kTaskRating:
			return B_TRANSLATE("Good food");
		case kTaskHappy:
			return B_TRANSLATE("Happy people");
		case kTaskClean:
			return B_TRANSLATE("Spotless");
		case kTaskHomes:
			return B_TRANSLATE("New neighbors");
		case kTaskOffices:
			return B_TRANSLATE("Hard at work");
		case kTaskBeach:
			return B_TRANSLATE("Beach hotel");
		case kTaskTerrace:
			return B_TRANSLATE("Drinks at sunset");
		case kTaskCool:
			return B_TRANSLATE("Cool in summer");
		case kTaskOasis:
			return B_TRANSLATE("Oasis");
		default:
			return B_TRANSLATE("Something to look at");
	}
}


static BString
with_number(const char* text, int number)
{
	// Not static: each kind has a text of its own.
	BStringFormat format(text);
	BString result;
	if (format.Format(result, number) != B_OK)
		result << number;
	return result;
}


BString
row_text(int count)
{
	return with_number(B_TRANSLATE_COMMENT("{0, plural, one{# waiting} "
		"other{# waiting}}", "people at an elevator"), count);
}


BString
task_text(const Task& task)
{
	switch (task.kind) {
		case kTaskGuests:
			return with_number(B_TRANSLATE("{0, plural, one{# hotel guest} "
				"other{# hotel guests}} in one night"), task.goal);
		case kTaskQuick:
			return B_TRANSLATE("Elevator waits under 3 minutes, all day");
		case kTaskGreen:
			return with_number(B_TRANSLATE("Make more power than you use, "
				"{0, plural, one{# day} other{# days}} in a row"), task.goal);
		case kTaskShops:
			return with_number(B_TRANSLATE("Have {0, plural, one{# shop} "
				"other{# shops}} in the tower"), task.goal);
		case kTaskVisitors:
			return with_number(B_TRANSLATE("{0, plural, one{# visitor} "
				"other{# visitors}} in one day"), task.goal);
		case kTaskRating:
		{
			BString text(B_TRANSLATE("A place to eat with %stars% stars"));
			text.ReplaceFirst("%stars%", rating_text(task.goal / 10.0f));
			return text;
		}
		case kTaskHappy:
		{
			BString text(B_TRANSLATE("Make %number%% of the people happy"));
			text.ReplaceFirst("%number%", number_text(task.goal));
			return text;
		}
		case kTaskClean:
			return with_number(B_TRANSLATE("Every hotel room clean at the "
				"end of the day, {0, plural, one{# day} other{# days}} in a "
				"row"), task.goal);
		case kTaskHomes:
			return with_number(B_TRANSLATE("{0, plural, one{# condo} "
				"other{# condos}} with residents"), task.goal);
		case kTaskOffices:
			return with_number(B_TRANSLATE("{0, plural, one{# office} "
				"other{# offices}} rented out"), task.goal);
		case kTaskBeach:
			return with_number(B_TRANSLATE("Have {0, plural, one{# hotel "
				"room} other{# hotel rooms}} in the tower"), task.goal);
		case kTaskTerrace:
			return with_number(B_TRANSLATE("{0, plural, one{# guest} "
				"other{# guests}} in your roof gardens in one day"),
				task.goal);
		case kTaskCool:
			return with_number(B_TRANSLATE("All power from sun and wind, "
				"{0, plural, one{# summer day} other{# summer days}} in a "
				"row"), task.goal);
		case kTaskOasis:
			return with_number(B_TRANSLATE("Have {0, plural, one{# roof "
				"garden, spa or aquarium} other{# roof gardens, spas or "
				"aquariums}}"), task.goal);
		default:
			return with_number(B_TRANSLATE("{0, plural, one{# different "
				"artwork} other{# different artworks}} in your lobbies"),
				task.goal);
	}
}


BString
task_part(const Task& task)
{
	if (task.kind == kTaskQuick)
		return "";
	BString text;
	if (task.kind == kTaskRating) {
		text << (task.now == 0 ? BString("\xE2\x80\x93")
			: rating_text(task.now / 10.0f)) << " / "
			<< rating_text(task.goal / 10.0f);
	} else
		text << number_text(task.now) << " / " << number_text(task.goal);
	if (task.kind == kTaskHappy)
		text << "%";
	return text;
}


IconName
task_icon(TaskKind kind)
{
	switch (kind) {
		case kTaskGuests:
		case kTaskClean:
		case kTaskBeach:
			return kIconHotel;
		case kTaskQuick:
			return kIconWait;
		case kTaskGreen:
		case kTaskCool:
			return kIconEnergy;
		case kTaskShops:
			return kIconShops;
		case kTaskVisitors:
			return kIconPeople;
		case kTaskRating:
			return kIconFood;
		case kTaskHappy:
			return kIconMood;
		case kTaskHomes:
			return kIconHomes;
		case kTaskOffices:
			return kIconOffices;
		default:
			return kIconFun;
	}
}


BString
task_reward(const Task& task)
{
	const int64_t money = World::TaskReward(task);
	return money > 0 ? money_text(money)
		: BString(B_TRANSLATE("Free elevator car"));
}


BString
task_done_text(TaskKind kind)
{
	BString text(B_TRANSLATE("Done: %name%"));
	text.ReplaceFirst("%name%", task_name(kind));
	return text;
}


// #pragma mark - guests who come back


static Person
known_person(KnownGuest guest)
{
	Person person = Person();
	person.known = guest + 1;
	return person;
}


const char*
known_name(KnownGuest guest)
{
	return person_name(known_person(guest));
}


int
known_look(KnownGuest guest)
{
	return World::KnownLook(guest);
}


const char*
known_work(KnownGuest guest)
{
	return guest == kWriter ? B_TRANSLATE_COMMENT("Writer", "a woman")
		: guest == kMusician ? B_TRANSLATE_COMMENT("Musician", "a man")
		: B_TRANSLATE_COMMENT("Astronomer", "a woman");
}


const char*
story_name(KnownGuest guest, int step)
{
	static const char* const kNames[kKnownGuests][3] = {
		{ B_TRANSLATE_MARK("A quiet place"), B_TRANSLATE_MARK("A home"),
			B_TRANSLATE_MARK("The book is done") },
		{ B_TRANSLATE_MARK("A small stage"),
			B_TRANSLATE_MARK("A big stage"),
			B_TRANSLATE_MARK("The first concert") },
		{ B_TRANSLATE_MARK("Under the sky"),
			B_TRANSLATE_MARK("Closer to the stars"),
			B_TRANSLATE_MARK("A new star") }
	};
	return step < 0 || step > 2 ? ""
		: B_TRANSLATE_NOCOLLECT(kNames[guest][step]);
}


const char*
story_text(KnownGuest guest, int step, int done)
{
	// Each: as a wish, and once it came true
	static const char* const kTexts[kKnownGuests][3][2] = {
		{ { B_TRANSLATE_MARK("Is there a library here? At home I don't write "
			"a word."),
				B_TRANSLATE_MARK("Third table, by the window. That's me, "
					"every day.") },
			{ B_TRANSLATE_MARK("I would live here. If it's quiet."),
				B_TRANSLATE_MARK("Boxes unpacked. Not a sound. Good.") },
			{ B_TRANSLATE_MARK("The last chapter is fighting back. Give me a "
				"few days."),
				B_TRANSLATE_MARK("It's about your tower. And people actually "
					"buy it!") } },
		{ { B_TRANSLATE_MARK("Got a pub I can play in? I'll do it for a "
			"beer."),
				B_TRANSLATE_MARK("Last night the whole pub sang along!") },
			{ B_TRANSLATE_MARK("That pub is getting small. Now a theater, "
				"with concerts!"),
				B_TRANSLATE_MARK("Rehearsing all day. Sorry, neighbors.") },
			{ B_TRANSLATE_MARK("Not ready yet! A few more days."),
				B_TRANSLATE_MARK("Sold out! I'm still shaking.") } },
		{ { B_TRANSLATE_MARK("Not one star to be seen down here. No roof "
			"garden?"),
				B_TRANSLATE_MARK("I sat in your roof garden all night. Worth "
					"it.") },
			{ B_TRANSLATE_MARK("Binoculars are fine. But an observatory..."),
				B_TRANSLATE_MARK("I have the key to your observatory. You "
					"won't get it back.") },
			{ B_TRANSLATE_MARK("I see something. Don't tell anyone yet. A "
				"few more nights."),
				B_TRANSLATE_MARK("A new star! I named it after your tower.") } }
	};
	if (step < 0 || step > 2)
		return "";
	if (step > done)
		return B_TRANSLATE("You'll see.");
	return B_TRANSLATE_NOCOLLECT(kTexts[guest][step][step < done]);
}


// #pragma mark - reviews


BString
review_name(const Review& review)
{
	Person person = Person();
	person.name = review.name;
	person.look = review.look;
	return person_name(person);
}


const char*
review_text(RoomKind kind, int reason)
{
	switch (reason) {
		case kLikedIt:
			return is_food(kind) || kind == kPub || kind == kPanoramaBar
					? B_TRANSLATE("It tasted great.")
				: is_hotel(kind) ? B_TRANSLATE("Slept like a log.")
				: kind == kShop ? B_TRANSLATE("Nice stuff.")
				: kind == kCinema ? B_TRANSLATE("Great movie!")
				: kind == kTheater ? B_TRANSLATE("What a night!")
				: B_TRANSLATE("I'll be back.");
		case kGoodPrice:
			return B_TRANSLATE("Good, and not expensive.");
		case kGoodView:
			return B_TRANSLATE("What a view!");
		case kVeryFine:
			return B_TRANSLATE("Beautiful place.");
		case kWaitedLong:
			return B_TRANSLATE("Waited forever for the elevator.");
		case kTooExpensive:
			return B_TRANSLATE("Good, but pricey.");
		case kTooBusy:
			return B_TRANSLATE("Way too crowded.");
		case kTooLoud:
			return B_TRANSLATE("Noisy neighbors.");
		default:
			return "";
	}
}


BString
rating_text(float rating)
{
	BString text;
	BNumberFormat format;
	format.SetPrecision(1);
	if (format.Format(text, (double)rating) != B_OK)
		text.SetToFormat("%.1f", rating);
	return text;
}


BString
rating_stars(float rating)
{
	return stars_text((int)roundf(rating));
}


// #pragma mark - the explanation


const char*
guide_name(int step)
{
	switch (step) {
		case 1:
			return B_TRANSLATE("Build a lobby");
		case 2:
			return B_TRANSLATE("Build an office");
		case 3:
			return B_TRANSLATE("The way up");
		case 4:
			return B_TRANSLATE("Build a condo");
		case 5:
			return B_TRANSLATE("Lunchtime");
		default:
			return B_TRANSLATE("Now it's your tower");
	}
}


const char*
guide_text(int step)
{
	switch (step) {
		case 1:
			return B_TRANSLATE("Choose Lobby & elevators, then Lobby. Drag "
				"along the street until the frame is full.");
		case 2:
			return B_TRANSLATE("Choose Offices & condos, then Office. Click "
				"above the lobby.");
		case 3:
			return B_TRANSLATE("Choose Lobby & elevators. Put down stairs, "
				"or drag an elevator up from the lobby.");
		case 4:
			return B_TRANSLATE("Choose Offices & condos, then Studio or "
				"Condo. Residents hate noise.");
		case 5:
			return B_TRANSLATE("Choose Shops & food, then Fast food or "
				"Coffee bar. The offices come here for lunch.");
		default:
			return B_TRANSLATE("Click the numbers at the top. They show what "
				"the next star needs.");
	}
}


// #pragma mark - news


const char*
feast_text(Feast feast)
{
	switch (feast) {
		case kSpringMarket:
			return B_TRANSLATE("Spring market! Stalls on the street today.");
		case kSummerParty:
			return B_TRANSLATE("Summer party in the roof garden tonight!");
		case kHarvestDinner:
			return B_TRANSLATE("Harvest dinner! One long table in the lobby "
				"tonight.");
		case kEveningOfLights:
			return B_TRANSLATE("Evening of lights! The tree on the street "
				"goes on tonight.");
		default:
			return "";
	}
}


bool
play_news_text(const World& world, const News& news, BString& text)
{
	switch (news.kind) {
		case kNewsTaskDone:
			text = task_done_text((TaskKind)news.value);
			return true;
		case kNewsCharacter:
			text = B_TRANSLATE("Three stars! What kind of tower will it be?");
			return true;
		case kNewsFeast:
			text = feast_text((Feast)news.value);
			return !text.IsEmpty();
		case kNewsStory:
		{
			const KnownGuest guest = (KnownGuest)(news.value / 4);
			const int step = news.value % 4;
			if (guest < 0 || guest >= kKnownGuests)
				return false;
			text = step == 0 ? story_text(guest, 0, 0)
				: story_text(guest, step - 1, step);
			return true;
		}
		default:
			return false;
	}
}
