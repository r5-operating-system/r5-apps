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
#include <R5UI.h>
#include <TextField.h>
#include <Themes.h>

#include "Panel.h"
#include "PictureLoader.h"
#include "PlayTexts.h"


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


// #pragma mark - SwitchRow


SwitchRow::SwitchRow(const char* title, const char* note)
	:
	BControl("switch", title, NULL, B_WILL_DRAW | B_NAVIGABLE),
	fTitle(title),
	fNote(note)
{
}


void
SwitchRow::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
SwitchRow::SetSizes(float width)
{
	font_height height;
	be_plain_font->GetHeight(&height);
	SetExplicitSize(BSize(width - 1,
		2 * ceilf(height.ascent + height.descent + height.leading) + 3));
}


void
SwitchRow::Draw(BRect updateRect)
{
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	font_height height;
	be_plain_font->GetHeight(&height);
	const float line = ceilf(height.ascent + height.descent + height.leading);
	SetDrawingMode(B_OP_OVER);
	SetFont(be_bold_font);
	SetHighColor(panel_text_color());
	DrawString(fTitle, BPoint(0, 2 + ceilf(height.ascent)));
	SetFont(be_plain_font);
	SetHighColor(quiet_text_color());
	DrawString(fNote, BPoint(0, 2 + line + ceilf(height.ascent)));

	// Round in every theme: the knob slides.
	const float wide = roundf(34 * unit);
	const float high = roundf(20 * unit);
	BRect track(0, 0, wide - 1, high - 1);
	track.OffsetTo(bounds.right - wide - 2,
		floorf((bounds.Height() + 1 - high) / 2));
	const bool on = Value() == B_CONTROL_ON;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	rgb_color ground = on ? panel_accent_color() : panel_text_color();
	if (!on)
		ground.alpha = 110;
	SetHighColor(ground);
	r5_fill_round_rect(this, track, high / 2, high / 2);
	const float edge = roundf(2 * unit);
	const float side = high - 2 * edge;
	BRect knob(0, 0, side - 1, side - 1);
	knob.OffsetTo(on ? track.right - edge - side + 1 : track.left + edge,
		track.top + edge);
	SetHighColor(on ? r5_label_color_on(panel_accent_color())
		: make_color(255, 255, 255));
	r5_fill_ellipse(this, knob);
	SetDrawingMode(B_OP_COPY);
	if (IsFocus())
		draw_ring(this, track.InsetByCopy(-3, -3), high / 2 + 3);
}


void
SwitchRow::MouseDown(BPoint where)
{
	_Turn();
}


void
SwitchRow::KeyDown(const char* bytes, int32 count)
{
	if (bytes[0] == B_SPACE || bytes[0] == B_ENTER)
		_Turn();
	else
		BControl::KeyDown(bytes, count);
}


void
SwitchRow::MakeFocus(bool focus)
{
	BControl::MakeFocus(focus);
	Invalidate();
}


void
SwitchRow::_Turn()
{
	SetValue(Value() == B_CONTROL_ON ? B_CONTROL_OFF : B_CONTROL_ON);
}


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
NewTowerView::_FitCards(const Cards& cards, float width)
{
	float high = 0;
	for (BChoiceCard* const card : cards) {
		card->SetExplicitSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
		float wanted = 0;
		card->GetHeightForWidth(width - 1, NULL, NULL, &wanted);
		high = std::max(high, wanted);
	}
	for (BChoiceCard* const card : cards)
		card->SetExplicitSize(BSize(width - 1, high));
}


void
NewTowerView::SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	const float gap = roundf(kBetween * unit);
	const float card = floorf((roundf(kWidth * unit) - (kSites - 1) * gap)
		/ kSites);
	const float wide = card * kSites + (kSites - 1) * gap;
	for (BGroupView* const row : fRows)
		row->GroupLayout()->SetSpacing(gap);
	_FitCards(fSites, card);
	// Fewer cards, over the same width
	_FitCards(fGames, floorf((wide - (kGameKinds - 1) * gap) / kGameKinds));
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
	fPage->GroupLayout()->SetInsets(0, 0, 0, 0);
	const float unit = be_plain_font->Size() / 12;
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
