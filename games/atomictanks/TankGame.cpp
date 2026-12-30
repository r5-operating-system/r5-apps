/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of Atomic Tanks.
 */


#include "TankGame.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <sstream>


namespace {


const float kStep = 1.0f / 120;
	// seconds
const float kMostSeconds = 0.1f;
	// that one call moves on
const float kPulls[TankGame::kGravityCount] = { 130, 200, 300 };
	// units per second, every second
const float kSpeedOfPower = 0.56f;
const float kTankMiddle = 14;
	// of a tank, above its tracks
const float kTankSize = 17;
	// a missile this near to its middle hits it
const float kBubble = 34;
const float kBarrel = 32;
const float kOwnTime = 0.12f;
	// a shot leaves its own tank first
const float kLongestShot = 14;
	// seconds
const float kRollSpeed = 130;
const float kLongestRoll = 4;
const float kQuietTime = 0.6f;
const float kHangSpeed = 70;
const float kShortFall = 12;
	// does no harm
const float kFallDamage = 0.55f;
const int kLowest = TankGame::kHigh - 12;
	// there is always some ground left
const int kSideRoom = 46;
const int kTurnsOfRound = 25;
	// for each tank

const int kMoneyOfDamage = 40;
const int kMoneyOfTank = 2500;
const int kMoneyOfRound = 5000;
const int kMoneyOfAll = 2000;
	// also for who lost
const int kScoreOfTank = 50;
const int kScoreOfRound = 100;

const TankGame::Weapon kWeapons[TankGame::kWeaponCount] = {
	{ TankGame::kMissile, 1, 24, 26 },
	{ TankGame::kMissile, 1, 34, 38 },
	{ TankGame::kMissile, 1, 46, 52 },
	{ TankGame::kMissile, 1, 62, 70 },
	{ TankGame::kMissile, 1, 86, 90 },
	{ TankGame::kMissile, 1, 118, 125 },
	{ TankGame::kSpread, 3, 24, 22 },
	{ TankGame::kSpread, 3, 34, 32 },
	{ TankGame::kSpread, 3, 46, 44 },
	{ TankGame::kSpread, 5, 46, 48 },
	{ TankGame::kSpread, 5, 62, 66 },
	{ TankGame::kSpread, 7, 80, 90 },
	{ TankGame::kRoller, 1, 30, 36 },
	{ TankGame::kRoller, 1, 46, 56 },
	{ TankGame::kRoller, 1, 68, 84 },
	{ TankGame::kCluster, 5, 28, 24 },
	{ TankGame::kCluster, 8, 38, 34 },
	{ TankGame::kFunky, 6, 26, 24 },
	{ TankGame::kFunky, 10, 38, 36 }
};

const TankGame::Shield kShields[TankGame::kShieldCount] = {
	{ 40, false }, { 80, false }, { 130, false }, { 110, true }
};
const int kThrowBackCost = 25;

const TankGame::Price kPrices[TankGame::kItemCount] = {
	{ 0, 0 }, { 1500, 5 }, { 2500, 3 }, { 4500, 2 }, { 7000, 1 },
	{ 13000, 1 },
	{ 2500, 3 }, { 4500, 2 }, { 7000, 2 }, { 16000, 1 }, { 32000, 1 },
	{ 70000, 1 },
	{ 1800, 3 }, { 3500, 2 }, { 6000, 1 },
	{ 6000, 2 }, { 14000, 1 }, { 6000, 2 }, { 14000, 1 },
	{ 4000, 2 }, { 7500, 2 }, { 12000, 1 }, { 16000, 1 },
	{ 2500, 4 }
};

// What everybody begins with, so that the first round is not only small
// missiles
const struct {
	int		item;
	int		count;
} kFirstStock[] = {
	{ 1, 3 }, { 2, 1 }, { 6, 1 }, { 12, 1 }, { TankGame::kWeaponCount, 1 },
	{ TankGame::kParachute, 2 }
};

const int kMostMoney = 9999999;
const int kMostStock = 99;


float
radians(float degrees)
{
	return degrees * (float)M_PI / 180;
}


}	// namespace


TankGame::TankGame()
	:
	fSetup(FirstSetup()),
	fPhase(kGameOver),
	fRound(0),
	fTurn(0),
	fTurns(0),
	fRoundWinner(kNobody),
	fLeft(0),
	fQuiet(0),
	fRandom(1)
{
	Start(fSetup, 1);
}


/*static*/ const TankGame::Weapon&
TankGame::WeaponAt(int index)
{
	return kWeapons[index];
}


/*static*/ const TankGame::Shield&
TankGame::ShieldAt(int index)
{
	return kShields[index];
}


