/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * BeBattle: a board battle between five kinds of fighters, written anew
 * after the BeBattle that Jonathan Villemure made for BeOS in 1999.
 */


#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>

#include <string.h>
#include <time.h>

#include <algorithm>
#include <random>

#include <AboutPanel.h>
#include <GameController.h>
#include <GameSounds.h>
#include <R5Icons.h>

#include <GameApp.h>
#include <GameWindow.h>

#include "BattleField.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BeBattle"


namespace {


enum {
	kMsgPlayers = 'bbpl',
		// "computer": bool
	kMsgSound = 'bbsn',
	kMsgLook = 'bblk'
		// "old": bool
};

const int kFirstYear = 1999;
	// of the first BeBattle

enum {
	kWinSound = 6
};
// In the order of the sounds in BattleField, and the last one of a win
const char* const kSounds[] = { "step.wav", "shot.wav", "magic.wav",
	"hit.wav", "heal.wav", "fall.wav", "win.wav" };
const uint32 kSoundEvents[] = { BattleField::kStepSound,
	BattleField::kShotSound, BattleField::kMagicSound,
	BattleField::kHitSound, BattleField::kHealSound,
	BattleField::kFallSound };


class BattleWindow : public GameWindow {
public:
	BattleWindow()
		:
		GameWindow(B_TRANSLATE_SYSTEM_NAME("BeBattle"),
			"BeBattle_R5_settings", new BattleField()),
		fComputer(true),
		fSounds("sounds", kSounds, sizeof(kSounds) / sizeof(kSounds[0]))
	{
		fField = static_cast<BattleField*>(Field());
		for (int i = 1; i <= BattleGame::kMaxGroups; i++) {
			BString name(B_TRANSLATE_COMMENT("%count% a side",
				"How many fighters each player has"));
			name.ReplaceFirst("%count%", BString()
				<< i * (int)BattleGame::kKindCount);
			AddSize(name, "");
		}
		SetDefaultSize(1);
		AddButton(kButtonNew, R5_GLYPH_RELOAD, B_TRANSLATE("New game"));
		AddButton(kButtonSizes, R5_GLYPH_GRID,
			B_TRANSLATE("Number of fighters"));
		Begin();
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgPlayers:
				fComputer = message->GetBool("computer", true);
				fField->SetComputer(fComputer);
				Update();
				SaveSoon();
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
				fField->SetOldLook(old);
				ResizeToPreferred();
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
		fField->Start(Size() + 1, std::random_device()());
	}

	virtual void LoadChoices(const BMessage& game)
	{
		fComputer = game.GetBool("computer", true);
		fField->SetComputer(fComputer);
		fSounds.SetEnabled(game.GetBool("sound", true));
		fField->SetOldLook(game.GetBool("old look", false));
	}

	virtual void SaveChoices(BMessage& game)
	{
		game.AddBool("computer", fComputer);
		game.AddBool("sound", fSounds.IsEnabled());
		game.AddBool("old look", fField->IsOldLook());
	}

	virtual bool LoadGame(const BMessage& game)
	{
		const void* units;
		ssize_t size;
		if (game.FindData("units", B_RAW_TYPE, &units, &size) != B_OK
			|| size <= 0 || size % sizeof(BattleGame::Unit) != 0)
			return false;
		const int count = size / sizeof(BattleGame::Unit);
		if (count > 2 * BattleGame::kMaxGroups * BattleGame::kKindCount)
			return false;
		std::vector<BattleGame::Unit> copy(count);
		memcpy(copy.data(), units, size);
		return fField->Restore(copy.data(), count,
			game.GetUInt32("random", 1));
	}

	virtual void SaveGame(BMessage& game)
	{
		const BattleGame& battle = fField->Game();
		// Who moves next comes first; that is how it is found again.
		const std::vector<int> order = battle.Order();
		std::vector<BattleGame::Unit> units;
		for (size_t i = 0; i < order.size(); i++)
			units.push_back(battle.UnitAt(order[i]));
		if (units.empty())
			return;
		game.AddData("units", B_RAW_TYPE, units.data(),
			units.size() * sizeof(units[0]));
		game.AddUInt32("random", battle.Random());
	}

	virtual void FieldEvents(uint32 events)
	{
		for (size_t i = 0; i < sizeof(kSoundEvents) / sizeof(kSoundEvents[0]);
				i++) {
			if ((events & kSoundEvents[i]) != 0)
				fSounds.Play(i);
		}
		if ((events & BattleField::kTurnDone) != 0)
			FieldChanged();
	}

	virtual void CheckGame()
	{
		// The last blow is shown first.
		const BattleGame& game = fField->Game();
		if (IsEnded() || fField->IsBusy() || !game.IsOver())
			return;
		const int winner = game.Winner();
		if (winner == BattleGame::kNoPlayer) {
			EndGame(B_TRANSLATE("Nobody is left"),
				B_TRANSLATE("The last two went down together."),
				B_TRANSLATE("New game"), false);
			return;
		}
		const bool blue = winner == BattleGame::kBlue;
		BString text(B_TRANSLATE("Fighters left: %count%"));
		text.ReplaceFirst("%count%", BString() << game.CountAlive(winner));
		const char* title;
		if (fComputer) {
			title = blue ? B_TRANSLATE("You won!")
				: B_TRANSLATE("The computer won");
		} else {
			title = blue ? B_TRANSLATE("Blue won!")
				: B_TRANSLATE("Red won!");
		}
		const bool won = blue || !fComputer;
		if (won)
			fSounds.Play(kWinSound);
		EndGame(title, text, B_TRANSLATE("New game"), won);
	}

