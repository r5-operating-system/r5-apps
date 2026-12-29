# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""The five fighters of BeBattle's "Look of 1999", 32 by 32 pixels.

R5's own drawing: a robot, a bull with boxing gloves, a round wizard, a genie
and a gremlin. Nothing is taken from the pictures of the first BeBattle. Every
figure looks to the right. An outline of one dark pixel goes around it.
"""
from __future__ import annotations

import math

SIZE = 32
FRAMES = ("idle", "walk1", "walk2", "ready", "strike", "hit", "down")

# One letter for each color; T, D and L are the color of the side.
COLORS = {
	"k": (24, 24, 40), "w": (255, 255, 255), "g": (190, 196, 208),
	"G": (128, 134, 150), "s": (250, 206, 160), "b": (138, 84, 44),
	"B": (98, 56, 28), "y": (255, 210, 40), "o": (255, 140, 30),
	"c": (120, 230, 240), "e": (120, 196, 80), "E": (72, 140, 48),
	"p": (240, 130, 150),
}
SIDES = {
	"red": {"T": (222, 40, 44), "D": (150, 16, 28), "L": (255, 120, 112)},
	"blue": {"T": (40, 92, 232), "D": (18, 48, 158), "L": (120, 170, 255)},
}


class Picture:
	def __init__(self):
		self.rows = [["."] * SIZE for _ in range(SIZE)]

	def dot(self, x, y, color):
		x, y = math.floor(x), math.floor(y)
		if 0 <= x < SIZE and 0 <= y < SIZE:
			self.rows[y][x] = color

	def box(self, x0, y0, x1, y1, color):
		for y in range(y0, y1 + 1):
			for x in range(x0, x1 + 1):
				self.dot(x, y, color)

	def oval(self, cx, cy, rx, ry, color):
		for y in range(SIZE):
			for x in range(SIZE):
				if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 <= 1:
					self.rows[y][x] = color

	def line(self, x0, y0, x1, y1, width, color):
		length = max(1e-6, math.hypot(x1 - x0, y1 - y0))
		for y in range(SIZE):
			for x in range(SIZE):
				px, py = x + .5 - x0, y + .5 - y0
				t = (px * (x1 - x0) + py * (y1 - y0)) / length ** 2
				t = max(0, min(1, t))
				if math.hypot(px - t * (x1 - x0), py - t * (y1 - y0)) <= width / 2:
					self.rows[y][x] = color

	def shape(self, points, color):
		for y in range(SIZE):
			for x in range(SIZE):
				inside = False
				for i, (ax, ay) in enumerate(points):
					bx, by = points[i - 1]
					if (ay > y + .5) != (by > y + .5) and x + .5 < (bx - ax) \
							* (y + .5 - ay) / (by - ay) + ax:
						inside = not inside
				if inside:
					self.rows[y][x] = color

	def outline(self):
		old = [row[:] for row in self.rows]
		for y in range(SIZE):
			for x in range(SIZE):
				if old[y][x] != ".":
					continue
				for dx, dy in ((0, 1), (1, 0), (0, -1), (-1, 0)):
					if 0 <= x + dx < SIZE and 0 <= y + dy < SIZE \
							and old[y + dy][x + dx] not in ".k":
						self.rows[y][x] = "k"


def robot(p, f):
	"""Its head and its arms come off."""
	lean = {"strike": 2, "ready": -1, "hit": -2}.get(f, 0)
	step = {"walk1": 2, "walk2": -2}.get(f, 0)
	if f == "down":
		p.box(3, 24, 14, 29, "T"); p.box(6, 26, 11, 27, "g")
		p.box(20, 21, 28, 28, "g"); p.box(22, 23, 27, 25, "k")
		p.line(16, 29, 19, 28, 2, "G"); p.line(24, 20, 26, 17, 1.2, "G")
		return
	p.line(13, 23, 12 - step, 28, 3, "G"); p.line(18, 23, 19 + step, 28, 3, "G")
	p.box(10 - step, 28, 13 - step, 29, "D"); p.box(18 + step, 28, 22 + step, 29, "D")
	p.line(9 + lean, 16, 6 + lean, 22, 3, "G"); p.oval(6 + lean, 23, 2, 2, "g")
	p.box(9 + lean, 14, 21 + lean, 23, "T"); p.box(9 + lean, 22, 21 + lean, 23, "D")
	p.box(9 + lean, 14, 10 + lean, 21, "D"); p.box(13 + lean, 16, 19 + lean, 19, "g")
	p.box(14 + lean, 17, 15 + lean, 17, "y"); p.box(17 + lean, 17, 18 + lean, 17, "o")
	hx = lean * 2 if f == "hit" else lean
	p.box(8 + hx, 5, 22 + hx, 12, "g"); p.box(8 + hx, 5, 9 + hx, 12, "G")
	p.box(8 + hx, 5, 22 + hx, 5, "T")
	p.box(12 + hx, 7, 22 + hx, 10, "k")
	eye = "o" if f == "hit" else "c"
	p.box(14 + hx, 8, 15 + hx, 9, eye); p.box(19 + hx, 8, 20 + hx, 9, eye)
	p.box(15 + hx, 2, 15 + hx, 4, "G"); p.box(14 + hx, 1, 16 + hx, 2, "T")
	if f == "strike":
		p.line(22, 16, 28, 14, 3, "G"); p.oval(29, 14, 2.4, 2.4, "g")
	elif f == "ready":
		p.line(20, 16, 24, 11, 3, "G"); p.oval(25, 10, 2.4, 2.4, "g")
	else:
		p.line(22 + lean, 16, 24 + lean, 21, 3, "G"); p.oval(24 + lean, 23, 2, 2, "g")


def bull(p, f):
	"""The boxer."""
	lean = {"strike": 2, "ready": -1, "hit": -2}.get(f, 0)
	step = {"walk1": 2, "walk2": -2}.get(f, 0)
	if f == "down":
		p.oval(13, 25, 10, 4.5, "b"); p.box(11, 22, 16, 28, "w")
		p.oval(24, 25, 5, 4, "b"); p.oval(27, 26, 2.5, 2, "p")
		p.line(22, 21, 20, 18, 2, "w"); p.line(26, 21, 28, 18, 2, "w")
		p.oval(6, 28, 3, 2.4, "T"); p.box(24, 24, 25, 24, "k")
		return
	p.line(12, 24, 11 - step, 28, 4, "B"); p.line(19, 24, 20 + step, 28, 4, "B")
	p.oval(15 + lean, 18, 8.5, 7, "b")
	p.box(9 + lean, 22, 21 + lean, 25, "w"); p.box(9 + lean, 22, 21 + lean, 22, "D")
	p.oval(17 + lean, 9, 6, 5, "b")
	p.line(12 + lean, 6, 9 + lean, 2, 2.2, "w"); p.line(21 + lean, 6, 24 + lean, 2, 2.2, "w")
	p.oval(20 + lean, 11, 4, 2.8, "p")
	p.dot(20 + lean, 11, "k"); p.dot(22 + lean, 11, "k")
	for x in (16, 20):
		p.dot(x + lean, 7, "w" if f != "hit" else "k"); p.dot(x + lean, 8, "k")
	near = {"strike": (27, 14), "ready": (13, 17), "hit": (22, 22)}.get(f, (25, 17))
	far = {"strike": (9, 18), "ready": (25, 15), "hit": (5, 20)}.get(f, (7, 18))
	for x, y in (far, near):
		p.oval(x, y, 4, 3.8, "T"); p.oval(x - .6, y - 1.4, 1.6, 1, "L")
		p.box(x - 3, y + 2, x + 1, y + 3, "D")


def wizard(p, f):
	"""Small and round, with a hat that is too large."""
	lean = {"strike": 1, "hit": -2}.get(f, 0)
	step = {"walk1": 1, "walk2": -1}.get(f, 0)
	if f == "down":
		p.shape([(5, 29), (27, 29), (23, 25), (9, 25)], "D")
		p.shape([(8, 26), (24, 26), (18, 19), (9, 15)], "T")
		p.box(7, 25, 25, 26, "L"); p.dot(15, 22, "y"); p.dot(18, 24, "y")
		return
	p.oval(12 - step, 29, 3, 1.6, "B"); p.oval(20 + step, 29, 3, 1.6, "B")
	p.oval(15 + lean, 22, 8.5, 7, "T"); p.oval(12 + lean, 24, 4, 4, "D")
	p.oval(17 + lean, 15, 5.5, 4, "s")
	p.shape([(11 + lean, 17), (23 + lean, 17), (21 + lean, 23), (16 + lean, 27)], "w")
	p.oval(20 + lean, 16.5, 1.6, 1.5, "p")
	p.box(17 + lean, 13, 17 + lean, 14, "k"); p.box(21 + lean, 13, 21 + lean, 14, "k")
	p.shape([(7 + lean, 12), (25 + lean, 12), (17 + lean, 4), (7 + lean, 1)], "T")
	p.shape([(7 + lean, 1), (12 + lean, 3), (10 + lean, 12), (8 + lean, 12)], "D")
	p.box(4 + lean, 11, 27 + lean, 12, "L")
	p.dot(14 + lean, 8, "y"); p.dot(18 + lean, 9, "y"); p.dot(13 + lean, 5, "y")
	if f == "ready":
		p.line(21, 20, 25, 7, 2.6, "T"); p.oval(26, 5, 3, 3, "c"); p.dot(25, 4, "w")
	elif f == "strike":
		p.line(21, 20, 26, 19, 2.6, "T"); p.oval(28, 18, 3, 3, "y"); p.dot(27, 17, "w")
	elif f != "hit":
		p.line(21, 20, 25, 22, 2.6, "T"); p.oval(26, 21, 2.4, 2.4, "c"); p.dot(25, 20, "w")


def genie(p, f):
	"""Floats on its tail and looks with one eye."""
	up = {"walk1": -1, "walk2": 1, "ready": -2}.get(f, 0)
	lean = {"walk1": 1, "walk2": 1, "strike": 2, "hit": -3}.get(f, 0)
	if f == "down":
		p.oval(16, 27, 7, 3, "y"); p.line(22, 26, 28, 23, 2.4, "y")
		p.box(13, 22, 18, 23, "o"); p.line(9, 27, 6, 24, 1.6, "o")
		p.oval(15, 17, 2.4, 2, "L"); p.oval(18, 12, 1.8, 1.8, "L"); p.oval(15, 8, 1.2, 1.2, "L")
		return
	p.line(15 + lean, 20 + up, 11, 25 + up, 6, "T"); p.line(11, 25 + up, 16, 28, 3.6, "D")
	p.line(16, 28, 20, 28, 1.8, "D")
	p.oval(15 + lean, 18 + up, 6, 5.5, "T")
	p.box(10 + lean, 21 + up, 20 + lean, 22 + up, "y")
	p.oval(16 + lean, 9 + up, 6.5, 6, "T"); p.oval(12 + lean, 7 + up, 2, 2.4, "L")
	p.line(12 + lean, 4 + up, 8 + lean, 2 + up, 2.2, "k")
	p.oval(18 + lean, 9 + up, 3.6, 3.2, "w")
	if f == "hit":
		p.box(15 + lean, 9 + up, 21 + lean, 9 + up, "k")
	else:
		p.box(19 + lean, 8 + up, 20 + lean, 10 + up, "k")
	p.oval(10 + lean, 12 + up, 1.2, 1.4, "y")
	if f in ("ready", "strike"):
		y = 6 if f == "ready" else 16
		x = 25 if f == "ready" else 28
		p.line(20 + lean, 16 + up, x, y, 3, "T"); p.line(10 + lean, 16 + up, 5 + lean, y, 3, "T")
		p.oval(x, y, 1.8, 1.8, "L"); p.oval(5 + lean, y, 1.8, 1.8, "L")
	else:
		p.line(10 + lean, 16 + up, 19 + lean, 18 + up, 2.8, "L")
		p.line(21 + lean, 16 + up, 12 + lean, 18 + up, 2.8, "L")


def gremlin(p, f):
	"""The little one, with a club that is larger than itself."""
	lean = {"strike": 2, "hit": -2}.get(f, 0)
	step = {"walk1": 2, "walk2": -2}.get(f, 0)
	if f == "down":
		p.oval(12, 26, 6, 3, "T"); p.oval(20, 25, 4.5, 3.6, "e"); p.box(17, 21, 23, 22, "T")
		p.line(17, 22, 14, 19, 2.6, "e"); p.line(23, 22, 27, 19, 2.6, "e")
		p.line(3, 29, 9, 29, 2, "b"); p.box(19, 25, 19, 25, "k"); p.box(22, 25, 22, 25, "k")
		return
	back = {"ready": (6, 5), "strike": (30, 24)}.get(f, (5, 8))
	hand = {"ready": (12, 19), "strike": (20, 21)}.get(f, (10, 22))
	p.line(hand[0], hand[1], back[0], back[1], 2.4, "b")
	mx, my = (hand[0] + 3 * back[0]) / 4, (hand[1] + 3 * back[1]) / 4
	p.line(mx, my, back[0], back[1], 5, "b"); p.dot(back[0], back[1] + 1, "g")
	p.dot(mx, my, "g")
	p.line(13, 26, 12 - step, 29, 2.6, "E"); p.line(18, 26, 19 + step, 29, 2.6, "E")
	p.oval(15.5 + lean, 24, 4.5, 4, "T"); p.box(12 + lean, 25, 18 + lean, 25, "y")
	p.shape([(12 + lean, 18), (4 + lean, 12), (12 + lean, 14)], "e")
	p.shape([(20 + lean, 18), (28 + lean, 12), (20 + lean, 14)], "e")
	p.oval(16 + lean, 17, 5.5, 4.6, "e"); p.oval(13 + lean, 18, 2, 3, "E")
	p.shape([(11 + lean, 14), (21 + lean, 14), (17 + lean, 9), (12 + lean, 11)], "T")
	p.box(11 + lean, 13, 22 + lean, 13, "D")
	eye = "k" if f == "hit" else "y"
	p.box(15 + lean, 15, 16 + lean, 16, eye); p.box(19 + lean, 15, 20 + lean, 16, eye)
	p.dot(16 + lean, 16, "k"); p.dot(20 + lean, 16, "k")
	p.box(16 + lean, 19, 20 + lean, 19, "k"); p.dot(17 + lean, 19, "w"); p.dot(19 + lean, 19, "w")
	p.oval(hand[0], hand[1], 1.8, 1.8, "e")


FIGURES = (("Robot", robot), ("Bull", bull), ("Wizard", wizard),
	("Genie", genie), ("Gremlin", gremlin))


def figure(draw, frame):
	picture = Picture()
	draw(picture, frame)
	picture.outline()
	return ["".join(row) for row in picture.rows]
