/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "SettingsView.h"

#include <Button.h>
#include <CardLayout.h>
#include <Catalog.h>
#include <SpaceLayoutItem.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <time.h>

#include <AccentButton.h>
#include <TextField.h>

#include "Panel.h"
#include "SettingRows.h"
#include "Texts.h"
#include "World.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SettingsView"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BTextField;


enum {
	kMsgPage = 'page',
	kMsgRow = 'rowc',
	kMsgDefaults = 'dflt',
	kMsgOwnChanged = 'ownc',
	kMsgOwnPlace = 'ownp',
	kMsgOwnUse = 'ownu',
	kMsgOwnCancel = 'ownx'
};

enum {
	kGamePage = 0,
	kSoundPage,
	kDisplayPage,
	kControlsPage,
	kPages,
	kOwnPage = kPages
};

// With a font of 12
static const float kWidth = 560;
static const float kGap = 26;
static const float kMenuWidth = 112;
static const float kWideSlider = 188;
static const float kRows = 6 * 32;


SettingsView::SettingsView()
	:
	BGroupView(B_VERTICAL, 0),
	fPage(kGamePage),
	fAfter(0)
{
	fTabs = new PanelChoice("pages", new BMessage(kMsgPage));
	fTabs->AddSegment(B_TRANSLATE_COMMENT("Game", "a page of the settings"));
	fTabs->AddSegment(B_TRANSLATE("Sound"));
	fTabs->AddSegment(B_TRANSLATE("Display"));
	fTabs->AddSegment(B_TRANSLATE("Controls"));
	fTabs->SetEqualWidths(true);
	fTabs->SetAccentChosen(true);
	fTabs->SetValue(kGamePage);
	GroupLayout()->AddView(fTabs);
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(12));

	BView* const pages = new BView("pages", 0);
	fPages = new BCardLayout();
	pages->SetLayout(fPages);
	for (int i = 0; i < kPages; i++)
		fPages->AddView(_AddPage(i == kSoundPage ? 1 : 2));

	// The game
	static const char* const kNames[kCurrencies] = {
		B_TRANSLATE_MARK("Euro"), B_TRANSLATE_MARK("Dollar"),
		B_TRANSLATE_MARK("Pound"), B_TRANSLATE_MARK("Yen"),
		B_TRANSLATE_MARK("Franc"), B_TRANSLATE_MARK("Krone"),
		B_TRANSLATE_MARK("Rupee"), B_TRANSLATE_MARK("Won"),
		B_TRANSLATE_MARK("Real"), B_TRANSLATE_MARK("Lira"),
		B_TRANSLATE_MARK("Zloty"), B_TRANSLATE_MARK("Own")
	};
	_AddRow(kGamePage, 0, kMenu, B_TRANSLATE("Currency"),
		&Preferences::currency);
	fCurrency = fRows.back().menu;
	for (int i = 0; i < kCurrencies; i++) {
		Preferences one;
		one.currency = i;
		BString label(currency_type(one).sign);
		if (!label.IsEmpty())
			label << " ";
		label << B_TRANSLATE_NOCOLLECT(kNames[i]);
		if (i == kOwnCurrency)
			label << B_UTF8_ELLIPSIS;
		fCurrency->AddChoice(label, i);
	}
	const Choice degrees[] = { { "\xC2\xB0" "C", 0 }, { "\xC2\xB0" "F", 1 } };
	_AddRow(kGamePage, 0, kMenu, B_TRANSLATE("Temperature"),
		&Preferences::fahrenheit, degrees, 2);
	const Choice lengths[] = { { B_TRANSLATE("Meters"), 0 },
		{ B_TRANSLATE("Feet"), 1 } };
	_AddRow(kGamePage, 0, kMenu, B_TRANSLATE("Height"), &Preferences::feet,
		lengths, 2);
	const Choice clocks[] = { { B_TRANSLATE("24 hours"), 0 },
		{ B_TRANSLATE("12 hours"), 1 } };
	_AddRow(kGamePage, 0, kMenu, B_TRANSLATE("Clock"),
		&Preferences::halfDays, clocks, 2);
	const time_t now = time(NULL);
	struct tm day;
	localtime_r(&now, &day);
	std::string dates[3];
	Choice orders[3];
	for (int i = 0; i < 3; i++) {
		dates[i] = date_text(day.tm_mday, day.tm_mon + 1, day.tm_year + 1900,
			i);
		orders[i] = { dates[i].c_str(), i };
	}
	_AddRow(kGamePage, 0, kMenu, B_TRANSLATE("Date"), &Preferences::dates,
		orders, 3);
	const Choice times[] = { { B_TRANSLATE("Every minute"), 1 },
		{ B_TRANSLATE("Every 5 min"), 5 }, { B_TRANSLATE("Every 10 min"), 10 },
		{ B_TRANSLATE("Every 30 min"), 30 }, { B_TRANSLATE("On quit"), 0 } };
	_AddRow(kGamePage, 1, kMenu, B_TRANSLATE("Save"),
		&Preferences::saveMinutes, times, 5);
	const Choice copies[] = { { B_TRANSLATE_COMMENT("None", "copies"), 0 },
		{ "1", 1 }, { "3", 3 }, { "5", 5 }, { "10", 10 } };
	_AddRow(kGamePage, 1, kMenu, B_TRANSLATE("Earlier saves"),
		&Preferences::copies, copies, 5);
	_AddRow(kGamePage, 1, kSwitch, B_TRANSLATE("Pause at a fire"),
		&Preferences::fireStops);
	_AddRow(kGamePage, 1, kSwitch, B_TRANSLATE("Pause in the background"),
		&Preferences::awayStops);
	_AddRow(kGamePage, 1, kSwitch, B_TRANSLATE("Ask before demolishing"),
		&Preferences::asksFirst);
	_AddRow(kGamePage, 1, kSwitch, B_TRANSLATE("Names of people"),
		&Preferences::names);

	_AddRow(kSoundPage, 0, kSlider, B_TRANSLATE("Everything"),
		&Preferences::loud);
	_AddRow(kSoundPage, 0, kSlider, B_TRANSLATE("Music"),
		&Preferences::loudMusic);
	_AddRow(kSoundPage, 0, kSlider, B_TRANSLATE("Sounds of the tower"),
		&Preferences::loudTower);
	_AddRow(kSoundPage, 0, kSlider, B_TRANSLATE("Weather and street"),
		&Preferences::loudStreet);
	_AddRow(kSoundPage, 0, kSwitch, B_TRANSLATE("Sound with a message"),
		&Preferences::loudNews);
	_AddRow(kSoundPage, 0, kSwitch, B_TRANSLATE("Silent in the background"),
		&Preferences::awayQuiet);

	_AddRow(kDisplayPage, 0, kSwitch, B_TRANSLATE("Graphics card"),
		&Preferences::card);
	_AddRow(kDisplayPage, 0, kSwitch, B_TRANSLATE("Full screen"),
		&Preferences::fullScreen);
	BString labels[4];
	Choice images[4];
	static const int kImages[4] = { 30, 60, 120, 144 };
	for (int i = 0; i < 4; i++) {
		labels[i] = B_TRANSLATE("%number% per sec");
		labels[i].ReplaceFirst("%number%", BString() << kImages[i]);
		images[i] = { labels[i], kImages[i] };
	}
	_AddRow(kDisplayPage, 0, kMenu, B_TRANSLATE("Images"),
		&Preferences::images, images, 4);
	_AddRow(kDisplayPage, 0, kSwitch, B_TRANSLATE("High contrast"),
		&Preferences::contrast);
	_AddRow(kDisplayPage, 0, kSwitch, B_TRANSLATE("Less motion"),
		&Preferences::calm);
	_AddRow(kDisplayPage, 1, kSwitch, B_TRANSLATE("Day and night"),
		&Preferences::daylight);
	_AddRow(kDisplayPage, 1, kSwitch, B_TRANSLATE("Rain and snow"),
		&Preferences::weather);
	_AddRow(kDisplayPage, 1, kSwitch, B_TRANSLATE("Lightning"),
		&Preferences::lightning);
	_AddRow(kDisplayPage, 1, kSwitch, B_TRANSLATE("Show what rooms earn"),
		&Preferences::amounts);

	_AddRow(kControlsPage, 0, kSwitch, B_TRANSLATE("Move at the edge"),
		&Preferences::edges);
	_AddRow(kControlsPage, 0, kSlider, B_TRANSLATE_COMMENT("Speed",
		"of moving at the edge"), &Preferences::edgeSpeed);
	_AddRow(kControlsPage, 0, kSwitch, B_TRANSLATE("Zoom at the mouse"),
		&Preferences::zoomsAtMouse);
	_AddRow(kControlsPage, 0, kSwitch, B_TRANSLATE("Reverse dragging"),
		&Preferences::pullsBack);
	_AddRow(kControlsPage, 1, kSwitch, B_TRANSLATE("Help at the start"),
		&Preferences::guide);
	_AddRow(kControlsPage, 1, kSwitch, B_TRANSLATE("Assignments"),
		&Preferences::tasks);
	_AddRow(kControlsPage, 1, kSwitch, B_TRANSLATE("Open the last tower"),
		&Preferences::opensLast);
	fKeysRow = new BGroupView(B_HORIZONTAL, 0);
	fKeysRow->GroupLayout()->AddView(new GlassLabel(B_TRANSLATE("Keys")));
	fKeysRow->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fKeys = new BButton("keys", B_TRANSLATE_COMMENT("Show", "the keys"),
		new BMessage(kMsgShowKeys));
	fKeysRow->GroupLayout()->AddView(fKeys);
	fColumns[kControlsPage][1]->GroupLayout()->AddView(fKeysRow);
	for (std::vector<BGroupView*>& columns : fColumns) {
		for (BGroupView* const column : columns)
			column->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	}
	GroupLayout()->AddView(pages);
	GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(12));

	BView* const bottoms = new BView("bottoms", 0);
	fBottoms = new BCardLayout();
	bottoms->SetLayout(fBottoms);
	BGroupView* bottom = new BGroupView(B_HORIZONTAL, 8);
	bottom->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fDefaults = new BButton("defaults", B_TRANSLATE("Defaults"),
		new BMessage(kMsgDefaults));
	bottom->GroupLayout()->AddView(fDefaults);
	fBottoms->AddView(bottom);
	bottom = new BGroupView(B_HORIZONTAL, 8);
	bottom->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fCancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(kMsgOwnCancel));
	fUse = new BAccentButton("use", B_TRANSLATE_COMMENT("Use",
		"this currency"), new BMessage(kMsgOwnUse));
	bottom->GroupLayout()->AddView(fCancel);
	bottom->GroupLayout()->AddView(fUse);
	fBottoms->AddView(bottom);
	GroupLayout()->AddView(bottoms);

	_MakeOwnPage();
	SetSizes();
	Refresh();
	_ShowPage(kGamePage);
}


