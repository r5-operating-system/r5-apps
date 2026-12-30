/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The rules of the small games, on the build computer.
 */


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>

#include "../abombniball/AbombGame.cpp"
#include "../abombniball/AbombLevels.cpp"
#include "../atomictanks/TankGame.cpp"
#include "../bebattle/BattleGame.cpp"
#include "../flood/FloodGame.cpp"
#include "../fourwins/FourGame.cpp"
#include "../hexvexed/HexGame.cpp"
#include "../nonogram/NonogramGame.cpp"
#include "../peggy/PeggyGame.cpp"
#include "../rockfall/RockWorld.cpp"
#include "../snake/SnakeGame.cpp"
#include "../untangle/UntangleGame.cpp"


#define CHECK(what) \
	do { \
		if (!(what)) { \
			fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #what); \
			exit(1); \
		} \
	} while (0)


static void
test_flood()
{
	FloodGame game;
	CHECK(!game.Start(2, "0121"));
	CHECK(!game.Start(2, "012,3"));
	CHECK(!game.Start(2, "0191,3"));
	CHECK(game.Start(3, "011222010,3"));
	CHECK(game.CountFlooded() == 1);
	CHECK(!game.Fill(0));
	CHECK(game.Fill(1));
	CHECK(game.CountFlooded() == 3 && game.Moves() == 1);
	CHECK(game.Fill(2) && game.CountFlooded() == 6 && game.Fills() == "12");
	CHECK(game.Undo() && game.CountFlooded() == 3 && game.CanRedo());
	CHECK(game.Redo() && game.CountFlooded() == 6);
	CHECK(game.Fill(0) && !game.IsSolved() && game.IsLost());
	CHECK(!game.Fill(1));
	CHECK(game.Undo() && !game.IsLost());
	CHECK(game.Restart() && game.Moves() == 0 && !game.CanUndo());

	CHECK(game.Start(2, "0111,1") && game.Fill(1));
	CHECK(game.IsSolved() && !game.IsLost());
}


static void
test_untangle()
{
	UntangleGame game;
	CHECK(!game.Start(4, "0-4"));
	CHECK(!game.Start(4, "0-1;2-3"));
	CHECK(!game.Start(4, "1-1"));
	CHECK(game.Start(4, "0-2,1-3"));
	CHECK(game.Crossings() == 1);
	// Point 0 is at the top, 1 at the right: 1 moves over to the left.
	const UntangleGame::Place left = { 1000, 1000 };
	CHECK(game.Move(1, left) && game.IsSolved());
	CHECK(game.Undo() && !game.IsSolved() && game.Redo()
		&& game.IsSolved());

	// Touching counts, and so do two lines that lie on each other.
	CHECK(game.Start(4, "0-1,0-2"));
	std::vector<UntangleGame::Place> places(4);
	const UntangleGame::Place line[4] = { { 0, 0 }, { 100, 100 },
		{ 200, 200 }, { 5, 9 } };
	std::copy(line, line + 4, places.begin());
	CHECK(game.SetPlaces(places) && game.Crossings() == 1);
	places[2].y = 201;
	CHECK(game.SetPlaces(places) && game.IsSolved());
	CHECK(game.Start(4, "0-1,2-3"));
	const UntangleGame::Place touch[4] = { { 0, 0 }, { 100, 0 }, { 50, 0 },
		{ 50, 80 } };
	std::copy(touch, touch + 4, places.begin());
	CHECK(game.SetPlaces(places) && game.Crossings() == 1);
	places[0].x = -1;
	CHECK(!game.SetPlaces(places));
}


static void
test_nonogram()
{
	// ##.
	// .#.
	// #.#
	NonogramGame game;
	CHECK(!game.Start(3, "1.1/2/1/2/1"));
	CHECK(!game.Start(3, "1.1/2/1/2/1/2.1"));
	CHECK(game.Start(3, "1.1/2/1/2/1/1.1"));
	CHECK(game.MostNumbers(false) == 2 && game.MostNumbers(true) == 2);
	CHECK(!game.IsSolved() && !game.IsLineDone(0));
	game.Begin();
	game.Set(0, NonogramGame::kFull);
	game.Set(1, NonogramGame::kFull);
	game.Set(2, NonogramGame::kCross);
	CHECK(game.IsLineDone(3) && !game.IsSolved());
	CHECK(game.End() && game.CanUndo());
	game.Begin();
	CHECK(!game.End());
	game.Begin();
	game.Set(4, NonogramGame::kFull);
	game.Set(6, NonogramGame::kFull);
	game.Set(8, NonogramGame::kFull);
	CHECK(game.End() && game.IsSolved());
	CHECK(game.Undo() && !game.IsSolved() && game.Redo());
	CHECK(game.Restart() && game.At(0) == NonogramGame::kOpen);
	// A line without a number is done when nothing is full.
	CHECK(game.Start(2, "/2/1/1") && game.IsLineDone(0));
}


