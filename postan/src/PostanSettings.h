/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The settings of Postan.
 */
#ifndef POSTAN_SETTINGS_WINDOW_H
#define POSTAN_SETTINGS_WINDOW_H


#include <Messenger.h>

#include <SettingsWindow.h>

#include "Postan.h"


class BCheckBox;
class BGroupView;


class SettingsWindow : public BAppearanceKit::BSettingsWindow {
public:
	// Brings the one that is open to the front.
	static	void				Open(const BMessenger& main,
									const Settings& settings);

	// Another window changed something: the one that is open shows it.
	static	void				Changed(const Settings& settings);

	virtual						~SettingsWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Revert();
	virtual	void				Defaults();
	virtual	void				PageSelected(const char* id);
	virtual	BBitmap*			PageIcon(const char* id, float side);

private:
								SettingsWindow(const BMessenger& main,
									const Settings& settings);

			BView*				_CheckPage(const char* page);
			void				_FillAccounts();
			void				_Show();
			void				_Changed();
			void				_UpdateButtons();

			BMessenger			fMain;
			Settings			fSettings;
			Settings			fOriginal;
			BGroupView*			fAccounts;
			BCheckBox*			fBoxes[10];
};


#endif	// POSTAN_SETTINGS_WINDOW_H
