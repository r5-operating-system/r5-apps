/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of Abombniball.
 */


#include "AbombGame.h"

#include <math.h>
#include <string.h>

#include <algorithm>

#include "AbombLevels.h"


namespace {


// As the levels are written: a sign for each Tile
const char kSigns[] = ".sbgr2_<>^vLRUD";


}	// namespace


AbombGame::AbombGame()
{
	Start(kAbombLevels[0]);
}


int
AbombGame::DX(int direction)
{
	return direction == kLeft ? -1 : direction == kRight ? 1 : 0;
}


int
AbombGame::DY(int direction)
{
	return direction == kUp ? -1 : direction == kDown ? 1 : 0;
}


void
AbombGame::Start(const AbombLevel& level)
{
	for (int i = 0; i < kSide * kSide; i++) {
		const char* sign = strchr(kSigns, level.tiles[i]);
		fTiles[i] = sign != NULL && *sign != '\0' ? sign - kSigns : 0;
	}
	fBombCount = std::min(level.bombCount, (int)kMaxBombs);
	std::copy(level.bombs, level.bombs + fBombCount, fBombs);
	fActive = 0;
	fLeft = fBombs[0].seconds;
	fPoints = 0;
	fJumps = level.jumps;
	fX = fFromX = level.x;
	fY = fFromY = level.y;
	fMoving = false;
	fJumping = false;
	fInto = 0;
	fHeading = kNoDirection;
	fNext = kNoDirection;
	fNextJump = false;
	fEnd = 0;
}


int
AbombGame::TileAt(int x, int y) const
{
	return x < 0 || x >= kSide || y < 0 || y >= kSide ? (int)kHole
		: fTiles[y * kSide + x];
}


float
AbombGame::Way() const
{
	return fMoving ? std::min(1.0f, fInto / MoveTime(fJumping)) : 1;
}


int
AbombGame::_BombOn(int x, int y) const
{
	for (int i = fActive; i < fBombCount; i++) {
		if (fBombs[i].x == x && fBombs[i].y == y)
			return i;
	}
	return kNoBomb;
}


void
AbombGame::Go(Direction direction, bool jump)
{
	if (IsOver())
		return;
	fNext = direction;
	fNextJump = jump;
}


unsigned
AbombGame::Advance(float seconds)
{
	if (IsOver())
		return 0;
	unsigned events = 0;
	fLeft -= seconds;
	if (fMoving) {
		fInto += seconds;
		if (fInto >= MoveTime(fJumping))
			events |= _Land();
	}
	if (!IsOver() && !fMoving && fNext != kNoDirection) {
		const Direction direction = fNext;
		fNext = kNoDirection;
		events |= _Begin(direction, fNextJump, false);
	}
	// A bomb that was reached in this very moment is defused.
	if (!IsOver() && fLeft <= 0) {
		fLeft = 0;
		fEnd = kTooLate;
	}
	return events | fEnd;
}


unsigned
AbombGame::_Begin(Direction direction, bool jump, bool free)
{
	if (jump && !free) {
		if (fJumps == 0)
			return kNoJumps;
		fJumps--;
	}
	unsigned char& tile = fTiles[fY * kSide + fX];
	if (tile == kTwice)
		tile = kOnce;
	else if (tile == kOnce || (tile >= kBlue && tile <= kRed))
		tile = kHole;

	const int squares = jump ? 2 : 1;
	fFromX = fX;
	fFromY = fY;
	fX += DX(direction) * squares;
	fY += DY(direction) * squares;
	fHeading = direction;
	fMoving = true;
	fJumping = jump;
	fInto = 0;
	return jump ? kJumped : kStepped;
}


unsigned
AbombGame::_Land()
{
	fMoving = false;
	const int tile = TileAt(fX, fY);
	if (tile == kHole) {
		fEnd = kFell;
		return 0;
	}
	unsigned events = 0;
	const int bomb = _BombOn(fX, fY);
	if (bomb != kNoBomb && bomb != fActive) {
		fEnd = kWrongBomb;
		return 0;
	}
	if (bomb == fActive) {
		events |= kDefused;
		fActive++;
		fPoints += kPointsForSecond * (int)ceilf(fLeft);
		if (fActive == fBombCount) {
			fPoints += kPointsForJump * fJumps;
			fEnd = kDone;
			return events;
		}
		fLeft = fBombs[fActive].seconds;
	}
	if (tile >= kPush) {
		// An arrow does not wait for the player.
		fNext = kNoDirection;
		const bool fling = tile >= kFling;
		events |= _Begin((Direction)(tile - (fling ? kFling : kPush)),
			fling, true);
	}
	return events;
}
