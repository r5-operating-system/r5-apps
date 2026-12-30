#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of Atomic Tanks: make-sounds.py <folder>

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


def fire():
	out = silence(0.4)
	thump(out, 0, 420, 70, 0.3, 0.6, 2.8, 61)
	return out


def blast():
	out = silence(0.6)
	thump(out, 0, 180, 45, 0.5, 0.7, 2.4, 62)
	return out


def boom():
	out = silence(1.5)
	thump(out, 0, 150, 30, 1.3, 0.9, 2.2, 63)
	# it rolls on between the hills
	thump(out, 0.32, 90, 28, 1.0, 0.4, 1.8, 64)
	return out


def ping():
	out = silence(0.6)
	slide(out, 0, 700, 1900, 0.16, 0.25)
	bell(out, 0.06, 19, 0.45, 0.25)
	return out


def pop():
	out = silence(0.25)
	thump(out, 0, 760, 260, 0.12, 0.4, 1.2, 65)
	return out


def land():
	out = silence(0.3)
	thump(out, 0, 130, 60, 0.22, 0.55, 1.4, 66)
	return out


def buy():
	out = silence(0.5)
	for i, note in enumerate((7, 12)):
		bell(out, i * 0.07, note, 0.35, 0.24)
	return out


if __name__ == "__main__":
	battle.write_all(sys.argv[1], (fire, blast, boom, ping, pop, land, buy,
		battle.win))
