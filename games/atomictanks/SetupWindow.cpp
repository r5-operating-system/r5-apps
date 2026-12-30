/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window for a new game.
 */


#include "SetupWindow.h"

#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <Spinner.h>
#include <StringView.h>

#include <math.h>
#include <string.h>

#include <AccentButton.h>
#include <SegmentedControl.h>

#include "TankPictures.h"
#include "TankTexts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SetupWindow"


using BAppearanceKit::BAccentButton;
using BAppearanceKit::BSegmentedControl;


namespace {


const uint32 kMsgChanged = 'tksc';
const uint32 kMsgStart = 'tkgo';

const uint32 kWindowFlags = B_NOT_RESIZABLE | B_NOT_ZOOMABLE
	| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE
	| B_ASYNCHRONOUS_CONTROLS;

const int32 kMoney[] = { 0, 5000, 10000, 20000, 50000, 100000 };

// The order of the choices for a tank: nobody comes last.
const int kPlayers[] = { TankGame::kPerson, TankGame::kEasy,
	TankGame::kNormal, TankGame::kHard, TankGame::kAbsent };
const int kPlayerChoices = sizeof(kPlayers) / sizeof(kPlayers[0]);


// The tank, as in the field
class TankView : public BView {
public:
	TankView(int tank)
		:
		BView("tank", B_WILL_DRAW),
		fTank(tank),
		fBitmap(BRect(0, 0, kPixels - 1, kPixels - 1), B_RGBA32)
	{
		const float side = roundf(be_plain_font->Size() * 4);
		SetExplicitSize(BSize(side - 1, side - 1));
		if (fBitmap.InitCheck() != B_OK)
			return;
		const TankPictures::Pixels pixels
			= TankPictures::draw_tank(tank, false, kPixels);
		for (int y = 0; y < kPixels; y++) {
			memcpy((uint8*)fBitmap.Bits() + y * fBitmap.BytesPerRow(),
				&pixels[y * kPixels], kPixels * sizeof(uint32_t));
		}
	}

	virtual void AttachedToWindow()
	{
		BView::AttachedToWindow();
		AdoptParentColors();
	}

	virtual void Draw(BRect /*updateRect*/)
	{
		const float unit = (Bounds().Width() + 1) / TankPictures::kTankUnits;
		const BPoint from(32 * unit, 42 * unit);
		const BPoint to(54 * unit, 20 * unit);
		SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		SetPenSize(7 * unit);
		SetHighColor(31, 41, 55);
		StrokeLine(from, to);
		SetPenSize(3.6f * unit);
		const uint32_t color = TankPictures::tank_color(fTank, false);
		SetHighColor((color >> 16) & 0xff, (color >> 8) & 0xff,
			color & 0xff);
		StrokeLine(from, to);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		if (fBitmap.InitCheck() == B_OK) {
			DrawBitmap(&fBitmap, fBitmap.Bounds(), Bounds(),
				B_FILTER_BITMAP_BILINEAR);
		}
		SetDrawingMode(B_OP_COPY);
	}

private:
	static const int kPixels = 96;

	int			fTank;
	BBitmap		fBitmap;
};


BSegmentedControl*
make_choice(const char* name, const char* const* labels, int count,
	int chosen)
{
	BSegmentedControl* choice = new BSegmentedControl(name,
		new BMessage(kMsgChanged));
	for (int i = 0; i < count; i++)
		choice->AddSegment(labels[i]);
	choice->SetValue(chosen);
	return choice;
}


BStringView*
make_label(const char* text, bool bold = false)
{
	BStringView* view = new BStringView("label", text);
	if (bold)
		view->SetFont(be_bold_font);
	return view;
}


}	// namespace


void
put_setup(BMessage& message, const TankGame::Setup& setup)
{
	for (int i = 0; i < TankGame::kMostTanks; i++)
		message.AddInt32("player", setup.players[i]);
	message.AddInt32("rounds", setup.rounds);
	message.AddInt32("money", setup.money);
	message.AddInt32("gravity", setup.gravity);
	message.AddInt32("order", setup.order);
}


void
get_setup(const BMessage& message, TankGame::Setup& setup)
{
	TankGame::Setup read;
	for (int i = 0; i < TankGame::kMostTanks; i++)
		read.players[i] = message.GetInt32("player", i, -1);
	read.rounds = message.GetInt32("rounds", -1);
	read.money = message.GetInt32("money", -1);
	read.gravity = message.GetInt32("gravity", -1);
	read.order = message.GetInt32("order", -1);
	if (TankGame::IsGoodSetup(read))
		setup = read;
}


