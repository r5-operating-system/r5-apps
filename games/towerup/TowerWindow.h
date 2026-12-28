/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of TowerUp: the tower, with panels of glass that float over it.
 */
#ifndef TOWER_WINDOW_H
#define TOWER_WINDOW_H


#include <Messenger.h>
#include <String.h>
#include <Window.h>

#include <deque>
#include <vector>

#include "Preferences.h"
#include "Speaker.h"
#include "World.h"


class BButton;
class BControl;
class BFilePanel;
class BGroupView;
class BMenu;
class BMessageRunner;
class BStringView;
class BuildPalette;
class GlassLabel;
class IconButton;
class IconView;
class InfoPanel;
class BPopUpMenu;
class MapView;
class FeastView;
class GuideView;
class KeyBar;
class MarkGroup;
class NewTowerView;
class SettingsView;
class Panel;
class PanelChoice;
class PanelToolButton;
class PhotoView;
class SpeedControl;
class StatsView;
class TowerView;

namespace BAppearanceKit {
	class BAccentButton;
}


class TowerWindow : public BWindow {
public:
								TowerWindow();
	virtual						~TowerWindow();

	virtual	void				Show();
	virtual	bool				QuitRequested();
	virtual	void				Minimize(bool minimize);
	virtual	void				FrameMoved(BPoint where);
	virtual	void				FrameResized(float width, float height);
	virtual	void				ScreenChanged(BRect frame,
									color_space space);
	virtual	void				WorkspaceActivated(int32 workspace,
									bool active);
	virtual	void				WorkspacesChanged(uint32 before, uint32 now);
	virtual	void				WindowActivated(bool active);
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);

