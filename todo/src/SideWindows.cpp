/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The two small windows of R5 ToDo.
 */


#include "SideWindows.h"

#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>

#include <AccentButton.h>
#include <ChromeView.h>
#include <ColorDots.h>
#include <TextField.h>

#include <algorithm>

#include "DateTimeView.h"
#include "ToDo.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SideWindows"


using namespace BAppearanceKit;


static const uint32 kMsgOK = 'sdok';
static const uint32 kMsgOnlyDay = 'sdod';


// #pragma mark - WhenWindow


static time_t
first_choice(const Task& task)
{
	const time_t now = time(NULL);
	const int day = task.HasDay() ? task.day : day_of_time(now);
	return time_on_day(day, task.HasTime() ? task.minute : kMorning);
}


WhenWindow::WhenWindow(BWindow* main, const Task& task)
	:
	SideWindow(main, B_TRANSLATE("When")),
	fId(task.id)
{
	fWhen = new DateTimeView("when", first_choice(task));
	BAccentButton* const set = new BAccentButton("set", B_TRANSLATE("Set"),
		new BMessage(kMsgOK));
	BLayoutBuilder::Group<>(Content()->GroupLayout())
		.Add(fWhen)
		.AddGroup(B_HORIZONTAL)
			.Add(new BButton("only the day", B_TRANSLATE("Only the day"),
				new BMessage(kMsgOnlyDay)))
			.AddGlue()
			.Add(new BButton("cancel", B_TRANSLATE("Cancel"),
				new BMessage(B_QUIT_REQUESTED)))
			.Add(set);
	SetDefaultButton(set);
	fWhen->MakeFocus(true);
	Place();
}


void
WhenWindow::MessageReceived(BMessage* message)
{
	if (message->what != kMsgOK && message->what != kMsgOnlyDay) {
		SideWindow::MessageReceived(message);
		return;
	}
	time_t when;
	if (!fWhen->GetTime(&when)) {
		warn(B_TRANSLATE("Type a time, for example 15:30."));
		return;
	}
	struct tm local;
	localtime_r(&when, &local);
	BMessage set(kMsgWhenSet);
	set.AddUInt64("id", fId);
	set.AddInt32("day", day_of_time(when));
	set.AddInt32("minute", message->what == kMsgOK
		? local.tm_hour * 60 + local.tm_min : kNoMinute);
	Tell(set);
	PostMessage(B_QUIT_REQUESTED);
}


// #pragma mark - ListWindow


ListWindow::ListWindow(BWindow* main, const TaskList& list)
	:
	SideWindow(main, list.id == 0
		? B_TRANSLATE("New list") : B_TRANSLATE("Change list")),
	fId(list.id)
{
	fName = new BTextField("name");
	fName->SetText(list.name.c_str());
	fName->SetPlaceholder(B_TRANSLATE("What is it for?"));
	fName->SetExplicitMinSize(BSize(px(260), B_SIZE_UNSET));
	fColors = new BColorDots("colors", NULL);
	fColors->SetColors(kListColors, kListColorCount);
	fColors->SetValue(list.color % kListColorCount);
	BAccentButton* const save = new BAccentButton("save", list.id == 0
		? B_TRANSLATE("Add") : B_TRANSLATE("Save"), new BMessage(kMsgOK));
	BLayoutBuilder::Group<>(Content()->GroupLayout())
		.Add(fName)
		.Add(fColors)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(new BButton("cancel", B_TRANSLATE("Cancel"),
				new BMessage(B_QUIT_REQUESTED)))
			.Add(save);
	SetDefaultButton(save);
	fName->MakeFocus(true);
	Place();
}


void
ListWindow::MessageReceived(BMessage* message)
{
	if (message->what != kMsgOK) {
		SideWindow::MessageReceived(message);
		return;
	}
	BString name(fName->Text());
	name.Trim();
	if (name.IsEmpty()) {
		fName->MakeFocus(true);
		return;
	}
	BMessage saved(kMsgListSaved);
	saved.AddUInt64("id", fId);
	saved.AddString("name", name);
	saved.AddInt32("color", std::max((int32)0, fColors->Value()));
	Tell(saved);
	PostMessage(B_QUIT_REQUESTED);
}
