/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * ClipUp in the Deskbar. It starts ClipUp after the person signs in.
 */


#include <Catalog.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Roster.h>

#include "ClipUp.h"
#include "TrayItem.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DeskbarItem"


static const uint32 kMsgOpen = 'ctop';
static const uint32 kMsgStopIt = 'ctst';
static const bigtime_t kTick = 60000000;
static const char* const kClassName = "ClipUpDeskbarItem";


static void
launch(const char* argument)
{
	be_roster->Launch(kSignature, 1, &argument);
}


class ClipUpDeskbarItem : public TrayItem {
public:
	ClipUpDeskbarItem(BRect frame)
		:
		TrayItem(frame, kItemName, kClassName, kDeskbarSignature, kTick)
	{
	}

	ClipUpDeskbarItem(BMessage* archive)
		:
		TrayItem(archive, kClassName, kDeskbarSignature, kTick)
	{
	}

	static _EXPORT BArchivable* Instantiate(BMessage* archive);

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgOpen:
				launch(kShowArgument);
				break;
			case kMsgStopIt:
				BMessenger(kSignature).SendMessage(kMsgStop);
				break;
			default:
				TrayItem::MessageReceived(message);
				break;
		}
	}

protected:
	// A clipboard.
	virtual void DrawSymbol()
	{
		StrokeRoundRect(BRect(5, 5, 19, 20.5f), 2.5f, 2.5f);
		FillRoundRect(BRect(8.5f, 3, 15.5f, 7.5f), 1.5f, 1.5f);
		StrokeLine(BPoint(9, 12), BPoint(15, 12));
		StrokeLine(BPoint(9, 16), BPoint(13, 16));
	}

	virtual void FillMenu(BPopUpMenu* menu)
	{
		menu->AddItem(new BMenuItem(B_TRANSLATE("Open ClipUp"),
			new BMessage(kMsgOpen)));
		menu->AddItem(new BMenuItem(B_TRANSLATE("Stop ClipUp"),
			new BMessage(kMsgStopIt)));
	}

	virtual void Clicked(BPoint where)
	{
		launch(kShowArgument);
	}

	virtual void Tick()
	{
		if (!be_roster->IsRunning(kSignature))
			launch(kQuietArgument);
	}
};


BArchivable*
ClipUpDeskbarItem::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, kClassName))
		return NULL;
	return new ClipUpDeskbarItem(archive);
}


// What Deskbar looks up in this file.
extern "C" _EXPORT BView* instantiate_deskbar_item(float maxWidth,
	float maxHeight)
{
	return new ClipUpDeskbarItem(BRect(0, 0, maxHeight - 1, maxHeight - 1));
}


// Deskbar loads this file as an add-on. Started as a program it does nothing.
int
main()
{
	return 0;
}
