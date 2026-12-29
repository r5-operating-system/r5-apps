/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The levels of Abombniball. R5's own, made by make-levels.py.
 */
#ifndef ABOMB_LEVELS_H
#define ABOMB_LEVELS_H


#include "AbombGame.h"


struct AbombLevel {
	const char*			tiles;
		// 10 rows of 10: "." a hole, s solid, b g r the colors, 2 twice,
		// < > ^ v pushes, L R U D makes jump
	int					x;
	int					y;
		// where the ball starts
	int					jumps;
	int					bombCount;
	AbombGame::Bomb		bombs[AbombGame::kMaxBombs];
	const char*			way;
		// one that works, for the tests: l r u d a step, L R U D a jump
};


const int kAbombLevelCount = 24;

extern const AbombLevel kAbombLevels[kAbombLevelCount];


#endif	// ABOMB_LEVELS_H
