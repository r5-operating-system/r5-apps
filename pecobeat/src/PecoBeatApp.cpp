/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * PecoBeat: makes rhythms with drums that it calculates itself.
 */


#include <Application.h>
#include <Catalog.h>
#include <Entry.h>

#include <AboutPanel.h>

#include "AppParts.h"
#include "BeatWindow.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PecoBeatApp"


using namespace BAppearanceKit;


const char* const kAppName = "PecoBeat";


class PecoBeatApp : public BApplication {
public:
								PecoBeatApp();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 count, char** arguments);
	virtual	void				RefsReceived(BMessage* message);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

private:
			BeatWindow*			fWindow;
};


PecoBeatApp::PecoBeatApp()
	:
	BApplication(kSignature)
{
	install_song_type();
	fWindow = new BeatWindow;
}


void
PecoBeatApp::ReadyToRun()
{
	fWindow->Show();
}


void
PecoBeatApp::ArgvReceived(int32 count, char** arguments)
{
	entry_ref ref;
	if (count < 2 || get_ref_for_path(arguments[1], &ref) != B_OK)
		return;
	BMessage message(B_REFS_RECEIVED);
	message.AddRef("refs", &ref);
	RefsReceived(&message);
}


void
PecoBeatApp::RefsReceived(BMessage* message)
{
	fWindow->PostMessage(message);
	if (!IsLaunching())
		fWindow->Activate();
}


void
PecoBeatApp::MessageReceived(BMessage* message)
{
	if (message->what == B_SILENT_RELAUNCH)
		fWindow->Activate();
	else
		BApplication::MessageReceived(message);
}


void
PecoBeatApp::AboutRequested()
{
	BAboutPanel* const about = new BAboutPanel(kAppName, kSignature);
	about->SetVersionNote(B_TRANSLATE("Enhanced for R5 Operating System"),
		APP_VERSION);
	about->SetDescription(B_TRANSLATE("Tap the pads and make a rhythm."));
	about->AddInfo(B_TRANSLATE("Made by"), "Werner Freytag");
	about->AddInfo(B_TRANSLATE("Enhanced by"),
		"R5 Operating System Contributors");
	about->AddInfo(B_TRANSLATE("Icons for Open and Save"),
		"Michele Frau, Stephan A\xc3\x9fmus (Haiku)");
	about->AddInfo(B_TRANSLATE("License"), "MIT");
	about->Show();
}


int
main()
{
	PecoBeatApp app;
	app.Run();
	return 0;
}
