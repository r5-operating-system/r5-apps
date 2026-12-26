/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How Randomizer makes a password.
 */


#include "Password.cpp"

#include <stdio.h>


#define CHECK(expression) check(expression, #expression, __LINE__)

static int sFailed = 0;
static unsigned sNext = 1;
static bool sBroken = false;


static void
check(bool ok, const char* what, int line)
{
	if (ok)
		return;
	printf("line %d: %s\n", line, what);
	sFailed++;
}


// Always the same numbers, so that a failure comes back.
static bool
counted_bytes(void* buffer, size_t size)
{
	unsigned char* const bytes = (unsigned char*)buffer;
	for (size_t i = 0; i < size; i++) {
		sNext = sNext * 1103515245 + 12345;
		bytes[i] = sNext >> 16;
	}
	return !sBroken;
}


static void
test_kinds()
{
	for (unsigned flags = 0; flags < 16; flags++) {
		for (int length = 4; length <= 64; length += 5) {
			std::string password;
			CHECK(make_password(length, flags, counted_bytes, &password));
			CHECK((int)password.size() == length);
			const bool capitals
				= password.find_first_of(kUpperCase) != std::string::npos;
			const bool numbers
				= password.find_first_of(kDigits) != std::string::npos;
			const bool symbols
				= password.find_first_of(kSigns) != std::string::npos;
			CHECK(capitals == ((flags & kCapitals) != 0));
			CHECK(numbers == ((flags & kNumbers) != 0));
			CHECK(symbols == ((flags & kSymbols) != 0));
			CHECK(password.find_first_of(kLetters) != std::string::npos);
			if ((flags & kNoLookalikes) != 0) {
				CHECK(password.find_first_of(kLookalikes)
					== std::string::npos);
			}
		}
	}
}


static void
test_limits()
{
	std::string password;
	CHECK(make_password(0, 0, counted_bytes, &password));
	CHECK(password.size() == 4);
	CHECK(make_password(1000, 0, counted_bytes, &password));
	CHECK(password.size() == 64);
	sBroken = true;
	CHECK(!make_password(16, 0, counted_bytes, &password));
	CHECK(password.empty());
	sBroken = false;
}


// Every character about as often as another. The bounds are wide: 5 times
// the standard deviation of a fair choice.
static void
test_even()
{
	const int rounds = 4000;
	int count[256] = {};
	for (int i = 0; i < rounds; i++) {
		std::string password;
		make_password(64, kCapitals | kNumbers | kSymbols, counted_bytes,
			&password);
		for (size_t j = 0; j < password.size(); j++)
			count[(unsigned char)password[j]]++;
	}
	const std::string all = std::string(kLetters) + kUpperCase + kDigits
		+ kSigns;
	const double expected = 64.0 * rounds / all.size();
	for (size_t i = 0; i < all.size(); i++) {
		CHECK(fabs(count[(unsigned char)all[i]] - expected)
			< 5 * sqrt(expected));
	}
}


static void
test_strength()
{
	// 26 letters, nothing else
	CHECK(fabs(password_bits(10, 0) - 10 * log2(26.0)) < 0.001);
	// one of each of 4 kinds in 4 places: 4! orders
	CHECK(fabs(password_bits(4, kCapitals | kNumbers | kSymbols)
		- log2(24.0 * 26 * 26 * 10 * 8)) < 0.001);
	CHECK(password_bits(3, 7) == 0);
	CHECK(password_strength(password_bits(4, kCapitals)) == 1);
	CHECK(password_strength(password_bits(16,
		kCapitals | kNumbers | kNoLookalikes)) == 4);
	for (int length = 5; length <= 64; length++)
		CHECK(password_bits(length, 7) > password_bits(length - 1, 7));
}


int
main()
{
	test_kinds();
	test_limits();
	test_even();
	test_strength();
	if (sFailed > 0) {
		printf("password_test: %d failed\n", sFailed);
		return 1;
	}
	printf("password_test: ok\n");
	return 0;
}
