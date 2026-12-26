/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The drums. Every sound is calculated, none is recorded.
 */


#include "DrumSynth.h"

#include <math.h>
#include <stdint.h>

#include <algorithm>


// How a drum sounds: a tone that falls from one pitch to another, a second
// tone, a ringing metal sound, and noise. Times are in seconds, and say when
// about a third is left.
struct DrumSound {
	int		key;
	float	from, to, fall;			// the pitch of the tone, in Hz
	float	tone, toneTime;			// how loud, how long
	float	second;					// the pitch of a second tone, as a factor
	float	metal, metalTime;		// how loud, how long
	float	noise, noiseTime;
	float	filter;					// what is below this is not in the noise
	int		hits;					// close after each other, as in a clap
};

static const DrumSound kSounds[] = {
	{ 35, 120, 42, 0.045f, 1, 0.24f, 0, 0, 0, 0.10f, 0.006f, 1500, 1 },
	{ 36, 165, 50, 0.035f, 1, 0.20f, 0, 0, 0, 0.16f, 0.005f, 2500, 1 },
	{ 37, 1700, 1650, 0.01f, 0.8f, 0.018f, 1.5f, 0, 0, 0.35f, 0.010f, 2500, 1 },
	{ 38, 235, 180, 0.02f, 0.6f, 0.075f, 1.76f, 0, 0, 0.75f, 0.10f, 1400, 1 },
	{ 39, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0.085f, 1000, 4 },
	{ 40, 300, 225, 0.015f, 0.55f, 0.05f, 1.6f, 0, 0, 0.8f, 0.065f, 2400, 1 },
	{ 41, 115, 72, 0.09f, 1, 0.30f, 0, 0, 0, 0.10f, 0.02f, 800, 1 },
	{ 42, 0, 0, 1, 0, 1, 0, 0.5f, 0.022f, 0.5f, 0.022f, 7500, 1 },
	{ 43, 140, 88, 0.09f, 1, 0.28f, 0, 0, 0, 0.10f, 0.02f, 800, 1 },
	{ 44, 0, 0, 1, 0, 1, 0, 0.5f, 0.014f, 0.35f, 0.016f, 6000, 1 },
	{ 45, 170, 108, 0.08f, 1, 0.25f, 0, 0, 0, 0.10f, 0.02f, 900, 1 },
	{ 46, 0, 0, 1, 0, 1, 0, 0.5f, 0.17f, 0.5f, 0.15f, 7000, 1 },
	{ 47, 200, 130, 0.08f, 1, 0.23f, 0, 0, 0, 0.10f, 0.02f, 900, 1 },
	{ 48, 240, 158, 0.07f, 1, 0.21f, 0, 0, 0, 0.10f, 0.02f, 1000, 1 },
	{ 49, 0, 0, 1, 0, 1, 0, 0.45f, 0.55f, 0.6f, 0.42f, 4500, 1 },
	{ 50, 290, 192, 0.07f, 1, 0.19f, 0, 0, 0, 0.10f, 0.02f, 1000, 1 },
	{ 51, 3100, 3100, 1, 0.12f, 0.30f, 1.48f, 0.4f, 0.40f, 0.16f, 0.10f, 7000, 1 },
	{ 52, 0, 0, 1, 0, 1, 0, 0.7f, 0.45f, 0.5f, 0.30f, 2600, 1 },
	{ 53, 2100, 2100, 1, 0.6f, 0.35f, 1.51f, 0.3f, 0.30f, 0.05f, 0.05f, 7000, 1 },
	{ 54, 0, 0, 1, 0, 1, 0, 0.6f, 0.07f, 0.4f, 0.06f, 8000, 2 },
	{ 55, 0, 0, 1, 0, 1, 0, 0.45f, 0.24f, 0.6f, 0.20f, 5500, 1 },
	{ 56, 560, 555, 0.02f, 0.9f, 0.09f, 1.506f, 0, 0, 0.05f, 0.005f, 3000, 1 },
	{ 57, 0, 0, 1, 0, 1, 0, 0.45f, 0.65f, 0.6f, 0.50f, 3800, 1 },
	{ 58, 420, 380, 0.2f, 0.4f, 0.12f, 2.3f, 0, 0, 0.5f, 0.08f, 2200, 14 },
	{ 59, 3500, 3500, 1, 0.10f, 0.25f, 1.42f, 0.4f, 0.32f, 0.16f, 0.09f, 7500, 1 },
	{ 60, 460, 410, 0.02f, 1, 0.07f, 0, 0, 0, 0.12f, 0.008f, 2000, 1 },
	{ 61, 330, 290, 0.02f, 1, 0.09f, 0, 0, 0, 0.12f, 0.008f, 1800, 1 },
	{ 62, 390, 340, 0.015f, 1, 0.035f, 0, 0, 0, 0.25f, 0.010f, 1800, 1 },
	{ 63, 350, 310, 0.02f, 1, 0.14f, 0, 0, 0, 0.12f, 0.010f, 1500, 1 },
	{ 64, 235, 205, 0.02f, 1, 0.17f, 0, 0, 0, 0.12f, 0.010f, 1300, 1 },
	{ 65, 520, 430, 0.03f, 0.9f, 0.13f, 1.62f, 0, 0, 0.2f, 0.03f, 2200, 1 },
	{ 66, 370, 300, 0.03f, 0.9f, 0.15f, 1.62f, 0, 0, 0.2f, 0.03f, 1900, 1 },
	{ 67, 930, 930, 1, 0.8f, 0.14f, 2.71f, 0, 0, 0.05f, 0.005f, 3000, 1 },
	{ 68, 690, 690, 1, 0.8f, 0.16f, 2.71f, 0, 0, 0.05f, 0.005f, 3000, 1 },
	{ 69, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0.030f, 6500, 2 },
	{ 70, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0.022f, 5500, 1 },
	{ 71, 2350, 2300, 0.05f, 0.7f, 0.06f, 0, 0, 0, 0.12f, 0.06f, 2500, 1 },
	{ 72, 2350, 2300, 0.05f, 0.7f, 0.25f, 0, 0, 0, 0.12f, 0.22f, 2500, 1 },
	{ 73, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0.012f, 3000, 5 },
	{ 74, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0.016f, 2600, 14 },
	{ 75, 2500, 2480, 0.01f, 1, 0.028f, 0, 0, 0, 0.05f, 0.003f, 4000, 1 },
	{ 76, 1080, 1050, 0.01f, 1, 0.032f, 1.45f, 0, 0, 0.08f, 0.004f, 2500, 1 },
	{ 77, 790, 765, 0.01f, 1, 0.040f, 1.45f, 0, 0, 0.08f, 0.004f, 2200, 1 },
	{ 78, 420, 640, 0.05f, 0.8f, 0.06f, 2, 0, 0, 0.08f, 0.04f, 2000, 1 },
	{ 79, 380, 700, 0.15f, 0.8f, 0.18f, 2, 0, 0, 0.08f, 0.12f, 2000, 1 },
	{ 80, 4700, 4700, 1, 0.8f, 0.045f, 1.63f, 0, 0, 0.03f, 0.004f, 6000, 1 },
	{ 81, 4700, 4700, 1, 0.8f, 0.55f, 1.63f, 0, 0, 0.03f, 0.004f, 6000, 1 }
};

