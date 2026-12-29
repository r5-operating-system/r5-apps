/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of BeBattle and its computer player, after BeBattle 2.1 by
 * Jonathan Villemure. The numbers are the original's.
 */


#include "BattleGame.h"

#include <stdlib.h>

#include <algorithm>


namespace {


typedef BattleGame B;

const int kStunRest = 20;
const int kPurifiedRest = 3;
const int kSpeedGain = 2;
const int kSlowLoss = 2;
const int kPoisonDamage = 2;
const int kWalkSteps = 5;
	// how far the computer looks for a way to an enemy

// Target, range, rest, least, most, effect, near
const B::Action kActions[B::kKindCount][B::kActionCount] = {
	{	// robot: move, punch, throw its head, swing its arm, repair
		{ B::kEmptySquare, 5, 3, 0, 0, B::kNoEffect, false },
		{ B::kEnemy, 3, 3, 2, 2, B::kNoEffect, true },
		{ B::kEnemy, 7, 7, 3, 5, B::kNoEffect, false },
		{ B::kEnemy, 3, 5, 1, 4, B::kStun, true },
		{ B::kSelf, 0, 5, 5, 5, B::kNoEffect, false },
		{ B::kNoTarget, 0, 1, 0, 0, B::kNoEffect, false }
	},
	{	// bull: move, punch, fury, shotgun, slow down
		{ B::kEmptySquare, 5, 3, 0, 0, B::kNoEffect, false },
		{ B::kEnemy, 3, 3, 3, 3, B::kNoEffect, true },
		{ B::kEnemy, 3, 7, 3, 10, B::kNoEffect, true },
		{ B::kEnemy, 5, 5, 2, 6, B::kNoEffect, false },
		{ B::kEnemy, 7, 5, 0, 0, B::kSlow, false },
		{ B::kNoTarget, 0, 1, 0, 0, B::kNoEffect, false }
	},
	{	// wizard: teleport, zap, fireball, poison, win over
		{ B::kEmptySquare, 5, 3, 0, 0, B::kNoEffect, false },
		{ B::kEnemy, 5, 3, 1, 3, B::kShock, true },
		{ B::kEnemy, 5, 5, 3, 7, B::kNoEffect, false },
		{ B::kEnemy, 7, 7, 0, 0, B::kPoison, false },
		{ B::kEnemy, 3, 5, 0, 0, B::kConvert, false },
		{ B::kNoTarget, 0, 1, 0, 0, B::kNoEffect, false }
	},
	{	// genie: float, star, heal, purify, drain
		{ B::kEmptySquare, 5, 3, 0, 0, B::kNoEffect, false },
		{ B::kEnemy, 7, 3, 1, 1, B::kNoEffect, false },
		{ B::kFriend, 7, 5, 4, 5, B::kNoEffect, false },
		{ B::kAnyone, 7, 5, 0, 0, B::kPurify, false },
		{ B::kEnemy, 3, 7, 1, 6, B::kDrain, true },
		{ B::kNoTarget, 0, 1, 0, 0, B::kNoEffect, false }
	},
	{	// gremlin: move, bat, bazooka, dynamite, speed up
		{ B::kEmptySquare, 5, 3, 0, 0, B::kNoEffect, false },
		{ B::kEnemy, 3, 5, 4, 8, B::kNoEffect, true },
		{ B::kEnemy, 5, 5, 4, 4, B::kNoEffect, false },
		{ B::kEnemy, 3, 6, 0, 0, B::kExplode, true },
		{ B::kFriendOrSelf, 7, 3, 0, 0, B::kSpeed, false },
		{ B::kNoTarget, 0, 1, 0, 0, B::kNoEffect, false }
	}
};


int
distance(int ax, int ay, int bx, int by)
{
	return std::max(abs(ax - bx), abs(ay - by));
}


bool
is_flag(int8_t value)
{
	return value == 0 || value == 1;
}


}	// namespace


BattleGame::BattleGame()
	:
	fActive(kNobody),
	fRandom(1)
{
}


const BattleGame::Action&
BattleGame::ActionFor(int kind, int action)
{
	return kActions[kind][action];
}


int
BattleGame::_Roll(int least, int most)
{
	// Xorshift: it is saved with the game.
	fRandom ^= fRandom << 13;
	fRandom ^= fRandom >> 17;
	fRandom ^= fRandom << 5;
	return least + (int)(fRandom % (uint32_t)(most - least + 1));
}


