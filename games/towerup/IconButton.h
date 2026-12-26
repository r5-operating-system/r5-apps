/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A button on glass, with one of Haiku's icons or a short name. On, it is
 * filled with the accent color.
 */
#ifndef ICON_BUTTON_H
#define ICON_BUTTON_H


#include <Control.h>

#include <memory>


class BBitmap;


// The resources of Icons.rdef
enum IconName {
	kNoIcon = 0,
	kIconPeople = 201,
	kIconCalculator,
	kIconLetter
};


class IconButton : public BControl {
public:
								IconButton(IconName icon, float side,
									const char* label, BMessage* message);
	virtual						~IconButton();

			// It stays on after a click, until the next.
			void				SetToggle(bool toggle);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MessageReceived(BMessage* message);
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();

private:
			void				_MakePicture();

			IconName			fIcon;
			float				fSide;
			std::unique_ptr<BBitmap> fPicture;
			float				fScale;
			bool				fToggles;
			bool				fInside;
			bool				fPressed;
};


#endif	// ICON_BUTTON_H
