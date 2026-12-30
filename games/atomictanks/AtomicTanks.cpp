/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Atomic Tanks: shoot the other tanks off the hills. Made new after an
 * idea of 2000 for BeOS (docs/LICENSING.md); nothing of that game is in it.
 */


#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <String.h>

#include <time.h>

#include <algorithm>
#include <random>

#include <AboutPanel.h>
#include <GameController.h>
#include <GameSounds.h>
#include <R5Icons.h>

#include <GameApp.h>
#include <GameWindow.h>

#include "SetupWindow.h"
#include "TankControls.h"
#include "TankField.h"
#include "TankTexts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Atomic Tanks"


namespace {


typedef TankGame T;

enum {
	kMsgSound = 'tksn',
	kMsgLook = 'tklk',
		// "old": bool
	kMsgNewGame = 'tkng'
};

const int kFirstYear = 2000;
	// of the first Atomic Tanks

const char* const kSounds[] = { "fire.wav", "blast.wav", "boom.wav",
	"ping.wav", "pop.wav", "land.wav", "buy.wav", "win.wav" };
const uint32 kSoundEvents[] = { T::kFired, T::kSmallBlast,
	T::kLargeBlast | T::kBlownUp, T::kThrownBack, T::kFellApart, T::kLanded,
	TankField::kBought };
const int32 kWinSound = 7;


class TankWindow : public GameWindow {
public:
	TankWindow()
		:
		GameWindow(B_TRANSLATE_SYSTEM_NAME("Atomic Tanks"),
			"AtomicTanks_settings", new TankField()),
		fControls(new TankControls()),
		fSetup(T::FirstSetup()),
		fRoundCard(false),
		fRandom(std::random_device()()),
		fSounds("sounds", kSounds, sizeof(kSounds) / sizeof(kSounds[0]))
	{
		fField = static_cast<TankField*>(Field());
		AddRow(fControls);
		AddButton(kButtonCheck, R5_GLYPH_RELOAD,
			B_TRANSLATE("New game" B_UTF8_ELLIPSIS));
		AddButton(kButtonScores, R5_GLYPH_TROPHY,
			B_TRANSLATE("High scores"));
		UseScores(BGameKit::B_HIGH_SCORE_HIGHER_FIRST, false,
			B_TRANSLATE_COMMENT("HIGH SCORES", "In capitals A to Z only: "
				"the letters are drawn in pixels"),
			B_TRANSLATE_COMMENT("POINTS", "In capitals A to Z only"));
		AddShortcut('N', B_COMMAND_KEY, new BMessage(kMsgNewGame));
		Begin();
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgAim:
			{
				if (_TakeAim())
					fField->MakeFocus(true);
				break;
			}
			case kMsgWeapon:
				fField->ChooseWeapon(message->GetInt32("item", 0));
				fField->MakeFocus(true);
				break;
			case kMsgShield:
				fField->RaiseShield(message->GetInt32("item", 0));
				fField->MakeFocus(true);
				break;
			case kMsgFire:
				// A number still being typed counts too.
				fControls->TakeTyped();
				_TakeAim();
				fField->Fire();
				fField->MakeFocus(true);
				break;
			case kMsgNewGame:
				ButtonPressed();
				break;
			case kMsgSetup:
				get_setup(*message, fSetup);
				StartNewGame();
				fField->MakeFocus(true);
				break;
			case kMsgSound:
				fSounds.SetEnabled(!fSounds.IsEnabled());
				SaveSoon();
				break;
			case kMsgLook:
			{
				const bool old = message->GetBool("old", false);
				if (old == fField->IsOldLook())
					break;
				_SetOldLook(old);
				ResizeToField();
				SaveSoon();
				break;
			}
			default:
				GameWindow::MessageReceived(message);
				break;
		}
	}

protected:
	virtual void NewGame()
	{
		fRoundCard = false;
		fField->Start(fSetup, fRandom());
	}

