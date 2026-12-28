# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# What the builders can find in the ground: an old metro station, a vault, a
# Roman bath and a cave. Look 0 is how it was found, look 1 is open for
# visitors.

import math
import random

import bpy

from parts import *  # noqa: F401,F403

room = None
SIDE = (math.radians(90), 0, 0)


def paint(name, value, rough=0.6):
    return material('find ' + name, rgb(value), rough)


# Nobody turned on a light: keep out the day, and put down what is needed to
# look around.
def in_the_dark(w, floors, at, floor=0.0):
    high = STEP * floors
    for o in (box(-3, -0.9, -2, w + 6, 0.02, high + 4, BLACK),
              box(-3, -3, high + 1, w + 6, 8, 0.02, BLACK)):
        o.visible_camera = o.visible_glossy = False
    for x in at:
        # A lamp of the builders on its three legs
        for a in (-0.3, 0.05, 0.3):
            bar((x + a, 1.2 + abs(a), floor), (x, 1.35, floor + 1.15), 0.018,
                YELLOW)
        box(x - 0.2, 1.25, floor + 1.12, 0.4, 0.12, 0.27, YELLOW, 0.02)
        box(x - 0.16, 1.36, floor + 1.15, 0.32, 0.03, 0.2, light(
            'work light', 'fff0d0', 22))
        o = lamp(x, 1.5, floor + 1.25, 330 if floors > 1 else 150, 'ffdca8',
                 0.4)
        o.rotation_euler = (math.radians(118), 0, 0)
    o = lamp(w / 2, 0.1, high * 0.7, 3 * w, '8098c8', w * 0.8, 1.0)
    o.rotation_euler = (math.radians(80), 0, 0)
    o.visible_camera = False


def rubble(x, y, n, wide, mat, big=0.24, z=0.0):
    for _ in range(n):
        a = random.gauss(0, 0.4)
        r = random.uniform(0.3, 1) * big
        o = ball(x + a * wide, y + random.uniform(-.4, .4),
                 z + max(0, 1 - abs(a) * 1.5) * big * 1.7 * random.random()
                 + r * 0.4, r, mat, 0.7)
        o.rotation_euler = [random.uniform(0, 3) for _ in range(3)]


# Half a circle of stones around (x, z)
def arch(x, z, inner, thick, y, deep, mat, n=13, gap=0.012):
    for i in range(n):
        a = math.pi * i / n + gap
        b = math.pi * (i + 1) / n - gap
        room.flat([(x + r * math.cos(t), z + r * math.sin(t)) for r, t in (
            (inner, a), (inner + thick, a), (inner + thick, b), (inner, b))],
            y, deep, mat)


def posts(x0, x1, y, z=0.0):
    n = max(1, round((x1 - x0) / 1.6))
    step = (x1 - x0) / n
    for i in range(n + 1):
        x = x0 + i * step
        round_(x, y, z, 0.13, 0.03, BRASS)
        round_(x, y, z, 0.022, 0.92, BRASS)
        ball(x, y, z + 0.94, 0.045, BRASS)
        if i < n:
            line = [(x + t / 8 * step, y, z + 0.88 - 0.2 * math.sin(
                t / 8 * math.pi)) for t in range(9)]
            for a, b in zip(line, line[1:]):
                bar(a, b, 0.022, paint('rope', '9c2c38'))


# Something to read for visitors
def board(x, z=0.0, y=1.0):
    bar((x, y + 0.1, z), (x, y + 0.1, z + 1.0), 0.025, STEEL)
    lean = (math.radians(-28), 0, 0)
    box(x - 0.34, y, z + 0.92, 0.68, 0.04, 0.46, paint('board', '20303c'),
        0.01).rotation_euler = lean
    for i in range(3):
        box(x - 0.27, y - 0.012 + i * 0.045, z + 1.24 - i * 0.09,
            0.5 - i * 0.09, 0.01, 0.03, WHITE).rotation_euler = lean


