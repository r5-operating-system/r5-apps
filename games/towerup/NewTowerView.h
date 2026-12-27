/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the player chooses before a new tower: its name, the place, the game,
 * and whether there are assignments and an explanation.
 */
#ifndef NEW_TOWER_VIEW_H
#define NEW_TOWER_VIEW_H


#include <Control.h>
#include <GroupView.h>
#include <String.h>

#include <vector>


class BButton;

namespace BAppearanceKit {
	class BAccentButton;
	class BChoiceCard;
	class BTextField;
}


enum {
	// "name", "site", "game", "tasks", "guide"
	kMsgCreateTower = 'crtw',
	kMsgNewTowerClose = 'nwcl'
};


// A title, a line below it, and a switch at the right
class SwitchRow : public BControl {
public:
								SwitchRow(const char* title,
									const char* note);

			void				SetSizes(float width);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MakeFocus(bool focus);

private:
			void				_Turn();

			BString				fTitle;
			BString				fNote;
};


class NewTowerView : public BGroupView {
public:
								NewTowerView();

			void				SetSizes();
			// What there is for it on the screen
			void				SetRoom(BSize most);
			// Everything as it is offered for a tower with this name
			void				Start(const BString& name, bool tasks,
									bool guide);
			// Sends kMsgCreateTower
			void				Create();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
			typedef std::vector<BAppearanceKit::BChoiceCard*> Cards;

			BGroupView*			_AddCards(const char* title);
			void				_FitCards(const Cards& cards, float width);
	static	int					_Chosen(const Cards& cards);

			BAppearanceKit::BTextField* fName;
			BGroupView*			fPage;		// scrolls
			BView*				fScroll;
			float				fWide;
			BGroupView*			fRows[2];
			Cards				fSites;
			Cards				fGames;
			SwitchRow*			fTasks;
			SwitchRow*			fGuide;
			BButton*			fCancel;
			BAppearanceKit::BAccentButton* fBegin;
};


#endif	// NEW_TOWER_VIEW_H