void
BattleGame::Start(int groups, uint32_t seed)
{
	fRandom = seed != 0 ? seed : 1;
	fUnits.clear();
	groups = std::max(1, std::min(groups, (int)kMaxGroups));
	for (int i = 0; i < groups * kKindCount * 2; i++) {
		Unit unit = {};
		unit.kind = i / 2 % kKindCount;
		unit.player = i % 2;
		unit.health = kFullHealth;
		do {
			unit.x = _Roll(0, kSide - 1);
			unit.y = _Roll(0, kSide - 1);
		} while (FindUnit(unit.x, unit.y) != kNobody);
		unit.rest = _Roll(4, 6);
		fUnits.push_back(unit);
	}
	fOrder.clear();
	for (int i = 0; i < CountUnits(); i++)
		fOrder.push_back(i);
	fActive = kNobody;
	_Next();
}


bool
BattleGame::Restore(const Unit* units, int count, uint32_t random)
{
	if (count < 2 || count > kMaxGroups * kKindCount * 2 || random == 0)
		return false;
	bool taken[kSide][kSide] = {};
	int alive[2] = { 0, 0 };
	for (int i = 0; i < count; i++) {
		const Unit& unit = units[i];
		if (unit.kind < 0 || unit.kind >= kKindCount || unit.player < 0
			|| unit.player > 1 || unit.health < 0
			|| unit.health > kFullHealth || !is_flag(unit.fast)
			|| !is_flag(unit.slow) || !is_flag(unit.stunned)
			|| !is_flag(unit.poisoned) || unit.rest < 0 || unit.rest > 1000
			|| unit.x < 0 || unit.x >= kSide || unit.y < 0
			|| unit.y >= kSide)
			return false;
		if (unit.health == 0)
			continue;
		if (taken[unit.y][unit.x])
			return false;
		taken[unit.y][unit.x] = true;
		alive[unit.player]++;
	}
	if (alive[0] == 0 || alive[1] == 0)
		return false;
	fUnits.assign(units, units + count);
	fRandom = random;
	fOrder.clear();
	for (int i = 0; i < count; i++) {
		if (IsAlive(i))
			fOrder.push_back(i);
	}
	fActive = kNobody;
	_Next();
	return true;
}


int
BattleGame::FindUnit(int x, int y) const
{
	for (int i = 0; i < CountUnits(); i++) {
		if (IsAlive(i) && fUnits[i].x == x && fUnits[i].y == y)
			return i;
	}
	return kNobody;
}


int
BattleGame::CountAlive(int player) const
{
	int count = 0;
	for (int i = 0; i < CountUnits(); i++) {
		if (IsAlive(i) && fUnits[i].player == player)
			count++;
	}
	return count;
}


std::vector<int>
BattleGame::Order() const
{
	return fOrder;
}


bool
BattleGame::IsOver() const
{
	return CountAlive(kRed) == 0 || CountAlive(kBlue) == 0;
}


int
BattleGame::Winner() const
{
	if (CountAlive(kRed) > 0)
		return kRed;
	return CountAlive(kBlue) > 0 ? kBlue : kNoPlayer;
}


void
BattleGame::_Next()
{
	// Who just moved goes behind the others with the same rest.
	if (fActive != kNobody && !fOrder.empty() && fOrder[0] == fActive)
		std::rotate(fOrder.begin(), fOrder.begin() + 1, fOrder.end());
	size_t living = 0;
	for (size_t i = 0; i < fOrder.size(); i++) {
		if (IsAlive(fOrder[i]))
			fOrder[living++] = fOrder[i];
	}
	fOrder.resize(living);
	fActive = kNobody;
	if (IsOver())
		return;
	std::stable_sort(fOrder.begin(), fOrder.end(),
		[this](int a, int b) { return fUnits[a].rest < fUnits[b].rest; });
	fActive = fOrder[0];
	const int rest = fUnits[fActive].rest;
	for (size_t i = 0; i < fOrder.size(); i++)
		fUnits[fOrder[i]].rest -= rest;
}


bool
BattleGame::CanDo(int action, int x, int y) const
{
	if (fActive == kNobody || action < 0 || action >= kActionCount)
		return false;
	const Unit& unit = fUnits[fActive];
	const Action& what = ActionFor(unit.kind, action);
	if (what.target == kNoTarget)
		return true;
	if (x < 0 || x >= kSide || y < 0 || y >= kSide
		|| distance(unit.x, unit.y, x, y) > what.range)
		return false;
	const int other = FindUnit(x, y);
	if (what.target == kEmptySquare || other == kNobody)
		return what.target == kEmptySquare && other == kNobody;
	const bool friendly = fUnits[other].player == unit.player;
	switch (what.target) {
		case kEnemy:
			return !friendly;
		case kFriend:
			return friendly && other != fActive;
		case kFriendOrSelf:
			return friendly;
		case kSelf:
			return other == fActive;
		default:
			return true;
	}
}


