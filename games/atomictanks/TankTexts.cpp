/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the tanks and of what the shop has.
 */


#include "TankTexts.h"

#include <Catalog.h>
#include <NumberFormat.h>

#include "TankGame.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TankTexts"


const char*
tank_name(int tank)
{
	switch (tank) {
		case 0:
			return B_TRANSLATE_COMMENT("Blue", "The tank");
		case 1:
			return B_TRANSLATE_COMMENT("Red", "The tank");
		case 2:
			return B_TRANSLATE_COMMENT("Green", "The tank");
	}
	return B_TRANSLATE_COMMENT("Yellow", "The tank");
}


const char*
item_name(int item)
{
	switch (item) {
		case 0:
			return B_TRANSLATE("Small Missile");
		case 1:
			return B_TRANSLATE("Medium Missile");
		case 2:
			return B_TRANSLATE("Large Missile");
		case 3:
			return B_TRANSLATE("Small Nuke");
		case 4:
			return B_TRANSLATE("Nuke");
		case 5:
			return B_TRANSLATE("Death Head");
		case 6:
			return B_TRANSLATE("Small Spread");
		case 7:
			return B_TRANSLATE("Medium Spread");
		case 8:
			return B_TRANSLATE("Large Spread");
		case 9:
			return B_TRANSLATE("Super Spread");
		case 10:
			return B_TRANSLATE("Death Spread");
		case 11:
			return B_TRANSLATE("Armageddon");
		case 12:
			return B_TRANSLATE("Small Roller");
		case 13:
			return B_TRANSLATE("Large Roller");
		case 14:
			return B_TRANSLATE("Death Roller");
		case 15:
			return B_TRANSLATE("Cluster Bomb");
		case 16:
			return B_TRANSLATE("Super Cluster");
		case 17:
			return B_TRANSLATE("Funky Bomb");
		case 18:
			return B_TRANSLATE("Funky Death");
		case 19:
			return B_TRANSLATE("Light Shield");
		case 20:
			return B_TRANSLATE("Medium Shield");
		case 21:
			return B_TRANSLATE("Large Shield");
		case 22:
			return B_TRANSLATE("Deflector Shield");
	}
	return B_TRANSLATE("Parachute");
}


const char*
item_group(int item)
{
	if (item >= TankGame::kWeaponCount)
		return B_TRANSLATE("Protection");
	switch (TankGame::WeaponAt(item).kind) {
		case TankGame::kMissile:
			return B_TRANSLATE("Missiles");
		case TankGame::kSpread:
			return B_TRANSLATE("Spreads");
		case TankGame::kRoller:
			return B_TRANSLATE("Rollers");
	}
	return B_TRANSLATE("Clusters");
}


BString
money_text(int money)
{
	BNumberFormat format;
	BString number;
	if (format.Format(number, (int32)money) != B_OK)
		number << money;
	return number.Prepend("$");
}