static const float kSecondTone = 0.55f;
static const float kHitGap = 0.011f;
	// between the hits of a clap
static const float kShortestAttack = 0.0008f;
	// without it a sound starts with a tick
static const float kPeak = 0.85f;
static const float kQuietest = 0.001f;
static const float kLongestSound = 3;
static const float kFadeTime = 0.012f;


// The partials of a struck piece of metal do not fit each other. These are
// about those of a cymbal.
static const float kMetal[] = { 2050, 3040, 3690, 5230, 6150, 8210 };


// Always the same noise, so a drum always sounds the same.
class Noise {
public:
	float Next()
	{
		fSeed = fSeed * 1664525 + 1013904223;
		return (int32_t)fSeed / 2147483648.0f;
	}

private:
	uint32_t	fSeed = 22222;
};


static const DrumSound&
sound_of(int key)
{
	for (const DrumSound& sound : kSounds) {
		if (sound.key == key)
			return sound;
	}
	return kSounds[0];
}


Sample
make_drum(int key, float rate)
{
	const DrumSound& sound = sound_of(key);
	const float longest = std::max({ sound.tone > 0 ? sound.toneTime : 0,
		sound.metal > 0 ? sound.metalTime : 0,
		sound.noise > 0 ? sound.noiseTime : 0 });
	const float extra = (sound.hits - 1) * kHitGap;
	const float length = std::min(kLongestSound,
		extra + longest * -logf(kQuietest));
	Sample sample(std::max((size_t)1, (size_t)(length * rate)));

	Noise noise;
	float phase = 0;
	float metalPhase[6] = {};
	float low = 0;
	float metalLow = 0;
	const float pi = (float)M_PI;
	// A filter of one pole. Above half the rate there is nothing to filter.
	const auto pole = [rate, pi](float pitch) {
		return 1 - expf(-2 * pi * std::min(pitch, 0.45f * rate) / rate);
	};
	const float noisePole = pole(sound.filter);
	const float metalPole = pole(6000);
	float peak = 0;
	for (size_t i = 0; i < sample.size(); i++) {
		const float time = i / rate;
		// The last hit rings on, those before it are short.
		const int hit = std::min((int)(time / kHitGap), sound.hits - 1);
		const float sinceHit = time - hit * kHitGap;
		float value = 0;
		if (sound.tone > 0) {
			const float pitch = sound.to
				+ (sound.from - sound.to) * expf(-time / sound.fall);
			phase += pitch / rate;
			float tone = sinf(2 * pi * phase);
			if (sound.second > 0)
				tone += kSecondTone * sinf(2 * pi * phase * sound.second);
			value += sound.tone * tone * expf(-time / sound.toneTime);
		}
		if (sound.metal > 0) {
			float metal = 0;
			for (int j = 0; j < 6; j++) {
				metalPhase[j] += kMetal[j] / rate;
				metalPhase[j] -= floorf(metalPhase[j]);
				metal += metalPhase[j] < 0.5f ? 1 : -1;
			}
			metalLow += (metal - metalLow) * metalPole;
			value += sound.metal * (metal - metalLow) / 3
				* expf(-sinceHit / sound.metalTime);
		}
		if (sound.noise > 0) {
			const float white = noise.Next();
			low += (white - low) * noisePole;
			const float decay = hit < sound.hits - 1
				? std::min(sound.noiseTime, kHitGap / 3) : sound.noiseTime;
			value += sound.noise * (white - low) * expf(-sinceHit / decay);
		}
		value *= std::min(1.0f, time / kShortestAttack);
		sample[i] = value;
		peak = std::max(peak, fabsf(value));
	}
	// To nothing at the end, and all as loud as each other.
	const size_t end = std::min(sample.size(), (size_t)(0.005f * rate));
	for (size_t i = 0; i < sample.size(); i++) {
		const size_t left = sample.size() - 1 - i;
		sample[i] *= peak > 0 ? kPeak / peak : 0;
		if (left < end)
			sample[i] *= (float)left / end;
	}
	return sample;
}


