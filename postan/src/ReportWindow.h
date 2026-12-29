/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Tells the people of the server about a post or a person.
 */
#ifndef REPORT_WINDOW_H
#define REPORT_WINDOW_H


#include "AppParts.h"
#include "Client.h"
#include "Courier.h"


class BCheckBox;
class BRadioButton;
class BTextView;

namespace BAppearanceKit {
	class BAccentButton;
	class BNote;
}


class ReportWindow : public SideWindow {
public:
	// "post" may be NULL.
								ReportWindow(BWindow* main,
									const BString& account,
									const BString& server,
									const PersonRef& person,
									const PostRef& post);

	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Send();

			BString				fAccount;
			BString				fPerson;
			BString				fPost;
			BRadioButton*		fReasons[3];
			BTextView*			fComment;
			BCheckBox*			fForward;
			BAppearanceKit::BNote* fError;
			BAppearanceKit::BAccentButton* fSend;
			Courier				fCourier;
};


#endif	// REPORT_WINDOW_H
