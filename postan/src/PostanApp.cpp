/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Postan, a Mastodon client for R5.
 */


#include <Application.h>
#include <Catalog.h>
#include <Path.h>
#include <Roster.h>

#include <AboutPanel.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "AppParts.h"
#include "Courier.h"
#include "Icons.h"
#include "MainWindow.h"
#include "Pictures.h"
#include "Postan.h"
#include "Words.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PostanApp"


const char* const kAppName = "Postan";
const char* const kSignature = "application/x-vnd.R5-Postan";
const char* const kWebsite = "https://www.r5os.org/";

static const char* const kNotificationsOption = "--notifications=";


class PostanApp : public BApplication {
public:
								PostanApp();

	virtual	void				ArgvReceived(int32 count, char** arguments);
	virtual	void				ReadyToRun();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

private:
			void				_ShowWindow();

			MainWindow*			fWindow;
				// the program ends when it closes
};


PostanApp::PostanApp()
	:
	BApplication(kSignature),
	fWindow(NULL)
{
	app_info info;
	BPath folder;
	if (GetAppInfo(&info) != B_OK || folder.SetTo(&info.ref) != B_OK
		|| folder.GetParent(&folder) != B_OK || folder.Append("words") != B_OK
		|| !load_words(folder.Path())) {
		// the window works, with the names of the words in place of them
		fprintf(stderr, "Postan: the words are missing\n");
	}
}


void
PostanApp::_ShowWindow()
{
	if (fWindow == NULL) {
		fWindow = new MainWindow;
		fWindow->Show();
	} else if (fWindow->Lock()) {
		if (fWindow->IsMinimized())
			fWindow->Minimize(false);
		fWindow->Activate();
		fWindow->Unlock();
	}
}


void
PostanApp::ArgvReceived(int32 count, char** arguments)
{
	const size_t length = strlen(kNotificationsOption);
	for (int32 i = 1; i < count; i++) {
		if (strncmp(arguments[i], kNotificationsOption, length) != 0)
			continue;
		_ShowWindow();
		BMessage open(kMsgOpenNotification);
		open.AddString("account", arguments[i] + length);
		fWindow->PostMessage(&open);
	}
}


void
PostanApp::ReadyToRun()
{
	_ShowWindow();
}


void
PostanApp::MessageReceived(BMessage* message)
{
	if (message->what == B_SILENT_RELAUNCH)
		_ShowWindow();
	else
		BApplication::MessageReceived(message);
}


void
PostanApp::AboutRequested()
{
	BAppearanceKit::BAboutPanel* const about
		= new BAppearanceKit::BAboutPanel(kAppName, kSignature);
	about->SetVersionNote(B_TRANSLATE("Made for R5 Operating System"),
		APP_VERSION);
	about->SetDescription(B_TRANSLATE("Read and write on Mastodon."));
	about->AddInfo(B_TRANSLATE("The program"),
		"R5 Operating System Contributors, MIT");
	about->AddInfo(B_TRANSLATE("The words"),
		"Mastodon contributors, AGPL-3.0-or-later");
	about->Show();
}


int
main()
{
	PostanApp app;
	app.Run();
	// All windows are gone. Work that is on its way may still make or delete a
	// bitmap, and that needs the application, unlocked: Run() leaves it locked.
	if (app.IsLocked())
		app.Unlock();
	// A call may still wait for a server. That does not hold the person up,
	// and nothing is freed under it: the system cleans up.
	if (!Courier::WaitForAll(3000000))
		_exit(0);
	free_pictures();
	free_icons();
	return 0;
}
