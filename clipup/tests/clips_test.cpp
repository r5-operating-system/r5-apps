/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What ClipUp remembers, and in which order.
 */


#include "Clips.cpp"

#include <stdio.h>


#define CHECK(expression) check(expression, #expression, __LINE__)

static int sFailed = 0;


static void
check(bool ok, const char* what, int line)
{
	if (ok)
		return;
	printf("line %d: %s\n", line, what);
	sFailed++;
}


static Clip
clip(uint64_t id, const char* text, time_t time = 1000)
{
	Clip result;
	result.id = id;
	result.hash = contents_hash(text, strlen(text));
	result.size = strlen(text);
	result.time = time;
	result.title = text;
	result.app = "Sendan";
	return result;
}


static std::string
title(const char* text)
{
	return title_of_text(text, strlen(text));
}


static bool
link(const char* text)
{
	return is_link(text, strlen(text));
}


static void
test_text()
{
	CHECK(title("  \n\n  Milk\tand bread \r\nmore") == "Milk and bread");
	CHECK(title("") == "");
	CHECK(title(" \n ") == "");
	// 199 letters and then one of two bytes: all of it, or nothing
	std::string wide(199, 'a');
	wide += "\xc3\xa9\xc3\xa9";
	CHECK(title(wide.c_str()) == wide.substr(0, 201));
	CHECK(link("https://r5-operating-system.github.io/\n"));
	CHECK(link("mailto:a@b.c"));
	CHECK(!link("https://"));
	CHECK(!link("see https://a.b"));
	CHECK(!link("https://a.b and more"));
	CHECK(!link(""));
}


static void
test_add()
{
	Clips clips;
	std::vector<uint64_t> gone;
	CHECK(clips.Add(clip(1, "one"), false, &gone) == 1);
	CHECK(clips.Add(clip(2, "two"), false, &gone) == 2);
	CHECK(clips.SetPinned(1, true, &gone));
	// the same again: the old id, in front, still pinned
	Clip again = clip(3, "one", 2000);
	again.app = "ClipUp";
	CHECK(clips.Add(again, true, &gone) == 1);
	CHECK(clips.All().size() == 2 && clips.All()[0].id == 1);
	CHECK(clips.All()[0].pinned && clips.All()[0].time == 2000);
	CHECK(clips.All()[0].app == "Sendan");
	CHECK(gone.empty());
	CHECK(!clips.SetPinned(9, true, &gone) && !clips.Remove(9));
	clips.RemoveUnpinned(&gone);
	CHECK(gone.size() == 1 && gone[0] == 2 && clips.Find(2) == NULL);
	CHECK(clips.Remove(1) && clips.All().empty());
}


static void
test_limits()
{
	Clips clips;
	std::vector<uint64_t> gone;
	clips.Add(clip(1, "first"), false, &gone);
	clips.SetPinned(1, true, &gone);
	for (size_t i = 0; i < Clips::kMostClips + 5; i++) {
		clips.Add(clip(10 + i, std::to_string(i).c_str()), false, &gone);
		CHECK(gone.size() == (i < Clips::kMostClips
			? 0 : i + 1 - Clips::kMostClips));
	}
	CHECK(clips.All().size() == Clips::kMostClips + 1);
	CHECK(gone[0] == 10 && clips.Find(1) != NULL);

	// one that is too large pushes the others out, and stays
	gone.clear();
	Clip large = clip(99, "large");
	large.size = Clips::kMostBytes + 1;
	clips.Add(large, false, &gone);
	CHECK(clips.All().size() == 2 && clips.Find(99) != NULL);
	CHECK(gone.size() == Clips::kMostClips);
	// unpinning can push one out too
	gone.clear();
	clips.SetPinned(1, false, &gone);
	CHECK(gone.size() == 1 && gone[0] == 1);
}


static void
test_rows()
{
	Clips clips;
	std::vector<uint64_t> gone;
	clips.Add(clip(1, "Address", 100), false, &gone);
	clips.Add(clip(2, "yesterday", 200), false, &gone);
	clips.Add(clip(3, "Milk", 1100), false, &gone);
	clips.Add(clip(4, "Bread", 1200), false, &gone);
	clips.SetPinned(1, true, &gone);
	std::vector<ClipRow> rows = clips.Rows("", 1000);
	CHECK(rows.size() == 7);
	CHECK(rows[0].heading == kPinnedHeading);
	CHECK(clips.All()[rows[1].index].id == 1);
	CHECK(rows[2].heading == kTodayHeading);
	CHECK(clips.All()[rows[3].index].id == 4);
	CHECK(clips.All()[rows[4].index].id == 3);
	CHECK(rows[5].heading == kEarlierHeading);
	rows = clips.Rows("MILK", 1000);
	CHECK(rows.size() == 2 && rows[0].heading == kTodayHeading);
	CHECK(clips.Rows("sendan", 1000).size() == 7);
	CHECK(clips.Rows("nothing", 1000).empty());
}


int
main()
{
	test_text();
	test_add();
	test_limits();
	test_rows();
	if (sFailed > 0) {
		printf("clips_test: %d failed\n", sFailed);
		return 1;
	}
	printf("clips_test: ok\n");
	return 0;
}
