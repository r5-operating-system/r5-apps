/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Mixes sounds that go round and sounds that play once.
 */


#include "Mixer.h"

#include <algorithm>
#include <math.h>
#include <string.h>


static uint32_t
number(const std::vector<uint8_t>& file, size_t at, int bytes)
{
	uint32_t value = 0;
	for (int i = 0; i < bytes; i++)
		value |= (uint32_t)file[at + i] << (8 * i);
	return value;
}


bool
read_wave(const std::vector<uint8_t>& file, Wave& wave)
{
	if (file.size() < 12 || memcmp(file.data(), "RIFF", 4) != 0
		|| memcmp(file.data() + 8, "WAVE", 4) != 0) {
		return false;
	}
	wave = Wave();
	size_t at = 12;
	while (file.size() - at >= 8) {
		const size_t size = number(file, at + 4, 4);
		const uint8_t* const name = file.data() + at;
		at += 8;
		if (size > file.size() - at)
			return false;
		if (memcmp(name, "fmt ", 4) == 0) {
			if (size < 16 || number(file, at, 2) != 1
				|| number(file, at + 14, 2) != 16) {
				return false;
			}
			wave.channels = number(file, at + 2, 2);
			wave.rate = number(file, at + 4, 4);
		} else if (memcmp(name, "data", 4) == 0) {
			if (wave.channels < 1 || wave.channels > 2 || wave.rate < 1000
				|| wave.rate > 192000) {
				return false;
			}
			const size_t count = size / 2 / wave.channels * wave.channels;
			wave.samples.resize(count);
			for (size_t i = 0; i < count; i++)
				wave.samples[i] = (int16_t)number(file, at + 2 * i, 2);
			return count > 0;
		}
		at += std::min(file.size() - at, size + size % 2);
	}
	return false;
}


Mixer::Mixer(int rate)
	:
	fRate(rate),
	fHeard(false)
{
}


int
Mixer::Add(Wave&& wave)
{
	fTracks.push_back({ std::move(wave), 0, 0, 0 });
	fGoals.push_back(0);
	return fTracks.size() - 1;
}


void
Mixer::SetLoud(int sound, float loud)
{
	if (sound < 0 || sound >= (int)fTracks.size())
		return;
	std::lock_guard<std::mutex> lock(fLock);
	fGoals[sound] = std::max(0.0f, std::min(1.0f, loud));
}


void
Mixer::Play(int sound, float loud, float side)
{
	if (sound < 0 || sound >= (int)fTracks.size()
		|| fTracks[sound].wave.samples.empty()) {
		return;
	}
	side = std::max(-1.0f, std::min(1.0f, side));
	std::lock_guard<std::mutex> lock(fLock);
	if (fNew.size() < kMostShots) {
		fNew.push_back({ sound, 0, loud * std::min(1.0f, 1 - side),
			loud * std::min(1.0f, 1 + side) });
	}
}


bool
Mixer::_Read(const Wave& wave, double at, bool round, float& left,
	float& right)
{
	const size_t count = wave.samples.size() / wave.channels;
	const size_t first = (size_t)at;
	if (first >= count)
		return false;
	size_t next = first + 1;
	if (next >= count)
		next = round ? 0 : first;
	const float part = (float)(at - first);
	const auto sample = [&](int channel) {
		const float a = wave.samples[first * wave.channels + channel];
		const float b = wave.samples[next * wave.channels + channel];
		return (a + (b - a) * part) / 32768;
	};
	left = sample(0);
	right = wave.channels == 2 ? sample(1) : left;
	return true;
}


void
Mixer::Fill(float* out, int frames)
{
	{
		std::lock_guard<std::mutex> lock(fLock);
		for (size_t i = 0; i < fTracks.size(); i++)
			fTracks[i].goal = fGoals[i];
		for (const Shot& shot : fNew) {
			if (fShots.size() < kMostShots)
				fShots.push_back(shot);
		}
		fNew.clear();
	}
	memset(out, 0, sizeof(float) * 2 * frames);

	// Up or down in about a second and a half
	const float near = 1 - expf(-1.0f / (0.45f * fRate));
	for (Track& track : fTracks) {
		if (track.goal == 0 && track.loud < 0.0005f) {
			track.loud = 0;
			track.at = 0;
			continue;
		}
		if (track.wave.samples.empty())
			continue;
		const double step = (double)track.wave.rate / fRate;
		const double count = track.wave.samples.size() / track.wave.channels;
		for (int i = 0; i < frames; i++) {
			float left = 0;
			float right = 0;
			_Read(track.wave, track.at, true, left, right);
			track.loud += (track.goal - track.loud) * near;
			out[2 * i] += left * track.loud;
			out[2 * i + 1] += right * track.loud;
			track.at += step;
			if (track.at >= count)
				track.at -= count;
		}
	}
	for (size_t s = 0; s < fShots.size();) {
		Shot& shot = fShots[s];
		const Wave& wave = fTracks[shot.sound].wave;
		const double step = (double)wave.rate / fRate;
		bool goes = true;
		for (int i = 0; goes && i < frames; i++) {
			float left = 0;
			float right = 0;
			goes = _Read(wave, shot.at, false, left, right);
			out[2 * i] += left * shot.left;
			out[2 * i + 1] += right * shot.right;
			shot.at += step;
		}
		if (goes)
			s++;
		else
			fShots.erase(fShots.begin() + s);
	}
	bool heard = !fShots.empty();
	for (const Track& track : fTracks)
		heard = heard || track.goal > 0 || track.loud > 0;
	fHeard = heard;
	// Never beyond the edge, and without a sharp corner before it
	for (int i = 0; i < 2 * frames; i++) {
		const float value = fabsf(out[i]);
		if (value > 0.7f)
			out[i] = copysignf(0.7f + 0.3f * tanhf((value - 0.7f) / 0.3f),
				out[i]);
	}
}


bool
Mixer::IsSilent()
{
	std::lock_guard<std::mutex> lock(fLock);
	return !fHeard && fNew.empty() && std::all_of(fGoals.begin(), fGoals.end(),
		[](float goal) { return goal == 0; });
}
