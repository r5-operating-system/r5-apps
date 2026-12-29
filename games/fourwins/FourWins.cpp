/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * 4 Wins: four discs in a row, against the computer or with two. Written
 * anew; Michael Pfeiffer made a 4 Wins for BeOS in 1999.
 */


#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>

#include <time.h>

#include <algorithm>
#include <random>

#include <AboutPanel.h>
#include <GameController.h>
#include <GameSounds.h>
#include <R5Icons.h>

#include <GameApp.h>
#include <GameWindow.h>

#include "FourField.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "4 Wins"


namespace {


enum {
	kMsgSound = 'fwsn',
	kMsgFirst = 'fwfs'
		// "first": int32, a player
};

const int kFirstYear = 1999;
	// of the first 4 Wins
const int kTwoPlayers = FourGame::kLevelCount;
	// the size after the levels of the computer

const char* const kSounds[] = { "drop.wav", "win.wav", "lost.wav" };
enum {
	kDropSound = 0,
	kWinSound,
	kLostSound
};


class FourWindow : public GameWindow {
public:
	FourWindow()
		:
		GameWindow(B_TRANSLATE_SYSTEM_NAME("4 Wins"), "FourWins_settings",
			new FourField()),
		fFirst(FourGame::kYellow),
		fNextOfTwo(FourGame::kYellow),
		fGamesWon(),
		fRandom(std::random_device()()),
		fSounds("sounds", kSounds, sizeof(kSounds) / sizeof(kSounds[0]))
	{
		fField = static_cast<FourField*>(Field());
		AddSize(B_TRANSLATE_COMMENT("Easy", "How well the computer plays"),
			"");
		AddSize(B_TRANSLATE_COMMENT("Normal", "How well the computer plays"),
			"");
		AddSize(B_TRANSLATE_COMMENT("Hard", "How well the computer plays"),
			"");
		AddSize(B_TRANSLATE("Two players"), "");
		SetDefaultSize(FourGame::kNormal);
		AddButton(kButtonUndo, R5_GLYPH_UNDO, B_TRANSLATE("Take back"));
		AddButton(kButtonCheck, R5_GLYPH_LIGHT_BULB, B_TRANSLATE("Hint"));
		AddButton(kButtonNew, R5_GLYPH_RELOAD, B_TRANSLATE("New game"));
		AddButton(kButtonSizes, R5_GLYPH_GRID,
			B_TRANSLATE("Who you play against"));
		Begin();
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgFirst:
				fFirst = message->GetInt32("first", FourGame::kYellow)
					== FourGame::kBlue ? FourGame::kBlue : FourGame::kYellow;
				// A game that the person has begun goes on.
				if (!fField->CanTakeBack() && !IsEnded())
					StartNewGame();
				SaveSoon();
				break;
			case kMsgSound:
				fSounds.SetEnabled(!fSounds.IsEnabled());
				SaveSoon();
				break;
			default:
				GameWindow::MessageReceived(message);
				break;
		}
	}

protected:
	virtual void NewGame()
	{
		fField->SetComputer(!_IsForTwo());
		fField->Start(_IsForTwo() ? fNextOfTwo : fFirst);
	}

	virtual bool StepMoves(MoveStep step)
	{
		return step == kOneBack && fField->TakeBack();
	}

	virtual void ButtonPressed()
	{
		if (!IsEnded())
			fField->ShowHint(fRandom);
	}

	virtual void LoadChoices(const BMessage& game)
	{
		fSounds.SetEnabled(game.GetBool("sound", true));
		fFirst = game.GetInt32("first", FourGame::kYellow)
			== FourGame::kBlue ? FourGame::kBlue : FourGame::kYellow;
		for (int i = 0; i <= kTwoPlayers; i++) {
			for (int player = 0; player < 2; player++) {
				fGamesWon[i][player] = std::max((int32)0,
					game.GetInt32("won", 2 * i + player, 0));
			}
		}
	}

	virtual void SaveChoices(BMessage& game)
	{
		game.AddBool("sound", fSounds.IsEnabled());
		game.AddInt32("first", fFirst);
		for (int i = 0; i <= kTwoPlayers; i++) {
			for (int player = 0; player < 2; player++)
				game.AddInt32("won", fGamesWon[i][player]);
		}
	}

