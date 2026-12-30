/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Abombniball: a ball defuses bombs on a floor that falls apart. Written
 * anew after the game that Martin Donlon made in 2001.
 */


#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>

#include <time.h>

#include <algorithm>

#include <AboutPanel.h>
#include <GameController.h>
#include <GameSounds.h>
#include <R5Icons.h>

#include <GameApp.h>
#include <GameWindow.h>

#include "AbombField.h"
#include "AbombLevels.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Abombniball"


namespace {


enum {
	kMsgSound = 'absn',
	kMsgLook = 'ablk'
		// "old": bool
};

const int kFirstYear = 2001;
	// of the first Abombniball

const char* const kSounds[] = { "roll.wav", "jump.wav", "defuse.wav",
	"tick.wav", "boom.wav", "fall.wav", "win.wav" };
const uint32 kSoundEvents[] = { AbombGame::kStepped, AbombGame::kJumped,
	AbombGame::kDefused, AbombField::kTick,
	AbombGame::kWrongBomb | AbombGame::kTooLate, AbombGame::kFell,
	AbombGame::kDone };


class AbombWindow : public GameWindow {
public:
	AbombWindow()
		:
		GameWindow(B_TRANSLATE_SYSTEM_NAME("Abombniball"),
			"Abombniball_settings", new AbombField()),
		fNextLevel(-1),
		fSounds("sounds", kSounds, sizeof(kSounds) / sizeof(kSounds[0]))
	{
		fField = static_cast<AbombField*>(Field());
		// The clock only runs while the ball can move, so there is no sign
		// for "ready": the whole floor is in view.
		fField->SetSigns("", "", B_TRANSLATE("Paused"),
			B_TRANSLATE("Press P to go on"));
		for (int i = 1; i <= kAbombLevelCount; i++) {
			BString name(B_TRANSLATE("Level %number%"));
			name.ReplaceFirst("%number%", BString() << i);
			AddSize(name, BString("LEVEL-") << i);
		}
		SetDefaultSize(0);
		AddButton(kButtonNew, R5_GLYPH_RELOAD,
			B_TRANSLATE("Start this level again"));
		AddButton(kButtonSizes, R5_GLYPH_GRID, B_TRANSLATE("Levels"));
		AddButton(kButtonScores, R5_GLYPH_TROPHY,
			B_TRANSLATE("High scores"));
		UseScores(BGameKit::B_HIGH_SCORE_HIGHER_FIRST, false,
			B_TRANSLATE_COMMENT("HIGH SCORES", "In capitals A to Z only: "
				"the letters are drawn in pixels"),
			B_TRANSLATE_COMMENT("POINTS", "In capitals A to Z only"));
		Begin();
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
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
		// After a level that was done comes the next one, unless another
		// was chosen meanwhile.
		if (fNextLevel == Size() + 1)
			SetDefaultSize(fNextLevel % kAbombLevelCount);
		fNextLevel = -1;
		fField->Start(Size(), BestScore());
	}

	virtual void CardChosen()
	{
		if (fField->GetStatus().end == AbombGame::kDone)
			fNextLevel = Size() + 1;
		GameWindow::CardChosen();
	}

	virtual void LoadChoices(const BMessage& game)
	{
		fSounds.SetEnabled(game.GetBool("sound", true));
		fField->SetOldLook(game.GetBool("old look", false));
	}

	virtual void SaveChoices(BMessage& game)
	{
		game.AddBool("sound", fSounds.IsEnabled());
		game.AddBool("old look", fField->IsOldLook());
	}

	virtual void FieldEvents(uint32 events)
	{
		for (size_t i = 0; i < sizeof(kSoundEvents) / sizeof(kSoundEvents[0]);
				i++) {
			if ((events & kSoundEvents[i]) != 0)
				fSounds.Play(i);
		}
		if ((events & AbombGame::kDefused) != 0)
			Rumble(BGameKit::B_RUMBLE_TICK);
		const AbombField::Status status = fField->GetStatus();
		if (status.end != 0 && !IsEnded())
			_End(status);
		Update();
	}

	virtual void Activated(bool active)
	{
		if (!active)
			fField->Pause();
	}

	virtual void MenuOpened()
	{
		fField->Pause();
	}

	virtual void HandleController(uint32 pressed, int32 direction)
	{
		if (IsDown(pressed, B_CONTROLLER_BUTTON_A)) {
			if (IsEnded())
				fField->PushButton();
			else
				fField->ToggleJump();
		} else if (IsDown(pressed, B_CONTROLLER_BUTTON_X))
			fField->PauseOrGoOn();
		if (direction >= 0)
			fField->Go((AbombGame::Direction)direction, false);
				// ControllerInput has the same order
	}

	virtual void Update()
	{
		const AbombField::Status status = fField->GetStatus();
		BString bombs(B_TRANSLATE("Bombs left: %count%"));
		bombs.ReplaceFirst("%count%", BString() << status.bombs);
		SetTop(SizeName(), status.waits
				? B_TRANSLATE("The clock starts when you move")
				: bombs.String(),
			status.hasJumps ? BString() << status.jumps : BString(),
			status.hasJumps ? B_TRANSLATE_COMMENT("jumps left",
				"Under a number") : "");
	}

