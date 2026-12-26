/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the pictures that TowerUp reads, one on a line; for
 * build-game.sh.
 */


#include "Shelf.h"

#include <stdio.h>


int
main()
{
	for (const auto& pair : Shelf::Names())
		printf("%s.webp\n", pair.first.c_str());
	return 0;
}
