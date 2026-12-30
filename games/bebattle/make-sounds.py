#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of BeBattle: make-sounds.py <folder>

They are calculated here, from sine waves and noise. No recording is used.
"""
import importlib.util
import math
import pathlib
import random
import sys

# The bell, the knock and the file of TowerUp's sounds
_spec = importlib.util.spec_from_file_location("sounds",
	pathlib.Path(__file__).resolve().parent.parent / "towerup" / "make-sounds.py")
sounds = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(sounds)
silence, bell, thump = sounds.silence, sounds.bell, sounds.thump


def slide(out, start, low, high, length, loud):
	"""A tone that goes from `low` to `high` hertz, soft at both ends."""
	first = int(start * sounds.RATE)
	count = min(int(length * sounds.RATE), len(out) - first)
	phase = 0.0
	for i in range(count):
		t = i / count
		phase += 2 * math.pi * low * (high / low) ** t / sounds.RATE
		out[first + i] += loud * math.sin(math.pi * t) * math.sin(phase)


def step():
	out = silence(0.36)
	for i in range(2):
		thump(out, i * 0.14, 190, 90, 0.12, 0.35, 1.0, 11 + i)
	return out


def shot():
	out = silence(0.4)
	thump(out, 0, 900, 140, 0.24, 0.45, 2.4, 21)
	return out


def magic():
	out = silence(0.8)
	slide(out, 0, 420, 1500, 0.42, 0.22)
	for i, note in enumerate((12, 17, 21)):
		bell(out, 0.16 + i * 0.07, note, 0.4, 0.15)
	return out


def hit():
	out = silence(0.34)
	thump(out, 0, 240, 62, 0.3, 0.8, 2.6, 31)
	return out


def heal():
	out = silence(0.9)
	for i, note in enumerate((3, 7, 10)):
		bell(out, i * 0.09, note, 0.6, 0.26)
	return out


def fall():
	out = silence(0.8)
	slide(out, 0, 460, 90, 0.5, 0.35)
	thump(out, 0.42, 130, 48, 0.36, 0.7, 1.6, 41)
	return out


def win():
	out = silence(2.0)
	for i, note in enumerate((-2, 3, 7, 10)):
		bell(out, i * 0.14, note, 0.8, 0.28)
	for note in (3, 7, 10, 15):
		bell(out, 0.62, note, 1.3, 0.16)
	return out


def write_all(folder, makers):
	"""Writes a file for each, with the name of what makes it."""
	for make in makers:
		samples = make()
		# no click at the end, and never too loud
		tail = int(0.01 * sounds.RATE)
		for i in range(tail):
			samples[-1 - i] *= i / tail
		loudest = max(0.95, max(map(abs, samples)))
		sounds.write(pathlib.Path(folder) / f"{make.__name__}.wav",
			[[s * 0.95 / loudest for s in samples]], sounds.RATE)


if __name__ == "__main__":
	write_all(sys.argv[1], (step, shot, magic, hit, heal, fall, win))