static PeggyGame::Answer
answer(const char* hidden, const char* pegs)
{
	int8_t code[4];
	int8_t row[PeggyGame::kTurns * 4];
	memset(row, PeggyGame::kEmpty, sizeof(row));
	for (int i = 0; i < 4; i++) {
		code[i] = hidden[i] - '0';
		row[i] = pegs[i] - '0';
	}
	PeggyGame game;
	CHECK(game.Restore(code, row, 0));
	CHECK(game.Check());
	return game.AnswerFor(0);
}


static void
test_peggy()
{
	PeggyGame::Answer found = answer("0123", "0123");
	CHECK(found.right == 4 && found.elsewhere == 0);
	found = answer("0123", "3210");
	CHECK(found.right == 0 && found.elsewhere == 4);
	// A color counts as often as it is hidden.
	found = answer("0012", "0001");
	CHECK(found.right == 2 && found.elsewhere == 1);
	found = answer("0011", "2200");
	CHECK(found.right == 0 && found.elsewhere == 2);
	found = answer("0123", "4444");
	CHECK(found.right == 0 && found.elsewhere == 0);

	PeggyGame game;
	game.Start(7);
	CHECK(!game.Check() && !game.IsRowFull());
	for (int turn = 0; turn < PeggyGame::kTurns; turn++) {
		CHECK(!game.IsOver() && game.Turn() == turn);
		const int wrong = (game.HiddenAt(0) + 1) % PeggyGame::kColors;
		for (int i = 0; i < 4; i++)
			CHECK(game.AddPeg(wrong) == i);
		CHECK(game.AddPeg(wrong) == -1);
		CHECK(game.SwapPegs(0, 3) && game.Check());
	}
	CHECK(game.IsLost() && !game.IsWon() && !game.SetPeg(0, 1));

	game.Start(8);
	for (int i = 0; i < 4; i++)
		CHECK(game.SetPeg(i, game.HiddenAt(i)));
	CHECK(game.Check() && game.IsWon() && game.Turn() == 1);
	int seen = 0;
	for (int seed = 0; seed < 200; seed++) {
		game.Start(seed);
		seen |= 1 << game.HiddenAt(seed % 4);
	}
	CHECK(seen == (1 << PeggyGame::kColors) - 1);
}


static bool
solve(HexGame& game, int place)
{
	const int count = game.CountTiles();
	if (place == count)
		return game.IsSolved();
	for (int i = count; i < 2 * count; i++) {
		if (!game.Move(i, place))
			continue;
		if (solve(game, place + 1))
			return true;
		CHECK(game.Undo());
	}
	return false;
}


static void
test_hexvexed()
{
	HexGame game;
	for (int side = HexGame::kMinSide; side <= HexGame::kMaxSide; side++) {
		game.Start(side, 10, side);
		for (int i = 0; i < game.CountTiles(); i++) {
			for (int j = 0; j < HexGame::kSides; j++) {
				const int beside = game.Beside(i, j);
				CHECK(beside < 0
					|| game.Beside(beside, (j + 3) % 6) == i);
			}
		}
	}
	for (int seed = 1; seed < 30; seed++) {
		game.Start(3 + seed % 2, seed % 3 == 0 ? 16 : 10, seed);
		CHECK(game.CountPlaced() == 0 && game.FreeLoosePlace() == -1);
		CHECK(solve(game, 0));
	}

	// Saved and read again, also with a tile in the wrong place.
	const int count = game.CountTiles();
	std::vector<int8_t> numbers;
	for (int i = 0; i < count; i++) {
		numbers.insert(numbers.end(), game.TileOf(i).numbers,
			game.TileOf(i).numbers + 6);
	}
	std::vector<int8_t> places = game.Places();
	HexGame other;
	CHECK(other.Restore(game.Side(), game.Base(), numbers.data(),
		numbers.size(), places.data(), places.size()));
	CHECK(other.IsSolved() && other.CanUndo());
	CHECK(other.Restart() && other.CountPlaced() == 0);
	std::swap(places[0], places[1]);
	CHECK(!other.Restore(game.Side(), game.Base(), numbers.data(),
		numbers.size(), places.data(), places.size()));
	places[0] = places[1];
	CHECK(!other.Restore(game.Side(), game.Base(), numbers.data(),
		numbers.size(), places.data(), places.size()));
}


