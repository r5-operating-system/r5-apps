/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to do and to see in the tower besides building: tasks, guests
 * who come back, reviews, feasts, small surprises and the figures of the
 * seasons.
 */


#include "World.h"

#include <math.h>

#include <algorithm>

#include "People.h"


// Between a ghost and the wall, in cells
static const int kGhostSpace = 2;
// A home without more noise than this is a quiet one.
static const float kQuiet = 0.1f;
static const float kGoodEnough = 0.45f;
// How long the last step of a story takes
static const int kStoryDays = 3;
// Three minutes, in ticks
static const float kShortWait = 3 * kDayTicks / 1440.0f;


// The same for a day in every tower, and it changes nothing else.
static unsigned
luck_of(int day)
{
	unsigned number = (unsigned)day * 2654435761u;
	number ^= number >> 15;
	number *= 2246822519u;
	return number ^ number >> 13;
}


// #pragma mark - seasons


Season
World::_SeasonOf(int day) const
{
	const int quarter = day / kQuarterDays % 4;
	return fSite == kMountainSite && quarter == kAutumn ? kWinter
		: (Season)quarter;
}


int
World::Temperature() const
{
	// By day, in spring, summer, autumn and winter
	static const int kUsual[kSites][4] = {
		{ 14, 24, 13, 4 },		// city
		{ 14, 23, 14, 7 },		// by the sea
		{ 8, 17, -2, -4 },		// mountains: autumn is winter there
		{ 27, 31, 28, 25 },		// island
		{ 25, 38, 26, 16 }		// desert
	};
	static const int kSwing[kSites] = { 5, 3, 5, 2, 10 };
	const int part = Day() / kQuarterDays % 4;
	// Warmest at three in the afternoon
	const float hour = cosf((Minute() - 900) * 2 * (float)M_PI / 1440);
	// One day is not the other.
	const int other = Day() * 7 % 5 - 2;
	int degrees = kUsual[fSite][part] + other
		+ (int)roundf(kSwing[fSite] * (hour - 0.5f));
	if (fWeather == kClear && hour > 0)
		degrees += 2;
	if (fWeather == kRain)
		return std::max(2, degrees - 3);
	if (fWeather == kSnow)
		return std::min(0, degrees - 3);
	return degrees;
}


World::Past
World::SoFar() const
{
	Past past = fSoFar;
	past.money = fBalance;
	past.people = fPopulation;
	past.mood = fDays == 0 ? MeanMood() : fSoFar.mood / fDays;
	past.wait = fWaitDays == 0 ? MeanWait() : fSoFar.wait / fWaitDays;
	return past;
}


void
World::_KeepQuarter()
{
	fHistory.push_back(SoFar());
	if (fHistory.size() > kMostPast)
		fHistory.erase(fHistory.begin());
	fSoFar = Past();
	fDays = 0;
	fWaitDays = 0;
}


float
World::MeanMood() const
{
	float mood = 0;
	int count = 0;
	for (const auto& pair : fPeople) {
		const Person& person = pair.second;
		if (person.kind == kResident || person.kind == kChild
			|| person.kind == kWorker) {
			mood += std::min(person.mood, 1 - person.stress);
			count++;
		}
	}
	return count == 0 ? 0 : mood / count;
}


// #pragma mark - feasts and surprises


void
World::_ChooseFeast()
{
	fFeast = kNoFeast;
	if (fStars < 2 || Day() % kQuarterDays != 1)
		return;
	const Feast feast = (Feast)(kSpringMarket + Quarter());
	if (feast == kSummerParty && !_HasReached(kRoofGarden))
		return;
	fFeast = feast;
	// It does not rain on a feast.
	if (fWeather == kRain)
		fWeather = kCloudy;
	_Tell(kNewsFeast, -1, -1, feast);
}


Feast
World::FeastNow() const
{
	static const struct {
		int		from;
		int		to;
	} kHours[kFeasts] = { { 0, 0 }, { 600, 1020 }, { 1080, 1430 },
		{ 1050, 1320 }, { 1020, 1430 } };
	return Minute() >= kHours[fFeast].from && Minute() < kHours[fFeast].to
		? fFeast : kNoFeast;
}


bool
World::Celebrates() const
{
	return Day() == fPartyDay && Minute() >= 1140;
}