private:
	enum {
		kTimeFigure = 0,
		kMoneyFigure,
		kPeopleFigure,
		kStarsFigure,
		kFigures
	};
	// Above each other, from the left
	static constexpr int kFigureColumns[2][2] = {
		{ kMoneyFigure, kPeopleFigure },
		{ kStarsFigure, kTimeFigure }
	};
	enum {
		kTopPanel = 0,	// the speed
		kInfoPanel,
		kCardsPanel,
		kDockPanel,		// the figures, what to build, the views, the map
		kNewsPanel,
		kNamePanel,		// the tab on it
		kTaskPanel,
		kStartPanel,
		kMovePanel,
		kPhotoPanel,
		kStatsPanel,
		kNewPanel,
		kSettingsPanel,
		kDonePanel,
		kFeastPanel,
		kKeysPanel,
		kHintPanel,
		kGuidePanel,
		kPanels
	};
	struct OldNews {
		BString		text;
		int			room;
		int			person;
		int			lift;
	};

			void				_MakeLayout();
			BView*				_MakeFigure(int which);
			void				_MakePanels();
			void				_PlaceLower(const BSize* sizes,
									BPoint* places);
			void				_PlacePanels();
			bool				_WidenFigure(int which);
			void				_SetFigures(int fit);
			void				_PutMap(bool there);
			bool				_FitBar(float room, bool map,
									bool whole = false);
			void				_ArrangeBuild(bool large);
			void				_StartFromMiddle(float room);
			void				_FitFigures(float room);
			void				_ShowMap(bool shows);
			void				_OpenMenu(BPopUpMenu* menu, BRect button);
			void				_SetSizes();
			bool				_SetLeastSize();
				// true when the window had to grow
			// Their panel is locked.
			void				_FitCards(BSize most);
			bool				_IsHere() const;
			bool				_IsActive() const;
			bool				_TakeKey(const BMessage& message);
			bool				_TakeStartKey(int8 byte);
			// A panel in front is there alone, and so is the start screen.
			bool				_IsShown(int which) const
									{ return fFront >= 0 ? which == fFront
										: fAtStart ? which == kStartPanel
										: fShows[which]
											&& which != kStartPanel; }
			void				_SetFront(int which);
				// or -1
			bool				_TakeFrontKey(int8 byte);
			void				_ShowStatistics();
			void				_ShowNewTower();
			void				_ShowSettings();
			// What is others than it was before
			void				_UsePreferences();
			void				_SetFullScreen(bool on);
			void				_StartSaving();
			void				_WatchAway();
			void				_Sound(OnceSound sound);
			void				_AskRemove(const BMessage& about);
			void				_GoBack(const BString& path);
			void				_ShowKeys(const BMessage& about);
			void				_ShowDone(const BString& text,
									int64_t money);
			void				_ShowFeast();
			void				_UpdateGuide();
			void				_PlaceGuide(const BSize* sizes,
									BPoint* places, float under);
			void				_SetContrast(bool on);
			void				_ShowPage(bool shows);
			// People or assignments
			void				_ShowList(uint32 what);
			BRect				_SpotOnScreen();
			BRect				_FreePlace(const BSize* sizes,
									const BPoint* places, float under);
			void				_ShowSpot();
			BPoint				_MovedPlace(int which, BPoint place,
									BSize size);
			void				_UpdatePanels(const bool* before);
			void				_ShowStart();
			void				_LeaveStart();
			void				_UpdateStart();
			void				_UpdateSound();
			void				_ShowTowers();
			BMenu*				_MakeTowersMenu();
			void				_ShowPanel(int which, bool shows);
			void				_EndPanels();
			void				_ShowGroup(int group);
			void				_ShowTowerPage();
			void				_ChooseNothing();
			bool				_IsOn(int panel, BControl* control);
			BRect				_ScreenFrame(int panel, BView* view);
			void				_SetLine(const BString& text);
			void				_LoadSettings();
			status_t			_SaveSettings();
			View				_Looks();
			void				_JumpTo(View view);
			View				_FirstView();
			void				_TakeKeys();
			status_t			_Save();
			bool				_SaveOrAsk();
			void				_Warn(const BString& text);
			void				_AskCutOff(const BMessage& about);
			void				_CloseName();
			void				_OpenFile(const entry_ref& ref);
			// `saved`: an earlier save of it, instead of its file
			bool				_Open(const BString& name,
									const std::string* saved = NULL);
			void				_StartNew(const BMessage& how);
			void				_Rename(const BString& name);
			void				_ShowMore();
			void				_ShowNews();
			void				_CountNews();
			void				_ShowHelp(int part = 0);
			void				_TakeNews();
			void				_Update();
			void				_UpdateTask(int task, int money,
									const BString& note);
			void				_Pick(int room, int lift, int person);
			void				_SetSpeed(int speed);
			void				_PutToolAway();
			void				_SetTool(int tool, int kind = 0,
									int look = -1, bool rented = false);
			void				_UseChosen();
			void				_StartMove(int room);
			void				_EndMove();
			void				_ShowPhoto();
			void				_ClosePhoto();
			void				_AskWhere();
			void				_Step(bool back);
			void				_SetShows(int shows);
			void				_GoTo(const BMessage& message);

			TowerView*			fTower;
			BuildPalette*		fPalette;
			MapView*			fMap;
			InfoPanel*			fInfo;
			// A lock of a panel comes after the window's and before the
			// tower's; never the other way.
			Panel*				fPanels[kPanels];
			bool				fShows[kPanels];
			BView*				fInfoScroll;
			BView*				fCardsScroll;
			GlassLabel*			fHomesNote;	// when they pay
			BGroupView*			fHomesHead;	// above the cards with homes
			PanelChoice*			fSells;
			BMessage			fChosen;	// from the last card
			PanelToolButton* fUndo;
			PanelToolButton* fRedo;
			BStringView*		fMoveText;
			int					fMoving;	// room, or -1
			PhotoView*			fPhoto;
			StatsView*			fStats;
			NewTowerView*		fNew;
			SettingsView*		fSettings;
			BStringView*		fDoneText;
			BStringView*		fDoneNote;
			BButton*			fDoneButton;
			bigtime_t			fDoneUntil;
			FeastView*			fFeast;
			bool				fFeastWaits;
			KeyBar*				fKeyBar;
			BStringView*		fHintName;
			BStringView*		fHintLine;
			bool				fByKeys;	// a card was chosen with Enter
			GuideView*			fGuide;
			int					fGuideStep;	// that shows, or 0
			GuideSpot			fGuideSpot;	// in the tower
			BRect				fGuideFrame;	// the same on the screen
			BFilePanel*			fSavePanel;
			PanelToolButton* fCardsBack;
			PanelToolButton* fCardsForward;
			SpeedControl*		fSpeeds;
			IconButton*			fMood;
			IconButton*			fRent;
			IconButton*			fWait;
			PanelToolButton* fMore;
			IconButton*			fNewsButton;
			std::vector<BGroupView*> fRows;	// of buttons in the bar
			std::vector<BGroupView*> fFigureRows;	// an icon and two lines
			std::vector<BGroupView*> fColumns;	// one row below the other
			BGroupView*			fFigureGroup;
			BGroupView*			fCardsHead;	// the name of the group
			GlassLabel*			fGroupName;
			BView*				fMapLine;	// before the map
			bool				fShowsMap;
			bool				fMapFits = true;	// in the bar
			std::vector<IconButton*> fGroups;
			BGroupView*			fBuildRows[2];	// both in fBuild
			BGroupView*			fUndoBox;	// Undo and Redo, when large
			BGroupView*			fBuild;
			bool				fLarge = false;	// the icons to build with
			float				fLargeNeeds = 0;	// when that did not fit
			IconButton*			fRemove;
			IconView*			fFigureIcons[kFigures];
			float				fFigureRoom; // that they were fitted in, or -1
			float				fFigureWidths[kFigures];
			float				fBarRoom; // beside a page that scrolls
			IconView*			fTaskIcon;
			int					fGroup;		// whose cards show, or -1
			BStringView*		fValues[kFigures];
			BStringView*		fNotes[kFigures];
			BString				fTips[kFigures];
			BStringView*		fLine;
			BStringView*		fTaskText;
			BStringView*		fTaskNote;
			BAppearanceKit::BAccentButton* fTaskMain;
			BButton*			fTaskOther;
			int					fTaskKind;
			int					fLeftLift;	// that may stand still, or -1
			BStringView*		fStartNote;
			BAppearanceKit::BAccentButton* fContinue;
			BButton*			fNewTower;
			BButton*			fOpenTower;
			BButton*			fSettingsButton;
			BButton*			fQuitButton;
			MarkGroup*			fStartGroup;
			bool				fAtStart;
			int					fFront;		// a panel, or -1
			int					fFrontSpeed;	// that comes back after it
			View				fLastView;	// of the last tower

			Speaker				fSpeaker;
			Preferences			fPreferences;	// that count now
			BRect				fNormalFrame;	// without the full screen
			bool				fKnowsCorners = false;	// of the frame
			// From the frame of the tab on the bar to the top of the tab
			float				fTabAbove = 0;
			float				fLeftCorner = 0;
			float				fRightCorner = 0;
			bool				fAway;
			int					fAwaySpeed;	// that comes back, or 0
			int					fTaskSpeed;	// the same, after a fire
			int					fHeardTick;
			BString				fName;
			std::deque<OldNews>	fNews;
			BString				fHover;
			bigtime_t			fHoverUntil;
			bigtime_t			fNewsUntil;	// the last message shows
			int					fUnread;	// since the list was open
			bool				fClosing;
			bool				fStarted;
			int					fSpeedBefore;
			int					fTurn;
			BMessageRunner*		fSaveRunner;
			BMessenger			fHelp;
			BMessenger			fNameWindow;
			BMessenger			fCutOffAlert;
			BMessenger			fRemoveAlert;
};


#endif	// TOWER_WINDOW_H
