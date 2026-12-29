/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Checks of what a server sends.
 */


#include "Checks.h"

#include <ctype.h>
#include <string.h>


static const size_t kLongestId = 64;
static const size_t kLongestAddress = 2048;


bool
is_id(const char* id)
{
	if (id == NULL || id[0] == '\0')
		return false;
	size_t length = 0;
	for (; id[length] != '\0'; length++) {
		const unsigned char c = id[length];
		if (length == kLongestId || (!isalnum(c) && c != '-' && c != '_')
			|| c >= 0x80) {
			return false;
		}
	}
	return true;
}


int
compare_ids(const BString& a, const BString& b)
{
	if (a.Length() != b.Length())
		return a.Length() < b.Length() ? -1 : 1;
	return strcmp(a.String(), b.String());
}


// How many bytes the character at "text" has, 0 when it is not valid UTF-8.
// "_code" is the character.
static size_t
read_character(const char* text, uint32* _code)
{
	const uint8* const bytes = reinterpret_cast<const uint8*>(text);
	if (bytes[0] < 0x80) {
		*_code = bytes[0];
		return 1;
	}
	size_t length;
	uint32 code;
	uint32 lowest;
	if ((bytes[0] & 0xe0) == 0xc0) {
		length = 2;
		code = bytes[0] & 0x1f;
		lowest = 0x80;
	} else if ((bytes[0] & 0xf0) == 0xe0) {
		length = 3;
		code = bytes[0] & 0x0f;
		lowest = 0x800;
	} else if ((bytes[0] & 0xf8) == 0xf0) {
		length = 4;
		code = bytes[0] & 0x07;
		lowest = 0x10000;
	} else
		return 0;
	for (size_t i = 1; i < length; i++) {
		// the 0 at the end of the text stops this as well
		if ((bytes[i] & 0xc0) != 0x80)
			return 0;
		code = code << 6 | (bytes[i] & 0x3f);
	}
	if (code < lowest || code > 0x10ffff || (code >= 0xd800 && code < 0xe000))
		return 0;
	*_code = code;
	return length;
}


static BString
clean(const char* text, size_t limit, bool keepLines)
{
	BString result;
	if (text == NULL)
		return result;
	BString part;
	for (size_t used = 0; *text != '\0';) {
		uint32 code;
		const size_t length = read_character(text, &code);
		if (length == 0) {
			text++;
			continue;
		}
		if (used + length > limit)
			break;
		// Marks that change the direction of the text can make "gpj.exe"
		// look like something else.
		const bool turns = (code >= 0x202a && code <= 0x202e)
			|| (code >= 0x2066 && code <= 0x2069);
		if (code == '\n' && keepLines)
			part << '\n';
		else if (code == '\n' || code == '\t' || code == '\r')
			part << ' ';
		else if (code >= 0x20 && (code < 0x7f || code >= 0xa0) && !turns)
			part.Append(text, length);
		else {
			text += length;
			continue;
		}
		used += length;
		text += length;
		if (part.Length() > 1024) {
			result << part;
			part.Truncate(0);
		}
	}
	result << part;
	return result;
}


BString
clean_line(const char* text, size_t limit)
{
	BString line = clean(text, limit, false);
	line.Trim();
	return line;
}


BString
clean_text(const char* text, size_t limit)
{
	return clean(text, limit, true);
}


// #pragma mark - addresses


BString
web_host(const char* address)
{
	if (address == NULL || strlen(address) > kLongestAddress)
		return "";
	const char* start;
	if (strncasecmp(address, "https://", 8) == 0)
		start = address + 8;
	else if (strncasecmp(address, "http://", 7) == 0)
		start = address + 7;
	else
		return "";
	for (const char* c = address; *c != '\0'; c++) {
		// "\\" counts as "/" in some browsers and not in others
		if ((unsigned char)*c <= 0x20 || (unsigned char)*c == 0x7f
			|| *c == '\\') {
			return "";
		}
	}
	const size_t length = strcspn(start, "/?#");
	BString host(start, length);
	if (host.FindFirst('@') >= 0)
		return "";
	if (!host.StartsWith("[")) {
		const int32 colon = host.FindFirst(':');
		if (colon >= 0) {
			for (const char* c = host.String() + colon + 1; *c != '\0'; c++) {
				if (!isdigit((unsigned char)*c))
					return "";
			}
			host.Truncate(colon);
		}
	}
	return host.ToLower();
}


