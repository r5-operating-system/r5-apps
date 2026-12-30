/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of 4 Wins, and the computer's player: it looks ahead with an
 * alpha-beta search over boards of bits.
 */


#include "FourGame.h"

#include <algorithm>
#include <vector>


namespace {


typedef FourGame F;

// A board is 64 bits: seven for each column, from the bottom up. The seventh
// one stays empty, so that no row runs on into the next column.
const int kColumnBits = F::kHigh + 1;
const int kWays[] = { 1, kColumnBits, kColumnBits - 1, kColumnBits + 1 };
	// up, to the side, and both slopes

const int kWinScore = 10000;
	// less 100 for each disc, so that a quick win is the better one
const int kSureScore = kWinScore - (F::kPlaces + 1) * 100;
const int kEndless = 1000000;

const int kNodeLimit = 600000;
	// about a tenth of a second
const int kTableBits = 16;


uint64_t
bit_at(int column, int row)
{
	return (uint64_t)1 << (column * kColumnBits + row);
}


// One bit in each column, in `row`
uint64_t
row_bits(int row)
{
	uint64_t bits = 0;
	for (int column = 0; column < F::kWide; column++)
		bits |= bit_at(column, row);
	return bits;
}


uint64_t
column_bits(int column)
{
	return (((uint64_t)1 << F::kHigh) - 1) << (column * kColumnBits);
}


const uint64_t kBottom = row_bits(0);
const uint64_t kBoard = kBottom * (((uint64_t)1 << F::kHigh) - 1);
const uint64_t kOddRows = row_bits(0) | row_bits(2) | row_bits(4);
	// the first, third and fifth
const uint64_t kMiddle = column_bits(F::kWide / 2);
const uint64_t kNearMiddle = column_bits(F::kWide / 2 - 1)
	| column_bits(F::kWide / 2 + 1);


int
count_bits(uint64_t bits)
{
	return __builtin_popcountll(bits);
}


// The empty places where one more disc makes four
uint64_t
winning_places(uint64_t discs, uint64_t taken)
{
	uint64_t places = 0;
	for (int way : kWays) {
		const uint64_t below = discs << way;
		const uint64_t below2 = discs << 2 * way;
		const uint64_t above = discs >> way;
		const uint64_t above2 = discs >> 2 * way;
		places |= below & below2 & (discs << 3 * way);
		places |= above & below & below2;
		places |= above & above2 & below;
		places |= above & above2 & (discs >> 3 * way);
	}
	return places & kBoard & ~taken;
}


uint32_t
next_random(uint32_t& random)
{
	random = random * 1664525 + 1013904223;
	return random >> 16;
}


class Search {
public:
	Search()
		:
		fTable((size_t)1 << kTableBits),
		fNodes(0)
	{
	}

	bool IsTired() const
	{
		return fNodes > kNodeLimit;
	}

	// How good the board is for who has the turn, up to `depth` discs
	// further. `own` are that player's discs.
	int Score(uint64_t own, uint64_t taken, int depth, int low, int high);

private:
	enum Bound {
		kNone = 0,
		kExact,
		kAtLeast,
		kAtMost
	};
	struct Known {
		uint64_t		key;
		int32_t			score;
		int8_t			depth;
		int8_t			bound;
		int8_t			best;
	};

	static	int					_Guess(uint64_t own, uint64_t taken);

			std::vector<Known>	fTable;
			int					fNodes;
};


int
Search::_Guess(uint64_t own, uint64_t taken)
{
	const uint64_t other = own ^ taken;
	const uint64_t ownPlaces = winning_places(own, taken);
	const uint64_t otherPlaces = winning_places(other, taken);
	// When the board fills up, who began gets the odd rows.
	const uint64_t ownRows = count_bits(taken) % 2 == 0 ? kOddRows
		: ~kOddRows;
	return 6 * (count_bits(ownPlaces) - count_bits(otherPlaces))
		+ 8 * (count_bits(ownPlaces & ownRows)
			- count_bits(otherPlaces & ~ownRows))
		+ 3 * (count_bits(own & kMiddle) - count_bits(other & kMiddle))
		+ count_bits(own & kNearMiddle) - count_bits(other & kNearMiddle);
}


int
Search::Score(uint64_t own, uint64_t taken, int depth, int low, int high)
{
	if (++fNodes > kNodeLimit)
		return 0;
	const int count = count_bits(taken);
	if (count == F::kPlaces)
		return 0;
	uint64_t places = (taken + kBottom) & kBoard;
	if ((winning_places(own, taken) & places) != 0)
		return kWinScore - 100 * (count + 1);
	const uint64_t threats = winning_places(own ^ taken, taken) & places;
	if (threats != 0) {
		// It has to go there, and cannot be in two places.
		if ((threats & (threats - 1)) != 0)
			return 100 * (count + 2) - kWinScore;
		places = threats;
	} else if (depth <= 0)
		return _Guess(own, taken);

	const uint64_t key = own + taken + kBottom;
		// the bit above the highest disc of a column says where it ends
	Known& known = fTable[(key * 0x9e3779b97f4a7c15ULL)
		>> (64 - kTableBits)];
	int first = -1;
	if (known.key == key && known.bound != kNone) {
		first = known.best;
		if (known.depth >= depth && (known.bound == kExact
				|| (known.bound == kAtLeast && known.score >= high)
				|| (known.bound == kAtMost && known.score <= low)))
			return known.score;
	}

	int best = -kEndless;
	int bestColumn = -1;
	int floor = low;
	for (int i = -1; i < F::kWide; i++) {
		// The best one of an earlier look, then from the middle outwards
		const int column = i < 0 ? first
			: F::kWide / 2 + (i % 2 == 0 ? -i / 2 : (i + 1) / 2);
		const uint64_t place = column < 0 || (i >= 0 && column == first)
			? 0 : places & column_bits(column);
		if (place == 0)
			continue;
		const int score = -Score(own ^ taken, taken | place, depth - 1,
			-high, -floor);
		if (IsTired())
			return 0;
		if (score > best) {
			best = score;
			bestColumn = column;
		}
		floor = std::max(floor, score);
		if (floor >= high)
			break;
	}
	known.key = key;
	known.score = best;
	known.depth = depth;
	known.best = bestColumn;
	known.bound = best >= high ? kAtLeast : best <= low ? kAtMost : kExact;
	return best;
}


// How a level plays
struct Player {
	int				depth;
		// how many discs it looks ahead after its own
	int				noise;
		// how much worse than the best its move may be
	int				blind;
		// percent of its turns in which it only sees a four of its own
};

const Player kPlayers[F::kLevelCount] = {
	{ 1, 14, 25 },
	{ 4, 5, 0 },
	{ F::kPlaces, 1, 0 }
};


}	// namespace