/*static*/ const TankGame::Price&
TankGame::PriceOf(int item)
{
	return kPrices[item];
}


/*static*/ TankGame::Setup
TankGame::FirstSetup()
{
	const Setup setup = { { kPerson, kNormal, kEasy, kAbsent }, 5, 10000,
		kUsual, kRandomOrder };
	return setup;
}


/*static*/ bool
TankGame::IsGoodSetup(const Setup& setup)
{
	int tanks = 0;
	int persons = 0;
	for (int i = 0; i < kMostTanks; i++) {
		if (setup.players[i] < kAbsent || setup.players[i] >= kPlayerCount)
			return false;
		tanks += setup.players[i] != kAbsent;
		persons += setup.players[i] == kPerson;
	}
	return tanks >= 2 && persons >= 1 && setup.rounds >= kLeastRounds
		&& setup.rounds <= kMostRounds && setup.money >= 0
		&& setup.money <= kMostMoney && setup.gravity >= 0
		&& setup.gravity < kGravityCount && setup.order >= 0
		&& setup.order < kOrderCount;
}


bool
TankGame::Start(const Setup& setup, uint32_t random)
{
	if (!IsGoodSetup(setup))
		return false;
	fSetup = setup;
	fRandom = random != 0 ? random : 1;
	fRound = 0;
	for (int i = 0; i < kMostTanks; i++) {
		Tank& tank = fTanks[i];
		tank = Tank();
		tank.player = setup.players[i];
		tank.money = setup.money;
		for (size_t j = 0; j < sizeof(kFirstStock) / sizeof(kFirstStock[0]);
				j++)
			tank.stock[kFirstStock[j].item] = kFirstStock[j].count;
	}
	_StartRound();
	return true;
}


int
TankGame::_Random(int below)
{
	// xorshift: the same on every computer
	fRandom ^= fRandom << 13;
	fRandom ^= fRandom >> 17;
	fRandom ^= fRandom << 5;
	return fRandom % below;
}


float
TankGame::_Pull() const
{
	return kPulls[fSetup.gravity];
}


bool
TankGame::IsAlive(int index) const
{
	return fTanks[index].player != kAbsent && fTanks[index].health > 0;
}


float
TankGame::GroundAt(float x) const
{
	const int column = (int)floorf(x);
	return fGround[std::max(0, std::min(column, (int)kWide - 1))];
}


int
TankGame::Leader() const
{
	int leader = kNobody;
	bool shared = false;
	for (int i = 0; i < kMostTanks; i++) {
		if (fTanks[i].player == kAbsent)
			continue;
		if (leader == kNobody || fTanks[i].score > fTanks[leader].score) {
			leader = i;
			shared = false;
		} else if (fTanks[i].score == fTanks[leader].score)
			shared = true;
	}
	return shared ? (int)kNobody : leader;
}


// #pragma mark - a round


void
TankGame::_MakeGround()
{
	// A few waves on top of each other, each shorter and lower
	float phases[4];
	float lengths[4];
	float heights[4];
	for (int i = 0; i < 4; i++) {
		phases[i] = _Random(628) / 100.0f;
		lengths[i] = (560 + _Random(420)) / (float)(1 << i);
		heights[i] = (42 + _Random(46)) / (float)(1 << i);
	}
	const float middle = 295 + _Random(40);
	for (int x = 0; x < kWide; x++) {
		float y = middle;
		for (int i = 0; i < 4; i++)
			y += heights[i] * sinf(x * 2 * (float)M_PI / lengths[i]
				+ phases[i]);
		fGround[x] = std::max(150.0f, std::min(y, kHigh - 44.0f));
	}
}


