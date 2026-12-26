/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pads, and the squares of the patterns and the song.
 */
#ifndef BEAT_VIEWS_H
#define BEAT_VIEWS_H


#include <View.h>

#include <vector>

#include "PecoBeat.h"


// A row of pads for each instrument. It shows one bar.
class PadView : public BView {
public:
								PadView(const Song* song);

			void				ShowBar(int pattern, int bar);
			// The pad that sounds now, in this bar; -1: none.
			void				SetNow(int pad);
			// Another number of instruments.
			void				UpdateSize();
	virtual	void				FrameResized(float width, float height);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragged);
	virtual	void				MouseUp(BPoint where);
	virtual	bool				GetToolTipAt(BPoint where, BToolTip** _tip);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();

private:
			void				_UpdateScrollBar();
			BRect				_PadFrame(int row, int pad) const;
			BRect				_NameFrame(int row) const;
			BRect				_AddFrame() const;
			BRect				_BarFrame(int bar) const;
			bool				_FindPad(BPoint where, int* row,
									int* pad) const;
			void				_DrawPad(BRect frame, bool on, bool darker,
									bool now);
			void				_DrawLastRow();
			void				_SetPad(int row, int pad, bool first);

			const Song*			fSong;
			int					fPattern;
			int					fBar;
			int					fNow;
			bool				fPainting;
			bool				fPaintOn;
			int					fLastRow;
			int					fLastPad;
};


// Squares with letters beside each other. When there is no room for all of
// them, the chosen one and those beside it are in view.
class StripView : public BView {
public:
			// "plus": a last square that adds one.
								StripView(const char* name, uint32 choose,
									uint32 menu, bool plus);

			void				SetPatterns(const std::vector<int>& patterns,
									int chosen);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				FrameResized(float width, float height);

private:
			int					_Count() const;
			BRect				_Frame(int index) const;
			void				_ScrollTo(float offset);

			std::vector<int>	fPatterns;
			int					fChosen;
			const uint32		fChoose;
			const uint32		fMenu;
			const bool			fPlus;
			float				fOffset;
};

// How wide a strip is with this many squares.
float	strip_width(int count);


#endif	// BEAT_VIEWS_H
