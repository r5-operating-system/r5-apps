/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * TowerUp: build a city tower and let people live, work and stay in it.
 */


#include <Catalog.h>

#include <AboutPanel.h>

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

protected:
	virtual BWindow* MakeWindow()
	{
		return new TowerWindow();
	}

	virtual void FillAbout(BAppearanceKit::BAboutPanel* about)
	{
		about->SetDescription(B_TRANSLATE("Build a city tower, and see how "
			"people live in it."));
		about->AddInfo(B_TRANSLATE("Pictures"),
			B_TRANSLATE("Our own, made in Blender"));
		about->AddInfo(B_TRANSLATE("Shapes of the people"),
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