void
BattleGame::_ChangeHealth(int index, int change)
{
	Unit& unit = fUnits[index];
	unit.health = std::max(0, std::min((int)kFullHealth,
		unit.health + change));
}


bool
BattleGame::Do(int action, int x, int y, Turn& turn)
{
	if (!CanDo(action, x, y))
		return false;
	Unit& unit = fUnits[fActive];
	const Action& what = ActionFor(unit.kind, action);
	const bool aims = what.target != kNoTarget
		&& what.target != kEmptySquare;

	turn = Turn();
	turn.unit = fActive;
	turn.action = action;
	turn.target = aims ? FindUnit(x, y) : (int)kNobody;
	turn.fromX = unit.x;
	turn.fromY = unit.y;
	turn.toX = what.target == kNoTarget ? unit.x : x;
	turn.toY = what.target == kNoTarget ? unit.y : y;

	if (what.target == kEmptySquare) {
		unit.x = x;
		unit.y = y;
	} else if (aims) {
		Unit& other = fUnits[turn.target];
		if (what.most > 0) {
			turn.change = _Roll(what.least, what.most);
			if (what.target == kEnemy)
				turn.change = -turn.change;
		}
		switch (what.effect) {
			case kStun:
				turn.worked = _Roll(0, 1) == 0;
				if (turn.worked) {
					other.stunned = 1;
					other.rest += kStunRest;
				}
				break;
			case kSlow:
				other.slow = 1;
				break;
			case kShock:
				other.rest++;
				break;
			case kPoison:
				other.poisoned = 1;
				break;
			case kConvert:
				// A unit in full health is never won over.
				turn.worked = _Roll(0, 10) > other.health;
				if (turn.worked)
					other.player = unit.player;
				break;
			case kPurify:
				other.fast = 0;
				other.slow = 0;
				other.stunned = 0;
				other.poisoned = 0;
				other.rest = kPurifiedRest;
				break;
			case kDrain:
				turn.ownChange = -turn.change;
				_ChangeHealth(fActive, turn.ownChange);
				break;
			case kExplode:
				turn.change = -other.health;
				turn.ownChange = -unit.health;
				unit.health = 0;
				break;
			case kSpeed:
				other.fast = 1;
				break;
			case kNoEffect:
				break;
		}
		_ChangeHealth(turn.target, turn.change);
	}

	unit.rest += what.rest;
	if (unit.fast)
		unit.rest -= kSpeedGain;
	if (unit.slow)
		unit.rest += kSlowLoss;
	// Nobody moves twice while another one is ready.
	unit.rest = std::max((int)unit.rest, 1);
	if (unit.poisoned && unit.health > 0) {
		turn.poison = kPoisonDamage;
		_ChangeHealth(fActive, -kPoisonDamage);
	}
	unit.stunned = 0;
	_Next();
	return true;
}


// #pragma mark - the computer