static void
test_snake()
{
	SnakeGame game;
	game.Start(3);
	CHECK(game.Cells().size() == 3);
	CHECK(!game.Turn(SnakeGame::kLeft) && !game.Turn(SnakeGame::kRight));
	// Two quick turns both count.
	CHECK(game.Turn(SnakeGame::kUp) && game.Turn(SnakeGame::kLeft));
	CHECK(!game.Turn(SnakeGame::kRight));
	game.Step();
	CHECK(game.Heading() == SnakeGame::kUp);
	game.Step();
	CHECK(game.Heading() == SnakeGame::kLeft);
	// Off one side and back on the other.
	const SnakeGame::Cell corner = { 0, 0 };
	CHECK(SnakeGame::Beside(corner, SnakeGame::kLeft).x == 15);
	CHECK(SnakeGame::Beside(corner, SnakeGame::kUp).y == 9);

	// Goes over every square of the field until it is full: along row 0,
	// and through the rows 1 to 9 by column.
	int longest = 0;
	for (int seed = 0; seed < 20; seed++) {
		game.Start(seed);
		SnakeGame::Event event = SnakeGame::kMoved;
		for (int step = 0; step < 200000 && !game.IsOver(); step++) {
			const SnakeGame::Cell head = game.Cells().back();
			SnakeGame::Direction next;
			if (head.y == 0)
				next = head.x == 0 ? SnakeGame::kDown : SnakeGame::kLeft;
			else if (head.x % 2 == 0) {
				next = head.y < 9 ? SnakeGame::kDown : SnakeGame::kRight;
			} else if (head.x == 15)
				next = SnakeGame::kUp;
			else
				next = head.y > 1 ? SnakeGame::kUp : SnakeGame::kRight;
			game.Turn(next);
			event = game.Step();
			CHECK(game.Cells().size() == (size_t)game.Eggs() + 3);
		}
		CHECK(game.IsOver());
		if (event == SnakeGame::kFilled)
			CHECK(game.Cells().size() == 160);
		longest = std::max(longest, game.Eggs());
	}
	CHECK(longest == 157);
}


static void
test_rockfall()
{
	RockWorld world;
	RockWorld::Input input = {};
	// A window of another shape: the ship stays in the middle.
	world.Start(480, 1);
	world.SetWidth(700);
	CHECK(world.ShipPlace().x > 349 && world.ShipPlace().x < 351);
	uint32_t all = 0;
	int best = 0;
	for (int seed = 1; seed < 12; seed++) {
		world.Start(480, seed);
		CHECK(world.Rocks().size() == 4 && world.Ships() == 3);
		int points = 0;
		for (int i = 0; i < 120 * 600 && !world.IsOver(); i++) {
			// Turns around and fires all the time.
			input.turn = 0.35f;
			input.push = i % 900 < 30 ? 1 : 0;
			input.fire = true;
			if (i % 5000 == 0)
				world.SetWidth(i % 10000 == 0 ? 640 : 420);
			const uint32_t events = world.Step(1 / 120.0f, input);
			all |= events;
			CHECK(((events & RockWorld::kRockBroke) != 0)
				== (world.Points() > points));
			points = world.Points();
			CHECK(world.Shots().size() <= RockWorld::kMaxShots);
			for (size_t j = 0; j < world.Rocks().size(); j++) {
				const RockWorld::Rock& rock = world.Rocks()[j];
				const float radius = RockWorld::RadiusOf(rock);
				CHECK(rock.place.x >= -radius - 1
					&& rock.place.x <= world.Width() + radius + 1);
				CHECK(rock.place.y >= -radius - 1
					&& rock.place.y <= RockWorld::kHeight + radius + 1);
			}
		}
		CHECK(world.IsOver() && world.Ships() == 0);
		best = std::max(best, world.Wave());
	}
	CHECK(best > 1);
	CHECK((all & RockWorld::kWaveDone) != 0);
	CHECK((all & RockWorld::kShipLost) != 0);
	CHECK(world.Step(0.01f, input) == 0);
}


static BattleGame::Unit
battle_unit(int kind, int player, int x, int y, int health, int rest)
{
	BattleGame::Unit unit = {};
	unit.kind = kind;
	unit.player = player;
	unit.x = x;
	unit.y = y;
	unit.health = health;
	unit.rest = rest;
	return unit;
}


