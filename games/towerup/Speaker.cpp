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

#include <math.h>
#include <new>
#include <string.h>

#include "Mixer.h"


static const int kRate = 44100;
static const int kLiftSound = kSoundings;
static const int kFirstOnce = kLiftSound + 1;
static const bigtime_t kLiftEvery = 2500000;
static const bigtime_t kTryEvery = 10000000;

// As in Sounding, the lift, and as in OnceSound
static const char* const kFiles[] = { "evening", "morning", "city", "night",
	"rain", "wind", "crowd", "train", "helicopter", "water",
	"gates", "stage",
	"dance", "works", "lift",
	"build", "remove", "no", "money", "star", "alarm", "news", "pick",
	"stopped", "feast" };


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
	fThread(-1),
	fReady(true),
	fNextTry(0),
	fPlays(false),
	fLastLift(0),
	fMusic(1),
	fTower(1),
	fStreet(1),
	fRain(true)
{
}


Speaker::~Speaker()
{
	if (fThread >= 0) {
		status_t status;
		wait_for_thread(fThread, &status);
	}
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
	if (!fReady)
		return;
	if (fPlayer == NULL) {
		// Again after a while: the media server may still be starting.
		if (system_time() < fNextTry)
			return;
		status_t status;
		if (fThread >= 0)
			wait_for_thread(fThread, &status);
		fNextTry = system_time() + kTryEvery;
		fReady = false;
		fThread = spawn_thread(_Prepare, "tower sounds", B_NORMAL_PRIORITY,
			this);
		if (fThread < 0 || resume_thread(fThread) != B_OK)
			fReady = true;
		return;
	}
	for (int i = 0; i < kSoundings; i++) {
		const bool wanted = i <= kMorningMusic ? music : sounds;
		const float part = i <= kMorningMusic ? fMusic
			: i == kRainSound && !fRain ? 0
			: i == kCitySound || i == kNightSound || i == kRainSound
				|| i == kWindSound ? fStreet : fTower;
		fMixer->SetLoud(i, wanted ? what.loud[i] * part : 0);
	}
	if (sounds && what.opened > 0
		&& system_time() - fLastLift >= kLiftEvery) {
		fLastLift = system_time();
		fMixer->Play(kLiftSound, 0.22f * fTower, 0.7f * what.side);
	}
	_StartWhenHeard();
	_StopWhenSilent();
}


void
Speaker::PlayOnce(OnceSound sound, float loud)
{
	// The first time the files are still being read.
	if (!fReady || fPlayer == NULL || loud <= 0)
		return;
	fMixer->Play(kFirstOnce + sound, loud, 0);
	_StartWhenHeard();
}


void
Speaker::SetLoud(float music, float tower, float street, bool rain)
{
	fMusic = music;
	fTower = tower;
	fStreet = street;
	fRain = rain;
}


void
Speaker::_StartWhenHeard()
{
	if (!fPlays && !fMixer->IsSilent() && fPlayer->Start() == B_OK) {
		fPlayer->SetHasData(true);
		fPlays = true;
	}
}


void
Speaker::BeQuiet()
{
	if (!fReady || fPlayer == NULL)
		return;
	for (int i = 0; i < kSoundings; i++)
		fMixer->SetLoud(i, 0);
	_StopWhenSilent();
}


// Called a few times a second, so it has faded away first.
void
Speaker::_StopWhenSilent()
{
	if (fPlays && fMixer->IsSilent()) {
		fPlays = false;
		fPlayer->SetHasData(false);
		fPlayer->Stop();
	}
}


int32
Speaker::_Prepare(void* data)
{
	Speaker* const speaker = static_cast<Speaker*>(data);
	if (speaker->fMixer == NULL)
		speaker->_ReadWaves();
	speaker->_MakePlayer();
	speaker->fReady = true;
	return 0;
}


void
Speaker::_ReadWaves()
{
	fMixer = new Mixer(kRate);
	app_info info;
	BPath folder;
	const bool found = be_app->GetAppInfo(&info) == B_OK
		&& folder.SetTo(&info.ref) == B_OK
		&& folder.GetParent(&folder) == B_OK
		&& folder.Append("sounds") == B_OK;
	for (const char* const name : kFiles) {
		BString leaf(name);
		leaf << ".wav";
		Wave wave;
		// One that is missing is silent.
		if (!found || !read_file(BPath(folder.Path(), leaf).Path(), wave))
			wave = Wave();
		fMixer->Add(std::move(wave));
	}
}


void
Speaker::_MakePlayer()
{
	media_raw_audio_format format = media_raw_audio_format::wildcard;
	format.frame_rate = kRate;
	format.channel_count = 2;
	format.format = media_raw_audio_format::B_AUDIO_FLOAT;
	format.byte_order = B_MEDIA_HOST_ENDIAN;
	format.buffer_size = 2 * 2048 * sizeof(float);
	BSoundPlayer* const player = new BSoundPlayer(&format, "TowerUp", fill,
		NULL, fMixer);
	const media_raw_audio_format got = player->Format();
	if (player->InitCheck() != B_OK
		|| got.format != media_raw_audio_format::B_AUDIO_FLOAT
		|| got.channel_count != 2 || got.frame_rate < 1000) {
		delete player;
		return;
	}
	// The media kit may give another rate than was asked for.
	fMixer->SetRate((int)roundf(got.frame_rate));
	fPlayer = player;
}
