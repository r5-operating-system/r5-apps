#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Generate the HVIF icons of ClipUp, PecoBeat and R5 ToDo.

Each is a flat thing that lies on Haiku's floor: a clipboard, a drum machine
with its pads, and a list with check marks. R5's own drawing, MIT, with
r5os:scripts/floor_icon.py.

Set R5OS to a checkout of r5os (scripts/r5os.sh). Writes
<app>/src/<App>.icons.rdef. --check only compares, and exits 1 when one
differs. --svg <folder> also writes a picture of each, to look at.
"""
from __future__ import annotations

import importlib.util
import math
import os
import pathlib
import sys

APPS = pathlib.Path(__file__).resolve().parent.parent
R5OS = pathlib.Path(os.environ["R5OS"])

_spec = importlib.util.spec_from_file_location("floor_icon",
	R5OS / "scripts" / "floor_icon.py")
floor = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(floor)

FRONT = (32.5, 58.0)		# the front corner
SIDE = 33.0
HEIGHT = 6.0
EDGE = 2.3					# from the side to what lies on it

NIGHT = (0x2C, 0x3A, 0x54)
WOOD = (0xC6, 0x8A, 0x4A)
PAPER = (0xFF, 0xFB, 0xEE)
INK = (0x9A, 0xA4, 0xB4)
STEEL = (0xB8, 0xC2, 0xD0)
BLUE = (0x00, 0x84, 0xFF)
GREEN = (0x2E, 0xA0, 0x50)
YELLOW = (0xFF, 0xC2, 0x1A)
OFF = (0x5A, 0x69, 0x84)


def shade(rgb, f):
	return tuple(max(0, min(255, int(c * f))) for c in rgb)


def lighter(rgb, t):
	return tuple(int(c + (255 - c) * t) for c in rgb)


class Slab:
	"""A flat box with its shadow. Places on it are x (to the right) and y
	(away from the viewer), 0 to 1."""

	def __init__(self, color, height=HEIGHT):
		self.floor = floor.Floor(FRONT)
		self.height = height
		fl, s, h = self.floor, SIDE, height
		self.parts = [(fl.cast([(u, v, h) for u in (0, s) for v in (0, s)]),
				floor.SHADOW),
			(fl.box_outline(0, s, 0, s, 0, h), floor.BLACK)]
		left, right, top = fl.box(0, s, 0, s, 0, h)
		self.parts.append((left, floor.solid(shade(color, 0.85))))
		self.parts.append((right, floor.solid(shade(color, 0.6))))
		self.parts.append((top, floor.linear(top, lighter(color, 0.22), color)))

	def at(self, x, y, h=0.0):
		room = SIDE - 2 * EDGE
		return self.floor.p(EDGE + y * room, EDGE + x * room, self.height + h)

	def square(self, x0, y0, x1, y1, color, light=0.3):
		points = [self.at(x0, y0), self.at(x1, y0), self.at(x1, y1),
			self.at(x0, y1)]
		self.parts.append((points,
			floor.linear(points, lighter(color, light), color)))

	def line(self, points, width, color):
		"""A line that lies on the slab."""
		for (x0, y0), (x1, y1) in zip(points, points[1:]):
			length = math.hypot(x1 - x0, y1 - y0)
			dx = (x1 - x0) / length * width / 2
			dy = (y1 - y0) / length * width / 2
			self.parts.append(([self.at(x0 - dy - dx, y0 + dx - dy),
				self.at(x1 - dy + dx, y1 + dx + dy),
				self.at(x1 + dy + dx, y1 - dx + dy),
				self.at(x0 + dy - dx, y0 - dx - dy)], floor.solid(color)))


def clipup():
	board = Slab(WOOD, 4.0)
	board.square(0.06, 0.02, 0.94, 0.86, PAPER, 0.6)
	for y, right in ((0.66, 0.8), (0.48, 0.7), (0.3, 0.8), (0.12, 0.5)):
		board.line(((0.2, y), (right, y)), 0.07, INK)
	board.square(0.26, 0.8, 0.74, 1.0, shade(STEEL, 0.7), 0.1)
	board.square(0.3, 0.85, 0.7, 1.02, STEEL, 0.6)
	return board.parts


def pecobeat():
	machine = Slab(NIGHT)
	rows = ("Y..Y", ".Y..", "Y.Y.", "BBYB")
	colors = {"Y": YELLOW, "B": BLUE, ".": OFF}
	gap = 0.05
	for row, line in enumerate(rows):
		for column, name in enumerate(line):
			x, y = column / 4, 1 - (row + 1) / 4
			machine.square(x + gap / 2, y + gap / 2, x + 0.25 - gap / 2,
				y + 0.25 - gap / 2, colors[name], 0.35)
	return machine.parts


def todo():
	pad = Slab(PAPER, 5.0)
	pad.square(-0.07, 0.9, 1.07, 1.07, BLUE, 0.25)
	for y, right, done in ((0.7, 0.92, True), (0.42, 0.8, True), (0.14, 0.92, False)):
		pad.square(0.02, y - 0.1, 0.22, y + 0.1, GREEN if done else INK, 0.2)
		if done:
			pad.line(((0.05, y + 0.015), (0.095, y - 0.055), (0.19, y + 0.065)),
				0.035, (255, 255, 255))
		else:
			pad.square(0.055, y - 0.065, 0.185, y + 0.065, (255, 255, 255), 0)
		pad.line(((0.36, y), (right, y)), 0.07, INK)
	return pad.parts


ICONS = {
	"clipup/src/ClipUp": clipup,
	"pecobeat/src/PecoBeat": pecobeat,
	"todo/src/ToDo": todo,
}

HEAD = """/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Written by scripts/generate-app-icons.py. Do not edit it by hand.
 */

resource vector_icon {
%s
};
"""


def svg(parts):
	text = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="256">']
	for part in parts:
		points, fill = part[0], part[1]
		if fill[0] == "solid":
			r, g, b, a = fill[1]
		else:
			r, g, b, a = [(p + q) // 2
				for p, q in zip(fill[3][:3], fill[4][:3])] + [255]
		where = " ".join(f"{x:.2f},{y:.2f}" for x, y in points)
		text.append(f'<polygon points="{where}" fill="rgb({r},{g},{b})" '
			f'fill-opacity="{a / 255:.2f}"/>')
	return "\n".join(text + ["</svg>\n"])


def main() -> int:
	wrong = 0
	for name, draw in ICONS.items():
		parts = draw()
		text = HEAD % floor.quoted(floor.icon(parts))
		path = APPS / (name + ".icons.rdef")
		if "--svg" in sys.argv:
			folder = pathlib.Path(sys.argv[sys.argv.index("--svg") + 1])
			(folder / (path.name.split(".")[0] + ".svg")).write_text(svg(parts))
		if "--check" in sys.argv:
			if not path.exists() or path.read_text(encoding="utf-8") != text:
				print(f"{path.name}: differs", file=sys.stderr)
				wrong = 1
		else:
			path.parent.mkdir(parents=True, exist_ok=True)
			path.write_text(text, encoding="utf-8", newline="\n")
	return wrong


if __name__ == "__main__":
	sys.exit(main())
