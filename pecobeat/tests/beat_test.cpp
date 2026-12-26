/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The song, the order of play, and the sounds of PecoBeat.
 */


#include "Beat.cpp"
#include "DrumSynth.cpp"

#include <stdio.h>


#define CHECK(expression) check(expression, #expression, __LINE__)

static int sFailed = 0;
static const float kRate = 44100;


static void
check(bool ok, const char* what, int line)
{
	if (ok)
		return;
	printf("line %d: %s\n", line, what);
	sFailed++;
}


static void
test_song()
{
	Song song;
	CHECK(song.LastPattern() == -1);
	song.instruments.resize(2);
	song.SetPad(1, 2, 5, true);
	CHECK(song.IsPadOn(1, 2, 5) && !song.IsPadOn(1, 2, 4)
		&& !song.IsPadOn(0, 2, 5) && !song.IsPadOn(1, 1, 5));
	CHECK(song.LastPattern() == 2);
	// a note between two pads lights the pad before it, and goes with it
	song.instruments[1].SetNote(2, 5 * kTicksPerPad + 3, kNoteOn);
	song.SetPad(1, 2, 5, false);
	CHECK(song.IsPatternEmpty(2));
	song.SetPad(0, 0, 63, true);
	song.bars[0] = 4;
	song.CopyPattern(0, 11);
	CHECK(song.IsPadOn(0, 11, 63) && song.bars[11] == 4);
	song.ClearPattern(11);
	CHECK(song.IsPatternEmpty(11) && song.bars[11] == 1);
	song.order.push_back(7);
	CHECK(song.LastPattern() == 7);
	const Song example = example_song();
	CHECK(example.LastPattern() == 3 && example.order.size() == 8);
}


static int
ticks_until_end(const Song& song, bool repeat, BeatPlace place, int most)
{
	int count = 1;
	while (count < most && next_tick(song, repeat, &place))
		count++;
	return count;
}


static void
test_order()
{
	Song song = example_song();
	song.bars[1] = 2;
	BeatPlace start;
	start.step = 0;
	start.pattern = song.order[0];
	// 8 patterns, two of which are twice as long
	CHECK(ticks_until_end(song, false, start, 5000) == 10 * kTicksPerBar);
	CHECK(ticks_until_end(song, true, start, 5000) == 5000);
	BeatPlace only;
	only.pattern = 1;
	CHECK(ticks_until_end(song, false, only, 5000) == 5000);
	BeatPlace place = only;
	for (int i = 0; i < 2 * kTicksPerBar; i++)
		next_tick(song, false, &place);
	CHECK(place.tick == 0 && place.pattern == 1 && place.step == -1);
}


static void
test_drums()
{
	for (int key = kFirstKey; key <= kLastKey; key++) {
		CHECK(sound_of(key).key == key);
		const Sample sample = make_drum(key, kRate);
		float peak = 0;
		bool numbers = true;
		for (const float value : sample) {
			peak = std::max(peak, fabsf(value));
			numbers = numbers && isfinite(value);
		}
		CHECK(numbers);
		CHECK(peak > kPeak * 0.8f && peak <= kPeak + 0.001f);
		CHECK(sample.size() > 0.01f * kRate
			&& sample.size() <= kLongestSound * kRate);
		CHECK(fabsf(sample.front()) < 0.01f && fabsf(sample.back()) < 0.01f);
	}
}


static void
test_player()
{
	Song song;
	song.speed = 150;
	song.instruments.resize(1);
	song.instruments[0].key = 75;		// a short sound
	song.instruments[0].volume = kLoudest;
	song.SetPad(0, 0, 0, true);
	song.SetPad(0, 0, 4, true);
	song.order = { 0 };
	BeatPlayer player(kRate);
	player.SetSong(song);
	CHECK(player.IsSilent());
	BeatPlace start;
	start.step = 0;
	player.Play(start);
	// One bar at 150 beats a minute is 1.6 seconds; in small pieces, as the
	// sound comes in.
	std::vector<float> music((size_t)(2 * kRate) * 2);
	for (size_t i = 0; i < music.size(); i += 2 * 700)
		player.Fill(&music[i], std::min((size_t)700, (music.size() - i) / 2));
	CHECK(!player.IsPlaying() && player.IsSilent());
	std::vector<size_t> hits;
	size_t last = 0;
	for (size_t i = 0; i < music.size() / 2; i++) {
		CHECK(fabsf(music[i * 2]) <= 1);
		if (fabsf(music[i * 2]) < 0.01f)
			continue;
		if (hits.empty() || i - last > kRate / 10)
			hits.push_back(i);
		last = i;
	}
	CHECK(hits.size() == 2);
	// the second hit is one beat later: 0.4 seconds
	CHECK(hits.size() == 2
		&& abs((int)(hits[1] - hits[0]) - (int)(0.4f * kRate)) <= 2);

	// the song changes while it plays
	song = example_song();
	player.SetSong(song);
	start.step = 7;
	start.pattern = song.order[7];
	player.SetRepeat(true);
	player.Play(start);
	player.Fill(&music[0], 20000);
	song.order.resize(2);
	player.SetSong(song);
	player.Fill(&music[0], 20000);
	CHECK(player.IsPlaying() && player.Place().step < 2);
	player.Stop();
	player.Fill(&music[0], 20000);
	CHECK(player.IsSilent());
	player.Hit(200, 64);
	CHECK(!player.IsSilent());
}


int
main()
{
	test_song();
	test_order();
	test_drums();
	test_player();
	if (sFailed > 0) {
		printf("beat_test: %d failed\n", sFailed);
		return 1;
	}
	printf("beat_test: ok\n");
	return 0;
}