void
TankGame::_StartRound()
{
	fRound++;
	fPhase = kAiming;
	fRoundWinner = kNobody;
	fTurns = 0;
	fShots.clear();
	fBlasts.clear();
	fDoomed.clear();
	fLeft = 0;
	fQuiet = 0;
	memset(fTries, 0, sizeof(fTries));
	memset(fBought, 0, sizeof(fBought));
	_MakeGround();

	// Each gets a part of the field, in another order every round.
	int places[kMostTanks];
	int count = 0;
	for (int i = 0; i < kMostTanks; i++) {
		if (fTanks[i].player != kAbsent)
			places[count++] = i;
	}
	for (int i = count - 1; i > 0; i--)
		std::swap(places[i], places[_Random(i + 1)]);
	const int part = (kWide - 2 * kSideRoom) / count;
	for (int i = 0; i < count; i++) {
		Tank& tank = fTanks[places[i]];
		const int x = kSideRoom + i * part + part / 5
			+ _Random(part * 3 / 5);
		// It stands level, on the lowest ground below it.
		float ground = 0;
		for (int j = x - 22; j <= x + 22; j++)
			ground = std::max(ground, fGround[j]);
		for (int j = x - 40; j <= x + 40; j++) {
			if (j < 0 || j >= kWide)
				continue;
			const float share = std::max(0, abs(j - x) - 22) / 18.0f;
			fGround[j] = ground * (1 - share) + fGround[j] * share;
		}
		tank.x = x;
		tank.y = ground;
		tank.health = kFullHealth;
		tank.angle = x < kWide / 2 ? 60 : 120;
		tank.power = 550;
		if (!Has(places[i], tank.weapon))
			tank.weapon = 0;
		tank.shield = kNobody;
		tank.strength = 0;
		tank.fallsFrom = -1;
		tank.speed = 0;
		tank.hangs = false;
	}

	// Who goes first
	for (int i = 0; i < kMostTanks; i++)
		fOrder[i] = i;
	for (int i = kMostTanks - 1; i > 0; i--)
		std::swap(fOrder[i], fOrder[_Random(i + 1)]);
	if (fSetup.order != kRandomOrder) {
		const bool leader = fSetup.order == kLeaderFirst;
		std::stable_sort(fOrder, fOrder + kMostTanks, [&](int a, int b) {
			return leader ? fTanks[a].score > fTanks[b].score
				: fTanks[a].score < fTanks[b].score;
		});
	}
	fTurn = kNobody;
	_NextTurn();
}


void
TankGame::_NextTurn()
{
	int alive = 0;
	int last = kNobody;
	int tanks = 0;
	for (int i = 0; i < kMostTanks; i++) {
		tanks += fTanks[i].player != kAbsent;
		if (IsAlive(i)) {
			alive++;
			last = i;
		}
	}
	if (alive <= 1 || fTurns >= tanks * kTurnsOfRound) {
		// Nobody wins a round that takes too long.
		fRoundWinner = alive == 1 ? last : (int)kNobody;
		for (int i = 0; i < kMostTanks; i++) {
			if (fTanks[i].player != kAbsent)
				fTanks[i].money = std::min(kMostMoney,
					fTanks[i].money + kMoneyOfAll);
		}
		if (fRoundWinner != kNobody) {
			Tank& winner = fTanks[fRoundWinner];
			winner.money = std::min(kMostMoney,
				winner.money + kMoneyOfRound);
			winner.score += kScoreOfRound;
		}
		fPhase = kRoundOver;
		return;
	}
	const int place = std::find(fOrder, fOrder + kMostTanks, fTurn) - fOrder;
	for (int i = 1; i <= kMostTanks; i++) {
		// The first one of all when nobody had a turn
		const int next = fOrder[(fTurn == kNobody ? i - 1 : place + i)
			% kMostTanks];
		if (IsAlive(next)) {
			fTurn = next;
			break;
		}
	}
	fTurns++;
	if (!Has(fTurn, fTanks[fTurn].weapon))
		fTanks[fTurn].weapon = 0;
	fPhase = kAiming;
}


void
TankGame::Aim(int angle, int power)
{
	if (fPhase != kAiming)
		return;
	fTanks[fTurn].angle = std::max(0, std::min(angle, 180));
	fTanks[fTurn].power = std::max(0, std::min(power, (int)kMostPower));
}


bool
TankGame::Has(int tank, int item) const
{
	return item == 0 || fTanks[tank].stock[item] > 0;
}


bool
TankGame::ChooseWeapon(int weapon)
{
	if (fPhase != kAiming || weapon < 0 || weapon >= kWeaponCount
		|| !Has(fTurn, weapon))
		return false;
	fTanks[fTurn].weapon = weapon;
	return true;
}


void
TankGame::StepWeapon(int step)
{
	if (fPhase != kAiming)
		return;
	int weapon = fTanks[fTurn].weapon;
	do {
		weapon = (weapon + step + kWeaponCount) % kWeaponCount;
	} while (!Has(fTurn, weapon));
	fTanks[fTurn].weapon = weapon;
}


bool
TankGame::RaiseShield(int shield)
{
	if (fPhase != kAiming || shield < 0 || shield >= kShieldCount
		|| !Has(fTurn, kWeaponCount + shield))
		return false;
	Tank& tank = fTanks[fTurn];
	// Not a second time what is still whole
	if (tank.shield == shield && tank.strength == kShields[shield].strength)
		return false;
	tank.stock[kWeaponCount + shield]--;
	tank.shield = shield;
	tank.strength = kShields[shield].strength;
	return true;
}


int
TankGame::BestShield(int tank) const
{
	for (int i = kShieldCount - 1; i >= 0; i--) {
		if (Has(tank, kWeaponCount + i))
			return i;
	}
	return kNobody;
}