static void
test_bebattle()
{
	typedef BattleGame B;
	B game;
	B::Turn turn;

	// What cannot be a game is not taken.
	B::Unit pair[2] = { battle_unit(B::kGremlin, B::kRed, 0, 0, 10, 0),
		battle_unit(B::kBull, B::kBlue, 3, 2, 10, 4) };
	CHECK(!game.Restore(pair, 1, 1) && !game.Restore(pair, 2, 0));
	pair[1].x = 0;
	pair[1].y = 0;
	CHECK(!game.Restore(pair, 2, 1));
	pair[1].x = B::kSide;
	CHECK(!game.Restore(pair, 2, 1));
	pair[1].x = 3;
	pair[1].player = B::kRed;
	CHECK(!game.Restore(pair, 2, 1));
	pair[1].player = B::kBlue;

	// Reach, and who is a target
	pair[1].y = 2;
	CHECK(game.Restore(pair, 2, 1) && game.Active() == 0);
	CHECK(game.CanDo(B::kMove, 5, 5) && !game.CanDo(B::kMove, 6, 0));
	CHECK(!game.CanDo(B::kMove, 3, 2) && !game.CanDo(B::kMove, -1, 0));
	CHECK(game.CanDo(1, 3, 2) && !game.CanDo(1, 0, 0) && !game.CanDo(1, 1, 1));
	CHECK(game.CanDo(4, 0, 0) && !game.CanDo(4, 3, 2));

	// Speed counts at once for the unit itself: 3 - 2 = 1, and red again.
	CHECK(game.Do(4, 0, 0, turn) && turn.target == 0 && game.Active() == 0);
	CHECK(game.UnitAt(0).fast == 1 && game.UnitAt(1).rest == 3);
	CHECK(!game.Do(1, 5, 5, turn));

	// Dynamite takes both, and nobody has won.
	CHECK(game.Do(3, 3, 2, turn) && turn.change == -10
		&& turn.ownChange == -10);
	CHECK(game.IsOver() && game.Winner() == B::kNoPlayer
		&& game.Active() == B::kNobody && !game.CanDo(B::kWait, 0, 0));

	// Poison works after the unit's own turn and can end the game; waiting
	// does not save it.
	pair[0] = battle_unit(B::kWizard, B::kRed, 0, 0, 10, 0);
	pair[1] = battle_unit(B::kBull, B::kBlue, 7, 0, 2, 1);
	CHECK(game.Restore(pair, 2, 1) && !game.CanDo(2, 7, 0));
	CHECK(game.Do(3, 7, 0, turn) && game.UnitAt(1).poisoned == 1);
	CHECK(game.Active() == 1 && game.Do(B::kWait, 0, 0, turn));
	CHECK(turn.poison == 2 && game.IsOver() && game.Winner() == B::kRed);

	// A unit in full health is never won over, a weak one often is.
	int won = 0;
	for (int i = 1; i <= 200; i++) {
		pair[1] = battle_unit(B::kBull, B::kBlue, 3, 0, 10, 1);
		CHECK(game.Restore(pair, 2, i * 7919) && game.Do(4, 3, 0, turn)
			&& !turn.worked);
		pair[1].health = 1;
		CHECK(game.Restore(pair, 2, i * 7919) && game.Do(4, 3, 0, turn));
		won += turn.worked ? 1 : 0;
		CHECK(turn.worked == game.IsOver());
	}
	CHECK(won > 120 && won < 200);

	// The genie heals to ten at most, never itself, and purifies.
	B::Unit three[3] = { battle_unit(B::kGenie, B::kRed, 0, 0, 5, 0),
		battle_unit(B::kRobot, B::kRed, 0, 7, 9, 30),
		battle_unit(B::kBull, B::kBlue, 13, 13, 10, 40) };
	three[1].stunned = 1;
	three[1].poisoned = 1;
	CHECK(game.Restore(three, 3, 5) && !game.CanDo(2, 0, 0));
	CHECK(game.Do(2, 0, 7, turn) && game.UnitAt(1).health == 10);
	CHECK(game.Active() == 0 && game.Do(3, 0, 7, turn));
	CHECK(game.Active() == 1 && game.UnitAt(1).poisoned == 0
		&& game.UnitAt(1).stunned == 0);

	// The computer against itself: every move is allowed, every game ends.
	int turns = 0;
	for (int i = 0; i < 300; i++) {
		game.Start(1 + i % B::kMaxGroups, 1 + i * 104729);
		CHECK(game.CountAlive(B::kRed) == (1 + i % B::kMaxGroups) * 5);
		int count = 0;
		while (!game.IsOver()) {
			int action;
			int x;
			int y;
			game.Choose(action, x, y);
			CHECK(game.CanDo(action, x, y));
			CHECK(game.Do(action, x, y, turn));
			CHECK(++count < 20000);
			for (int j = 0; j < game.CountUnits(); j++) {
				const B::Unit& unit = game.UnitAt(j);
				CHECK(unit.health >= 0 && unit.health <= B::kFullHealth);
				CHECK(!game.IsAlive(j) || (unit.rest >= 0
					&& game.FindUnit(unit.x, unit.y) == j));
			}
			// A saved game goes on with the same unit.
			if (!game.IsOver() && count % 50 == 0) {
				std::vector<B::Unit> units;
				const std::vector<int> order = game.Order();
				for (size_t j = 0; j < order.size(); j++)
					units.push_back(game.UnitAt(order[j]));
				B copy;
				CHECK(copy.Restore(units.data(), (int)units.size(),
					game.Random()));
				CHECK(copy.Active() == 0 && order[0] == game.Active());
				CHECK(copy.CountAlive(B::kRed) == game.CountAlive(B::kRed));
			}
		}
		turns = std::max(turns, count);
	}
	printf("bebattle: the longest game had %d turns\n", turns);
}


