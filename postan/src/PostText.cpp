/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Reads the HTML of a post. It goes through the text once, does not call
 * itself, and keeps no more than kDeepest open spans.
 */


#include "PostText.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "Checks.h"


static const size_t kLongestHtml = 256 * 1024;
static const size_t kLongestText = 64 * 1024;
static const size_t kMostLinks = 500;
static const int32 kDeepest = 64;


namespace {


struct Tag {
	char		name[12];
	bool		closes;
	BString		address;
	BString		classes;
};


class Reader {
public:
								Reader(PostText& result, bool hideQuoteLine);

			void				Read(const char* html, size_t length);

private:
			const char*			_ReadTag(const char* at, const char* end,
									Tag* tag);
			void				_Handle(const Tag& tag);
			const char*			_ReadEntity(const char* at, const char* end);
			void				_Add(const char* bytes, size_t length);
			void				_Break(int32 lines);
			void				_EndLink();
			void				_Flush();

			PostText&			fResult;
			const bool			fHideQuoteLine;
			BString				fPart;
			int32				fLength;
				// of the text, with what is in fPart
			int32				fBreaks;
				// line ends that are due before the next text
			bool				fSpace;
			bool				fItem;
			bool				fPre;
			bool				fInQuoteLine;
			bool				fLinkOpen;
			TextLink			fLink;
			enum span { SPAN_PLAIN, SPAN_HIDDEN, SPAN_CUT };
			span				fSpans[kDeepest];
			int32				fSpanCount;
			int32				fDeeper;
			int32				fHidden;
			BString				fSkip;
				// the tag whose text is not for people
};


}	// namespace


Reader::Reader(PostText& result, bool hideQuoteLine)
	:
	fResult(result),
	fHideQuoteLine(hideQuoteLine),
	fLength(0),
	fBreaks(0),
	fSpace(false),
	fItem(false),
	fPre(false),
	fInQuoteLine(false),
	fLinkOpen(false),
	fLink(),
	fSpans(),
	fSpanCount(0),
	fDeeper(0),
	fHidden(0)
{
}


void
Reader::Read(const char* html, size_t length)
{
	const char* const end = html + length;
	while (html < end) {
		if (*html == '<') {
			if (end - html >= 4 && strncmp(html, "<!--", 4) == 0) {
				const char* const close = strstr(html + 4, "-->");
				html = close != NULL && close < end ? close + 3 : end;
				continue;
			}
			Tag tag;
			const char* const after = _ReadTag(html, end, &tag);
			if (after != NULL) {
				html = after;
				_Handle(tag);
				continue;
			}
			// a "<" that starts no tag is text
		} else if (*html == '&') {
			const char* const after = _ReadEntity(html, end);
			if (after != NULL) {
				html = after;
				continue;
			}
		} else if (!fPre && (*html == ' ' || *html == '\n' || *html == '\t'
				|| *html == '\r')) {
			_Add(" ", 1);
			html++;
			continue;
		}
		size_t run = 1;
		while (html + run < end && strchr("<& \n\t\r", html[run]) == NULL)
			run++;
		_Add(html, run);
		html += run;
	}
	_EndLink();
	_Flush();
}


// Returns where the text goes on, or NULL when this is not a tag. A tag that
// has no end takes the rest: it cannot be told what was meant to be text.
const char*
Reader::_ReadTag(const char* at, const char* end, Tag* tag)
{
	at++;
	tag->closes = at < end && *at == '/';
	if (tag->closes)
		at++;
	if (at == end || !(isalpha((unsigned char)*at) || *at == '!' || *at == '?'))
		return NULL;
	size_t length = 0;
	while (at < end && (isalnum((unsigned char)*at) || *at == '!'
			|| *at == '?' || *at == '-')) {
		if (length < sizeof(tag->name) - 1)
			tag->name[length++] = tolower((unsigned char)*at);
		at++;
	}
	tag->name[length] = '\0';
	while (at < end && *at != '>') {
		if (isspace((unsigned char)*at) || *at == '/') {
			at++;
			continue;
		}
		const char* const name = at;
		while (at < end && *at != '=' && *at != '>' && *at != '/'
			&& !isspace((unsigned char)*at)) {
			at++;
		}
		const size_t nameLength = at - name;
		if (nameLength == 0) {
			at++;
			continue;
		}
		while (at < end && isspace((unsigned char)*at))
			at++;
		if (at == end || *at != '=')
			continue;
		at++;
		while (at < end && isspace((unsigned char)*at))
			at++;
		if (at == end)
			break;
		const char* value = at;
		size_t valueLength;
		if (*at == '"' || *at == '\'') {
			value = at + 1;
			const char* const close = static_cast<const char*>(
				memchr(value, *at, end - value));
			valueLength = (close != NULL ? close : end) - value;
			at = close != NULL ? close + 1 : end;
		} else {
			while (at < end && *at != '>' && !isspace((unsigned char)*at))
				at++;
			valueLength = at - value;
		}
		if (nameLength == 4 && strncasecmp(name, "href", 4) == 0
			&& valueLength <= 4096) {
			tag->address.SetTo(value, valueLength);
		} else if (nameLength == 5 && strncasecmp(name, "class", 5) == 0
			&& valueLength <= 1024) {
			tag->classes.SetTo(value, valueLength);
		}
	}
	return at < end ? at + 1 : end;
}