bool
TankGame::Fire()
{
	if (fPhase != kAiming)
		return false;
	Tank& tank = fTanks[fTurn];
	const Weapon& weapon = kWeapons[tank.weapon];
	if (tank.weapon != 0)
		tank.stock[tank.weapon]--;
	const int count = weapon.kind == kSpread ? weapon.count : 1;
	for (int i = 0; i < count; i++) {
		const float angle = radians(tank.angle
			+ 4.5f * (i - (count - 1) / 2.0f));
		const float speed = tank.power * kSpeedOfPower;
		Shot shot = {};
		shot.x = tank.x + cosf(angle) * kBarrel;
		shot.y = tank.y - 22 - sinf(angle) * kBarrel;
		shot.vx = cosf(angle) * speed;
		shot.vy = -sinf(angle) * speed;
		shot.kind = weapon.kind == kSpread ? (int)kMissile : weapon.kind;
		shot.count = weapon.count;
		shot.radius = weapon.radius;
		shot.damage = weapon.damage;
		shot.owner = fTurn;
		shot.color = kNobody;
		fShots.push_back(shot);
	}
	fPhase = kFiring;
	fLeft = 0;
	fQuiet = 0;
	return true;
}


// #pragma mark - what flies, falls and blows up


uint32_t
TankGame::Advance(float seconds)
{
	uint32_t events = 0;
	if (fPhase != kFiring)
		return events;
	fLeft += std::max(0.0f, std::min(seconds, kMostSeconds));
	while (fLeft >= kStep && fPhase == kFiring) {
		fLeft -= kStep;
		events |= _Step();
	}
	return events;
}


void
TankGame::TakeBlasts(std::vector<Blast>& blasts)
{
	blasts.swap(fBlasts);
	fBlasts.clear();
}


uint32_t
TankGame::_Step()
{
	uint32_t events = 0;
	std::vector<Shot> more;
	for (size_t i = 0; i < fShots.size();) {
		bool gone = false;
		events |= _MoveShot(i, more, gone);
		if (gone)
			fShots.erase(fShots.begin() + i);
		else
			i++;
	}
	fShots.insert(fShots.end(), more.begin(), more.end());

	bool moves = false;
	events |= _MoveTanks(moves);
	// Who has no health left blows up, and may take others along.
	while (!fDoomed.empty()) {
		const int index = fDoomed.front();
		fDoomed.erase(fDoomed.begin());
		events |= kBlownUp | _Explode(fTanks[index].x,
			fTanks[index].y - kTankMiddle, 44, 24, index, index);
		moves = true;
	}
	if (!fShots.empty() || moves) {
		fQuiet = 0;
		return events;
	}
	fQuiet += kStep;
	if (fQuiet >= kQuietTime) {
		_NextTurn();
		events |= kTurnOver;
	}
	return events;
}