BGroupView*
SettingsView::_AddPage(int columns)
{
	BGroupView* const page = new BGroupView(B_HORIZONTAL, 0);
	const int which = fPages->CountItems();
	for (int i = 0; i < columns; i++) {
		BGroupView* const column = new BGroupView(B_VERTICAL, 0);
		page->GroupLayout()->AddView(column);
		fColumns[which].push_back(column);
	}
	return page;
}


void
SettingsView::_AddRow(int page, int column, RowKind kind, const char* title,
	int Preferences::*member, const Choice* choices, int count)
{
	Row row = { page, column, member, NULL, NULL, NULL };
	BMessage message(kMsgRow);
	message.AddInt32("row", fRows.size());
	BView* view;
	if (kind == kSwitch)
		view = row.turns = new SwitchRow(title, NULL, new BMessage(message));
	else if (kind == kSlider)
		view = row.slides = new SliderRow(title, new BMessage(message));
	else {
		view = row.menu = new MenuRow(title, message);
		for (int i = 0; i < count; i++)
			row.menu->AddChoice(choices[i].label, choices[i].value);
	}
	fColumns[page][column]->GroupLayout()->AddView(view);
	fRows.push_back(row);
}


void
SettingsView::_MakeOwnPage()
{
	BGroupView* const page = new BGroupView(B_VERTICAL, 0);
	GlassLabel* const title = new GlassLabel(B_TRANSLATE("Own currency"));
	title->SetFont(be_bold_font);
	page->GroupLayout()->AddView(title);
	page->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(6));
	const char* const names[2] = { B_TRANSLATE("Sign"),
		B_TRANSLATE("1 euro is") };
	BTextField** const fields[2] = { &fSign, &fRate };
	for (int i = 0; i < 2; i++) {
		BGroupView* const row = fOwnRows[i] = new BGroupView(B_HORIZONTAL, 0);
		row->GroupLayout()->AddView(new GlassLabel(names[i]));
		row->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		BTextField* const field = *fields[i] = new BTextField("field");
		field->SetCompact(true);
		field->SetModificationMessage(new BMessage(kMsgOwnChanged));
		// A sign of four letters, each of at most three bytes; a rate has at
		// most seven digits before the point and eight behind it.
		field->TextView()->SetMaxBytes(i == 0 ? 12 : 16);
		row->GroupLayout()->AddView(field);
		page->GroupLayout()->AddView(row);
	}
	fPlace = new MenuRow(B_TRANSLATE("Place of the sign"),
		BMessage(kMsgOwnPlace));
	fPlace->AddChoice(B_TRANSLATE_COMMENT("In front", "of the amount"), 0);
	fPlace->AddChoice(B_TRANSLATE_COMMENT("Behind", "the amount"), 1);
	page->GroupLayout()->AddView(fPlace);
	page->GroupLayout()->AddItem(BSpaceLayoutItem::CreateVerticalStrut(8));
	fSum = new GlassLabel("", true);
	page->GroupLayout()->AddView(fSum);
	page->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	fPages->AddView(page);
}


