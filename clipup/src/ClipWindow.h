/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The glass list with what was copied.
 */
#ifndef CLIP_WINDOW_H
#define CLIP_WINDOW_H


#include <Message.h>
#include <Window.h>

#include <map>
#include <memory>
#include <string>

#include "Clips.h"
#include "ClipUp.h"


class BBitmap;
class ClipListView;

namespace BAppearanceKit {
	class BChromeView;
	class BTextField;
	class BToolButton;
}


// Hidden until it is asked for. It has the clips: those that are not pinned
// are only in memory, so they are gone after the person logs out.
class ClipWindow : public BWindow {
public:
								ClipWindow();
	virtual						~ClipWindow();

	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				WindowActivated(bool active);
	virtual	bool				QuitRequested();

			// For the keys of the whole window. True when it was one.
			bool				HandleKey(const BMessage* message,
									BHandler** target);

private:
			struct Contents {
				BMessage		data;
				std::unique_ptr<BBitmap> icon;
			};

			void				_Open();
			void				_Close();
			void				_Copied();
			void				_AddContents(const BMessage& data, time_t time,
									const char* app, bool own, bool pinned);
			void				_Fill();
			void				_Paste(uint64_t id);
			void				_Pin(uint64_t id);
			void				_Forget(uint64_t id);
			void				_ForgetAll();
			void				_Dropped(const std::vector<uint64_t>& gone);
			void				_ShowRowMenu(BMessage* message);
			void				_ShowMenu();
			void				_LoadPinned();
			void				_SavePinned();
			void				_UpdateIcons();

			Clips				fClips;
			std::map<uint64_t, Contents> fContents;
			uint64_t			fNextId;
			PasteTarget			fTarget;
			bool				fMenuOpen;
			BAppearanceKit::BChromeView* fRoot;
			BAppearanceKit::BTextField* fSearch;
			ClipListView*		fList;
			BAppearanceKit::BToolButton* fMore;
};


#endif	// CLIP_WINDOW_H
