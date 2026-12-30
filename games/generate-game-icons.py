#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Generate the HVIF icons of ten games for R5's store.

Snake, Rockfall, Nonogram, Flood and Untangle (games): each is a
board on Haiku's floor axes, as the tiles of Doubles, with a piece of its game
on it in the game's own colors. TowerUp is a
tower with lit windows on a piece of grass. BeBattle has
two robots' heads on its board, and Abombniball
a ball and a bomb on a floor with holes. 4 Wins has four discs in a
row, and Atomic Tanks a tank that fires on a piece of grass. Peggy and HexVexed keep their own icons.
R5's own drawing, MIT. Written with r5os:scripts/floor_icon.py;
R5OS is the path of a checkout of r5os (scripts/r5os.sh).

Writes the vector_icon of games/<game>/<Game>.rdef. --check only
compares and exits 1 when one differs.
"""
from __future__ import annotations

import importlib.util
import math
import os
import pathlib
import sys

GAMES = pathlib.Path(__file__).resolve().parent
if "R5OS" not in os.environ:
	raise SystemExit("ERROR: set R5OS to a checkout of r5os (scripts/r5os.sh)")
SCRIPTS = pathlib.Path(os.environ["R5OS"]) / "scripts"

_spec = importlib.util.spec_from_file_location("floor_icon", SCRIPTS / "floor_icon.py")
floor = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(floor)

FRONT = (32.5, 58.0)		# the board's front corner
SIDE = 33.0
HEIGHT = 6.0
EDGE = 2.3					# from the board's side to what lies on it

NIGHT = (0x2C, 0x3A, 0x54)
RED = (0xE5, 0x48, 0x4D)
YELLOW = (0xFF, 0xC2, 0x1A)
GREEN = (0x46, 0xA7, 0x58)
BLUE = (0x00, 0x84, 0xFF)
PURPLE = (0xA4, 0x5F, 0xE0)
ORANGE = (0xFF, 0x8A, 0x3D)
GOLD = (0xFF, 0xB8, 0x00)
SEAFOAM = (0x65, 0xB8, 0x91)
SKY = (0x38, 0x98, 0xFF)
FREE = (0x7D, 0xD3, 0xA8)
WHITE = (0xFF, 0xFF, 0xFF)


def shade(rgb, f):
	return tuple(max(0, min(255, int(c * f))) for c in rgb)


def lighter(rgb, t):
	return tuple(int(c + (255 - c) * t) for c in rgb)


class Board:
	"""A board with its shadow. Places on it are x (to the right) and y (away
	from the viewer), 0 to 1."""

	def __init__(self, side=SIDE, height=HEIGHT, color=NIGHT):
		self.floor = floor.Floor(FRONT)
		fl, s, h = self.floor, side, height
		self.parts = [(fl.cast([(u, v, h) for u in (0, s) for v in (0, s)]), floor.SHADOW),
			(fl.box_outline(0, s, 0, s, 0, h), floor.BLACK)]
		left, right, top = fl.box(0, s, 0, s, 0, h)
		self.parts.append((left, floor.solid(shade(color, 0.85))))
		self.parts.append((right, floor.solid(shade(color, 0.6))))
		self.parts.append((top, floor.linear(top, lighter(color, 0.22), color)))

	def at(self, x, y, h=0.0):
		room = SIDE - 2 * EDGE
		return self.floor.p(EDGE + y * room, EDGE + x * room, HEIGHT + h)

	def add(self, points, color, light=0.3):
		self.parts.append((points, floor.linear(points, lighter(color, light), color)))

	def square(self, x0, y0, x1, y1, color):
		self.add([self.at(x0, y0), self.at(x1, y0), self.at(x1, y1), self.at(x0, y1)], color)

	def disc(self, x, y, r, color, count=14):
		self.add([self.at(x + r * math.cos(2 * math.pi * i / count),
			y + r * math.sin(2 * math.pi * i / count)) for i in range(count)], color, 0.45)

	def line(self, points, width, color):
		"""A line with square ends that lies on the board."""
		for (x0, y0), (x1, y1) in zip(points, points[1:]):
			length = math.hypot(x1 - x0, y1 - y0)
			dx, dy = (x1 - x0) / length * width / 2, (y1 - y0) / length * width / 2
			polygon = [self.at(x0 - dy, y0 + dx), self.at(x1 - dy, y1 + dx),
				self.at(x1 + dy, y1 - dx), self.at(x0 + dy, y0 - dx)]
			self.parts.append((polygon, floor.solid(color)))


def squares(board, rows, colors):
	count = len(rows)
	gap = 0.045
	for row, line in enumerate(rows):
		for column, name in enumerate(line):
			y = 1 - (row + 1) / count
			x = column / count
			board.square(x + gap / 2, y + gap / 2, x + 1 / count - gap / 2,
				y + 1 / count - gap / 2, colors[name])


def flood(board):
	colors = {"R": RED, "Y": YELLOW, "G": GREEN, "P": PURPLE, "O": ORANGE, "B": BLUE}
	squares(board, ("BBYG", "BBPO", "BBBR", "YGBP"), colors)
	# the blue squares are one area
	for x0, y0, x1, y1 in ((0, 0.25, 0.5, 1), (0.02, 0.25, 0.75, 0.5), (0.5, 0, 0.75, 0.5)):
		g = 0.0225
		board.square(x0 + g, y0 + g, x1 - g, y1 - g, BLUE)


def nonogram(board):
	squares(board, (".#.#.", "#####", "#####", ".###.", "..#.."),
		{"#": SKY, ".": (0x5A, 0x69, 0x84)})


def untangle(board):
	points = ((0.1, 0.15), (0.88, 0.1), (0.9, 0.86), (0.2, 0.9), (0.52, 0.5))
	for a, b in ((0, 1), (1, 2), (2, 3), (3, 0), (4, 0), (4, 2), (4, 3)):
		board.line((points[a], points[b]), 0.07, FREE)
	for i, (x, y) in enumerate(points):
		board.disc(x, y, 0.15 if i == 4 else 0.12, GOLD if i == 4 else SKY)


def snake(board):
	way = [(0.12, 0.12), (0.12, 0.5), (0.5, 0.5), (0.5, 0.86), (0.86, 0.86), (0.86, 0.62)]
	width = 0.2
	for i, (a, b) in enumerate(zip(way, way[1:])):
		color = (SEAFOAM, (0x4C, 0xA8, 0xC8), SKY, (0x1C, 0x8E, 0xFF), BLUE)[i]
		board.disc(*a, width / 2, color)
		board.line((a, b), width, color)
	board.disc(*way[-1], width / 2 + 0.03, BLUE)
	for x in (0.81, 0.91):
		board.disc(x, 0.6, 0.038, WHITE, 8)
	board.disc(0.78, 0.2, 0.13, GOLD)


def rockfall(board):
	def ring(cx, cy, r, wide, color, shape):
		count = len(shape)
		points = [(cx + r * q * math.cos(2 * math.pi * i / count),
			cy + r * q * math.sin(2 * math.pi * i / count)) for i, q in enumerate(shape)]
		inner = [(cx + (x - cx) * (1 - wide / r), cy + (y - cy) * (1 - wide / r)) for x, y in points]
		board.add([board.at(*p) for p in points], color, 0.4)
		board.parts.append(([board.at(*p) for p in inner], floor.solid((0x25, 0x4A, 0x78))))

	light = (0x8F, 0xC8, 0xFF)
	ring(0.72, 0.72, 0.27, 0.055, light, (1, 0.86, 1.04, 0.92, 1.05, 0.84, 1, 0.95))
	ring(0.17, 0.8, 0.15, 0.045, light, (1, 0.85, 1.05, 0.9, 1.02, 0.88))
	for x in (0.74, 0.92):
		board.disc(x, 0.22, 0.045, WHITE, 8)
	nose, left, notch, right = (0.58, 0.22), (0.02, 0.44), (0.17, 0.22), (0.02, 0.0)
	board.add([board.at(*p) for p in (nose, left, notch, right)], YELLOW, 0.35)
	board.parts.append(([board.at(*p) for p in (nose, notch, right)],
		floor.solid((0xE0, 0xA0, 0x00))))


def towerup(board):
	fl = board.floor
	stone, glass, lit = (0xE9, 0xDF, 0xC8), (0x4F, 0x86, 0xC0), (0xFF, 0xD2, 0x5A)

	def block(u0, u1, v0, v1, h0, h1, rows, columns, lights):
		board.parts.append((fl.box_outline(u0, u1, v0, v1, h0, h1), floor.BLACK))
		left, right, top = fl.box(u0, u1, v0, v1, h0, h1)
		board.parts.append((left, floor.solid(stone)))
		board.parts.append((right, floor.solid(shade(stone, 0.72))))
		board.parts.append((top, floor.solid(lighter(stone, 0.45))))
		high = (h1 - h0) / rows
		for row in range(rows):
			low, up = h0 + (row + 0.24) * high, h0 + (row + 0.8) * high
			for face in range(2):
				a0, a1 = (u0, u1) if face == 0 else (v0, v1)
				wide = (a1 - a0) / columns
				for column in range(columns):
					a = a0 + (column + 0.16) * wide
					b = a0 + (column + 0.84) * wide
					at = (lambda q, h: fl.p(q, v0, h)) if face == 0 else \
						(lambda q, h: fl.p(u0, q, h))
					on = (face, row, column) in lights
					color = lit if on else shade(glass, 1 if face == 0 else 0.72)
					board.parts.append(([at(a, low), at(b, low), at(b, up), at(a, up)],
						floor.solid(color)))

	block(4, 22, 4, 22, 3, 21, 3, 2, {(0, 0, 1), (0, 2, 0), (1, 1, 1), (1, 0, 0)})
	block(8, 18, 8, 18, 21, 33, 2, 1, {(0, 1, 0), (1, 0, 0)})


def bebattle(board):
	fl = board.floor
	light, dark = (0xD6, 0xDA, 0xE0), (0x9C, 0xA6, 0xB4)
	squares(board, (".#.#", "#.#.", ".#.#", "#.#."), {"#": dark, ".": light})

	def head(x, y, color):
		"""A robot's head: a box with a dark window, two eyes and a lamp"""
		room = SIDE - 2 * EDGE
		u0, v0 = EDGE + y * room, EDGE + x * room
		u1, v1, h0, h1 = u0 + 11, v0 + 11, HEIGHT, HEIGHT + 12
		board.parts.append((fl.box_outline(u0, u1, v0, v1, h0, h1), floor.BLACK))
		left, right, top = fl.box(u0, u1, v0, v1, h0, h1)
		board.parts.append((left, floor.solid(color)))
		board.parts.append((right, floor.solid(shade(color, 0.7))))
		board.parts.append((top, floor.solid(lighter(color, 0.45))))

		def on(a0, a1, b0, b1, paint):
			board.parts.append(([fl.p(u0 + a, v0, h0 + b) for a, b in
				((a0, b0), (a1, b0), (a1, b1), (a0, b1))], floor.solid(paint)))

		on(1.2, 9.8, 3, 9.4, NIGHT)
		on(2.6, 4.8, 4.4, 8, (0x78, 0xE6, 0xF0))
		on(6.2, 8.4, 4.4, 8, (0x78, 0xE6, 0xF0))
		lamp = fl.face([(u0 + a, v0 + b, h1) for a, b in ((4, 4), (7, 4), (7, 7), (4, 7))])
		board.parts.append((lamp, floor.solid(YELLOW)))

	head(0.56, 0.6, RED)
	head(0.3, 0.02, BLUE)


