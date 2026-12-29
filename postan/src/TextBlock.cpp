/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Text with links, set in lines of a width.
 */


#include "TextBlock.h"

#include <View.h>

#include <math.h>
#include <string.h>

#include <algorithm>


static inline bool
starts_character(char byte)
{
	return (byte & 0xc0) != 0x80;
}


// Chinese, Japanese and Korean have no spaces between words. From U+2E80 the
// first of the three bytes is 0xe2 0xba or higher.
static bool
breaks_anywhere(const char* text)
{
	const uint8 first = text[0];
	return (first == 0xe2 && (uint8)text[1] >= 0xba)
		|| (first >= 0xe3 && first <= 0xed) || first == 0xef;
}


void
break_lines(const char* text, const std::vector<float>& widths, float width,
	std::vector<int32>* lines)
{
	lines->clear();
	const int32 length = strlen(text);
	int32 start = 0;
	int32 lastBreak = -1;
		// the byte where the next line may start
	size_t character = 0;
	size_t breakCharacter = 0;
	float used = 0;
	int32 at = 0;
	while (at < length) {
		if (text[at] == '\n') {
			lines->push_back(start);
			lines->push_back(at);
			start = ++at;
			character++;
			lastBreak = -1;
			used = 0;
			continue;
		}
		if (at > start && breaks_anywhere(text + at)) {
			lastBreak = at;
			breakCharacter = character;
		}
		const float next = character < widths.size() ? widths[character] : 0;
		if (used + next > width && at > start && text[at] != ' ') {
			if (lastBreak <= start) {
				lastBreak = at;
				breakCharacter = character;
			}
			lines->push_back(start);
			int32 end = lastBreak;
			while (end > start && text[end - 1] == ' ')
				end--;
			lines->push_back(end);
			// again from there, at most the length of one line back
			start = at = lastBreak;
			character = breakCharacter;
			lastBreak = -1;
			used = 0;
			continue;
		}
		used += next;
		const bool space = text[at] == ' ';
		at++;
		while (at < length && !starts_character(text[at]))
			at++;
		character++;
		if (space) {
			lastBreak = at;
			breakCharacter = character;
		}
	}
	if (start < length || (length > 0 && text[length - 1] == '\n')) {
		lines->push_back(start);
		lines->push_back(length);
	}
}


TextBlock::TextBlock()
	:
	fLineHeight(0),
	fAscent(0),
	fCut(false)
{
}


void
TextBlock::SetTo(const char* text, const BFont& font, float width,
	float lineHeight, int32 mostLines)
{
	PostText plain;
	plain.text = text;
	SetTo(plain, font, width, lineHeight, mostLines);
}


void
TextBlock::SetTo(const PostText& text, const BFont& font, float width,
	float lineHeight, int32 mostLines)
{
	fText = text.text;
	fFont = font;
	fLineHeight = lineHeight;
	fCut = false;
	fLines.clear();
	fPieces.clear();
	if (fText.IsEmpty())
		return;
	font_height height;
	font.GetHeight(&height);
	fAscent = roundf((lineHeight - height.ascent - height.descent) / 2
		+ height.ascent);

	const int32 count = fText.CountChars();
	std::vector<float> widths(count, 0.0f);
	font.GetEscapements(fText, count, &widths[0]);
	for (int32 i = 0; i < count; i++)
		widths[i] *= font.Size();
	break_lines(fText, widths, width, &fLines);
	if (mostLines > 0 && fLines.size() > (size_t)mostLines * 2) {
		fLines.resize(mostLines * 2);
		fCut = true;
	}

	// what each line has of the text and of its links
	const char* const bytes = fText.String();
	size_t link = 0;
	size_t character = 0;
	int32 at = 0;
	for (size_t line = 0; line * 2 < fLines.size(); line++) {
		const int32 start = fLines[line * 2];
		const int32 end = fLines[line * 2 + 1];
		for (; at < start; at++) {
			if (starts_character(bytes[at]))
				character++;
		}
		float x = 0;
		while (at < end) {
			while (link < text.links.size() && text.links[link].end <= at)
				link++;
			Piece piece;
			piece.line = line;
			piece.x = x;
			piece.start = at;
			piece.end = end;
			piece.link = -1;
			if (link < text.links.size()) {
				if (text.links[link].start <= at) {
					piece.link = link;
					piece.end = std::min(end, text.links[link].end);
				} else
					piece.end = std::min(end, text.links[link].start);
			}
			piece.width = 0;
			for (; at < piece.end; at++) {
				if (starts_character(bytes[at]))
					piece.width += widths[character++];
			}
			x += piece.width;
			fPieces.push_back(piece);
		}
	}
}


float
TextBlock::Height() const
{
	return fLines.size() / 2 * fLineHeight;
}


void
TextBlock::Draw(BView* view, BPoint leftTop, rgb_color color,
	rgb_color linkColor) const
{
	view->SetFont(&fFont);
	for (size_t i = 0; i < fPieces.size(); i++) {
		const Piece& piece = fPieces[i];
		view->SetHighColor(piece.link >= 0 ? linkColor : color);
		view->DrawString(fText.String() + piece.start,
			piece.end - piece.start, BPoint(leftTop.x + piece.x,
				leftTop.y + piece.line * fLineHeight + fAscent));
	}
	if (fCut && !fPieces.empty()) {
		const Piece& last = fPieces.back();
		view->SetHighColor(color);
		view->DrawString("\xe2\x80\xa6", BPoint(leftTop.x + last.x
			+ last.width, leftTop.y + last.line * fLineHeight + fAscent));
	}
}


int32
TextBlock::LinkAt(BPoint where) const
{
	if (where.x < 0 || where.y < 0 || fLineHeight <= 0)
		return -1;
	const int32 line = (int32)(where.y / fLineHeight);
	for (size_t i = 0; i < fPieces.size(); i++) {
		const Piece& piece = fPieces[i];
		if (piece.line == line && where.x >= piece.x
			&& where.x < piece.x + piece.width) {
			return piece.link;
		}
	}
	return -1;
}