// Plays the way that belongs to a level; the ball waits `wait` seconds
// before every move.
static unsigned
play_level(const AbombLevel& level, float wait)
{
	AbombGame game;
	game.Start(level);
	unsigned seen = 0;
	const char* const kMoves = "lrudLRUD";
	for (const char* sign = level.way; *sign != '\0'; sign++) {
		while (game.IsMoving())
			seen |= game.Advance(1 / 60.0f);
		for (float t = 0; t < wait; t += 1 / 60.0f)
			seen |= game.Advance(1 / 60.0f);
		const int move = strchr(kMoves, *sign) - kMoves;
		game.Go((AbombGame::Direction)(move % 4), move >= 4);
		seen |= game.Advance(1 / 60.0f);
	}
	for (int i = 0; i < 6000 && !game.IsOver(); i++)
		seen |= game.Advance(1 / 60.0f);
	return seen;
}


static void
test_abombniball()
{
	typedef AbombGame A;
	// Every level can be done, also by who thinks a third of a second
	// before every move.
	for (int i = 0; i < kAbombLevelCount; i++) {
		const AbombLevel& level = kAbombLevels[i];
		CHECK(strlen(level.tiles) == A::kSide * A::kSide);
		CHECK(level.bombCount > 0 && level.bombCount <= A::kMaxBombs);
		CHECK((play_level(level, 0) & A::kDone) != 0);
		CHECK((play_level(level, 0.33f) & A::kDone) != 0);
	}

	// A row: solid, blue, twice, a push down, a fling to the right
	const char* const kTiles
		= "sb2b......"
		"...b......"
		"...R.vs..."
		".....b...."
		".........."
		".........."
		".........."
		".........."
		".........."
		"s.........";
	const AbombLevel level = { kTiles, 0, 0, 1, 2,
		{ { 5, 3, 20 }, { 3, 1, 5 } }, "" };
	A game;
	game.Start(level);
	CHECK(game.Jumps() == 1 && game.CountBombs() == 2);
	CHECK(game.TimeLeft() == 20);
	// A jump goes over a square; then there is none left.
	game.Go(A::kRight, true);
	CHECK(game.Advance(0.01f) == A::kJumped && game.Jumps() == 0);
	CHECK(game.IsJumping() && game.X() == 2 && game.FromX() == 0);
	game.Advance(1);
	CHECK(!game.IsMoving() && game.TileAt(0, 0) == A::kSolid);
	game.Go(A::kRight, true);
	CHECK(game.Advance(0.01f) == A::kNoJumps && game.X() == 2);
	// A square that holds twice, and one that goes at once
	game.Go(A::kLeft, false);
	CHECK(game.Advance(0.01f) == A::kStepped);
	CHECK(game.TileAt(2, 0) == A::kOnce);
	game.Advance(1);
	game.Go(A::kRight, false);
	game.Advance(0.01f);
	CHECK(game.TileAt(1, 0) == A::kHole);
	game.Advance(1);
	game.Go(A::kRight, false);
	game.Advance(0.01f);
	CHECK(game.TileAt(2, 0) == A::kHole);
	game.Advance(1);
	// The next bomb is not the one that counts down.
	game.Go(A::kDown, false);
	game.Advance(0.01f);
	CHECK(game.Advance(1) == A::kWrongBomb && game.IsOver());

	// The arrows: a fling over the gap, then a push onto the bomb
	AbombLevel arrows = level;
	arrows.x = 3;
	arrows.y = 1;
	arrows.bombs[1].x = 6;
	arrows.bombs[1].y = 2;
	game.Start(arrows);
	game.Go(A::kDown, false);
	game.Advance(0.01f);
	CHECK(game.Advance(1) == A::kJumped && game.Jumps() == 1);
	CHECK(game.Advance(1) == A::kStepped);
	CHECK(game.Advance(1) == A::kDefused && game.Active() == 1);
	CHECK(game.TimeLeft() == 5 && game.Points() == 170);
	// Into a hole
	game.Go(A::kDown, false);
	game.Advance(0.01f);
	CHECK(game.Advance(1) == A::kFell);
	// The last bomb, with a jump that is left
	arrows.bombCount = 1;
	game.Start(arrows);
	game.Go(A::kDown, false);
	game.Advance(0.01f);
	game.Advance(1);
	game.Advance(1);
	CHECK(game.Advance(1) == (A::kDefused | A::kDone));
	CHECK(game.Points() == 270);
	// Too late
	game.Start(level);
	CHECK(game.Advance(19) == 0);
	CHECK(game.Advance(2) == A::kTooLate && game.TimeLeft() == 0);
	CHECK(game.Advance(1) == 0);
}