def roots(w, top, n=9):
    root = textured('root', '4a3626', '6a5038', 0.9, 9)
    for _ in range(n):
        x, y, z = random.uniform(0.5, w - 0.5), random.uniform(1.6, 3.6), top
        thick = random.uniform(0.02, 0.045)
        for _ in range(random.randint(4, 9)):
            end = (x + random.uniform(-.14, .14), y, z - 0.17)
            bar((x, y, z), end, thick, root)
            x, y, z = end
            thick *= 0.84


# #pragma mark - a metro station that everyone forgot


def old_train(x, w, dust):
    red = textured('old train%d' % dust, '6c2420' if dust else '9c2820',
                   '8a4a38' if dust else 'b03428', 0.7 if dust else 0.25, 3)
    cream = textured('old cream%d' % dust, 'b8a47c' if dust else 'f0e0b4',
                     'cdbb90' if dust else 'f6e8c4', 0.7 if dust else 0.3, 3)
    y, d = 0.35, 1.75
    box(x, y, 0.55, w, d, 0.85, red, 0.05)
    box(x, y - 0.01, 1.36, w, 0.03, 0.06, BRASS)
    box(x, y, 2.35, w, d, 0.3, cream, 0.03)
    o = round_(x + w / 2, y + d / 2, 2.62 - w / 2, d / 2, w, paint(
        'roof%d' % dust, '4c4640' if dust else '3a4048'),
        turn=(0, math.radians(90), 0))
    o.scale = (0.42, 1, 1)
    n = int(w / 1.15)
    step = w / n
    inside = paint('dark window', '14181c', 0.15) if dust else light(
        'train light', 'ffd890', 2.6)
    for i in range(n):
        a = x + i * step
        box(a - 0.05, y, 1.4, 0.13, 0.06, 0.97, cream)
        box(a + 0.08, y + 0.5, 1.42, step - 0.13, 0.03, 0.93, inside)
        if i % 4 == 1:
            box(a + 0.08, y - 0.015, 0.6, step - 0.13, 0.03, 1.74, cream,
                0.01)
            box(a + 0.2, y - 0.03, 1.4, step - 0.4, 0.02, 0.8, inside)
            round_(a + step - 0.2, y - 0.03, 1.25, 0.025, 0.16, BRASS)
        elif not dust:
            box(a + 0.2, y + 0.3, 1.42, step - 0.4, 0.1, 0.4, WOOD_UP, 0.02)
    box(x + w - 0.07, y, 1.4, 0.07, 0.06, 0.97, cream)
    words('LINE 1', x + w * 0.62, y - 0.02, 0.85, 0.34, cream)
    for a in (0.8, 1.7, w - 1.8, w - 0.9):
        round_(x + a, y + 0.12, 0.17, 0.3, 0.1, BLACK, turn=SIDE)
        round_(x + a, y, 0.17, 0.12, 0.1, RUST if dust else STEEL, turn=SIDE)
    for a in (0.15, w - 0.15):
        ball(x + a, y - 0.02, 1.0, 0.1, GLASS if dust
             else light('head', 'ffe8b0', 9))