	virtual void ButtonPressed()
	{
		if (fSetupWindow.IsValid()) {
			BMessage activate(B_SET_PROPERTY);
			activate.AddSpecifier("Active");
			activate.AddBool("data", true);
			fSetupWindow.SendMessage(&activate);
			return;
		}
		SetupWindow* window = new SetupWindow(this, fSetup);
		fSetupWindow = BMessenger(window);
		window->Show();
	}

	virtual void CheckGame()
	{
		if (IsEnded() || fRoundCard || fField->IsBusy())
			return;
		TankGame game = fField->Game();
		if (game.GetPhase() == T::kRoundOver) {
			if (game.Round() < fSetup.rounds) {
				fRoundCard = true;
				const int winner = game.RoundWinner();
				BString title(B_TRANSLATE("Nobody won this round"));
				if (winner != T::kNobody) {
					title = B_TRANSLATE_COMMENT("%tank% wins round %number%",
						"%tank% is \"Blue\", \"Red\" and so on");
					title.ReplaceFirst("%tank%", tank_name(winner));
					title.ReplaceFirst("%number%", BString()
						<< game.Round());
				}
				fField->ShowCard(title, _Standings(game),
					B_TRANSLATE("To the shop"), false);
				return;
			}
			fField->GoOn();
				// comes back here
			return;
		}
		if (game.GetPhase() == T::kGameOver)
			_End(game);
	}

	virtual void CardChosen()
	{
		if (!fRoundCard) {
			GameWindow::CardChosen();
			return;
		}
		fRoundCard = false;
		fField->HideCard();
		fField->GoOn();
	}

	virtual void FieldEvents(uint32 events)
	{
		for (size_t i = 0; i < sizeof(kSoundEvents) / sizeof(kSoundEvents[0]);
				i++) {
			if ((events & kSoundEvents[i]) != 0)
				fSounds.Play(i);
		}
		if ((events & (T::kLargeBlast | T::kBlownUp)) != 0)
			Rumble(BGameKit::B_RUMBLE_DOUBLE_PULSE);
		else if ((events & T::kFired) != 0)
			Rumble(BGameKit::B_RUMBLE_TICK);
		FieldChanged();
	}

	// Games of as many rounds are on one list.
	virtual BString Variant() const
	{
		return BString("ROUNDS-") << fSetup.rounds;
	}

	virtual void LoadChoices(const BMessage& game)
	{
		fSounds.SetEnabled(game.GetBool("sound", true));
		get_setup(game, fSetup);
		_SetOldLook(game.GetBool("old look", false));
	}

	virtual void SaveChoices(BMessage& game)
	{
		game.AddBool("sound", fSounds.IsEnabled());
		game.AddBool("old look", fField->IsOldLook());
		put_setup(game, fSetup);
	}

	virtual bool LoadGame(const BMessage& game)
	{
		const char* text;
		if (game.FindString("tanks", &text) != B_OK
			|| !fField->Restore(text))
			return false;
		fSetup = fField->Game().GetSetup();
		return true;
	}

	virtual void SaveGame(BMessage& game)
	{
		game.AddString("tanks", fField->Kept());
	}

	virtual void Update()
	{
		const TankGame game = fField->Game();
		const T::Tank& tank = game.TankAt(game.Turn());
		BString rounds(B_TRANSLATE_COMMENT("of %number%",
			"Under \"Round 2\""));
		rounds.ReplaceFirst("%number%", BString() << fSetup.rounds);
		if (game.GetPhase() == T::kBuying) {
			BString buys(B_TRANSLATE_COMMENT("buys for round %number%",
				"Under \"Blue\", the name of a tank"));
			buys.ReplaceFirst("%number%", BString() << game.Round() + 1);
			SetTop(tank_name(game.Buyer()), buys, money_text(tank.money),
				B_TRANSLATE_COMMENT("left to spend",
					"Under an amount of money"));
		} else {
			BString round(B_TRANSLATE("Round %number%"));
			round.ReplaceFirst("%number%", BString() << game.Round());
			const char* note = B_TRANSLATE_COMMENT("fires",
				"Under \"Blue\", the name of a tank");
			if (game.GetPhase() == T::kAiming) {
				note = tank.player == T::kPerson
					? B_TRANSLATE_COMMENT("to fire",
						"Under \"Blue\", the name of a tank: it has the "
						"turn")
					: B_TRANSLATE_COMMENT("the computer aims",
						"Under \"Blue\", the name of a tank");
			} else if (game.GetPhase() != T::kFiring)
				note = "";
			SetTop(note[0] == '\0' ? "" : tank_name(game.Turn()), note,
				round, rounds);
		}
		fControls->Update(game, fField->IsPersonsTurn());
	}

