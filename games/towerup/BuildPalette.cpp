/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What can be built, in groups of cards.
 */


#include "BuildPalette.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <ScrollBar.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <memory>

#include <ChoiceCard.h>

#include "PictureBits.h"
#include "Texts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BuildPalette"


using BAppearanceKit::BChoiceCard;


static const int kLift = 1000;		// before the number of a LiftKind
static const int kArt = 2000;		// before the number of a piece of art
static const int kEnd = -1;
static const float kPictureHeight = 41;
static const float kCardWidth = 124;	// at least
// What BChoiceCard has around a picture, and the size of its title
static const float kCardInset = 6;
static const float kCardTitle = 12.5f;

static const struct {
	const char*	name;
	int			kinds[14];
} kGroups[] = {
	{ B_TRANSLATE_MARK("Lobby & elevators"),
		{ kLobby, kFloor, kLift + kNormalLift, kStairs, kEscalator,
			kLift + kServiceLift, kLift + kExpressLift, kArt, kArt + 1,
			kArt + 2, kArt + 3, kEnd } },
	{ B_TRANSLATE_MARK("Offices & condos"),
		{ kOffice, kSharedOffice, kConference, kHomeSmall, kHomeMedium,
			kHomeLarge, kEnd } },
	{ B_TRANSLATE_MARK("Hotel"),
		{ kHotelSingle, kHotelDouble, kHotelSuite, kHousekeeping, kEnd } },
	{ B_TRANSLATE_MARK("Shops & food"),
		{ kFastFood, kCoffeeBar, kPub, kRestaurant, kShop, kCinema, kLibrary,
			kArtGallery, kPartyHall, kTheater, kDisco, kEnd } },
	{ B_TRANSLATE_MARK("Services"),
		{ kSecurity, kMedical, kRecycling, kRamp, kParking, kGarage,
			kTramStop, kEnd } },
	{ B_TRANSLATE_MARK("Underground"),
		{ kMetro, kStationHall, kPassage, kMuseum, kAquarium, kSpa, kArchive,
			kWineCellar, kStorage, kMachines, kEnd } },
	{ B_TRANSLATE_MARK("Extras"),
		{ kGallery, kBridge, kRoofGarden, kSolar, kTurbine, kPanoramaBar,
			kObservatory, kCrown, kHelipad, kEnd } }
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


IconName
BuildPalette::GroupIcon(int group)
{
	static const IconName kIcons[] = { kIconLobby, kIconOffices, kIconHotel,
		kIconShops, kIconServices, kIconUnderground, kIconExtras };
	static_assert(sizeof(kIcons) / sizeof(kIcons[0]) == kGroupCount,
		"an icon for each group");
	return kIcons[group];
}


const char*
BuildPalette::GroupShortName(int group)
{
	static const char* const kNames[] = { B_TRANSLATE_MARK("Lobby"),
		B_TRANSLATE_MARK("Offices"), B_TRANSLATE_MARK("Hotel"),
		B_TRANSLATE_MARK("Shops"), B_TRANSLATE_MARK("Services"),
		B_TRANSLATE_MARK("Underground"), B_TRANSLATE_MARK("Extras") };
	static_assert(sizeof(kNames) / sizeof(kNames[0]) == kGroupCount,
		"a name for each group");
	return B_TRANSLATE_NOCOLLECT(kNames[group]);
}


// What needs the fewest stars comes first, so that a new player sees what can
// be built; art comes after everything that people walk on.
static std::vector<int>
kinds_of(int group)
{
	const auto stars = [](int which) {
		return which >= kArt ? 6 : which >= kLift
			? lift_type((LiftKind)(which - kLift)).stars
			: room_type((RoomKind)which).stars;
	};
	const int* const first = kGroups[group].kinds;
	std::vector<int> kinds(first, std::find(first,
		first + sizeof(kGroups[group].kinds) / sizeof(int), kEnd));
	std::stable_sort(kinds.begin(), kinds.end(), [&](int one, int other) {
		return stars(one) < stars(other);
	});
	return kinds;
}


BuildPalette::BuildPalette()
	:
	BGroupView(B_VERTICAL, 0),
	fRow(NULL),
	fCardWidth(kCardWidth),
	fStars(0),
	fRented(false),
	fHasPictures(false),
	fBack(NULL),
	fForward(NULL)
{
	for (int group = 0; group < kGroupCount; group++) {
		MarkGroup* const row = new MarkGroup(B_HORIZONTAL, 8);
		for (const int which : kinds_of(group)) {
			Entry entry;
			const bool art = which >= kArt;
			entry.lift = which >= kLift && !art;
			entry.kind = art ? kLobbyArt : which % kLift;
			entry.look = art ? which - kArt : -1;
			BMessage* const message = new BMessage(kMsgChoose);
			message->AddInt32("kind", entry.kind);
			message->AddBool("lift", entry.lift);
			message->AddInt32("look", entry.look);
			entry.card = new BChoiceCard("card", entry.lift
				? lift_name((LiftKind)entry.kind)
				: art ? art_name(entry.look)
				: room_name((RoomKind)entry.kind), " ", message);
			entry.card->SetToolTip(entry.lift
				? lift_note((LiftKind)entry.kind)
				: room_note((RoomKind)entry.kind));
			row->GroupLayout()->AddView(entry.card);
			fEntries.push_back(entry);
		}
		GroupLayout()->AddView(row);
		fGroups.push_back(row);
		row->Hide();
	}
	_SetSizes();
}


int
BuildPalette::_PictureWidth(float scale) const
{
	return (int)roundf((fCardWidth
		- 2 * roundf(kCardInset * be_plain_font->Size() / 12)) * scale);
}


// The cards have their final size before the pictures are read. All are as
// wide as the longest name needs.
void
BuildPalette::_SetSizes()
{
	const float unit = be_plain_font->Size() / 12;
	BFont title(be_bold_font);
	title.SetSize(kCardTitle * unit);
	fCardWidth = roundf(kCardWidth * unit);
	for (const Entry& entry : fEntries) {
		fCardWidth = std::max(fCardWidth,
			ceilf(title.StringWidth(entry.card->Label())) + 1
				+ 2 * roundf(kCardInset * unit));
	}
	const int width = _PictureWidth(1);
	BBitmap blank(BRect(0, 0, width - 1, roundf(kPictureHeight * unit) - 1), 0,
		B_RGB32);
	memset(blank.Bits(), 0xd8, blank.BitsLength());
	const float wide = fCardWidth - 1;
	for (const Entry& entry : fEntries) {
		entry.card->SetPicture(&blank);
		float high = 0;
		entry.card->GetHeightForWidth(wide, NULL, NULL, &high);
		entry.card->SetExplicitSize(BSize(wide, high));
	}
	fHasPictures = false;
}


void
BuildPalette::MessageReceived(BMessage* message)
{
	BScrollBar* const bar = ScrollBar(B_HORIZONTAL);
	const float turned = message->GetFloat("be:wheel_delta_y", 0);
	if (message->what == B_MOUSE_WHEEL_CHANGED && bar != NULL && turned != 0) {
		// There is only one way to scroll.
		bar->SetValue(bar->Value() + turned * fCardWidth / 2);
		return;
	}
	if ((message->what == kMsgCardsBack || message->what == kMsgCardsForward)
		&& bar != NULL) {
		// Whole cards, and one that was there stays
		const float step = fCardWidth
			+ (fRow != NULL ? fRow->GroupLayout()->Spacing() : 0);
		const float far = std::max(1.0f,
			floorf(Bounds().Width() / step) - 1) * step;
		bar->SetValue(bar->Value() + (message->what == kMsgCardsBack ? -far
			: far));
		return;
	}
	if (message->what == B_FONTS_UPDATED)
		_SetSizes();
	BGroupView::MessageReceived(message);
}


void
BuildPalette::ScrollTo(BPoint where)
{
	BGroupView::ScrollTo(where);
	// The tip is of a card that is somewhere else now.
	fEntries.front().card->HideToolTip();
	_SetArrows();
}


void
BuildPalette::DoLayout()
{
	BGroupView::DoLayout();
	_SetArrows();
}


void
BuildPalette::SetArrows(BControl* back, BControl* forward)
{
	fBack = back;
	fForward = forward;
}


void
BuildPalette::_SetArrows()
{
	const BScrollBar* const bar = ScrollBar(B_HORIZONTAL);
	if (fBack == NULL || bar == NULL)
		return;
	float first;
	float last;
	bar->GetRange(&first, &last);
	const bool back = bar->Value() > first;
	const bool forward = bar->Value() < last;
	if (fBack->IsEnabled() != back)
		fBack->SetEnabled(back);
	if (fForward->IsEnabled() != forward)
		fForward->SetEnabled(forward);
}


void
BuildPalette::MoveMark(int step)
{
	// Also the ones that need more stars: how many is on the card.
	std::vector<BView*> cards;
	int at = -1;
	int first = -1;
	for (int32 i = 0; fRow != NULL && i < fRow->CountChildren(); i++) {
		BControl* const card = dynamic_cast<BControl*>(fRow->ChildAt(i));
		if (card == fRow->Marked())
			at = cards.size();
		if (card == NULL)
			continue;
		if (first < 0 && card->IsEnabled())
			first = cards.size();
		cards.push_back(card);
	}
	if (cards.empty())
		return;
	at = step == 0 ? std::max(0, first)
		: std::max(0, std::min((int)cards.size() - 1, at + step));
	fRow->SetMarked(cards[at]);
	BScrollBar* const bar = ScrollBar(B_HORIZONTAL);
	if (bar == NULL)
		return;
	const BRect card = ConvertFromScreen(cards[at]->ConvertToScreen(
		cards[at]->Bounds()));
	if (card.left < Bounds().left)
		bar->SetValue(card.left);
	else if (card.right > Bounds().right)
		bar->SetValue(bar->Value() + card.right - Bounds().right);
}


void
BuildPalette::ClearMark()
{
	if (fRow != NULL)
		fRow->SetMarked(NULL);
}


bool
BuildPalette::ChooseMarked()
{
	const BControl* const card = HasMark()
		? dynamic_cast<BControl*>(fRow->Marked()) : NULL;
	if (card == NULL || !card->IsEnabled())
		return false;
	// As when the card itself had the keyboard
	const char key = B_ENTER;
	fRow->Marked()->KeyDown(&key, 1);
	ClearMark();
	return true;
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
	MarkGroup* const row = group >= 0 && group < kGroupCount
		? fGroups[group] : NULL;
	if (row != fRow) {
		ClearMark();
		fRow = row;
		if (ScrollBar(B_HORIZONTAL) != NULL)
			ScrollBar(B_HORIZONTAL)->SetValue(0);
	}
	InvalidateLayout();
}


void
BuildPalette::SetPictures(Shelf& shelf, float scale)
{
	const int width = _PictureWidth(scale);
	const int height = (int)roundf(kPictureHeight * scale
		* be_plain_font->Size() / 12);
	for (const Entry& entry : fEntries) {
		const std::unique_ptr<BBitmap> bitmap(entry.lift
			? lift_bitmap(shelf, (LiftKind)entry.kind, width, height)
			: room_bitmap(shelf, (RoomKind)entry.kind,
				std::max(0, entry.look), false, kSummer, width, height));
		if (bitmap != NULL)
			entry.card->SetPicture(bitmap.get());
	}
	fHasPictures = true;
}


void
BuildPalette::SetStars(int stars)
{
	if (stars == fStars)
		return;
	fStars = stars;
	_SetSummaries();
}


void
BuildPalette::SetRented(bool rented)
{
	fRented = rented;
	_SetSummaries();
}


bool
BuildPalette::HasHomes(int group)
{
	if (group < 0 || group >= kGroupCount)
		return false;
	for (const int* kind = kGroups[group].kinds; *kind != kEnd; kind++) {
		if (*kind < kLift && is_home((RoomKind)*kind))
			return true;
	}
	return false;
}


void
BuildPalette::_SetSummaries()
{
	for (const Entry& entry : fEntries) {
		const int needs = entry.lift ? lift_type((LiftKind)entry.kind).stars
			: room_type((RoomKind)entry.kind).stars;
		entry.card->SetEnabled(needs <= fStars);
		if (needs <= fStars && fRented && !entry.lift
			&& is_home((RoomKind)entry.kind)) {
			BString text(B_TRANSLATE("%money% / season"));
			text.ReplaceFirst("%money%",
				money_text(World::HomeRent((RoomKind)entry.kind)));
			entry.card->SetSummary(text);
		} else if (needs <= fStars) {
			entry.card->SetSummary(money_text(entry.lift
				? lift_type((LiftKind)entry.kind).cost
					+ lift_type((LiftKind)entry.kind).carCost
				: entry.look >= 0 ? World::ArtCost(entry.look)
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