// Plays a whole game, and returns who won.
static int
play_four(int first, FourGame::Level yellow, FourGame::Level blue,
	uint32_t& random)
{
	FourGame game;
	game.Start(first);
	while (!game.IsOver()) {
		const int column = game.Choose(game.Turn() == FourGame::kYellow
			? yellow : blue, random);
		CHECK(game.Play(column));
	}
	CHECK(game.Choose(yellow, random) == -1);
	return game.Winner();
}


static void
test_fourwins()
{
	typedef FourGame F;
	FourGame game;
	CHECK(game.Turn() == F::kYellow && !game.TakeBack());
	CHECK(!game.Play(-1) && !game.Play(7));

	// The four ways to have four, and not from one column into the next
	const struct {
		const char*	moves;
		int			winner;
	} kGames[] = {
		{ "0101010", F::kYellow },
		{ "3041526", F::kYellow },
		{ "01122323363", F::kYellow },
		{ "65544343303", F::kYellow },
		{ "60101010", F::kBlue },
		{ "010101", F::kNobody },
		{ "6050600502061", F::kNobody }
	};
	for (size_t i = 0; i < sizeof(kGames) / sizeof(kGames[0]); i++) {
		CHECK(game.Restore(F::kYellow, kGames[i].moves));
		CHECK(game.Winner() == kGames[i].winner);
		CHECK(game.IsOver() == (kGames[i].winner != F::kNobody));
		int four = 0;
		for (int place = 0; place < F::kPlaces; place++) {
			const int column = place / F::kHigh;
			const int row = place % F::kHigh;
			if (game.IsWinning(column, row)) {
				four++;
				CHECK(game.At(column, row) == game.Winner());
			}
		}
		CHECK(four == (game.IsOver() ? 4 : 0));
	}
	// A full column, a game that goes on after its end, and nonsense
	CHECK(game.Restore(F::kBlue, "000000") && !game.CanPlay(0));
	CHECK(game.At(0, 0) == F::kBlue && game.At(0, 5) == F::kYellow);
	CHECK(!game.Restore(F::kYellow, "0000000") && game.Count() == 0);
	CHECK(!game.Restore(F::kYellow, "01010101") && game.Count() == 0);
	CHECK(!game.Restore(F::kYellow, "0x") && game.Count() == 0);
	CHECK(game.Restore(F::kYellow, "0101010") && game.TakeBack());
	CHECK(!game.IsOver() && game.Turn() == F::kYellow
		&& game.CountOf(F::kYellow) == 3 && game.Moves() == "010101");

	// Normal and Hard take a four, and stop one; Easy always takes it.
	uint32_t random = 1;
	for (int i = 0; i < 40; i++) {
		CHECK(game.Restore(F::kYellow, "010101"));
		CHECK(game.Choose((F::Level)(i % 3), random) == 0);
		CHECK(game.Restore(F::kYellow, "01010"));
		CHECK(game.Choose((F::Level)(1 + i % 2), random) == 0);
	}
	// Two in the middle with room at both sides: Hard sees what comes.
	CHECK(game.Restore(F::kYellow, "233"));
	const int answer = game.Choose(F::kHard, random);
	CHECK(answer >= 1 && answer <= 4);

	int wins[2][2] = {};
	for (int i = 0; i < 40; i++) {
		const int first = i % 2;
		const int easy = play_four(first, F::kNormal, F::kEasy, random);
		if (easy != F::kNobody)
			wins[0][easy]++;
		if (i >= 6)
			continue;
		const int hard = play_four(first, F::kHard, F::kNormal, random);
		if (hard != F::kNobody)
			wins[1][hard]++;
	}
	printf("4 wins: normal %d, easy %d; hard %d, normal %d\n", wins[0][0],
		wins[0][1], wins[1][0], wins[1][1]);
	CHECK(wins[0][0] > 2 * wins[0][1] && wins[1][0] > wins[1][1]);
}