	virtual void HandleController(uint32 pressed, int32 direction)
	{
		const T::Phase phase = fField->Game().GetPhase();
		if (IsEnded() || fRoundCard || phase == T::kBuying) {
			if (phase == T::kBuying
				&& IsDown(pressed, B_CONTROLLER_BUTTON_X))
				fField->BuyHere(true);
			else if (!IsDown(pressed, B_CONTROLLER_BUTTON_X)
				&& !IsDown(pressed, B_CONTROLLER_BUTTON_B))
				GameWindow::HandleController(pressed, direction);
			return;
		}
		switch (direction) {
			case kStickLeft:
				fField->Turn(3, 0);
				break;
			case kStickRight:
				fField->Turn(-3, 0);
				break;
			case kStickUp:
				fField->Turn(0, 20);
				break;
			case kStickDown:
				fField->Turn(0, -20);
				break;
		}
		if (IsDown(pressed, B_CONTROLLER_BUTTON_A))
			fField->Fire();
		else if (IsDown(pressed, B_CONTROLLER_BUTTON_X))
			fField->StepWeapon(1);
		else if (IsDown(pressed, B_CONTROLLER_BUTTON_B))
			fField->RaiseShield(T::kNobody);
	}

	virtual void AddToMenu(BMenu* menu)
	{
		_AddItem(menu, B_TRANSLATE("New look"), kMsgLook, false,
			!fField->IsOldLook());
		_AddItem(menu, B_TRANSLATE("Look of 2000"), kMsgLook, true,
			fField->IsOldLook());
		menu->AddSeparatorItem();
		_AddItem(menu, B_TRANSLATE("Sound"), kMsgSound, true,
			fSounds.IsEnabled());
	}

	virtual void ShowHelp()
	{
		const HelpText kTexts[] = {
			{ B_TRANSLATE("The game"),
				B_TRANSLATE("Two to four tanks stand in the hills and fire "
					"by turns. The last one that is whole wins the round. "
					"Hills break, and a tank falls when the ground below "
					"it goes.") },
			{ B_TRANSLATE("Aiming"),
				B_TRANSLATE("Choose the angle and the power, and press "
					"Fire. Dots show where the last shot went.") },
			{ B_TRANSLATE("The shop"),
				B_TRANSLATE("Every hit gives money. Between two rounds you "
					"buy weapons and protection with it. What you do not "
					"use, you keep.") },
			{ B_TRANSLATE("Weapons"),
				B_TRANSLATE("A spread fires more missiles at once. A roller "
					"rolls down the hill. A cluster falls apart in the "
					"air, and a funky bomb throws new bombs around.") },
			{ B_TRANSLATE("Protection"),
				B_TRANSLATE("A shield takes the damage until it is used up. "
					"Putting one up costs no turn. A Deflector Shield "
					"throws missiles back. A parachute opens by itself "
					"when you fall.") },
			{ B_TRANSLATE("Points"),
				B_TRANSLATE("All damage that you do counts as points. A "
					"tank that you blow up gives 50 more, and a round that "
					"you win 100. There is a list of high scores for each "
					"number of rounds.") },
			{ B_TRANSLATE("Keyboard"),
				B_TRANSLATE("The left and right arrow keys turn the barrel, "
					"up and down change the power. Hold Shift for larger "
					"steps. Page Up and Page Down choose the weapon, S "
					"puts up a shield, and the space bar fires. In the "
					"shop Enter buys and Delete gives back.") },
			{ B_TRANSLATE("Mouse"),
				B_TRANSLATE("Drag in the field to aim: farther from your "
					"tank is more power. The right button fires.") },
			{ B_TRANSLATE("Game controller"),
				B_TRANSLATE("The stick aims and A fires. X takes the next "
					"weapon, B puts up a shield and Y shows the high "
					"scores. In the shop A buys and X gives back.") }
		};
		ShowHelpTexts(kTexts, sizeof(kTexts) / sizeof(kTexts[0]));
	}

private:
	// What the numbers in the row say. Whether one was typed: after a step
	// with the arrows of the row the keys stay there.
	bool _TakeAim()
	{
		int32 angle;
		int32 power;
		bool typed;
		if (!fControls->GetAim(angle, power, typed))
			return false;
		fField->Aim(angle, power);
		return typed;
	}

