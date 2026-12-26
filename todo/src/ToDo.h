/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the parts of R5 ToDo share.
 */
#ifndef TO_DO_H
#define TO_DO_H


#include <GraphicsDefs.h>
#include <String.h>

#include "Tasks.h"


static const char* const kSignature = "application/x-vnd.R5-ToDo";
static const char* const kDeskbarSignature = "application/x-vnd.R5-ToDo-deskbar";
static const char* const kItemName = "R5 ToDo";
static const char* const kTellArgument = "--tell";

enum {
	kMsgTell = 'tdtl',
		// something may be due
	kMsgWhenSet = 'tdws',
		// "day" and "minute", from WhenWindow
	kMsgListSaved = 'tdls'
		// "id" (0: a new one), "name" and "color", from ListWindow
};

// The colors of the lists.
static const rgb_color kListColors[] = {
	{ 0x2f, 0x9e, 0x5b, 255 },
	{ 0x2a, 0x78, 0xcf, 255 },
	{ 0xd9, 0x73, 0x0d, 255 },
	{ 0xd6, 0x3b, 0x40, 255 },
	{ 0x8e, 0x4e, 0xc6, 255 },
	{ 0x12, 0x9a, 0xa6, 255 },
	{ 0xd8, 0xa0, 0x0a, 255 },
	{ 0x7a, 0x84, 0x94, 255 }
};
static const int32 kListColorCount = B_COUNT_OF(kListColors);


// Store.cpp: the file with the tasks.
BString		tasks_file();
status_t	load_tasks(Tasks* tasks);
status_t	save_tasks(const Tasks& tasks);
// Takes over what HaikuToDo kept, and leaves its files as they are.
void		take_over_old_tasks(Tasks* tasks);

// ToDoWindow.cpp: the day and the time, as people say it.
BString		when_text(const Task& task, int today);

// ToDoApp.cpp
// Shows a notification for every task that is due, and remembers that it did.
// False when there was none.
bool		tell_due_tasks(Tasks* tasks);
// The part in the Deskbar is only there while it has something to wait for.
void		update_deskbar(const Tasks& tasks);


#endif	// TO_DO_H
