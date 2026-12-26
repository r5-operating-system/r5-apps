/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of TowerUp: what can be built at the left, the tower in the
 * middle, and at the right what was clicked.
 */
#ifndef TOWER_WINDOW_H
#define TOWER_WINDOW_H


#include <String.h>
#include <Window.h>

#include <deque>

#include "GameSounds.h"
#include "World.h"


class BButton;
class BMenu;
class BMessageRunner;
class BStringView;
class BuildPalette;
class InfoPanel;
class MapView;
class TowerView;

namespace BAppearanceKit {
	class BAccentButton;
	class BChromeView;
	class BSegmentedControl;
	class BToolButton;
}


class TowerWindow : public BWindow {
public:
								TowerWindow();
	virtual						~TowerWindow();

	virtual	void				Show();
	virtual	bool				QuitRequested();
	virtual	void				Minimize(bool minimize);
	virtual	void				MessageReceived(BMessage* message);

private:
	enum {
		kTimeFigure = 0,
		kMoneyFigure,
		kPeopleFigure,
		kStarsFigure,
		kFigures
	};
	enum Sound {
		kSoundBuild = 0,
		kSoundRemove,
		kSoundNo,
		kSoundMoney,
		kSoundStar,
		kSoundAlarm,
		kSoundNews,
		kSoundPick,
		kSoundCount
	};
	struct OldNews {
		BString		text;
		int			room;
		int			person;
	};

			void				_MakeLayout();
			BView*				_MakeFigure(int which, const char* note);
			void				_LoadSettings();
			void				_SaveSettings();
			bool				_Save();
			void				_Open(const BString& name);
			void				_StartNew();
			void				_Rename(const BString& name);
			void				_ShowMore();
			void				_ShowNews();
			void				_ShowHelp();
			void				_TakeNews();
			void				_Update();
			void				_UpdateTask(const World& world);
			void				_Pick(int room, int lift, int person);
			void				_SetSpeed(int speed);
			void				_PutToolAway();
			void				_SetShows(int shows);
			void				_GoTo(const BMessage& message);

	static	const char* const	kSounds[];

			TowerView*			fTower;
			BuildPalette*		fPalette;
			MapView*			fMap;
			InfoPanel*			fInfo;
			BAppearanceKit::BChromeView* fTop;
			BAppearanceKit::BChromeView* fLeft;
			BAppearanceKit::BChromeView* fRight;
			BAppearanceKit::BChromeView* fBottom;
			BAppearanceKit::BSegmentedControl* fSpeeds;
			BAppearanceKit::BToolButton* fMood;
			BAppearanceKit::BToolButton* fRent;
			BAppearanceKit::BToolButton* fRemove;
			BAppearanceKit::BToolButton* fSide;
			BAppearanceKit::BToolButton* fMore;
			BAppearanceKit::BToolButton* fNewsButton;
			BStringView*		fValues[kFigures];
			BStringView*		fNotes[kFigures];
			BStringView*		fLine;
			BView*				fTask;		// a fire or a threat
			BStringView*		fTaskText;
			BAppearanceKit::BAccentButton* fTaskMain;
			BButton*			fTaskOther;
			int					fTaskKind;

			GameSounds			fSounds;
			BString				fName;
			std::deque<OldNews>	fNews;
			BString				fHover;
			bigtime_t			fHoverUntil;
			bool				fUsesCard;
			bool				fHasPictures;
			bool				fClosing;
			bool				fStarted;
			int					fSpeedBefore;
			int					fTurn;
			BMessageRunner*		fSaveRunner;
};


#endif	// TOWER_WINDOW_H
