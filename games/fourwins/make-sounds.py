#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Make the sounds of 4 Wins: make-sounds.py <folder>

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
silence, bell, thump = battle.silence, battle.bell, battle.thump


def drop():
	out = silence(0.4)
	thump(out, 0, 520, 210, 0.12, 0.5, 1.2, 51)
	# it bounces once
	thump(out, 0.16, 480, 220, 0.08, 0.16, 1.0, 52)
	return out


def lost():
	out = silence(1.1)
	for i, note in enumerate((3, 0, -4)):
		bell(out, i * 0.16, note, 0.7, 0.24)
	return out


if __name__ == "__main__":
	battle.write_all(sys.argv[1], (drop, lost, battle.win))
