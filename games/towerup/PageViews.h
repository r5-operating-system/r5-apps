/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the pages at the right are made of besides lines and buttons: people
 * in a list, the steps of a story, reviews and assignments.
 */
#ifndef PAGE_VIEWS_H
#define PAGE_VIEWS_H


#include <Control.h>
#include <String.h>

#include <memory>

#include "IconButton.h"
#include "World.h"


class BBitmap;


// How wide a page is
float			page_width();
// The text on lines of at most `width`
BString			wrapped_text(const char* text, float width,
					const BFont* font = NULL);
// Yellow, dark enough to read on a light panel


// Something in a list, or a card, that can be chosen: a click or Space sends
// the message, a double click or Enter too, with "open".
class PageItem : public BControl {
public:
								PageItem(const char* name,
									BMessage* message);

	virtual	void				AttachedToWindow();
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus);
	virtual	void				SetValue(int32 value);

protected:
			void				DrawFocus(float radius);

private:
			void				_Send(bool opens);
};


// Someone in a list: a portrait and two lines
class PersonRow : public PageItem {
public:
								PersonRow(int look, const BString& name,
									const BString& note, BMessage* message);
	virtual						~PersonRow();

			int					Look() const { return fLook; }
			float				PortraitSide() const;
			void				SetPortrait(BBitmap* bitmap);
				// it takes the bitmap
			void				SetNote(const BString& note);

	virtual	void				Draw(BRect updateRect);

private:
			int					fLook;
			BString				fName;
			BString				fNote;
			std::unique_ptr<BBitmap> fPortrait;
};


// One of a few, with two lines
class ChoiceRow : public PageItem {
public:
								ChoiceRow(const BString& name,
									const BString& note, BMessage* message);

	virtual	void				Draw(BRect updateRect);

private:
			BString				fName;
			BString				fNote;
};


// The picture of an interior; the one that is chosen has a blue line round it.
class StyleTile : public PageItem {
public:
								StyleTile(int look, BMessage* message);
	virtual						~StyleTile();

	static	BSize				TileSize();
	static	float				Gap();
			int					Look() const { return fLook; }
			void				SetPicture(BBitmap* bitmap);
				// it takes the bitmap

	virtual	void				Draw(BRect updateRect);

private:
			int					fLook;
			std::unique_ptr<BBitmap> fPicture;
};


// A step of a story: done, now, or later
class StepView : public BView {
public:
								StepView(const char* name, const char* text,
									int state);
				// 1 done, 0 now, -1 later

	virtual	void				Draw(BRect updateRect);

private:
			BString				fTitle;
			BString				fText;
			int					fState;
};


// Stars, what was said, and by whom
class ReviewView : public BView {
public:
								ReviewView(int stars, const char* text,
									const char* name);

	virtual	void				Draw(BRect updateRect);

private:
			int					fStars;
			BString				fText;
			BString				fName;
};


// An assignment: what it is, how far it is, and what it brings
class TaskCard : public PageItem {
public:
								TaskCard(const Task& task,
									BMessage* message);
	virtual						~TaskCard();

			void				SetTask(const Task& task);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);

private:
			void				_MakePicture();
			BString				_Text() const;

			Task				fTask;
			BString				fWrapped;
			std::unique_ptr<BBitmap> fPicture;
			float				fScale;
};


#endif	// PAGE_VIEWS_H
