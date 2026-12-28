/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the builders do in rooms that are there, and what they find under the
 * ground.
 */


#include <algorithm>

#include "World.h"


static const int kHour = kDayTicks / 24;


// #pragma mark - remodeling


bool
World::CanRemodel(RoomKind kind)
{
	return !is_ground(kind) && !is_find(kind) && kind != kTheater
		&& kind != kLobbyArt
		&& (looks_of(kind, false) > 1 || can_be_fine(kind));
}


bool
World::CanRemodel(const Room& room, WorkKind work) const
{
	const Person* const judge = FindPerson(fJudge);
	return CanRemodel(room.kind) && room.IsReady() && room.fire == 0
		&& (judge == NULL || judge->room != room.id)
		&& (work == kPaintWork
			|| (work == kStyleWork && looks_of(room.kind, false) > 1)
			|| (work == kLuxuryWork && (room.fine || CanSetFine(room))));
}


int64_t
World::WorkCost(const Room& room, WorkKind work)
{
	return work == kPaintWork ? LookCost(room.kind) / 3
		: work == kLuxuryWork && !room.fine ? FineCost(room.kind)
		: LookCost(room.kind);
}


int
World::WorkTicks(RoomKind kind, WorkKind work)
{
	switch (work) {
		case kPaintWork:
			return kHour;
		case kStyleWork:
			return 3 * kHour;
		case kLuxuryWork:
		case kOpeningWork:
			return 6 * kHour;
		default:
			return BuildTicks(kind);
	}
}


const Plan*
World::PlanFor(int id) const
{
	const auto has = [id](const std::vector<int>& rooms) {
		return std::find(rooms.begin(), rooms.end(), id) != rooms.end();
	};
	for (size_t i = 0; i < fPlans.size(); i++) {
		if (has(fPlans[i].busy) || has(fPlans[i].rest))
			return fPlans.data() + i;
	}
	return NULL;
}


std::vector<int>
World::RoomsFor(int id, WorkKind work, int look, bool all) const
{
	std::vector<int> rooms;
	const Room* const first = FindRoom(id);
	if (first == NULL || (work != kPaintWork
			&& (look < 0 || look >= looks_of(first->kind,
				work == kLuxuryWork)))) {
		return rooms;
	}
	const auto check = [&](const Room& room) {
		const bool same = room.look == look
			&& room.fine == (work == kLuxuryWork);
		if (CanRemodel(room, work) && PlanFor(room.id) == NULL
			&& (work == kPaintWork || !same)) {
			rooms.push_back(room.id);
		}
	};
	if (!all) {
		check(*first);
		return rooms;
	}
	for (const auto& pair : fRooms) {
		if (pair.second.kind == first->kind)
			check(pair.second);
	}
	std::stable_sort(rooms.begin(), rooms.end(), [this](int one, int other) {
		return FindRoom(one)->floor < FindRoom(other)->floor;
	});
	return rooms;
}


void
World::_StartWork(Room& room, WorkKind work, int look)
{
	room.work = work;
	room.toLook = work == kPaintWork ? room.look : look;
	room.toFine = work == kLuxuryWork || (work == kPaintWork && room.fine);
	room.rises = false;
	room.ready = fTick + WorkTicks(room.kind, work);
	fWorks.insert(room.id);
	// Everyone goes out, and comes back when they are done.
	_SendHome(room);
	_Changed();
}


void
World::_EndWork(Room& room)
{
	const WorkKind work = room.work;
	room.work = kNewWork;
	if (work == kOpeningWork)
		room.since = Day();
	else
		room.fresh = Day() + kQuarterDays;
	_Dress(room, room.toLook, room.toFine);
	room.toLook = 0;
	room.toFine = false;
	// Who is still on the way out turns round.
	for (const int id : room.people) {
		Person& person = *FindPerson(id);
		if ((person.errand & kSentOut) == 0
			|| (person.kind == kWorker && Minute() >= 960)) {
			continue;
		}
		if (person.state == kOutside)
			person.until = std::min(person.until, fTick + 1);
		else if (person.state != kInside && person.toRoom < 0)
			_Go(person, room.id);
	}
}


bool
World::Remodel(int id, WorkKind work, int look, bool all)
{
	const std::vector<int> rooms = RoomsFor(id, work, look, all);
	int64_t cost = 0;
	for (const int room : rooms)
		cost += WorkCost(*FindRoom(room), work);
	if (rooms.empty() || !CanPay(cost))
		return false;
	_Pay(-cost, &Balance::building);
	if (rooms.size() == 1)
		_StartWork(*FindRoom(rooms[0]), work, look);
	else {
		// Those that are of the finer class already cost less.
		for (const bool fine : { false, true }) {
			Plan plan = Plan();
			plan.kind = FindRoom(id)->kind;
			plan.work = work;
			plan.look = look;
			for (const int room : rooms) {
				if (work != kLuxuryWork ? !fine : FindRoom(room)->fine == fine)
					plan.rest.push_back(room);
			}
			if (plan.rest.empty())
				continue;
			plan.price = WorkCost(*FindRoom(plan.rest[0]), work);
			fPlans.push_back(plan);
		}
		_ContinuePlans();
	}
	if (sAtOnce) {
		while (!fWorks.empty()) {
			for (const int room : fWorks)
				fRooms[room].ready = fTick;
			_FinishRooms();
		}
	}
	return true;
}


