# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# What is there while a room is being built: the bare room, the frame of its
# walls, the scaffold in front of it, the crane on the roof and what it lifts,
# and the cradle of the window cleaners.

import math
import random

from parts import *  # noqa: F401,F403

room = None


def wood():
    return textured('new wood', 'b08850', 'd0a870', 0.7, 3, (1, 12, 12), 0.2)


# Bare concrete, with rods that stick out and what the builders brought
def site(w, k):
    grit = textured('grit', '8c8880', 'a4a096', 0.95, 5, bump=0.6)
    room.shell(w, grit, CONCRETE, walls=False)
    if k == 0:
        for i in range(w * 3):
            x = i / 3 + 0.1
            bar((x, DEEP - 0.1, 0), (x, DEEP - 0.1, 0.5 + i * 7 % 5 * 0.05),
                0.012, RUST)
        for i in range(5):
            box(1.0, 2.6 + i % 2 * 0.05, i * 0.09, 2.2, 0.7, 0.08, wood())
        for i in range(3):
            o = ball(5.4 + i * 0.42, 3.0, 0.17, 0.3, textured(
                'cement bag', 'b8ac94', 'c8bca4', 0.95, 8), 0.5)
            o.scale = (0.8, 0.6, 0.55)
    else:
        # The frame of the new walls, partly closed
        for i in range(w * 2):
            box(i / 2, DEEP - 0.16, 0, 0.06, 0.12, HIGH, wood())
        for z in (0, HIGH / 2, HIGH - 0.06):
            box(0, DEEP - 0.18, z, w, 0.12, 0.06, wood())
        board = textured('board', 'c8c4b8', 'd4d0c6', 0.9, 2)
        for x in (0.0, 1.2, 5.6):
            box(x + 0.01, DEEP - 0.2, 0.02, 1.18, 0.03, 2.4, board)
        bar((3.2, DEEP - 0.2, 0.3), (3.2, DEEP - 0.2, HIGH), 0.02, YELLOW)
        bar((4.6, DEEP - 0.2, 0.3), (4.6, DEEP - 0.2, HIGH), 0.02, RED)
        for i in range(6):
            box(3.6 + 0.02 * (i % 2), 2.8, i * 0.05, 1.2, 0.9, 0.045, board)
    for x in (w * 0.25, w * 0.75):
        bar((x, 2, HIGH), (x, 2, HIGH - 0.5), 0.008, BLACK)
        ball(x, 2, HIGH - 0.55, 0.06, WARM)
        lamp(x, 2, HIGH - 0.62, 30, wide=0.4)


# One bay of four meters, the same at both ends so that they can stand in a row
def scaffold(w, k):
    pipe = material('scaffold', rgb('c4c8cc'), 0.35, Metallic=0.7)
    for x in (0.0, w):
        for y in (0.05, 0.75):
            bar((x, y, -SLAB), (x, y, HIGH), 0.035, pipe)
        for z in (0.0, 1.3):
            bar((x, 0.05, z), (x, 0.75, z), 0.028, pipe)
    for i in range(3):
        box(0, 0.12 + i * 0.2, 1.27, w, 0.18, 0.045, wood())
    for z in (1.8, 2.25):
        bar((0, 0.05, z), (w, 0.05, z), 0.026, pipe)
    box(0, 0.06, 1.31, w, 0.02, 0.12, YELLOW)
    bar((0, 0.75, -0.1), (w, 0.75, 1.25), 0.024, pipe)


def lattice(at, across, length, n, wide, color, thick=0.05):
    for a in (-wide / 2, wide / 2):
        for b in (0.0, 0.5):
            bar(at(0, a, b), at(length, a, b), thick, color)
    for i in range(n):
        p, q = i * length / n, (i + 1) * length / n
        for b in (0.0, 0.5):
            bar(at(p, -wide / 2, b), at(q, wide / 2, b), thick * 0.55, color)
            bar(at(p, wide / 2, b), at(p, -wide / 2, b), thick * 0.55, color)


def paint():
    return material('crane', rgb('f0a800'), 0.4)


def mast(w, k):
    # One field more at each end, so that the parts join
    lattice(lambda p, a, b: (w / 2 + a, 1.6 + b, p - SLAB - STEP / 3), 0,
            STEP * 5 / 3, 5, 1.1, paint(), 0.06)


