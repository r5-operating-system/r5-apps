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
		: B_TRANSLATE("In the city");
}


const char*
site_note(Site site)
{
	return site == kCoastSite ? B_TRANSLATE("Busy summers")
		: site == kMountainSite ? B_TRANSLATE("Long winters, no metro")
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
task_text(const Task& task)
{
	switch (task.kind) {
		case kTaskGuests:
			return with_number(B_TRANSLATE("{0, plural, one{# hotel guest} "
				"other{# hotel guests}} in one night"), task.goal);
		case kTaskQuick:
			return B_TRANSLATE("A whole day with elevator waits under 3 "
				"minutes");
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
			return kIconHotel;
		case kTaskQuick:
			return kIconWait;
		case kTaskGreen:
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
	BString text(B_TRANSLATE("Assignment done: %name%"));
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
		{ { B_TRANSLATE_MARK("Ada is looking for a library to write in."),
				B_TRANSLATE_MARK("Ada writes in your library every day.") },
			{ B_TRANSLATE_MARK("Ada would like a condo without noise."),
				B_TRANSLATE_MARK("Ada lives in your tower now.") },
			{ B_TRANSLATE_MARK("Ada needs a few more days to write."),
				B_TRANSLATE_MARK("It is about your tower, and it sells "
					"well.") } },
		{ { B_TRANSLATE_MARK("Bas is looking for a pub to play in."),
				B_TRANSLATE_MARK("Bas plays in your pub.") },
			{ B_TRANSLATE_MARK("Bas would like to play in a theater with "
					"concerts."),
				B_TRANSLATE_MARK("Bas is rehearsing in your theater.") },
			{ B_TRANSLATE_MARK("Bas needs a few more days to rehearse."),
				B_TRANSLATE_MARK("Every seat was taken.") } },
		{ { B_TRANSLATE_MARK("Nora is looking for a roof garden to see the "
					"stars."),
				B_TRANSLATE_MARK("Nora comes to your roof garden.") },
			{ B_TRANSLATE_MARK("Nora would like an observatory."),
				B_TRANSLATE_MARK("Nora works in your observatory.") },
			{ B_TRANSLATE_MARK("Nora needs a few more nights."),
				B_TRANSLATE_MARK("Nora found one, and named it after your "
					"tower.") } }
	};
	if (step < 0 || step > 2)
		return "";
	if (step > done)
		return B_TRANSLATE("You will hear about this later.");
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
				: is_hotel(kind) ? B_TRANSLATE("I slept well.")
				: kind == kShop ? B_TRANSLATE("They have nice things.")
				: kind == kCinema ? B_TRANSLATE("What a good movie!")
				: kind == kTheater ? B_TRANSLATE("What a beautiful evening!")
				: B_TRANSLATE("I'll come back here.");
		case kGoodPrice:
			return B_TRANSLATE("Good, and not expensive.");
		case kGoodView:
			return B_TRANSLATE("You can see the whole city from here.");
		case kVeryFine:
			return B_TRANSLATE("Everything looks beautiful.");
		case kWaitedLong:
			return B_TRANSLATE("I had to wait for the elevator too long.");
		case kTooExpensive:
			return B_TRANSLATE("Good, but expensive.");
		case kTooBusy:
			return B_TRANSLATE("It was very crowded.");
		case kTooLoud:
			return B_TRANSLATE("The neighbors were loud.");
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
			return B_TRANSLATE("Make a way up");
		case 4:
			return B_TRANSLATE("Build a condo");
		case 5:
			return B_TRANSLATE("Give them something to eat");
		default:
			return B_TRANSLATE("Now it's your tower");
	}
}


const char*
guide_text(int step)
{
	switch (step) {
		case 1:
			return B_TRANSLATE("Click Lobby & elevators and pick Lobby. Drag "
				"along the street until it is as wide as the frame.");
		case 2:
			return B_TRANSLATE("Click Offices & condos, pick Office and "
				"click above the lobby.");
		case 3:
			return B_TRANSLATE("Click Lobby & elevators. Pick Stairs, or "
				"pick Elevator and drag it up from the lobby.");
		case 4:
			return B_TRANSLATE("Click Offices & condos, pick Studio or Condo "
				"and give it a place away from noise.");
		case 5:
			return B_TRANSLATE("Click Shops & food and pick Fast food or "
				"Coffee bar. People in the offices like to have lunch.");
		default:
			return B_TRANSLATE("Click the figures at the top to see what you "
				"need for the next star.");
	}
}


// #pragma mark - news


const char*
feast_text(Feast feast)
{
	switch (feast) {
		case kSpringMarket:
			return B_TRANSLATE("Spring market! There are stalls on the "
				"street today.");
		case kSummerParty:
			return B_TRANSLATE("Tonight is the summer party in the roof "
				"garden.");
		case kHarvestDinner:
			return B_TRANSLATE("Tonight everyone eats at one long table in "
				"the lobby.");
		case kEveningOfLights:
			return B_TRANSLATE("Tonight the lights go on in the tree on the "
				"street.");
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
			text = B_TRANSLATE("Three stars! Choose a character for your "
				"tower.");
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
