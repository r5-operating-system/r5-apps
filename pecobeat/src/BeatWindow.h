/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of PecoBeat.
 */
#ifndef BEAT_WINDOW_H
#define BEAT_WINDOW_H


#include <Message.h>
#include <Window.h>

#include <vector>

#include "DrumSynth.h"
#include "PecoBeat.h"


class BFilePanel;
class BMessageRunner;
class BSlider;
class BSoundPlayer;
class BStringView;
class PadView;
class StripView;

namespace BAppearanceKit {
	class BChromeView;
	class BToolButton;
}


class BeatWindow : public BWindow {
public:
								BeatWindow();
	virtual						~BeatWindow();

	virtual	void				Show();
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				_MakeToolbar();
			void				_MakeBottom();
			void				_UpdateIcons();

			// The song
			void				_SetSong(const Song& song, const char* path);
			void				_Remember();
			void				_Changed();
			void				_Undo();
			void				_Update();
			void				_ShowPattern(int pattern, int bar);

			// Playing
			bool				_StartSound();
			void				_StartClock();
			void				_PlayOrStop();
			void				_PlayFrom(int step, int pattern);
			void				_UpdatePlay();
			void				_Clock();

			// Files
			bool				_MayLeaveSong(const BMessage& next);
			void				_Open(const BMessage* refs);
			bool				_Save();
			void				_SaveAs();
			void				_StartInMusic(BFilePanel* panel);
			void				_SaveRequested(const BMessage* message);
			void				_LoadSettings();
			void				_SaveSettings();

			// Instruments, patterns and steps
			void				_SetPad(const BMessage* message);
			void				_AddInstrument(int key);
			void				_ChangeInstrument(const BMessage* message);
			void				_ChangePattern(const BMessage* message);
			void				_ChooseStep(int step);
			void				_ChangeStep(const BMessage* message);
			void				_ShowAddMenu(BPoint where);
			void				_ShowInstrumentMenu(const BMessage* message);
			void				_ShowPatternMenu(const BMessage* message);
			void				_ShowStepMenu(const BMessage* message);
			void				_ShowMoreMenu();
			BMenu*				_MakePatternMenu(int pattern, BMenu* menu);

			Song				fSong;
			std::vector<Song>	fBefore;
			BString				fPath;		// "": not saved yet
			bool				fModified;
			int					fPattern;	// that the pads show
			int					fBar;
			int					fStep;		// in the song; -1: only a pattern
			bool				fFollow;	// the pads show what plays
			bool				fRepeat;
			BMessage			fNext;		// what waits until it is saved

			BeatPlayer			fPlayer;
			BSoundPlayer*		fSound;
			BMessageRunner*		fRunner;
			int					fSilent;	// clocks without a sound

			BFilePanel*			fOpenPanel;
			BFilePanel*			fSavePanel;
			BAppearanceKit::BChromeView* fToolbar;
			BAppearanceKit::BChromeView* fBottom;
			BAppearanceKit::BToolButton* fPlay;
			BStringView*		fSpeedText;
			BSlider*			fSpeed;
			BStringView*		fName;
			BAppearanceKit::BToolButton* fOpen;
			BAppearanceKit::BToolButton* fSave;
			BAppearanceKit::BToolButton* fMore;
			PadView*			fPads;
			StripView*			fPatterns;
			StripView*			fOrder;
};


#endif	// BEAT_WINDOW_H
