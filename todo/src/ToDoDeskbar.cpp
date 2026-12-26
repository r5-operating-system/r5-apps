/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * R5 ToDo in the Deskbar, which looks at the clock.
 */


#include <Catalog.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Roster.h>

#include <sys/stat.h>

#include "AppParts.h"
#include "ToDo.h"
#include "TrayItem.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DeskbarItem"


const char* const kAppName = kItemName;
static const uint32 kMsgOpen = 'dtop';
static const bigtime_t kTick = 15000000;
static const char* const kClassName = "ToDoDeskbarItem";


// Only there while a task waits for its time (update_deskbar()).
class ToDoDeskbarItem : public TrayItem {
public:
	ToDoDeskbarItem(BRect frame)
		:
		TrayItem(frame, kItemName, kClassName, kDeskbarSignature, kTick)
	{
	}

	ToDoDeskbarItem(BMessage* archive)
		:
		TrayItem(archive, kClassName, kDeskbarSignature, kTick)
	{
	}

	static _EXPORT BArchivable* Instantiate(BMessage* archive);

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == kMsgOpen)
			be_roster->Launch(kSignature);
		else
			TrayItem::MessageReceived(message);
	}

protected:
	// A check in a circle.
	virtual void DrawSymbol()
	{
		StrokeEllipse(BRect(4, 4, 20, 20));
		StrokeLine(BPoint(8.5f, 12.5f), BPoint(11, 15));
		StrokeLine(BPoint(11, 15), BPoint(15.5f, 9.5f));
	}

	virtual void FillMenu(BPopUpMenu* menu)
	{
		menu->AddItem(new BMenuItem(B_TRANSLATE("Open R5 ToDo"),
			new BMessage(kMsgOpen)));
	}

	virtual void Clicked(BPoint where)
	{
		be_roster->Launch(kSignature);
	}

	virtual void Tick()
	{
		// Every save makes a new file.
		struct stat file;
		if (stat(tasks_file(), &file) != 0)
			return;
		if (file.st_ino != fFile.st_ino || file.st_mtime != fFile.st_mtime) {
			Tasks tasks;
			if (load_tasks(&tasks) != B_OK)
				return;
			fTasks = tasks;
			fFile = file;
		}
		if (!fTasks.ToTell(time(NULL)).empty())
			be_roster->Launch(kSignature, 1, &kTellArgument);
	}

private:
	Tasks		fTasks;
	struct stat	fFile = {};
};


BArchivable*
ToDoDeskbarItem::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, kClassName))
		return NULL;
	return new ToDoDeskbarItem(archive);
}


// What Deskbar looks up in this file.
extern "C" _EXPORT BView* instantiate_deskbar_item(float maxWidth,
	float maxHeight)
{
	return new ToDoDeskbarItem(BRect(0, 0, maxHeight - 1, maxHeight - 1));
}


// Deskbar loads this file as an add-on. Started as a program it does nothing.
int
main()
{
	return 0;
}
