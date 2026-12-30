/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of Abombniball: a ball on a floor that falls apart defuses the
 * bombs, one after the other. Written from what the README of Martin
 * Donlon's Abombniball tells about playing it, not from its code. No Haiku
 * headers.
 */
#ifndef ABOMB_GAME_H
#define ABOMB_GAME_H


struct AbombLevel;


class AbombGame {
public:
	enum {
		kSide = 10,
		kMaxBombs = 12,
		kNoBomb = -1,
		kPointsForSecond = 10,
		kPointsForJump = 100
	};

	enum Direction {
		kLeft = 0,
		kRight,
		kUp,
		kDown,
		kNoDirection
	};

	enum Tile {
		kHole = 0,
		kSolid,
			// the only plain one that stays
		kBlue,
		kGreen,
		kRed,
			// gone when the ball leaves
		kTwice,
			// is kOnce when the ball leaves
		kOnce,
		kPush,
			// and the direction: moves the ball one square on
		kFling = kPush + 4,
			// and the direction: makes the ball jump
		kTileCount = kFling + 4
	};

	// Bits
	enum Event {
		kStepped = 1 << 0,
		kJumped = 1 << 1,
		kDefused = 1 << 2,
		kNoJumps = 1 << 3,
			// asked for one, and there is none left
		// The end
		kDone = 1 << 4,
		kFell = 1 << 5,
		kWrongBomb = 1 << 6,
		kTooLate = 1 << 7
	};

	struct Bomb {
		int				x;
		int				y;
		int				seconds;
	};

								AbombGame();

			void				Start(const AbombLevel& level);
			// Goes to the next square, or over it with `jump`. While the
			// ball is on its way this is kept until it lands.
			void				Go(Direction direction, bool jump);
			// Time goes by; what happened, in bits of Event.
			unsigned			Advance(float seconds);

			bool				IsOver() const { return fEnd != 0; }
			unsigned			End() const { return fEnd; }
			int					TileAt(int x, int y) const;
			int					Jumps() const { return fJumps; }
			int					CountBombs() const { return fBombCount; }
			const Bomb&			BombAt(int index) const
									{ return fBombs[index]; }
			// The bomb that counts down; those before it are defused.
			int					Active() const { return fActive; }
			float				TimeLeft() const { return fLeft; }
			// For the seconds that were left, and at the end for the jumps
			int					Points() const { return fPoints; }

			bool				IsMoving() const { return fMoving; }
			bool				IsJumping() const { return fJumping; }
			Direction			Heading() const { return fHeading; }
			// The square that the ball is on, or came from and goes to
			int					X() const { return fX; }
			int					Y() const { return fY; }
			int					FromX() const { return fFromX; }
			int					FromY() const { return fFromY; }
			// 0 to 1 while it is on its way
			float				Way() const;

	static	float				MoveTime(bool jump)
									{ return jump ? 0.36f : 0.2f; }
	static	int					DX(int direction);
	static	int					DY(int direction);

private:
			unsigned			_Begin(Direction direction, bool jump,
									bool free);
			unsigned			_Land();
			int					_BombOn(int x, int y) const;

			unsigned char		fTiles[kSide * kSide];
			Bomb				fBombs[kMaxBombs];
			int					fBombCount;
			int					fActive;
			float				fLeft;
			int					fPoints;
			int					fJumps;
			int					fX;
			int					fY;
			int					fFromX;
			int					fFromY;
			bool				fMoving;
			bool				fJumping;
			float				fInto;
				// seconds since it left
			Direction			fHeading;
			Direction			fNext;
			bool				fNextJump;
			unsigned			fEnd;
				// 0, or the event that ended it
};


#endif	// ABOMB_GAME_H