	// The old look has its own texts at the top of the field.
	void _SetOldLook(bool old)
	{
		fField->SetOldLook(old);
		ShowRow(!old);
	}

	// "Red 520 · Blue 410", the best one first
	static BString _Standings(const TankGame& game)
	{
		int order[T::kMostTanks];
		int count = 0;
		for (int i = 0; i < T::kMostTanks; i++) {
			if (game.TankAt(i).player != T::kAbsent)
				order[count++] = i;
		}
		std::stable_sort(order, order + count, [&](int a, int b) {
			return game.TankAt(a).score > game.TankAt(b).score;
		});
		BString text;
		for (int i = 0; i < count; i++) {
			if (i > 0)
				text << " \xc2\xb7 ";
			text << tank_name(order[i]) << " "
				<< game.TankAt(order[i]).score;
		}
		return text;
	}

	void _End(const TankGame& game)
	{
		const int leader = game.Leader();
		// The best person is on the list, whoever won.
		int64 score = 0;
		for (int i = 0; i < T::kMostTanks; i++) {
			if (game.TankAt(i).player == T::kPerson)
				score = std::max(score, (int64)game.TankAt(i).score);
		}
		BString title(B_TRANSLATE("A draw"));
		if (leader != T::kNobody) {
			title = B_TRANSLATE_COMMENT("%tank% won!",
				"%tank% is \"Blue\", \"Red\" and so on");
			title.ReplaceFirst("%tank%", tank_name(leader));
		}
		const bool won = leader != T::kNobody
			&& game.TankAt(leader).player == T::kPerson;
		if (won)
			fSounds.Play(kWinSound);
		EndGame(title, _Standings(game), B_TRANSLATE("Play again"), won,
			score);
	}

	void _AddItem(BMenu* menu, const char* label, uint32 what, bool old,
		bool marked)
	{
		BMessage* message = new BMessage(what);
		message->AddBool("old", old);
		BMenuItem* item = new BMenuItem(label, message);
		item->SetMarked(marked);
		menu->AddItem(item);
	}

	TankField*			fField;
	TankControls*		fControls;
	TankGame::Setup		fSetup;
	bool				fRoundCard;
		// is up, between two rounds
	std::mt19937		fRandom;
	BMessenger			fSetupWindow;
	GameSounds			fSounds;
};


class TankApp : public GameApp {
public:
	TankApp()
		:
		GameApp("application/x-vnd.r5-AtomicTanks",
			B_TRANSLATE_SYSTEM_NAME("Atomic Tanks"))
	{
	}

protected:
	virtual GameWindow* MakeWindow()
	{
		return new TankWindow();
	}

	virtual const char* VersionNote() const
	{
		return B_TRANSLATE("New version for R5 Operating System");
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE(
			"Shoot the other tanks off the hills."));
		const time_t now = time(NULL);
		struct tm date;
		localtime_r(&now, &date);
		BString age(B_TRANSLATE("The original is %years% years old"));
		age.ReplaceFirst("%years%", BString()
			<< std::max(26, date.tm_year + 1900 - kFirstYear));
			// a clock that is not set must not make it young
		BString maker(B_TRANSLATE("%name%, for BeOS in %year%"));
		maker.ReplaceFirst("%name%", "Steve Condie");
		maker.ReplaceFirst("%year%", BString() << kFirstYear);
		about->AddInfo(age, maker);
	}
};


}	// namespace


int
main()
{
	TankApp app;
	app.Run();
	return 0;
}
