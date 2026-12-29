/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the windows of Postan tell each other, and the settings.
 */
#ifndef POSTAN_H
#define POSTAN_H


#include <Message.h>
#include <String.h>


extern const char* const kSignature;
extern const char* const kWebsite;


enum {
	kMsgSettingsWindow = 'psse',
	kMsgSettingsChanged = 'pssc',
		// "settings": what write() gives
	kMsgAddAccount = 'psaa',
	kMsgSignInAgain = 'pssa',
	kMsgSignOut = 'psso',
		// "account": string
	kMsgSignedIn = 'pssi',
	kMsgPosted = 'pspo',
		// "account", and "edited": bool
	kMsgAbout = 'psab',
	kMsgOpenNotification = 'pson'
		// "account"
};


struct Settings {
	bool				showBoosts = true;
	bool				showReplies = true;
	bool				showMedia = false;
	bool				showWarned = false;
	bool				notify = true;
	bool				notifyMentions = true;
	bool				notifyFollows = true;
	bool				notifyBoosts = true;
	bool				notifyLikes = true;
	bool				notifyOther = true;

	void				Read(const BMessage& message);
	void				Write(BMessage* message) const;
	bool				operator==(const Settings& other) const;
};


#endif	// POSTAN_H
