/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "NewTowerView.h"

#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <SpaceLayoutItem.h>
#include <TextView.h>
#include <TranslationUtils.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <memory>

#include <AccentButton.h>
#include <ChoiceCard.h>
#include <OverlayScrollView.h>
#include <TextField.h>
#include <Themes.h>

#include "Panel.h"
#include "PictureLoader.h"
#include "PlayTexts.h"
#include "SettingRows.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NewTowerView"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BChoiceCard;
using BAppearanceKit::BOverlayScrollView;
using BAppearanceKit::BTextField;


enum {
	kMsgNameChanged = 'nmch',
	kMsgBegin = 'begn'
};

static const float kWidth = 794;		// with a font of 12
static const float kBetween = 11;


// #pragma mark - NewTowerView


NewTowerView::NewTowerView()
	:
	BGroupView(B_VERTICAL, 0)
{
	fPage = new BGroupView(B_VERTICAL, 0);
	fScroll = new BOverlayScrollView("page", fPage, 0, false, true,
		B_NO_BORDER);
	fName = new BTextField("name");
	fName->SetPlaceholder(B_TRANSLATE("Name of the tower"));
	fName->SetModificationMessage(new BMessage(kMsgNameChanged));
	fName->TextView()->SetMaxBytes(60);
	fName->TextView()->DisallowChar('/');
	fPage->GroupLayout()->AddView(fName);

	static const char* const kPictures[kSites] = { "places/city",
		"places/coast", "places/mountains", "places/island",
		"places/desert" };
	fRows[0] = _AddCards(B_TRANSLATE("Place"));
	PictureLoader loader;
	for (int i = 0; i < kSites; i++) {
		BChoiceCard* const card = new BChoiceCard("place",
			site_name((Site)i), site_note((Site)i));
		card->SetShowsMarker(false);
		const std::unique_ptr<BBitmap> picture(BTranslationUtils
			::GetBitmapFile(loader.PathOf(kPictures[i]).Path()));
		if (picture != NULL && picture->InitCheck() == B_OK)
			card->SetPicture(picture.get());
		fRows[0]->GroupLayout()->AddView(card);
		fSites.push_back(card);
	}
	fRows[1] = _AddCards(B_TRANSLATE_COMMENT("Game", "how it is played"));
	for (int i = 0; i < kGameKinds; i++) {
		BChoiceCard* const card = new BChoiceCard("game",
			game_name((GameKind)i), game_note((GameKind)i));
		card->SetShowsMarker(false);
		fRows[1]->GroupLayout()->AddView(card);
		fGames.push_back(card);
	}

	fTasks = new SwitchRow(B_TRANSLATE("Assignments"),
		B_TRANSLATE("Small goals with a reward"));
	fGuide = new SwitchRow(B_TRANSLATE("Help at the start"),
		B_TRANSLATE("Six short steps"));
	fPage->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(12));
	fPage->GroupLayout()->AddView(fTasks);
	fPage->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(5));
	fPage->GroupLayout()->AddView(fGuide);

	fCancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(kMsgNewTowerClose));
	fBegin = new BAccentButton("begin", B_TRANSLATE("Start building"),
		new BMessage(kMsgBegin));
	BGroupView* const buttons = new BGroupView(B_HORIZONTAL, 8);
	buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->GroupLayout()->AddView(fCancel);
	buttons->GroupLayout()->AddView(fBegin);
	GroupLayout()->AddView(fScroll);
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(12));
	GroupLayout()->AddView(buttons);
	SetSizes();
}


BGroupView*
NewTowerView::_AddCards(const char* title)
{
	GlassLabel* const label = new GlassLabel(title);
	label->SetFont(be_bold_font);
	fPage->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(12));
	fPage->GroupLayout()->AddView(label);
	fPage->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(6));
	BGroupView* const row = new BGroupView(B_HORIZONTAL, kBetween);
	fPage->GroupLayout()->AddView(row);
	return row;
}


