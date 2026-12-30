/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window for a new game: who plays, how many rounds, the money.
 */
#ifndef SETUP_WINDOW_H
#define SETUP_WINDOW_H


#include <Messenger.h>
#include <Window.h>

#include "TankGame.h"


class BMenuField;
class BSpinner;

namespace BAppearanceKit {
	class BAccentButton;
	class BSegmentedControl;
}


// To the window of the game, with the setup in it
const uint32 kMsgSetup = 'tkst';

void					put_setup(BMessage& message,
							const TankGame::Setup& setup);
// Leaves `setup` as it is when there is no good one in the message.
void					get_setup(const BMessage& message,
							TankGame::Setup& setup);


class SetupWindow : public BWindow {
public:
								SetupWindow(BWindow* game,
									const TankGame::Setup& setup);

	virtual	void				MessageReceived(BMessage* message);

private:
			TankGame::Setup		_Setup() const;
			void				_Update();

			BMessenger			fGame;
			BAppearanceKit::BSegmentedControl*
								fPlayers[TankGame::kMostTanks];
			BSpinner*			fRounds;
			BMenuField*			fMoney;
			BAppearanceKit::BSegmentedControl* fGravity;
			BAppearanceKit::BSegmentedControl* fOrder;
			BAppearanceKit::BAccentButton* fStart;
};


#endif	// SETUP_WINDOW_H