// #pragma mark - BeatPlayer


BeatPlayer::BeatPlayer(float rate)
	:
	fRate(rate),
	fRepeat(false),
	fPlaying(false),
	fUntilTick(0)
{
	fVoices.reserve(kMostVoices);
}


BeatPlayer::SampleRef
BeatPlayer::_Sample(int key)
{
	key = std::max(kFirstKey, std::min(kLastKey, key));
	SampleRef& sample = fSamples[key - kFirstKey];
	if (sample == NULL)
		sample = std::make_shared<const Sample>(make_drum(key, fRate));
	return sample;
}


static float
loudness(int volume)
{
	// As MIDI has it: twice as far is four times as loud.
	const float part = std::max(0, std::min(kLoudest, volume))
		/ (float)kLoudest;
	return part * part;
}


void
BeatPlayer::SetSong(const Song& song)
{
	// What takes time is done before the other thread has to wait.
	std::vector<Part> parts;
	for (const Instrument& instrument : song.instruments) {
		parts.push_back({ _Sample(instrument.key),
			loudness(instrument.volume) * loudness(song.volume) });
	}
	Song copy(song);
	{
		const std::lock_guard<std::mutex> lock(fLock);
		std::swap(fSong, copy);
		std::swap(fParts, parts);
		const auto exists = [this](const BeatPlace& place) {
			return place.step < (int)fSong.order.size()
				&& (place.step < 0
					|| fSong.order[place.step] == place.pattern)
				&& place.tick < fSong.bars[place.pattern] * kTicksPerBar;
		};
		if (!exists(fNext)) {
			// The song got shorter, or has another pattern here.
			fNext.step = std::min(fNext.step, (int)fSong.order.size() - 1);
			if (fNext.step >= 0)
				fNext.pattern = fSong.order[fNext.step];
			fNext.tick %= fSong.bars[fNext.pattern] * kTicksPerBar;
		}
		if (!exists(fPlace))
			fPlace = fNext;
	}
}