// All as high as the highest of them
void
NewTowerView::_FitCards(const Cards& cards, float wide, float gap)
{
	const int count = cards.size();
	const float width = floorf((wide - (count - 1) * gap) / count);
	float high = 0;
	for (BChoiceCard* const card : cards) {
		card->SetExplicitSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
		float wanted = 0;
		card->GetHeightForWidth(width - 1, NULL, NULL, &wanted);
		high = std::max(high, wanted);
	}
	// What is left goes to the first ones: together they fill the row.
	int left = (int)(wide - (count - 1) * gap - count * width);
	for (BChoiceCard* const card : cards) {
		card->SetExplicitSize(BSize(width - (left > 0 ? 0 : 1), high));
		left--;
	}
}


void
NewTowerView::SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kBetween * unit);
	const float card = floorf((std::min(fMost, roundf(kWidth * unit))
		- (kSites - 1) * gap) / kSites);
	const float wide = card * kSites + (kSites - 1) * gap;
	for (BGroupView* const row : fRows)
		row->GroupLayout()->SetSpacing(gap);
	_FitCards(fSites, wide, gap);
	// Fewer cards, over the same width
	_FitCards(fGames, wide, gap);
	fName->SetExplicitMinSize(BSize(wide - 1, B_SIZE_UNSET));
	fName->SetExplicitMaxSize(BSize(wide - 1, B_SIZE_UNSET));
	fTasks->SetSizes(wide);
	fGuide->SetSizes(wide);
	fWide = wide;
	// The blue button is as high as the plain one beside it.
	fBegin->SetExplicitSize(BSize(B_SIZE_UNSET,
		fCancel->PreferredSize().height));
}


// As high as fits in this: then the page scrolls, with room for the bar, and
// the buttons below it are always there.
void
NewTowerView::SetRoom(BSize most)
{
	const float unit = be_plain_font->Size() / 12;
	// With large text the cards are narrower than they would like to be.
	const float wide = floorf(most.width) + 1 - roundf(12 * unit);
	if (wide != fMost) {
		fMost = wide;
		SetSizes();
	}
	fPage->GroupLayout()->SetInsets(0, 0, 0, 0);
	const float wanted = wanted_size(fPage).height;
	const float rest = fCancel->PreferredSize().height + 1 + 12
		+ GroupLayout()->Spacing() * 2;
	const float high = std::max(60.0f, std::min(wanted, most.height - rest));
	const float bar = high < wanted ? roundf(12 * unit) : 0;
	fPage->GroupLayout()->SetInsets(0, 0, bar, 0);
	fScroll->SetExplicitSize(BSize(fWide - 1 + bar, high));
}


void
NewTowerView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fName->SetTarget(this);
	fBegin->SetTarget(this);
	fCancel->SetTarget(Window());
}


void
NewTowerView::Start(const BString& name, bool tasks, bool guide)
{
	fName->SetText(name);
	fSites[kCitySite]->SetValue(B_CONTROL_ON);
	fGames[kNormalGame]->SetValue(B_CONTROL_ON);
	fTasks->SetValue(tasks ? B_CONTROL_ON : B_CONTROL_OFF);
	fGuide->SetValue(guide ? B_CONTROL_ON : B_CONTROL_OFF);
	fBegin->SetEnabled(true);
}


int
NewTowerView::_Chosen(const Cards& cards)
{
	for (size_t i = 0; i < cards.size(); i++) {
		if (cards[i]->Value() == B_CONTROL_ON)
			return i;
	}
	return 0;
}


void
NewTowerView::Create()
{
	BString name(fName->Text());
	name.Trim();
	if (name.IsEmpty())
		return;
	BMessage message(kMsgCreateTower);
	message.AddString("name", name);
	message.AddInt32("site", _Chosen(fSites));
	message.AddInt32("game", _Chosen(fGames));
	message.AddBool("tasks", fTasks->Value() == B_CONTROL_ON);
	message.AddBool("guide", fGuide->Value() == B_CONTROL_ON);
	Window()->PostMessage(&message);
}


void
NewTowerView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgNameChanged:
			fBegin->SetEnabled(!BString(fName->Text()).Trim().IsEmpty());
			break;

		case kMsgBegin:
			Create();
			break;

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}
