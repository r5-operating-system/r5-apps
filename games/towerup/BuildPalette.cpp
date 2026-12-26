/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in five groups of cards.
 */


#include "BuildPalette.h"

#include <Bitmap.h>
#include <CardLayout.h>
#include <Catalog.h>
#include <GridView.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <Window.h>

#include <math.h>

#include <memory>

#include <ChoiceCard.h>
#include <R5Icons.h>
#include <SegmentedControl.h>

#include "PictureBits.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BuildPalette"


using BAppearanceKit::BChoiceCard;
using BAppearanceKit::BSegmentedControl;


static const uint32 kMsgGroup = 'grup';
static const int kLift = 1000;		// before the number of a LiftKind
static const int kEnd = -1;
static const float kPictureWidth = 100;
static const float kPictureHeight = 42;

static const struct {
	const char*	name;
	int32		glyph;
	int			kinds[9];
} kGroups[] = {
	{ B_TRANSLATE_MARK("Floors and ways"), R5_GLYPH_TRIANGLE,
		{ kLobby, kFloor, kLift + kNormalLift, kStairs, kEscalator,
			kLift + kServiceLift, kLift + kExpressLift, kBridge, kEnd } },
	{ B_TRANSLATE_MARK("Live, work and sleep"), R5_GLYPH_HOME,
		{ kOffice, kHomeSmall, kHomeMedium, kHomeLarge, kHotelSingle,
			kHotelDouble, kHotelSuite, kEnd } },
	{ B_TRANSLATE_MARK("Eat, drink and go out"), R5_GLYPH_STAR,
		{ kFastFood, kCoffeeBar, kPub, kRestaurant, kShop, kRoofGarden,
			kCinema, kPartyHall, kEnd } },
	{ B_TRANSLATE_MARK("What a tower needs"), R5_GLYPH_FLAG,
		{ kHousekeeping, kSecurity, kMedical, kRecycling, kRamp, kParking,
			kTramStop, kMetro, kEnd } },
	{ B_TRANSLATE_MARK("High up"), R5_GLYPH_SUN,
		{ kGallery, kSolar, kCrown, kHelipad, kEnd } }
};
static const int kGroupCount = sizeof(kGroups) / sizeof(kGroups[0]);


BuildPalette::BuildPalette()
	:
	BGroupView(B_VERTICAL, 10),
	fStars(0)
{
	fGroups = new BSegmentedControl("groups", new BMessage(kMsgGroup));
	fGroups->SetEqualWidths(true);
	fGroups->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fTitle = new BStringView("title", B_TRANSLATE_NOCOLLECT(kGroups[0].name));
	fTitle->SetFont(be_bold_font);
	BView* const pages = new BView("pages", 0);
	pages->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fPages = new BCardLayout();
	pages->SetLayout(fPages);
	GroupLayout()->AddView(fGroups);
	GroupLayout()->AddView(fTitle);
	GroupLayout()->AddView(pages);

	// The cards have their final height from the start.
	BBitmap blank(BRect(0, 0, kPictureWidth - 1, kPictureHeight - 1), 0,
		B_RGB32);
	memset(blank.Bits(), 0xd8, blank.BitsLength());
	for (int group = 0; group < kGroupCount; group++) {
		fGroups->AddSegment(NULL, kGroups[group].glyph);
		BGridView* const grid = new BGridView(8, 8);
		int at = 0;
		for (; kGroups[group].kinds[at] != kEnd; at++) {
			Entry entry;
			entry.lift = kGroups[group].kinds[at] >= kLift;
			entry.kind = kGroups[group].kinds[at] % kLift;
			BMessage* const message = new BMessage(kMsgChoose);
			message->AddInt32("kind", entry.kind);
			message->AddBool("lift", entry.lift);
			entry.card = new BChoiceCard("card", entry.lift
				? lift_name((LiftKind)entry.kind)
				: room_name((RoomKind)entry.kind), " ", message);
			entry.card->SetPicture(&blank);
			entry.card->SetToolTip(entry.lift
				? lift_note((LiftKind)entry.kind)
				: room_note((RoomKind)entry.kind));
			grid->GridLayout()->AddView(entry.card, at % 2, at / 2);
			fEntries.push_back(entry);
		}
		grid->GridLayout()->SetColumnWeight(0, 1);
		grid->GridLayout()->SetColumnWeight(1, 1);
		grid->GridLayout()->AddItem(BSpaceLayoutItem::CreateGlue(), 0,
			(at + 1) / 2, 2);
		fPages->AddView(grid);
	}
	fPages->SetVisibleItem((int32)0);
}


void
BuildPalette::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fGroups->SetTarget(this);
	for (const Entry& entry : fEntries)
		entry.card->SetTarget(Window());
}


void
BuildPalette::MessageReceived(BMessage* message)
{
	if (message->what != kMsgGroup) {
		BGroupView::MessageReceived(message);
		return;
	}
	const int32 group = fGroups->Value();
	fPages->SetVisibleItem(group);
	fTitle->SetText(B_TRANSLATE_NOCOLLECT(kGroups[group].name));
}


void
BuildPalette::SetPictures(Shelf& shelf, float scale)
{
	for (const Entry& entry : fEntries) {
		const int width = (int)roundf(kPictureWidth * scale);
		const int height = (int)roundf(kPictureHeight * scale);
		// Of the interiors, the second one is the most usual.
		const std::unique_ptr<BBitmap> bitmap(entry.lift
			? lift_bitmap(shelf, (LiftKind)entry.kind, width, height)
			: room_bitmap(shelf, (RoomKind)entry.kind, 0, kSummer, width,
				height));
		if (bitmap != NULL)
			entry.card->SetPicture(bitmap.get());
	}
}


void
BuildPalette::SetStars(int stars)
{
	if (stars == fStars)
		return;
	fStars = stars;
	for (const Entry& entry : fEntries) {
		const int needs = entry.lift ? lift_type((LiftKind)entry.kind).stars
			: room_type((RoomKind)entry.kind).stars;
		entry.card->SetEnabled(needs <= stars);
		if (needs <= stars) {
			entry.card->SetSummary(money_text(entry.lift
				? lift_type((LiftKind)entry.kind).cost
					+ lift_type((LiftKind)entry.kind).carCost
				: room_type((RoomKind)entry.kind).cost));
		} else {
			BString text;
			for (int i = 0; i < needs; i++)
				text << "\xE2\x98\x85";
			entry.card->SetSummary(text);
		}
	}
}


void
BuildPalette::ChooseNothing()
{
	for (const Entry& entry : fEntries)
		entry.card->SetValue(B_CONTROL_OFF);
}
