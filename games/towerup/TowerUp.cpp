/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * TowerUp: build a city tower and let people live, work and stay in it.
 */


#include <Catalog.h>
#include <Window.h>

#include <AboutPanel.h>
#include <Themes.h>

#include "GameApp.h"
#include "TowerWindow.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TowerUp"


class TowerApp : public GameApp {
public:
	TowerApp()
		:
		GameApp("application/x-vnd.r5-TowerUp", "TowerUp")
	{
	}

	virtual void MessageReceived(BMessage* message)
	{
		GameApp::MessageReceived(message);
		// Only the application hears of another theme; the panels have the
		// corners of it.
		if (message->what == BAppearanceKit::B_THEME_CHANGED) {
			for (int32 i = 0; BWindow* const window = WindowAt(i); i++)
				window->PostMessage(message);
		}
	}

protected:
	virtual BWindow* MakeWindow()
	{
		return new TowerWindow();
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE("Build a tower in the city and "
			"watch it come to life."));
		about->AddInfo(B_TRANSLATE("Pictures"),
			B_TRANSLATE("Made for TowerUp in Blender"));
		about->AddInfo(B_TRANSLATE("People models"),
			"MakeHuman (CC0)");
	}
};


int
main()
{
	TowerApp app;
	app.Run();
	return 0;
}
