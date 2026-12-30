/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of 4 Wins, and the computer's player. No Haiku headers.
 */
#ifndef FOUR_GAME_H
#define FOUR_GAME_H


#include <stdint.h>

#include <string>


class FourGame {
public:
	enum {
		kWide = 7,
		kHigh = 6,
		kPlaces = kWide * kHigh
	};
	enum {
		kNobody = -1,
		kYellow = 0,
		kBlue = 1
	};
	enum Level {
		kEasy = 0,
		kNormal,
		kHard,
		kLevelCount
	};

								FourGame();

			void				Start(int first);
			// `moves` has a digit for each disc, its column from 0. False,
			// and an empty board, when this cannot be a game.
			bool				Restore(int first, const std::string& moves);
			const std::string&	Moves() const { return fMoves; }
			int					First() const { return fFirst; }

			bool				CanPlay(int column) const;
			bool				Play(int column);
			bool				TakeBack();

			// Row 0 is the lowest one.
			int					At(int column, int row) const;
			int					Height(int column) const
									{ return fHeights[column]; }
			int					Count() const { return fMoves.size(); }
			// Whose turn it is, or would be
			int					Turn() const
									{ return (fFirst + Count()) % 2; }
			int					Winner() const { return fWinner; }
			bool				IsOver() const
									{ return fWinner != kNobody
										|| Count() == kPlaces; }
			// Part of the winner's four, or of more than four
			bool				IsWinning(int column, int row) const;
			// The discs of a player
			int					CountOf(int player) const;

			// The column that the computer takes for who has the turn, or
			// -1 when the game is over.
			int					Choose(Level level, uint32_t& random) const;

private:
			void				_FindWinner();

			int					fFirst;
			std::string			fMoves;
			int					fHeights[kWide];
			uint64_t			fDiscs[2];
			uint64_t			fFour;
			int					fWinner;
};


#endif	// FOUR_GAME_H
