/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower behind the start screen.
 */
#ifndef DEMO_TOWER_H
#define DEMO_TOWER_H


class World;


// A city tower with people who have lived in it for some days; early in the
// evening. Takes a part of a second.
World*	make_demo_tower();

static const int kDemoLeft = 68;		// cells
static const int kDemoTop = 24;			// floors


#endif	// DEMO_TOWER_H
