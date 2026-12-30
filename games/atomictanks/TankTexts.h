/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the tanks and of what the shop has.
 */
#ifndef TANK_TEXTS_H
#define TANK_TEXTS_H


#include <String.h>


const char*				tank_name(int tank);
	// "Blue"
const char*				item_name(int item);
	// of the weapons, the shields and the parachute, as in TankGame
const char*				item_group(int item);
	// "Missiles"
BString					money_text(int money);
	// "$24,000"


#endif	// TANK_TEXTS_H
