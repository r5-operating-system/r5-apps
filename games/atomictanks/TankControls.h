/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The row under the field: the angle, the power, the weapon, the shield
 * and "Fire".
 */
#ifndef TANK_CONTROLS_H
#define TANK_CONTROLS_H


#include <GroupView.h>
#include <String.h>

#include "TankGame.h"


class BMenuField;
class BSpinner;

namespace BAppearanceKit {
	class BAccentButton;
}


// To the window
enum {
	kMsgAim = 'tkam',
	kMsgWeapon = 'tkwp',
		// "item": int32
	kMsgShield = 'tksh',
		// "item": int32
	kMsgFire = 'tkfr'
};


class TankControls : public BGroupView {
public:
								TankControls();

			// Shows who has the turn; a person can only change it when
			// `enabled`.
			void				Update(const TankGame& game, bool enabled);
			// For kMsgAim: whether a person changed the numbers. They are
			// also sent when Update() sets them.
			bool				GetAim(int32& angle, int32& power,
									bool& typed);
			// Also a number that has no Enter yet
			void				TakeTyped();

private:
			BSpinner*			_AddNumber(const char* name,
									const char* label, int32 most);
			BMenuField*			_AddMenu(const char* name,
									const char* label);
			void				_FillMenu(BMenuField* field,
									const TankGame& game, int first,
									int end, uint32 what, int marked);
	static	void				_SetNumber(BSpinner* spinner, int32& shown,
									int32 number, bool enabled);

			BSpinner*			fAngle;
			BSpinner*			fPower;
			BMenuField*			fWeapon;
			BMenuField*			fShield;
			BAppearanceKit::BAccentButton* fFire;
			int32				fShownAngle;
			int32				fShownPower;
			BString				fStock;
				// that the menus were made for
};


#endif	// TANK_CONTROLS_H