bool
World::HasRainbow() const
{
	return fWeather == kRain && luck_of(Day()) % 2 == 0 && Minute() >= 900
		&& Minute() < 1050;
}


float
World::ShootingStar() const
{
	const unsigned luck = luck_of(Day());
	if (fWeather != kClear || luck % 3 != 0)
		return -1;
	// Late in the evening
	const int start = (1330 + luck / 3 % 80) * kDayTicks / 1440;
	const int since = fTick % kDayTicks - start;
	return since < 0 || since >= 30 ? -1 : since / 30.0f;
}


bool
World::Ghost(int& floor, float& x, int* _way) const
{
	const unsigned luck = luck_of(Day() + 1000);
	const int start = 100 * kDayTicks / 1440;
	const int since = fTick % kDayTicks - start;
	if (luck % 4 != 0 || since < 0 || since >= 300)
		return false;
	const int top = TopFloor();
	if (top < 5)
		return false;
	floor = 1 + luck / 4 % top;
	// Along the longest piece of this floor
	int best = 0;
	int from = 0;
	int length = 0;
	for (int i = 0; i <= kCells; i++) {
		if (i < kCells && HasGround(floor, i)) {
			length++;
			continue;
		}
		if (length > best) {
			best = length;
			from = i - length;
		}
		length = 0;
	}
	if (best < 10)
		return false;
	const float way = since / 300.0f;
	const bool right = (luck & 0x10000) != 0;
	x = from + kGhostSpace + (best - 2 * kGhostSpace)
		* (right ? way : 1 - way);
	if (_way != NULL)
		*_way = right ? 1 : -1;
	return true;
}


// #pragma mark - reviews


void
World::_WriteReview(Room& room, const Person& person)
{
	const unsigned luck = luck_of(person.id);
	int stars = 4;
	int reason = room.fine ? kVeryFine : kLikedIt;
	const auto less = [&](int by, int why) {
		// What was worst is what they tell.
		if (4 - stars < by)
			reason = why;
		stars -= by;
	};
	if (person.stress > 0.15f)
		less(person.stress > 0.35f ? 2 : 1, kWaitedLong);
	if (has_price(room.kind) && room.rent >= 2)
		less(room.rent - 1, kTooExpensive);
	if (is_venue(room.kind) && (int)room.inside.size() >= 5
		&& (int)room.inside.size() * 10 >= _Room(room) * 9) {
		less(1, kTooBusy);
	}
	if (is_hotel(room.kind)) {
		float noise = 0;
		Quality(room, &noise, NULL);
		if (noise > 0.3f)
			less(2, kTooLoud);
	}
	if (stars == 4) {
		if (has_price(room.kind) && room.rent == 0) {
			stars++;
			reason = kGoodPrice;
		} else if (room.floor >= 30 && luck % 2 == 0) {
			stars++;
			reason = kGoodView;
		} else if (room.fine || luck % 5 < 3)
			stars++;
	}
	stars = std::max(1, stars);

	room.rating = room.rated == 0 ? stars
		: room.rating + (stars - room.rating)
			/ std::min(20, room.rated + 1);
	room.rated++;
	const Review review = { person.name, person.look, stars, reason, Day() };
	room.reviews.insert(room.reviews.begin(), review);
	if (room.reviews.size() > 5)
		room.reviews.pop_back();
	// What was said long ago counts less.
	if (++room.said[reason] > 40) {
		for (int& times : room.said)
			times /= 2;
	}
}


int
World::MostSaid(const Room& room)
{
	const int* const most = std::max_element(room.said,
		room.said + kReviewReasons);
	return most[0] == 0 ? -1 : most - room.said;
}


// #pragma mark - what the tower is known for


bool
World::Choose(Character character)
{
	if (!CanChoose() || character <= kNoCharacter || character >= kCharacters)
		return false;
	fCharacter = character;
	fChanges++;
	return true;
}


bool
World::_ComesByAir() const
{
	const Room* const pad = _First(kHelipad);
	return pad != NULL && pad->IsReady() && fWeather < kRain;
}


bool
World::_HasReached(RoomKind kind, bool unready)
{
	for (const auto& pair : fRooms) {
		if (pair.second.kind == kind && pair.second.fire == 0
			&& (unready || pair.second.IsReady())
			&& CanReach(pair.second.floor, pair.second.x)) {
			return true;
		}
	}
	return false;
}