uint32_t
TankGame::_MoveShot(size_t index, std::vector<Shot>& more, bool& gone)
{
	Shot& shot = fShots[index];
	shot.age += kStep;
	if (shot.rolls) {
		// Down the hill, until something stops it
		const float next = shot.x + shot.way * kRollSpeed * kStep;
		const bool ends = next < 0 || next >= kWide;
		const float ahead = GroundAt(shot.x + shot.way * 5);
		shot.x = next;
		shot.y = GroundAt(next) - 5;
		const int hit = _TankHitBy(shot);
		if (ends) {
			gone = true;
			return 0;
		}
		if (hit == kNobody && ahead > shot.y + 5 - 2.5f
			&& shot.age < kLongestRoll)
			return 0;
		gone = true;
		return _Explode(shot.x, shot.y, shot.radius, shot.damage,
			shot.owner, kNobody);
	}

	const float before = shot.vy;
	shot.vy += _Pull() * kStep;
	shot.x += shot.vx * kStep;
	shot.y += (before + shot.vy) / 2 * kStep;
	if (shot.y > kHigh || shot.age > kLongestShot || shot.x < -kWide / 2
		|| shot.x > kWide * 3 / 2) {
		gone = true;
		return 0;
	}

	if (shot.kind == kCluster && shot.vy >= 0 && shot.age > 0.4f) {
		// Over the top: from here on it is many small ones.
		for (int i = 0; i < shot.count; i++) {
			Shot part = shot;
			part.kind = kMissile;
			part.vx += (i - (shot.count - 1) / 2.0f) * 22;
			part.vy -= _Random(30);
			more.push_back(part);
		}
		gone = true;
		return kFellApart;
	}

	// A deflector shield turns it back.
	for (int i = 0; i < kMostTanks; i++) {
		Tank& tank = fTanks[i];
		if (!IsAlive(i) || tank.shield == kNobody
			|| !kShields[tank.shield].throwsBack || tank.strength <= 0
			|| (i == shot.owner && shot.age < kOwnTime * 2))
			continue;
		const float dx = shot.x - tank.x;
		const float dy = shot.y - (tank.y - kTankMiddle);
		const float far = hypotf(dx, dy);
		const float inward = shot.vx * dx + shot.vy * dy;
		if (far > kBubble || far < 1 || inward >= 0)
			continue;
		const float nx = dx / far;
		const float ny = dy / far;
		const float along = shot.vx * nx + shot.vy * ny;
		shot.vx -= 1.8f * along * nx;
		shot.vy -= 1.8f * along * ny;
		tank.strength = std::max(0, tank.strength - kThrowBackCost);
		if (tank.strength == 0)
			tank.shield = kNobody;
		return kThrownBack;
	}

	const bool inside = shot.x >= 0 && shot.x < kWide;
	const bool ground = inside && shot.y >= GroundAt(shot.x);
	if (!ground && _TankHitBy(shot) == kNobody)
		return 0;
	if (shot.kind == kRoller && ground && _TankHitBy(shot) == kNobody) {
		const float left = GroundAt(shot.x - 6);
		const float right = GroundAt(shot.x + 6);
		// On flat ground it goes on the way it came.
		shot.way = fabsf(left - right) < 1.5f ? (shot.vx < 0 ? -1 : 1)
			: left > right ? -1 : 1;
		shot.rolls = true;
		shot.age = 0;
		shot.y = GroundAt(shot.x) - 5;
		return 0;
	}
	gone = true;
	if (shot.kind == kFunky) {
		for (int i = 0; i < shot.count; i++) {
			Shot part = shot;
			part.kind = kMissile;
			part.age = 0;
			part.y = std::min(shot.y, GroundAt(shot.x)) - 4;
			part.vx = _Random(280) - 140;
			part.vy = -110 - _Random(130);
			part.color = i % kMostTanks;
			more.push_back(part);
		}
	}
	return _Explode(shot.x, shot.y, shot.radius, shot.damage, shot.owner,
		shot.color);
}


int
TankGame::_TankHitBy(const Shot& shot) const
{
	for (int i = 0; i < kMostTanks; i++) {
		if (!IsAlive(i) || (i == shot.owner && !shot.rolls
				&& shot.age < kOwnTime))
			continue;
		if (hypotf(shot.x - fTanks[i].x,
				shot.y - (fTanks[i].y - kTankMiddle)) <= kTankSize)
			return i;
	}
	return kNobody;
}


uint32_t
TankGame::_Explode(float x, float y, int radius, int damage, int owner,
	int color)
{
	const Blast blast = { x, y, radius, color };
	fBlasts.push_back(blast);

	// The ground in the circle is gone; what was above it falls down.
	const int first = std::max(0, (int)ceilf(x - radius));
	const int last = std::min((int)kWide - 1, (int)floorf(x + radius));
	for (int column = first; column <= last; column++) {
		const float half = sqrtf(std::max(0.0f,
			(float)radius * radius - (column - x) * (column - x)));
		const float top = std::max(fGround[column], y - half);
		const float bottom = y + half;
		if (bottom > top) {
			fGround[column] = std::min((float)kLowest,
				std::max(fGround[column], fGround[column] + bottom - top));
		}
	}

	for (int i = 0; i < kMostTanks; i++) {
		if (!IsAlive(i))
			continue;
		const float far = std::max(0.0f, hypotf(x - fTanks[i].x,
			y - (fTanks[i].y - kTankMiddle)) - kTankSize);
		if (far < radius)
			_Hurt(i, (int)lroundf(damage * (1 - 0.7f * far / radius)),
				owner);
	}
	return radius < 60 ? kSmallBlast : kLargeBlast;
}


void
TankGame::_Hurt(int index, int damage, int owner)
{
	Tank& tank = fTanks[index];
	if (tank.health <= 0 || damage <= 0)
		return;
	if (tank.shield != kNobody) {
		const int held = std::min(damage, tank.strength);
		tank.strength -= held;
		damage -= held;
		if (tank.strength == 0)
			tank.shield = kNobody;
	}
	const int hurt = std::min(damage, tank.health);
	tank.health -= hurt;
	const bool gone = tank.health == 0;
	if (gone)
		fDoomed.push_back(index);
	if (owner == index || owner == kNobody)
		return;
	Tank& other = fTanks[owner];
	other.money = std::min(kMostMoney, other.money + hurt * kMoneyOfDamage
		+ (gone ? kMoneyOfTank : 0));
	other.score += hurt + (gone ? kScoreOfTank : 0);
}


