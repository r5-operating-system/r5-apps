/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in five groups of cards.
 */


#include "BuildPalette.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Window.h>

#include <math.h>

#include <memory>

#include <ChoiceCard.h>

#include "PictureBits.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BuildPalette"


using BAppearanceKit::BChoiceCard;


static const int kLift = 1000;		// before the number of a LiftKind
static const int kEnd = -1;
static const float kPictureWidth = 110;
static const float kPictureHeight = 40;
static const float kCardWidth = 124;

static const struct {
	const char*	name;
	int			kinds[8];
} kGroups[] = {
	{ B_TRANSLATE_MARK("Lobby & elevators"),
		{ kLobby, kFloor, kLift + kNormalLift, kStairs, kEscalator,
			kLift + kServiceLift, kLift + kExpressLift, kEnd } },
	{ B_TRANSLATE_MARK("Offices & condos"),
		{ kOffice, kHomeSmall, kHomeMedium, kHomeLarge, kEnd } },
	{ B_TRANSLATE_MARK("Hotel"),
		{ kHotelSingle, kHotelDouble, kHotelSuite, kHousekeeping, kEnd } },
	{ B_TRANSLATE_MARK("Shops & food"),
		{ kFastFood, kCoffeeBar, kPub, kRestaurant, kShop, kCinema,
			kPartyHall, kEnd } },
	{ B_TRANSLATE_MARK("Services"),
		{ kSecurity, kMedical, kRecycling, kRamp, kParking, kTramStop,
			kMetro, kEnd } },
	{ B_TRANSLATE_MARK("Extras"),
		{ kGallery, kBridge, kRoofGarden, kSolar, kCrown, kHelipad, kEnd } }
};
static const int kGroupCount = sizeof(kGroups) / sizeof(kGroups[0]);


int
BuildPalette::CountGroups()
{
	return kGroupCount;
}


const char*
BuildPalette::GroupName(int group)
{
	return B_TRANSLATE_NOCOLLECT(kGroups[group].name);
}


BuildPalette::BuildPalette()
	:
	BGroupView(B_VERTICAL, 0),
	fStars(0)
{
	// The cards have their final size from the start.
	const float unit = be_plain_font->Size() / 12;
	const int width = (int)roundf(kPictureWidth * unit);
	BBitmap blank(BRect(0, 0, width - 1, roundf(kPictureHeight * unit) - 1), 0,
		B_RGB32);
	memset(blank.Bits(), 0xd8, blank.BitsLength());
	for (int group = 0; group < kGroupCount; group++) {
		BGroupView* const row = new BGroupView(B_HORIZONTAL, 8);
		for (int at = 0; kGroups[group].kinds[at] != kEnd; at++) {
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
			const float wide = roundf(kCardWidth * unit) - 1;
			float high = 0;
			entry.card->GetHeightForWidth(wide, NULL, NULL, &high);
			entry.card->SetExplicitSize(BSize(wide, high));
			row->GroupLayout()->AddView(entry.card);
			fEntries.push_back(entry);
		}
		GroupLayout()->AddView(row);
		fGroups.push_back(row);
		row->Hide();
	}
}


void
BuildPalette::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	for (const Entry& entry : fEntries)
		entry.card->SetTarget(Window());
}


void
BuildPalette::ShowGroup(int group)
{
	for (int i = 0; i < kGroupCount; i++) {
		if (i == group && fGroups[i]->IsHidden(fGroups[i]))
			fGroups[i]->Show();
		else if (i != group && !fGroups[i]->IsHidden(fGroups[i]))
			fGroups[i]->Hide();
	}
	InvalidateLayout();
}


void
BuildPalette::SetPictures(Shelf& shelf, float scale)
{
	scale *= be_plain_font->Size() / 12;
	const int width = (int)roundf(kPictureWidth * scale);
	const int height = (int)roundf(kPictureHeight * scale);
	for (const Entry& entry : fEntries) {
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
