/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of BeBattle and its computer player, after BeBattle 2.1 by
 * Jonathan Villemure. No Haiku headers, so games/tests can check them.
 */
#ifndef BATTLE_GAME_H
#define BATTLE_GAME_H


#include <stdint.h>

#include <vector>


class BattleGame {
public:
	enum {
		kSide = 14,
		kFullHealth = 10,
		kMaxGroups = 3,
		kPoisonDamage = 2,
			// after every turn of the poisoned unit
		kNobody = -1
	};

	// A group has one of each.
	enum Kind {
		kRobot = 0,
		kBull,
		kWizard,
		kGenie,
		kGremlin,
		kKindCount
	};

	enum Player {
		kRed = 0,
			// the computer, when it plays
		kBlue,
		kNoPlayer
	};

	enum {
		kMove = 0,
		kActionCount = 6,
		kWait = kActionCount - 1
	};

	// What an action does beside its damage or its healing
	enum Effect {
		kNoEffect = 0,
		kStun,
			// one time in two
		kSlow,
		kShock,
		kPoison,
		kConvert,
		kPurify,
		kDrain,
		kExplode,
		kSpeed
	};

	enum Target {
		kEmptySquare = 0,
		kEnemy,
		kFriend,
		kFriendOrSelf,
		kAnyone,
		kSelf,
		kNoTarget
	};

	struct Action {
		Target			target;
		int				range;
		int				rest;
		int				least;
		int				most;
			// damage, or healing for a friend and the unit itself
		Effect			effect;
		bool			near;
			// The unit goes to its target, and back.
	};

	struct Unit {
		int8_t			kind;
		int8_t			player;
		int8_t			x;
		int8_t			y;
		int8_t			health;
		int8_t			fast;
		int8_t			slow;
		int8_t			stunned;
		int8_t			poisoned;
		int8_t			reserved;
		int16_t			rest;
	};

	// What happened in a turn, for the field to show.
	struct Turn {
		int				unit;
		int				action;
		int				target;
			// kNobody for an empty square and for waiting
		int				fromX;
		int				fromY;
		int				toX;
		int				toY;
			// the square that was chosen
		int				change;
			// of the target's health: what the number says
		int				ownChange;
			// of the unit's own health, by draining and by its own dynamite
		int				poison;
			// the health it lost by poison afterwards
		bool			worked;
			// the stun or the change of sides
	};

								BattleGame();

	static	const Action&		ActionFor(int kind, int action);
	static	int					Distance(int ax, int ay, int bx, int by);

			void				Start(int groups, uint32_t seed);
			// False, and nothing changes, when it is not a possible game.
			bool				Restore(const Unit* units, int count,
									uint32_t random);

			int					CountUnits() const
									{ return (int)fUnits.size(); }
			const Unit&			UnitAt(int index) const
									{ return fUnits[index]; }
			// Dead units stay in the list.
			bool				IsAlive(int index) const
									{ return fUnits[index].health > 0; }
			int					FindUnit(int x, int y) const;
			int					CountAlive(int player) const;
			int					Active() const { return fActive; }
			// The unit that moves now first, then who follow
			std::vector<int>	Order() const;
			bool				IsOver() const;
			// kNoPlayer when dynamite took the last of both.
			int					Winner() const;

			bool				CanDo(int action, int x, int y) const;
			bool				Do(int action, int x, int y, Turn& turn);
			// Chooses for the unit that moves now.
			void				Choose(int& action, int& x, int& y);

			uint32_t			Random() const { return fRandom; }

private:
	struct Option {
		int				action;
		int				target;
		int				x;
		int				y;
		int				rating;
	};

			int					_Roll(int least, int most);
			void				_ChangeHealth(int index, int change);
			void				_Next();
			int					_Rate(int action, const Unit& other) const;
			bool				_GoNear(int x, int y, int& toX,
									int& toY) const;

			std::vector<Unit>	fUnits;
			std::vector<int>	fOrder;
				// the living units; who rested longest is first
			int					fActive;
			uint32_t			fRandom;
};


#endif	// BATTLE_GAME_H
