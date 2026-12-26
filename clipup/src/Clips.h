/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What ClipUp remembers, and in which order.
 */
#ifndef CLIPS_H
#define CLIPS_H


#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include <string>
#include <vector>


// Plain C++, so tests/run.sh can test it on the build computer.

enum clip_kind {
	kTextClip,
	kLinkClip,
	kPictureClip,
	kFilesClip,
	kOtherClip
};

struct Clip {
	uint64_t	id = 0;			// what the app finds the contents with
	uint64_t	hash = 0;		// the same contents, the same hash
	size_t		size = 0;		// of the contents, in bytes
	time_t		time = 0;
	bool		pinned = false;
	clip_kind	kind = kOtherClip;
	std::string	title;
	std::string	app;			// "" when it is not known
};

// A line of the list: a heading, or a clip.
enum clip_heading {
	kNoHeading,
	kPinnedHeading,
	kTodayHeading,
	kEarlierHeading
};

struct ClipRow {
	clip_heading	heading;
	size_t			index;		// in Clips::All(), when it is not a heading
};

uint64_t	contents_hash(const void* data, size_t size);
// The first line with something in it, not longer than a row can show.
std::string	title_of_text(const char* text, size_t length);
bool		is_link(const char* text, size_t length);


class Clips {
public:
	static const size_t			kMostClips = 50;
	static const size_t			kMostBytes = 64 * 1024 * 1024;
		// both for the clips that are not pinned

			// Puts the clip in front. When the same contents are there, that
			// clip comes to the front, stays pinned, and keeps its id; with
			// "keepApp" also the name of its app. Returns the id. The ids
			// that are gone are added to "gone".
			uint64_t			Add(const Clip& clip, bool keepApp,
									std::vector<uint64_t>* gone);
			bool				Remove(uint64_t id);
			// Everything that is not pinned.
			void				RemoveUnpinned(std::vector<uint64_t>* gone);
			bool				SetPinned(uint64_t id, bool pinned,
									std::vector<uint64_t>* gone);
			const Clip*			Find(uint64_t id) const;
			const std::vector<Clip>& All() const { return fClips; }

			// The pinned ones, those since midnight, and the others. With a
			// search text only those that have it in the title or the app.
			std::vector<ClipRow> Rows(const std::string& search,
									time_t midnight) const;

private:
			void				_Trim(std::vector<uint64_t>* gone);

			std::vector<Clip>	fClips;
				// the latest first
};


#endif	// CLIPS_H