static bool
has_class(const BString& classes, const char* name)
{
	BString all(" ");
	all << classes << ' ';
	BString one(" ");
	one << name << ' ';
	return all.FindFirst(one) >= 0;
}


void
Reader::_Handle(const Tag& tag)
{
	const char* const name = tag.name;
	if (!fSkip.IsEmpty()) {
		if (tag.closes && fSkip == name)
			fSkip.Truncate(0);
		return;
	}
	if (strcmp(name, "script") == 0 || strcmp(name, "style") == 0
		|| strcmp(name, "title") == 0 || strcmp(name, "template") == 0
		|| strcmp(name, "noscript") == 0 || strcmp(name, "iframe") == 0
		|| strcmp(name, "textarea") == 0) {
		if (!tag.closes)
			fSkip = name;
	} else if (strcmp(name, "p") == 0 || strcmp(name, "blockquote") == 0
		|| strcmp(name, "ul") == 0 || strcmp(name, "ol") == 0
		|| (name[0] == 'h' && name[1] >= '1' && name[1] <= '6'
			&& name[2] == '\0')) {
		_Break(2);
		if (name[0] == 'p') {
			fInQuoteLine = !tag.closes && fHideQuoteLine
				&& has_class(tag.classes, "quote-inline");
		}
	} else if (strcmp(name, "pre") == 0) {
		_Break(2);
		fPre = !tag.closes;
	} else if (strcmp(name, "div") == 0) {
		_Break(1);
	} else if (strcmp(name, "br") == 0) {
		// two in a row are an empty line
		if (fLength > 0 && fBreaks < 2)
			fBreaks++;
		fSpace = false;
	} else if (strcmp(name, "li") == 0) {
		_Break(1);
		fItem = !tag.closes;
	} else if (strcmp(name, "a") == 0) {
		_EndLink();
		if (tag.closes)
			return;
		// an address is text with entities, too
		BString address(tag.address);
		address.ReplaceAll("&amp;", "&");
		address.ReplaceAll("&#38;", "&");
		if (!is_web_address(address)
			|| fResult.links.size() >= kMostLinks) {
			return;
		}
		fLinkOpen = true;
		fLink.start = -1;
		fLink.address = address;
		fLink.kind = has_class(tag.classes, "hashtag") ? LINK_TAG
			: has_class(tag.classes, "mention") ? LINK_PERSON : LINK_WEB;
	} else if (strcmp(name, "span") == 0) {
		if (!tag.closes) {
			if (fSpanCount == kDeepest) {
				fDeeper++;
				return;
			}
			const span kind = has_class(tag.classes, "invisible")
				? SPAN_HIDDEN
				: has_class(tag.classes, "ellipsis") ? SPAN_CUT : SPAN_PLAIN;
			fSpans[fSpanCount++] = kind;
			if (kind == SPAN_HIDDEN)
				fHidden++;
		} else if (fDeeper > 0) {
			fDeeper--;
		} else if (fSpanCount > 0) {
			const span kind = fSpans[--fSpanCount];
			if (kind == SPAN_HIDDEN)
				fHidden--;
			else if (kind == SPAN_CUT)
				_Add("\xe2\x80\xa6", 3);
		}
	}
}


