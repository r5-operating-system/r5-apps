/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The words of Mastodon, in the language of the person. They are data beside
 * the program with a licence of their own (words/README.md).
 */
#ifndef WORDS_H
#define WORDS_H


#include <String.h>

#include <map>


// Reads the languages, the best one last. Call it once, before the first
// window. False when there are no words at all.
bool		load_words(const char* folder);

// The text, or the id when nobody has one.
const char*	word(const char* id);
BString		word_with(const char* id, const char* name, const char* value);
// "{0, plural, ...}"; %name%, too, when "value" is not NULL.
BString		word_count(const char* id, int64 count, const char* name = NULL,
				const char* value = NULL);

// "1,234" or "12K", as the person writes numbers.
BString		short_number(int64 number);
// "now", "5m", "3h", "2d", and a date for longer ago.
BString		short_age(time_t when, time_t now);

typedef std::map<BString, BString> WordMap;
status_t	read_words(const char* path, WordMap* words);


#endif	// WORDS_H
