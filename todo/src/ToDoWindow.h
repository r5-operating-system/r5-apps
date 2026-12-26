/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of R5 ToDo.
 */
#ifndef TO_DO_WINDOW_H
#define TO_DO_WINDOW_H


#include <Window.h>

#include "Tasks.h"


class BButton;
class BCheckBox;
class BMenuItem;
class BMessageRunner;
class BStringView;
class SidebarView;
class NoteView;
class TaskListView;

namespace BAppearanceKit {
	class BChromeView;
	class BSourceListItem;
	class BTextField;
	class BToolButton;
}


class ToDoWindow : public BWindow {
public:
								ToDoWindow(const Tasks& tasks);
	virtual						~ToDoWindow();

	virtual	void				Show();
	virtual	void				DispatchMessage(BMessage* message,
									BHandler* handler);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			BView*				_MakePanel();
			Task&				_Current();
			void				_FillSidebar();
			void				_UpdateCounts();
			void				_Fill();
			void				_ShowTask();
			void				_NewTask();
			void				_Choose(uint64_t id);
			void				_TitleTyped();
			void				_NoteTyped();
			void				_SetDone(uint64_t id);
			void				_SetWhen(int day, int minute);
			void				_Remove(uint64_t id);
			void				_PutBack();
			void				_SetView();
			void				_SaveList(const BMessage* message);
			void				_ShowWhenMenu();
			void				_ShowTaskMenu(const BMessage* message);
			void				_ShowListMenu(const BMessage* message);
			void				_ShowMoreMenu();
			void				_CheckDay();
			void				_Changed();
			void				_Save();
			void				_LoadSettings();
			void				_SaveSettings();
			void				_UpdateIcons();

			Tasks				fTasks;
			Task				fDraft;
				// what the panel shows while no task is chosen
			uint64_t			fCurrent;
				// 0: the draft
			bool				fAdding;
				// the current task was a draft, so Enter starts the next one
			bool				fFilling;
			bool				fDirty;
			bool				fSaveFailed;
			Task				fRemoved;
			task_view			fView;
			uint64_t			fList;
			int					fToday;
			BMessageRunner*		fSaver;
			BMessageRunner*		fClock;

			BAppearanceKit::BChromeView* fToolbar;
			BAppearanceKit::BChromeView* fSide;
			BAppearanceKit::BToolButton* fNew;
			BAppearanceKit::BTextField* fSearch;
			BAppearanceKit::BToolButton* fMore;
			BAppearanceKit::BToolButton* fNewList;
			SidebarView*		fSidebar;
			TaskListView*		fRows;
			BAppearanceKit::BTextField* fTitle;
			NoteView*			fNote;
			BButton*			fWhen;
			BCheckBox*			fRemind;
};


#endif	// TO_DO_WINDOW_H