// How good `action` is on `other`, from 1 to 12, or 0 for never.
int
BattleGame::_Rate(int action, const Unit& other) const
{
	const Unit& unit = fUnits[fActive];
	const int health = other.health;
	const bool dying = unit.poisoned && unit.health < 3;
		// its last turn, so it had better be a good one
	int rating = 0;
	bool quick = false;
	switch (unit.kind * kActionCount + action) {
		case kRobot * kActionCount + 1:
			rating = health < 3 ? 10 : health == kFullHealth ? 1 : 5;
			quick = true;
			break;
		case kRobot * kActionCount + 2:
			rating = health < 5 ? 7 : health < 7 ? 4 : 2;
			break;
		case kRobot * kActionCount + 3:
			rating = health < 2 ? 9 : health < 5 ? 6 : 3;
			break;
		case kRobot * kActionCount + 4:
			rating = health == kFullHealth ? 0 : dying ? 10 : 11 - health;
			break;

		case kBull * kActionCount + 1:
			rating = health < 4 ? 10 : health == kFullHealth ? 1 : 5;
			quick = true;
			break;
		case kBull * kActionCount + 2:
			rating = dying ? 10 : health < 4 ? 7 : 6;
			break;
		case kBull * kActionCount + 3:
			rating = health < 3 ? 9 : health < 7 ? 6 : 3;
			break;
		case kBull * kActionCount + 4:
			rating = other.slow || other.stunned ? 0 : health > 5 ? 3 : 2;
			break;

		case kWizard * kActionCount + 1:
			rating = health < 2 ? 10 : health < 4 ? 8
				: health == kFullHealth ? 1 : 5;
			quick = true;
			break;
		case kWizard * kActionCount + 2:
			rating = dying ? 10 : health < 4 ? 9 : health < 8 ? 6 : 5;
			break;
		case kWizard * kActionCount + 3:
			rating = other.poisoned ? 0 : health > 5 ? 3 : 1;
			break;
		case kWizard * kActionCount + 4:
			rating = health == kFullHealth ? 0 : 11 - health;
			break;

		case kGenie * kActionCount + 1:
			rating = health < 2 ? 10 : health == kFullHealth ? 1 : 4;
			quick = true;
			break;
		case kGenie * kActionCount + 2:
			rating = health == kFullHealth ? 0 : 11 - health;
			break;
		case kGenie * kActionCount + 3:
			if (other.player != unit.player) {
				// Only its speed, and nothing that was put on it.
				rating = other.fast && !other.slow && !other.stunned
					&& !other.poisoned ? 3 : 0;
			} else {
				rating = std::max(0, 3 * (other.slow + other.stunned
					+ other.poisoned - other.fast));
			}
			break;
		case kGenie * kActionCount + 4:
			rating = dying ? 10 : health < 2 ? 7 : health < 7 ? 4
				: 11 - unit.health;
			break;

		case kGremlin * kActionCount + 1:
			rating = health < 5 ? 10 : health < 9 ? 8
				: health == kFullHealth ? 1 : 5;
			break;
		case kGremlin * kActionCount + 2:
			rating = health < 5 ? 9 : 3;
			break;
		case kGremlin * kActionCount + 3:
			rating = dying ? 10 : health > unit.health ? 7 : 1;
			break;
		case kGremlin * kActionCount + 4:
			rating = other.fast || other.stunned ? 0 : health > 5 ? 3 : 2;
			break;
	}
	if (quick && unit.fast)
		rating += 2;
	if (quick && unit.slow)
		rating = std::max(1, rating - 2);
	return rating;
}


// The free square furthest on the way to `x`, `y`.
bool
BattleGame::_GoNear(int x, int y, int& toX, int& toY) const
{
	const Unit& unit = fUnits[fActive];
	int atX = unit.x;
	int atY = unit.y;
	bool found = false;
	for (int step = 0; step < kWalkSteps && (atX != x || atY != y); step++) {
		atX += (x > atX) - (x < atX);
		if (FindUnit(atX, atY) == kNobody) {
			toX = atX;
			toY = atY;
			found = true;
		}
		atY += (y > atY) - (y < atY);
		if (FindUnit(atX, atY) == kNobody) {
			toX = atX;
			toY = atY;
			found = true;
		}
	}
	return found;
}


void
BattleGame::Choose(int& action, int& x, int& y)
{
	action = kWait;
	x = 0;
	y = 0;
	if (fActive == kNobody)
		return;
	const Unit& unit = fUnits[fActive];

	std::vector<Option> options;
	int closest = kSide;
	Option walk = { kMove, kNobody, 0, 0, 0 };
	for (size_t i = 0; i < fOrder.size(); i++) {
		const Unit& other = fUnits[fOrder[i]];
		for (int j = kMove + 1; j < kWait; j++) {
			if (!CanDo(j, other.x, other.y))
				continue;
			const Option option = { j, fOrder[i], other.x, other.y,
				_Rate(j, other) };
			if (option.rating > 0)
				options.push_back(option);
		}
		const int far = distance(unit.x, unit.y, other.x, other.y);
		if (other.player != unit.player && far < closest
			&& _GoNear(other.x, other.y, walk.x, walk.y)) {
			closest = far;
			walk.rating = 1;
		}
	}
	if (walk.rating > 0)
		options.push_back(walk);
	if (options.empty())
		return;

	// One of the best three, the better the more often. The weakest kind is
	// only for when there is nothing else.
	std::stable_sort(options.begin(), options.end(),
		[](const Option& a, const Option& b) { return a.rating > b.rating; });
	size_t count = std::min(options.size(), (size_t)3);
	while (count > 1 && options[count - 1].rating == 1)
		count--;
	int total = 0;
	for (size_t i = 0; i < count; i++)
		total += options[i].rating;
	int roll = _Roll(0, total - 1);
	size_t chosen = 0;
	while (roll >= options[chosen].rating)
		roll -= options[chosen++].rating;
	action = options[chosen].action;
	x = options[chosen].x;
	y = options[chosen].y;
}