uint32_t
TankGame::_MoveTanks(bool& moves)
{
	uint32_t events = 0;
	for (int i = 0; i < kMostTanks; i++) {
		Tank& tank = fTanks[i];
		if (!IsAlive(i))
			continue;
		// It rests on the highest ground below its tracks.
		float ground = kHigh;
		for (int x = -14; x <= 14; x += 7)
			ground = std::min(ground, GroundAt(tank.x + x));
		if (tank.y >= ground - 0.01f) {
			if (tank.fallsFrom >= 0) {
				const float fell = ground - tank.fallsFrom;
				const bool hung = tank.hangs;
				tank.fallsFrom = -1;
				tank.speed = 0;
				tank.hangs = false;
				events |= kLanded;
				if (!hung && fell > kShortFall) {
					_Hurt(i, (int)lroundf((fell - kShortFall)
						* kFallDamage), fTurn);
				}
			}
			tank.y = ground;
			continue;
		}
		moves = true;
		if (tank.fallsFrom < 0) {
			tank.fallsFrom = tank.y;
			tank.speed = 0;
			if (ground - tank.y > kShortFall * 1.5f
				&& tank.stock[kParachute] > 0) {
				tank.stock[kParachute]--;
				tank.hangs = true;
			}
		}
		tank.speed = tank.hangs ? kHangSpeed
			: tank.speed + _Pull() * 2 * kStep;
		tank.y = std::min(ground, tank.y + tank.speed * kStep);
	}
	return events;
}


// #pragma mark - the shop


void
TankGame::GoOn()
{
	if (fPhase != kRoundOver)
		return;
	if (fRound >= fSetup.rounds) {
		fPhase = kGameOver;
		return;
	}
	for (int i = 0; i < kMostTanks; i++) {
		if (fTanks[i].player > kPerson)
			_BuyForComputer(i);
	}
	fPhase = kBuying;
	_StartBuying(0);
}


void
TankGame::_StartBuying(int from)
{
	memset(fBought, 0, sizeof(fBought));
	for (int i = from; i < kMostTanks; i++) {
		if (fTanks[i].player == kPerson) {
			fTurn = i;
			return;
		}
	}
	_StartRound();
}


bool
TankGame::CanBuy(int item) const
{
	return fPhase == kBuying && item > 0 && item < kItemCount
		&& fTanks[fTurn].money >= kPrices[item].money
		&& fTanks[fTurn].stock[item] + kPrices[item].amount <= kMostStock;
}


bool
TankGame::Buy(int item)
{
	if (!CanBuy(item))
		return false;
	fTanks[fTurn].money -= kPrices[item].money;
	fTanks[fTurn].stock[item] += kPrices[item].amount;
	fBought[item]++;
	return true;
}


bool
TankGame::CanGiveBack(int item) const
{
	return fPhase == kBuying && item > 0 && item < kItemCount
		&& fBought[item] > 0;
}


bool
TankGame::GiveBack(int item)
{
	if (!CanGiveBack(item))
		return false;
	fTanks[fTurn].money += kPrices[item].money;
	fTanks[fTurn].stock[item] -= kPrices[item].amount;
	fBought[item]--;
	return true;
}


void
TankGame::Ready()
{
	if (fPhase == kBuying)
		_StartBuying(fTurn + 1);
}


void
TankGame::_BuyForComputer(int index)
{
	Tank& tank = fTanks[index];
	// Protection first, then whatever it can pay; Easy buys little.
	for (int i = 0; i < 24; i++) {
		int item = 1 + _Random(kItemCount - 1);
		if (tank.player != kEasy && BestShield(index) == kNobody)
			item = kWeaponCount + _Random(kShieldCount);
		else if (tank.player != kEasy && tank.stock[kParachute] == 0)
			item = kParachute;
		else if (tank.player == kHard) {
			// It saves for the good ones.
			const int other = 1 + _Random(kWeaponCount - 1);
			if (kPrices[other].money > kPrices[item].money
				&& kPrices[other].money <= tank.money)
				item = other;
		}
		if (tank.money < kPrices[item].money
			|| tank.stock[item] + kPrices[item].amount > kMostStock)
			continue;
		tank.money -= kPrices[item].money;
		tank.stock[item] += kPrices[item].amount;
		if (tank.player == kEasy && i >= 3)
			break;
	}
}


// #pragma mark - the computer


