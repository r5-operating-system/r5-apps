/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Mixes sounds that go round and sounds that play once. Plain C++.
 */
#ifndef MIXER_H
#define MIXER_H


#include <mutex>
#include <stddef.h>
#include <stdint.h>
#include <vector>


struct Wave {
	int						channels = 1;
	int						rate = 0;
	std::vector<int16_t>	samples;	// left and right in turn
};

// A file with 16 bits samples, as make-sounds.py writes them
bool	read_wave(const std::vector<uint8_t>& file, Wave& wave);


class Mixer {
public:
								Mixer(int rate);

			// Before Fill() is used; the number of the sound
			int					Add(Wave&& wave);

			// A sound that goes round: how loud, reached slowly. One that is
			// silent begins at its start again.
			void				SetLoud(int sound, float loud);
			// Once
			void				Play(int sound, float loud, float side);
				// -1 left to 1 right
			// Two channels, left and right in turn
			void				Fill(float* out, int frames);
			// Nothing to be heard, now and next
			bool				IsSilent();

private:
	struct Track {
		Wave	wave;
		double	at;
		float	loud;
		float	goal;
	};
	struct Shot {
		int		sound;
		double	at;
		float	left;
		float	right;
	};
	static const size_t kMostShots = 6;

	static	bool				_Read(const Wave& wave, double at, bool round,
									float& left, float& right);

			int					fRate;
			std::mutex			fLock;		// only for a moment
			std::vector<Track>	fTracks;
			std::vector<Shot>	fShots;
			std::vector<Shot>	fNew;
			std::vector<float>	fGoals;
};


#endif	// MIXER_H
