/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A song of PecoBeat: instruments, patterns, and the order of the patterns.
 */


#include "Beat.h"

#include <algorithm>


Song::Song()
{
	std::fill(bars, bars + kPatternCount, 1);
}


bool
Song::IsPadOn(int instrument, int pattern, int pad) const
{
	for (int i = 0; i < kTicksPerPad; i++) {
		if (instruments[instrument].Note(pattern, pad * kTicksPerPad + i)
				== kNoteOn) {
			return true;
		}
	}
	return false;
}


void
Song::SetPad(int instrument, int pattern, int pad, bool on)
{
	Instrument& changed = instruments[instrument];
	for (int i = 0; i < kTicksPerPad; i++)
		changed.SetNote(pattern, pad * kTicksPerPad + i, kNoNote);
	if (on)
		changed.SetNote(pattern, pad * kTicksPerPad, kNoteOn);
}


bool
Song::IsPatternEmpty(int pattern) const
{
	for (const Instrument& instrument : instruments) {
		for (int tick = 0; tick < kTicksPerPattern; tick++) {
			if (instrument.Note(pattern, tick) == kNoteOn)
				return false;
		}
	}
	return true;
}


void
Song::ClearPattern(int pattern)
{
	for (Instrument& instrument : instruments) {
		for (int tick = 0; tick < kTicksPerPattern; tick++)
			instrument.SetNote(pattern, tick, kNoNote);
	}
	bars[pattern] = 1;
}


void
Song::CopyPattern(int from, int to)
{
	for (Instrument& instrument : instruments) {
		for (int tick = 0; tick < kTicksPerPattern; tick++)
			instrument.SetNote(to, tick, instrument.Note(from, tick));
	}
	bars[to] = bars[from];
}


int
Song::LastPattern() const
{
	int last = -1;
	for (int pattern = 0; pattern < kPatternCount; pattern++) {
		if (!IsPatternEmpty(pattern)
			|| std::find(order.begin(), order.end(), pattern) != order.end()) {
			last = pattern;
		}
	}
	return last;
}


bool
next_tick(const Song& song, bool repeat, BeatPlace* place)
{
	place->tick++;
	if (place->tick < song.bars[place->pattern] * kTicksPerBar)
		return true;
	place->tick = 0;
	if (place->step < 0)
		return true;
	place->step++;
	const bool end = place->step >= (int)song.order.size();
	if (end)
		place->step = song.order.empty() ? -1 : 0;
	if (place->step >= 0)
		place->pattern = song.order[place->step];
	return !end || repeat;
}


Song
example_song()
{
	struct Row {
		int			key;
		int			volume;
		const char*	pads[4];	// a pattern each
	};
	static const Row kRows[] = {
		{ 36, 118, { "x...x...x...x...", "x...x...x...x.x.",
			"x.....x...x.....", "x...x...x.x.x.xx" } },
		{ 38, 100, { "....x.......x...", "....x.......x...",
			"....x.......x...", "....x.....x.xxxx" } },
		{ 42, 74, { "x.x.x.x.x.x.x.x.", "x.xxx.x.x.xxx.x.",
			"xxxxxxxxxxxxxxxx", "x.x.x.x.x......." } },
		{ 46, 70, { "...............x", ".......x.......x",
			"................", "................" } },
		{ 39, 82, { "................", "............x...",
			"....x.......x..x", "............x..." } },
		{ 45, 92, { "................", "................",
			".........x..x...", "........x..x...." } },
		{ 56, 58, { "................", "...x......x.....",
			"................", "................" } }
	};
	Song song;
	for (const Row& row : kRows) {
		Instrument instrument;
		instrument.key = row.key;
		instrument.volume = row.volume;
		song.instruments.push_back(instrument);
		for (int pattern = 0; pattern < 4; pattern++) {
			for (int pad = 0; pad < kPadsPerBar; pad++) {
				if (row.pads[pattern][pad] == 'x') {
					song.SetPad(song.instruments.size() - 1, pattern, pad,
						true);
				}
			}
		}
	}
	song.order = { 0, 0, 1, 0, 2, 2, 1, 3 };
	return song;
}
