/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Signing in: the server, the page of that server in the browser, and the
 * code when the browser cannot come back by itself.
 */
#ifndef SIGN_IN_WINDOW_H
#define SIGN_IN_WINDOW_H


#include "AppParts.h"
#include "Icons.h"


class BButton;
class BStringView;
class BarberPole;

namespace BAppearanceKit {
	class BIconView;
	class BAccentButton;
	class BNote;
	class BTextField;
}

namespace BOnlineKit {
	class BServerSignInRequest;
}


class SignInWindow : public SideWindow {
public:
	// "account" and its server to sign in again; both NULL for a new one.
								SignInWindow(BWindow* main,
									const char* account = NULL,
									const char* server = NULL);
	virtual						~SignInWindow();

	virtual	void				MessageReceived(BMessage* message);

private:
			enum state { STATE_SERVER, STATE_BROWSER, STATE_CODE };

			void				_Show(state state);
			void				_Start();
			void				_Stop();
			void				_Ended(status_t status, const char* account);
			void				_ShowError(const char* text);

			BString				fAccount;
			BString				fServer;
			state				fState;
			int32				fTry;
				// an answer of an earlier one is not looked at
			BOnlineKit::BServerSignInRequest* fRequest;
			BAppearanceKit::BIconView* fIcon;
			BStringView*		fTitle;
			BStringView*		fSubtitle;
			BStringView*		fLabel;
			BAppearanceKit::BTextField* fField;
			BarberPole*			fPole;
			BStringView*		fHint;
			BAppearanceKit::BNote* fError;
			BButton*			fLeft;
			BButton*			fCancel;
			BButton*			fAgain;
			BAppearanceKit::BAccentButton* fLogin;
};


#endif	// SIGN_IN_WINDOW_H