# The arm to the right, with its axis at x = 1; the game makes it shorter
# while the crane turns.
def jib(w, k):
    reach = w - 1.5
    lattice(lambda p, a, b: (1 + p, 1.6 + b, 0.55 + a * (1 - 0.45 * p / reach)),
            0, reach, 22, 0.9, paint(), 0.05)
    bar((1, 1.8, 2.7), (1 + reach * 0.68, 1.8, 0.9), 0.025, STEEL)


def back(w, k):
    lattice(lambda p, a, b: (w - 1 - p, 1.6 + b, 0.45 + a), 0, w - 1.4, 7, 0.6,
            paint(), 0.05)
    bar((w - 1, 1.8, 2.7), (1.2, 1.8, 0.75), 0.025, STEEL)
    for i in range(3):
        box(0.5 + i * 0.62, 1.5, -0.32, 0.56, 0.7, 1.1, CONCRETE, 0.03)


# The cabin and the top, over the axis
def head(w, k):
    x = w / 2
    lattice(lambda p, a, b: (x + a * (1 - 0.8 * p / 2.75), 1.6 + b, p), 0, 2.75,
            3, 1.0, paint(), 0.055)
    box(x - 0.75, 1.1, -0.25, 1.5, 1.1, 0.25, DARK, 0.03)
    box(x + 0.2, 0.7, 0.0, 1.05, 0.9, 1.25, WHITE, 0.08)
    box(x + 0.32, 0.68, 0.45, 0.98, 0.05, 0.65,
        material('cab', rgb('24384a'), 0.08), 0.04)
    ball(x, 1.6, 2.82, 0.09, light('top light', 'ff4030', 10))


def load(w, k):
    x = w / 2
    bar((x, 1.6, 2.6), (x, 1.6, 3.1), 0.02, BLACK)
    ball(x, 1.6, 2.55, 0.12, YELLOW)
    for a in (-1.2, 1.2):
        bar((x, 1.6, 2.5), (x + a, 1.6, 1.0), 0.018, BLACK)
    if k == 0:                                      # beams
        for i in range(3):
            for z in (0.55, 0.8):
                box(x - 1.9, 1.3 + i * 0.2, z, 3.8, 0.14, 0.2,
                    material('beam', rgb('a8482c'), 0.5), 0.01)
    elif k == 1:                                    # bricks on a pallet
        box(x - 1.2, 1.2, 0.3, 2.4, 0.9, 0.12, wood())
        box(x - 1.1, 1.25, 0.42, 2.2, 0.8, 0.6, BRICK)
    else:                                           # a window
        for a in (-1.3, 1.25):
            box(x + a, 1.5, 0.1, 0.07, 0.1, 1.3, WHITE)
        for z in (0.1, 1.33):
            box(x - 1.3, 1.5, z, 2.62, 0.1, 0.07, WHITE)
        box(x - 1.25, 1.54, 0.15, 2.5, 0.02, 1.2, glass('pane', (
            0.6, 0.8, 0.95), 0.5))


# Hangs from the roof beside the tower
def cradle(w, k):
    for x in (0.15, w - 0.15):
        bar((x, 1.5, 0.0), (x, 1.5, HIGH + 0.1), 0.015, BLACK)
        for y in (1.2, 1.8):
            bar((x, y, 0), (x, y, 1.0), 0.03, STEEL)
    box(0.1, 1.2, -0.06, w - 0.2, 0.6, 0.06, STEEL)
    for z in (0.5, 1.0):
        bar((0.15, 1.2, z), (w - 0.15, 1.2, z), 0.025, YELLOW)
    box(0.1, 1.19, 0, w - 0.2, 0.02, 0.35, material('cradle', rgb('2c6cb8'),
                                                    0.4))
    round_(w - 0.5, 1.5, 0, 0.13, 0.28, RED)


ROOMS = [('site', site, 8, 1, 2),
         ('scaffold', scaffold, 4, 1, 1),
         ('crane-mast', mast, 2, 1, 1),
         ('crane-jib', jib, 26, 1, 1),
         ('crane-back', back, 9, 1, 1),
         ('crane-head', head, 4, 1, 1),
         ('crane-load', load, 5, 1, 3),
         ('cradle', cradle, 3, 1, 1)]
CUT = tuple(r[0] for r in ROOMS if r[0] != 'site')
