/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The text of a post, read from its HTML. Only the short list of tags that
 * Mastodon documents means something here; of any other tag the text is kept,
 * and of a script or a style nothing.
 */
#ifndef POST_TEXT_H
#define POST_TEXT_H


#include <String.h>

#include <vector>


enum link_kind {
	LINK_WEB,
	LINK_PERSON,
	LINK_TAG
};


struct TextLink {
	int32		start;
	int32		end;
		// bytes in the text
	link_kind	kind;
	BString		address;
		// checked with is_web_address()
};


struct PostText {
	BString					text;
	std::vector<TextLink>	links;

	void					SetTo(const char* html, bool hideQuoteLine = false);
		// Never fails: what cannot be read is left out. hideQuoteLine leaves
		// out the "RE: ..." for programs that do not show the quoted post.
};


#endif	// POST_TEXT_H
