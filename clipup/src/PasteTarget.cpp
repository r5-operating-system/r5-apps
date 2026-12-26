/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Pasting in the window that the person works in.
 */


#include <InterfaceDefs.h>
#include <Message.h>
#include <Messenger.h>
#include <Rect.h>
#include <Roster.h>
#include <Window.h>

#include <MessengerPrivate.h>
#include <WindowInfo.h>

#include <stdlib.h>

#include "ClipUp.h"


static const int32 kNoWindow = -1;
static const int32 kVisibleLayer = 3;
	// window_info::layer: a window that is not visible has a lower number
static const int32 kVKey = 0x4f;


PasteTarget::PasteTarget()
	:
	fWindow(kNoWindow)
{
}


// Call this before ClipUp's own window is active. A panel of tools is not
// where people type, so a floating window does not count.
void
PasteTarget::Find()
{
	fWindow = kNoWindow;
	app_info active;
	if (be_roster->GetActiveAppInfo(&active) != B_OK)
		return;
	int32* windows = NULL;
	int32 count = 0;
	const int32 kCurrentWorkspace = -1;
	if (BPrivate::get_window_order(kCurrentWorkspace, &windows, &count)
			!= B_OK) {
		return;
	}
	for (int32 i = 0; i < count && fWindow == kNoWindow; i++) {
		client_window_info* const info = get_window_info(windows[i]);
		if (info == NULL)
			continue;
		const bool floats = info->feel == B_FLOATING_APP_WINDOW_FEEL
			|| info->feel == B_FLOATING_SUBSET_WINDOW_FEEL
			|| info->feel == B_FLOATING_ALL_WINDOW_FEEL;
		if (info->team == active.team && info->layer >= kVisibleLayer
			&& !info->is_mini && !floats
			&& (info->flags & B_AVOID_FOCUS) == 0) {
			fWindow = windows[i];
		}
		free(info);
	}
	free(windows);
}


// The keys Command+V, as if the person pressed them. A window does with them
// what it does with its own Paste.
void
PasteTarget::Paste() const
{
	if (fWindow == kNoWindow)
		return;
	client_window_info* const info = get_window_info(fWindow);
	if (info == NULL)
		return;
	BMessenger window;
	// To whatever has the focus in the window, as the keys of app_server are.
	// A window looks for its shortcuts only in those.
	BMessenger::Private(window).SetTo(info->team, info->client_port,
		B_PREFERRED_TOKEN);
	free(info);

	BMessage key(B_KEY_DOWN);
	key.AddInt64("when", system_time());
	key.AddInt32("key", kVKey);
	key.AddInt32("modifiers", B_COMMAND_KEY | B_LEFT_COMMAND_KEY);
	key.AddInt32("raw_char", 'v');
	key.AddInt8("byte", 'v');
	key.AddString("bytes", "v");
	window.SendMessage(&key);
	key.what = B_KEY_UP;
	window.SendMessage(&key);
}
