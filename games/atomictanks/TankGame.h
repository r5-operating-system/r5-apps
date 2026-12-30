/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of Atomic Tanks: the ground, the shots, the tanks, the shop and
 * the computer that plays. No Haiku headers, so that the tests run on any
 * computer. Places are in units of a field of kWide by kHigh; y goes down.
 */
#ifndef TANK_GAME_H
#define TANK_GAME_H


#include <stdint.h>

#include <string>
#include <vector>


class TankGame {
public:
	enum {
		kWide = 960,
		kHigh = 470,
		kMostTanks = 4,
		kFullHealth = 100,
		kMostPower = 1000,
		kLeastRounds = 2,
		kMostRounds = 10,
		kNobody = -1
	};

	enum Player {
		kAbsent = 0,
		kPerson,
		kEasy,
		kNormal,
		kHard,
		kPlayerCount
	};

	enum Gravity {
		kLow = 0,
		kUsual,
		kHighGravity,
		kGravityCount
	};

	enum Order {
		kRandomOrder = 0,
		kLeaderFirst,
		kLastFirst,
		kOrderCount
	};

	struct Setup {
		int				players[kMostTanks];
		int				rounds;
		int				money;
		int				gravity;
		int				order;
	};

	// How a weapon does its work
	enum Kind {
		kMissile = 0,
		kSpread,
			// more of them at once
		kRoller,
			// rolls on, down the hill
		kCluster,
			// falls apart in the air
		kFunky
			// throws new ones around where it hits
	};

	enum {
		kWeaponCount = 19,
		kShieldCount = 4,
		kParachute = kWeaponCount + kShieldCount,
		kItemCount
			// what the shop has: the weapons, the shields, the parachute
	};

	struct Weapon {
		int				kind;
		int				count;
			// of missiles or parts
		int				radius;
		int				damage;
	};

	struct Shield {
		int				strength;
		bool			throwsBack;
	};

	struct Price {
		int				money;
		int				amount;
	};

	enum Phase {
		kAiming = 0,
		kFiring,
			// until everything lies still
		kRoundOver,
		kBuying,
		kGameOver
	};

	// What Advance() saw happen
	enum {
		kFired = 1 << 0,
		kSmallBlast = 1 << 1,
		kLargeBlast = 1 << 2,
		kThrownBack = 1 << 3,
		kLanded = 1 << 4,
		kBlownUp = 1 << 5,
		kFellApart = 1 << 6,
		kTurnOver = 1 << 7
			// somebody else has the turn, or the round is over
	};

	struct Tank {
		int				player;
		float			x;
		float			y;
			// where its tracks stand
		int				health;
		int				angle;
			// degrees: 0 is right, 90 up, 180 left
		int				power;
		int				weapon;
		int				shield;
			// the one that is up, or kNobody
		int				strength;
			// that is left of it
		int				money;
		int				score;
		int				stock[kItemCount];
			// the small missile is always there
		float			fallsFrom;
			// the height where a fall began, or -1
		float			speed;
			// of the fall
		bool			hangs;
			// on its parachute
	};

	struct Shot {
		float			x;
		float			y;
		float			vx;
		float			vy;
		float			age;
			// seconds
		int				kind;
		int				count;
		int				radius;
		int				damage;
		int				owner;
		int				color;
			// of a part of a funky bomb, or kNobody
		bool			rolls;
		float			way;
			// of a roller: -1 or 1
	};

	// For the drawing: TakeBlasts() gives them once.
	struct Blast {
		float			x;
		float			y;
		int				radius;
		int				color;
	};

								TankGame();

	static	const Weapon&		WeaponAt(int index);
	static	const Shield&		ShieldAt(int index);
	static	const Price&		PriceOf(int item);
	static	bool				IsGoodSetup(const Setup& setup);
	static	Setup				FirstSetup();

			// Starts with the first round.
			bool				Start(const Setup& setup, uint32_t random);
			const Setup&		GetSetup() const { return fSetup; }

			Phase				GetPhase() const { return fPhase; }
			int					Round() const { return fRound; }
			int					Turn() const { return fTurn; }
			const Tank&			TankAt(int index) const
									{ return fTanks[index]; }
			bool				IsAlive(int index) const;
			// The top of the ground at this column
			float				GroundAt(float x) const;
			const std::vector<Shot>& Shots() const { return fShots; }
			void				TakeBlasts(std::vector<Blast>& blasts);
			// Of the last round, or kNobody
			int					RoundWinner() const { return fRoundWinner; }
			// Who has the most points, or kNobody when two have as many.
			int					Leader() const;

			// Of who has the turn
			void				Aim(int angle, int power);
			// Whether it has any of them.
			bool				Has(int tank, int item) const;
			bool				ChooseWeapon(int weapon);
			// The next one that it has, or the one before it
			void				StepWeapon(int step);
			// Puts up a shield: it costs no turn.
			bool				RaiseShield(int shield);
			// The best one it has, or kNobody
			int					BestShield(int tank) const;
			bool				Fire();
			// Moves on by this many seconds.
			uint32_t			Advance(float seconds);

			// After a round: to the shop, or to the end of the game.
			void				GoOn();
			// Who buys, always a person: the computers are done at once.
			int					Buyer() const { return fTurn; }
			bool				CanBuy(int item) const;
			bool				Buy(int item);
			// Only what was bought just now
			bool				CanGiveBack(int item) const;
			bool				GiveBack(int item);
			// The next one buys, or the next round begins.
			void				Ready();

			// The choice of the computer that has the turn
			struct Plan {
				int				angle;
				int				power;
				int				weapon;
				int				shield;
					// to put up first, or kNobody
			};
			Plan				MakePlan();

			// All of it as text, only between two shots
			std::string			Save() const;
			bool				Restore(const std::string& text);

private:
			int					_Random(int below);
			float				_Pull() const;
			void				_MakeGround();
			void				_StartRound();
			void				_NextTurn();
			void				_BuyForComputer(int index);
			void				_StartBuying(int from);

			uint32_t			_Step();
			uint32_t			_MoveShot(size_t index,
									std::vector<Shot>& more, bool& gone);
			int					_TankHitBy(const Shot& shot) const;
			uint32_t			_Explode(float x, float y, int radius,
									int damage, int owner, int color);
			void				_Hurt(int index, int damage, int owner);
			uint32_t			_MoveTanks(bool& moves);

			// Where a missile comes down, without anything moving
			void				_Try(int tank, int angle, int power,
									float& x, float& y) const;

			Setup				fSetup;
			Phase				fPhase;
			int					fRound;
				// from 1
			int					fTurn;
			int					fTurns;
				// in this round
			int					fRoundWinner;
			Tank				fTanks[kMostTanks];
			int					fOrder[kMostTanks];
			float				fGround[kWide];
			std::vector<Shot>	fShots;
			std::vector<Blast>	fBlasts;
			std::vector<int>	fDoomed;
				// have no health left and still have to blow up
			float				fLeft;
				// seconds that were less than a step
			float				fQuiet;
				// seconds that nothing has moved
			int					fBought[kItemCount];
			int					fTries[kMostTanks];
				// shots of a computer in this round: it learns
			uint32_t			fRandom;
};


#endif	// TANK_GAME_H