// #pragma mark - tasks


int64_t
World::TaskReward(const Task& task)
{
	switch (task.kind) {
		case kTaskGuests:
			return 20000 + 1000 * (int64_t)task.goal;
		case kTaskQuick:
			return 0;
		case kTaskGreen:
			return 80000;
		case kTaskShops:
			return 30000;
		case kTaskVisitors:
			return 10000 + 200 * (int64_t)task.goal;
		case kTaskRating:
			return 40000;
		case kTaskHappy:
			return 60000;
		case kTaskClean:
			return 50000;
		case kTaskHomes:
		case kTaskOffices:
			return 20000 + 2000 * (int64_t)task.goal;
		case kTaskBeach:
			return 5000 * (int64_t)task.goal;
		case kTaskCool:
			return 100000;
		case kTaskOasis:
			return 60000;
		default:
			return 30000;
	}
}


void
World::SetTasks(bool on)
{
	fHasTasks = on;
	fTasks.clear();
	if (on)
		_NewTasks();
}


// How far it is now, for what can be counted at any time
int
World::_TaskNow(TaskKind kind) const
{
	int number = 0;
	for (const auto& pair : fRooms) {
		const Room& room = pair.second;
		if (!room.IsReady())
			continue;
		switch (kind) {
			case kTaskGuests:
				number += is_hotel(room.kind) && room.state == kUsed
					? room_type(room.kind).people : 0;
				break;
			case kTaskShops:
				number += room.kind == kShop;
				break;
			case kTaskVisitors:
				number += is_venue(room.kind) ? room.today : 0;
				break;
			case kTaskRating:
				if (is_food(room.kind) && room.rated >= 10) {
					number = std::max(number,
						(int)(room.rating * 10 + 0.5f));
				}
				break;
			case kTaskHomes:
				number += is_home(room.kind) && room.state == kUsed;
				break;
			case kTaskOffices:
				number += room.kind == kOffice && room.state == kUsed;
				break;
			case kTaskBeach:
				number += is_hotel(room.kind);
				break;
			case kTaskTerrace:
				number += room.kind == kRoofGarden ? room.today : 0;
				break;
			case kTaskOasis:
				number += room.kind == kRoofGarden || room.kind == kSpa
					|| room.kind == kAquarium;
				break;
			default:
				break;
		}
	}
	if (kind == kTaskHappy)
		number = fPopulation < 50 ? 0 : (int)(MeanMood() * 100);
	else if (kind == kTaskArt)
		number = ArtPieces();
	return number;
}


// Something that fits this tower and is not done already
bool
World::_FreshTask(Task& task)
{
	int beds = 0;
	int hotels = 0;
	for (const auto& pair : fRooms) {
		if (is_hotel(pair.second.kind)) {
			beds += room_type(pair.second.kind).people;
			hotels++;
		}
	}
	const int first = _Random(kTaskKinds);
	for (int i = 0; i < kTaskKinds; i++) {
		const TaskKind kind = (TaskKind)((first + i) % kTaskKinds);
		bool there = kind == task.kind && task.goal > 0;
		for (const Task& other : fTasks)
			there = there || other.kind == kind;
		if (there)
			continue;
		const int now = _TaskNow(kind);
		int goal = 0;
		switch (kind) {
			case kTaskGuests:
				if (fStars >= 2)
					goal = std::max(6, (beds * 5 / 4 + 3) / 2 * 2);
				break;
			case kTaskQuick:
				if (fLastWait > kShortWait)
					goal = 1;
				break;
			case kTaskGreen:
			{
				const Energy energy = EnergyOf(TheSeason(), kClear);
				if (fStars >= 2 && energy.sun + energy.wind
						< energy.gas + energy.power) {
					goal = kQuarterDays;
				}
				break;
			}
			case kTaskShops:
				if (fStars >= 2)
					goal = now + 2;
				break;
			case kTaskVisitors:
				goal = std::max(60, (fLastVisitors * 5 / 4 + 9) / 10 * 10);
				break;
			case kTaskRating:
				if (now < 45)
					goal = 45;
				break;
			case kTaskHappy:
				if (fPopulation >= 50 && now < 80)
					goal = 85;
				break;
			case kTaskClean:
				if (hotels >= 6)
					goal = kQuarterDays;
				break;
			case kTaskHomes:
				goal = now + 4;
				break;
			case kTaskOffices:
				goal = now + 4;
				break;
			case kTaskArt:
				if (now < 3)
					goal = now + 1;
				break;
			case kTaskBeach:
				if (fSite == kIslandSite && fStars >= 2)
					goal = now < 40 ? now + 10 - now % 10 : now + 10;
				break;
			case kTaskTerrace:
				if (fSite == kIslandSite && _HasReached(kRoofGarden))
					goal = 30;
				break;
			case kTaskCool:
				if (fSite == kDesertSite && fStars >= 2
					&& TheSeason() <= kSummer) {
					goal = 2;
				}
				break;
			case kTaskOasis:
				if (fSite == kDesertSite && fStars >= 2)
					goal = now + 2;
				break;
			default:
				break;
		}
		if (goal == 0)
			continue;
		task.kind = kind;
		task.goal = goal;
		task.now = kind == kTaskGreen || kind == kTaskClean
			|| kind == kTaskQuick || kind == kTaskCool ? 0 : now;
		task.done = false;
		return true;
	}
	return false;
}