void
BeatPlayer::SetRepeat(bool repeat)
{
	const std::lock_guard<std::mutex> lock(fLock);
	fRepeat = repeat;
}


void
BeatPlayer::Play(const BeatPlace& place)
{
	const std::lock_guard<std::mutex> lock(fLock);
	fNext = fPlace = place;
	fUntilTick = 0;
	fPlaying = true;
}


void
BeatPlayer::Stop()
{
	const std::lock_guard<std::mutex> lock(fLock);
	fPlaying = false;
	for (Voice& voice : fVoices)
		_Quiet(voice.key);
}


bool
BeatPlayer::IsPlaying() const
{
	const std::lock_guard<std::mutex> lock(fLock);
	return fPlaying;
}


BeatPlace
BeatPlayer::Place() const
{
	const std::lock_guard<std::mutex> lock(fLock);
	return fPlace;
}


bool
BeatPlayer::IsSilent() const
{
	const std::lock_guard<std::mutex> lock(fLock);
	return !fPlaying && fVoices.empty();
}


void
BeatPlayer::Hit(int key, int volume)
{
	const SampleRef sample = _Sample(key);
	const std::lock_guard<std::mutex> lock(fLock);
	_Start(sample, loudness(volume), key);
}


void
BeatPlayer::_Quiet(int key)
{
	const float fade = powf(kQuietest, 1 / (kFadeTime * fRate));
	for (Voice& voice : fVoices) {
		if (voice.key == key)
			voice.fade = std::min(voice.fade, fade);
	}
}


void
BeatPlayer::_Start(const SampleRef& sample, float volume, int key)
{
	// A closed hi-hat ends the sound of the open one. The same drum again
	// takes the place of the hit before it.
	const int kOpenHat = 46;
	if (key == 42 || key == 44)
		_Quiet(kOpenHat);
	_Quiet(key);
	if (fVoices.size() >= kMostVoices)
		fVoices.erase(fVoices.begin());
	fVoices.push_back({ sample, 0, volume, key, 1 });
}


void
BeatPlayer::_PlayTick()
{
	fPlace = fNext;
	for (size_t i = 0; i < fSong.instruments.size(); i++) {
		const Instrument& instrument = fSong.instruments[i];
		switch (instrument.Note(fNext.pattern, fNext.tick)) {
			case kNoteOn:
				_Start(fParts[i].sample, fParts[i].volume, instrument.key);
				break;
			case kNoteOff:
				_Quiet(instrument.key);
				break;
		}
	}
	if (!next_tick(fSong, fRepeat, &fNext))
		fPlaying = false;
}


void
BeatPlayer::Fill(float* buffer, size_t frames)
{
	std::fill(buffer, buffer + frames * 2, 0.0f);
	const std::lock_guard<std::mutex> lock(fLock);
	// 16 ticks to a beat
	const double perTick = 60.0 / fSong.speed / 16 * fRate;
	size_t done = 0;
	while (done < frames) {
		if (fPlaying && fUntilTick < 1) {
			_PlayTick();
			fUntilTick += perTick;
			continue;
		}
		size_t count = frames - done;
		if (fPlaying)
			count = std::min(count, (size_t)fUntilTick);
		for (Voice& voice : fVoices) {
			const Sample& sample = *voice.sample;
			const size_t end = std::min(count, sample.size()
				- voice.position);
			for (size_t i = 0; i < end; i++) {
				const float value = sample[voice.position++] * voice.volume;
				buffer[(done + i) * 2] += value;
				buffer[(done + i) * 2 + 1] += value;
				voice.volume *= voice.fade;
			}
		}
		fVoices.erase(std::remove_if(fVoices.begin(), fVoices.end(),
			[](const Voice& voice) {
				return voice.position >= voice.sample->size()
					|| (voice.fade < 1 && voice.volume < kQuietest);
			}), fVoices.end());
		if (fPlaying)
			fUntilTick -= count;
		done += count;
	}
	// Many drums at once: rounded off, not cut off.
	for (size_t i = 0; i < frames * 2; i++)
		buffer[i] = tanhf(buffer[i] * 0.8f);
}