void
TankGame::_Try(int index, int angle, int power, float& x, float& y) const
{
	const float turn = radians(angle);
	const float speed = power * kSpeedOfPower;
	const float step = 1.0f / 40;
	x = fTanks[index].x + cosf(turn) * kBarrel;
	y = fTanks[index].y - 22 - sinf(turn) * kBarrel;
	const float vx = cosf(turn) * speed;
	float vy = -sinf(turn) * speed;
	for (int i = 0; i < 40 * (int)kLongestShot; i++) {
		x += vx * step;
		y += (vy + _Pull() * step / 2) * step;
		vy += _Pull() * step;
		if (y > kHigh || x < -kWide / 2 || x > kWide * 3 / 2)
			return;
		if (x >= 0 && x < kWide && y >= GroundAt(x))
			return;
		for (int j = 0; j < kMostTanks; j++) {
			if (j != index && IsAlive(j) && hypotf(x - fTanks[j].x,
					y - (fTanks[j].y - kTankMiddle)) <= kTankSize)
				return;
		}
	}
}


TankGame::Plan
TankGame::MakePlan()
{
	const Tank& tank = fTanks[fTurn];
	Plan plan = { tank.angle, tank.power, 0, kNobody };
	if (fPhase != kAiming)
		return plan;

	// Easy shoots at anybody, the others at who is nearly gone or near.
	int target = kNobody;
	float best = 0;
	for (int i = 0; i < kMostTanks; i++) {
		if (i == fTurn || !IsAlive(i))
			continue;
		const float value = tank.player == kEasy ? _Random(100)
			: 220 - fTanks[i].health - fTanks[i].strength
				- fabsf(fTanks[i].x - tank.x) * 0.08f + _Random(30);
		if (target == kNobody || value > best) {
			target = i;
			best = value;
		}
	}
	if (target == kNobody)
		return plan;
	const float goalX = fTanks[target].x;
	const float goalY = fTanks[target].y - kTankMiddle;

	float nearest = 1e9f;
	for (int angle = 14; angle <= 166; angle += 4) {
		// Not the wrong way
		if ((goalX > tank.x) != (angle < 90) && abs(angle - 90) > 12)
			continue;
		for (int power = 160; power <= kMostPower; power += 20) {
			float x;
			float y;
			_Try(fTurn, angle, power, x, y);
			const float miss = hypotf(x - goalX, y - goalY);
			// A little rather a high shot than one along the ground
			const float cost = miss + abs(abs(angle - 90) - 38) * 0.05f;
			if (cost < nearest) {
				nearest = cost;
				plan.angle = angle;
				plan.power = power;
			}
		}
	}
	// Then finer around it
	const int angle = plan.angle;
	const int power = plan.power;
	for (int a = angle - 3; a <= angle + 3; a++) {
		for (int p = power - 16; p <= power + 16; p += 4) {
			if (a < 0 || a > 180 || p < 0 || p > kMostPower)
				continue;
			float x;
			float y;
			_Try(fTurn, a, p, x, y);
			const float cost = hypotf(x - goalX, y - goalY)
				+ abs(abs(a - 90) - 38) * 0.05f;
			if (cost < nearest) {
				nearest = cost;
				plan.angle = a;
				plan.power = p;
			}
		}
	}

	// Nobody shoots like a machine, but it gets nearer every time.
	static const struct {
		float	angle;
		float	power;
		float	learns;
	} kErrors[] = { { 9, 130, 0.2f }, { 5, 65, 0.4f }, { 2.6f, 34, 0.6f } };
	const int level = tank.player - kEasy;
	const float share = level < 0 ? 0
		: 1 / (1 + kErrors[level].learns * fTries[fTurn]);
	if (level >= 0) {
		const float a = kErrors[level].angle * share;
		const float p = kErrors[level].power * share;
		plan.angle += (int)lroundf(a * (_Random(201) - 100) / 100);
		plan.power += (int)lroundf(p * (_Random(201) - 100) / 100);
		plan.angle = std::max(0, std::min(plan.angle, 180));
		plan.power = std::max(0, std::min(plan.power, (int)kMostPower));
	}
	fTries[fTurn]++;

	// The largest one that leaves itself alone; Easy takes any. A good
	// one is not for the first try.
	const float far = fabsf(goalX - tank.x);
	float most = 0;
	for (int i = 1; i < kWeaponCount; i++) {
		if (!Has(fTurn, i))
			continue;
		const Weapon& weapon = kWeapons[i];
		// The outer ones of a spread come down a good way from the middle.
		const float reach = weapon.radius + (weapon.kind == kMissile ? 0
			: weapon.kind == kSpread ? far * weapon.count * 0.05f : 90);
		if (reach + 40 > far)
			continue;
		if (tank.player == kEasy) {
			if (_Random(4) == 0)
				plan.weapon = i;
			continue;
		}
		const float value = weapon.damage
			* (tank.player == kHard && weapon.count > 1 ? 1.6f : 1);
		if (value >= most && (fTries[fTurn] > 1 || value < 60)) {
			most = value;
			plan.weapon = i;
		}
	}
	if (tank.shield == kNobody && (tank.player != kEasy || _Random(3) == 0))
		plan.shield = BestShield(fTurn);
	return plan;
}