void
World::_NewTasks()
{
	fTasks.erase(std::remove_if(fTasks.begin(), fTasks.end(),
		[](const Task& task) { return task.done; }), fTasks.end());
	while ((int)fTasks.size() < kTasks) {
		Task task = Task();
		if (!_FreshTask(task))
			break;
		fTasks.push_back(task);
	}
}


bool
World::SwapTask(int index)
{
	if (index < 0 || index >= (int)fTasks.size() || !CanSwapTask()
		|| fTasks[index].done) {
		return false;
	}
	Task task = fTasks[index];
	if (!_FreshTask(task))
		return false;
	fTasks[index] = task;
	fSwapDay = Day();
	return true;
}


void
World::_CheckTasks(bool endOfDay)
{
	for (Task& task : fTasks) {
		if (task.done)
			continue;
		switch (task.kind) {
			case kTaskGreen:
				if (endOfDay) {
					// _NewDay() did not change the weather yet.
					const Energy energy = EnergyOf(_SeasonOf(Day() - 1),
						fWeather);
					task.now = energy.sun + energy.wind
						>= energy.gas + energy.power ? task.now + 1 : 0;
				}
				break;
			case kTaskCool:
				if (endOfDay && _SeasonOf(Day() - 1) == kSummer) {
					const Energy energy = EnergyOf(kSummer, fWeather);
					task.now = energy.sun + energy.wind >= energy.power
						? task.now + 1 : 0;
				}
				break;
			case kTaskClean:
				if (endOfDay)
					task.now = DirtyRooms() == 0 ? task.now + 1 : 0;
				break;
			case kTaskQuick:
				if (endOfDay) {
					int carried = 0;
					for (const auto& pair : fLifts)
						carried += pair.second.carried;
					task.now = carried >= 50 && fLastWait < kShortWait;
				}
				break;
			case kTaskVisitors:
				// The rooms begin at 0 in the new day.
				task.now = endOfDay ? fLastVisitors : _TaskNow(task.kind);
				break;
			default:
				task.now = _TaskNow(task.kind);
				break;
		}
		if (task.now < task.goal)
			continue;
		task.done = true;
		const int64_t reward = TaskReward(task);
		if (reward > 0)
			_Pay(reward, &Balance::other);
		else
			fFreeCars++;
		_Tell(kNewsTaskDone, -1, -1, task.kind, reward);
	}
}


// #pragma mark - guests who come back


static const int kKnownLooks[kKnownGuests] = { 6, 15, 8 };
// The number of stars from which each of them comes
static const int kKnownFrom[kKnownGuests] = { 2, 3, 4 };


RoomKind
World::StoryPlace(KnownGuest guest, int step)
{
	static const RoomKind kSteps[kKnownGuests][3] = {
		{ kLibrary, kHomeSmall, kRoomKinds },
		{ kPub, kTheater, kRoomKinds },
		{ kRoofGarden, kObservatory, kRoomKinds }
	};
	return step < 0 || step > 2 ? kRoomKinds : kSteps[guest][step];
}