	virtual bool LoadGame(const BMessage& game)
	{
		const char* moves;
		if (game.FindString("moves", &moves) != B_OK)
			return false;
		fField->SetComputer(!_IsForTwo());
		return fField->Restore(game.GetInt32("began", FourGame::kYellow),
			moves);
	}

	virtual void SaveGame(BMessage& game)
	{
		game.AddString("moves", fField->Game().Moves().c_str());
		game.AddInt32("began", fField->Game().First());
	}

	virtual void FieldEvents(uint32 events)
	{
		if ((events & FourField::kDiscDown) != 0)
			fSounds.Play(kDropSound);
		if ((events & FourField::kTurnDone) != 0)
			FieldChanged();
	}

	virtual void CheckGame()
	{
		// The last disc falls first.
		const FourGame& game = fField->Game();
		if (IsEnded() || fField->IsBusy() || !game.IsOver())
			return;
		const char* again = B_TRANSLATE("Play again");
		if (_IsForTwo())
			fNextOfTwo = 1 - game.First();
		const int winner = game.Winner();
		if (winner == FourGame::kNobody) {
			EndGame(B_TRANSLATE("A draw"), B_TRANSLATE(
				"The board is full, and nobody has four in a row."), again,
				false);
			return;
		}
		fGamesWon[Size()][winner]++;
		const bool won = _IsForTwo() || winner == FourGame::kYellow;
		fSounds.Play(won ? kWinSound : kLostSound);
		BString text(B_TRANSLATE("Turns: %count%"));
		const char* title = B_TRANSLATE("The computer won");
		if (_IsForTwo()) {
			title = winner == FourGame::kYellow ? B_TRANSLATE("Yellow won!")
				: B_TRANSLATE("Blue won!");
		} else if (won) {
			title = B_TRANSLATE("You won!");
			text = B_TRANSLATE_COMMENT("In %count% turns, against %level%",
				"%level% is \"Easy\", \"Normal\" or \"Hard\"");
			text.ReplaceFirst("%level%", SizeName());
		}
		text.ReplaceFirst("%count%", BString() << game.CountOf(winner));
		EndGame(title, text, again, won);
	}

	virtual void Update()
	{
		const FourGame& game = fField->Game();
		const bool busy = fField->IsBusy();
		// While a disc falls it is still that player's turn.
		const int player = busy ? 1 - game.Turn() : game.Turn();
		BString won;
		won << fGamesWon[Size()][FourGame::kYellow] << " : "
			<< fGamesWon[Size()][FourGame::kBlue];
		const char* title;
		const char* note;
		if (game.IsOver() && !busy) {
			const int winner = game.Winner();
			title = winner == FourGame::kNobody ? B_TRANSLATE("A draw")
				: _Name(winner);
			note = winner == FourGame::kNobody
				? B_TRANSLATE("the board is full")
				: B_TRANSLATE_COMMENT("has four in a row",
					"Under \"Yellow\" or \"Blue\"");
		} else if (_IsForTwo()) {
			title = _Name(player);
			note = B_TRANSLATE_COMMENT("to move",
				"Under \"Yellow\" or \"Blue\"");
		} else if (player == FourGame::kYellow) {
			title = B_TRANSLATE("Your turn");
			note = B_TRANSLATE("you are yellow");
		} else {
			title = B_TRANSLATE_COMMENT("Computer", "Who has the turn");
			note = B_TRANSLATE("it is blue");
		}
		SetTop(title, note, won, B_TRANSLATE_COMMENT("games won",
			"Under \"2 : 1\", yellow and blue"));
		const bool plays = !busy && !game.IsOver()
			&& !fField->IsComputersTurn();
		EnableButton(kButtonUndo, plays && fField->CanTakeBack());
		EnableButton(kButtonCheck, plays);
		if (!IsEnded() && !busy && !_IsForTwo())
			fField->PlayComputer((FourGame::Level)Size(), fRandom);
	}

