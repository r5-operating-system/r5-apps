/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The settings of Postan. Nothing of an account is in there: that is in
 * Online accounts and the key store.
 */


#include "Postan.h"


static const struct {
	const char*			name;
	bool Settings::*	value;
} kSettings[] = {
	{ "show boosts", &Settings::showBoosts },
	{ "show replies", &Settings::showReplies },
	{ "show sensitive media", &Settings::showMedia },
	{ "show text with a warning", &Settings::showWarned },
	{ "notifications", &Settings::notify },
	{ "notify of mentions", &Settings::notifyMentions },
	{ "notify of followers", &Settings::notifyFollows },
	{ "notify of boosts", &Settings::notifyBoosts },
	{ "notify of likes", &Settings::notifyLikes },
	{ "notify of the rest", &Settings::notifyOther }
};


void
Settings::Read(const BMessage& message)
{
	for (size_t i = 0; i < B_COUNT_OF(kSettings); i++) {
		this->*kSettings[i].value = message.GetBool(kSettings[i].name,
			this->*kSettings[i].value);
	}
}


void
Settings::Write(BMessage* message) const
{
	for (size_t i = 0; i < B_COUNT_OF(kSettings); i++) {
		message->RemoveName(kSettings[i].name);
		message->AddBool(kSettings[i].name, this->*kSettings[i].value);
	}
}


bool
Settings::operator==(const Settings& other) const
{
	for (size_t i = 0; i < B_COUNT_OF(kSettings); i++) {
		if (this->*kSettings[i].value != other.*kSettings[i].value)
			return false;
	}
	return true;
}
