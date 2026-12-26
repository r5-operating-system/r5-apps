/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the parts of PecoBeat share.
 */
#ifndef PECO_BEAT_H
#define PECO_BEAT_H


#include <String.h>

#include "Beat.h"


class BMenu;
class BMessage;

static const char* const kSignature = "application/x-vnd.pecora-pecobeat";
static const char* const kSongType = "application/x-pecobeat-song";

enum {
	kMsgPad = 'bpad',		// "instrument", "pad", "on", "first"
	kMsgHear = 'bher',		// "instrument"
	kMsgInstrumentMenu = 'bimn',	// "instrument", "where"
	kMsgAddMenu = 'badm',	// "where"
	kMsgBar = 'bbar',		// "index"
	kMsgPattern = 'bptn',	// "index"
	kMsgPatternMenu = 'bpmn',	// "index", "where"
	kMsgStep = 'bstp',		// "index"; after the last one: a new one
	kMsgStepMenu = 'bsmn'	// "index", "where"
};


// SongFile.cpp: the same file as PecoBeat 1.0 had, with the number of bars of
// each pattern added.
status_t	read_song(const char* path, Song* song);
status_t	write_song(const char* path, const Song& song);
// So that Tracker opens a song with PecoBeat.
void		install_song_type();

// Drums.cpp
BString		drum_name(int key);
// Every drum, in groups. The message gets "key".
void		add_drums(BMenu* menu, const BMessage& message, int marked);


inline char
pattern_letter(int pattern)
{
	return 'A' + pattern;
}


#endif	// PECO_BEAT_H
