/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Music and the sounds of the city.
 */
#ifndef SPEAKER_H
#define SPEAKER_H


#include <OS.h>

#include <atomic>

#include "Atmosphere.h"


// In the order of the files
enum OnceSound {
	kSoundBuild = 0,
	kSoundRemove,
	kSoundNo,
	kSoundMoney,
	kSoundStar,
	kSoundAlarm,
	kSoundNews,
	kSoundPick,
	kSoundStopped,
	kSoundFeast,
	kSoundCount
};


class BSoundPlayer;
class Mixer;


class Speaker {
public:
								Speaker();
								~Speaker();

			// Nothing happens on a computer without an audio device.
			void				Play(const Atmosphere& what, bool music,
									bool sounds);
			void				BeQuiet();
			// Once, over the rest: one of the sounds of the game itself
			void				PlayOnce(OnceSound sound, float loud);
			// 0 to 1 each: the music, the tower, and what is outside, with
			// the rain or without
			void				SetLoud(float music, float tower,
									float street, bool rain);

private:
								Speaker(const Speaker&);
			Speaker&			operator=(const Speaker&);

	static	int32				_Prepare(void* data);
			void				_ReadWaves();
			void				_MakePlayer();
			void				_StartWhenHeard();
			void				_StopWhenSilent();

			Mixer*				fMixer;
			BSoundPlayer*		fPlayer;
			// Reads the files and finds the media server: that takes too long
			// for the window. What is above is the thread's until fReady.
			thread_id			fThread;
			std::atomic<bool>	fReady;
			bigtime_t			fNextTry;	// when there is no player
			bool				fPlays;
			bigtime_t			fLastLift;
			float				fMusic;
			float				fTower;
			float				fStreet;
			bool				fRain;
};


#endif	// SPEAKER_H
