/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A song of PecoBeat: instruments, patterns, and the order of the patterns.
 */
#ifndef BEAT_H
#define BEAT_H


#include <stdint.h>

#include <string>
#include <vector>


// Plain C++, so tests/run.sh can test it on the build computer.

// PecoBeat 1.0 has patterns of four bars, with 16 ticks to a beat. R5's shows
// a pad for every four ticks, but keeps every tick, so that an old song sounds
// as it did.
static const int kPatternCount = 12;
static const int kPadsPerBar = 16;
static const int kTicksPerPad = 4;
static const int kTicksPerBar = kPadsPerBar * kTicksPerPad;
static const int kMostBars = 4;
static const int kTicksPerPattern = kTicksPerBar * kMostBars;
static const int kLongestSong = 64;
static const int kFirstKey = 35;
static const int kLastKey = 81;
	// the drums of General MIDI
static const int kSlowest = 40;
static const int kFastest = 300;
static const int kLoudest = 127;

enum beat_note {
	kNoNote = 0,
	kNoteOn = 1,
	kNoteOff = 2		// PecoBeat 1.0: stops the sound
};

struct Instrument {
	int						key = kFirstKey;
	int						volume = 100;		// to kLoudest
	std::vector<int8_t>		notes = std::vector<int8_t>(
								kPatternCount * kTicksPerPattern, kNoNote);

	int8_t		Note(int pattern, int tick) const
					{ return notes[pattern * kTicksPerPattern + tick]; }
	void		SetNote(int pattern, int tick, int8_t note)
					{ notes[pattern * kTicksPerPattern + tick] = note; }
};

struct Song {
	int						speed = 120;		// beats in a minute
	int						volume = kLoudest;
	std::vector<Instrument>	instruments;
	std::vector<int>		order;				// of the patterns
	int						bars[kPatternCount];

				Song();

	bool		IsPadOn(int instrument, int pattern, int pad) const;
	void		SetPad(int instrument, int pattern, int pad, bool on);
	bool		IsPatternEmpty(int pattern) const;
	void		ClearPattern(int pattern);
	void		CopyPattern(int from, int to);
	// The last one with something in it, or in the order; -1: none.
	int			LastPattern() const;
};

// The song that a new window starts with.
Song			example_song();


// Where the music is.
struct BeatPlace {
	int			step = -1;		// in the order of the song; -1: only a pattern
	int			pattern = 0;
	int			tick = 0;
};

// The next tick. A pattern on its own starts again. False at the end of the
// song, when it does not repeat; then "place" is at the start.
bool			next_tick(const Song& song, bool repeat, BeatPlace* place);


#endif	// BEAT_H
