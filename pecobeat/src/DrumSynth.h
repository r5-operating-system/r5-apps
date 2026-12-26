/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The drums. Every sound is calculated, none is recorded.
 */
#ifndef DRUM_SYNTH_H
#define DRUM_SYNTH_H


#include <memory>
#include <mutex>
#include <vector>

#include "Beat.h"


// Plain C++, so tests/run.sh can test it on the build computer.

typedef std::vector<float> Sample;

// One hit of the drum with this key of General MIDI, from -1 to 1.
Sample		make_drum(int key, float rate);


// Plays a song and single drums. The window and the thread that fills the
// sound buffers both use it.
class BeatPlayer {
public:
								BeatPlayer(float rate);

			void				SetSong(const Song& song);
			void				SetRepeat(bool repeat);
			void				Play(const BeatPlace& place);
			void				Stop();
			bool				IsPlaying() const;
			BeatPlace			Place() const;
			// No music, and no drum that still sounds.
			bool				IsSilent() const;
			void				Hit(int key, int volume);

			// Two channels, left and right after each other.
			void				Fill(float* buffer, size_t frames);

private:
			typedef std::shared_ptr<const Sample> SampleRef;

			struct Voice {
				SampleRef		sample;
				size_t			position;
				float			volume;
				int				key;
				float			fade;		// less every frame, 1: it goes on
			};

			struct Part {
				SampleRef		sample;
				float			volume;
			};

			SampleRef			_Sample(int key);
			void				_Start(const SampleRef& sample, float volume,
									int key);
			void				_Quiet(int key);
			void				_PlayTick();

	static	const size_t		kMostVoices = 48;

	mutable	std::mutex			fLock;
			const float			fRate;
			SampleRef			fSamples[kLastKey - kFirstKey + 1];
				// only the window's thread uses these
			Song				fSong;
			std::vector<Part>	fParts;
				// for each instrument of fSong
			std::vector<Voice>	fVoices;
			BeatPlace			fNext;
			BeatPlace			fPlace;
			bool				fRepeat;
			bool				fPlaying;
			double				fUntilTick;
				// in frames
};


#endif	// DRUM_SYNTH_H
