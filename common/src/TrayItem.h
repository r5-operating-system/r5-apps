/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The part of an app that sits in the Deskbar.
 */
#ifndef TRAY_ITEM_H
#define TRAY_ITEM_H


#include <View.h>

#include <R5UI.h>


class BMessageRunner;
class BPopUpMenu;


// Lives in Deskbar, which makes it again after every sign in. An app derives
// its item from this one, with its own Instantiate(), and gives it the name
// of that class and the signature of the file it is in.
class TrayItem : public BView {
public:
								TrayItem(BRect frame, const char* name,
									const char* className,
									const char* signature,
									bigtime_t interval);
								TrayItem(BMessage* archive,
									const char* className,
									const char* signature,
									bigtime_t interval);
	virtual						~TrayItem();

	virtual	status_t			Archive(BMessage* archive,
									bool deep = true) const;
	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MessageReceived(BMessage* message);

protected:
	// The symbol, in a field of 24 by 24 with a pen of 2 wide.
	virtual	void				DrawSymbol() = 0;
	virtual	void				FillMenu(BPopUpMenu* menu) = 0;
	// A click with the main button. The menu, when it is not overridden.
	virtual	void				Clicked(BPoint where);
	// At once, and after every interval.
	virtual	void				Tick() = 0;

			void				ShowMenu(BPoint where);

private:
								TrayItem(const TrayItem&);
			TrayItem&			operator=(const TrayItem&);

			const char*			fClassName;
			const char*			fSignature;
			bigtime_t			fInterval;
			r5_tray_look		fLook;
			BMessageRunner*		fRunner;
};


#endif	// TRAY_ITEM_H
