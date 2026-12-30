/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures of BeBattle: five fighters and the signs of what they do.
 * They are drawn by the program, from one description, in two ways: smooth
 * for the new look, and in large pixels for the look of 1999. R5's own
 * drawing; nothing is taken from the pictures of the first BeBattle. No
 * Haiku headers.
 */
#ifndef BATTLE_PICTURES_H
#define BATTLE_PICTURES_H


#include <stdint.h>

#include <vector>


namespace BattlePictures {


enum Frame {
	kIdle = 0,
	kWalkOne,
	kWalkTwo,
	kReady,
	kStrike,
	kHit,
	kDown,
	kFrameCount
};

enum Sign {
	kSignMove = 0,
	kSignPunch,
	kSignHead,
	kSignArm,
	kSignRepair,
	kSignFury,
	kSignShotgun,
	kSignSlow,
	kSignZap,
	kSignFire,
	kSignPoison,
	kSignSwap,
	kSignStar,
	kSignHeart,
	kSignPurify,
	kSignDrain,
	kSignBat,
	kSignBazooka,
	kSignDynamite,
	kSignSpeed,
	kSignWait,
	kSignCount
};

// The sign of an action of BattleGame.
Sign					sign_for(int kind, int action);

// `side` by `side` pixels, as 0xAARRGGBB, not premultiplied, from the left
// top on.
typedef std::vector<uint32_t> Pixels;

// A fighter in pixels of 1999: 32 by 32 squares. It looks to the right, or
// to the left when `flipped`.
Pixels					draw_figure(int kind, Frame frame, int player,
							bool flipped, int side);
// The same fighter as a round piece in the color of its player.
Pixels					draw_piece(int kind, int player, int side);
// A sign in thin lines of one color.
Pixels					draw_sign(Sign sign, uint32_t color, int side);
// The sign in its own color with a dark edge, for what flies over the
// board; in large pixels when `old`.
Pixels					draw_flying_sign(Sign sign, bool old, int side);
// A button of 1999.
Pixels					draw_button(Sign sign, bool pressed, int side);


}	// namespace BattlePictures


#endif	// BATTLE_PICTURES_H