void
SettingsView::SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	const float wide = roundf(kWidth * unit);
	const float gap = roundf(kGap * unit);
	const float half = floorf((wide - gap) / 2);
	const float menu = roundf(kMenuWidth * unit);
	for (int i = 0; i < kPages; i++) {
		BGroupView* const page = dynamic_cast<BGroupView*>(
			fPages->ItemAt(i)->View());
		if (page != NULL)
			page->GroupLayout()->SetSpacing(gap);
	}
	for (const Row& row : fRows) {
		const float width = fColumns[row.page].size() > 1 ? half : wide;
		if (row.turns != NULL)
			row.turns->SetSizes(width);
		else if (row.slides != NULL) {
			row.slides->SetSizes(width, row.page == kSoundPage
				? roundf(kWideSlider * unit) : menu);
		} else
			row.menu->SetSizes(width, menu);
	}
	const float high = roundf(32 * unit) - 1;
	fKeysRow->SetExplicitSize(BSize(half - 1, high));
	fKeys->SetExplicitSize(BSize(menu - 1, B_SIZE_UNSET));
	for (BGroupView* const row : fOwnRows)
		row->SetExplicitSize(BSize(wide - 1, high));
	for (BTextField* const field : { fSign, fRate }) {
		field->SetExplicitMinSize(BSize(menu - 1, B_SIZE_UNSET));
		field->SetExplicitMaxSize(BSize(menu - 1, B_SIZE_UNSET));
	}
	fPlace->SetSizes(wide, menu);
	// The same for every page, so that the window stays as it is
	fPages->Owner()->SetExplicitSize(BSize(wide - 1,
		roundf(kRows * unit) - 1));
	fTabs->SetLeast(wide - 1);
	// The blue button is as high as the plain one beside it.
	fUse->SetExplicitSize(BSize(B_SIZE_UNSET,
		fCancel->PreferredSize().height));
}