def old_station(w, k):
    top = HIGH + STEP
    level = 1.0
    cream = tiles('cream tile%d' % k, ('b0a284', 'e8dcc0')[k],
                  ('5c5240', '9c8c6c')[k], (0.6, 0.14)[k], 0.3, 0.15, 0.012,
                  True, ('988868', 'f0e6cc')[k])
    green = tiles('dark tile%d' % k, ('30463c', '1c5444')[k], '10302a',
                  (0.6, 0.12)[k], 0.3, 0.15, 0.012, True,
                  ('3a5044', '246454')[k])
    room.shell(w, cream, DARK, 2, slab=BRICK)
    box(-1, 2.3, 0, w + 2, 2.1, level, textured(
        'platform%d' % k, ('6c6354', 'a89c88')[k], ('80766a', 'c4b8a2')[k],
        0.7, 4))
    box(-1, 2.28, level, w + 2, 0.3, 0.012, (CONCRETE, WHITE)[k])
    for i in range(int(w / 0.6) + 2):
        box(-0.3 + i * 0.6, 0.3, 0, 0.24, 1.75, 0.09, WALNUT)
    for y in (0.55, 1.7):
        box(-1, y, 0.09, w + 2, 0.06, 0.08, (RUST, STEEL)[k])
    box(-1, DEEP - 0.05, level, w + 2, 0.03, 1.1, green)
    box(-1, DEEP - 0.08, level + 1.1, w + 2, 0.06, 0.08, (WALNUT, BRASS)[k])
    # Arches over the platform, each on two pillars
    for i in range(5):
        x = w * (i + 0.5) / 5
        arch(x, level + 2.75, w / 10 - 0.35, 0.3, 2.9, 1.3, green, 17, 0.004)
        for a in (x - w / 10, x + w / 10)[0 if i == 0 else 1:]:
            round_(a, 3.0, level, 0.2, 2.8, green, sides=20)
            box(a - 0.3, 2.7, level + 2.68, 0.6, 0.6, 0.12, cream, 0.02)
            box(a - 0.27, 2.73, level, 0.54, 0.54, 0.25, WALNUT, 0.02)
        room.poster(x - 1.95, level + 1.35, 0.95, 1.3, (
            'c8b088', '9c5a38', '5c7c84', 'b89848', '7c4434')[i],
            ('8c3428', 'e0c890', 'e4d0a0', '34503c', 'd8b068')[i])
        words('OLD MARKET', x + 0.75, DEEP - 0.028, level + 1.55, 0.36,
              (BLACK, paint('letters', '1c3c34'))[k])
        # A clock or a round lamp
        bar((x, 2.7, level + 3.25), (x, 2.7, top), 0.02, BRASS)
        if i in (1, 3):
            z = level + 3.0
            round_(x, 2.7, z - 0.05, 0.34, 0.08, BRASS, turn=SIDE)
            round_(x, 2.63, z - 0.03, 0.29, 0.05, light(
                'clock%d' % k, 'fff4d8', (0.05, 1.6)[k]), turn=SIDE)
            bar((x, 2.58, z), (x + 0.12, 2.58, z + 0.13), 0.015, BLACK)
            bar((x, 2.58, z), (x - 0.02, 2.58, z + 0.22), 0.012, BLACK)
        else:
            ball(x, 2.7, level + 3.1, 0.2, light('globe%d' % k, 'ffe0a8',
                                                (0.04, 7)[k]))
            if k == 1:
                lamp(x, 2.6, level + 2.85, 150, 'ffd8a0', 0.4)
    old_train(1.2, w * 0.56, k == 0)
    if k == 0:
        in_the_dark(w, 2, (4.0, w - 5.2), 0.02)
        rubble(w - 2.6, 1.1, 70, 2.0, BRICK, 0.26)
        rubble(9.0, 3.1, 16, 1.0, CONCRETE, 0.12, level)
        roots(w, top)
        return
    posts(w * 0.65, w - 0.8, 2.55, level)
    board(w * 0.72, level, 2.9)
    for x in (3, 9, 15, 21):
        lamp(x, 1.2, top - 0.1, 130, 'ffe6c0', 0.8)
    room.fill(w / 2, STEP, w, 110)
    for x in (4, 8, 11, 17.4, 19.6, 22):
        room.place(x, 2.9, 'back' if x > 12 else 'hold', 2, seat=level)


# #pragma mark - the vault of a bank