SetupWindow::SetupWindow(BWindow* game, const TankGame::Setup& setup)
	:
	BWindow(BRect(0, 0, 10, 10), B_TRANSLATE("New game"), B_TITLED_WINDOW,
		kWindowFlags),
	fGame(game)
{
	const char* const kNames[kPlayerChoices] = {
		B_TRANSLATE_COMMENT("Person", "Who has this tank"),
		B_TRANSLATE_COMMENT("Easy", "How well the computer plays"),
		B_TRANSLATE_COMMENT("Normal", "How well the computer plays"),
		B_TRANSLATE_COMMENT("Hard", "How well the computer plays"),
		B_TRANSLATE_COMMENT("Nobody", "Who has this tank")
	};
	const char* const kGravities[] = {
		B_TRANSLATE_COMMENT("Low", "Gravity"),
		B_TRANSLATE_COMMENT("Normal", "Gravity"),
		B_TRANSLATE_COMMENT("High", "Gravity")
	};
	const char* const kOrders[] = {
		B_TRANSLATE_COMMENT("Random", "Who goes first"),
		B_TRANSLATE_COMMENT("Leader", "Who goes first"),
		B_TRANSLATE_COMMENT("Last one", "Who goes first")
	};

	BGridView* tanks = new BGridView(B_USE_DEFAULT_SPACING,
		B_USE_SMALL_SPACING);
	for (int i = 0; i < TankGame::kMostTanks; i++) {
		int chosen = 0;
		while (kPlayers[chosen] != setup.players[i]
			&& chosen < kPlayerChoices - 1)
			chosen++;
		fPlayers[i] = make_choice("player", kNames, kPlayerChoices, chosen);
		BLayoutBuilder::Grid<>(tanks)
			.Add(new TankView(i), 0, i)
			.Add(make_label(tank_name(i), true), 1, i)
			.Add(fPlayers[i], 2, i);
	}

	fRounds = new BSpinner("rounds", NULL, NULL);
	fRounds->SetRange(TankGame::kLeastRounds, TankGame::kMostRounds);
	fRounds->SetValue(setup.rounds);
	BPopUpMenu* money = new BPopUpMenu("money");
	for (size_t i = 0; i < sizeof(kMoney) / sizeof(kMoney[0]); i++) {
		BMessage* message = new BMessage(kMsgChanged);
		message->AddInt32("money", kMoney[i]);
		BMenuItem* item = new BMenuItem(money_text(kMoney[i]), message);
		item->SetMarked(kMoney[i] == setup.money);
		money->AddItem(item);
	}
	if (money->FindMarked() == NULL)
		money->ItemAt(2)->SetMarked(true);
	fMoney = new BMenuField("money", NULL, money);
	fGravity = make_choice("gravity", kGravities, 3, setup.gravity);
	fOrder = make_choice("order", kOrders, 3, setup.order);

	BButton* cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(B_QUIT_REQUESTED));
	fStart = new BAccentButton("start", B_TRANSLATE_COMMENT("Start",
		"Begins the new game"), new BMessage(kMsgStart));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(tanks)
		.AddStrut(B_USE_SMALL_SPACING)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
			.Add(make_label(B_TRANSLATE("Rounds:")), 0, 0)
			.Add(fRounds, 1, 0)
			.Add(BSpaceLayoutItem::CreateGlue(), 2, 0)
			.Add(make_label(B_TRANSLATE("Money at the start:")), 0, 1)
			.Add(fMoney, 1, 1)
			.Add(make_label(B_TRANSLATE("Gravity:")), 0, 2)
			.Add(fGravity, 1, 2, 2)
			.Add(make_label(B_TRANSLATE("Who goes first:")), 0, 3)
			.Add(fOrder, 1, 3, 2)
			.End()
		.AddStrut(B_USE_DEFAULT_SPACING)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(fStart)
			.End();
	SetDefaultButton(fStart);
	_Update();
	CenterIn(game->Frame());
}


TankGame::Setup
SetupWindow::_Setup() const
{
	TankGame::Setup setup;
	for (int i = 0; i < TankGame::kMostTanks; i++)
		setup.players[i] = kPlayers[fPlayers[i]->Value()];
	setup.rounds = fRounds->Value();
	setup.money = 0;
	const BMenuItem* item = fMoney->Menu()->FindMarked();
	if (item != NULL)
		setup.money = item->Message()->GetInt32("money", 0);
	setup.gravity = fGravity->Value();
	setup.order = fOrder->Value();
	return setup;
}


// Two tanks, and one of them for a person
void
SetupWindow::_Update()
{
	const bool good = TankGame::IsGoodSetup(_Setup());
	fStart->SetEnabled(good);
	fStart->SetToolTip(good ? (const char*)NULL
		: B_TRANSLATE("Choose at least two tanks, one of them for a "
			"person."));
}


void
SetupWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgChanged:
			_Update();
			break;
		case kMsgStart:
		{
			// A number still being typed counts too.
			fRounds->SetValueFromText();
			BMessage start(kMsgSetup);
			put_setup(start, _Setup());
			fGame.SendMessage(&start);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}
		default:
			BWindow::MessageReceived(message);
			break;
	}
}
