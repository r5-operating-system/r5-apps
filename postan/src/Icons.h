/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The icons in the resources of Postan (Postan.icons.rdef).
 */
#ifndef ICONS_H
#define ICONS_H


#include <SupportDefs.h>


class BBitmap;


// The numbers are those of the resources.
enum icon_id {
	ICON_NONE = 0,
	ICON_MAIL,
	ICON_STAR,
	ICON_STAR_OFF,
	ICON_SAVE,
	ICON_PERSON,
	ICON_PEOPLE,
	ICON_LIST,
	ICON_TAG,
	ICON_NEW_POST,
	ICON_REPLY,
	ICON_BOOST,
	ICON_SEARCH,
	ICON_UP,
	ICON_BACK,
	ICON_IMAGE,
	ICON_POLL,
	ICON_GLOBE,
	ICON_LOCK,
	ICON_HOME,
	ICON_NOTIFICATIONS,
	ICON_WARNING,
	ICON_CHECK,
	ICON_LOGIN,
	ICON_BROWSER,
	ICON_CODE,
	ICON_NOT_FOUND
};


// A picture of side x side pixels that stays there while the program runs,
// or NULL. For the threads of windows. "faded" is for what was not done yet.
const BBitmap*	icon(icon_id id, float side, bool faded = false);

// After B_SCREEN_CHANGED: every icon is made again when it is asked for. The
// old ones stay, because a window may still draw them.
void		forget_icons();

// At the end of the program, when no window is left and the application still
// exists: a bitmap cannot be deleted without it.
void		free_icons();


#endif	// ICONS_H
