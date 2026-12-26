/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * ClipUp for R5.
 */
#ifndef CLIP_UP_H
#define CLIP_UP_H


#include <SupportDefs.h>


static const char* const kSignature = "application/x-vnd.pecora-clipup2";
static const char* const kDeskbarSignature
	= "application/x-vnd.pecora-clipup2-deskbar";
static const char* const kItemName = "ClipUp";
static const char* const kShowArgument = "--show";
static const char* const kQuietArgument = "--quiet";

enum {
	kMsgShow = 'cush',
	kMsgToggle = 'cutg',
	kMsgStop = 'cuqt'
		// and not again after the next sign in
};


// Shortcut.cpp: Option+Space opens ClipUp, unless the person already uses
// these keys. In the list of Settings, where the person can change it.
status_t	add_shortcut(const char* program);

// PasteTarget.cpp: the window that the person works in, and the keys that
// paste sent to it.
class PasteTarget {
public:
								PasteTarget();
			void				Find();
			void				Paste() const;

private:
			int32				fWindow;
};


#endif	// CLIP_UP_H
