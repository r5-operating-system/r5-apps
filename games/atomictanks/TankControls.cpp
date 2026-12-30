/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The row under the field.
 */


#include "TankControls.h"

#include <Catalog.h>
#include <GroupLayout.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <Spinner.h>
#include <StringView.h>
#include <Window.h>

#include <math.h>
#include <stdlib.h>

#include <algorithm>

#include <AccentButton.h>

#include "TankTexts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TankControls"


using BAppearanceKit::BAccentButton;


namespace {


const float kSpacing = 14;


BStringView*
make_label(const char* text)
{
	BStringView* view = new BStringView("label", text);
	BFont font(be_plain_font);
	font.SetSize(roundf(be_plain_font->Size() * 0.9f));
	view->SetFont(&font);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_BOTTOM));
	return view;
}


BString
with_count(int item, int count)
{
	BString text(item_name(item));
	if (item != 0)
		text << " (" << count << ")";
	return text;
}


}	// namespace


TankControls::TankControls()
	:
	BGroupView("controls", B_HORIZONTAL, kSpacing),
	fShownAngle(0),
	fShownPower(0)
{
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fAngle = _AddNumber("angle", B_TRANSLATE("Angle"), 180);
	fPower = _AddNumber("power", B_TRANSLATE("Power"),
		TankGame::kMostPower);
	fWeapon = _AddMenu("weapon", B_TRANSLATE("Weapon"));
	fShield = _AddMenu("shield", B_TRANSLATE("Shield"));
	fFire = new BAccentButton("fire", B_TRANSLATE_COMMENT("Fire",
		"The button that shoots"), new BMessage(kMsgFire));
	fFire->SetExplicitAlignment(BAlignment(B_ALIGN_RIGHT, B_ALIGN_BOTTOM));
	GroupLayout()->AddView(fFire);
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
}


BSpinner*
TankControls::_AddNumber(const char* name, const char* label, int32 most)
{
	BSpinner* spinner = new BSpinner(name, NULL, new BMessage(kMsgAim));
	spinner->SetRange(0, most);
	BGroupView* column = new BGroupView(B_VERTICAL, 2);
	column->GroupLayout()->AddView(make_label(label));
	column->GroupLayout()->AddView(spinner);
	GroupLayout()->AddView(column);
	return spinner;
}


BMenuField*
TankControls::_AddMenu(const char* name, const char* label)
{
	BMenuField* field = new BMenuField(name, NULL,
		new BPopUpMenu(name, false, false));
	// As wide as the longest name, so that the row stays as it is
	float width = 0;
	for (int i = 0; i < TankGame::kParachute; i++) {
		width = std::max(width, be_plain_font->StringWidth(
			with_count(i, 88)));
	}
	field->SetExplicitSize(BSize(ceilf(width + 3 * be_plain_font->Size()),
		B_SIZE_UNSET));
	BGroupView* column = new BGroupView(B_VERTICAL, 2);
	column->GroupLayout()->AddView(make_label(label));
	column->GroupLayout()->AddView(field);
	GroupLayout()->AddView(column);
	return field;
}


/*static*/ void
TankControls::_SetNumber(BSpinner* spinner, int32& shown, int32 number,
	bool enabled)
{
	if (spinner->IsEnabled() == enabled && spinner->Value() == number
		&& shown == number)
		return;
	spinner->SetEnabled(enabled);
	shown = number;
	spinner->SetValue(number);
}


void
TankControls::_FillMenu(BMenuField* field, const TankGame& game, int first,
	int end, uint32 what, int marked)
{
	BMenu* menu = field->Menu();
	menu->RemoveItems(0, menu->CountItems(), true);
	for (int i = first; i < end; i++) {
		if (!game.Has(game.Turn(), i))
			continue;
		BMessage* message = new BMessage(what);
		message->AddInt32("item", i - first);
		BMenuItem* item = new BMenuItem(with_count(i,
			game.TankAt(game.Turn()).stock[i]), message);
		item->SetMarked(i == marked);
		menu->AddItem(item);
	}
	menu->SetTargetForItems(Window());
}


void
TankControls::Update(const TankGame& game, bool enabled)
{
	const TankGame::Tank& tank = game.TankAt(game.Turn());
	_SetNumber(fAngle, fShownAngle, tank.angle, enabled);
	_SetNumber(fPower, fShownPower, tank.power, enabled);

	const int up = tank.shield == TankGame::kNobody ? (int)TankGame::kNobody
		: TankGame::kWeaponCount + tank.shield;
	BString stock;
	stock << game.Turn() << " " << tank.weapon << " " << up;
	for (int i = 0; i < TankGame::kItemCount; i++)
		stock << " " << tank.stock[i];
	if (stock != fStock) {
		fStock = stock;
		_FillMenu(fWeapon, game, 0, TankGame::kWeaponCount, kMsgWeapon,
			tank.weapon);
		_FillMenu(fShield, game, TankGame::kWeaponCount,
			TankGame::kParachute, kMsgShield, up);
	}
	fWeapon->MenuItem()->SetLabel(with_count(tank.weapon,
		tank.stock[tank.weapon]));
	BString shield(B_TRANSLATE_COMMENT("None", "No shield is up"));
	if (up != TankGame::kNobody) {
		shield = B_TRANSLATE_COMMENT("%name%: %left% of %all%",
			"A shield and how much of it is left");
		shield.ReplaceFirst("%name%", item_name(up));
		shield.ReplaceFirst("%left%", BString() << tank.strength);
		shield.ReplaceFirst("%all%", BString()
			<< TankGame::ShieldAt(tank.shield).strength);
	}
	fShield->MenuItem()->SetLabel(shield);
	fWeapon->SetEnabled(enabled);
	fShield->SetEnabled(enabled && fShield->Menu()->CountItems() > 0);
	fFire->SetEnabled(enabled);
}


bool
TankControls::GetAim(int32& angle, int32& power, bool& typed)
{
	angle = fAngle->Value();
	power = fPower->Value();
	if (angle == fShownAngle && power == fShownPower)
		return false;
	typed = abs(angle - fShownAngle) > 1 || abs(power - fShownPower) > 1;
	fShownAngle = angle;
	fShownPower = power;
	return true;
}


void
TankControls::TakeTyped()
{
	fAngle->SetValueFromText();
	fPower->SetValueFromText();
}