int
World::KnownLook(KnownGuest guest)
{
	return kKnownLooks[guest];
}


int
World::FindKnown(KnownGuest guest) const
{
	for (const auto& pair : fPeople) {
		if (pair.second.known == guest + 1
			&& std::find(fGone.begin(), fGone.end(), pair.first)
				== fGone.end()) {
			return pair.first;
		}
	}
	return -1;
}


// At the start of a day: a step is done, or someone comes for the first time.
void
World::_CheckStories()
{
	bool isNew = false;
	for (int i = 0; i < kKnownGuests; i++) {
		Story& story = fStories[i];
		const KnownGuest guest = (KnownGuest)i;
		if (story.step < 0) {
			// Not two on one day
			if (isNew || fStars < kKnownFrom[i])
				continue;
			isNew = true;
			story.step = 0;
			story.since = Day();
			_Tell(kNewsStory, -1, -1, i * 4);
			continue;
		}
		if (story.step > 2 || story.since >= Day())
			continue;
		int64_t money = 0;
		if (story.step == 2) {
			if (Day() - story.since < kStoryDays)
				continue;
			money = 60000 + 30000 * i;
			_Pay(money, &Balance::other);
		} else if (guest == kWriter && story.step == 1) {
			// _LetRooms() finds her a home.
			continue;
		} else {
			const RoomKind place = StoryPlace(guest, story.step);
			bool there = false;
			for (const auto& pair : fRooms) {
				const Room& room = pair.second;
				// The musician waits for a concert.
				there = there || (room.kind == place && room.fire == 0
					&& room.IsReady()
					&& (place != kTheater || room.look == 1)
					&& CanReach(room.floor, room.x));
			}
			if (!there)
				continue;
		}
		story.step++;
		story.since = Day();
		_Tell(kNewsStory, -1, FindKnown(guest), i * 4 + story.step, money);
	}
}


// Before others get it: a home that is quiet enough for the writer
bool
World::_WriterTakes(Room& room)
{
	Story& story = fStories[kWriter];
	float noise = 1;
	if (story.step != 1 || story.since >= Day() || !is_home(room.kind)
		|| Quality(room, &noise, NULL) < kGoodEnough || noise > kQuiet) {
		return false;
	}
	_TakeHome(room, kWriter);
	story.step++;
	story.since = Day();
	_Tell(kNewsStory, room.id, FindKnown(kWriter), kWriter * 4 + story.step);
	return true;
}


// Moves in alone, as other people do
void
World::_TakeHome(Room& room, KnownGuest guest)
{
	const int visitor = FindKnown(guest);
	if (visitor >= 0)
		_Forget(visitor);
	room.state = kUsed;
	room.since = Day();
	room.household = kSingle;
	Person& person = _Add(kResident, room.id);
	person.look = kKnownLooks[guest];
	person.known = guest + 1;
	person.until = fTick + 20;
	room.people.push_back(person.id);
	if (!room.rented) {
		room.paid = IncomeOf(room);
		room.earned += room.paid;
		_Pay(room.paid, &Balance::homes);
	}
}


// Once a day each of them comes by.
void
World::_SendKnown()
{
	if (Minute() < 660 || Minute() > 1200)
		return;
	for (int i = 0; i < kKnownGuests; i++) {
		Story& story = fStories[i];
		if (story.step < 0 || story.came == Day()
			|| FindKnown((KnownGuest)i) >= 0) {
			continue;
		}
		// Where they like to be; before that, anywhere
		RoomKind place = kRoomKinds;
		if (story.step >= 2 && i != kWriter)
			place = StoryPlace((KnownGuest)i, 1);
		else if (story.step >= 1)
			place = StoryPlace((KnownGuest)i, 0);
		int id = -1;
		int other = -1;
		for (const auto& pair : fRooms) {
			const Room& room = pair.second;
			if (!is_venue(room.kind) || room.fire > 0 || !IsOpen(room)
				|| !CanReach(room.floor, room.x)
				|| (int)room.inside.size() >= _Room(room)) {
				continue;
			}
			if (room.kind == place)
				id = room.id;
			else if (is_food(room.kind))
				other = room.id;
		}
		// A place that opens in the evening is worth waiting for.
		if (id < 0 && Minute() > 1140)
			id = other;
		if (id < 0 && place == kRoomKinds)
			id = other;
		if (id < 0)
			continue;
		story.came = Day();
		Person& person = _Add(kVisitor, -1);
		person.look = kKnownLooks[i];
		person.known = i + 1;
		_Go(person, id);
	}
}