	virtual void Update()
	{
		if (fField->IsBusy())
			return;
		const BattleGame& game = fField->Game();
		const bool blue = game.Active() == BattleGame::kNobody
			? game.Winner() == BattleGame::kBlue
			: game.UnitAt(game.Active()).player == BattleGame::kBlue;
		BString left;
		left << game.CountAlive(BattleGame::kBlue) << " : "
			<< game.CountAlive(BattleGame::kRed);
		SetTop(blue ? B_TRANSLATE_COMMENT("Blue", "The player")
				: B_TRANSLATE_COMMENT("Red", "The player"),
			B_TRANSLATE_COMMENT("to move", "Under \"Blue\" or \"Red\""),
			left, B_TRANSLATE_COMMENT("fighters left",
				"Under \"8 : 9\", blue and red"));
		if (!IsEnded())
			fField->PlayComputer();
	}

	virtual void AddToMenu(BMenu* menu)
	{
		_AddItem(menu, B_TRANSLATE("Against the computer"), kMsgPlayers,
			"computer", true, fComputer);
		_AddItem(menu, B_TRANSLATE("Two players"), kMsgPlayers, "computer",
			false, !fComputer);
		menu->AddSeparatorItem();
		_AddItem(menu, B_TRANSLATE("New look"), kMsgLook, "old", false,
			!fField->IsOldLook());
		_AddItem(menu, B_TRANSLATE("Look of 1999"), kMsgLook, "old", true,
			fField->IsOldLook());
		menu->AddSeparatorItem();
		_AddItem(menu, B_TRANSLATE("Sound"), kMsgSound, "sound", true,
			fSounds.IsEnabled());
	}

	virtual void HandleController(uint32 pressed, int32 direction)
	{
		if (IsDown(pressed, B_CONTROLLER_BUTTON_LEFT_SHOULDER)
			|| IsDown(pressed, B_CONTROLLER_BUTTON_B))
			fField->StepAction(-1);
		else if (IsDown(pressed, B_CONTROLLER_BUTTON_RIGHT_SHOULDER)
			|| IsDown(pressed, B_CONTROLLER_BUTTON_X))
			fField->StepAction(1);
		else
			GameWindow::HandleController(pressed, direction);
	}

	virtual void ShowHelp()
	{
		const HelpText kTexts[] = {
			{ B_TRANSLATE("The game"),
				B_TRANSLATE("Blue and red have the same fighters: robots, "
					"bulls, wizards, genies and gremlins. Whoever has the "
					"last one standing wins.") },
			{ B_TRANSLATE("A turn"),
				B_TRANSLATE("The fighter with the ring has the turn. Choose "
					"what it does at the side, then click a square or a "
					"fighter. The colored squares are within its reach. It "
					"can move or do something else, not both.") },
			{ B_TRANSLATE("Rest"),
				B_TRANSLATE("After a turn a fighter rests. The bigger the "
					"action, the longer it rests, and the later its next "
					"turn. The row \"Next\" shows who follows.") },
			{ B_TRANSLATE("Health"),
				B_TRANSLATE("Every fighter starts with 10 health. A robot "
					"can repair itself, and a genie can heal its friends. "
					"Point at a fighter to see how it is doing.") },
			{ B_TRANSLATE("What can happen to a fighter"),
				B_TRANSLATE("Poison takes 2 health after each of its turns. "
					"A stunned fighter has to wait longer for its turn. A "
					"slow one has fewer turns, a fast one more. The genie's "
					"\"Purify\" takes all of that away, also what was "
					"good.") },
			{ B_TRANSLATE("Changing sides"),
				B_TRANSLATE("A wizard can win an enemy over. The weaker it "
					"is, the better the chance. It never works on a fighter "
					"in full health.") },
			{ B_TRANSLATE("Keyboard"),
				B_TRANSLATE("The keys 1 to 6 choose an action. With the "
					"arrow keys you choose a square, and Enter or the space "
					"bar does it.") },
			{ B_TRANSLATE("Game controller"),
				B_TRANSLATE("The stick or the direction buttons choose a "
					"square, and A does it. B and X go through the "
					"actions, and so do the shoulder buttons.") }
		};
		ShowHelpTexts(kTexts, sizeof(kTexts) / sizeof(kTexts[0]));
	}

private:
	void _AddItem(BMenu* menu, const char* label, uint32 what,
		const char* name, bool value, bool marked)
	{
		BMessage* message = new BMessage(what);
		message->AddBool(name, value);
		BMenuItem* item = new BMenuItem(label, message);
		item->SetMarked(marked);
		menu->AddItem(item);
	}

	BattleField*		fField;
	bool				fComputer;
		// plays red
	GameSounds			fSounds;
};


class BattleApp : public GameApp {
public:
	BattleApp()
		:
		GameApp("application/x-vnd.BeBattle",
			B_TRANSLATE_SYSTEM_NAME("BeBattle"))
			// the signature of the first BeBattle
	{
	}

protected:
	virtual GameWindow* MakeWindow()
	{
		return new BattleWindow();
	}

	virtual const char* VersionNote() const
	{
		return B_TRANSLATE("New version for R5 Operating System");
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE(
			"A board battle between five kinds of fighters."));
		const time_t now = time(NULL);
		struct tm date;
		localtime_r(&now, &date);
		BString age(B_TRANSLATE("The original is %years% years old"));
		age.ReplaceFirst("%years%", BString()
			<< std::max(26, date.tm_year + 1900 - kFirstYear));
			// a clock that is not set must not make it young
		BString maker(B_TRANSLATE_COMMENT("%name%, for BeOS in %year%",
			"Who made the first BeBattle"));
		maker.ReplaceFirst("%name%", "Jonathan Villemure");
		maker.ReplaceFirst("%year%", BString() << kFirstYear);
		about->AddInfo(age, maker);
	}
};


}	// namespace


int
main()
{
	BattleApp app;
	app.Run();
	return 0;
}