bool
is_web_address(const char* address)
{
	return !web_host(address).IsEmpty();
}


bool
is_picture_address(const char* address, const char* server)
{
	const BString host = web_host(address);
	if (host.IsEmpty())
		return false;
	if (server != NULL && strncmp(server, "http://", 7) == 0) {
		// only the kit's own test server has such an address
		const size_t length = strlen(server);
		if (strncmp(address, server, length) == 0 && address[length] == '/')
			return true;
	}
	if (strncasecmp(address, "https://", 8) != 0 || host.StartsWith("["))
		return false;
	const int32 dot = host.FindLast('.');
	if (dot <= 0 || dot == host.Length() - 1)
		return false;
	// a number as the last part is an address and not a name
	const char* const last = host.String() + dot + 1;
	return !isdigit((unsigned char)last[0]) && strcmp(last, "local") != 0
		&& strcmp(last, "localhost") != 0 && strcmp(last, "internal") != 0
		&& strcmp(last, "home") != 0 && strcmp(last, "lan") != 0;
}


BString
encode_address_part(const char* text)
{
	static const char kDigits[] = "0123456789ABCDEF";
	BString result;
	for (; *text != '\0'; text++) {
		const unsigned char c = *text;
		if (c < 0x80 && (isalnum(c) || strchr("-_.~", c) != NULL))
			result << (char)c;
		else
			result << '%' << kDigits[c >> 4] << kDigits[c & 15];
	}
	return result;
}


// #pragma mark - what somebody writes


static inline bool
is_word(char c)
{
	return (unsigned char)c >= 0x80 || isalnum((unsigned char)c) || c == '_';
}


std::vector<WrittenPart>
find_parts(const BString& text)
{
	std::vector<WrittenPart> parts;
	const char* const bytes = text.String();
	const int32 length = text.Length();
	for (int32 i = 0; i < length;) {
		const bool starts = i == 0 || !is_word(bytes[i - 1]);
		int32 end = i;
		char kind = 0;
		if (starts && (strncasecmp(bytes + i, "https://", 8) == 0
				|| strncasecmp(bytes + i, "http://", 7) == 0)) {
			end = i + strcspn(bytes + i, " \t\r\n<>\"");
			// what ends the sentence is not in the address
			while (end > i && strchr(".,;:!?'", bytes[end - 1]) != NULL)
				end--;
			if (bytes[end - 1] == ')'
				&& memchr(bytes + i, '(', end - i) == NULL) {
				end--;
			}
			const BString host = web_host(BString(bytes + i, end - i));
			if (host.FindFirst('.') > 0)
				kind = 'h';
		} else if (starts && (i == 0 || bytes[i - 1] != '/')
			&& (bytes[i] == '@' || bytes[i] == '#')) {
			end = i + 1;
			bool letter = false;
			if (bytes[i] == '#') {
				for (; end < length && is_word(bytes[end]); end++)
					letter |= !isdigit((unsigned char)bytes[end]);
			} else {
				while (end < length && (is_word(bytes[end])
						|| ((bytes[end] == '.' || bytes[end] == '-')
							&& end + 1 < length && is_word(bytes[end + 1])))
					&& (unsigned char)bytes[end] < 0x80) {
					end++;
				}
				letter = end > i + 1;
				if (letter && end + 1 < length && bytes[end] == '@'
					&& is_word(bytes[end + 1])) {
					end++;
					while (end < length && (is_word(bytes[end])
							|| ((bytes[end] == '.' || bytes[end] == '-')
								&& end + 1 < length
								&& is_word(bytes[end + 1])))) {
						end++;
					}
				}
			}
			if (letter)
				kind = bytes[i];
		}
		if (kind == 0 || end <= i) {
			i++;
			continue;
		}
		const WrittenPart part = { i, end, kind };
		parts.push_back(part);
		i = end;
	}
	return parts;
}


int32
count_characters(const BString& text, int32 linkLength)
{
	int32 count = text.CountChars();
	const std::vector<WrittenPart> parts = find_parts(text);
	for (size_t i = 0; i < parts.size(); i++) {
		const BString part(text.String() + parts[i].start,
			parts[i].end - parts[i].start);
		if (parts[i].kind == 'h')
			count += linkLength - part.CountChars();
		else if (parts[i].kind == '@') {
			const int32 at = part.FindFirst('@', 1);
			if (at > 0)
				count -= BString(part.String() + at).CountChars();
		}
	}
	return count;
}