void
World::SetStory(KnownGuest guest, int step)
{
	fStories[guest].step = step;
	fStories[guest].since = std::max(0, Day() - kStoryDays);
}


void
World::SetTask(int index, TaskKind kind, int goal)
{
	if (index >= (int)fTasks.size())
		fTasks.resize(index + 1);
	fTasks[index] = { kind, goal, 0, false };
}


// #pragma mark - the explanation


static const int kGuideLobby = 24;


bool
World::CheckGuide()
{
	bool done = false;
	if (fGuide > 1 && fGuide < kGuideSteps) {
		// Without a lobby, after Undo for one, there is no place for the rest.
		bool lobby = false;
		for (int x = 0; x < kCells && !lobby; x++)
			lobby = GroundAt(0, x) == kLobby;
		if (!lobby) {
			fGuide = 1;
			return false;
		}
	}
	switch (fGuide) {
		case 1:
			// A lobby that is wide enough for all that comes next
		{
			int cells = 0;
			for (int x = 0; x < kCells; x++)
				cells += GroundAt(0, x) == kLobby;
			done = cells >= kGuideLobby;
			break;
		}
		case 2:
			done = Count(kOffice) > 0;
			break;
		case 3:
			done = _HasReached(kOffice, true);
			break;
		case 4:
			done = Count(kHomeSmall) + Count(kHomeMedium)
				+ Count(kHomeLarge) > 0;
			break;
		case 5:
			done = Count(kFastFood) + Count(kCoffeeBar) + Count(kPub) > 0;
			break;
		default:
			// The last one only says where the next star is seen.
			break;
	}
	if (done)
		fGuide++;
	return done;
}


// Where this step can be done, as low and as far to the left as it goes: then
// the rest of the lobby stays free for the next steps. Of the rooms that a
// step offers the widest that fits, so that the others fit too.
GuideSpot
World::TheGuideSpot()
{
	int left = kCells;
	int right = -1;
	for (int x = 0; x < kCells; x++) {
		if (GroundAt(0, x) == kLobby) {
			left = std::min(left, x);
			right = x;
		}
	}
	const int lobby = kGuideLobby;
	if (fGuide == 1) {
		const int x = right < 0 ? (kCells - lobby) / 2
			: std::min(left, kCells - lobby);
		return { 0, 0, x, lobby };
	}
	const GuideSpot none = { 0, 0, 0, 0 };
	if (right < 0)
		return none;
	const auto fits = [](BuildResult result) {
		return result == kBuilt || result == kNoMoney;
	};
	if (fGuide == 3) {
		// Stairs or an elevator, the player chooses.
		const int cells = std::max(room_type(kStairs).cells,
			lift_type(kNormalLift).cells);
		for (const bool both : { true, false }) {
			for (int x = left; x + cells <= right + 1; x++) {
				if (fits(Build(kStairs, 0, x, true)) && (!both
						|| fits(BuildLift(kNormalLift, 0, 1, x, true)))) {
					return { 0, 1, x, cells };
				}
			}
		}
		return none;
	}
	static const RoomKind kOffers[][3] = {
		{ kOffice, kRoomKinds, kRoomKinds },
		{ kHomeMedium, kHomeSmall, kRoomKinds },
		{ kFastFood, kCoffeeBar, kRoomKinds }
	};
	if (fGuide != 2 && fGuide != 4 && fGuide != 5)
		return none;
	const RoomKind* const offers = kOffers[fGuide == 2 ? 0 : fGuide - 3];
	for (int i = 0; offers[i] != kRoomKinds; i++) {
		const RoomType& type = room_type(offers[i]);
		for (int floor = 1; floor < 8; floor++) {
			for (int x = left; x + type.cells <= right + 1; x++) {
				if (fits(Build(offers[i], floor, x, true)))
					return { floor, floor + type.floors - 1, x, type.cells };
			}
		}
	}
	return none;
}
