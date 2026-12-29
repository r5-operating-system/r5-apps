/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What comes from a server is not to be trusted: every text, id and address
 * goes through one of these first.
 */
#ifndef CHECKS_H
#define CHECKS_H


#include <String.h>

#include <vector>


// The id of a post, a person and so on. It becomes part of an address, so
// nothing but letters, digits, "-" and "_", 64 at most.
bool		is_id(const char* id);

// Newer than, equal to or older than: greater than, equal to or less than 0.
// Ids are numbers of any length, or texts of one length that sort by time.
int			compare_ids(const BString& a, const BString& b);

// At most "limit" bytes of valid UTF-8, without control characters and
// without the marks that turn the direction of a text round. A line has
// spaces in place of line ends.
BString		clean_line(const char* text, size_t limit);
BString		clean_text(const char* text, size_t limit);

// An address that a person may open: http or https, a host, and no name or
// password in it.
bool		is_web_address(const char* address);
// The host of such an address, or "".
BString		web_host(const char* address);

// An address that a picture is loaded from without asking: https, a host with
// a name, and not one in the person's own network by its look. A server on
// this computer ("server" is then its address) may send its own pictures.
bool		is_picture_address(const char* address, const char* server);

// "text" as a part of a path or a query.
BString		encode_address_part(const char* text);

// The links, people and hashtags in a text that somebody writes, as pairs of
// the first byte and the byte after the last one.
struct WrittenPart {
	int32		start;
	int32		end;
	char		kind;
		// '@', '#', or 'h' for an address
};

std::vector<WrittenPart> find_parts(const BString& text);

// How long the server says a post is: an address counts as "linkLength", and
// of a person on another server only the name counts.
int32		count_characters(const BString& text, int32 linkLength);


#endif	// CHECKS_H