# The door of a vault, leaning open: discs on one axis and a wheel
def round_door(x, y, z, r, metal, turn=-38):
    a = math.radians(turn)
    side = (math.cos(a), math.sin(a))
    front = (math.sin(a), -math.cos(a))
    for size, out, mat in ((r, 0.0, STEEL), (r - 0.12, 0.16, metal),
                           (r * 0.62, 0.26, STEEL)):
        round_(x + out * front[0], y + out * front[1], z - 0.15, size, 0.3,
               mat, turn=(math.radians(90), 0, a), sides=48)
    cx, cy = x + 0.48 * front[0], y + 0.48 * front[1]
    rim = [(cx + 0.5 * math.cos(t) * side[0], cy + 0.5 * math.cos(t)
            * side[1], z + 0.5 * math.sin(t))
           for t in (i / 24 * 2 * math.pi for i in range(25))]
    for i, (p, q) in enumerate(zip(rim, rim[1:])):
        bar(p, q, 0.03, BRASS)
        if i % 3 == 0:
            bar((cx, cy, z), p, 0.026, BRASS)
    ball(cx, cy, z, 0.1, BRASS)


def vault(w, k):
    metal = textured('safe%d' % k, ('5c5a54', '8c9298')[k],
                     ('78736a', 'a4aab0')[k], (0.6, 0.35)[k], 5)
    metal.node_tree.nodes['Principled BSDF'].inputs[
        'Metallic'].default_value = 0.75
    gold = material('bars', rgb('e8b030'), 0.22, Metallic=1.0)
    room.shell(w, metal, tiles('vault floor', '4a4e54', '2c2e32', 0.3, 0.6,
                               0.6), slab=DARK)
    # Boxes with a lock, in rows
    front = material('deposit%d' % k, rgb(('7c6a48', 'b08a48')[k]),
                     (0.55, 0.32)[k], Metallic=0.8)
    for x0, x1 in ((0.35, 3.7), (9.3, w - 0.35)):
        n = round((x1 - x0) / 0.42)
        wide = (x1 - x0) / n
        for i in range(n):
            for r in range(9):
                out = 0.42 if random.random() < 0.05 else 0.2
                x = x0 + i * wide
                box(x, DEEP - out, 0.1 + r * 0.31, wide - 0.03, 0.3, 0.28,
                    front, 0.012)
                box(x + 0.14, DEEP - out - 0.02, 0.2 + r * 0.31, 0.09, 0.03,
                    0.07, BRASS)
    x, z, r = 6.5, 1.52, 1.18
    round_(x, DEEP - 0.12, z - 0.12, r + 0.24, 0.24, STEEL, turn=SIDE,
           sides=48)
    round_(x, DEEP - 0.27, z - 0.05, r, 0.1, paint('hole', '0c0d10'),
           turn=SIDE, sides=48)
    for i in range(16):
        a = i / 16 * 2 * math.pi
        round_(x + (r + 0.12) * math.cos(a), DEEP - 0.26,
               z + (r + 0.12) * math.sin(a) - 0.03, 0.045, 0.06, BRASS,
               turn=SIDE)
    round_door(4.75, 2.7, z, r, metal)
    if k == 0:
        for i in range(17):
            box(8.6 + random.uniform(-.7, 1.6), random.uniform(1.3, 2.4),
                0.02 + i % 3 * 0.1, 0.25, 0.6, 0.11, gold,
                0.02).rotation_euler = (0, 0, random.uniform(-1.2, 1.2))
        # A chest full of coins
        box(10.9, 2.0, 0, 1.1, 0.7, 0.55, WALNUT, 0.02)
        box(10.9, 2.62, 0.52, 1.1, 0.7, 0.12, WALNUT, 0.02).rotation_euler = (
            math.radians(62), 0, 0)
        for _ in range(70):
            round_(11.45 + random.uniform(-.48, .48), 2.35
                   + random.uniform(-.28, .28), 0.5 + random.uniform(0, 0.12),
                   0.045, 0.012, gold, turn=(random.uniform(-.7, .7),
                                             random.uniform(-.7, .7), 0))
        in_the_dark(w, 1, (7.4,))
        rubble(1.3, 1.9, 26, 1.3, CONCRETE, 0.2)
        return
    for cx in (8.15, 10.6):
        box(cx, 1.5, 0, 1.7, 0.95, 0.72, paint('stand', '20242c'), 0.02)
        for row in range(4):
            for i in range(5 - row):
                box(cx + 0.17 + i * 0.28 + row * 0.14, 1.65, 0.72 + row * 0.12,
                    0.25, 0.62, 0.11, gold, 0.02)
        box(cx + 0.03, 1.53, 0.72, 1.64, 0.89, 0.85, GLASS)
        lamp(cx + 0.85, 1.7, 2.3, 34, 'ffe0a0', 0.3)
    posts(1.0, 3.6, 1.0)
    board(7.6, 0, 0.7)
    room.spots(w, 2.6, 46)
    room.fill(w / 2, 0, w, 40)
    for a in (1.6, 3.0, 7.4, 9.9):
        room.place(a, 0.9, 'back', 2)