void
SettingsView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fTabs->SetTarget(this);
	fDefaults->SetTarget(this);
	fCancel->SetTarget(this);
	fUse->SetTarget(this);
	fSign->SetTarget(this);
	fRate->SetTarget(this);
	fPlace->SetTarget(this);
	fKeys->SetTarget(Window());
	for (const Row& row : fRows) {
		if (row.turns != NULL)
			row.turns->SetTarget(this);
		else if (row.slides != NULL)
			row.slides->SetTarget(this);
		else
			row.menu->SetTarget(this);
	}
}


void
SettingsView::Refresh()
{
	const Preferences chosen = current_preferences();
	for (const Row& row : fRows) {
		const int value = chosen.*row.member;
		if (row.turns != NULL)
			row.turns->SetValue(value != 0 ? B_CONTROL_ON : B_CONTROL_OFF);
		else if (row.slides != NULL)
			row.slides->SetValue(value);
		else
			row.menu->SetValue(value);
	}
}


void
SettingsView::_ShowPage(int page)
{
	fPage = page;
	fPages->SetVisibleItem((int32)page);
	fBottoms->SetVisibleItem((int32)(page == kOwnPage ? 1 : 0));
	// The other pages keep their choices, but not the keyboard.
	if (Window() != NULL) {
		BView* const focus = Window()->CurrentFocus();
		if (focus != NULL && focus != fTabs)
			focus->MakeFocus(false);
	}
	if (page != kOwnPage) {
		fTabs->SetValue(page);
		return;
	}
	const Preferences chosen = current_preferences();
	fSign->SetText(chosen.ownSign.c_str());
	fRate->SetText(rate_text(chosen.ownRate).c_str());
	fAfter = chosen.ownAfter;
	fPlace->SetValue(fAfter);
	_ShowSum();
	fSign->MakeFocus();
}