// The next floor, when the builders are done with the last one
void
World::_ContinuePlans()
{
	for (size_t i = 0; i < fPlans.size();) {
		Plan& plan = fPlans[i];
		const bool works = std::any_of(plan.busy.begin(), plan.busy.end(),
			[this](int id) { return fWorks.count(id) > 0; });
		if (works) {
			i++;
			continue;
		}
		plan.busy.clear();
		int floor = 0;
		while (!plan.rest.empty()) {
			const int id = plan.rest[0];
			Room* const room = FindRoom(id);
			if (room == NULL || !CanRemodel(*room, plan.work)) {
				// It burns, was sold, or someone important sleeps there.
				_Pay(plan.price, &Balance::building);
				plan.rest.erase(plan.rest.begin());
				continue;
			}
			if (!plan.busy.empty() && room->floor != floor)
				break;
			floor = room->floor;
			plan.rest.erase(plan.rest.begin());
			plan.busy.push_back(id);
			plan.done++;
			_StartWork(*room, plan.work, plan.look);
		}
		if (!plan.busy.empty()) {
			i++;
			continue;
		}
		if (plan.done > 0)
			_Tell(kNewsPlanDone, -1, -1, plan.done, 0, plan.kind);
		fPlans.erase(fPlans.begin() + i);
	}
}


void
World::StopPlan(RoomKind kind)
{
	for (Plan& plan : fPlans) {
		if (plan.kind != kind)
			continue;
		_Pay(plan.price * (int64_t)plan.rest.size(), &Balance::building);
		plan.rest.clear();
	}
	fChanges++;
}


// #pragma mark - under the ground


// Three things, each one deeper than the one before. Which ones, and how far,
// goes with the number that the tower began with, and changes nothing in what
// else happens by chance.
void
World::_HideFinds()
{
	uint32_t chance = fSeed * 2654435761u ^ 0x5bd1e995u;
	const auto next = [&chance](int below) {
		chance = chance * 1664525u + 1013904223u;
		return (int)((chance >> 16) % below);
	};
	std::vector<RoomKind> kinds = { kVault, kBath, kCave };
	if (has_metro(fSite))
		kinds.push_back(kOldStation);
	for (int i = kinds.size() - 1; i > 0; i--)
		std::swap(kinds[i], kinds[next(i + 1)]);
	const bool wet = is_wet(fSite);
	const int depths[] = { -2 - (wet ? 0 : next(2)), wet ? -3 : -4 - next(2),
		wet ? -4 : -6 - next(3) };
	fFinds.clear();
	for (int i = 0; i < 3; i++)
		fFinds.push_back({ kinds[i], depths[i], wet ? 10 + next(20)
			: 20 + next(50 + 30 * i) });
}


// Beside where they dug: a space in the ground
void
World::_BreakThrough()
{
	const int at = fBreak.floor;
	int left = fBreak.x;
	int right = left + fBreak.cells;
	fBreak.cells = 0;
	if (fFinds.empty() || !HasGround(at, left))
		return;
	while (HasGround(at, left - 1))
		left--;
	while (HasGround(at, right))
		right++;
	const RoomKind kind = fFinds[0].kind;
	const RoomType& type = room_type(kind);
	for (const int floor : { at, at - type.floors + 1 }) {
		for (const int x : { right, left - type.cells }) {
			bool fits = x >= 0 && x + type.cells <= kCells
				&& floor >= (is_wet(fSite) ? -5 : kLowestFloor)
				&& floor + type.floors <= 0;
			for (int i = 0; fits && i < type.cells * type.floors; i++) {
				const int f = floor + i / type.cells;
				const int cell = x + i % type.cells;
				fits = !HasGround(f, cell) && fRoomAt[_Index(f, cell)] == 0;
			}
			if (!fits)
				continue;
			for (int f = floor; f < floor + type.floors; f++) {
				for (int i = x; i < x + type.cells; i++)
					fGround[_Index(f, i)] = kFloor + 1;
			}
			Room room = Room();
			room.id = fNextId++;
			room.kind = kind;
			room.floor = floor;
			room.x = x;
			room.state = kUsed;
			room.since = Day();
			room.rent = 1;
			room.mood = 0.8f;
			fRooms[room.id] = room;
			_Mark(room, room.id);
			fCounts[kind]++;
			fFinds.erase(fFinds.begin());
			_Changed();
			_Tell(kNewsFind, room.id);
			return;
		}
	}
	// There is no room for it here: with the next meters perhaps
	fFinds[0].left = 1;
}


bool
World::OpenFind(int id)
{
	Room* const room = FindRoom(id);
	if (room == NULL || !room->IsClosedFind() || !room->IsReady()
		|| !CanPay(OpenCost(room->kind))) {
		return false;
	}
	_Pay(-OpenCost(room->kind), &Balance::building);
	_StartWork(*room, kOpeningWork, 1);
	if (sAtOnce) {
		room->ready = fTick;
		_FinishRooms();
	}
	return true;
}


bool
World::SellGold(int id)
{
	const Room* const room = FindRoom(id);
	if (room == NULL || room->kind != kVault || !room->IsClosedFind()
		|| !room->IsReady()) {
		return false;
	}
	const Step step(*this);
	Change change = _Gone(*room);
	change.paid = -GoldValue();
	change.gold = true;
	_Note(change);
	_Pay(GoldValue(), &Balance::other);
	_RemoveRoom(id);
	return true;
}
