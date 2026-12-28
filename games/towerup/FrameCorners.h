/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A bar along the bottom of a window: the round lower corners of its frame,
 * and a tab of the theme on the bar. An R5 without these calls in libr5ui
 * keeps a square bar, and the game draws the tab.
 */
#ifndef FRAME_CORNERS_H
#define FRAME_CORNERS_H


#include <SupportDefs.h>


class BWindow;


// The arcs inside the border of the frame, 0 where it is square
void	ask_lower_corners(BWindow* window, float& left, float& right);
void	set_lower_corners(BWindow* window, float left, float right);

// Only the tab of the window shows, as that of the active window, and a click
// on it sends `what` to the window. False if this R5 cannot do that.
bool	set_tab_button(BWindow* window, uint32 what);


#endif	// FRAME_CORNERS_H
