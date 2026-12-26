/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * R5 ToDo: tasks, what is due today first.
 */


#include <Application.h>
#include <Catalog.h>
#include <Notification.h>

#include <AboutPanel.h>

#include <string.h>

#include "AppParts.h"
#include "ToDo.h"
#include "ToDoWindow.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ToDoApp"


using namespace BAppearanceKit;


const char* const kAppName = "R5 ToDo";
static const char* const kDeskbarProgram = "todo_deskbar";
static const bigtime_t kNotificationTime = 60000000;


bool
tell_due_tasks(Tasks* tasks)
{
	const time_t now = time(NULL);
	bool told = false;
	for (const uint64_t id : tasks->ToTell(now)) {
		Task* const task = tasks->Find(id);
		BNotification notification(B_IMPORTANT_NOTIFICATION);
		notification.SetGroup(kAppName);
		notification.SetTitle(task->title.c_str());
		notification.SetContent(when_text(*task, day_of_time(now)));
		notification.SetOnClickApp(kSignature);
		if (notification.Send(kNotificationTime) != B_OK)
			continue;	// again at the next look at the clock
		task->told = task->TellAt();
		told = true;
	}
	return told;
}


void
update_deskbar(const Tasks& tasks)
{
	bool waits = false;
	for (const Task& task : tasks.all) {
		const time_t moment = task.TellAt();
		waits = waits || (moment != 0 && moment != task.told);
	}
	show_in_deskbar(kItemName, kDeskbarProgram, waits);
}


class ToDoApp : public BApplication {
public:
								ToDoApp();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 count, char** arguments);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

private:
			void				_Load();
			void				_ShowWindow();

			Tasks				fTasks;
			ToDoWindow*			fWindow;
			bool				fOnlyTell;
};


ToDoApp::ToDoApp()
	:
	BApplication(kSignature),
	fWindow(NULL),
	fOnlyTell(false)
{
}


void
ToDoApp::_Load()
{
	const status_t status = load_tasks(&fTasks);
	if (status == B_OK)
		return;
	if (status != B_ENTRY_NOT_FOUND) {
		keep_damaged_file(tasks_file());
		warn(B_TRANSLATE("Your tasks cannot be read. The file is kept as "
			"\"tasks.damaged\" in the settings folder of R5 ToDo."), status);
		return;
	}
	take_over_old_tasks(&fTasks);
	if (!fTasks.all.empty() || !fTasks.lists.empty())
		save_tasks(fTasks);
}


void
ToDoApp::ReadyToRun()
{
	_Load();
	if (!fOnlyTell) {
		_ShowWindow();
		return;
	}
	// Started by the Deskbar.
	if (tell_due_tasks(&fTasks) && save_tasks(fTasks) == B_OK)
		update_deskbar(fTasks);
	if (fWindow == NULL)
		Quit();
}


void
ToDoApp::ArgvReceived(int32 count, char** arguments)
{
	const bool tell = count > 1 && strcmp(arguments[1], kTellArgument) == 0;
	if (IsLaunching())
		fOnlyTell = tell;
	else if (tell && fWindow != NULL)
		fWindow->PostMessage(kMsgTell);
	else if (!tell)
		_ShowWindow();
}


void
ToDoApp::MessageReceived(BMessage* message)
{
	if (message->what == B_SILENT_RELAUNCH)
		_ShowWindow();
	else
		BApplication::MessageReceived(message);
}


void
ToDoApp::_ShowWindow()
{
	if (fWindow != NULL) {
		fWindow->Activate();
		return;
	}
	fWindow = new ToDoWindow(fTasks);
	fWindow->Show();
}


void
ToDoApp::AboutRequested()
{
	BAboutPanel* const about = new BAboutPanel(kAppName, kSignature);
	about->SetVersionNote(B_TRANSLATE("Made for R5 Operating System"),
		APP_VERSION);
	about->SetDescription(B_TRANSLATE("What is due today comes first."));
	about->AddInfo(B_TRANSLATE("The idea"),
		"HaikuToDo, Adri\xc3\xa1n Arroyo Calle");
	about->AddInfo(B_TRANSLATE("Made by"),
		"R5 Operating System Contributors");
	about->AddInfo(B_TRANSLATE("License"), "MIT");
	about->Show();
}


int
main()
{
	ToDoApp app;
	app.Run();
	return 0;
}
