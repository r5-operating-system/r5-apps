#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of TowerUp: make-sounds.py <folder>

They are calculated here, from sine waves and noise. No recording is used.
"""
import math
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


def main():
	folder = pathlib.Path(sys.argv[1])
	for make in (build, remove, no, money, star, alarm, news, pick):
		samples = make()
		# no click at the end
		tail = min(len(samples), int(0.01 * RATE))
		for i in range(tail):
			samples[-1 - i] *= i / tail
		loudest = max(map(abs, samples))
		if loudest > 0.95:
			samples = [s * 0.95 / loudest for s in samples]
		with wave.open(str(folder / f"{make.__name__}.wav"), "wb") as file:
			file.setnchannels(1)
			file.setsampwidth(2)
			file.setframerate(RATE)
			file.writeframes(struct.pack(f"<{len(samples)}h",
				*(int(s * 32767) for s in samples)))


if __name__ == "__main__":
	main()