const char*
Reader::_ReadEntity(const char* at, const char* end)
{
	const char* close = at + 1;
	while (close < end && close - at < 12 && *close != ';')
		close++;
	if (close >= end || *close != ';')
		return NULL;
	const BString name(at + 1, close - at - 1);
	uint32 code = 0;
	if (name[0] == '#') {
		const bool hex = name[1] == 'x' || name[1] == 'X';
		const char* const digits = name.String() + (hex ? 2 : 1);
		char* after;
		if (!isxdigit((unsigned char)digits[0]))
			return NULL;
		const unsigned long value = strtoul(digits, &after, hex ? 16 : 10);
		if (*after != '\0')
			return NULL;
		if (value > 0x10ffff || (value >= 0xd800 && value < 0xe000)
			|| value == 0) {
			return close + 1;
		}
		code = value;
	} else {
		static const struct {
			const char*	name;
			uint32		code;
		} kNames[] = { { "amp", '&' }, { "lt", '<' }, { "gt", '>' },
			{ "quot", '"' }, { "apos", '\'' }, { "nbsp", 0xa0 },
			{ "hellip", 0x2026 }, { "ndash", 0x2013 }, { "mdash", 0x2014 },
			{ "lsquo", 0x2018 }, { "rsquo", 0x2019 }, { "ldquo", 0x201c },
			{ "rdquo", 0x201d }, { "bull", 0x2022 }, { "euro", 0x20ac },
			{ "copy", 0xa9 }, { "shy", 0xad } };
		for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); i++) {
			if (name == kNames[i].name)
				code = kNames[i].code;
		}
		if (code == 0)
			return NULL;
	}
	char bytes[4];
	size_t length;
	if (code < 0x80) {
		bytes[0] = code;
		length = 1;
	} else if (code < 0x800) {
		bytes[0] = 0xc0 | code >> 6;
		bytes[1] = 0x80 | (code & 0x3f);
		length = 2;
	} else if (code < 0x10000) {
		bytes[0] = 0xe0 | code >> 12;
		bytes[1] = 0x80 | (code >> 6 & 0x3f);
		bytes[2] = 0x80 | (code & 0x3f);
		length = 3;
	} else {
		bytes[0] = 0xf0 | code >> 18;
		bytes[1] = 0x80 | (code >> 12 & 0x3f);
		bytes[2] = 0x80 | (code >> 6 & 0x3f);
		bytes[3] = 0x80 | (code & 0x3f);
		length = 4;
	}
	_Add(bytes, length);
	return close + 1;
}


void
Reader::_Add(const char* bytes, size_t length)
{
	if (fHidden > 0 || !fSkip.IsEmpty() || fInQuoteLine)
		return;
	if (length == 1 && *bytes == ' ' && !fPre) {
		// one space between two words, and none at the start of a line
		fSpace = fLength > 0 && fBreaks == 0;
		return;
	}
	if ((size_t)fLength >= kLongestText)
		return;
	// what is not valid is gone before the places of the links are counted
	const BString text = clean_text(BString(bytes, length),
		kLongestText - fLength);
	if (text.IsEmpty())
		return;
	BString before;
	if (fLength > 0)
		before.Append('\n', fBreaks);
	fBreaks = 0;
	if (fItem) {
		before << "\xe2\x80\xa2 ";
		fItem = false;
	} else if (fSpace)
		before << ' ';
	fSpace = false;
	fPart << before;
	fLength += before.Length();
	if (fLinkOpen && fLink.start < 0)
		fLink.start = fLength;
	fPart << text;
	fLength += text.Length();
	if (fPart.Length() > 1024)
		_Flush();
}


void
Reader::_Break(int32 lines)
{
	fSpace = false;
	if (fLength > 0 && fBreaks < lines)
		fBreaks = lines;
}


void
Reader::_EndLink()
{
	if (fLinkOpen && fLink.start >= 0 && fLength > fLink.start) {
		fLink.end = fLength;
		fResult.links.push_back(fLink);
	}
	fLinkOpen = false;
}


void
Reader::_Flush()
{
	fResult.text << fPart;
	fPart.Truncate(0);
}


void
PostText::SetTo(const char* html, bool hideQuoteLine)
{
	text.Truncate(0);
	links.clear();
	if (html == NULL)
		return;
	Reader(*this, hideQuoteLine).Read(html, strnlen(html, kLongestHtml));
	// A mark on a link does not say who it is; its text does.
	for (size_t i = 0; i < links.size(); i++) {
		const char first = text[links[i].start];
		if (links[i].kind == LINK_WEB && first == '#')
			links[i].kind = LINK_TAG;
		else if (links[i].kind == LINK_PERSON && first != '@')
			links[i].kind = LINK_WEB;
		else if (links[i].kind == LINK_TAG && first != '#')
			links[i].kind = LINK_WEB;
	}
}
