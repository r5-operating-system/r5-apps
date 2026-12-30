#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of Abombniball: make-sounds.py <folder>

They are calculated here, from sine waves and noise. No recording is used.
"""
import importlib.util
import pathlib
import sys

# The slide and the end of BeBattle's sounds, and what those use
_spec = importlib.util.spec_from_file_location("battle",
	pathlib.Path(__file__).resolve().parent.parent / "bebattle" / "make-sounds.py")
battle = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(battle)
silence, bell, thump, slide = (battle.silence, battle.bell, battle.thump,
	battle.slide)


def roll():
	out = silence(0.16)
	thump(out, 0, 150, 110, 0.13, 0.28, 0.7, 12)
	return out


def jump():
	out = silence(0.3)
	slide(out, 0, 260, 620, 0.24, 0.34)
	return out


def defuse():
	out = silence(0.7)
	thump(out, 0, 900, 500, 0.05, 0.3, 1.2, 22)
	for i, note in enumerate((7, 12)):
		bell(out, 0.04 + i * 0.09, note, 0.5, 0.3)
	return out


def tick():
	out = silence(0.09)
	thump(out, 0, 1500, 1100, 0.05, 0.34, 0.6, 32)
	return out


def boom():
	out = silence(1.1)
	thump(out, 0, 170, 34, 0.9, 0.9, 3.0, 42)
	thump(out, 0.05, 420, 70, 0.5, 0.5, 3.4, 43)
	return out


def fall():
	out = silence(0.8)
	slide(out, 0, 760, 110, 0.7, 0.36)
	return out


if __name__ == "__main__":
	battle.write_all(sys.argv[1], (roll, jump, defuse, tick, boom, fall,
		battle.win))
