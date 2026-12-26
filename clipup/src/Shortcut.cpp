/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The keyboard shortcut that opens ClipUp.
 */


#include <InterfaceDefs.h>
#include <Message.h>
#include <String.h>
#include <StringList.h>

#include <R5DefaultShortcuts.h>

#include "AppParts.h"
#include "ClipUp.h"


// The keyboard shortcuts of the person: the file that the Keyboard shortcuts
// page of Settings writes, and that R5's input agent runs and watches. It has
// one "spec" for each shortcut, as Haiku's Shortcuts wrote them.
static const char* const kShortcutsFile = "shortcuts_settings";
static const int32 kSpaceKey = 0x5e;

// The order of the "mcidx" fields, and two of their states.
static const uint32 kModifiers[] = { B_SHIFT_KEY, B_CONTROL_KEY,
	B_COMMAND_KEY, B_OPTION_KEY };
static const int32 kNotPressed = 0;
static const int32 kEitherPressed = 1;


static status_t
add_spec(BMessage& shortcuts, int32 key, uint32 modifiers,
	const BString& command, const char* const* arguments, int32 count)
{
	BMessage spec;
	spec.AddString("class", "ShortcutsSpec");
	spec.AddString("command", command);
	spec.AddInt32("key", key);
	uint32 others = 0;
	for (uint32 modifier : kModifiers) {
		const bool pressed = (modifiers & modifier) != 0;
		spec.AddInt32("mcidx", pressed ? kEitherPressed : kNotPressed);
		others |= pressed ? 0 : modifier;
	}
	BMessage tester;
	tester.AddString("class", "HasBitsFieldTester");
	tester.AddInt32("rqBits", modifiers);
	tester.AddInt32("fbBits", others);
	spec.AddMessage("modtester", &tester);
	BMessage actuator;
	actuator.AddString("class", "LaunchCommandActuator");
	for (int32 i = 0; i < count; i++)
		actuator.AddString("largv", arguments[i]);
	spec.AddMessage("act", &actuator);
	return shortcuts.AddMessage("spec", &spec);
}


static bool
is_used(const BMessage& shortcuts, int32 key, uint32 modifiers)
{
	BMessage spec;
	for (int32 i = 0; shortcuts.FindMessage("spec", i, &spec) == B_OK; i++) {
		bool same = spec.GetInt32("key", 0) == key;
		for (int32 j = 0; same && j < (int32)B_COUNT_OF(kModifiers); j++) {
			same = (spec.GetInt32("mcidx", j, kNotPressed) != kNotPressed)
				== ((modifiers & kModifiers[j]) != 0);
		}
		if (same)
			return true;
	}
	return false;
}


status_t
add_shortcut(const char* program)
{
	const BString path = settings_file(kShortcutsFile);
	BMessage shortcuts;
	status_t status = read_message(path, &shortcuts);
	if (status == B_ENTRY_NOT_FOUND) {
		// Without the file R5 uses its own list. Once there is a file only
		// what is in it works, so those have to be in it too.
		for (const r5_default_shortcut& standard : kR5DefaultShortcuts) {
			BStringList words;
			BString(standard.command).Split(" ", true, words);
			const char* arguments[8];
			const int32 count = min_c(words.CountStrings(),
				(int32)B_COUNT_OF(arguments));
			BString one[B_COUNT_OF(arguments)];
			for (int32 i = 0; i < count; i++) {
				one[i] = words.StringAt(i);
				arguments[i] = one[i];
			}
			add_spec(shortcuts, standard.key, 0, standard.command, arguments,
				count);
		}
	} else if (status != B_OK)
		return status;

	if (is_used(shortcuts, kSpaceKey, B_OPTION_KEY))
		return B_OK;
	BString command(program);
	command << " " << kShowArgument;
	const char* const arguments[] = { program, kShowArgument };
	status = add_spec(shortcuts, kSpaceKey, B_OPTION_KEY, command, arguments,
		B_COUNT_OF(arguments));
	return status == B_OK ? write_message(path, shortcuts) : status;
}