def abombniball(board):
	fl = board.floor
	squares(board, ("bbg.", ".rsb", "yb.g", ".gbb"), {"b": BLUE, "g": GREEN, "r": RED, "s": (0xD6, 0xDA, 0xE0), "y": YELLOW, ".": NIGHT})

	def ball(x, y, r, color, dx=0.0, dy=0.0, count=18):
		"""A round thing that stands on the floor at `x`, `y`"""
		px, py = board.at(x, y)
		board.parts.append(([(px + dx + r * math.cos(2 * math.pi * i / count),
			py - 10.5 + dy + r * math.sin(2 * math.pi * i / count)) for i in range(count)], floor.solid(color)))

	# the bomb, with its spark
	ball(0.38, 0.84, 11.5, (0x10, 0x15, 0x1F))
	ball(0.38, 0.84, 10.3, (0x2C, 0x37, 0x4E))
	ball(0.38, 0.84, 2.4, (0x8A, 0x97, 0xB0), -4, -4, 10)
	ball(0.38, 0.84, 3.6, (0xFF, 0x7A, 0x1A), 8, -9.5, 10)
	ball(0.38, 0.84, 1.9, YELLOW, 8, -9.5, 10)
	# the ball, with a spot on its band
	ball(0.66, 0.2, 11.5, (0x10, 0x15, 0x1F))
	ball(0.66, 0.2, 10.3, (0xF4, 0xF7, 0xFB))
	px, py = board.at(0.66, 0.2)
	for a, b in ((10.2, 1.5), (1.5, 10.2)):
		board.parts.append(([(px - a, py - 10.5 - b), (px + a, py - 10.5 - b),
			(px + a, py - 10.5 + b), (px - a, py - 10.5 + b)], floor.solid((0x1F, 0x3F, 0x77))))
	ball(0.66, 0.2, 3.7, YELLOW)


