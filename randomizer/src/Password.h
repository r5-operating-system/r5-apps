/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Makes a password, and says how strong it is.
 */
#ifndef PASSWORD_H
#define PASSWORD_H


#include <stddef.h>

#include <string>


// Plain C++, so tests/run.sh can test it on the build computer.

enum password_flags {
	kCapitals = 1 << 0,
	kNumbers = 1 << 1,
	kSymbols = 1 << 2,
	kNoLookalikes = 1 << 3
		// without l, I, 0 and O
};

static const int kShortestPassword = 4;
static const int kLongestPassword = 64;
static const int kDefaultLength = 16;

// Fills the buffer with bytes that nobody can predict; false when it cannot.
typedef bool (*random_source)(void* buffer, size_t size);

// Small letters, and at least one of every other kind that is asked for.
// Every password that fits this is as likely as another. False when there
// are no random bytes; then "password" is empty.
bool		make_password(int length, unsigned flags, random_source source,
				std::string* password);

// How many times somebody who knows the settings has to double their number
// of guesses.
double		password_bits(int length, unsigned flags);

// 1 (weak) to 4 (very strong)
int			password_strength(double bits);


#endif	// PASSWORD_H
