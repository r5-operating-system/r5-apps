/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What ClipUp remembers, and in which order.
 */


#include "Clips.h"

#include <string.h>


static const size_t kLongestTitle = 200;


uint64_t
contents_hash(const void* data, size_t size)
{
	// FNV-1a
	const unsigned char* const bytes = (const unsigned char*)data;
	uint64_t hash = 14695981039346656037ULL;
	for (size_t i = 0; i < size; i++)
		hash = (hash ^ bytes[i]) * 1099511628211ULL;
	return hash;
}


static bool
is_space(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}


std::string
title_of_text(const char* text, size_t length)
{
	size_t start = 0;
	while (start < length && is_space(text[start]))
		start++;
	std::string title;
	for (size_t i = start; i < length; i++) {
		const char c = text[i];
		if (c == '\n' || c == '\r' || c == '\0')
			break;
		if (title.size() >= kLongestTitle && (c & 0xc0) != 0x80)
			break;	// not in the middle of a character
		title += (unsigned char)c < 0x20 ? ' ' : c;
	}
	while (!title.empty() && is_space(title.back()))
		title.pop_back();
	return title;
}


bool
is_link(const char* text, size_t length)
{
	while (length > 0 && is_space(text[length - 1]))
		length--;
	static const char* const kStarts[] = { "http://", "https://", "ftp://",
		"mailto:" };
	bool found = false;
	for (const char* start : kStarts) {
		const size_t size = strlen(start);
		found = found || (length > size && memcmp(text, start, size) == 0);
	}
	for (size_t i = 0; found && i < length; i++)
		found = !is_space(text[i]);
	return found;
}


static std::string
lower_case(const std::string& text)
{
	std::string result(text);
	for (char& c : result) {
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
	}
	return result;
}


uint64_t
Clips::Add(const Clip& clip, bool keepApp, std::vector<uint64_t>* gone)
{
	Clip added(clip);
	for (size_t i = 0; i < fClips.size(); i++) {
		const Clip& old = fClips[i];
		if (old.hash != clip.hash || old.size != clip.size)
			continue;
		added.id = old.id;
		added.pinned = old.pinned || clip.pinned;
		if (keepApp)
			added.app = old.app;
		fClips.erase(fClips.begin() + i);
		break;
	}
	fClips.insert(fClips.begin(), added);
	_Trim(gone);
	return added.id;
}


bool
Clips::Remove(uint64_t id)
{
	for (size_t i = 0; i < fClips.size(); i++) {
		if (fClips[i].id == id) {
			fClips.erase(fClips.begin() + i);
			return true;
		}
	}
	return false;
}


void
Clips::RemoveUnpinned(std::vector<uint64_t>* gone)
{
	for (size_t i = fClips.size(); i-- > 0;) {
		if (!fClips[i].pinned) {
			gone->push_back(fClips[i].id);
			fClips.erase(fClips.begin() + i);
		}
	}
}


bool
Clips::SetPinned(uint64_t id, bool pinned, std::vector<uint64_t>* gone)
{
	for (Clip& clip : fClips) {
		if (clip.id == id) {
			clip.pinned = pinned;
			_Trim(gone);
			return true;
		}
	}
	return false;
}


const Clip*
Clips::Find(uint64_t id) const
{
	const Clip* found = NULL;
	for (const Clip& clip : fClips) {
		if (clip.id == id)
			found = &clip;
	}
	return found;
}


std::vector<ClipRow>
Clips::Rows(const std::string& search, time_t midnight) const
{
	const std::string wanted = lower_case(search);
	std::vector<ClipRow> rows;
	for (int heading = kPinnedHeading; heading <= kEarlierHeading;
			heading++) {
		bool first = true;
		for (size_t i = 0; i < fClips.size(); i++) {
			const Clip& clip = fClips[i];
			const int place = clip.pinned ? kPinnedHeading
				: clip.time >= midnight ? kTodayHeading : kEarlierHeading;
			if (place != heading || (!wanted.empty()
					&& lower_case(clip.title).find(wanted)
						== std::string::npos
					&& lower_case(clip.app).find(wanted)
						== std::string::npos)) {
				continue;
			}
			if (first)
				rows.push_back({ (clip_heading)heading, 0 });
			first = false;
			rows.push_back({ kNoHeading, i });
		}
	}
	return rows;
}


// The latest clip always stays, however large it is.
void
Clips::_Trim(std::vector<uint64_t>* gone)
{
	size_t count = 0;
	size_t bytes = 0;
	for (size_t i = 0; i < fClips.size();) {
		if (!fClips[i].pinned) {
			count++;
			bytes += fClips[i].size;
			if (count > 1 && (count > kMostClips || bytes > kMostBytes)) {
				gone->push_back(fClips[i].id);
				count--;
				bytes -= fClips[i].size;
				fClips.erase(fClips.begin() + i);
				continue;
			}
		}
		i++;
	}
}
