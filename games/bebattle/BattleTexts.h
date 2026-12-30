/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the fighters, and what they can do, in words.
 */
#ifndef BATTLE_TEXTS_H
#define BATTLE_TEXTS_H


#include <String.h>

#include "BattleGame.h"


// Made once, in the window's thread; the field draws them from another one.
struct BattleTexts {
								BattleTexts();

			BString				kinds[BattleGame::kKindCount];
			BString				actions[BattleGame::kKindCount]
									[BattleGame::kActionCount];
			// "3 to 7 damage"
			BString				effects[BattleGame::kKindCount]
									[BattleGame::kActionCount];
			// "3 to 7 damage, rest 5"
			BString				lines[BattleGame::kKindCount]
									[BattleGame::kActionCount];
			// "Reach: 5" and "Rest: 5", or empty
			BString				reaches[BattleGame::kKindCount]
									[BattleGame::kActionCount];
			BString				rests[BattleGame::kKindCount]
									[BattleGame::kActionCount];
			// "8 of 10 health"
			BString				health[BattleGame::kFullHealth + 1];
			BString				next;
			BString				poisoned;
			BString				stunned;
			BString				slow;
			BString				fast;
			BString				missed;
};


#endif	// BATTLE_TEXTS_H
