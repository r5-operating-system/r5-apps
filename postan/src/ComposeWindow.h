/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of a new post, or of one that is changed.
 */
#ifndef COMPOSE_WINDOW_H
#define COMPOSE_WINDOW_H


#include <Messenger.h>
#include <Window.h>

#include "ComposeView.h"
#include "Pictures.h"


class BMenuItem;

namespace BAppearanceKit {
	class BChromeMenuBar;
	class BChromeView;
	class BToolButton;
}


class IconMenuField;


class ComposeWindow : public BWindow {
public:
	// Copies: the main window goes on with its own.
								ComposeWindow(BWindow* main,
									const std::vector<AccountRef>& accounts,
									const AccountRef& account);

			ComposeView*		View() const { return fView; }
	// An edit, a quote and a post that is written again stay at their
	// account.
			void				KeepAccount();

	virtual	void				Show();
	virtual	void				MenusBeginning();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				ScreenChanged(BRect frame,
									color_space space);
	virtual	bool				QuitRequested();

private:
			void				_ShowAccount();
			void				_UpdateIcons();

			BMessenger			fMain;
			std::vector<AccountRef> fAccounts;
			AccountRef			fAccount;
			ComposeView*		fView;
			IconMenuField*		fAccountField;
			BAppearanceKit::BChromeMenuBar* fMenuBar;
			BAppearanceKit::BChromeView* fToolBar;
			BAppearanceKit::BToolButton* fImageButton;
			BAppearanceKit::BToolButton* fWarningButton;
			BMenuItem*			fWarningItem;
			BMenuItem*			fUndo;
			BMenuItem*			fRedo;
			bool				fAsking;
			bool				fDiscard;
			Pictures			fPictures;
};


#endif	// COMPOSE_WINDOW_H
