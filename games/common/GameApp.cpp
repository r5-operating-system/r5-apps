/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The application of a game, and its About.
 */


#include "GameApp.h"

#include <Catalog.h>
#include <Window.h>

#include <AboutPanel.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "GameApp"


GameApp::GameApp(const char* signature, const char* name)
	:
	BApplication(signature),
	fSignature(signature),
	fName(name)
{
}


void
GameApp::ReadyToRun()
{
	MakeWindow()->Show();
}


const char*
GameApp::VersionNote() const
{
	return B_TRANSLATE("Enhanced for R5 Operating System");
}


void
GameApp::AboutRequested()
{
	BAppearanceKit::BAboutPanel* about = new BAppearanceKit::BAboutPanel(
		fName, fSignature);
	about->SetVersionNote(VersionNote(), GAME_VERSION);
	FillAbout(about);
	about->AddInfo(B_TRANSLATE("The version for R5"),
		"R5 Operating System Contributors");
	about->AddInfo(B_TRANSLATE("License"), "MIT");
	about->Show();
}