	virtual void AddToMenu(BMenu* menu)
	{
		_AddItem(menu, B_TRANSLATE("New look"), kMsgLook, false,
			!fField->IsOldLook());
		_AddItem(menu, B_TRANSLATE("Look of 2001"), kMsgLook, true,
			fField->IsOldLook());
		menu->AddSeparatorItem();
		_AddItem(menu, B_TRANSLATE("Sound"), kMsgSound, true,
			fSounds.IsEnabled());
	}

	virtual void ShowHelp()
	{
		const HelpText kTexts[] = {
			{ B_TRANSLATE("The game"),
				B_TRANSLATE("Roll the ball onto the bombs to defuse them. "
					"Only the bomb with the number can be defused. Touch "
					"another one and it goes off.") },
			{ B_TRANSLATE("Time"),
				B_TRANSLATE("The number counts down in seconds. The next "
					"bomb has a thin ring. Look at the floor first: the "
					"clock starts when you move.") },
			{ B_TRANSLATE("The floor"),
				B_TRANSLATE("Blue, green and red tiles fall away when you "
					"leave them. A tile with a 2 holds twice. Gray tiles "
					"stay.") },
			{ B_TRANSLATE("Arrows"),
				B_TRANSLATE("An arrow pushes the ball one tile on. A double "
					"arrow makes it jump, and that costs you nothing.") },
			{ B_TRANSLATE("Jumping"),
				B_TRANSLATE("A jump goes over one tile, or over a hole. "
					"Every level has its own number of jumps.") },
			{ B_TRANSLATE("Points"),
				B_TRANSLATE("Each second left on a bomb gives 10 points, "
					"and each jump left at the end 100. Every level has "
					"its own high scores.") },
			{ B_TRANSLATE("Keyboard"),
				B_TRANSLATE("The arrow keys roll the ball. Hold Shift to "
					"jump, or press the space bar first. P pauses the "
					"game. It also pauses when you go to another "
					"window.") },
			{ B_TRANSLATE("Mouse"),
				B_TRANSLATE("Click a tile beside the ball to roll there. "
					"Click two tiles away to jump.") },
			{ B_TRANSLATE("Game controller"),
				B_TRANSLATE("The stick rolls the ball. Press A first to "
					"jump. X pauses the game and Y shows the high "
					"scores.") }
		};
		ShowHelpTexts(kTexts, sizeof(kTexts) / sizeof(kTexts[0]));
	}

private:
	void _End(const AbombField::Status& status)
	{
		if (status.end != AbombGame::kDone) {
			const char* title = B_TRANSLATE("The ball fell");
			const char* text = B_TRANSLATE("There was no floor there.");
			if (status.end == AbombGame::kTooLate) {
				title = B_TRANSLATE("Too late!");
				text = B_TRANSLATE("The time of this bomb was up.");
			} else if (status.end == AbombGame::kWrongBomb) {
				title = B_TRANSLATE("The wrong bomb!");
				text = B_TRANSLATE("First the one with the number.");
			}
			EndGame(title, text, B_TRANSLATE("Try again"), false);
			return;
		}
		const bool last = Size() == kAbombLevelCount - 1;
		BString text(B_TRANSLATE("Points: %count%"));
		text.ReplaceFirst("%count%", BString() << status.points);
		EndGame(last ? B_TRANSLATE("That was the last level!")
				: B_TRANSLATE("All bombs defused!"), text,
			last ? B_TRANSLATE("Back to level 1") : B_TRANSLATE("Next level"),
			true, status.points);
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

	AbombField*			fField;
	int32				fNextLevel;
		// or -1
	GameSounds			fSounds;
};


class AbombApp : public GameApp {
public:
	AbombApp()
		:
		GameApp("application/x-vnd.r5-Abombniball",
			B_TRANSLATE_SYSTEM_NAME("Abombniball"))
	{
	}

protected:
	virtual GameWindow* MakeWindow()
	{
		return new AbombWindow();
	}

	virtual const char* VersionNote() const
	{
		return B_TRANSLATE("New version for R5 Operating System");
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE(
			"Defuse the bombs before the floor is gone."));
		const time_t now = time(NULL);
		struct tm date;
		localtime_r(&now, &date);
		BString age(B_TRANSLATE("The original is %years% years old"));
		age.ReplaceFirst("%years%", BString()
			<< std::max(25, date.tm_year + 1900 - kFirstYear));
			// a clock that is not set must not make it young
		BString maker(B_TRANSLATE("%name%, in %year%, after a game for the "
			"Atari ST"));
		maker.ReplaceFirst("%name%", "Martin Donlon");
		maker.ReplaceFirst("%year%", BString() << kFirstYear);
		about->AddInfo(age, maker);
	}
};


}	// namespace


int
main()
{
	AbombApp app;
	app.Run();
	return 0;
}
