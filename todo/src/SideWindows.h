/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The two small windows of R5 ToDo.
 */
#ifndef SIDE_WINDOWS_H
#define SIDE_WINDOWS_H


#include "AppParts.h"
#include "Tasks.h"


class DateTimeView;

namespace BAppearanceKit {
	class BColorDots;
	class BTextField;
}


// Which day, and at what time. Sends kMsgWhenSet.
class WhenWindow : public SideWindow {
public:
								WhenWindow(BWindow* main, const Task& task);
	virtual	void				MessageReceived(BMessage* message);

private:
			DateTimeView*		fWhen;
			uint64_t			fId;
};


// The name and the color of a list. Sends kMsgListSaved.
class ListWindow : public SideWindow {
public:
								ListWindow(BWindow* main,
									const TaskList& list);
	virtual	void				MessageReceived(BMessage* message);

private:
			BAppearanceKit::BTextField* fName;
			BAppearanceKit::BColorDots* fColors;
			uint64_t			fId;
};


#endif	// SIDE_WINDOWS_H