def fourwins(board):
	rows = ("...Y", ".BYB", "BYBY", "YBYB")
	for row, line in enumerate(rows):
		for column, name in enumerate(line):
			x, y = (column + 0.5) / 4, 1 - (row + 0.5) / 4
			four = row + column == 3
			if four:
				board.disc(x, y, 0.135, WHITE, 18)
			board.disc(x, y, 0.105, {"Y": YELLOW, "B": BLUE, ".": (0x5A, 0x69, 0x84)}[name], 18)


def atomictanks(board):
	px, py = board.at(0.42, 0.36)
	line = (0x10, 0x15, 0x1F)

	def add(points, color):
		board.parts.append(([(px + 0.9 * x, py + 0.9 * y) for x, y in points], floor.solid(color)))

	def disc(cx, cy, r, color, count=16):
		add([(cx + r * math.cos(2 * math.pi * i / count),
			cy + r * math.sin(2 * math.pi * i / count)) for i in range(count)], color)

	def bar(x0, y0, x1, y1, wide, color):
		length = math.hypot(x1 - x0, y1 - y0)
		dx, dy = (x1 - x0) / length * wide / 2, (y1 - y0) / length * wide / 2
		add([(x0 - dy, y0 + dx), (x1 - dy, y1 + dx), (x1 + dy, y1 - dx), (x0 + dy, y0 - dx)], color)

	# the shot
	disc(17, -31, 5, ORANGE, 12)
	disc(17, -31, 2.8, YELLOW, 10)
	# the barrel, the turret, the hull and the tracks
	bar(0, -13, 12.5, -26, 6, line)
	bar(0, -13, 11.6, -25, 3.4, BLUE)
	disc(-1, -11, 9, line)
	disc(-1, -11, 7.6, lighter(BLUE, 0.25))
	add([(-16, -11), (14, -11), (19, -2), (-21, -2)], line)
	add([(-15, -9.6), (13, -9.6), (16.6, -3), (-18.6, -3)], BLUE)
	add([(-20, -3.5), (18, -3.5), (21, 0), (18, 5.5), (-20, 5.5), (-23, 0)], line)
	for x in (-16, -8.5, -1, 6.5, 14):
		disc(x, 1, 2.6, (0x9C, 0xA6, 0xB4), 10)


