/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Text with links, set in lines of a width.
 */
#ifndef TEXT_BLOCK_H
#define TEXT_BLOCK_H


#include <Font.h>
#include <Point.h>
#include <String.h>

#include <vector>

#include "PostText.h"


class BView;


// Where the lines break: pairs of the first byte and the byte after the last
// one. "widths" has one for each character of the text.
void		break_lines(const char* text, const std::vector<float>& widths,
				float width, std::vector<int32>* lines);


class TextBlock {
public:
								TextBlock();

			void				SetTo(const PostText& text,
									const BFont& font, float width,
									float lineHeight, int32 mostLines = 0);
			void				SetTo(const char* text, const BFont& font,
									float width, float lineHeight,
									int32 mostLines = 0);

			float				Height() const;
			bool				IsEmpty() const
									{ return fLines.empty(); }
			void				Draw(BView* view, BPoint leftTop,
									rgb_color color, rgb_color linkColor)
									const;
			int32				LinkAt(BPoint where) const;
				// the index of the link, or -1; from the left top

private:
			struct Piece {
				int32			line;
				float			x;
				float			width;
				int32			start;
				int32			end;
				int32			link;
			};

			BString				fText;
			BFont				fFont;
			float				fLineHeight;
			float				fAscent;
			std::vector<int32>	fLines;
			std::vector<Piece>	fPieces;
			bool				fCut;
};


#endif	// TEXT_BLOCK_H