void
SettingsView::Turn(int step)
{
	if (fPage < kPages)
		_ShowPage((fPage + step + kPages) % kPages);
}


// What an amount looks like with it
void
SettingsView::_ShowSum()
{
	BString sign(fSign->Text());
	sign.Trim();
	double rate;
	const bool right = parse_rate(fRate->Text(), rate) && !sign.IsEmpty();
	fUse->SetEnabled(right);
	if (!right) {
		fSum->SetText(sign.IsEmpty() ? B_TRANSLATE("Type a sign.")
			: B_TRANSLATE("Type a number above 0."));
		return;
	}
	const CurrencyType type = { "", rate, false };
	const BString amount = number_text(in_currency(room_type(kOffice).cost,
		type));
	BString text(B_TRANSLATE("An office costs %money%."));
	text.ReplaceFirst("%money%", fAfter != 0
		? BString(amount) << " " << sign : BString(sign) << " " << amount);
	fSum->SetText(text);
}


bool
SettingsView::End(bool uses)
{
	if (fPage != kOwnPage)
		return false;
	if (uses) {
		Preferences chosen = current_preferences();
		BString sign(fSign->Text());
		sign.Trim();
		if (sign.IsEmpty() || !parse_rate(fRate->Text(), chosen.ownRate))
			return true;
		chosen.ownSign = sign.String();
		chosen.ownAfter = fAfter;
		chosen.currency = kOwnCurrency;
		set_preferences(chosen);
		_Tell();
	}
	Refresh();
	_ShowPage(kGamePage);
	return true;
}


void
SettingsView::_Tell()
{
	Window()->PostMessage(kMsgPreferences);
}


void
SettingsView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPage:
			Refresh();
			_ShowPage(fTabs->Value());
			break;

		case kMsgRow:
		{
			const int32 which = message->GetInt32("row", -1);
			if (which < 0 || which >= (int32)fRows.size())
				break;
			const int32 value = message->GetInt32("be:value", 0);
			const Row& row = fRows[which];
			if (row.menu == fCurrency && value == kOwnCurrency) {
				_ShowPage(kOwnPage);
				break;
			}
			Preferences chosen = current_preferences();
			chosen.*row.member = value;
			set_preferences(chosen);
			_Tell();
			break;
		}

		case kMsgDefaults:
		{
			Preferences chosen = current_preferences();
			reset_page(chosen, fPage);
			set_preferences(chosen);
			Refresh();
			_Tell();
			break;
		}

		case kMsgOwnPlace:
			fAfter = message->GetInt32("be:value", 0);
			_ShowSum();
			break;

		case kMsgOwnChanged:
			_ShowSum();
			break;

		case kMsgOwnUse:
		case kMsgOwnCancel:
			End(message->what == kMsgOwnUse);
			break;

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}
