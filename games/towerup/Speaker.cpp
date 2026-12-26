/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Music and the sounds of the city.
 */


#include "Speaker.h"

#include <Application.h>
#include <Entry.h>
#include <File.h>
#include <Path.h>
#include <Roster.h>
#include <SoundPlayer.h>

#include <new>
#include <string.h>

#include "Mixer.h"


static const int kRate = 44100;
static const int kLiftSound = kSoundings;
static const bigtime_t kLiftEvery = 2500000;

// As in Sounding, and the lift
static const char* const kFiles[] = { "evening", "morning", "city", "night",
	"rain", "wind", "crowd", "train", "helicopter", "lift" };


static void
fill(void* cookie, void* buffer, size_t size, const media_raw_audio_format&)
{
	((Mixer*)cookie)->Fill((float*)buffer, size / (2 * sizeof(float)));
}


static bool
read_file(const char* path, Wave& wave)
{
	BFile file(path, B_READ_ONLY);
	off_t size;
	if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK || size <= 0
		|| size > 32 * 1024 * 1024) {
		return false;
	}
	std::vector<uint8_t> data(size);
	return file.ReadExactly(data.data(), size) == B_OK
		&& read_wave(data, wave);
}


Speaker::Speaker()
	:
	fMixer(NULL),
	fPlayer(NULL),
	fStarted(false),
	fLastLift(0)
{
}


Speaker::~Speaker()
{
	if (fPlayer != NULL)
		fPlayer->Stop();
	delete fPlayer;
	delete fMixer;
}


void
Speaker::Play(const Atmosphere& what, bool music, bool sounds)
{
	if (!music && !sounds) {
		BeQuiet();
		return;
	}
	if (!fStarted)
		_Start();
	if (fPlayer == NULL)
		return;
	for (int i = 0; i < kSoundings; i++) {
		const bool wanted = i <= kMorningMusic ? music : sounds;
		fMixer->SetLoud(i, wanted ? what.loud[i] : 0);
	}
	if (sounds && what.opened > 0
		&& system_time() - fLastLift >= kLiftEvery) {
		fLastLift = system_time();
		fMixer->Play(kLiftSound, 0.22f, 0.7f * what.side);
	}
}


void
Speaker::BeQuiet()
{
	if (fPlayer == NULL)
		return;
	for (int i = 0; i < kSoundings; i++)
		fMixer->SetLoud(i, 0);
}


void
Speaker::_Start()
{
	fStarted = true;
	app_info info;
	BPath folder;
	if (be_app->GetAppInfo(&info) != B_OK || folder.SetTo(&info.ref) != B_OK
		|| folder.GetParent(&folder) != B_OK
		|| folder.Append("sounds") != B_OK) {
		return;
	}
	fMixer = new Mixer(kRate);
	for (const char* const name : kFiles) {
		BString leaf(name);
		leaf << ".wav";
		Wave wave;
		// One that is missing is silent.
		if (!read_file(BPath(folder.Path(), leaf).Path(), wave))
			wave = Wave();
		fMixer->Add(std::move(wave));
	}

	media_raw_audio_format format = media_raw_audio_format::wildcard;
	format.frame_rate = kRate;
	format.channel_count = 2;
	format.format = media_raw_audio_format::B_AUDIO_FLOAT;
	format.byte_order = B_MEDIA_HOST_ENDIAN;
	format.buffer_size = 2 * 2048 * sizeof(float);
	fPlayer = new BSoundPlayer(&format, "TowerUp", fill, NULL, fMixer);
	const media_raw_audio_format got = fPlayer->Format();
	if (fPlayer->InitCheck() != B_OK
		|| got.format != media_raw_audio_format::B_AUDIO_FLOAT
		|| got.channel_count != 2 || fPlayer->Start() != B_OK) {
		delete fPlayer;
		fPlayer = NULL;
		return;
	}
	fPlayer->SetHasData(true);
}
