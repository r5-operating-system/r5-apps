/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * ClipUp for R5: remembers what the person copies.
 */


#include <Application.h>
#include <Catalog.h>
#include <Path.h>
#include <Roster.h>

#include <AboutPanel.h>

#include <string.h>

#include "AppParts.h"
#include "ClipWindow.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ClipUp"


using namespace BAppearanceKit;


const char* const kAppName = "ClipUp";
static const char* const kSettingsFile = "ClipUp/settings";
static const char* const kShortcutField = "shortcut added";
static const char* const kDeskbarProgram = "clipup_deskbar";


class ClipUpApp : public BApplication {
public:
								ClipUpApp();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 count, char** arguments);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();
	virtual	void				AboutRequested();

private:
			void				_AddShortcut();

			ClipWindow*			fWindow;
			bool				fQuiet;
				// started by the Deskbar, after the person signed in
};


ClipUpApp::ClipUpApp()
	:
	BApplication(kSignature),
	fWindow(NULL),
	fQuiet(false)
{
}


void
ClipUpApp::ReadyToRun()
{
	fWindow = new ClipWindow;
	show_in_deskbar(kItemName, kDeskbarProgram, true);
	_AddShortcut();
	if (!fQuiet)
		fWindow->PostMessage(kMsgShow);
}


void
ClipUpApp::ArgvReceived(int32 count, char** arguments)
{
	const bool quiet = count > 1
		&& strcmp(arguments[1], kQuietArgument) == 0;
	if (fWindow == NULL)
		fQuiet = quiet;
	else if (!quiet)
		fWindow->PostMessage(kMsgToggle);
}


void
ClipUpApp::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case B_SILENT_RELAUNCH:
			if (fWindow != NULL)
				fWindow->PostMessage(kMsgToggle);
			break;
		case kMsgStop:
			show_in_deskbar(kItemName, kDeskbarProgram, false);
			Quit();
			break;
		default:
			BApplication::MessageReceived(message);
			break;
	}
}


bool
ClipUpApp::QuitRequested()
{
	// Command+Q closes the list. ClipUp itself goes on.
	if (CurrentMessage() != NULL
		&& CurrentMessage()->GetBool("shortcut", false)) {
		fWindow->PostMessage(B_QUIT_REQUESTED);
		return false;
	}
	// BApplication would ask the window, which only hides.
	return true;
}


void
ClipUpApp::AboutRequested()
{
	BAboutPanel* const about = new BAboutPanel(kAppName, kSignature);
	about->SetVersionNote(B_TRANSLATE("Enhanced for R5 Operating System"),
		APP_VERSION);
	about->SetDescription(
		B_TRANSLATE("What you copied before is still there."));
	about->AddInfo("ClipUp", "Werner Freytag");
	about->AddInfo(B_TRANSLATE("The version for R5"),
		"R5 Operating System Contributors");
	about->AddInfo(B_TRANSLATE("License"), "MIT");
	about->Show();
}


// Once: when the person takes it away in Settings, it stays away.
void
ClipUpApp::_AddShortcut()
{
	const BString path = settings_file(kSettingsFile);
	BMessage settings;
	read_message(path, &settings);
	app_info info;
	BPath program;
	if (settings.GetBool(kShortcutField, false)
		|| GetAppInfo(&info) != B_OK || program.SetTo(&info.ref) != B_OK
		|| add_shortcut(program.Path()) != B_OK) {
		return;
	}
	settings.SetBool(kShortcutField, true);
	write_message(path, settings);
}


int
main()
{
	ClipUpApp app;
	app.Run();
	return 0;
}