// Lets a shot do its work, and what follows from it.
static uint32_t
play_shot(TankGame& game)
{
	uint32_t events = 0;
	for (int i = 0; game.GetPhase() == TankGame::kFiring; i++) {
		CHECK(i < 60 * 60);
		events |= game.Advance(1 / 60.0f);
		CHECK(game.Shots().size() < 200);
	}
	for (int x = 0; x < TankGame::kWide; x++)
		CHECK(game.GroundAt(x) >= 0 && game.GroundAt(x) < TankGame::kHigh);
	return events;
}


static void
play_plan(TankGame& game)
{
	const TankGame::Plan plan = game.MakePlan();
	if (plan.shield != TankGame::kNobody)
		CHECK(game.RaiseShield(plan.shield));
	CHECK(plan.angle >= 0 && plan.angle <= 180 && plan.power >= 0
		&& plan.power <= TankGame::kMostPower);
	CHECK(game.ChooseWeapon(plan.weapon));
	game.Aim(plan.angle, plan.power);
	CHECK(game.Fire());
	play_shot(game);
}


static void
test_tanks()
{
	typedef TankGame T;
	T game;
	T::Setup setup = T::FirstSetup();
	CHECK(T::IsGoodSetup(setup));
	setup.players[1] = setup.players[2] = T::kAbsent;
	CHECK(!T::IsGoodSetup(setup) && !game.Start(setup, 3));
	setup.players[0] = T::kEasy;
	setup.players[1] = T::kHard;
	CHECK(!T::IsGoodSetup(setup));
	setup.players[0] = setup.players[1] = T::kPerson;
	setup.rounds = 2;

	// The same start gives the same game, and a kept game goes on.
	CHECK(game.Start(setup, 5));
	T other;
	CHECK(other.Start(setup, 5) && other.Save() == game.Save());
	CHECK(other.Start(setup, 6) && other.Save() != game.Save());
	CHECK(other.Restore(game.Save()) && other.Save() == game.Save());
	std::string text = game.Save();
	CHECK(!other.Restore("") && !other.Restore(text + " 1"));
	CHECK(!other.Restore(text.substr(0, text.size() / 2)));
	for (size_t i = 0; i < text.size(); i += 3) {
		std::string broken = text;
		broken[i] = "9- x"[i % 4];
		other.Restore(broken);
	}

	// Two persons, and a missile straight up comes down on who fired it.
	const int first = game.Turn();
	CHECK(game.GetPhase() == T::kAiming && game.TankAt(first).health == 100);
	CHECK(!game.ChooseWeapon(5) && game.ChooseWeapon(0));
	game.Aim(300, 5000);
	CHECK(game.TankAt(first).angle == 180
		&& game.TankAt(first).power == T::kMostPower);
	game.Aim(90, 400);
	CHECK(game.Fire() && !game.Fire() && game.Shots().size() == 1);
	uint32_t events = play_shot(game);
	CHECK((events & T::kSmallBlast) != 0 && (events & T::kTurnOver) != 0);
	CHECK(game.TankAt(first).health < 100 && game.TankAt(first).score == 0);
	CHECK(game.Turn() != first && game.GetPhase() == T::kAiming);
	std::vector<T::Blast> blasts;
	game.TakeBlasts(blasts);
	CHECK(blasts.size() == 1);
	game.TakeBlasts(blasts);
	CHECK(blasts.empty());

	// A shield takes the damage first.
	const int second = game.Turn();
	CHECK(game.RaiseShield(0) && !game.RaiseShield(0));
	game.Aim(90, 400);
	game.Fire();
	play_shot(game);
	CHECK(game.TankAt(second).strength < 40
		&& game.TankAt(second).health > game.TankAt(first).health);

	// The next weapon that is there, both ways round
	for (int i = 0; i < 40; i++) {
		game.StepWeapon(i < 20 ? 1 : -1);
		CHECK(game.Has(game.Turn(), game.TankAt(game.Turn()).weapon));
	}

	// Until somebody wins: only straight up, so both fall in the end.
	while (game.GetPhase() == T::kAiming) {
		game.ChooseWeapon(0);
		game.Aim(90, 400);
		game.Fire();
		play_shot(game);
	}
	CHECK(game.GetPhase() == T::kRoundOver && game.RoundWinner() >= 0);
	CHECK(game.TankAt(game.RoundWinner()).score == 100);
	CHECK(!game.Fire() && !game.Buy(1));
	CHECK(other.Restore(game.Save()));
	game.GoOn();

	// The shop: each person after the other, and only this visit goes back.
	CHECK(game.GetPhase() == T::kBuying && game.Buyer() == 0);
	const int money = game.TankAt(0).money;
	CHECK(!game.Buy(0) && !game.GiveBack(1) && game.Buy(1) && game.Buy(1));
	CHECK(game.TankAt(0).money == money - 2 * T::PriceOf(1).money);
	CHECK(other.Restore(game.Save()) && other.CanGiveBack(1));
	CHECK(game.GiveBack(1) && game.GiveBack(1) && !game.GiveBack(1));
	CHECK(game.TankAt(0).money == money);
	while (game.Buy(T::kParachute)) {
	}
	CHECK(game.TankAt(0).money >= 0);
	game.Ready();
	CHECK(game.Buyer() == 1 && !game.CanGiveBack(T::kParachute));
	game.Ready();
	CHECK(game.GetPhase() == T::kAiming && game.Round() == 2);
	while (game.GetPhase() == T::kAiming) {
		game.Aim(90, 400);
		game.Fire();
		play_shot(game);
	}
	game.GoOn();
	CHECK(game.GetPhase() == T::kGameOver && other.Restore(game.Save()));

	// Every weapon, in the hands of a person against three computers
	int wins[T::kPlayerCount] = {};
	for (int i = 0; i < 9; i++) {
		setup.players[0] = T::kPerson;
		for (int j = 1; j < 4; j++)
			setup.players[j] = T::kEasy + (i + j) % 3;
		setup.rounds = 4;
		setup.money = 200000;
		setup.gravity = i % T::kGravityCount;
		setup.order = i % T::kOrderCount;
		CHECK(game.Start(setup, 100 + i));
		int weapon = i;
		while (game.GetPhase() != T::kGameOver) {
			if (game.GetPhase() == T::kRoundOver) {
				if (game.RoundWinner() >= 0)
					wins[game.TankAt(game.RoundWinner()).player]++;
				game.GoOn();
			} else if (game.GetPhase() == T::kBuying) {
				for (int j = 1; j < T::kItemCount; j++)
					game.Buy((j + i) % T::kItemCount);
				game.Ready();
			} else if (game.TankAt(game.Turn()).player == T::kPerson) {
				while (!game.ChooseWeapon(weapon++ % T::kWeaponCount)) {
				}
				if (game.BestShield(0) >= 0)
					game.RaiseShield(game.BestShield(0));
				game.Aim(20 + weapon * 37 % 140, 300 + weapon * 91 % 500);
				CHECK(game.Fire());
				play_shot(game);
			} else
				play_plan(game);
			CHECK(other.Restore(game.Save()) && other.Save() == game.Save());
		}
	}
	printf("tanks: rounds won by easy %d, normal %d, hard %d, blind %d\n",
		wins[T::kEasy], wins[T::kNormal], wins[T::kHard], wins[T::kPerson]);
	CHECK(wins[T::kHard] > wins[T::kNormal]
		&& wins[T::kHard] > 2 * wins[T::kEasy]);
}


int
main()
{
	test_tanks();
	test_abombniball();
	test_bebattle();
	test_flood();
	test_fourwins();
	test_untangle();
	test_nonogram();
	test_peggy();
	test_hexvexed();
	test_snake();
	test_rockfall();
	printf("games_test: ok\n");
	return 0;
}
