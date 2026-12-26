/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Music and the sounds of the city.
 */
#ifndef SPEAKER_H
#define SPEAKER_H


#include <SupportDefs.h>

#include "Atmosphere.h"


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

private:
								Speaker(const Speaker&);
			Speaker&			operator=(const Speaker&);

			void				_Start();

			Mixer*				fMixer;
			BSoundPlayer*		fPlayer;
			bool				fStarted;
			bigtime_t			fLastLift;
};


#endif	// SPEAKER_H