FourGame::FourGame()
{
	Start(kYellow);
}


void
FourGame::Start(int first)
{
	fFirst = first;
	fMoves.clear();
	std::fill(fHeights, fHeights + kWide, 0);
	fDiscs[kYellow] = 0;
	fDiscs[kBlue] = 0;
	fFour = 0;
	fWinner = kNobody;
}


bool
FourGame::Restore(int first, const std::string& moves)
{
	Start(first == kBlue ? kBlue : kYellow);
	for (char move : moves) {
		if (!Play(move - '0')) {
			Start(fFirst);
			return false;
		}
	}
	return true;
}


bool
FourGame::CanPlay(int column) const
{
	return !IsOver() && column >= 0 && column < kWide
		&& fHeights[column] < kHigh;
}


bool
FourGame::Play(int column)
{
	if (!CanPlay(column))
		return false;
	fDiscs[Turn()] |= bit_at(column, fHeights[column]++);
	fMoves += (char)('0' + column);
	_FindWinner();
	return true;
}


bool
FourGame::TakeBack()
{
	if (fMoves.empty())
		return false;
	const int column = fMoves.back() - '0';
	fMoves.pop_back();
	fDiscs[Turn()] &= ~bit_at(column, --fHeights[column]);
	_FindWinner();
	return true;
}


int
FourGame::At(int column, int row) const
{
	const uint64_t bit = bit_at(column, row);
	return (fDiscs[kYellow] & bit) != 0 ? kYellow
		: (fDiscs[kBlue] & bit) != 0 ? kBlue : kNobody;
}


bool
FourGame::IsWinning(int column, int row) const
{
	return (fFour & bit_at(column, row)) != 0;
}


int
FourGame::CountOf(int player) const
{
	return count_bits(fDiscs[player]);
}


void
FourGame::_FindWinner()
{
	fFour = 0;
	fWinner = kNobody;
	for (int player = kYellow; player <= kBlue; player++) {
		for (int way : kWays) {
			const uint64_t discs = fDiscs[player];
			const uint64_t starts = discs & discs >> way & discs >> 2 * way
				& discs >> 3 * way;
			for (int i = 0; i < 4; i++)
				fFour |= starts << i * way;
		}
		if (fFour != 0) {
			fWinner = player;
			return;
		}
	}
}


int
FourGame::Choose(Level level, uint32_t& random) const
{
	if (IsOver())
		return -1;
	const uint64_t own = fDiscs[Turn()];
	const uint64_t other = fDiscs[1 - Turn()];
	const uint64_t taken = own | other;
	const Player& player = kPlayers[level];
	const bool blind = (int)(next_random(random) % 100) < player.blind;
	const uint64_t wins = winning_places(own, taken);

	int scores[kWide] = {};
	Search search;
	// Deeper every time: when it gets tired, the last whole look counts.
	const int most = std::min(player.depth, kPlaces - Count() - 1);
	for (int depth = 0; depth <= most; depth++) {
		int found[kWide] = {};
		for (int column = 0; column < kWide; column++) {
			if (!CanPlay(column))
				continue;
			const uint64_t place = bit_at(column, fHeights[column]);
			if ((wins & place) != 0)
				found[column] = kWinScore - 100 * (Count() + 1);
			else if (!blind) {
				found[column] = -search.Score(other, taken | place, depth,
					-kEndless, kEndless);
			}
		}
		if (search.IsTired())
			break;
		std::copy(found, found + kWide, scores);
		// Nothing changes any more once all is known.
		int unsure = 0;
		for (int column = 0; column < kWide; column++) {
			if (CanPlay(column) && abs(scores[column]) < kSureScore)
				unsure++;
		}
		if (unsure == 0)
			break;
	}

	int best = -1;
	int bestScore = 0;
	int equals = 0;
	for (int column = 0; column < kWide; column++) {
		if (!CanPlay(column))
			continue;
		const int score = scores[column]
			+ next_random(random) % player.noise;
		if (best < 0 || score > bestScore) {
			best = column;
			bestScore = score;
			equals = 1;
		} else if (score == bestScore
			&& next_random(random) % ++equals == 0)
			best = column;
	}
	return best;
}
