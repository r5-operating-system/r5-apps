/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The names of the drums.
 */


#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>

#include "PecoBeat.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Drums"


// In the order of General MIDI, from kFirstKey on.
static const char* const kNames[] = {
	B_TRANSLATE_MARK("Deep kick"),
	B_TRANSLATE_MARK("Kick"),
	B_TRANSLATE_MARK("Side stick"),
	B_TRANSLATE_MARK("Snare"),
	B_TRANSLATE_MARK("Clap"),
	B_TRANSLATE_MARK("Tight snare"),
	B_TRANSLATE_MARK("Lowest tom"),
	B_TRANSLATE_MARK("Closed hat"),
	B_TRANSLATE_MARK("Floor tom"),
	B_TRANSLATE_MARK("Foot hat"),
	B_TRANSLATE_MARK("Low tom"),
	B_TRANSLATE_MARK("Open hat"),
	B_TRANSLATE_MARK("Middle tom"),
	B_TRANSLATE_MARK("High tom"),
	B_TRANSLATE_MARK("Crash"),
	B_TRANSLATE_MARK("Highest tom"),
	B_TRANSLATE_MARK("Ride"),
	B_TRANSLATE_MARK("China"),
	B_TRANSLATE_MARK("Ride bell"),
	B_TRANSLATE_MARK("Tambourine"),
	B_TRANSLATE_MARK("Splash"),
	B_TRANSLATE_MARK("Cowbell"),
	B_TRANSLATE_MARK("Crash 2"),
	B_TRANSLATE_MARK("Vibraslap"),
	B_TRANSLATE_MARK("Ride 2"),
	B_TRANSLATE_MARK("High bongo"),
	B_TRANSLATE_MARK("Low bongo"),
	B_TRANSLATE_MARK("Muted conga"),
	B_TRANSLATE_MARK("High conga"),
	B_TRANSLATE_MARK("Low conga"),
	B_TRANSLATE_MARK("High timbale"),
	B_TRANSLATE_MARK("Low timbale"),
	B_TRANSLATE_MARK("High agogo"),
	B_TRANSLATE_MARK("Low agogo"),
	B_TRANSLATE_MARK("Cabasa"),
	B_TRANSLATE_MARK("Maracas"),
	B_TRANSLATE_MARK("Short whistle"),
	B_TRANSLATE_MARK("Long whistle"),
	B_TRANSLATE_MARK("Short guiro"),
	B_TRANSLATE_MARK("Long guiro"),
	B_TRANSLATE_MARK("Claves"),
	B_TRANSLATE_MARK("High block"),
	B_TRANSLATE_MARK("Low block"),
	B_TRANSLATE_MARK("Muted cuica"),
	B_TRANSLATE_MARK("Open cuica"),
	B_TRANSLATE_MARK("Muted triangle"),
	B_TRANSLATE_MARK("Triangle")
};
static_assert(B_COUNT_OF(kNames) == kLastKey - kFirstKey + 1,
	"every drum has a name");

struct DrumGroup {
	const char*	name;
	int			keys[24];		// 0: the end
};

static const DrumGroup kGroups[] = {
	{ B_TRANSLATE_MARK("Kick and snare"), { 36, 35, 38, 40, 37, 39 } },
	{ B_TRANSLATE_MARK("Hats and cymbals"),
		{ 42, 44, 46, 51, 59, 53, 49, 57, 55, 52 } },
	{ B_TRANSLATE_MARK("Toms"), { 41, 43, 45, 47, 48, 50 } },
	{ B_TRANSLATE_MARK("Hand drums"),
		{ 60, 61, 62, 63, 64, 65, 66, 78, 79 } },
	{ B_TRANSLATE_MARK("Other"),
		{ 56, 54, 70, 69, 75, 76, 77, 67, 68, 80, 81, 73, 74, 71, 72, 58 } }
};


BString
drum_name(int key)
{
	if (key < kFirstKey || key > kLastKey)
		key = kFirstKey;
	return B_TRANSLATE_NOCOLLECT(kNames[key - kFirstKey]);
}


void
add_drums(BMenu* menu, const BMessage& message, int marked)
{
	for (const DrumGroup& group : kGroups) {
		BMenu* const part = new BMenu(B_TRANSLATE_NOCOLLECT(group.name));
		for (const int key : group.keys) {
			if (key == 0)
				break;
			BMessage* const choice = new BMessage(message);
			choice->AddInt32("key", key);
			BMenuItem* const item = new BMenuItem(drum_name(key), choice);
			item->SetMarked(key == marked);
			part->AddItem(item);
		}
		menu->AddItem(part);
	}
}
