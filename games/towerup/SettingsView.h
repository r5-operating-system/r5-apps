/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The settings: four pages with rows, and one for a currency of one's own.
 * A choice counts at once.
 */
#ifndef SETTINGS_VIEW_H
#define SETTINGS_VIEW_H


#include <GroupView.h>

#include <vector>

#include "Preferences.h"


class BButton;
class BCardLayout;
class GlassLabel;
class MenuRow;
class PanelChoice;
class SliderRow;
class SwitchRow;

namespace BAppearanceKit {
	class BAccentButton;
	class BTextField;
}


enum {
	kMsgPreferences = 'pref',		// current_preferences() are others
	kMsgSettingsClose = 'secl',
	kMsgShowKeys = 'shky'
};


class SettingsView : public BGroupView {
public:
								SettingsView();

			void				SetSizes();
			// What is chosen now
			void				Refresh();
			// The page beside this one
			void				Turn(int step);
			// Enter and Esc on the page of the currency; false elsewhere
			bool				End(bool uses);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
	enum RowKind {
		kSwitch,
		kSlider,
		kMenu
	};
	struct Choice {
		const char*	label;
		int			value;
	};
	struct Row {
		int			page;
		int			column;
		int			Preferences::*member;
		SwitchRow*	turns;
		SliderRow*	slides;
		MenuRow*	menu;
	};

			BGroupView*			_AddPage(int columns);
			void				_AddRow(int page, int column, RowKind kind,
									const char* title,
									int Preferences::*member,
									const Choice* choices = NULL,
									int count = 0);
			void				_MakeOwnPage();
			void				_ShowPage(int page);
			void				_ShowSum();
			void				_Tell();

			PanelChoice*		fTabs;
			BCardLayout*		fPages;
			BCardLayout*		fBottoms;
			std::vector<BGroupView*> fColumns[4];
			std::vector<Row>	fRows;
			MenuRow*			fCurrency;
			BGroupView*			fKeysRow;
			BButton*			fKeys;
			BButton*			fDefaults;
			BGroupView*			fOwnRows[2];
			BAppearanceKit::BTextField* fSign;
			BAppearanceKit::BTextField* fRate;
			MenuRow*			fPlace;
			GlassLabel*			fSum;
			BButton*			fCancel;
			BAppearanceKit::BAccentButton* fUse;
			int					fPage;
			int					fAfter;		// on the page of the currency
};


#endif	// SETTINGS_VIEW_H
