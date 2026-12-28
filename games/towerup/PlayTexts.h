/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What there is to do in the tower, in words: assignments, guests who come
 * back, reviews, the character of the tower, feasts and the explanation.
 */
#ifndef PLAY_TEXTS_H
#define PLAY_TEXTS_H


#include <String.h>

#include "IconButton.h"
#include "World.h"


const char*	site_name(Site site);
const char*	site_note(Site site);
const char*	game_name(GameKind game);
BString		game_note(GameKind game);

const char*	character_name(Character character);
const char*	character_note(Character character);
// "Choose hotel tower"
const char*	character_choice(Character character);

const char*	task_name(TaskKind kind);
BString		task_text(const Task& task);
// "31 / 40", or nothing when only the bar says it
BString		task_part(const Task& task);
IconName	task_icon(TaskKind kind);
BString		task_reward(const Task& task);
// "5 shops are open."
BString		task_done_text(TaskKind kind);

// "24 waiting"
BString		row_text(int count);

const char*	known_name(KnownGuest guest);
const char*	known_work(KnownGuest guest);
int			known_look(KnownGuest guest);
// One of the three steps; `done`, `now`, or not yet
const char*	story_name(KnownGuest guest, int step);
const char*	story_text(KnownGuest guest, int step, int done);

BString		review_name(const Review& review);
const char*	review_text(RoomKind kind, int reason);

const char*	guide_name(int step);
const char*	guide_text(int step);

const char*	feast_text(Feast feast);
// Of what is new in version 1.4; false for other news
bool		play_news_text(const World& world, const News& news,
				BString& text);

// "3.8" as people write it here
BString		rating_text(float rating);
// The stars of a room with a rating, to the nearest whole one
BString		rating_stars(float rating);


#endif	// PLAY_TEXTS_H
