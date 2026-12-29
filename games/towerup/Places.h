/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Where people can be in the rooms. Written by art/rooms.py.
 */
#ifndef PLACES_H
#define PLACES_H


enum Doing {
	kStand, kHold, kTalk, kWork, kBack, kSit, kFront
};


// x and y in meters from the left and the front of the room. "side": -1 left, 1
// right, 0 to us, 2 away from us. What is below "low" is behind a counter.
struct Place {
	float	x;
	float	y;
	Doing	doing;
	int		side;
	float	low;
	bool	staff;
	float	z;
};


static const Place kLobby0[] = {
	{ 5.8f, 3.4f, kStand, 0, 1.07f, true, 0.0f }
};

static const Place kLobby1[] = {
	{ 6.0f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.3f, 3.0f, kFront, 0, 0.0f, false, 0.02f }
};

static const Place kLobby2[] = {
	{ 5.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f }
};

static const Place kLobby3[] = {
	{ 5.8f, 2.35f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kHomeSmall0[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall1[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall2[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall3[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall4[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall5[] = {
	{ 1.1f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.3f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.8f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall6[] = {
	{ 2.75f, 2.1f, kWork, 1, 0.0f, false, 0.0f },
	{ 6.2f, 1.5f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall7[] = {
	{ 0.95f, 2.05f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.2f, 2.05f, kSit, -1, 0.0f, false, 0.0f },
	{ 3.9f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall8[] = {
	{ 1.2f, 2.75f, kFront, 0, 0.0f, false, 0.0f },
	{ 2.7f, 2.75f, kFront, 0, 0.0f, false, 0.0f },
	{ 4.25f, 1.95f, kFront, 0, 0.0f, false, 0.05f },
	{ 5.6f, 1.5f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHomeSmall9[] = {
	{ 6.0f, 1.95f, kBack, 2, 0.74f, false, 0.0f },
	{ 4.35f, 1.6f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium0[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium1[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium2[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium3[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium4[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium5[] = {
	{ 1.3f, 2.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.7f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.1f, 1.1f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium6[] = {
	{ 3.2f, 2.9f, kStand, -1, 0.0f, false, 0.0f },
	{ 5.4f, 1.8f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium7[] = {
	{ 2.0f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.0f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.45f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.0f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeMedium8[] = {
	{ 3.42f, 2.1f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.28f, 2.1f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.47f, 2.5f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kHomeMedium9[] = {
	{ 1.3f, 2.35f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.2f, 2.6f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.4f, 1.1f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge0[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge1[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge2[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge3[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge4[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge5[] = {
	{ 2.0f, 3.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.4f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.95f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 10.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge6[] = {
	{ 9.5f, 1.0f, kBack, 2, 0.0f, false, 0.26f },
	{ 3.6f, 2.9f, kFront, 0, 0.0f, false, 0.0f },
	{ 4.5f, 2.9f, kFront, 0, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge7[] = {
	{ 6.1f, 2.75f, kFront, 0, 0.0f, false, 0.0f },
	{ 7.1f, 2.75f, kFront, 0, 0.0f, false, 0.0f },
	{ 8.95f, 2.55f, kWork, 1, 0.0f, false, 0.02f },
	{ 4.2f, 1.4f, kStand, 1, 0.0f, false, 0.0f },
	{ 12.3f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge8[] = {
	{ 4.95f, 2.2f, kFront, 0, 0.0f, false, 0.1f },
	{ 6.68f, 1.85f, kSit, 1, 0.0f, false, -0.25f },
	{ 8.72f, 1.85f, kSit, -1, 0.0f, false, -0.25f },
	{ 10.6f, 1.6f, kStand, 1, 0.0f, false, 0.0f },
	{ 3.9f, 1.2f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kHomeLarge9[] = {
	{ 3.9f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.3f, 2.95f, kFront, 0, 0.0f, false, 0.0f },
	{ 8.3f, 2.95f, kFront, 0, 0.0f, false, 0.0f },
	{ 9.55f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 12.15f, 2.15f, kSit, -1, 0.0f, false, 0.0f }
};

static const Place kOffice0[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice1[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice2[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice3[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice4[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice5[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice6[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice7[] = {
	{ 0.88f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.42f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.58f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.3f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice8[] = {
	{ 7.3f, 3.2f, kTalk, -1, 0.0f, false, 1.72f },
	{ 1.45f, 2.9f, kFront, 0, 0.74f, false, 0.0f },
	{ 2.45f, 2.9f, kFront, 0, 0.74f, false, 0.0f },
	{ 3.45f, 2.9f, kFront, 0, 0.74f, false, 0.0f }
};

static const Place kOffice9[] = {
	{ 1.53f, 2.6f, kFront, 0, 0.75f, false, 0.0f },
	{ 3.88f, 2.6f, kFront, 0, 0.75f, false, 0.0f },
	{ 6.23f, 2.6f, kFront, 0, 0.75f, false, 0.0f },
	{ 7.75f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kOffice10[] = {
	{ 6.0f, 2.8f, kFront, 0, 0.78f, false, 0.0f },
	{ 2.1f, 1.85f, kFront, 0, 0.0f, false, 0.0f },
	{ 4.2f, 2.5f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kOffice11[] = {
	{ 1.3f, 2.8f, kFront, 0, 0.74f, false, 0.0f },
	{ 2.42f, 2.8f, kFront, 0, 0.74f, false, 0.0f },
	{ 3.54f, 2.8f, kFront, 0, 0.74f, false, 0.0f },
	{ 5.3f, 2.42f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.42f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.55f, 0.7f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice12[] = {
	{ 1.11f, 1.85f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.83f, 1.85f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.55f, 1.85f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.9f, 2.4f, kHold, 1, 0.0f, false, 0.0f },
	{ 6.7f, 2.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice13[] = {
	{ 1.65f, 3.55f, kFront, 0, 1.16f, false, 0.42f },
	{ 3.5f, 3.55f, kFront, 0, 1.16f, false, 0.42f },
	{ 5.35f, 3.55f, kFront, 0, 1.16f, false, 0.42f },
	{ 1.3f, 2.0f, kFront, 0, 0.74f, false, 0.0f },
	{ 3.15f, 2.0f, kFront, 0, 0.74f, false, 0.0f },
	{ 5.0f, 2.0f, kFront, 0, 0.74f, false, 0.0f },
	{ 6.85f, 2.0f, kFront, 0, 0.74f, false, 0.0f }
};

static const Place kOffice14[] = {
	{ 1.42f, 2.75f, kStand, 0, 1.2f, false, 0.0f },
	{ 3.17f, 2.75f, kStand, 0, 1.2f, false, 0.0f },
	{ 4.92f, 2.75f, kStand, 0, 1.2f, false, 0.0f },
	{ 7.55f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kOffice15[] = {
	{ 1.35f, 2.9f, kFront, 0, 0.78f, false, 0.0f },
	{ 3.5f, 2.9f, kFront, 0, 0.78f, false, 0.0f },
	{ 5.0f, 2.3f, kFront, 0, 0.0f, false, 0.18f },
	{ 7.2f, 1.1f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kOffice16[] = {
	{ 1.27f, 2.75f, kFront, 0, 0.75f, false, 0.0f },
	{ 3.02f, 2.75f, kFront, 0, 0.75f, false, 0.0f },
	{ 4.77f, 2.75f, kFront, 0, 0.75f, false, 0.0f },
	{ 6.3f, 1.55f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kOffice17[] = {
	{ 4.25f, 2.8f, kFront, 0, 0.78f, false, 0.0f },
	{ 1.95f, 1.7f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.5f, 1.6f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle0[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle1[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle2[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle3[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle4[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle5[] = {
	{ 3.0f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.4f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle6[] = {
	{ 2.3f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle7[] = {
	{ 3.4f, 2.95f, kFront, 0, 0.0f, false, 0.0f },
	{ 2.35f, 1.4f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSingle8[] = {
	{ 2.95f, 2.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.65f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble0[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble1[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble2[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble3[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble4[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble5[] = {
	{ 4.5f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 4.8f, 1.3f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble6[] = {
	{ 4.4f, 1.7f, kHold, -1, 0.0f, false, 0.0f },
	{ 2.9f, 1.5f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble7[] = {
	{ 3.82f, 2.6f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.1f, 1.3f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kHotelDouble8[] = {
	{ 5.2f, 2.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.9f, 1.4f, kStand, -1, 0.0f, false, 0.0f },
	{ 2.2f, 1.6f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kHotelSuite0[] = {
	{ 4.9f, 2.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.85f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 1.3f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite1[] = {
	{ 4.9f, 2.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.85f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 1.3f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite2[] = {
	{ 4.9f, 2.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.85f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 1.3f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite3[] = {
	{ 4.9f, 2.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.85f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.5f, 3.0f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 1.3f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite4[] = {
	{ 7.5f, 2.3f, kFront, 0, 0.0f, false, 0.0f },
	{ 8.4f, 2.3f, kFront, 0, 0.0f, false, 0.0f },
	{ 4.0f, 1.2f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite5[] = {
	{ 5.8f, 2.1f, kFront, 0, 0.0f, false, 0.0f },
	{ 7.2f, 1.9f, kFront, 0, 0.0f, false, 0.0f },
	{ 4.2f, 1.3f, kStand, -1, 0.0f, false, 0.0f },
	{ 8.9f, 1.5f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSuite6[] = {
	{ 6.4f, 2.7f, kFront, 0, 0.0f, false, -0.05f },
	{ 3.95f, 1.4f, kStand, 1, 0.0f, false, 0.0f },
	{ 8.6f, 1.5f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kFastFood0[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood1[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood2[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood3[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood4[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood5[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood6[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood7[] = {
	{ 6.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.2f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.4f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.1f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.3f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.7f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood8[] = {
	{ 1.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.5f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 5.95f, 1.95f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.92f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.18f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.57f, 2.1f, kSit, 1, 0.0f, false, 0.0f },
	{ 10.83f, 2.1f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.4f, 1.2f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kFastFood9[] = {
	{ 1.2f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 4.3f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.32f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.58f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.52f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.78f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.72f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.98f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.6f, 1.5f, kHold, -1, 0.0f, false, 0.0f },
	{ 2.7f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kFastFood10[] = {
	{ 1.5f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.4f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 8.92f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 10.18f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.12f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 12.38f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.6f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kFastFood11[] = {
	{ 1.75f, 1.62f, kSit, 1, 0.0f, false, 0.33f },
	{ 2.6f, 1.62f, kSit, -1, 0.0f, false, 0.33f },
	{ 5.15f, 1.62f, kBack, 2, 0.0f, false, 0.33f },
	{ 2.1f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 5.0f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 7.67f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.93f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.92f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.18f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.7f, 1.7f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kFastFood12[] = {
	{ 2.7f, 2.9f, kStand, 0, 1.1f, true, 0.0f },
	{ 4.1f, 2.9f, kStand, 0, 1.1f, true, 0.0f },
	{ 3.4f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.28f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.72f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.38f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 10.82f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.48f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 12.92f, 1.9f, kSit, -1, 0.0f, false, 0.0f }
};

static const Place kFastFood13[] = {
	{ 4.5f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.4f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.1f, 2.6f, kWork, -1, 0.0f, true, 0.0f },
	{ 7.75f, 2.1f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.45f, 2.1f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.85f, 2.1f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.55f, 2.1f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.95f, 2.1f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.65f, 2.1f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.5f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar0[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar1[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar2[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar3[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar4[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar5[] = {
	{ 4.9f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.1f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.2f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.95f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.8f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar6[] = {
	{ 1.5f, 3.2f, kStand, 0, 1.1f, true, 0.0f },
	{ 4.95f, 3.05f, kFront, 0, 0.75f, false, 0.0f },
	{ 4.27f, 2.25f, kSit, 1, 0.0f, false, 0.0f },
	{ 6.5f, 3.05f, kFront, 0, 0.75f, false, 0.0f },
	{ 8.05f, 3.05f, kFront, 0, 0.75f, false, 0.0f },
	{ 8.73f, 2.25f, kSit, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar7[] = {
	{ 7.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 5.7f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.2f, 1.57f, kSit, 1, 0.0f, false, 0.3f },
	{ 8.0f, 1.57f, kSit, -1, 0.0f, false, 0.3f },
	{ 4.4f, 1.4f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar8[] = {
	{ 1.2f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.55f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.05f, 1.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.95f, 1.9f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.45f, 1.9f, kSit, -1, 0.0f, false, 0.0f }
};

static const Place kCoffeeBar9[] = {
	{ 1.6f, 3.2f, kStand, 0, 1.1f, true, 0.0f },
	{ 3.65f, 2.05f, kSit, 1, 0.0f, false, -0.04f },
	{ 7.85f, 2.05f, kSit, -1, 0.0f, false, -0.04f },
	{ 6.0f, 1.4f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kRestaurant0[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant1[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant2[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant3[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant4[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant5[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant6[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant7[] = {
	{ 1.36f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.04f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 4.26f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.94f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.16f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.84f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.06f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.74f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 13.5f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.55f, 1.2f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRestaurant8[] = {
	{ 1.8f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 2.95f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 5.25f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 6.4f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 8.7f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 9.85f, 1.32f, kBack, 2, 0.0f, false, 0.2f },
	{ 3.0f, 3.1f, kStand, 0, 1.05f, true, 0.0f },
	{ 6.3f, 3.1f, kStand, 0, 1.05f, true, 0.0f },
	{ 9.6f, 3.1f, kStand, 0, 1.05f, true, 0.0f },
	{ 13.2f, 1.8f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kRestaurant9[] = {
	{ 1.1f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 1.8f, 2.25f, kSit, -1, 0.0f, false, 0.0f },
	{ 2.9f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 4.7f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 5.4f, 2.25f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.5f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 8.3f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 9.0f, 2.25f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.1f, 3.15f, kFront, 0, 0.75f, false, 0.0f },
	{ 12.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 13.4f, 1.6f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kRestaurant10[] = {
	{ 1.05f, 1.92f, kSit, 1, 0.0f, false, 0.0f },
	{ 2.55f, 1.92f, kSit, -1, 0.0f, false, 0.0f },
	{ 3.15f, 1.92f, kSit, 1, 0.0f, false, 0.0f },
	{ 4.65f, 1.92f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.85f, 1.92f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.35f, 1.92f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.05f, 1.92f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.55f, 1.92f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.7f, 1.4f, kHold, -1, 0.0f, true, 0.0f }
};

static const Place kRestaurant11[] = {
	{ 1.25f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 3.15f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 5.05f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 9.85f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 11.75f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 13.65f, 2.85f, kFront, 0, 0.78f, false, 0.0f },
	{ 6.3f, 1.4f, kHold, 1, 0.0f, true, 0.0f },
	{ 8.5f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kRestaurant12[] = {
	{ 0.88f, 1.8f, kSit, 1, 0.0f, false, 0.0f },
	{ 2.32f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 3.68f, 1.8f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.12f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.88f, 1.8f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.32f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.68f, 1.8f, kSit, 1, 0.0f, false, 0.0f },
	{ 14.12f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.1f, 1.3f, kHold, -1, 0.0f, true, 0.0f },
	{ 8.4f, 1.1f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub0[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.4f, 1.6f, kHold, 1, 0.0f, false, 0.0f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub1[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.4f, 1.6f, kHold, 1, 0.0f, false, 0.0f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub2[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.9f, 3.05f, kFront, 0, 0.0f, false, 0.02f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub3[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.0f, 2.35f, kBack, 2, 0.0f, true, 0.0f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub4[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.6f, 1.8f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.3f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub5[] = {
	{ 0.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 2.9f, 1.72f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.72f, kSit, -1, 0.0f, false, 0.32f },
	{ 6.3f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.5f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.6f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.8f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.9f, 3.05f, kFront, 0, 0.0f, false, 0.02f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kHold, 0, 1.07f, true, 0.0f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub6[] = {
	{ 1.1f, 1.57f, kSit, 1, 0.0f, false, 0.3f },
	{ 2.2f, 1.57f, kSit, 1, 0.0f, false, 0.3f },
	{ 4.4f, 1.57f, kSit, -1, 0.0f, false, 0.3f },
	{ 1.6f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.68f, 1.95f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.12f, 1.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.23f, 1.95f, kSit, 1, 0.0f, false, 0.0f },
	{ 10.67f, 1.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.6f, 1.2f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kPub7[] = {
	{ 1.0f, 1.57f, kSit, 1, 0.0f, false, 0.22f },
	{ 4.45f, 1.57f, kSit, -1, 0.0f, false, 0.22f },
	{ 2.0f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 4.2f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 9.0f, 2.55f, kBack, 2, 0.0f, true, 0.0f },
	{ 9.77f, 1.92f, kSit, 1, 0.0f, false, 0.0f },
	{ 11.63f, 1.92f, kSit, -1, 0.0f, false, 0.0f },
	{ 10.7f, 2.75f, kFront, 0, 0.76f, false, 0.0f }
};

static const Place kPub8[] = {
	{ 1.2f, 1.57f, kSit, 1, 0.0f, false, 0.24f },
	{ 3.5f, 1.57f, kSit, -1, 0.0f, false, 0.24f },
	{ 4.65f, 1.57f, kSit, -1, 0.0f, false, 0.24f },
	{ 1.8f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.85f, 1.68f, kSit, 1, 0.0f, false, 0.02f },
	{ 8.15f, 1.68f, kSit, -1, 0.0f, false, 0.02f },
	{ 9.4f, 1.68f, kSit, 1, 0.0f, false, 0.02f },
	{ 10.7f, 1.68f, kSit, -1, 0.0f, false, 0.02f },
	{ 5.9f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kPub9[] = {
	{ 1.5f, 3.2f, kStand, 0, 1.1f, true, 0.0f },
	{ 4.3f, 3.2f, kStand, 0, 1.1f, true, 0.0f },
	{ 0.9f, 1.57f, kSit, 1, 0.0f, false, 0.32f },
	{ 3.9f, 1.57f, kSit, -1, 0.0f, false, 0.32f },
	{ 9.8f, 2.6f, kHold, 1, 0.0f, true, 0.2f },
	{ 6.67f, 2.65f, kSit, 1, 0.0f, false, 0.0f },
	{ 8.13f, 2.65f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.95f, 1.3f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kShop0[] = {
	{ 6.4f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.2f, 1.7f, kHold, -1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop1[] = {
	{ 1.5f, 2.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.6f, 1.6f, kHold, -1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop2[] = {
	{ 2.6f, 1.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.0f, 1.5f, kHold, -1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop3[] = {
	{ 2.4f, 2.9f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.97f, 1.95f, kSit, 1, 0.0f, false, 0.0f }
};

static const Place kShop4[] = {
	{ 2.0f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.0f, 1.4f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop5[] = {
	{ 1.4f, 2.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.3f, 1.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.4f, 2.95f, kStand, 0, 1.07f, true, 0.0f }
};

static const Place kShop6[] = {
	{ 1.6f, 1.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.3f, 1.3f, kHold, 1, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop7[] = {
	{ 1.75f, 2.9f, kWork, -1, 0.0f, true, 0.0f },
	{ 2.4f, 2.9f, kWork, 1, 0.0f, true, 0.0f },
	{ 5.25f, 2.9f, kWork, -1, 0.0f, true, 0.0f },
	{ 6.1f, 3.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 6.85f, 3.2f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kShop8[] = {
	{ 4.35f, 2.05f, kFront, 0, 0.0f, false, 0.0f },
	{ 2.2f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.2f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop9[] = {
	{ 6.9f, 3.0f, kStand, 0, 1.07f, true, 0.0f },
	{ 1.8f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.0f, 1.6f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kShop10[] = {
	{ 5.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.0f, 2.4f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.9f, 1.5f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kShop11[] = {
	{ 6.4f, 2.2f, kBack, 2, 0.0f, true, 0.0f },
	{ 2.7f, 1.5f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kShop12[] = {
	{ 4.0f, 3.2f, kStand, 0, 0.9f, true, 0.0f },
	{ 4.1f, 1.7f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kShop13[] = {
	{ 6.3f, 3.0f, kStand, 0, 1.07f, true, 0.0f },
	{ 2.4f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.6f, 1.5f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kShop14[] = {
	{ 2.1f, 2.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.6f, 1.8f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kShop15[] = {
	{ 1.6f, 1.25f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kHold, -1, 0.0f, false, 0.0f },
	{ 7.3f, 1.7f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kShop16[] = {
	{ 2.6f, 3.0f, kStand, 0, 1.07f, true, 0.0f },
	{ 3.4f, 1.5f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.0f, 1.3f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kShop17[] = {
	{ 1.6f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.7f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kShop18[] = {
	{ 1.7f, 2.5f, kFront, 0, 0.75f, true, 0.0f },
	{ 3.1f, 1.4f, kHold, -1, 0.0f, false, 0.0f },
	{ 5.9f, 1.5f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kShop19[] = {
	{ 1.4f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 4.9f, 1.5f, kStand, 1, 0.0f, false, 0.0f },
	{ 6.8f, 2.3f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kCinema0[] = {
	{ 5.48f, 0.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.48f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.23f, 0.95f, kSit, -1, 0.0f, false, 0.42f },
	{ 7.23f, 1.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 8.98f, 0.95f, kSit, -1, 0.0f, false, 0.84f },
	{ 8.98f, 1.85f, kSit, -1, 0.0f, false, 0.84f },
	{ 10.73f, 0.95f, kSit, -1, 0.0f, false, 1.26f },
	{ 10.73f, 1.85f, kSit, -1, 0.0f, false, 1.26f },
	{ 12.48f, 0.95f, kSit, -1, 0.0f, false, 1.68f },
	{ 12.48f, 1.85f, kSit, -1, 0.0f, false, 1.68f },
	{ 14.23f, 0.95f, kSit, -1, 0.0f, false, 2.1f },
	{ 14.23f, 1.85f, kSit, -1, 0.0f, false, 2.1f }
};

static const Place kCinema1[] = {
	{ 5.48f, 0.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.48f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.23f, 0.95f, kSit, -1, 0.0f, false, 0.42f },
	{ 7.23f, 1.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 8.98f, 0.95f, kSit, -1, 0.0f, false, 0.84f },
	{ 8.98f, 1.85f, kSit, -1, 0.0f, false, 0.84f },
	{ 10.73f, 0.95f, kSit, -1, 0.0f, false, 1.26f },
	{ 10.73f, 1.85f, kSit, -1, 0.0f, false, 1.26f },
	{ 12.48f, 0.95f, kSit, -1, 0.0f, false, 1.68f },
	{ 12.48f, 1.85f, kSit, -1, 0.0f, false, 1.68f },
	{ 14.23f, 0.95f, kSit, -1, 0.0f, false, 2.1f },
	{ 14.23f, 1.85f, kSit, -1, 0.0f, false, 2.1f }
};

static const Place kCinema2[] = {
	{ 5.48f, 0.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.48f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.23f, 0.95f, kSit, -1, 0.0f, false, 0.42f },
	{ 7.23f, 1.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 8.98f, 0.95f, kSit, -1, 0.0f, false, 0.84f },
	{ 8.98f, 1.85f, kSit, -1, 0.0f, false, 0.84f },
	{ 10.73f, 0.95f, kSit, -1, 0.0f, false, 1.26f },
	{ 10.73f, 1.85f, kSit, -1, 0.0f, false, 1.26f },
	{ 12.48f, 0.95f, kSit, -1, 0.0f, false, 1.68f },
	{ 12.48f, 1.85f, kSit, -1, 0.0f, false, 1.68f },
	{ 14.23f, 0.95f, kSit, -1, 0.0f, false, 2.1f },
	{ 14.23f, 1.85f, kSit, -1, 0.0f, false, 2.1f }
};

static const Place kPartyHall0[] = {
	{ 5.15f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.65f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.75f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 12.25f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 14.35f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 16.85f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 9.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 13.0f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 14.1f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.9f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 3.1f, 2.0f, kTalk, 1, 0.0f, true, 0.45f }
};

static const Place kPartyHall1[] = {
	{ 5.15f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.65f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.75f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 12.25f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 14.35f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 16.85f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 9.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 13.0f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 14.1f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.9f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 3.1f, 2.0f, kTalk, 1, 0.0f, true, 0.45f }
};

static const Place kPartyHall2[] = {
	{ 5.15f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.65f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.75f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 12.25f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 14.35f, 1.7f, kTalk, 1, 0.0f, false, 0.0f },
	{ 16.85f, 1.7f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 9.2f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 13.0f, 1.2f, kHold, -1, 0.0f, false, 0.0f },
	{ 14.1f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.9f, 1.2f, kHold, 1, 0.0f, false, 0.0f },
	{ 3.1f, 2.0f, kTalk, 1, 0.0f, true, 0.45f }
};

static const Place kHousekeeping0[] = {
	{ 1.6f, 2.5f, kBack, 2, 0.0f, true, 0.0f },
	{ 4.7f, 1.8f, kStand, 1, 0.0f, true, 0.0f },
	{ 3.4f, 1.5f, kStand, -1, 0.0f, true, 0.0f }
};

static const Place kSecurity0[] = {
	{ 3.0f, 2.3f, kBack, 2, 0.0f, true, 0.0f },
	{ 5.2f, 1.6f, kStand, -1, 0.0f, true, 0.0f },
	{ 6.6f, 1.8f, kStand, 0, 0.0f, true, 0.0f }
};

static const Place kMedical0[] = {
	{ 1.9f, 3.2f, kStand, 0, 1.07f, true, 0.0f },
	{ 6.35f, 1.6f, kWork, 1, 0.0f, true, 0.0f },
	{ 4.1f, 3.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.5f, 3.2f, kFront, 0, 0.0f, false, 0.0f },
	{ 9.0f, 1.4f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kRecycling0[] = {
	{ 5.1f, 1.4f, kWork, 1, 0.0f, true, 0.0f },
	{ 1.6f, 1.7f, kBack, 2, 0.0f, true, 0.0f }
};

static const Place kMetro0[] = {
	{ 2.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 4.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 1.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f },
	{ 8.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 10.4f, 2.8f, kHold, 1, 0.0f, false, 1.05f },
	{ 7.1f, 2.8f, kStand, -1, 0.0f, false, 1.05f },
	{ 14.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 16.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 13.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f },
	{ 20.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 22.4f, 2.8f, kHold, 1, 0.0f, false, 1.05f },
	{ 19.1f, 2.8f, kStand, -1, 0.0f, false, 1.05f },
	{ 26.6f, 3.4f, kFront, 0, 0.0f, false, 1.03f },
	{ 28.4f, 2.8f, kHold, -1, 0.0f, false, 1.05f },
	{ 25.1f, 2.8f, kStand, 1, 0.0f, false, 1.05f }
};

static const Place kStationHall0[] = {
	{ 1.7f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 27.4f, 2.8f, kStand, 0, 1.0f, true, 0.0f },
	{ 25.6f, 1.4f, kHold, 1, 0.0f, false, 0.0f },
	{ 9.15f, 2.95f, kFront, 0, 0.0f, false, 0.0f },
	{ 20.15f, 2.95f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kStationHall1[] = {
	{ 1.7f, 2.3f, kBack, 2, 0.0f, false, 0.0f },
	{ 27.4f, 2.8f, kStand, 0, 1.0f, true, 0.0f },
	{ 25.6f, 1.4f, kHold, 1, 0.0f, false, 0.0f },
	{ 9.15f, 2.95f, kFront, 0, 0.0f, false, 0.0f },
	{ 20.15f, 2.95f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kPassage0[] = {
	{ 1.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kPassage1[] = {
	{ 1.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kPassage2[] = {
	{ 1.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f },
	{ 5.6f, 2.85f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kMuseum0[] = {
	{ 3.0f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.4f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.8f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 14.2f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 16.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.6f, 1.1f, kHold, 1, 0.0f, false, 0.0f },
	{ 13.0f, 1.1f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kMuseum1[] = {
	{ 3.0f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.4f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.8f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 14.2f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 16.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.6f, 1.1f, kHold, 1, 0.0f, false, 0.0f },
	{ 13.0f, 1.1f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kMuseum2[] = {
	{ 3.0f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 5.4f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.8f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 14.2f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 16.6f, 1.0f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.6f, 1.1f, kHold, 1, 0.0f, false, 0.0f },
	{ 13.0f, 1.1f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kAquarium0[] = {
	{ 3.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 13.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 1.9f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.4f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.3f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.2f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 12.0f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 16.2f, 1.2f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kAquarium1[] = {
	{ 3.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 13.65f, 1.7f, kBack, 2, 0.0f, false, 0.0f },
	{ 1.9f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 6.4f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.3f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 11.2f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 12.0f, 1.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 16.2f, 1.2f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kSpa0[] = {
	{ 1.75f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 12.35f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.0f, 1.0f, kHold, 1, 0.0f, false, 0.0f },
	{ 11.4f, 0.9f, kStand, -1, 0.0f, false, 0.0f },
	{ 5.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 7.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 9.6f, 0.75f, kFront, 0, 0.0f, false, 0.06f }
};

static const Place kSpa1[] = {
	{ 1.75f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 12.35f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.0f, 1.0f, kHold, 1, 0.0f, false, 0.0f },
	{ 11.4f, 0.9f, kStand, -1, 0.0f, false, 0.0f },
	{ 5.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 7.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 9.6f, 0.75f, kFront, 0, 0.0f, false, 0.06f }
};

static const Place kSpa2[] = {
	{ 1.75f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 12.35f, 1.35f, kFront, 0, 0.0f, false, 0.0f },
	{ 3.0f, 1.0f, kHold, 1, 0.0f, false, 0.0f },
	{ 11.4f, 0.9f, kStand, -1, 0.0f, false, 0.0f },
	{ 5.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 7.4f, 0.75f, kFront, 0, 0.0f, false, 0.06f },
	{ 9.6f, 0.75f, kFront, 0, 0.0f, false, 0.06f }
};

static const Place kArchive0[] = {
	{ 8.45f, 1.55f, kBack, 2, 0.0f, true, 0.0f }
};

static const Place kArchive1[] = {
	{ 1.4f, 1.55f, kBack, 2, 0.0f, true, 0.0f }
};

static const Place kWineCellar0[] = {
	{ 8.35f, 1.7f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kWineCellar1[] = {
	{ 4.15f, 1.7f, kHold, 1, 0.0f, true, 0.0f }
};

static const Place kStorage0[] = {
	{ 3.6f, 2.4f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kStorage1[] = {
	{ 6.15f, 2.4f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kStorage2[] = {
	{ 1.05f, 2.4f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kMachineRoom0[] = {
	{ 9.4f, 2.4f, kBack, 2, 0.0f, true, 0.0f },
	{ 6.1f, 2.6f, kWork, -1, 0.0f, true, 0.0f }
};

static const Place kRoofGarden0[] = {
	{ 4.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 5.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.6f, 1.6f, kTalk, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kTalk, -1, 0.0f, false, 0.0f },
	{ 7.6f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kRoofGarden1[] = {
	{ 4.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 5.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.6f, 1.6f, kTalk, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kTalk, -1, 0.0f, false, 0.0f },
	{ 7.6f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kRoofGarden2[] = {
	{ 4.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 5.5f, 2.6f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.6f, 1.6f, kTalk, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kTalk, -1, 0.0f, false, 0.0f },
	{ 7.6f, 1.4f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kCrown0[] = {
	{ 2.5f, 1.6f, kHold, 1, 0.0f, false, 0.0f },
	{ 4.4f, 1.6f, kStand, 1, 0.0f, false, 0.0f },
	{ 9.6f, 1.6f, kStand, -1, 0.0f, false, 0.0f },
	{ 11.5f, 1.6f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kTramStop0[] = {
	{ 5.8f, 3.4f, kFront, 0, 0.0f, false, 0.28f },
	{ 8.6f, 3.0f, kHold, -1, 0.0f, false, 0.28f },
	{ 9.4f, 3.0f, kStand, -1, 0.0f, false, 0.28f }
};

static const Place kTheater0[] = {
	{ 3.6f, 1.8f, kTalk, 1, 0.0f, true, 0.88f },
	{ 4.9f, 1.8f, kTalk, -1, 0.0f, true, 0.88f },
	{ 10.28f, 0.85f, kSit, -1, 0.0f, false, 0.12f },
	{ 10.28f, 1.65f, kSit, -1, 0.0f, false, 0.12f },
	{ 11.73f, 0.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 11.73f, 1.65f, kSit, -1, 0.0f, false, 0.42f },
	{ 13.18f, 0.85f, kSit, -1, 0.0f, false, 0.72f },
	{ 13.18f, 1.65f, kSit, -1, 0.0f, false, 0.72f },
	{ 14.63f, 0.85f, kSit, -1, 0.0f, false, 1.02f },
	{ 14.63f, 1.65f, kSit, -1, 0.0f, false, 1.02f },
	{ 16.08f, 0.85f, kSit, -1, 0.0f, false, 1.32f },
	{ 16.08f, 1.65f, kSit, -1, 0.0f, false, 1.32f },
	{ 17.53f, 0.85f, kSit, -1, 0.0f, false, 1.62f },
	{ 17.53f, 1.65f, kSit, -1, 0.0f, false, 1.62f },
	{ 18.98f, 0.85f, kSit, -1, 0.0f, false, 1.92f },
	{ 18.98f, 1.65f, kSit, -1, 0.0f, false, 1.92f },
	{ 20.43f, 0.85f, kSit, -1, 0.0f, false, 2.22f },
	{ 20.43f, 1.65f, kSit, -1, 0.0f, false, 2.22f },
	{ 16.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 17.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 18.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 19.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 20.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 21.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f }
};

static const Place kTheater1[] = {
	{ 2.2f, 2.2f, kSit, 1, 0.0f, true, 0.9f },
	{ 5.9f, 1.3f, kSit, -1, 0.0f, true, 0.88f },
	{ 6.9f, 1.3f, kSit, -1, 0.0f, true, 0.88f },
	{ 5.9f, 2.6f, kSit, -1, 0.0f, true, 0.88f },
	{ 6.9f, 2.6f, kSit, -1, 0.0f, true, 0.88f },
	{ 10.28f, 0.85f, kSit, -1, 0.0f, false, 0.12f },
	{ 10.28f, 1.65f, kSit, -1, 0.0f, false, 0.12f },
	{ 11.73f, 0.85f, kSit, -1, 0.0f, false, 0.42f },
	{ 11.73f, 1.65f, kSit, -1, 0.0f, false, 0.42f },
	{ 13.18f, 0.85f, kSit, -1, 0.0f, false, 0.72f },
	{ 13.18f, 1.65f, kSit, -1, 0.0f, false, 0.72f },
	{ 14.63f, 0.85f, kSit, -1, 0.0f, false, 1.02f },
	{ 14.63f, 1.65f, kSit, -1, 0.0f, false, 1.02f },
	{ 16.08f, 0.85f, kSit, -1, 0.0f, false, 1.32f },
	{ 16.08f, 1.65f, kSit, -1, 0.0f, false, 1.32f },
	{ 17.53f, 0.85f, kSit, -1, 0.0f, false, 1.62f },
	{ 17.53f, 1.65f, kSit, -1, 0.0f, false, 1.62f },
	{ 18.98f, 0.85f, kSit, -1, 0.0f, false, 1.92f },
	{ 18.98f, 1.65f, kSit, -1, 0.0f, false, 1.92f },
	{ 20.43f, 0.85f, kSit, -1, 0.0f, false, 2.22f },
	{ 20.43f, 1.65f, kSit, -1, 0.0f, false, 2.22f },
	{ 16.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 17.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 18.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 19.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 20.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f },
	{ 21.25f, 2.8f, kSit, -1, 0.46f, false, 3.43f }
};

static const Place kDisco0[] = {
	{ 1.8f, 3.6f, kHold, 0, 1.1f, true, 0.0f },
	{ 12.8f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 4.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 5.6f, 2.2f, kTalk, -1, 0.0f, false, 0.0f },
	{ 6.6f, 1.1f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.7f, 2.3f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.7f, 1.3f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.7f, 2.0f, kTalk, 1, 0.0f, false, 0.0f },
	{ 11.6f, 1.7f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kDisco1[] = {
	{ 1.8f, 3.6f, kHold, 0, 1.1f, true, 0.0f },
	{ 12.8f, 3.3f, kStand, 0, 1.07f, true, 0.0f },
	{ 4.6f, 1.3f, kTalk, 1, 0.0f, false, 0.0f },
	{ 5.6f, 2.2f, kTalk, -1, 0.0f, false, 0.0f },
	{ 6.6f, 1.1f, kTalk, 1, 0.0f, false, 0.0f },
	{ 7.7f, 2.3f, kTalk, -1, 0.0f, false, 0.0f },
	{ 8.7f, 1.3f, kTalk, -1, 0.0f, false, 0.0f },
	{ 9.7f, 2.0f, kTalk, 1, 0.0f, false, 0.0f },
	{ 11.6f, 1.7f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kLibrary0[] = {
	{ 6.1f, 3.4f, kFront, 0, 0.0f, false, 0.08f },
	{ 4.62f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.45f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.9f, 1.85f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.5f, 2.9f, kStand, 0, 1.07f, true, 0.0f },
	{ 8.9f, 3.1f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kLibrary1[] = {
	{ 6.1f, 3.4f, kFront, 0, 0.0f, false, 0.08f },
	{ 4.62f, 2.0f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.45f, 2.0f, kSit, -1, 0.0f, false, 0.0f },
	{ 1.9f, 1.85f, kFront, 0, 0.0f, false, 0.02f },
	{ 11.5f, 2.9f, kStand, 0, 1.07f, true, 0.0f },
	{ 8.9f, 3.1f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kArtGallery0[] = {
	{ 4.6f, 1.75f, kBack, 2, 0.0f, false, 0.0f },
	{ 1.6f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.7f, 2.2f, kStand, 0, 0.0f, false, 0.0f },
	{ 10.4f, 2.0f, kTalk, 1, 0.0f, false, 0.0f },
	{ 11.3f, 2.0f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kArtGallery1[] = {
	{ 4.6f, 1.75f, kBack, 2, 0.0f, false, 0.0f },
	{ 1.6f, 2.2f, kBack, 2, 0.0f, false, 0.0f },
	{ 8.7f, 2.2f, kStand, 0, 0.0f, false, 0.0f },
	{ 10.4f, 2.0f, kTalk, 1, 0.0f, false, 0.0f },
	{ 11.3f, 2.0f, kTalk, -1, 0.0f, false, 0.0f }
};

static const Place kConference0[] = {
	{ 2.7f, 1.9f, kTalk, 1, 0.0f, true, 0.28f },
	{ 4.7f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.68f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.68f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.66f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.64f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.64f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.62f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.6f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.6f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.2f, 2.95f, kFront, 0, 0.74f, false, 0.0f },
	{ 14.3f, 2.95f, kFront, 0, 0.74f, false, 0.0f },
	{ 11.25f, 1.95f, kSit, 1, 0.0f, false, 0.0f },
	{ 16.6f, 1.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 18.7f, 2.3f, kHold, 1, 0.0f, false, 0.0f },
	{ 19.5f, 2.1f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kConference1[] = {
	{ 2.7f, 1.9f, kTalk, 1, 0.0f, true, 0.28f },
	{ 4.7f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.68f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 5.68f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.66f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.64f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.64f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 8.62f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.6f, 0.9f, kSit, -1, 0.0f, false, 0.0f },
	{ 9.6f, 1.8f, kSit, -1, 0.0f, false, 0.0f },
	{ 12.2f, 2.95f, kFront, 0, 0.74f, false, 0.0f },
	{ 14.3f, 2.95f, kFront, 0, 0.74f, false, 0.0f },
	{ 11.25f, 1.95f, kSit, 1, 0.0f, false, 0.0f },
	{ 16.6f, 1.95f, kSit, -1, 0.0f, false, 0.0f },
	{ 18.7f, 2.3f, kHold, 1, 0.0f, false, 0.0f },
	{ 19.5f, 2.1f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kSharedOffice0[] = {
	{ 6.5f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 7.8f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 10.4f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 12.6f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 0.88f, 2.22f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kSharedOffice1[] = {
	{ 6.5f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 7.8f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 10.4f, 3.05f, kFront, 0, 0.74f, false, 0.0f },
	{ 12.6f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 0.88f, 2.22f, kSit, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.6f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kPanoramaBar0[] = {
	{ 5.2f, 1.58f, kSit, 1, 0.0f, false, 0.32f },
	{ 7.0f, 1.58f, kSit, 1, 0.0f, false, 0.32f },
	{ 8.8f, 1.58f, kSit, -1, 0.0f, false, 0.32f },
	{ 0.78f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 2.22f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.68f, 2.15f, kSit, 1, 0.0f, false, 0.0f },
	{ 13.12f, 2.15f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.0f, 3.1f, kStand, 0, 1.07f, true, 0.0f },
	{ 10.6f, 1.5f, kHold, -1, 0.0f, false, 0.0f }
};

static const Place kObservatory0[] = {
	{ 7.25f, 1.8f, kStand, -1, 0.0f, false, 0.0f },
	{ 2.6f, 2.0f, kBack, 2, 0.0f, true, 0.0f },
	{ 3.6f, 1.4f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kLobbyArt3[] = {
	{ 3.2f, 1.05f, kFront, 0, 0.0f, false, 0.02f }
};

static const Place kHomeSmallFine0[] = {
	{ 3.2f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.9f, 2.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.5f, 1.5f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeSmallFine1[] = {
	{ 3.2f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.9f, 2.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 2.5f, 1.5f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMediumFine0[] = {
	{ 1.5f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.75f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.45f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.6f, 2.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.0f, 1.2f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeMediumFine1[] = {
	{ 1.5f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.75f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.45f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 7.6f, 2.6f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.0f, 1.2f, kStand, 1, 0.0f, false, 0.0f }
};

static const Place kHomeLargeFine0[] = {
	{ 1.6f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.5f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 2.7f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.45f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.15f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.2f, 2.6f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kHomeLargeFine1[] = {
	{ 1.6f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 2.5f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 3.6f, 2.7f, kSit, 1, 0.0f, false, 0.0f },
	{ 7.45f, 1.85f, kSit, 1, 0.0f, false, 0.0f },
	{ 9.15f, 1.85f, kSit, -1, 0.0f, false, 0.0f },
	{ 11.2f, 2.6f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kOfficeFine0[] = {
	{ 0.68f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.22f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.3f, 1.8f, kStand, -1, 0.0f, false, 0.0f },
	{ 3.0f, 1.2f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kOfficeFine1[] = {
	{ 0.68f, 2.32f, kSit, 1, 0.0f, false, 0.0f },
	{ 5.22f, 2.32f, kSit, -1, 0.0f, false, 0.0f },
	{ 6.3f, 1.8f, kStand, -1, 0.0f, false, 0.0f },
	{ 3.0f, 1.2f, kHold, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSingleFine0[] = {
	{ 2.4f, 1.6f, kStand, 0, 0.0f, false, 0.0f }
};

static const Place kHotelSingleFine1[] = {
	{ 2.4f, 1.6f, kStand, 0, 0.0f, false, 0.0f }
};

static const Place kHotelDoubleFine0[] = {
	{ 4.0f, 1.5f, kStand, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kHotelDoubleFine1[] = {
	{ 4.0f, 1.5f, kStand, 1, 0.0f, false, 0.0f },
	{ 3.6f, 1.5f, kTalk, 1, 0.0f, false, 0.0f }
};

static const Place kHotelSuiteFine0[] = {
	{ 8.0f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.6f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kHotelSuiteFine1[] = {
	{ 8.0f, 2.9f, kFront, 0, 0.0f, false, 0.02f },
	{ 6.6f, 1.4f, kStand, -1, 0.0f, false, 0.0f }
};

static const Place kOldStation1[] = {
	{ 4.0f, 2.9f, kHold, 2, 0.0f, false, 1.0f },
	{ 8.0f, 2.9f, kHold, 2, 0.0f, false, 1.0f },
	{ 11.0f, 2.9f, kHold, 2, 0.0f, false, 1.0f },
	{ 17.4f, 2.9f, kBack, 2, 0.0f, false, 1.0f },
	{ 19.6f, 2.9f, kBack, 2, 0.0f, false, 1.0f },
	{ 22.0f, 2.9f, kBack, 2, 0.0f, false, 1.0f }
};

static const Place kVault1[] = {
	{ 1.6f, 0.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 3.0f, 0.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 7.4f, 0.9f, kBack, 2, 0.0f, false, 0.0f },
	{ 9.9f, 0.9f, kBack, 2, 0.0f, false, 0.0f }
};

static const Place kBath1[] = {
	{ 1.8f, 1.0f, kStand, 1, 0.0f, false, 0.62f },
	{ 15.4f, 1.0f, kStand, 1, 0.0f, false, 0.62f },
	{ 16.6f, 1.0f, kStand, 1, 0.0f, false, 0.62f },
	{ 6.0f, 1.6f, kFront, 0, 0.0f, false, 0.0f },
	{ 8.4f, 1.6f, kFront, 0, 0.0f, false, 0.0f },
	{ 11.0f, 1.6f, kFront, 0, 0.0f, false, 0.0f }
};

static const Place kCave1[] = {
	{ 1.4f, 1.0f, kBack, 2, 0.0f, false, 0.17f },
	{ 3.4f, 1.0f, kBack, 2, 0.0f, false, 0.17f },
	{ 14.2f, 1.0f, kBack, 2, 0.0f, false, 0.17f },
	{ 16.2f, 1.0f, kBack, 2, 0.0f, false, 0.17f }
};


static const struct {
	const char*		picture;
	int				look;
	const Place*	places;
	int				count;
} kPlaceLists[] = {
	{ "lobby", 0, kLobby0, 1 },
	{ "lobby", 1, kLobby1, 2 },
	{ "lobby", 2, kLobby2, 1 },
	{ "lobby", 3, kLobby3, 1 },
	{ "home-small", 0, kHomeSmall0, 4 },
	{ "home-small", 1, kHomeSmall1, 4 },
	{ "home-small", 2, kHomeSmall2, 4 },
	{ "home-small", 3, kHomeSmall3, 4 },
	{ "home-small", 4, kHomeSmall4, 4 },
	{ "home-small", 5, kHomeSmall5, 4 },
	{ "home-small", 6, kHomeSmall6, 2 },
	{ "home-small", 7, kHomeSmall7, 3 },
	{ "home-small", 8, kHomeSmall8, 4 },
	{ "home-small", 9, kHomeSmall9, 2 },
	{ "home-medium", 0, kHomeMedium0, 5 },
	{ "home-medium", 1, kHomeMedium1, 5 },
	{ "home-medium", 2, kHomeMedium2, 5 },
	{ "home-medium", 3, kHomeMedium3, 5 },
	{ "home-medium", 4, kHomeMedium4, 5 },
	{ "home-medium", 5, kHomeMedium5, 5 },
	{ "home-medium", 6, kHomeMedium6, 2 },
	{ "home-medium", 7, kHomeMedium7, 4 },
	{ "home-medium", 8, kHomeMedium8, 3 },
	{ "home-medium", 9, kHomeMedium9, 3 },
	{ "home-large", 0, kHomeLarge0, 6 },
	{ "home-large", 1, kHomeLarge1, 6 },
	{ "home-large", 2, kHomeLarge2, 6 },
	{ "home-large", 3, kHomeLarge3, 6 },
	{ "home-large", 4, kHomeLarge4, 6 },
	{ "home-large", 5, kHomeLarge5, 6 },
	{ "home-large", 6, kHomeLarge6, 4 },
	{ "home-large", 7, kHomeLarge7, 5 },
	{ "home-large", 8, kHomeLarge8, 5 },
	{ "home-large", 9, kHomeLarge9, 5 },
	{ "office", 0, kOffice0, 4 },
	{ "office", 1, kOffice1, 4 },
	{ "office", 2, kOffice2, 4 },
	{ "office", 3, kOffice3, 4 },
	{ "office", 4, kOffice4, 4 },
	{ "office", 5, kOffice5, 4 },
	{ "office", 6, kOffice6, 4 },
	{ "office", 7, kOffice7, 4 },
	{ "office", 8, kOffice8, 4 },
	{ "office", 9, kOffice9, 4 },
	{ "office", 10, kOffice10, 3 },
	{ "office", 11, kOffice11, 6 },
	{ "office", 12, kOffice12, 5 },
	{ "office", 13, kOffice13, 7 },
	{ "office", 14, kOffice14, 4 },
	{ "office", 15, kOffice15, 4 },
	{ "office", 16, kOffice16, 4 },
	{ "office", 17, kOffice17, 3 },
	{ "hotel-single", 0, kHotelSingle0, 2 },
	{ "hotel-single", 1, kHotelSingle1, 2 },
	{ "hotel-single", 2, kHotelSingle2, 2 },
	{ "hotel-single", 3, kHotelSingle3, 2 },
	{ "hotel-single", 4, kHotelSingle4, 2 },
	{ "hotel-single", 5, kHotelSingle5, 2 },
	{ "hotel-single", 6, kHotelSingle6, 1 },
	{ "hotel-single", 7, kHotelSingle7, 2 },
	{ "hotel-single", 8, kHotelSingle8, 2 },
	{ "hotel-double", 0, kHotelDouble0, 3 },
	{ "hotel-double", 1, kHotelDouble1, 3 },
	{ "hotel-double", 2, kHotelDouble2, 3 },
	{ "hotel-double", 3, kHotelDouble3, 3 },
	{ "hotel-double", 4, kHotelDouble4, 3 },
	{ "hotel-double", 5, kHotelDouble5, 3 },
	{ "hotel-double", 6, kHotelDouble6, 2 },
	{ "hotel-double", 7, kHotelDouble7, 2 },
	{ "hotel-double", 8, kHotelDouble8, 3 },
	{ "hotel-suite", 0, kHotelSuite0, 4 },
	{ "hotel-suite", 1, kHotelSuite1, 4 },
	{ "hotel-suite", 2, kHotelSuite2, 4 },
	{ "hotel-suite", 3, kHotelSuite3, 4 },
	{ "hotel-suite", 4, kHotelSuite4, 3 },
	{ "hotel-suite", 5, kHotelSuite5, 4 },
	{ "hotel-suite", 6, kHotelSuite6, 3 },
	{ "fast-food", 0, kFastFood0, 12 },
	{ "fast-food", 1, kFastFood1, 12 },
	{ "fast-food", 2, kFastFood2, 12 },
	{ "fast-food", 3, kFastFood3, 12 },
	{ "fast-food", 4, kFastFood4, 12 },
	{ "fast-food", 5, kFastFood5, 12 },
	{ "fast-food", 6, kFastFood6, 12 },
	{ "fast-food", 7, kFastFood7, 12 },
	{ "fast-food", 8, kFastFood8, 8 },
	{ "fast-food", 9, kFastFood9, 10 },
	{ "fast-food", 10, kFastFood10, 8 },
	{ "fast-food", 11, kFastFood11, 10 },
	{ "fast-food", 12, kFastFood12, 9 },
	{ "fast-food", 13, kFastFood13, 10 },
	{ "coffee-bar", 0, kCoffeeBar0, 7 },
	{ "coffee-bar", 1, kCoffeeBar1, 7 },
	{ "coffee-bar", 2, kCoffeeBar2, 7 },
	{ "coffee-bar", 3, kCoffeeBar3, 7 },
	{ "coffee-bar", 4, kCoffeeBar4, 7 },
	{ "coffee-bar", 5, kCoffeeBar5, 7 },
	{ "coffee-bar", 6, kCoffeeBar6, 6 },
	{ "coffee-bar", 7, kCoffeeBar7, 5 },
	{ "coffee-bar", 8, kCoffeeBar8, 5 },
	{ "coffee-bar", 9, kCoffeeBar9, 4 },
	{ "restaurant", 0, kRestaurant0, 10 },
	{ "restaurant", 1, kRestaurant1, 10 },
	{ "restaurant", 2, kRestaurant2, 10 },
	{ "restaurant", 3, kRestaurant3, 10 },
	{ "restaurant", 4, kRestaurant4, 10 },
	{ "restaurant", 5, kRestaurant5, 10 },
	{ "restaurant", 6, kRestaurant6, 10 },
	{ "restaurant", 7, kRestaurant7, 10 },
	{ "restaurant", 8, kRestaurant8, 10 },
	{ "restaurant", 9, kRestaurant9, 11 },
	{ "restaurant", 10, kRestaurant10, 9 },
	{ "restaurant", 11, kRestaurant11, 8 },
	{ "restaurant", 12, kRestaurant12, 10 },
	{ "pub", 0, kPub0, 11 },
	{ "pub", 1, kPub1, 11 },
	{ "pub", 2, kPub2, 11 },
	{ "pub", 3, kPub3, 11 },
	{ "pub", 4, kPub4, 12 },
	{ "pub", 5, kPub5, 11 },
	{ "pub", 6, kPub6, 10 },
	{ "pub", 7, kPub7, 8 },
	{ "pub", 8, kPub8, 9 },
	{ "pub", 9, kPub9, 8 },
	{ "shop", 0, kShop0, 3 },
	{ "shop", 1, kShop1, 3 },
	{ "shop", 2, kShop2, 3 },
	{ "shop", 3, kShop3, 3 },
	{ "shop", 4, kShop4, 3 },
	{ "shop", 5, kShop5, 3 },
	{ "shop", 6, kShop6, 3 },
	{ "shop", 7, kShop7, 5 },
	{ "shop", 8, kShop8, 3 },
	{ "shop", 9, kShop9, 3 },
	{ "shop", 10, kShop10, 3 },
	{ "shop", 11, kShop11, 2 },
	{ "shop", 12, kShop12, 2 },
	{ "shop", 13, kShop13, 3 },
	{ "shop", 14, kShop14, 2 },
	{ "shop", 15, kShop15, 3 },
	{ "shop", 16, kShop16, 3 },
	{ "shop", 17, kShop17, 2 },
	{ "shop", 18, kShop18, 3 },
	{ "shop", 19, kShop19, 3 },
	{ "cinema", 0, kCinema0, 12 },
	{ "cinema", 1, kCinema1, 12 },
	{ "cinema", 2, kCinema2, 12 },
	{ "party-hall", 0, kPartyHall0, 12 },
	{ "party-hall", 1, kPartyHall1, 12 },
	{ "party-hall", 2, kPartyHall2, 12 },
	{ "housekeeping", 0, kHousekeeping0, 3 },
	{ "security", 0, kSecurity0, 3 },
	{ "medical", 0, kMedical0, 5 },
	{ "recycling", 0, kRecycling0, 2 },
	{ "metro", 0, kMetro0, 15 },
	{ "station-hall", 0, kStationHall0, 5 },
	{ "station-hall", 1, kStationHall1, 5 },
	{ "passage", 0, kPassage0, 2 },
	{ "passage", 1, kPassage1, 2 },
	{ "passage", 2, kPassage2, 2 },
	{ "museum", 0, kMuseum0, 8 },
	{ "museum", 1, kMuseum1, 8 },
	{ "museum", 2, kMuseum2, 8 },
	{ "aquarium", 0, kAquarium0, 9 },
	{ "aquarium", 1, kAquarium1, 9 },
	{ "spa", 0, kSpa0, 7 },
	{ "spa", 1, kSpa1, 7 },
	{ "spa", 2, kSpa2, 7 },
	{ "archive", 0, kArchive0, 1 },
	{ "archive", 1, kArchive1, 1 },
	{ "wine-cellar", 0, kWineCellar0, 1 },
	{ "wine-cellar", 1, kWineCellar1, 1 },
	{ "storage", 0, kStorage0, 1 },
	{ "storage", 1, kStorage1, 1 },
	{ "storage", 2, kStorage2, 1 },
	{ "machine-room", 0, kMachineRoom0, 2 },
	{ "roof-garden", 0, kRoofGarden0, 5 },
	{ "roof-garden", 1, kRoofGarden1, 5 },
	{ "roof-garden", 2, kRoofGarden2, 5 },
	{ "crown", 0, kCrown0, 4 },
	{ "tram-stop", 0, kTramStop0, 3 },
	{ "theater", 0, kTheater0, 24 },
	{ "theater", 1, kTheater1, 27 },
	{ "disco", 0, kDisco0, 9 },
	{ "disco", 1, kDisco1, 9 },
	{ "library", 0, kLibrary0, 6 },
	{ "library", 1, kLibrary1, 6 },
	{ "art-gallery", 0, kArtGallery0, 5 },
	{ "art-gallery", 1, kArtGallery1, 5 },
	{ "conference", 0, kConference0, 16 },
	{ "conference", 1, kConference1, 16 },
	{ "shared-office", 0, kSharedOffice0, 6 },
	{ "shared-office", 1, kSharedOffice1, 6 },
	{ "panorama-bar", 0, kPanoramaBar0, 9 },
	{ "observatory", 0, kObservatory0, 3 },
	{ "lobby-art", 3, kLobbyArt3, 1 },
	{ "home-small-fine", 0, kHomeSmallFine0, 3 },
	{ "home-small-fine", 1, kHomeSmallFine1, 3 },
	{ "home-medium-fine", 0, kHomeMediumFine0, 5 },
	{ "home-medium-fine", 1, kHomeMediumFine1, 5 },
	{ "home-large-fine", 0, kHomeLargeFine0, 6 },
	{ "home-large-fine", 1, kHomeLargeFine1, 6 },
	{ "office-fine", 0, kOfficeFine0, 4 },
	{ "office-fine", 1, kOfficeFine1, 4 },
	{ "hotel-single-fine", 0, kHotelSingleFine0, 1 },
	{ "hotel-single-fine", 1, kHotelSingleFine1, 1 },
	{ "hotel-double-fine", 0, kHotelDoubleFine0, 2 },
	{ "hotel-double-fine", 1, kHotelDoubleFine1, 2 },
	{ "hotel-suite-fine", 0, kHotelSuiteFine0, 2 },
	{ "hotel-suite-fine", 1, kHotelSuiteFine1, 2 },
	{ "old-station", 1, kOldStation1, 6 },
	{ "vault", 1, kVault1, 4 },
	{ "bath", 1, kBath1, 6 },
	{ "cave", 1, kCave1, 4 }
};


#endif	// PLACES_H
