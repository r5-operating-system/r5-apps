/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The round lower corners of a window's frame, and a tab of the theme.
 */


#include "FrameCorners.h"

#include <dlfcn.h>

#include <Window.h>

#include <algorithm>


typedef status_t (*GetFrameRadii)(BWindow* window, float* leftTop,
	float* rightTop, float* leftBottom, float* rightBottom);
typedef status_t (*SetCornerRadii)(BWindow* window, float leftTop,
	float rightTop, float leftBottom, float rightBottom);
typedef status_t (*SetTabButton)(BWindow* window, uint32 what);


// BAppearanceKit::get_window_frame_radii(), set_window_corner_radii() and
// set_window_tab_button() of WindowEffects.h. Linked to them, the game would
// not start on an R5 that is older than they are.
static GetFrameRadii
frame_radii_call()
{
	static const GetFrameRadii call = (GetFrameRadii)dlsym(RTLD_DEFAULT,
		"_ZN14BAppearanceKit22get_window_frame_radiiEP7BWindowPfS2_S2_S2_");
	return call;
}


static SetCornerRadii
corner_radii_call()
{
	static const SetCornerRadii call = (SetCornerRadii)dlsym(RTLD_DEFAULT,
		"_ZN14BAppearanceKit23set_window_corner_radiiEP7BWindowffff");
	return call;
}


void
ask_lower_corners(BWindow* window, float& left, float& right)
{
	left = right = 0;
	if (frame_radii_call() == NULL || corner_radii_call() == NULL
		|| frame_radii_call()(window, NULL, NULL, &left, &right) != B_OK) {
		return;
	}
	if (left <= 0 && right <= 0)
		return;
	// The arc of what lies inside the border is that much smaller.
	const float border = window->Frame().left - window->DecoratorFrame().left;
	left = std::max(0.0f, left - border);
	right = std::max(0.0f, right - border);
}


void
set_lower_corners(BWindow* window, float left, float right)
{
	if (corner_radii_call() != NULL)
		corner_radii_call()(window, 0, 0, left, right);
}


bool
set_tab_button(BWindow* window, uint32 what)
{
	static const SetTabButton call = (SetTabButton)dlsym(RTLD_DEFAULT,
		"_ZN14BAppearanceKit21set_window_tab_buttonEP7BWindowj");
	return call != NULL && call(window, what) == B_OK;
}
