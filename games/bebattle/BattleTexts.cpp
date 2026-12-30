/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the fighters, and what they can do, in words.
 */


#include "BattleTexts.h"

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BattleTexts"


static BString
with_number(const char* text, const char* name, int number)
{
	BString result(text);
	result.ReplaceFirst(name, BString() << number);
	return result;
}


static BString
effect_text(const BattleGame::Action& action)
{
	const bool one = action.least == action.most;
	const char* text = "";
	switch (action.effect) {
		case BattleGame::kSlow:
			return B_TRANSLATE_COMMENT("slower turns",
				"What an action does to an enemy");
		case BattleGame::kPoison:
			return with_number(B_TRANSLATE("%number% damage a turn"),
				"%number%", BattleGame::kPoisonDamage);
		case BattleGame::kConvert:
			return B_TRANSLATE("changes sides");
		case BattleGame::kPurify:
			return B_TRANSLATE_COMMENT("takes effects away",
				"What the genie's Purify does: no more poison and so on");
		case BattleGame::kExplode:
			return B_TRANSLATE_COMMENT("takes both out",
				"What dynamite does: to the enemy and to itself");
		case BattleGame::kSpeed:
			return B_TRANSLATE_COMMENT("faster turns",
				"What an action does to a friend");
		case BattleGame::kStun:
			text = B_TRANSLATE_COMMENT("%least% to %most%, may stun",
				"So much damage, and sometimes the enemy has to rest long");
			break;
		case BattleGame::kDrain:
			text = B_TRANSLATE_COMMENT("takes over %least% to %most%",
				"So much health goes from the enemy to the genie");
			break;
		default:
			if (action.target == BattleGame::kEmptySquare) {
				return with_number(B_TRANSLATE("up to %number% squares"),
					"%number%", action.range);
			}
			if (action.target == BattleGame::kNoTarget)
				return B_TRANSLATE("do nothing");
			if (action.target == BattleGame::kEnemy) {
				text = one ? B_TRANSLATE("%most% damage")
					: B_TRANSLATE("%least% to %most% damage");
			} else {
				text = one ? B_TRANSLATE("%most% health back")
					: B_TRANSLATE("%least% to %most% health back");
			}
			break;
	}
	BString result = with_number(text, "%least%", action.least);
	return with_number(result, "%most%", action.most);
}


BattleTexts::BattleTexts()
	:
	next(B_TRANSLATE_COMMENT("Next", "Before the row of who moves next")),
	poisoned(B_TRANSLATE("poisoned")),
	stunned(B_TRANSLATE("stunned")),
	slow(B_TRANSLATE_COMMENT("slow", "A fighter that has fewer turns")),
	fast(B_TRANSLATE_COMMENT("fast", "A fighter that has more turns")),
	missed(B_TRANSLATE_COMMENT("No!", "A fighter that does not change sides"))
{
	const char* const kKinds[BattleGame::kKindCount] = {
		B_TRANSLATE("Robot"), B_TRANSLATE("Bull"), B_TRANSLATE("Wizard"),
		B_TRANSLATE("Genie"), B_TRANSLATE("Gremlin")
	};
	const char* const kActions[BattleGame::kKindCount][4] = {
		{ B_TRANSLATE("Punch"), B_TRANSLATE("Flying head"),
			B_TRANSLATE("Loose arm"), B_TRANSLATE("Repair") },
		{ B_TRANSLATE("Punch"), B_TRANSLATE("Fury"),
			B_TRANSLATE("Shotgun"), B_TRANSLATE("Slow down") },
		{ B_TRANSLATE("Zap"), B_TRANSLATE("Fireball"),
			B_TRANSLATE("Poison"), B_TRANSLATE("Win over") },
		{ B_TRANSLATE_COMMENT("Star", "Something the genie throws"),
			B_TRANSLATE("Heal"), B_TRANSLATE("Purify"),
			B_TRANSLATE("Drain") },
		{ B_TRANSLATE_COMMENT("Big bat", "A club to hit with"),
			B_TRANSLATE("Bazooka"), B_TRANSLATE("Dynamite"),
			B_TRANSLATE("Speed up") }
	};
	for (int kind = 0; kind < BattleGame::kKindCount; kind++) {
		kinds[kind] = kKinds[kind];
		for (int i = 0; i < BattleGame::kActionCount; i++) {
			const BattleGame::Action& action
				= BattleGame::ActionFor(kind, i);
			actions[kind][i] = i == BattleGame::kMove ? B_TRANSLATE("Move")
				: i == BattleGame::kWait ? B_TRANSLATE("Wait")
				: kActions[kind][i - 1];
			effects[kind][i] = effect_text(action);
			lines[kind][i] = effects[kind][i];
			if (action.target == BattleGame::kNoTarget
				|| action.effect == BattleGame::kExplode)
				continue;
			BString line(B_TRANSLATE_COMMENT("%what%, rest %rest%",
				"As in \"3 to 7 damage, rest 5\": how long the fighter "
				"rests afterwards"));
			line.ReplaceFirst("%what%", effects[kind][i]);
			line.ReplaceFirst("%rest%", BString() << action.rest);
			lines[kind][i] = line;
			rests[kind][i] = with_number(B_TRANSLATE("Rest: %rest%"),
				"%rest%", action.rest);
		}
	}
	for (int kind = 0; kind < BattleGame::kKindCount; kind++) {
		for (int i = 0; i < BattleGame::kActionCount; i++) {
			const int range = BattleGame::ActionFor(kind, i).range;
			if (range > 0) {
				reaches[kind][i] = with_number(
					B_TRANSLATE("Reach: %range%"), "%range%", range);
			}
		}
	}
	for (int i = 0; i <= BattleGame::kFullHealth; i++) {
		health[i] = with_number(B_TRANSLATE("%now% of %full% health"),
			"%now%", i);
		health[i].ReplaceFirst("%full%",
			BString() << (int)BattleGame::kFullHealth);
	}
}
