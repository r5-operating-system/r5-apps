/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads the words of Mastodon: a name, a tab and the text on each line.
 */


#include "Words.h"

#include <File.h>
#include <LocaleRoster.h>
#include <Message.h>
#include <NumberFormat.h>
#include <Path.h>
#include <StringFormat.h>

#include <R5UI.h>

#include <stdio.h>
#include <string.h>


static const off_t kLargestFile = 1024 * 1024;

static WordMap sWords;


status_t
read_words(const char* path, WordMap* words)
{
	BFile file(path, B_READ_ONLY);
	status_t status = file.InitCheck();
	off_t size = 0;
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status != B_OK)
		return status;
	if (size > kLargestFile)
		return B_BAD_DATA;
	BString text;
	char* const buffer = text.LockBuffer(size + 1);
	if (buffer == NULL)
		return B_NO_MEMORY;
	const ssize_t bytes = file.Read(buffer, size);
	buffer[bytes > 0 ? bytes : 0] = '\0';
	text.UnlockBuffer();
	if (bytes != size)
		return bytes < 0 ? bytes : B_IO_ERROR;
	for (const char* line = text.String(); *line != '\0';) {
		const size_t length = strcspn(line, "\n");
		const size_t name = strcspn(line, "\t\n");
		if (line[0] != '#' && name > 0 && name + 1 < length) {
			(*words)[BString(line, name)] = BString(line + name + 1,
				length - name - 1);
		}
		line += length;
		if (*line == '\n')
			line++;
	}
	return B_OK;
}


static bool
load_language(const char* folder, const char* language)
{
	BString path(folder);
	path << '/' << language << ".words";
	return read_words(path, &sWords) == B_OK;
}


bool
load_words(const char* folder)
{
	bool found = load_language(folder, "en");
	BMessage languages;
	BString language;
	if (BLocaleRoster::Default()->GetPreferredLanguages(&languages) != B_OK
		|| languages.FindString("language", &language) != B_OK
		|| language.IsEmpty() || language.FindFirst('/') >= 0) {
		return found;
	}
	// "pt_BR" is "pt-BR" there; first the language itself, then the country's
	language.ReplaceAll('_', '-');
	BString base(language);
	const int32 dash = base.FindFirst('-');
	if (dash > 0)
		base.Truncate(dash);
	if (base == "nb")
		base = "no";
	else if (base == "zh")
		base = language.IFindFirst("Hant") >= 0 ? "zh-TW" : "zh-CN";
	else if (base == "pt")
		base = "pt-PT";
	found |= load_language(folder, base);
	if (dash > 0)
		found |= load_language(folder, language);
	return found;
}


const char*
word(const char* id)
{
	const WordMap::const_iterator found = sWords.find(id);
	return found != sWords.end() ? found->second.String() : id;
}


BString
word_with(const char* id, const char* name, const char* value)
{
	BString text(word(id));
	BString key;
	key << '%' << name << '%';
	text.ReplaceFirst(key, value);
	return text;
}


BString
word_count(const char* id, int64 count, const char* name, const char* value)
{
	BString text;
	if (BStringFormat(word(id)).Format(text, count) != B_OK) {
		text = "";
		text << count;
		return text;
	}
	text.ReplaceAll("%counter%", short_number(count));
	// last: what a person is called is no pattern
	if (name != NULL && value != NULL) {
		BString key;
		key << '%' << name << '%';
		text.ReplaceFirst(key, value);
	}
	return text;
}


BString
short_number(int64 number)
{
	BNumberFormat format;
	BString text;
	const char* unit = "";
	double value = number;
	if (number >= 1000000) {
		value /= 1000000;
		unit = "M";
	} else if (number >= 10000) {
		value /= 1000;
		unit = "K";
	}
	if (unit[0] == '\0' || value >= 100)
		format.Format(text, (int32)value);
	else {
		format.SetPrecision(1);
		format.Format(text, (int32)(value * 10) / 10.0);
	}
	text << unit;
	return text;
}


BString
short_age(time_t when, time_t now)
{
	if (when == 0)
		return "";
	const int64 seconds = now - when;
	BString number;
	if (seconds < 60)
		return word("now");
	if (seconds < 3600) {
		number << seconds / 60;
		return word_with("minutes", "number", number);
	}
	if (seconds < 86400) {
		number << seconds / 3600;
		return word_with("hours", "number", number);
	}
	if (seconds < 7 * 86400) {
		number << seconds / 86400;
		return word_with("days", "number", number);
	}
	BString text;
	r5_recent_date_string(when, false, &text);
	return text;
}
