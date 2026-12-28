/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The round lower corners of a window's frame, for a bar that lies along its
 * bottom. An R5 without the two calls in libr5ui keeps a square bar.
 */
#ifndef FRAME_CORNERS_H
#define FRAME_CORNERS_H


class BWindow;


// The arcs inside the border of the frame, 0 where it is square
void	ask_lower_corners(BWindow* window, float& left, float& right);
void	set_lower_corners(BWindow* window, float left, float right);


#endif	// FRAME_CORNERS_H