ICONS = {"abombniball/Abombniball": abombniball, "atomictanks/AtomicTanks": atomictanks, "bebattle/BeBattle": bebattle, "flood/Flood": flood, "fourwins/FourWins": fourwins, "nonogram/Nonogram": nonogram, "untangle/Untangle": untangle,
	"snake/Snake": snake, "rockfall/Rockfall": rockfall, "towerup/TowerUp": towerup}


def parts_of(name):
	board = {"towerup/TowerUp": lambda: Board(26, 3, GREEN),
		"atomictanks/AtomicTanks": lambda: Board(color=GREEN)}.get(name, Board)()
	ICONS[name](board)
	return board.parts


def main() -> int:
	check = "--check" in sys.argv[1:]
	wrong = 0
	for name in ICONS:
		icon = floor.icon(parts_of(name))
		path = GAMES / f"{name}.rdef"
		block = ("// Written by games/generate-game-icons.py; do not edit the\n"
			"// bytes by hand.\n"
			"resource vector_icon {\n" + floor.quoted(icon) + "\n};\n")
		text = path.read_text(encoding="utf-8")
		new = floor.replace_icon(text, block, path.name)
		if check and new != text:
			print(f"{path.name}: the icon differs; run games/generate-game-icons.py")
			wrong = 1
		elif not check:
			path.write_text(new, encoding="utf-8", newline="\n")
		print(f"{path.name}: {len(icon)} bytes")
	return wrong


if __name__ == "__main__":
	raise SystemExit(main())
