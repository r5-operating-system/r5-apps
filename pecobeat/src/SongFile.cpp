/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads and writes the songs.
 */


#include <File.h>
#include <Message.h>
#include <Mime.h>
#include <NodeInfo.h>

#include <algorithm>

#include "AppParts.h"
#include "PecoBeat.h"


// The names and values of PecoBeat 1.0.
static const uint32 kSongWhat = 'peco';
static const uint32 kPartWhat = 'part';
static const uint32 kRowWhat = 'row';
static const char* const kSongMark = "pecobeat";
static const float kSongVersion = 1;
static const int kMostInstruments = 128;


status_t
read_song(const char* path, Song* song)
{
	BMessage saved;
	const status_t status = read_message(path, &saved);
	if (status != B_OK)
		return status;
	if (saved.what != kSongWhat
		|| BString(saved.GetString("signature", "")) != kSongMark
		|| saved.GetFloat("version", 0) != kSongVersion) {
		return B_BAD_TYPE;
	}
	Song read;
	read.speed = std::max(kSlowest, std::min(kFastest,
		(int)saved.GetInt32("speed", read.speed)));
	read.volume = std::max(0, std::min(kLoudest,
		(int)saved.GetInt32("velocity", read.volume)));
	int32 pattern;
	for (int32 i = 0; i < kLongestSong
			&& saved.FindInt32("playlist", i, &pattern) == B_OK; i++) {
		if (pattern >= 0 && pattern < kPatternCount)
			read.order.push_back(pattern);
	}
	BMessage part;
	for (int32 i = 0; i < kPatternCount
			&& saved.FindMessage("part", i, &part) == B_OK; i++) {
		BMessage row;
		for (int32 j = 0; j < kMostInstruments
				&& part.FindMessage("row", j, &row) == B_OK; j++) {
			if (j >= (int32)read.instruments.size())
				read.instruments.emplace_back();
			Instrument& instrument = read.instruments[j];
			int16 key;
			int32 volume;
			if (row.FindInt16("key", &key) == B_OK)
				instrument.key = key;
			if (row.FindInt32("velocity", &volume) == B_OK) {
				instrument.volume = std::max(0,
					std::min(kLoudest, (int)volume));
			}
			int8 note;
			for (int32 k = 0; k < kTicksPerPattern
					&& row.FindInt8("note", k, &note) == B_OK; k++) {
				if (note == kNoteOn || note == kNoteOff)
					instrument.SetNote(i, k, note);
			}
		}
	}
	for (int i = 0; i < kPatternCount; i++) {
		// A pattern of PecoBeat 1.0 always has four bars.
		const bool used = !read.IsPatternEmpty(i)
			|| std::find(read.order.begin(), read.order.end(), i)
				!= read.order.end();
		const int32 bars = saved.GetInt32("bars", i, used ? kMostBars : 1);
		read.bars[i] = std::max(1, std::min(kMostBars, (int)bars));
	}
	*song = read;
	return B_OK;
}


status_t
write_song(const char* path, const Song& song)
{
	BMessage saved(kSongWhat);
	saved.AddString("signature", kSongMark);
	saved.AddFloat("version", kSongVersion);
	saved.AddInt32("speed", song.speed);
	saved.AddInt32("velocity", song.volume);
	for (const int pattern : song.order)
		saved.AddInt32("playlist", pattern);
	for (int i = 0; i < kPatternCount; i++) {
		saved.AddInt32("bars", song.bars[i]);
		BMessage part(kPartWhat);
		for (const Instrument& instrument : song.instruments) {
			BMessage row(kRowWhat);
			if (i == 0) {
				row.AddInt16("key", instrument.key);
				row.AddInt32("velocity", instrument.volume);
			}
			for (int k = 0; k < kTicksPerPattern; k++)
				row.AddInt8("note", instrument.Note(i, k));
			part.AddMessage("row", &row);
		}
		saved.AddMessage("part", &part);
	}
	const status_t status = write_message(path, saved);
	if (status != B_OK)
		return status;
	BNode file(path);
	return BNodeInfo(&file).SetType(kSongType);
}


void
install_song_type()
{
	BMimeType type(kSongType);
	if (type.IsInstalled())
		return;
	type.Install();
	type.SetShortDescription("PecoBeat song");
	type.SetPreferredApp(kSignature);
}
