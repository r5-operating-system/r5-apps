/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Small parts of the windows of Postan.
 */
#ifndef WINDOW_PARTS_H
#define WINDOW_PARTS_H


#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <View.h>

#include "Icons.h"
#include "Pictures.h"


class BStringView;


// A menu item with an icon, and a second, smaller line if there is one.
class IconMenuItem : public BMenuItem {
public:
								IconMenuItem(const char* label,
									BMessage* message, icon_id icon,
									const char* hint = NULL,
									char shortcut = 0);
								IconMenuItem(BMenu* menu);

			void				SetIcon(icon_id icon);
			void				SetPicture(const PictureRef& picture);
				// in place of the icon

protected:
	virtual	void				GetContentSize(float* width, float* height);
	virtual	void				DrawContent();

private:
			icon_id				fIcon;
			PictureRef			fPicture;
			BString				fHint;
};


// A menu field that shows an icon before the label. Menu() of BMenuField does
// not know the menu that is in here.
class IconMenuField : public BMenuField {
public:
								IconMenuField(const char* name,
									const char* label, BMenu* menu);
	virtual						~IconMenuField();

			BMenu*				Choices() const { return fChoices; }
			void				Set(const char* label, icon_id icon,
									const PictureRef& picture = PictureRef());

private:
			BMenu*				fChoices;
			IconMenuItem*		fItem;
			BMenuItem*			fUnused;
};


class IconView : public BView {
public:
								IconView(icon_id icon, float side);

			void				SetIcon(icon_id icon);
	virtual	void				Draw(BRect updateRect);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			icon_id				fIcon;
			float				fSide;
};


// One pixel, in the colour of the lines between the parts of a window.
class LineView : public BView {
public:
								LineView(orientation direction);

	virtual	void				Draw(BRect updateRect);
};


void			show_view(BView* view, bool show);

// The items of the menu go to the view that has the focus. BTextView has one
// message for undo and redo: which of them it is, UndoState() tells.
void			target_focus(BMenu* menu, BWindow* window);

// A line of text that may be shorter than its text, and never makes the
// window wider.

BStringView*	make_label(const char* name, const char* text);

// Opens an http or https address in the browser; nothing else is opened.
void			open_address(const BString& address);
void			copy_text(const BString& text);


#endif	// WINDOW_PARTS_H
