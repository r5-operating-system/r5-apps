#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of TowerUp: make-sounds.py <folder>

They are calculated here, from sine waves and noise. No recording is used.
"""
import math
import multiprocessing
import pathlib
import random
import struct
import sys
import wave

RATE = 44100


def silence(seconds):
	return [0.0] * int(RATE * seconds)


def bell(out, start, note, length, loud, parts=((1, 1.0), (2.0, 0.35), (3.01, 0.12))):
	"""A struck tone. `note` in half tones from the A of 440 Hz."""
	first = int(start * RATE)
	for part, strength in parts:
		step = 2 * math.pi * 440 * 2 ** (note / 12) * part / RATE
		fall = 5.0 * part ** 0.5 / length
		for i in range(min(int(length * RATE), len(out) - first)):
			t = i / RATE
			out[first + i] += loud * strength * math.sin(step * i) \
				* min(1.0, t / 0.004) * math.exp(-fall * t)


def thump(out, start, high, low, length, loud, noise=0.0, seed=1):
	"""A knock: a tone that falls, with some noise at its start."""
	first = int(start * RATE)
	chance = random.Random(seed)
	phase = last = 0.0
	for i in range(min(int(length * RATE), len(out) - first)):
		t = i / RATE
		phase += 2 * math.pi * (low + (high - low) * math.exp(-28 * t)) / RATE
		last += 0.35 * (chance.uniform(-1, 1) - last)
		out[first + i] += loud * min(1.0, t / 0.002) * (math.sin(phase)
			* math.exp(-7 * t / length) + noise * last * math.exp(-30 * t / length))


def build():
	out = silence(0.32)
	thump(out, 0, 260, 95, 0.16, 0.6, 1.2, 3)
	thump(out, 0.11, 320, 130, 0.2, 0.45, 0.9, 4)
	return out


def remove():
	out = silence(0.42)
	thump(out, 0, 170, 60, 0.4, 0.7, 2.2, 5)
	return out


def no():
	out = silence(0.3)
	bell(out, 0, -17, 0.14, 0.4, ((1, 1.0), (3, 0.25)))
	bell(out, 0.12, -20, 0.18, 0.4, ((1, 1.0), (3, 0.25)))
	return out


def money():
	out = silence(0.8)
	bell(out, 0, 19, 0.3, 0.3)
	bell(out, 0.08, 24, 0.7, 0.35)
	return out


def star():
	out = silence(2.2)
	for i, note in enumerate((3, 7, 10, 15)):
		bell(out, i * 0.13, note, 1.0, 0.3)
	for note in (3, 10, 15, 19):
		bell(out, 0.58, note, 1.6, 0.17)
	return out


def feast():
	"""The building is a true Tower: a call, its answer, and a long chord"""
	out = silence(5.4)
	beat = 0.21
	for at, note in ((0, 3), (1, 7), (2, 10), (3, 15), (5, 10), (6, 15),
			(8, 12), (9, 15), (10, 19), (12, 17), (13, 15), (14, 17)):
		bell(out, at * beat, note, 1.0, 0.2)
	for at, chord in ((0, (-9, -2)), (4, (-9, -2)), (8, (-12, -5)),
			(12, (-7, 0))):
		for note in chord:
			bell(out, at * beat, note, 1.2, 0.13)
	for i, note in enumerate((-9, -2, 3, 7, 10, 15, 19, 22)):
		bell(out, 16 * beat + i * 0.035, note, 1.9, 0.11)
	return out


def alarm():
	out = silence(1.3)
	for i in range(3):
		bell(out, i * 0.4, 7, 0.24, 0.35, ((1, 1.0), (2, 0.5), (3, 0.3)))
		bell(out, i * 0.4 + 0.18, 2, 0.24, 0.35, ((1, 1.0), (2, 0.5), (3, 0.3)))
	return out


def news():
	out = silence(0.7)
	bell(out, 0, 12, 0.4, 0.3)
	bell(out, 0.14, 8, 0.55, 0.3)
	return out


def pick():
	out = silence(0.07)
	bell(out, 0, 20, 0.06, 0.25, ((1, 1.0),))
	return out


def stopped():
	"""A lift that comes to rest between two sighs of its motor"""
	out = silence(0.9)
	phase = 0.0
	for i in range(int(0.7 * RATE)):
		t = i / RATE
		phase += 2 * math.pi * (70 + 120 * math.exp(-4 * t)) / RATE
		out[i] += 0.4 * min(1.0, t / 0.02) * math.exp(-4 * t) \
			* (math.sin(phase) + 0.3 * math.sin(2 * phase))
	thump(out, 0.5, 150, 60, 0.35, 0.5, 1.0, 6)
	return out


# --- what lasts: music and the sounds of the city, at a lower rate ---

SLOW = 22050


def hertz(key):
	"""Of a key of the piano; 69 is the A of 440 Hz."""
	return 440 * 2 ** ((key - 69) / 12)


def shaped(length, attack, fall, tone):
	"""`tone(t)` that comes up fast and dies away."""
	count = int(length * SLOW)
	end = 0.08
	return [tone(i / SLOW) * min(1.0, i / SLOW / attack)
		* math.exp(-fall * i / SLOW) * min(1.0, (length - i / SLOW) / end)
		for i in range(count)]


def piano(key, length):
	"""An electric piano"""
	w = 2 * math.pi * hertz(key)
	sin, exp = math.sin, math.exp
	return shaped(length, 0.004, 1.5, lambda t:
		sin(w * t + 1.3 * exp(-4 * t) * sin(w * t))
		+ 0.12 * exp(-14 * t) * sin(9 * w * t))


def vibes(key, length):
	"""A vibraphone, with its slow tremble"""
	w = 2 * math.pi * hertz(key)
	sin, exp = math.sin, math.exp
	return shaped(length + 0.9, 0.003, 1.3, lambda t:
		(sin(w * t) + 0.22 * exp(-5 * t) * sin(4 * w * t))
		* (0.82 + 0.18 * sin(32 * t)))


def bass(key, length):
	w = 2 * math.pi * hertz(key)
	sin = math.sin
	return shaped(length, 0.008, 2.0, lambda t:
		sin(w * t) + 0.45 * sin(2 * w * t) + 0.16 * sin(3 * w * t))


def brush(length, fall, seed):
	"""A brush on a drum: the high part of noise"""
	chance = random.Random(seed)
	last = [0.0]

	def tone(t):
		now = chance.uniform(-1, 1)
		high = now - last[0]
		last[0] = now
		return high
	return shaped(length, 0.012, fall, tone)


class Band:
	"""Plays into two channels that go round, so that the end fits the
	start."""

	def __init__(self, beats, tempo, swing):
		self.beat = 60 / tempo
		self.swing = swing
		self.count = int(beats * self.beat * SLOW)
		self.sides = [[0.0] * self.count, [0.0] * self.count]
		self.known = {}

	def play(self, voice, beat, key, length, loud, side):
		"""`side`: 0 left to 1 right"""
		name = (voice, key, length)
		if name not in self.known:
			self.known[name] = voice(key, length * self.beat)
		sound = self.known[name]
		whole = math.floor(beat)
		late = self.swing if beat - whole == 0.5 else 0
		self.put(sound, whole + (beat - whole) + late, loud, side)

	def put(self, sound, beat, loud, side):
		at = int(beat * self.beat * SLOW) % self.count
		for channel, part in zip(self.sides, (1 - side, side)):
			strength = loud * part * 2
			first = min(len(sound), self.count - at)
			channel[at:at + first] = [a + strength * b for a, b
				in zip(channel[at:at + first], sound)]
			if first < len(sound):
				rest = sound[first:]
				channel[:len(rest)] = [a + strength * b for a, b
					in zip(channel, rest)]

	def finish(self):
		"""With a room around it"""
		left, right = self.sides
		done = [list(left), list(right)]
		for late, loud, crossed in ((0.031, 0.2, 1), (0.053, 0.17, 0),
				(0.089, 0.14, 1), (0.137, 0.1, 0), (0.211, 0.07, 1)):
			shift = int(late * SLOW)
			for i in range(2):
				source = self.sides[i ^ crossed]
				moved = source[-shift:] + source[:-shift]
				done[i] = [a + loud * b for a, b in zip(done[i], moved)]
		return done


def song(chords, tune, tempo, swing, order, bars, lively):
	"""`chords`: bass key and the hand above it; `order`: which for each bar"""
	band = Band(4 * len(order), tempo, swing)
	soft, hard = brush(0.09, 40, 1), brush(0.3, 9, 2)
	for bar, name in enumerate(order):
		start = 4 * bar
		low, hand = chords[name]
		fifth = low + 7 if low < 40 else low - 5
		for beat, key, length in ((0, low, 1.4), (1.5, low, 0.5),
				(2, fifth, 1.4), (3.5, fifth, 0.5)):
			band.play(bass, start + beat, key, length, 0.2, 0.5)
		hits = ((0, 1.2), (1.5, 1.0), (3, 0.8)) if bar % 2 == 0 \
			else ((0.5, 1.0), (2, 1.3), (3.5, 0.5))
		for beat, length in hits:
			for i, key in enumerate(hand):
				band.play(piano, start + beat, key, length, 0.055,
					0.34 + 0.04 * i)
		for half in range(8):
			band.put(soft, start + half / 2 + (swing if half % 2 else 0),
				(0.05 if half % 2 else 0.028) * lively, 0.68)
		for beat in (1, 3):
			band.put(hard, start + beat, 0.045 * lively, 0.42)
	for bar, notes in enumerate(bars):
		for beat, key, length in tune[notes]:
			band.play(vibes, 4 * bar + beat, key, length, 0.13, 0.6)
	return band.finish()


def evening():
	"""The start screen, and the evenings: slow"""
	chords = {
		"F": (41, (57, 60, 64, 67)), "Dm": (38, (53, 57, 60, 64)),
		"Gm": (43, (53, 57, 58, 62)), "C": (36, (52, 57, 58, 62)),
		"Am": (33, (55, 60, 64)), "D": (38, (54, 57, 60, 63)),
		"Cs": (36, (55, 58, 62, 65)), "Bb": (34, (50, 53, 57, 60)),
		"Bbm": (34, (49, 53, 55, 60)), "D9": (38, (54, 57, 60, 64)),
	}
	tune = [
		((0, 72, 1.5), (1.5, 76, 0.5), (2, 79, 2)),
		((0.5, 77, 0.5), (1, 76, 1), (2, 72, 1.5)),
		((0, 70, 1), (1, 74, 1), (2, 77, 1.5), (3.5, 76, 0.5)),
		((0, 74, 1.5), (1.5, 69, 2)),
		((0, 72, 1.5), (1.5, 76, 0.5), (2, 81, 1.5), (3.5, 79, 0.5)),
		((0, 78, 1), (1, 75, 1), (2, 72, 1.5)),
		((0, 70, 0.5), (0.5, 74, 0.5), (1, 77, 1.5), (2.5, 74, 1)),
		((0, 72, 3),),
		((0, 74, 1), (1, 77, 1), (2, 81, 2)),
		((0, 79, 1.5), (1.5, 77, 0.5), (2, 73, 2)),
		((0, 76, 1.5), (1.5, 72, 2)),
		((0.5, 74, 0.5), (1, 78, 1), (2, 76, 2)),
		((0, 77, 1), (1, 74, 1), (2, 70, 2)),
		((0, 69, 1.5), (1.5, 74, 2)),
		((0, 72, 3),),
		((1, 74, 0.5), (1.5, 77, 0.5), (2, 79, 2)),
		((0, 70, 0.5), (0.5, 74, 0.5), (1, 76, 0.5), (1.5, 79, 1.5)),
		((0, 77, 3.5),),
	]
	order = "F Dm Gm C Am D Gm Cs Bb Bbm Am D9 Gm C F Cs F Dm Gm C Am D C F"
	return song(chords, tune, 96, 0.12, order.split(),
		list(range(16)) + [0, 1, 2, 3, 4, 5, 16, 17], 0.8)


def morning():
	"""By day: lighter and faster"""
	chords = {
		"D": (38, (54, 57, 61, 64)), "Em": (40, (55, 59, 62, 66)),
		"A": (33, (55, 59, 61, 66)), "Fm": (42, (57, 61, 64, 66)),
		"B": (35, (57, 61, 63, 66)), "G": (43, (59, 62, 66, 69)),
		"Gm": (43, (58, 62, 64, 67)),
	}
	tune = [
		((0, 78, 0.5), (1, 81, 0.5), (1.5, 85, 1), (3, 83, 0.5), (3.5, 81, 0.5)),
		((0.5, 78, 0.5), (1, 76, 0.5), (1.5, 74, 2)),
		((0, 79, 0.5), (1, 78, 0.5), (1.5, 76, 1), (3, 74, 0.5), (3.5, 71, 0.5)),
		((0.5, 73, 0.5), (1, 76, 0.5), (1.5, 78, 2)),
		((0, 81, 0.5), (1, 85, 0.5), (1.5, 88, 1), (3, 85, 0.5), (3.5, 81, 0.5)),
		((0.5, 83, 0.5), (1, 81, 0.5), (1.5, 75, 2)),
		((0, 76, 0.5), (0.5, 79, 0.5), (1.5, 83, 1), (3, 79, 1)),
		((0, 78, 0.5), (1, 76, 0.5), (1.5, 73, 1.5)),
		((0, 74, 1), (1, 78, 0.5), (1.5, 81, 2)),
		((0, 82, 1), (1, 79, 0.5), (1.5, 76, 2)),
		((0, 81, 1), (1, 76, 0.5), (1.5, 73, 2)),
		((0.5, 75, 0.5), (1, 78, 0.5), (1.5, 81, 2)),
		((0, 79, 1), (1, 76, 0.5), (1.5, 71, 2)),
		((0, 73, 0.5), (0.5, 76, 0.5), (1.5, 79, 1), (3, 81, 1)),
		((0, 78, 3),),
		((2, 81, 0.5), (2.5, 83, 0.5), (3, 85, 1)),
		((0, 73, 0.5), (1, 76, 0.5), (1.5, 74, 2.5)),
	]
	order = "D D Em A Fm B Em A G Gm Fm B Em A D D D D Em A Fm B Em A"
	return song(chords, tune, 116, 0.05, order.split(),
		list(range(16)) + [0, 1, 2, 3, 4, 5, 6, 16], 1.0)


def noise(seconds, seed, low, high):
	"""Noise between two pitches, that goes round without a seam"""
	chance = random.Random(seed)
	fade = SLOW // 2
	count = int(seconds * SLOW)
	up = 1 - math.exp(-2 * math.pi * high / SLOW)
	down = 1 - math.exp(-2 * math.pi * low / SLOW)
	fast = fast2 = slow = 0.0
	out = []
	for _ in range(count + fade):
		fast += up * (chance.uniform(-1, 1) - fast)
		fast2 += up * (fast - fast2)
		slow += down * (fast2 - slow)
		out.append(fast2 - slow)
	for i in range(fade):
		part = i / fade
		out[i] = out[i] * part ** 0.5 + out[count + i] * (1 - part) ** 0.5
	return out[:count]


def wave_of(seconds, turns, phase=0.0):
	"""From 0 to 1 and back, `turns` times in all"""
	step = 2 * math.pi * turns / int(seconds * SLOW)
	return [0.5 - 0.5 * math.cos(step * i + phase)
		for i in range(int(seconds * SLOW))]


def city():
	"""Traffic far away"""
	seconds = 14
	far = noise(seconds, 11, 40, 220)
	near = noise(seconds, 12, 200, 900)
	first, second = wave_of(seconds, 2), wave_of(seconds, 3, 2)
	return [[2.4 * a + 0.55 * b * (p ** 4 + 0.6 * q ** 6)
		for a, b, p, q in zip(far, near, first, second)]]


def night():
	"""Crickets, and the city still further away"""
	seconds = 10
	far = noise(seconds, 21, 40, 160)
	out = [1.3 * a for a in far]
	for pitch, every, start, loud in ((4150, 0.62, 0.0, 0.055),
			(4480, 0.8, 0.31, 0.04), (3900, 1.25, 0.55, 0.03)):
		step = 2 * math.pi * pitch / SLOW
		every = seconds / round(seconds / every)
		for turn in range(round(seconds / every)):
			first = int((start + turn * every) * SLOW)
			# three or four short strokes
			for i in range(int(0.16 * SLOW)):
				t = i / SLOW
				stroke = max(0.0, math.sin(2 * math.pi * 24 * t)) ** 2
				out[(first + i) % len(out)] += loud * stroke \
					* math.sin(step * i)
	return [out]


def rain():
	seconds = 8
	out = [0.75 * a for a in noise(seconds, 31, 900, 6500)]
	chance = random.Random(32)
	for _ in range(420):
		first = chance.randrange(len(out))
		step = 2 * math.pi * chance.uniform(1100, 3200) / SLOW
		loud = chance.uniform(0.02, 0.09)
		for i in range(260):
			out[(first + i) % len(out)] += loud * math.sin(step * i) \
				* math.exp(-i / 60)
	return [out]


def wind():
	"""High up"""
	seconds = 12
	low, high = noise(seconds, 41, 90, 330), noise(seconds, 42, 350, 800)
	first, second = wave_of(seconds, 1), wave_of(seconds, 2, 1)
	return [[1.6 * a * (0.35 + 0.65 * p) + 0.8 * b * q ** 3
		for a, b, p, q in zip(low, high, first, second)]]


def crowd():
	"""People who talk: vowels, too many at a time to follow one"""
	seconds = 12
	count = int(seconds * SLOW)
	out = [0.0] * count
	vowels = ((730, 1090), (270, 2290), (530, 1840), (570, 840), (440, 1020),
		(300, 870))
	chance = random.Random(51)
	cache = {}
	for speaker in range(11):
		pitch = chance.choice((98, 110, 123, 131, 185, 196, 208, 220))
		at = chance.uniform(0, 2)
		loud = chance.uniform(0.35, 1)
		while at < seconds:
			vowel = chance.randrange(len(vowels))
			bend = chance.randrange(3)
			name = (pitch, vowel, bend)
			if name not in cache:
				one, two = vowels[vowel]
				length = 0.12 + 0.04 * bend
				tones = []
				for part in range(1, int(2600 / pitch)):
					f = pitch * (0.95 + 0.05 * bend) * part
					strength = (math.exp(-((f - one) / 130) ** 2)
						+ 0.4 * math.exp(-((f - two) / 190) ** 2)
						+ 0.12 / part)
					if strength > 0.03:
						tones.append((2 * math.pi * f / SLOW, strength))
				size = int(length * SLOW)
				sound = [0.0] * size
				for step, strength in tones:
					sound = [a + strength * math.sin(step * i)
						for i, a in enumerate(sound)]
				cache[name] = [a * math.sin(math.pi * i / size) ** 1.5
					for i, a in enumerate(sound)]
			first = int(at * SLOW)
			for i, a in enumerate(cache[name]):
				out[(first + i) % count] += loud * a
			at += len(cache[name]) / SLOW * chance.uniform(0.75, 1.15)
			if chance.random() < 0.16:
				at += chance.uniform(0.3, 1.4)
	soft = noise(seconds, 52, 200, 1200)
	return [[0.06 * a + 0.2 * b for a, b in zip(out, soft)]]


def train():
	"""The metro under the tower"""
	seconds = 6
	out = [2.2 * a for a in noise(seconds, 61, 45, 380)]
	knock = shaped(0.16, 0.003, 22, lambda t:
		math.sin(2 * math.pi * 92 * t) + 0.5 * math.sin(2 * math.pi * 173 * t))
	for turn in range(8):
		for late in (0, 0.13):
			first = int((turn * seconds / 8 + late) * SLOW)
			for i, a in enumerate(knock):
				out[(first + i) % len(out)] += 0.3 * a
	return [out]


def helicopter():
	seconds = 4
	low, high = noise(seconds, 71, 60, 420), noise(seconds, 72, 600, 2400)
	beat = wave_of(seconds, 44)
	return [[(2.6 * a + 0.9 * b) * (0.18 + p ** 5)
		for a, b, p in zip(low, high, beat)]]


def water():
	"""A pool: soft waves, and drops now and then"""
	seconds = 9
	low, high = noise(seconds, 81, 150, 700), noise(seconds, 82, 700, 2600)
	first, second = wave_of(seconds, 3), wave_of(seconds, 5, 1)
	out = [a * (0.4 + 0.6 * p) + 0.5 * b * q ** 2
		for a, b, p, q in zip(low, high, first, second)]
	chance = random.Random(83)
	for _ in range(26):
		start = chance.randrange(len(out))
		pitch = chance.uniform(500, 1100)
		loud = chance.uniform(0.05, 0.16)
		phase = 0.0
		for i in range(int(0.09 * SLOW)):
			t = i / SLOW
			# a drop: its tone goes up
			phase += 2 * math.pi * pitch * (1 + 5 * t) / SLOW
			out[(start + i) % len(out)] += loud * math.sin(phase) \
				* math.exp(-38 * t)
	return [out]


def gates():
	"""The gates of the station: a short tone and a click for each person"""
	seconds = 6
	out = [0.0] * int(seconds * SLOW)
	chance = random.Random(91)
	tone = shaped(0.09, 0.003, 18, lambda t:
		math.sin(2 * math.pi * 988 * t)
		+ 0.2 * math.sin(2 * math.pi * 1976 * t))
	click = brush(0.05, 70, 92)
	at = 0.1
	while at < seconds - 0.3:
		first = int(at * SLOW)
		loud = chance.uniform(0.4, 1)
		for i, a in enumerate(tone):
			out[(first + i) % len(out)] += loud * a
		later = first + int(0.16 * SLOW)
		for i, a in enumerate(click):
			out[(later + i) % len(out)] += 0.35 * loud * a
		at += chance.uniform(0.28, 0.9)
	return [out]


def muffled(channels, high):
	"""As through a wall: without what is above `high`"""
	near = 1 - math.exp(-2 * math.pi * high / SLOW)
	done = []
	for channel in channels:
		first = second = 0.0
		out = []
		# twice round, so that the end fits the start
		for i in range(2 * len(channel)):
			first += near * (channel[i % len(channel)] - first)
			second += near * (first - second)
			if i >= len(channel):
				out.append(second)
		done.append(out)
	return done


def strings(key, length):
	"""A cello or a violin"""
	w = 2 * math.pi * hertz(key)
	sin = math.sin
	return shaped(length + 0.15, 0.09, 0.35, lambda t:
		sum(sin(part * (w * t + 0.02 * sin(34 * t))) / part ** 1.3
			for part in range(1, 7)))


def stage():
	"""A concert: a piano and two strings"""
	chords = {
		"Dm": (50, (62, 65, 69)), "Gm": (43, (62, 67, 70)),
		"C": (48, (60, 64, 67)), "F": (41, (60, 65, 69)),
		"Bb": (46, (62, 65, 70)), "A": (45, (61, 64, 69)),
	}
	order = "Dm Bb F C Gm Dm A A Dm Bb F C Gm A Dm Dm".split()
	tune = (((0, 81, 2), (2, 77, 1)), ((0, 74, 2), (2, 77, 1)),
		((0, 76, 1), (1, 77, 1), (2, 81, 1)), ((0, 79, 3),),
		((0, 82, 2), (2, 79, 1)), ((0, 77, 2), (2, 74, 1)),
		((0, 73, 1), (1, 76, 1), (2, 79, 1)), ((0, 76, 3),),
		((0, 81, 2), (2, 86, 1)), ((0, 84, 1), (1, 82, 1), (2, 77, 1)),
		((0, 81, 2), (2, 77, 1)), ((0, 79, 1), (1, 76, 1), (2, 72, 1)),
		((0, 74, 1), (1, 79, 1), (2, 82, 1)),
		((0, 81, 1), (1, 79, 1), (2, 73, 1)), ((0, 74, 3),), ())
	band = Band(3 * len(order), 84, 0)
	for bar, name in enumerate(order):
		low, hand = chords[name]
		band.play(strings, 3 * bar, low, 2.9, 0.1, 0.7)
		for half in range(6):
			key = (low + 12, hand[0], hand[1], hand[2], hand[1], hand[0])[half]
			band.play(piano, 3 * bar + half / 2, key, 1, 0.07, 0.4)
		for beat, key, length in tune[bar]:
			band.play(strings, 3 * bar + beat, key, length, 0.09, 0.3)
	return muffled(band.finish(), 1800)


def dance():
	"""A disco: mostly its bass and drums"""
	order = ((33, (57, 60, 64)), (29, (57, 60, 65)), (36, (55, 60, 64)),
		(31, (55, 59, 62))) * 2
	band = Band(4 * len(order), 118, 0)
	drum = shaped(0.3, 0.002, 11, lambda t:
		math.sin(2 * math.pi * (48 * t + 5.5 * (1 - math.exp(-24 * t)))))
	hat, clap = brush(0.06, 50, 111), brush(0.18, 18, 112)
	for bar, (low, hand) in enumerate(order):
		for beat in range(4):
			at = 4 * bar + beat
			band.put(drum, at, 0.5, 0.5)
			band.put(hat, at + 0.5, 0.09, 0.62)
			band.play(bass, at + 0.5, low + 12, 0.45, 0.26, 0.5)
			if beat % 2 == 1:
				band.put(clap, at, 0.12, 0.4)
				band.play(bass, at, low + 7 + 12, 0.3, 0.14, 0.5)
		for beat in (0.5, 1.5, 2.5, 3):
			for i, key in enumerate(hand):
				band.play(piano, 4 * bar + beat, key, 0.35, 0.06,
					0.3 + 0.2 * i)
	return muffled([list(side) for side in band.sides], 1100)


def works():
	"""Builders: hammers on wood and steel, a drill, and someone who welds"""
	seconds = 9
	out = [0.0] * int(seconds * SLOW)
	chance = random.Random(121)

	def put(sound, at, loud):
		first = int(at * SLOW)
		for i, a in enumerate(sound):
			out[(first + i) % len(out)] += loud * a

	knock = brush(0.04, 90, 122)
	wood = [a + 0.25 * b for a, b in zip(shaped(0.13, 0.001, 38, lambda t:
		math.sin(2 * math.pi * 410 * t) + 0.6 * math.sin(2 * math.pi * 655 * t)),
		knock + [0.0] * SLOW)]
	steel = [a + 0.2 * b for a, b in zip(shaped(0.5, 0.001, 13, lambda t:
		0.5 * math.sin(2 * math.pi * 1240 * t)
		+ 0.4 * math.sin(2 * math.pi * 2085 * t)
		+ 0.25 * math.sin(2 * math.pi * 3310 * t)), knock + [0.0] * SLOW)]
	for start, count, every, sound, loud in ((0.2, 5, 0.36, wood, 0.8),
			(2.9, 3, 0.45, steel, 0.4), (4.6, 6, 0.31, wood, 0.6),
			(7.3, 3, 0.4, wood, 0.75), (6.4, 2, 0.5, steel, 0.28)):
		for i in range(count):
			put(sound, start + i * every + chance.uniform(-0.02, 0.02),
				loud * chance.uniform(0.75, 1))
	for start, length in ((2.05, 0.7), (6.0, 1.1)):
		phase = 0.0
		count = int(length * SLOW)
		grind = noise(length + 0.1, 123, 700, 2600)
		for i in range(count):
			t = i / SLOW
			phase += 2 * math.pi * 165 * min(1, 0.6 + 3 * t) / SLOW
			rises = min(1.0, t / 0.08, (length - t) / 0.12)
			out[int(start * SLOW) + i] += 0.13 * rises * (math.sin(phase)
				+ 0.6 * math.sin(3 * phase) + 0.4 * math.sin(7 * phase)
				+ 1.5 * grind[i])
	hiss = noise(seconds, 124, 1800, 7000)
	for start, length in ((0.9, 1.5), (4.0, 1.7), (7.8, 0.9)):
		first = int(start * SLOW)
		count = int(length * SLOW)
		crackle = 1.0
		for i in range(count):
			if i % 180 == 0:
				crackle = chance.uniform(0.25, 1)
			rises = min(1.0, i / 400, (count - i) / 900)
			out[first + i] += 0.22 * rises * crackle * hiss[first + i]
	return [out]


def lift():
	"""A lift opens its doors: one soft bell"""
	out = shaped(1.3, 0.002, 4.2, lambda t:
		math.sin(2 * math.pi * 1318.5 * t)
		+ 0.3 * math.exp(-4 * t) * math.sin(2 * math.pi * 2 * 1318.5 * t)
		+ 0.12 * math.exp(-9 * t) * math.sin(2 * math.pi * 3.01 * 1318.5 * t))
	return [out]


SHORT = (build, remove, no, money, star, alarm, news, pick, stopped,
	feast)
# and how loud the loudest moment is
LASTING = ((evening, 0.85), (morning, 0.85), (city, 0.6), (night, 0.4),
	(rain, 0.5), (wind, 0.6), (crowd, 0.6), (train, 0.8), (helicopter, 0.8),
	(water, 0.6), (gates, 0.5), (stage, 0.7),
	(dance, 0.75), (works, 0.6), (lift, 0.6))


def write(path, channels, rate):
	samples = [s for both in zip(*channels) for s in both]
	with wave.open(str(path), "wb") as file:
		file.setnchannels(len(channels))
		file.setsampwidth(2)
		file.setframerate(rate)
		file.writeframes(struct.pack(f"<{len(samples)}h",
			*(int(s * 32767) for s in samples)))


def make_one(which):
	folder = pathlib.Path(sys.argv[1])
	if which < len(SHORT):
		make = SHORT[which]
		samples = make()
		# no click at the end
		tail = min(len(samples), int(0.01 * RATE))
		for i in range(tail):
			samples[-1 - i] *= i / tail
		loudest = max(map(abs, samples))
		if loudest > 0.95:
			samples = [s * 0.95 / loudest for s in samples]
		write(folder / f"{make.__name__}.wav", [samples], RATE)
		return
	make, loud = LASTING[which - len(SHORT)]
	channels = make()
	loudest = max(max(map(abs, channel)) for channel in channels)
	write(folder / f"{make.__name__}.wav",
		[[s * loud / loudest for s in channel] for channel in channels], SLOW)


def main():
	count = len(SHORT) + len(LASTING)
	with multiprocessing.Pool() as pool:
		# the long ones first
		pool.map(make_one, reversed(range(count)), 1)


if __name__ == "__main__":
	main()
