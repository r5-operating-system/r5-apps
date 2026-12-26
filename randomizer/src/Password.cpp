/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Makes a password, and says how strong it is.
 */


#include "Password.h"

#include <math.h>
#include <string.h>

#include <algorithm>


static const char* const kLetters = "abcdefghijklmnopqrstuvwxyz";
static const char* const kUpperCase = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char* const kDigits = "0123456789";
static const char* const kSigns = "!@#$%^&*";
static const char* const kLookalikes = "lI0O";


static std::string
without_lookalikes(const char* from, unsigned flags)
{
	std::string result;
	for (; *from != '\0'; from++) {
		if ((flags & kNoLookalikes) == 0 || strchr(kLookalikes, *from) == NULL)
			result += *from;
	}
	return result;
}


// The kinds that have to be in the password. Returns how many there are.
static int
kinds(unsigned flags, std::string (&found)[4])
{
	int count = 0;
	found[count++] = without_lookalikes(kLetters, flags);
	if ((flags & kCapitals) != 0)
		found[count++] = without_lookalikes(kUpperCase, flags);
	if ((flags & kNumbers) != 0)
		found[count++] = without_lookalikes(kDigits, flags);
	if ((flags & kSymbols) != 0)
		found[count++] = kSigns;
	return count;
}


static void
wipe(std::string& text)
{
	volatile char* bytes = text.empty() ? NULL : &text[0];
	for (size_t i = 0; i < text.size(); i++)
		bytes[i] = '\0';
	text.clear();
}


// A place below "count", each as likely as the others: a byte beyond the
// last whole multiple of "count" is not used.
static bool
random_below(size_t count, random_source source, size_t* place)
{
	const size_t limit = 256 - 256 % count;
	unsigned char byte;
	do {
		if (!source(&byte, 1))
			return false;
	} while (byte >= limit);
	*place = byte % count;
	return true;
}


bool
make_password(int length, unsigned flags, random_source source,
	std::string* password)
{
	length = std::max(kShortestPassword, std::min(kLongestPassword, length));
	std::string found[4];
	const int count = kinds(flags, found);
	std::string all;
	for (int i = 0; i < count; i++)
		all += found[i];

	// Again until every kind is in it. To put a missing kind in afterwards
	// would make some passwords more likely than others.
	password->clear();
	password->reserve(length + 1);
	for (;;) {
		wipe(*password);
		for (int i = 0; i < length; i++) {
			size_t place;
			if (!random_below(all.size(), source, &place)) {
				wipe(*password);
				return false;
			}
			*password += all[place];
		}
		bool complete = true;
		for (int i = 0; i < count; i++) {
			complete = complete
				&& password->find_first_of(found[i]) != std::string::npos;
		}
		if (complete)
			return true;
	}
}


double
password_bits(int length, unsigned flags)
{
	std::string found[4];
	const int count = kinds(flags, found);
	size_t characters = 0;
	for (int i = 0; i < count; i++)
		characters += found[i].size();
	// Those that miss a kind do not count (inclusion and exclusion).
	double part = 0;
	for (int missing = 0; missing < 1 << count; missing++) {
		size_t left = characters;
		bool even = true;
		for (int i = 0; i < count; i++) {
			if ((missing & 1 << i) != 0) {
				left -= found[i].size();
				even = !even;
			}
		}
		const double share = pow((double)left / characters, length);
		part += even ? share : -share;
	}
	// Too short for one of each kind: there is no such password.
	if (length < count || part <= 0)
		return 0;
	return length * log2((double)characters) + log2(part);
}


int
password_strength(double bits)
{
	if (bits < 45)
		return 1;
	if (bits < 65)
		return 2;
	return bits < 90 ? 3 : 4;
}