// #pragma mark - keeping a game


std::string
TankGame::Save() const
{
	std::ostringstream out;
	out << 1 << ' ' << fPhase << ' ' << fRound << ' ' << fTurn << ' '
		<< fTurns << ' ' << fRoundWinner << ' ' << fRandom << ' '
		<< fSetup.rounds << ' ' << fSetup.money << ' ' << fSetup.gravity
		<< ' ' << fSetup.order;
	for (int i = 0; i < kMostTanks; i++) {
		const Tank& tank = fTanks[i];
		out << ' ' << tank.player << ' ' << fOrder[i] << ' ' << fTries[i]
			<< ' ' << (int)tank.x << ' ' << (int)lroundf(tank.y * 10) << ' '
			<< tank.health << ' ' << tank.angle << ' ' << tank.power << ' '
			<< tank.weapon << ' ' << tank.shield << ' ' << tank.strength
			<< ' ' << tank.money << ' ' << tank.score;
		for (int j = 0; j < kItemCount; j++)
			out << ' ' << tank.stock[j];
	}
	for (int i = 0; i < kItemCount; i++)
		out << ' ' << fBought[i];
	for (int i = 0; i < kWide; i++)
		out << ' ' << (int)lroundf(fGround[i] * 10);
	return out.str();
}


bool
TankGame::Restore(const std::string& text)
{
	std::istringstream in(text);
	bool good = true;
	const auto read = [&](int least, int most) {
		int number = least;
		if (!(in >> number) || number < least || number > most) {
			good = false;
			return least;
		}
		return number;
	};
	TankGame game;
	read(1, 1);
	game.fPhase = (Phase)read(kAiming, kGameOver);
	game.fRound = read(1, kMostRounds);
	game.fTurn = read(0, kMostTanks - 1);
	game.fTurns = read(0, kMostTanks * kTurnsOfRound);
	game.fRoundWinner = read(kNobody, kMostTanks - 1);
	uint32_t random = 0;
	good = good && (in >> random) && random != 0;
	game.fSetup.rounds = read(kLeastRounds, kMostRounds);
	game.fSetup.money = read(0, kMostMoney);
	game.fSetup.gravity = read(0, kGravityCount - 1);
	game.fSetup.order = read(0, kOrderCount - 1);
	int seen = 0;
	for (int i = 0; i < kMostTanks && good; i++) {
		Tank& tank = game.fTanks[i];
		tank = Tank();
		tank.player = read(kAbsent, kPlayerCount - 1);
		game.fSetup.players[i] = tank.player;
		game.fOrder[i] = read(0, kMostTanks - 1);
		seen |= 1 << game.fOrder[i];
		game.fTries[i] = read(0, 1000);
		tank.x = read(0, kWide - 1);
		tank.y = read(0, kHigh * 10) / 10.0f;
		tank.health = read(0, kFullHealth);
		tank.angle = read(0, 180);
		tank.power = read(0, kMostPower);
		tank.weapon = read(0, kWeaponCount - 1);
		tank.shield = read(kNobody, kShieldCount - 1);
		tank.strength = read(0, 1000);
		tank.money = read(0, kMostMoney);
		tank.score = read(0, 1000000);
		for (int j = 0; j < kItemCount; j++)
			tank.stock[j] = read(0, kMostStock);
		tank.fallsFrom = -1;
	}
	for (int i = 0; i < kItemCount && good; i++)
		game.fBought[i] = read(0, kMostStock);
	for (int i = 0; i < kWide && good; i++)
		game.fGround[i] = read(0, kLowest * 10) / 10.0f;
	std::string rest;
	if (!good || (in >> rest) || seen != (1 << kMostTanks) - 1
		|| game.fPhase == kFiring || !IsGoodSetup(game.fSetup)
		|| game.fRound > game.fSetup.rounds
		|| (game.fPhase == kAiming && !game.IsAlive(game.fTurn))
		|| (game.fPhase == kBuying
			&& game.fTanks[game.fTurn].player != kPerson))
		return false;
	for (int i = 0; i < kItemCount; i++) {
		if (game.fBought[i] * kPrices[i].amount
				> game.fTanks[game.fTurn].stock[i])
			return false;
	}
	game.fRandom = random;
	*this = game;
	return true;
}
