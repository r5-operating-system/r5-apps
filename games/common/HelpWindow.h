/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The help of a game: headings with a text under each.
 */
#ifndef HELP_WINDOW_H
#define HELP_WINDOW_H


#include <Window.h>

#include <vector>


struct HelpText {
	const char*			title;
	const char*			text;
};


class HelpWindow : public BWindow {
public:
								// In the middle of `game`, the frame of the
								// game's window. With `owner`, the game's
								// window, it floats over that one: a game
								// whose controls are floating windows keeps
								// them then.
								HelpWindow(BRect game, const HelpText* texts,
									size_t count, BWindow* owner = NULL);

			// Scrolls to this one of the texts.
			void				ShowPart(size_t part);

private:
			std::vector<BView*>	fParts;
			BView*				fPage;
};


#endif	// HELP_WINDOW_H