	virtual void AddToMenu(BMenu* menu)
	{
		// Two players begin by turns.
		if (!_IsForTwo()) {
			_AddFirst(menu, B_TRANSLATE("You begin"), FourGame::kYellow);
			_AddFirst(menu, B_TRANSLATE("The computer begins"),
				FourGame::kBlue);
			menu->AddSeparatorItem();
		}
		BMenuItem* sound = new BMenuItem(B_TRANSLATE("Sound"),
			new BMessage(kMsgSound));
		sound->SetMarked(fSounds.IsEnabled());
		menu->AddItem(sound);
	}

	virtual void HandleController(uint32 pressed, int32 direction)
	{
		if (IsDown(pressed, B_CONTROLLER_BUTTON_X))
			ButtonPressed();
		else
			GameWindow::HandleController(pressed, direction);
	}

	virtual void ShowHelp()
	{
		const HelpText kTexts[] = {
			{ B_TRANSLATE("The game"),
				B_TRANSLATE("Two players drop discs into the board by "
					"turns. Whoever has four in a row first wins: up, to "
					"the side or on a slope.") },
			{ B_TRANSLATE("A turn"),
				B_TRANSLATE("Click a column. The disc falls to the lowest "
					"free place.") },
			{ B_TRANSLATE("The computer"),
				B_TRANSLATE("Easy overlooks things now and then. Normal "
					"looks a few turns ahead. Hard looks as far as it "
					"can.") },
			{ B_TRANSLATE("Who begins"),
				B_TRANSLATE("Choose it in the menu with the three dots. "
					"Two players begin by turns.") },
			{ B_TRANSLATE("Hint"),
				B_TRANSLATE("The light bulb shows where Hard would play. "
					"You can also take your last turn back, until the "
					"game is over.") },
			{ B_TRANSLATE("Keyboard"),
				B_TRANSLATE("The keys 1 to 7 drop a disc into that column. "
					"Or choose one with the left and right arrow keys, and "
					"press the down arrow, Enter or the space bar. "
					"Backspace takes a turn back.") },
			{ B_TRANSLATE("Game controller"),
				B_TRANSLATE("The stick or the direction buttons choose a "
					"column, and A drops the disc. B takes a turn back and "
					"X gives a hint.") }
		};
		ShowHelpTexts(kTexts, sizeof(kTexts) / sizeof(kTexts[0]));
	}

private:
	bool _IsForTwo() const
	{
		return Size() == kTwoPlayers;
	}

	static const char* _Name(int player)
	{
		return player == FourGame::kYellow
			? B_TRANSLATE_COMMENT("Yellow", "The player")
			: B_TRANSLATE_COMMENT("Blue", "The player");
	}

	void _AddFirst(BMenu* menu, const char* label, int player)
	{
		BMessage* message = new BMessage(kMsgFirst);
		message->AddInt32("first", player);
		BMenuItem* item = new BMenuItem(label, message);
		item->SetMarked(fFirst == player);
		menu->AddItem(item);
	}

	FourField*			fField;
	int32				fFirst;
		// against the computer
	int32				fNextOfTwo;
	int32				fGamesWon[kTwoPlayers + 1][2];
	uint32				fRandom;
	GameSounds			fSounds;
};


class FourApp : public GameApp {
public:
	FourApp()
		:
		GameApp("application/x-vnd.r5-FourWins",
			B_TRANSLATE_SYSTEM_NAME("4 Wins"))
	{
	}

protected:
	virtual GameWindow* MakeWindow()
	{
		return new FourWindow();
	}

	virtual const char* VersionNote() const
	{
		return B_TRANSLATE("New version for R5 Operating System");
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE(
			"Be the first with four in a row."));
		const time_t now = time(NULL);
		struct tm date;
		localtime_r(&now, &date);
		BString age(B_TRANSLATE("The original is %years% years old"));
		age.ReplaceFirst("%years%", BString()
			<< std::max(27, date.tm_year + 1900 - kFirstYear));
			// a clock that is not set must not make it young
		BString maker(B_TRANSLATE_COMMENT("%name%, for BeOS in %year%",
			"Who made the first 4 Wins"));
		maker.ReplaceFirst("%name%", "Michael Pfeiffer");
		maker.ReplaceFirst("%year%", BString() << kFirstYear);
		about->AddInfo(age, maker);
	}
};


}	// namespace


int
main()
{
	FourApp app;
	app.Run();
	return 0;
}