# #pragma mark - a Roman bath


def column(x, y, high, mat, broken=False, z=0.0):
    box(x - 0.36, y - 0.36, z, 0.72, 0.72, 0.16, mat, 0.02)
    round_(x, y, z + 0.16, 0.32, 0.12, mat, 0.27, sides=32)
    round_(x, y, z + 0.28, 0.25, high - 0.28, mat, 0.21, sides=28)
    for i in range(12):
        a = i / 12 * 2 * math.pi
        round_(x + 0.243 * math.cos(a), y + 0.243 * math.sin(a), z + 0.3,
               0.026, high - 0.34, mat, 0.02, sides=6)
    if not broken:
        round_(x, y, z + high, 0.21, 0.22, mat, 0.36, sides=28)
        box(x - 0.38, y - 0.38, z + high + 0.22, 0.76, 0.76, 0.13, mat, 0.02)


def mosaic(x0, x1, y0, y1, z, k):
    colors = (('9c917a', '3c5468', '84503e', '94784a', '3e5866'),
              ('d8ccb0', '2c5a80', 'b8563c', 'd8a848', '34607c'))[k]
    n, m = int((x1 - x0) / 0.22), int((y1 - y0) / 0.22)
    for i in range(n):
        for j in range(m):
            if k == 0 and random.random() < 0.2:
                continue
            c = 1 if j in (0, m - 1) else 0
            if j == m // 2:
                c = 2 + i // 2 % 2
            elif abs(j - m // 2) == 1 and i % 4 < 2:
                c = 4
            box(x0 + i * 0.22, y0 + j * 0.22, z, 0.2, 0.2, 0.014,
                paint('stone ' + colors[c], colors[c], 0.4))


# The head of a lion on the wall, with water from its mouth
def lion(x, z, mat, pool):
    y = DEEP - 0.2
    round_(x, y, z - 0.05, 0.5, 0.12, mat, turn=SIDE, sides=40)
    for r, n, big in ((0.36, 16, 0.12), (0.26, 12, 0.11)):
        for i in range(n):
            a = i / n * 2 * math.pi
            ball(x + r * math.cos(a), y - 0.1, z + r * math.sin(a), big, mat)
    ball(x, y - 0.2, z + 0.02, 0.24, mat)
    ball(x, y - 0.4, z - 0.07, 0.13, mat, 0.8)
    ball(x, y - 0.5, z - 0.02, 0.05, mat)
    dark = paint('mouth', '2c2620')
    for s in (-1, 1):
        ball(x + s * 0.19, y - 0.2, z + 0.2, 0.075, mat)
        ball(x + s * 0.09, y - 0.42, z + 0.07, 0.028, dark)
    ball(x, y - 0.45, z - 0.17, 0.07, dark, 0.6)
    if pool is None:
        return
    water = light('fall', 'b8f4f4', 0.95)
    points = [(x, y - 0.5 - 0.42 * t, z - 0.18 + (pool - z + 0.18) * t * t)
              for t in (i / 14 for i in range(15))]
    for i, (a, b) in enumerate(zip(points, points[1:])):
        for s in (-0.035, 0, 0.035):
            bar((x + s * (1 + i * 0.05), *a[1:]), (x + s * (1 + i * 0.05),
                                                  *b[1:]), 0.024, water)
    for _ in range(26):
        ball(x + random.gauss(0, 0.16), points[-1][1] + random.gauss(0, 0.1),
             pool + random.uniform(0, 0.12), 0.03, water)


def bath(w, k):
    top = HIGH + STEP
    deep = 0.62
    stone = textured('bath wall%d' % k, ('7c6c50', 'b89c70')[k],
                     ('988868', 'd4bb90')[k], 0.85, 2.4, bump=0.5)
    pale = textured('bath stone%d' % k, ('948a74', 'd8ccb0')[k],
                    ('b0a58c', 'ece2ca')[k], 0.6, 3, bump=0.3)
    fresco = textured('fresco%d' % k, ('6c4034', 'a04430')[k],
                      ('7c5244', 'b85c40')[k], 0.9, 3)
    room.shell(w, stone, pale, 2, slab=textured('earth', '4a3828', '6a5038',
                                                0.95, 4, bump=0.8))
    # Niches with a painted wall
    for i in range(4):
        x = 2.4 + i * 4.4
        box(x - 1.15, DEEP - 0.09, 1.0, 2.3, 0.05, 2.0, fresco)
        arch(x, 3.0, 1.15, 0.24, DEEP - 0.22, 0.22, pale, 13)
        room.flat([(x + 1.15 * math.cos(j / 14 * math.pi), 3.0 + 1.15
                    * math.sin(j / 14 * math.pi)) for j in range(15)],
                  DEEP - 0.09, 0.05, paint('half%d' % k, ('40565e',
                                                         '3c7c94')[k], 0.9))
        for s in (-1.27, 1.27):
            box(x + s - 0.14, DEEP - 0.22, 0.75, 0.28, 0.2, 2.25, pale, 0.01)
    box(-1, DEEP - 0.2, 4.62, w + 2, 0.18, 0.18, pale, 0.01)
    box(-1, DEEP - 0.14, 4.8, w + 2, 0.12, 0.5, fresco)
    # The floor around the water, with steps down
    for x0, x1, y0, y1 in ((-1, 3.2, 0, DEEP), (14.8, w + 1, 0, DEEP),
                           (3.2, 14.8, 3.1, DEEP), (3.2, 14.8, 0, 0.12)):
        box(x0, y0, 0, x1 - x0, y1 - y0, deep, pale, 0.015)
    for i in range(3):
        for x in (3.2 + i * 0.4, 14.4 - i * 0.4):
            box(x, 0.12, 0, 0.4, 2.98, deep - 0.15 * (i + 1), pale, 0.01)
    mosaic(-0.2, 3.1, 0.6, 3.2, deep, k)
    mosaic(14.95, w + 0.1, 0.6, 3.2, deep, k)
    for x, high in ((0.9, 0), (4.8, 0), (9.0, 1.1), (13.2, 2.0), (17.1, 0)):
        broken = k == 0 and high > 0
        column(x, 3.42, high if broken else 3.55, pale, broken, deep)
    for x in (6.8, 11.2):
        lion(x, 2.35, pale, (None, deep - 0.12)[k])
    if k == 0:
        box(3.2, 0.1, 0.02, 11.6, 3.0, 0.1, textured(
            'mud', '4c4030', '5c5040', 0.35, 3, bump=0.5))
        in_the_dark(w, 2, (1.9, 11.8), 0.1)
        rubble(9.4, 1.8, 60, 2.6, pale, 0.3, 0.1)
        for x, a in ((10.6, 0.3), (12.0, -0.5)):
            round_(x, 1.5, 0.25, 0.23, 1.3, pale, turn=(
                math.radians(90), 0, math.radians(90) + a))
        rubble(15.8, 2.6, 30, 1.5, SOIL, 0.24, deep)
        roots(w, top, 14)
        return
    box(3.2, 0.1, deep - 0.14, 11.6, 3.0, 0.02, light('pool', '34a8ac', 0.75))
    for _ in range(34):
        box(random.uniform(3.6, 13.6), random.uniform(0.3, 2.9),
            deep - 0.118, random.uniform(0.3, 1.0), 0.03, 0.003,
            light('glint', 'd0fff8', 1.0))
    for x in (5, 9, 13):
        lamp(x, 1.4, deep, 26, '60e0e0', 1.4, down=False)
    for x in (2.5, 16.0):       # fire in a bowl
        round_(x, 1.6, deep, 0.13, 0.7, pale, 0.09)
        round_(x, 1.6, deep + 0.7, 0.14, 0.16, BRASS, 0.32)
        for i in range(6):
            ball(x + random.uniform(-.13, .13), 1.6, deep + 0.96
                 + random.uniform(0, 0.22), 0.09, light('fire', 'ff7a18', 5),
                 1.9)
        lamp(x, 1.4, deep + 1.3, 60, 'ff9c50', 0.3)
    for x in (2.4, 6.8, 11.2, 15.6):
        lamp(x, 2.8, 5.9, 110, 'ffdca8', 0.5)
    for x in (3, 9, 15):
        lamp(x, 1.2, top - 0.1, 130, 'ffe8c8', 0.7)
    room.fill(w / 2, STEP, w, 90)
    for x in (1.8, 15.4, 16.6):
        room.place(x, 1.0, 'stand', 1, seat=deep)
    for x in (6.0, 8.4, 11.0):
        room.place(x, 1.6, 'front', 0)


# #pragma mark - a cave


# A ball that is worn and broken
def stone(x, y, z, radius, mat, flat=1.0):
    o = ball(x, y, z, radius, mat, flat)
    o.rotation_euler = [random.uniform(0, 3) for _ in range(3)]
    more = o.modifiers.new('more', 'SUBSURF')
    more.levels = more.render_levels = 1
    for size, much in ((0.9, 0.55), (0.22, 0.16)):
        name = 'worn %.2f' % size
        noise = bpy.data.textures.get(name)
        if noise is None:
            noise = bpy.data.textures.new(name, 'VORONOI')
            noise.noise_scale = size
        worn = o.modifiers.new('worn', 'DISPLACE')
        worn.texture, worn.texture_coords = noise, 'GLOBAL'
        worn.strength, worn.mid_level = much, 0.5


def crystals(x, y, n, big, k):
    kinds = ('a868f0', 'd070e8', '7c80ff')
    for i in range(n):
        mat = light('crystal%s%d' % (kinds[i % 3], k), kinds[i % 3],
                    (0.35, 1.5)[k])
        mat.node_tree.nodes['Principled BSDF'].inputs[
            'Roughness'].default_value = 0.08
        tilt = random.uniform(-0.75, 0.75)
        long = random.uniform(0.35, 1.0) * big * (1.1 - abs(tilt) * 0.5)
        wide = 0.05 + long * 0.1
        a = (x + math.sin(tilt) * 0.25, y - 0.1, 0.05)
        b = (a[0] + math.sin(tilt) * long, a[1], a[2] + math.cos(tilt) * long)
        o = cone(mat, wide, wide * 0.85, long, 6)
        o.location = [(p + q) / 2 for p, q in zip(a, b)]
        o.rotation_euler = (0, tilt, 0)
        o = cone(mat, wide * 0.85, 0.0, wide * 1.7, 6)
        o.location = (b[0] + math.sin(tilt) * wide * 0.85, b[1],
                      b[2] + math.cos(tilt) * wide * 0.85)
        o.rotation_euler = (0, tilt, 0)
    lamp(x, y - 0.6, 0.7, (9, 60)[k], 'b480ff', 0.5)


def cave(w, k):
    top = HIGH + STEP
    rock = textured('cave rock', '54483c', '8c7a64', 0.85, 1.6, bump=0.9)
    dark = textured('cave deep', '2c2a30', '48444a', 0.9, 1.4, bump=0.9)
    drip = textured('drip', 'b89a78', 'e4ccaa', 0.35, 5, (1, 1, 3), 0.5)
    room.shell(w, dark, rock, 2, slab=rock)
    for i in range(130):        # a vault of rock
        a = math.pi * random.random()
        stone(w / 2 - math.cos(a) * w * 0.52, random.uniform(1.8, 3.8),
             min(0.9 + math.sin(a) * (top - 0.5) + random.uniform(-.2, .5),
                 top + 0.3), random.uniform(0.6, 1.3), rock,
              random.uniform(0.6, 1))
    for i in range(40):
        stone(random.uniform(0, w), DEEP - 0.1, random.uniform(0.4, 4.6),
             random.uniform(0.4, 1.0), dark, 0.8)
    for _ in range(58):
        x, y = random.uniform(1.2, w - 1.2), random.uniform(1.5, 3.7)
        long = random.uniform(0.4, 1.9)
        high = top - 0.35 - abs(x - w / 2) / w * 2.2
        r = 0.05 + long * 0.085
        round_(x, y, high - long, 0.008, long + 0.4, drip, r, sides=10)
        if random.random() < 0.45:
            round_(x, y, 0.1, r * 1.15, long * 0.8, drip, 0.02, sides=10)
    for x, y in ((3.2, 3.3), (14.3, 3.4)):
        round_(x, y, 0, 0.42, 2.6, drip, 0.2, sides=14)
        round_(x, y, 2.6, 0.2, 2.9, drip, 0.5, sides=14)
    # A lake between stones
    box(5.0, 0.0, 0.0, 7.6, 2.9, 0.12, light(
        'lake%d' % k, ('0c2c44', '1c88b8')[k], (0.2, 0.7)[k]))
    box(5.0, 0.0, 0.12, 7.6, 2.9, 0.01, glass('lake shine', (0.6, 0.85, 0.95),
                                             0.75))
    for i in range(46):
        a = i / 46 * 2 * math.pi
        if math.sin(a) > -0.6:
            ball(8.8 + 3.95 * math.cos(a), 1.5 + 1.65 * math.sin(a), 0.08,
                 random.uniform(0.14, 0.32), rock, 0.7)
    for x, y, n, big in ((4.1, 3.0, 9, 1.0), (10.9, 3.3, 12, 1.5),
                         (15.6, 2.4, 9, 1.1), (7.3, 3.5, 7, 0.9)):
        crystals(x, y, n, big, k)
    if k == 0:
        in_the_dark(w, 2, (3.4,), 0.1)
        return
    # A path with a rail and small lamps
    for x0, x1 in ((0.2, 4.7), (13.0, w - 0.2)):
        box(x0, 0.6, 0.1, x1 - x0, 1.1, 0.07, OAK, 0.01)
        n = round((x1 - x0) / 0.9)
        for i in range(n + 1):
            x = x0 + 0.05 + i * (x1 - x0 - 0.1) / n
            bar((x, 1.68, 0.15), (x, 1.68, 1.05), 0.02, STEEL)
            if i % 2 == 0:
                ball(x, 1.62, 0.32, 0.05, light('path', 'ffd890', 14))
        for z in (0.6, 1.05):
            bar((x0 + 0.05, 1.68, z), (x1 - 0.05, 1.68, z), 0.02, STEEL)
    for x, c in ((2.5, 'ffb870'), (6.5, '50c8f0'), (11.8, '50c8f0'),
                 (15.0, 'ffb870')):
        lamp(x, 1.8, 0.5, 210, c, 0.7, down=False)
    lamp(w / 2, 1.0, 4.6, 130, 'ffe0b8', 2)
    room.fill(w / 2, STEP, w, 40)
    for a in (1.4, 3.4, 14.2, 16.2):
        room.place(a, 1.0, 'back', 2, seat=0.17)


ROOMS = [('old-station', old_station, 24, 2, 2),
         ('vault', vault, 14, 1, 2),
         ('bath', bath, 18, 2, 2),
         ('cave', cave, 18, 2, 2)]
