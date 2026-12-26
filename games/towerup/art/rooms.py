# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Renders the rooms of TowerUp, each as a picture that fits the ones beside,
# above and below it. Run with Blender 4.5:
#
#   blender -b --factory-startup -P rooms.py -- <folder> <day|evening> \
#       <samples> <part>/<parts> [name ...]
#   blender -b --factory-startup -P rooms.py -- --places <header>
#
# The second one writes where people can be in each room.

import math
import os
import random
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
bpy.ops.wm.read_factory_settings(use_empty=True)

import parts  # noqa: E402
from parts import *  # noqa: E402,F403
from people import material, rgb, _cloth  # noqa: E402

PLACES = []


# Where a person can be: x and y in the room, what they do and to which side
# they look (-1 left, 1 right, 0 to us, 2 away from us). "low": what is below
# this height is behind a counter. "staff": for who works here.
def place(x, y, what, side=0, low=0.0, staff=False, seat=0.0):
    PLACES.append((x, y, what, side, low, staff, seat))


# #pragma mark - the shell


def shell(w, wall, ground, floors=1, walls=True, slab=None):
    high = HIGH + (floors - 1) * STEP
    slab = slab or CONCRETE
    box(-1, DEEP - 0.02, 0, w + 2, 0.2, high, wall)
    box(-1, 0, -SLAB, w + 2, DEEP, SLAB - 0.01, slab)
    box(-1, 0.03, -0.02, w + 2, DEEP, 0.03, ground)
    box(-1, 0, high, w + 2, DEEP, SLAB, slab)
    if walls:
        box(-0.6, 0, 0, 0.68, DEEP, high, wall)
        box(w - 0.08, 0, 0, 0.68, DEEP, high, wall)
        box(-0.6, -0.004, 0, 0.66, 0.05, high, slab)
        box(w - 0.06, -0.004, 0, 0.66, 0.05, high, slab)
        box(0, DEEP - 0.05, 0, w, 0.03, 0.09, WHITE, 0.004)


def strips(w, every=2.6, power=44, z=HIGH):
    n = max(1, round(w / every))
    for i in range(n):
        x = (i + 0.5) * w / n
        box(x - 0.6, 1.9, z - 0.1, 1.2, 0.14, 0.05, WHITE, 0.01)
        box(x - 0.57, 1.92, z - 0.107, 1.14, 0.1, 0.01, COOL)
        lamp(x, 1.97, z - 0.13, power, 'fff0dc', 1.1, 0.2)


def spots(w, every=2.2, power=38, z=HIGH):
    n = max(1, round(w / every))
    for i in range(n):
        x = (i + 0.5) * w / n
        round_(x, 2.0, z - 0.06, 0.2, 0.05, WARM)
        lamp(x, 2.0, z - 0.08, power, wide=0.5)


# #pragma mark - furniture


def table(x, y, w, d, mat=OAK, high=0.74):
    box(x, y, high - 0.045, w, d, 0.045, mat, 0.01)
    for a in (0.05, w - 0.1):
        for b in (0.05, d - 0.1):
            box(x + a, y + b, 0, 0.05, 0.05, high - 0.045, mat)


def round_table(x, y, r=0.38, mat=OAK, high=0.74):
    round_(x, y, high - 0.03, r, 0.03, mat)
    round_(x, y, 0, 0.03, high, BLACK)
    round_(x, y, 0, r * 0.55, 0.02, BLACK)


def sofa(x, y, w, mat, pillow):
    box(x, y, 0.1, w, 0.95, 0.34, mat, 0.06)
    box(x, y + 0.75, 0.3, w, 0.26, 0.56, mat, 0.08)
    for a in (0, w - 0.22):
        box(x + a, y, 0.1, 0.22, 0.98, 0.52, mat, 0.07)
    c = box(x + 0.28, y + 0.5, 0.46, 0.42, 0.14, 0.42, pillow, 0.06)
    c.rotation_euler = (math.radians(-16), 0, 0)


def bed(x, w, cover, wood, messy=False):
    box(x - 0.08, DEEP - 0.14, 0, w + 0.16, 0.09, 1.1, wood, 0.03)
    box(x, 1.95, 0.1, w, 2.1, 0.22, wood, 0.02)
    box(x + 0.03, 1.98, 0.3, w - 0.06, 2.05, 0.2, LINEN, 0.06)
    n = 2 if w > 1.3 else 1
    for i in range(n):
        c = box(x + 0.1 + i * (w - 0.1) / n, 3.5, 0.5, w / n - 0.2, 0.42,
                0.16, LINEN, 0.07)
        c.rotation_euler = (math.radians(18), 0, 0.25 if messy else 0)
    if messy:
        for i in range(5):
            c = box(x + random.uniform(-0.1, w * 0.5), 1.9 + 0.22 * i, 0.44,
                    w * 0.6, 0.5, 0.16, cover, 0.08)
            c.rotation_euler = (random.uniform(-0.2, 0.2),
                                random.uniform(-0.2, 0.2),
                                random.uniform(-0.6, 0.6))
        for i in range(3):
            c = box(x + w + 0.15 + 0.3 * i, 1.3 + 0.2 * i, 0.02, 0.5, 0.4,
                    0.08, WHITE, 0.04)
            c.rotation_euler = (0, 0, random.uniform(-1, 1))
    else:
        box(x - 0.02, 1.93, 0.42, w + 0.04, 1.35, 0.13, cover, 0.06)


def bedside(x, light_on=True):
    box(x, 3.55, 0, 0.42, 0.45, 0.45, OAK, 0.015)
    round_(x + 0.21, 3.78, 0.45, 0.05, 0.2, WHITE)
    round_(x + 0.21, 3.78, 0.62, 0.13, 0.17, light('shade', 'ffdca8', 3),
           0.09)
    lamp(x + 0.21, 3.65, 0.6, 9, wide=0.2)


def floor_lamp(x, y=3.6):
    bar((x, y, 0), (x, y, 1.55), 0.012, BRASS)
    round_(x, y, 0, 0.14, 0.02, BRASS)
    round_(x, y, 1.5, 0.19, 0.28, light('shade', 'ffdca8', 3), 0.12)
    lamp(x, y - 0.1, 1.45, 16)


def kitchen(x, units, front):
    w = units * 0.6
    for i in range(units):
        box(x + i * 0.6, DEEP - 0.65, 0, 0.59, 0.6, 0.86, front, 0.008)
        box(x + 0.22 + i * 0.6, DEEP - 0.68, 0.72, 0.16, 0.015, 0.015, BRASS)
    box(x - 0.02, DEEP - 0.68, 0.86, w + 0.04, 0.63, 0.04, OAK, 0.006)
    box(x, DEEP - 0.05, 0.9, w, 0.02, 0.55, METRO_TILE)
    jars(x, w, 1.5)
    round_(x + w * 0.4, DEEP - 0.36, 0.9, 0.11, 0.13, STEEL)
    round_(x + w * 0.58, DEEP - 0.36, 0.9, 0.09, 0.2, RED, 0.06)
    lamp(x + w / 2, DEEP - 0.25, 1.48, 3 * w, wide=w * 0.9, deep=0.04)


# A shelf with jars and bottles.
def jars(x, w, z, colors=None):
    box(x, DEEP - 0.3, z, w, 0.26, 0.035, OAK, 0.004)
    for i in range(int(w / 0.21)):
        round_(x + 0.12 + i * 0.21, DEEP - 0.17, z + 0.035, 0.047,
               random.uniform(0.1, 0.28), random.choice(
                   colors or [WHITE, FABRIC, BRASS, RUST, LINEN, LEAF]))


def books(x, w, rows, z=0.1, wood=OAK):
    high = rows * 0.36 + 0.06
    box(x, DEEP - 0.06, z - 0.1, w, 0.03, high + 0.1, wood)
    box(x, DEEP - 0.36, z - 0.1, w, 0.03, 0.1, wood)
    for r in range(rows + 1):
        box(x, DEEP - 0.36, z + r * 0.36, w, 0.32, 0.03, wood, 0.004)
    for a in (0, w - 0.03):
        box(x + a, DEEP - 0.36, z - 0.1, 0.03, 0.32, high + 0.13, wood)
    for r in range(rows):
        at = x + 0.05
        while at < x + w - 0.1:
            t = random.uniform(0.022, 0.05)
            if random.random() < 0.08:
                at += 0.12
            box(at, DEEP - 0.35, z + 0.03 + r * 0.36, t - 0.004, 0.2,
                random.uniform(0.2, 0.3), _cloth(random.choice(
                    ['a8443a', '3a4660', 'c8bca4', '5a7a78', 'c89a4c',
                     '7a5c8c', '2c5a4c', 'e8dcc4'])))
            at += t


def screen(x, y, z, w, h, on=True):
    box(x, y, z, w, 0.035, h, BLACK, 0.008)
    if on:
        box(x + 0.02, y - 0.004, z + 0.02, w - 0.04, 0.01, h - 0.04,
            light('screen', '88b0d8', 0.8))


# A desk seen from its side: who sits at it looks at the screen, to "side".
def desk(x, side, mat=OAK, y=1.7):
    box(x, y, 0.7, 0.8, 1.5, 0.035, mat, 0.008)
    for b in (0.05, 1.4):
        for a in (0.05, 0.7):
            box(x + a, y + b, 0, 0.05, 0.05, 0.7, mat, 0.006)
    far = x + (0.52 if side > 0 else 0.22)
    s = box(far, y + 0.45, 0.88, 0.035, 0.72, 0.42, BLACK, 0.008)
    s.rotation_euler = (0, 0, 0)
    box(far, y + 0.76, 0.73, 0.05, 0.1, 0.2, BLACK)
    box(x + (0.12 if side > 0 else 0.5), y + 0.5, 0.735, 0.16, 0.44, 0.015,
        WHITE, 0.004)
    round_(x + 0.4, y + 0.2, 0.735, 0.038, 0.09,
           random.choice([RED, FABRIC, WHITE]))
    for j in range(4):
        box(x + 0.15 + 0.045 * j, y + 1.24, 0.735, 0.036, 0.2,
            random.uniform(0.24, 0.32), [RED, FABRIC, OAK, LEAF][j])
    cx = x - 0.42 if side > 0 else x + 1.22
    chair(cx, y + 0.65, 0, FABRIC, -90 if side < 0 else 90)
    place(cx, y + 0.62, 'sit', side)


def rug(x, y, w, d, one='8a3c34', two='b0684c'):
    box(x, y, 0.012, w, d, 0.015, textured('rug ' + one, one, two, 1, 8,
                                           bump=0.5))


def counter(x, w, front, top=TERRAZZO, y=2.3, slats=False):
    box(x, y, 0, w, 0.7, 1.02, front, 0.01)
    if slats:
        n = int(w / 0.21)
        for i in range(n):
            box(x + 0.05 + i * (w - 0.05) / n, y - 0.03, 0.08, 0.15, 0.04,
                0.86, WOOD_UP, 0.008)
    box(x - 0.05, y - 0.08, 1.02, w + 0.1, 0.85, 0.05, top, 0.01)


def showcase(x, w, y=2.32, one='a8642c', two='d8a058'):
    box(x, y, 1.07, w, 0.5, 0.42, GLASS)
    for r in range(2):
        box(x + 0.02, y + 0.04, 1.1 + r * 0.2, w - 0.04, 0.4, 0.012, STEEL)
        for i in range(int(w / 0.15)):
            ball(x + 0.1 + i * 0.15, y + 0.18, 1.15 + r * 0.2, 0.05,
                 textured('pastry ' + one, one, two, 0.6, 30), 0.65)


def sign(text, x, z, size, color='ffe0a8', power=5, y=DEEP - 0.12):
    words(text, x, y, z, size, light('sign ' + color, color, power))


def cabinet(x, w, high, mat, doors=2, y=DEEP - 0.55):
    box(x, y, 0, w, 0.5, high, mat, 0.01)
    for i in range(1, doors):
        box(x + i * w / doors - 0.004, y - 0.004, 0.05, 0.008, 0.01,
            high - 0.1, BLACK)


# #pragma mark - homes


LOOKS = [
    dict(wall=CREAM, floor=PARQUET, front='34505a', sofa=FABRIC, pillow=RUST,
         wood=WALNUT, art=('2c5a78', 'd8a860'), rug=('8a3c34', 'b0684c')),
    dict(wall=textured('sage', '94a48c', 'a0b098', 0.9, 2), floor=PARQUET,
         front='e4ddd0', sofa=RUST, pillow=LINEN, wood=OAK,
         art=('7c3c30', 'e0c080'), rug=('c8b898', 'e0d4b8')),
    dict(wall=textured('white wall', 'd0ccc4', 'dad6ce', 0.9, 2),
         floor=textured('pale floor', 'c8b090', 'd8c4a4', 0.4, 3,
                        (1, 12, 12), 0.1),
         front='7c3c34', sofa=LINEN, pillow=FABRIC, wood=OAK,
         art=('3c5a4c', 'c8c09c'), rug=('3a4a60', '58708c'))]


def paint(name, color):
    return material(name + color, rgb(color), 0.4)


def home_small(w, k):
    look = LOOKS[k]
    shell(w, look['wall'], look['floor'])
    kitchen(0.3, 3, paint('kitchen', look['front']))
    window(2.6, 1.0, 1.4, 1.5)
    sofa(4.3, 2.75, 1.7, look['sofa'], look['pillow'])
    rug(4.0, 1.4, 2.2, 1.6, *look['rug'])
    picture(4.6, 1.5, 0.8, 0.6, *look['art'])
    round_table(2.9, 2.0)
    chair(2.4, 2.1, 0, look['wood'], 90)
    pendant(2.9, 2.0, 1.8, 28, BRASS)
    floor_lamp(6.4)
    lamp(3.5, 2, HIGH - 0.05, 20, wide=1.5)
    place(1.1, 2.9, 'back', 2)
    place(2.4, 2.05, 'sit', 1)
    place(5.3, 2.95, 'front', 0, seat=0.02)
    place(3.8, 1.4, 'stand', 1)


def home_medium(w, k):
    look = LOOKS[k]
    shell(w, look['wall'], look['floor'])
    kitchen(0.3, 4, paint('kitchen', look['front']))
    box(2.76, DEEP - 0.7, 0, 0.68, 0.66, 1.95, STEEL, 0.015)
    table(3.9, 1.5, 1.5, 0.85, OAK)
    chair(3.6, 1.95, 0, look['wood'], 90)
    chair(5.7, 1.95, 0, look['wood'], -90)
    round_(4.65, 1.95, 0.745, 0.15, 0.06, WHITE, 0.2)
    for i in range(4):
        ball(4.59 + 0.055 * i, 1.92 + 0.03 * (i % 2), 0.83, 0.045,
             [RED, YELLOW, LEAF, RED][i])
    pendant(4.65, 1.9, 1.75, 34, BRASS)
    window(3.8, 1.0, 1.9, 1.5)
    sofa(6.3, 2.75, 2.0, look['sofa'], look['pillow'])
    rug(6.1, 1.3, 2.4, 1.7, *look['rug'])
    picture(6.5, 1.45, 0.7, 0.9, *look['art'])
    picture(7.35, 1.6, 0.55, 0.62, *reversed(look['art']))
    floor_lamp(8.6)
    lamp(4.5, 2, HIGH - 0.05, 16, wide=2)
    place(1.3, 2.9, 'back', 2)
    place(3.6, 1.9, 'sit', 1)
    place(5.7, 1.9, 'sit', -1)
    place(7.5, 2.95, 'front', 0, seat=0.02)
    place(6.1, 1.1, 'stand', 1)


def home_large(w, k):
    look = LOOKS[k]
    shell(w, look['wall'], look['floor'])
    kitchen(0.3, 5, paint('kitchen', look['front']))
    counter(0.7, 2.2, look['wood'], TERRAZZO, 1.6)
    for a in (1.2, 2.3):
        pendant(a, 1.9, 1.9, 18, BRASS)
    window(3.8, 0.9, 2.6, 1.7)
    table(4.1, 1.5, 2.0, 0.9, look['wood'])
    chair(3.8, 1.95, 0, OAK, 90)
    chair(6.4, 1.95, 0, OAK, -90)
    pendant(5.1, 1.95, 1.75, 30, BRASS)
    plant(5.1, 1.95, 0.6, 0.745)
    sofa(7.1, 2.75, 2.4, look['sofa'], look['pillow'])
    rug(6.9, 1.3, 2.8, 1.7, *look['rug'])
    round_table(8.3, 1.7, 0.4, look['wood'], 0.36)
    picture(7.4, 1.4, 1.6, 0.95, *look['art'])
    books(9.8, 1.3, 5, wood=look['wood'])
    window(11.2, 0.25, 1.5, 2.4)
    plant(12.5, 3.3, 0, 1.7)
    floor_lamp(9.6, 3.3)
    lamp(4, 2, HIGH - 0.05, 16, wide=2)
    lamp(11, 2, HIGH - 0.05, 22, wide=2)
    place(2.0, 3.0, 'back', 2)
    place(3.8, 1.9, 'sit', 1)
    place(6.4, 1.9, 'sit', -1)
    place(8.6, 2.95, 'front', 0, seat=0.02)
    place(11.4, 2.4, 'back', 2)
    place(10.4, 1.4, 'talk', -1)


def empty_room(w, k):
    shell(w, PLASTER, CONCRETE)
    for i in range(int(w / 3)):
        x = 1 + i * 3
        bar((x, 2, HIGH), (x, 2, HIGH - 0.5), 0.008, BLACK)
        ball(x, 2, HIGH - 0.55, 0.05, WARM)
        lamp(x, 2, HIGH - 0.62, 14, wide=0.3)
    box(0.5, 3.2, 0, 0.7, 0.5, 0.45, textured('carton', 'a87c4c', 'b88c5c',
                                              0.9, 8), 0.01)
    round_(1.5, 3.4, 0, 0.14, 0.3, WHITE)
    for a in (0, 0.5):
        bar((2.0 + a, 3.0 + a / 2, 0), (2.25, 3.2, 1.6), 0.02, YELLOW)


# #pragma mark - work and hotel


def office(w, k):
    walls = [PLASTER, BLUEGRAY, textured('warm gray', 'b8ac9c', 'c4b8a8',
                                         0.9, 2)]
    shell(w, walls[k], CARPET if k != 1 else PARQUET)
    window(0.5, 0.9, 2.6, 1.7)
    window(3.6, 0.9, 1.6, 1.7)
    if k == 0:
        box(5.7, DEEP - 0.09, 0.95, 1.6, 0.04, 1.1, WHITE, 0.01)
        for i in range(12):
            box(5.85 + 0.33 * (i % 4), DEEP - 0.1, 1.75 - 0.27 * (i // 4),
                0.2, 0.01, 0.18, paint('note', ['f0d060', 'e88c70', '80b8d8',
                                                'a0c880'][i % 4]))
    elif k == 1:
        books(5.7, 1.7, 5, wood=WALNUT)
    else:
        picture(5.8, 1.2, 1.4, 0.9, 'a8443a', 'e0c080')
        cabinet(5.7, 1.6, 0.8, OAK, 3)
    desk(1.3, 1)
    desk(3.2, -1)
    desk(6.0, 1)
    plant(4.95, 3.4, 0, 1.4)
    strips(w)
    place(7.3, 1.3, 'talk', -1)


def hotel_single(w, k, messy=False):
    shell(w, [BLUEGRAY, textured('wine', '7c4844', '88524c', 0.9, 2)][k],
          CARPET)
    bed(0.55, 1.1, textured('duvet%d' % k, *[('4c6478', '5c7488'),
                                             ('c8b48c', 'd8c49c')][k], 0.95,
                            12, bump=0.6), WALNUT, messy)
    bedside(1.8)
    window(2.45, 0.8, 1.0, 1.7)
    curtain(2.2, 0.1, 0.25, 2.75, LINEN)
    curtain(3.5, 0.1, 0.25, 2.75, LINEN)
    picture(0.7, 1.5, 0.8, 0.55, '3c5a4c', 'c8c09c')
    lamp(2, 2, HIGH - 0.05, 22, wide=0.8)
    place(3.0, 2.2, 'back', 2)
    place(2.4, 1.3, 'stand', -1)


def hotel_double(w, k, messy=False):
    shell(w, [textured('dusk', '6c7c84', '788890', 0.9, 2), CREAM][k], CARPET)
    bed(1.0, 1.8, textured('duvet%d' % k, *[('4c6478', '5c7488'),
                                            ('c8b48c', 'd8c49c')][k], 0.95,
                           12, bump=0.6), WALNUT, messy)
    bedside(0.4)
    bedside(3.0)
    picture(1.35, 1.5, 1.1, 0.7, '3c5a4c', 'c8c09c')
    window(4.0, 0.6, 1.3, 2.0)
    curtain(3.7, 0.1, 0.3, 2.75, LINEN)
    curtain(5.4, 0.1, 0.3, 2.75, LINEN)
    lamp(3, 2, HIGH - 0.05, 32, wide=0.8)
    place(4.5, 2.3, 'back', 2)
    place(3.6, 1.3, 'talk', 1)
    place(4.8, 1.3, 'stand', -1)


def hotel_suite(w, k, messy=False):
    shell(w, textured('suite', '4c5c58', '586864', 0.9, 2), PARQUET)
    bed(0.9, 2.0, textured('duvet s', 'b89c6c', 'c8ac7c', 0.95, 12,
                           bump=0.6), WALNUT, messy)
    bedside(0.35)
    bedside(3.05)
    picture(1.2, 1.5, 1.4, 0.8, 'c89a4c', '3c5a4c')
    box(3.75, DEEP - 0.4, 0, 0.08, 0.4, HIGH, BRASS)
    window(4.3, 0.3, 2.4, 2.3)
    curtain(4.0, 0.1, 0.3, 2.8, RUST)
    curtain(6.75, 0.1, 0.3, 2.8, RUST)
    sofa(7.4, 2.8, 1.9, LINEN, RUST)
    round_table(6.4, 1.8, 0.4, WALNUT)
    round_(6.4, 1.8, 0.74, 0.06, 0.28, material('bottle', rgb('1c4a30'),
                                                0.1), 0.03)
    chair(5.85, 1.9, 0, RUST, 90)
    rug(5.6, 1.1, 3.4, 1.7, '3a4a60', '58708c')
    picture(7.8, 1.5, 1.1, 0.7, 'a8443a', 'e0c080')
    pendant(6.4, 1.8, 1.8, 30, BRASS)
    floor_lamp(9.5)
    lamp(2, 2, HIGH - 0.05, 22, wide=1.4)
    place(4.9, 2.5, 'back', 2)
    place(5.85, 1.85, 'sit', 1)
    place(8.5, 3.0, 'front', 0, seat=0.02)
    place(3.6, 1.3, 'stand', 1)


# #pragma mark - food, shops and going out


def seats(xs, chair_mat, top=OAK, light_power=18, y=2.1):
    for x in xs:
        round_table(x, y, 0.36, top)
        round_(x - 0.1, y - 0.1, 0.75, 0.035, 0.06, WHITE, 0.045)
        chair(x - 0.62, y + 0.1, 0, chair_mat, 90)
        chair(x + 0.62, y + 0.1, 0, chair_mat, -90)
        pendant(x, y, 1.9, light_power, BRASS)
        place(x - 0.6, y + 0.05, 'sit', 1)
        place(x + 0.6, y + 0.05, 'sit', -1)


def fast_food(w, k):
    colors = [('a83430', 'f2c040', 'ffcc60'), ('2c6a8c', 'f0e4c8', '80d0f0')]
    one, two, neon = colors[k]
    shell(w, paint('fast wall', two), tiles('fast floor', 'c8c4bc', '8c8880',
                                            0.2, 0.5, 0.5))
    box(0.08, DEEP - 0.045, 1.9, w - 0.16, 0.03, 0.5, paint('band', one))
    counter(0.6, 4.6, paint('band', one), STEEL)
    for i in range(3):
        box(0.9 + i * 1.45, DEEP - 0.14, 1.68, 1.25, 0.05, 0.62, BLACK, 0.01)
        box(0.94 + i * 1.45, DEEP - 0.15, 1.72, 1.17, 0.02, 0.54,
            light('menu %d' % ((i + k) % 3), ['ffb070', 'ffe0a0', 'f0a080']
                  [(i + k) % 3], 1.4))
        for j in range(3):
            ball(1.2 + i * 1.45 + j * 0.32, DEEP - 0.17, 1.98, 0.1,
                 textured('pastry b', 'a8642c', 'd8a058', 0.6, 30), 0.7)
    for i in range(2):
        box(1.4 + i * 2, 2.4, 1.07, 0.4, 0.3, 0.3, BLACK, 0.02)
    box(3.1, 3.4, 0, 1.5, 0.6, 1.5, STEEL, 0.02)
    sign(['QUICK BITE', 'NOODLE BAR'][k], 9.2, 1.96, 0.32, neon, 6)
    seats((6.6, 8.7, 10.8, 12.7), paint('seat', one), WHITE, 14)
    strips(w, 3.2, 36)
    place(1.7, 3.2, 'stand', 0, 1.07, True)
    place(3.6, 3.2, 'stand', 0, 1.07, True)
    place(1.7, 1.6, 'back', 2)
    place(3.6, 1.5, 'back', 2)


def coffee_bar(w, k):
    wall = [GREEN_TILE, tiles('blue tile', '2c4a6c', '1c3048', 0.14, 0.3,
                              0.15, 0.01, True, '345880')][k]
    shell(w, wall, TERRAZZO)
    box(0.08, DEEP - 0.045, 2.0, w - 0.16, 0.03, HIGH - 2.0, CREAM)
    counter(0.4, 3.6, WALNUT, slats=True)
    box(0.7, 2.38, 1.12, 0.9, 0.5, 0.42, STEEL, 0.03)
    box(0.75, 2.35, 1.36, 0.8, 0.04, 0.12, RED, 0.01)
    for a in (0.92, 1.32):
        round_(a, 2.4, 1.22, 0.035, 0.08, BLACK)
    for i in range(8):
        round_(0.8 + 0.1 * i, 2.6, 1.54, 0.035, 0.06, WHITE, 0.045)
    showcase(2.4, 1.3)
    for r in range(2):
        jars(0.4, 3.6, 1.5 + 0.4 * r)
    sign(['MORNING LIGHT', 'BLUE CUP'][k], 6.6, 1.98, 0.26)
    picture(4.6, 1.05, 0.7, 0.7, '7c3c30', 'e0c080')
    picture(6.1, 1.0, 1.0, 0.75, '2c5a78', 'd8a860')
    picture(7.9, 1.05, 0.7, 0.7, '3c5a4c', 'c8c09c')
    seats((5.5, 7.6), RUST)
    for a in (0.9, 2.2, 3.5):
        pendant(a, 2.2, 1.95, 20, BRASS)
    fill(w / 2, 0, w, 22)
    place(1.95, 3.2, 'stand', 0, 1.07, True)
    place(2.9, 1.5, 'back', 2)
    place(3.8, 1.4, 'stand', -1)


def restaurant(w, k):
    wall = [textured('wine dark', '5c2c2c', '683434', 0.8, 2),
            textured('forest', '2c4438', '344c40', 0.8, 2)][k]
    shell(w, wall, PARQUET)
    box(0.08, DEEP - 0.07, 0, w - 0.16, 0.05, 1.0, WALNUT)
    box(0.08, DEEP - 0.08, 1.0, w - 0.16, 0.06, 0.05, BRASS)
    for i in range(5):
        x = 1.9 + i * 2.75
        picture(x, 1.35, 0.9, 0.95, *[('c89a4c', '3c5a4c'), ('a8443a',
                                      'e0c080'), ('2c5a78', 'd8a860')][i % 3])
    for i, x in enumerate((2.2, 5.1, 8.0, 10.9)):
        table(x - 0.5, 1.6, 1.0, 0.85, LINEN)
        box(x - 0.52, 1.58, 0.5, 1.04, 0.9, 0.25, LINEN, 0.02)
        round_(x, 2.0, 0.75, 0.02, 0.2, BRASS)
        ball(x, 2.0, 0.98, 0.025, WARM)
        for a in (-0.28, 0.28):
            round_(x + a, 1.85, 0.75, 0.13, 0.015, WHITE)
        chair(x - 0.85, 2.05, 0, WALNUT, 90)
        chair(x + 0.85, 2.05, 0, WALNUT, -90)
        pendant(x, 2.0, 1.85, 22, BRASS)
        place(x - 0.84, 2.0, 'sit', 1)
        place(x + 0.84, 2.0, 'sit', -1)
    counter(12.5, 2.0, WALNUT, WALNUT)
    jars(12.4, 2.2, 1.35, [LEAF, BRASS, RUST, WALNUT])
    jars(12.4, 2.2, 1.8, [LEAF, BRASS, RUST, WALNUT])
    lamp(13.5, 2.0, HIGH - 0.1, 26, wide=1)
    plant(0.5, 3.4, 0, 1.6, BRASS)
    fill(w / 2, 0, w, 34)
    place(13.5, 3.3, 'stand', 0, 1.07, True)
    place(6.55, 1.2, 'hold', 1, 0, True)


def rack(x, w, first):
    bar((x, 3.4, 1.5), (x + w, 3.4, 1.5), 0.014, BRASS)
    for b in (0, w):
        bar((x + b, 3.4, 0), (x + b, 3.4, 1.5), 0.014, BRASS)
    for i in range(int(w / 0.1) - 1):
        box(x + 0.08 + i * 0.1, 3.16, 0.62, 0.055, 0.46, 0.84, _cloth(
            ['a8443a', '3a4660', 'c8bca4', '5a7a78', 'c89a4c', '7a5c8c']
            [(i // 3 + first) % 6]), 0.02)


def shop(w, k):
    if k == 0:
        shell(w, LINEN, PARQUET)
        rack(0.4, 2.0, 0)
        rack(5.4, 2.1, 3)
        table(3.0, 1.9, 1.7, 0.8, OAK, 0.82)
        for i in range(3):
            for j in range(4):
                box(3.12 + i * 0.5, 2.0, 0.82 + j * 0.05, 0.38, 0.48, 0.045,
                    _cloth(['5a7a78', 'a8443a', 'e8dcc4', '3a4660']
                           [(i + j) % 4]), 0.015)
        sign('THREAD', 4.0, 1.9, 0.34, 'fff0d8', 4)
        place(6.4, 2.4, 'back', 2)
        place(2.2, 1.7, 'hold', -1)
    elif k == 1:
        shell(w, textured('ink', '3c4858', '465262', 0.9, 2), PARQUET)
        books(0.3, 2.4, 6, wood=OAK)
        books(2.8, 1.6, 6, wood=OAK)
        books(6.2, 1.5, 6, wood=OAK)
        table(3.2, 1.7, 1.6, 0.8, OAK, 0.8)
        for i in range(6):
            box(3.32 + i * 0.24, 1.8 + 0.1 * (i % 2), 0.8, 0.2, 0.28,
                random.uniform(0.04, 0.2), _cloth(
                    ['a8443a', 'e8dcc4', '5a7a78', 'c89a4c'][i % 4]))
        sign('PAGES', 5.3, 1.8, 0.4, 'fff0d8', 4)
        place(1.5, 2.6, 'back', 2)
        place(5.6, 1.6, 'hold', -1)
    else:
        shell(w, textured('rose', 'c8a8a0', 'd4b4ac', 0.9, 2), TERRAZZO)
        for i in range(9):
            x = 0.5 + i * 0.42
            round_(x, 3.3 - 0.35 * (i % 3), 0, 0.16, 0.42, STEEL, 0.19)
            for _ in range(26):
                a = random.uniform(0, 6.28)
                r = random.uniform(0, 0.2)
                e = (x + math.cos(a) * r, 3.3 - 0.35 * (i % 3)
                     + math.sin(a) * r, 0.42 + random.uniform(0.2, 0.42))
                bar((x, 3.3 - 0.35 * (i % 3), 0.35), e, 0.005, LEAF)
                ball(*e, 0.042, paint('petal', ['d84858', 'f0c040', 'e8e8f0',
                                                '9060b0', 'f08850'][i % 5]))
        plant(4.6, 3.5, 0, 2.0)
        plant(7.5, 3.4, 0, 1.6)
        sign('BLOOM', 5.9, 1.9, 0.42, 'ffd8d0', 4)
        place(2.6, 1.6, 'back', 2)
        place(5.0, 1.5, 'hold', -1)
    spots(w, 2.0, 40)
    place(7.2, 1.7, 'stand', -1, 0, True)


def cinema(w, k):
    shell(w, textured('cinema', '4c1c24', '58242c', 0.95, 2),
          textured('red carpet', '5c1820', '702028', 0.98, 80, bump=0.6), 2)
    high = HIGH + STEP
    box(0.3, 3.7, 1.5, 0.3, 0.4, 4.2, RUST)
    # The screen stands at the left, turned a little to us.
    s = box(0, 0, 0, 0.1, 3.4, 3.3, light('film', 'b8d4f0', 2.2))
    s.location = (1.5, 0.6, 2.0)
    s.rotation_euler = (0, 0, math.radians(14))
    lamp(3.2, 2.0, 5.2, 60, 'a8c8f0', 2.0)
    for r in range(6):
        x, z = 5.4 + r * 1.75, r * 0.42
        box(x - 0.5, 0.2, 0, 1.76 if r < 5 else 6, DEEP - 0.2, z + 0.01,
            DARK)
        box(x - 0.52, 0.18, z - 0.02, 0.03, DEEP - 0.3, 0.03, WARM)
        for y in (1.0, 1.9, 2.8):
            box(x - 0.1, y, z + 0.38, 0.5, 0.6, 0.12, RED, 0.04)
            b = box(x + 0.34, y, z + 0.4, 0.14, 0.6, 0.68, RED, 0.05)
            b.rotation_euler = (0, math.radians(10), 0)
            box(x, y + 0.2, z, 0.3, 0.2, 0.4, BLACK)
        for y in (0.95, 1.85):
            place(x + 0.08, y, 'sit', -1, seat=z)
    for i in range(4):
        x = 6 + i * 3.6
        box(x, DEEP - 0.12, 3.5, 0.16, 0.08, 0.5, BRASS, 0.02)
        lamp(x + 0.08, DEEP - 0.3, 4.1, 12, wide=0.2)
        lamp(x + 0.08, DEEP - 0.3, 3.4, 8, wide=0.2)
    box(17.0, 3.0, 3.6, 1.0, 0.8, 0.7, BLACK, 0.04)
    ball(16.98, 3.3, 3.95, 0.09, light('beam', 'd8e8ff', 30))
    sign('LUMEN', 12.0, 5.0, 0.6, 'ffb0a0', 5)
    fill(10, STEP, 18, 26, 'ffc8b0')


def party_hall(w, k):
    shell(w, textured('hall', 'c8b898', 'd4c4a4', 0.9, 2), PARQUET, 2)
    high = HIGH + STEP
    for i in range(5):
        x = 0.8 + i * 4
        box(x, DEEP - 0.25, 0, 0.45, 0.2, high, WHITE, 0.02)
        if i < 4:
            box(x + 1.1, DEEP - 0.06, 1.0, 2.2, 0.04, 4.0,
                textured('mirror hall', '8c7c5c', 'a8987c', 0.15, 1))
            curtain(x + 0.75, 0.6, 0.4, 4.6, RED)
            curtain(x + 3.2, 0.6, 0.4, 4.6, RED)
    for x in (4.5, 9.0, 13.5):
        bar((x, 2, high), (x, 2, 4.6), 0.02, BRASS)
        for i in range(12):
            a = i * math.pi / 6
            p = (x + 0.75 * math.cos(a), 2 + 0.75 * math.sin(a), 4.4)
            bar((x, 2, 4.6), p, 0.012, BRASS)
            ball(p[0], p[1], 4.5, 0.05, WARM)
        lamp(x, 2, 4.3, 110, wide=1.4)
    box(0.5, 2.2, 0, 3.6, 1.9, 0.45, WALNUT, 0.02)
    box(1.0, 3.0, 0.45, 1.5, 0.7, 0.95, BLACK, 0.04)
    box(0.95, 2.75, 1.1, 1.6, 0.35, 0.06, WHITE)
    for i, x in enumerate((6.4, 11.0, 15.6)):
        round_(x, 2.0, 0.1, 0.8, 0.66, LINEN)
        round_(x, 2.0, 0.76, 0.12, 0.16, BRASS, 0.05)
        for _ in range(14):
            ball(x + random.uniform(-.15, .15), 2 + random.uniform(-.15, .15),
                 1.0 + random.uniform(0, .16), 0.05, paint(
                     'petal', ['d84858', 'f0c040', 'e8e8f0'][i]))
        place(x - 1.25, 1.7, 'talk', 1)
        place(x + 1.25, 1.7, 'talk', -1)
    for x in (8.2, 9.2, 13.0, 14.1, 4.9):
        place(x, 1.2, 'hold', 1 if int(x * 10) % 2 else -1)
    place(3.1, 2.0, 'talk', 1, staff=True, seat=0.45)
    fill(w / 2, STEP, w, 70)


# #pragma mark - what the tower needs


def housekeeping(w, k):
    shell(w, METRO_TILE, tiles('utility floor', 'a8a8a0', '787870', 0.4, 0.4,
                               0.4))
    for i in range(3):
        x = 0.4 + i * 0.95
        box(x, DEEP - 0.8, 0, 0.85, 0.7, 1.0, WHITE, 0.03)
        r = round_(x + 0.42, DEEP - 0.84, 0.28, 0.28, 0.05, GLASS,
                   turn=(math.radians(90), 0, 0))
        round_(x + 0.42, DEEP - 0.82, 0.28, 0.3, 0.03, STEEL,
               turn=(math.radians(90), 0, 0))
    for r in range(3):
        box(3.8, DEEP - 0.5, 0.5 + r * 0.6, 3.6, 0.45, 0.04, STEEL)
        for i in range(8):
            for j in range(4):
                box(3.88 + i * 0.44, DEEP - 0.48, 0.54 + r * 0.6 + j * 0.08,
                    0.38, 0.38, 0.075, [LINEN, WHITE, FABRIC][(i + r) % 3],
                    0.03)
    # the cart
    box(5.2, 1.7, 0.2, 1.2, 0.6, 0.7, paint('cart', '3c6a80'), 0.03)
    for i in range(5):
        box(5.24 + i * 0.23, 1.75, 0.9, 0.2, 0.5, 0.16, LINEN, 0.05)
    for a in (5.3, 6.3):
        round_(a, 1.75, 0.0, 0.08, 0.2, BLACK, 0.08)
    strips(w)
    place(1.6, 2.5, 'back', 2, 0, True)
    place(4.7, 1.8, 'stand', 1, 0, True)
    place(3.4, 1.5, 'stand', -1, 0, True)


def security(w, k):
    shell(w, BLUEGRAY, CARPET)
    for i in range(8):
        screen(0.5 + (i % 4) * 0.95, DEEP - 0.12, 1.25 + (i // 4) * 0.62,
               0.88, 0.55)
    table(0.6, 2.9, 3.6, 0.8, WHITE, 0.76)
    for i in range(3):
        box(1.0 + i * 1.1, 3.1, 0.77, 0.5, 0.2, 0.02, BLACK)
    chair(1.6, 2.4, 0, BLACK, 180)
    cabinet(4.8, 1.8, 2.0, paint('locker', '3a4a60'), 4)
    sign('SECURITY', 5.7, 2.08, 0.24, 'a0c8ff', 4)
    for i in range(3):
        round_(7.2, 3.6 - i * 0.4, 0, 0.09, 0.6, RED)
    strips(w, 2.6, 34)
    place(3.0, 2.3, 'back', 2, 0, True)
    place(5.2, 1.6, 'stand', -1, 0, True)
    place(6.6, 1.8, 'stand', 0, 0, True)


def medical(w, k):
    shell(w, textured('mint', 'b8d0c8', 'c4dcd4', 0.8, 2),
          tiles('med floor', 'd8dcd8', 'b0b8b4', 0.2, 0.6, 0.6))
    counter(0.6, 2.6, WHITE, WHITE)
    sign('+', 1.9, 1.4, 1.0, '60d090', 5)
    for i in range(3):
        chair(4.1 + i * 0.7, 3.3, 0, paint('med chair', '3c8c78'))
    for i in range(2):
        x = 6.7 + i * 2.7
        box(x, 1.9, 0.45, 2.0, 0.9, 0.08, STEEL, 0.02)
        box(x, 1.9, 0.53, 2.0, 0.9, 0.14, WHITE, 0.05)
        box(x + 1.45, 2.0, 0.66, 0.45, 0.7, 0.12, LINEN, 0.05)
        for a in (0.1, 1.85):
            box(x + a, 2.0, 0, 0.05, 0.7, 0.45, STEEL)
        bar((x + 2.15, 2.9, 0), (x + 2.15, 2.9, 1.8), 0.015, STEEL)
        box(x + 2.06, 2.86, 1.5, 0.18, 0.06, 0.28, GLASS)
        curtain(x - 0.25, 0.3, 0.3, 2.2, paint('med curtain', '80b8b0'))
        screen(x + 0.8, DEEP - 0.2, 1.4, 0.6, 0.42)
    strips(w, 2.4, 40)
    place(1.9, 3.2, 'stand', 0, 1.07, True)
    place(6.35, 1.6, 'work', 1, 0, True)
    place(4.1, 3.2, 'front', 0)
    place(5.5, 3.2, 'front', 0)
    place(9.0, 1.4, 'hold', 1, 0, True)


def recycling(w, k):
    shell(w, CONCRETE, DARK, 2)
    for i, c in enumerate(('3c7a4c', '2c5a8c', 'c89a30', '8c8c88')):
        x = 0.5 + i * 1.5
        box(x, 2.6, 0.1, 1.3, 1.3, 1.3, paint('bin', c), 0.05)
        box(x - 0.03, 2.55, 1.4, 1.36, 1.4, 0.08, BLACK, 0.03)
    # the belt and the press
    b = box(0, 0, 0, 5.2, 0.9, 0.12, BLACK, 0.03)
    b.location = (5.6, 1.6, 0.8)
    b.rotation_euler = (0, math.radians(-24), 0)
    for i in range(9):
        c = box(0, 0, 0, 0.35, 0.4, 0.3, [textured('carton', 'a87c4c',
                'b88c5c', 0.9, 8), WHITE, paint('bin', '3c7a4c'), RUST]
                [i % 4], 0.03)
        t = i / 9
        c.location = (5.9 + t * 4.4, 1.8, 1.0 + t * 1.95)
        c.rotation_euler = (0, math.radians(-24), random.uniform(-.4, .4))
    for a in (6.6, 8.6):
        box(a, 1.7, 0, 0.1, 0.7, 0.8 + (a - 5.6) * 0.44, STEEL)
    box(9.6, 1.6, 0, 2.0, 2.2, 3.0, paint('press', 'c87828'), 0.05)
    box(9.8, 1.58, 0.4, 1.6, 0.05, 0.9, BLACK, 0.02)
    round_(10.6, 2.6, 3.0, 0.35, HIGH + STEP - 3.0, STEEL)
    for y, z in ((3.7, 4.8), (3.4, 5.2)):
        bar((-0.5, y, z), (w + 0.5, y, z), 0.14, STEEL)
    for x in (2.5, 6, 9.0):
        box(x - 0.6, 1.9, 5.2, 1.2, 0.14, 0.05, COOL)
        lamp(x, 1.9, 5.1, 120, 'fff0dc', 1.2, 0.3)
    fill(w / 2, STEP, w, 60)
    place(5.1, 1.4, 'work', 1, 0, True)
    place(1.6, 1.7, 'back', 2, 0, True)


def parking(w, k):
    shell(w, CONCRETE, DARK, walls=False)
    box(-0.05, 0.4, 0.012, 0.1, 3.4, 0.01, WHITE)
    box(w - 0.05, 0.4, 0.012, 0.1, 3.4, 0.01, WHITE)
    box(-1, DEEP - 0.04, 1.0, w + 2, 0.03, 0.18, YELLOW)
    words('P', w / 2, DEEP - 0.06, 1.5, 0.8, WHITE)
    box(w / 2 - 0.6, 1.9, HIGH - 0.1, 1.2, 0.14, 0.05, COOL)
    lamp(w / 2, 1.9, HIGH - 0.14, 60, 'f0f4ff', 1.1, 0.2)
    fill(w / 2, 0, w, 14, 'f0f4ff')


def ramp(w, k):
    shell(w, CONCRETE, DARK, walls=False)
    n = 24
    for i in range(n):
        box(i * w / n, 1.4, 0, w / n + 0.01, 2.4, (i + 1) * STEP / n * 0.98,
            DARK)
        if i % 3 == 0:
            box(i * w / n, 2.5, 0, w / n * 1.3, 0.12,
                (i + 1) * STEP / n * 0.98 + 0.01, YELLOW)
    bar((0, 1.35, 0.9), (w * 0.7, 1.35, STEP * 0.7 + 0.9), 0.03, YELLOW)
    box(1.0, 1.9, HIGH - 0.1, 1.2, 0.14, 0.05, COOL)
    lamp(1.6, 1.6, HIGH - 0.14, 70, 'f0f4ff', 1.1, 0.2)
    fill(w / 2, 0, w, 36, 'f0f4ff')


# The platform is at the height of the floor above the track.
METRO = 1.05


def metro(w, k):
    shell(w, METRO_TILE, DARK, 2, slab=CONCRETE)
    box(-1, 2.2, 0, w + 2, 2.2, METRO, TERRAZZO)
    box(-1, 2.19, METRO, w + 2, 0.35, 0.008, YELLOW)
    box(-1, DEEP - 0.045, METRO + 2.4, w + 2, 0.03, 0.12, paint(
        'line', '1e7a68'))
    for i in range(int(w / 0.6) + 2):
        box(-0.3 + i * 0.6, 0.3, 0, 0.24, 1.7, 0.09, WALNUT)
    for y in (0.55, 1.65):
        box(-1, y, 0.09, w + 2, 0.06, 0.1, STEEL)
    for i in range(5):
        x = 3 + i * 6
        words('TOWER SQUARE', x, DEEP - 0.07, METRO + 1.75, 0.3, BLACK)
        round_(x + 3, 3.0, METRO, 0.22, HIGH + STEP - METRO, WHITE)
        box(x - 0.9, 3.4, METRO + 0.4, 1.8, 0.4, 0.05, OAK, 0.01)
        for b in (-0.8, 0.7):
            box(x + b, 3.45, METRO, 0.06, 0.3, 0.4, STEEL)
        place(x - 0.4, 3.4, 'front', 0, seat=METRO - 0.02)
        place(x + 1.4, 2.8, 'hold', 1 if i % 2 else -1, seat=METRO)
        place(x - 1.9, 2.8, 'stand', -1 if i % 2 else 1, seat=METRO)
        for d in (0, 3):
            box(x + d - 0.7, 2.4, 5.6, 1.4, 0.16, 0.06, COOL)
            lamp(x + d, 2.4, 5.5, 90, 'f0f4ff', 1.4, 0.3)
    fill(w / 2, STEP, w, 110, 'f0f4ff')


# #pragma mark - floors, the roof and between the towers


def plain_floor(w, k):
    shell(w, PLASTER, CONCRETE, walls=False)
    lamp(w * 0.25, 2, HIGH - 0.06, 24, wide=1)
    lamp(w * 0.75, 2, HIGH - 0.06, 24, wide=1)
    for a in (0.25, 0.75):
        round_(w * a, 2.0, HIGH - 0.06, 0.16, 0.05, WARM)
    box(-1, DEEP - 0.05, 0, w + 2, 0.03, 0.09, WHITE)


def lobby(w, k):
    shell(w, PLASTER, TERRAZZO, walls=False)
    for i in range(int(w / 2 / 0.25)):
        box(w / 2 + i * 0.25, DEEP - 0.1, 0, 0.18, 0.06, HIGH, WOOD_UP,
            0.006)
    if k == 0:
        counter(w / 2 + 0.6, 2.4, WALNUT)
        box(w / 2 + 0.65, 2.27, 0.06, 2.3, 0.03, 0.02, WARM)
        words('TOWERUP', w / 2 + 1.8, DEEP - 0.16, 1.8, 0.4, BRASS)
        place(w / 2 + 1.8, 3.4, 'stand', 0, 1.07, True)
    else:
        sofa(w / 2 + 0.8, 2.8, 2.0, RUST, LINEN)
        picture(w / 2 + 1.0, 1.4, 1.5, 0.9, '2c5a78', 'd8a860')
        place(w / 2 + 2.0, 3.0, 'front', 0, seat=0.02)
    plant(0.7, 3.5, 0, 1.9)
    plant(w / 2 - 0.4, 3.5, 0, 1.6)
    if k == 1:
        sofa(1.3, 2.8, 1.7, FABRIC, RUST)
        place(2.3, 3.0, 'front', 0, seat=0.02)
    else:
        picture(1.5, 1.2, 1.3, 1.1, 'a8443a', 'e0c080')
    spots(w, 2.0, 42)


def stairwell(w, k):
    shell(w, DARK, CONCRETE, walls=False)
    n, run = 10, w - 1.5
    for i in range(n):
        up = STEP / 2 / n
        box(0.75 + i * run / n, 0.7, i * up, run / n + 0.03, 1.2, up,
            CONCRETE, 0.006)
        box(0.75 + (n - 1 - i) * run / n, 2.2, STEP / 2 + i * up,
            run / n + 0.03, 1.2, up, CONCRETE, 0.006)
    box(w - 0.78, 0.7, STEP / 2 - 0.14, 0.78, 2.7, 0.14, CONCRETE, 0.008)
    a, b = (0.75, 0.72, 0.95), (w - 0.75, 0.72, STEP / 2 + 0.95)
    bar(a, b, 0.024, YELLOW)
    for t in range(6):
        p = [u + (v - u) * t / 5 for u, v in zip(a, b)]
        bar(p, (p[0], p[1], p[2] - 0.92), 0.01, STEEL)
    lamp(w / 2, 1.6, HIGH - 0.1, 60, 'fff0dc', 0.8)
    box(w / 2 - 0.4, 3.4, HIGH - 0.1, 0.8, 0.12, 0.05, WARM)
    fill(w / 2, 0, w, 16)


def escalator(w, k):
    shell(w, PLASTER, TERRAZZO, walls=False)
    run, n = w - 2.2, 17
    for i in range(n):
        for y in (1.0, 2.5):
            box(0.9 + i * run / n, y, i * STEP / n - 0.05, run / n + 0.01,
                0.95, 0.25, STEEL, 0.008)
            box(0.9 + i * run / n, y, i * STEP / n + 0.195, 0.035, 0.95,
                0.012, YELLOW)
    slope, length = math.atan2(STEP, run), math.hypot(STEP, run)
    skirt = material('skirt', rgb('3a3d44'), 0.3, Metallic=0.8)
    for y in (0.92, 1.97, 2.42, 3.47):
        o = bpy.data.objects.new('side', None)
        bpy.context.scene.collection.objects.link(o)
        for p in (box(0, 0, 0, length, 0.06, 0.3, skirt, 0.01),
                  box(0, 0.02, 0.28, length, 0.02, 0.62, GLASS),
                  box(-0.25, -0.01, 0.9, length + 0.5, 0.08, 0.06, BLACK,
                      0.025),
                  box(0, -0.004, 0.27, length, 0.01, 0.018, WARM)):
            p.parent = o
        o.location = (0.9, y, -0.05)
        o.rotation_euler = (0, -slope, 0)
    spots(w, 2.4, 46)
    fill(w / 2, 0, w, 14)


def shaft(w, k):
    colors = [YELLOW, material('blue', rgb('1c6cc8'), 0.35),
              material('green', rgb('3c7a5c'), 0.4)]
    box(-1, DEEP - 0.6, -SLAB, w + 2, 0.1, STEP + 0.4, DARK)
    for a in (-0.6, w - 0.06):
        box(a, 0, -SLAB, 0.66, DEEP, STEP + 0.4, CONCRETE)
    for a in (0.12, w - 0.18):
        box(a, 1.2, -SLAB, 0.06, 0.08, STEP + 0.4, STEEL)
    box(0, 0.02, -SLAB, w, 0.06, 0.05, colors[k])
    box(0.3, DEEP - 0.66, 0, w - 0.6, 0.05, 2.25, STEEL, 0.01)
    box(w / 2 - 0.006, DEEP - 0.67, 0, 0.012, 0.02, 2.25, BLACK)
    box(w / 2 - 0.15, DEEP - 0.68, 2.36, 0.3, 0.02, 0.1, WARM)
    lamp(w / 2, 0.9, HIGH - 0.1, 14, 'dce4f4', 0.5)
    fill(w / 2, 0, w, 12, 'e8ecf4')


# The cabin is rendered with nothing around it.
def cabin(w, k):
    mat = [YELLOW, material('blue', rgb('1c6cc8'), 0.35),
           material('green', rgb('3c7a5c'), 0.4)][k]
    m = 0.2
    box(m, 0.5, -0.1, w - 2 * m, 1.9, 0.12, mat, 0.02)
    box(m, 0.5, 2.4, w - 2 * m, 1.9, 0.14, mat, 0.03)
    box(m, 2.35, 0, w - 2 * m, 0.05, 2.4, WOOD_UP if k < 2 else STEEL)
    for a in (m, w - m - 0.06):
        for y in (0.5, 2.3):
            box(a, y, 0, 0.06, 0.06, 2.4, mat, 0.01)
    bar((m + 0.08, 2.2, 0.95), (w - m - 0.08, 2.2, 0.95), 0.018, STEEL)
    box(m + 0.12, 0.8, 2.38, w - 2 * m - 0.24, 1.2, 0.02, WARM)
    lamp(w / 2, 1.4, 2.36, 30, 'ffe4c0', w - 0.7, 1)


def bridge(w, k):
    box(-1, 0.6, -SLAB, w + 2, 2.8, 0.26, STEEL, 0.02)
    box(-1, 0.6, -0.06, w + 2, 2.8, 0.06, OAK)
    box(-1, 0.6, HIGH - 0.35, w + 2, 2.8, 0.16, STEEL, 0.02)
    for y in (0.62, 3.36):
        box(-1, y, 0, w + 2, 0.02, HIGH - 0.35, GLASS)
    for i in range(int(w / 2) + 1):
        for y in (0.6, 3.34):
            box(i * 2 - 0.03, y, 0, 0.06, 0.06, HIGH - 0.35, STEEL)
    box(-1, 1.9, HIGH - 0.37, w + 2, 0.1, 0.02, WARM)
    for i in range(int(w / 2)):
        lamp(i * 2 + 1, 2, HIGH - 0.4, 14, wide=1)


def bush(x, y, z, r):
    b = ball(x, y, z + r * 0.6, r, LEAF, random.uniform(0.7, 1.3))
    b.data = b.data.copy()
    m = b.modifiers.new('leaves', 'DISPLACE')
    t = bpy.data.textures.get('leaves') or bpy.data.textures.new(
        'leaves', 'CLOUDS')
    t.noise_scale = 0.08
    m.texture = t
    m.strength = 0.22


def tree(x, y, high=2.6):
    bar((x, y, 0), (x, y, high * 0.55), 0.06, WALNUT)
    for _ in range(16):
        a, r = random.uniform(0, 6.28), random.uniform(0, high * 0.2)
        bush(x + math.cos(a) * r, y + math.sin(a) * r * 0.6,
             high * random.uniform(0.5, 0.85), random.uniform(0.25, 0.42))


def roof_garden(w, k):
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0.02, 0.5, 0, w - 0.04, DEEP - 0.5, 0.02, OAK)
    box(0, 0.02, 0, w, 0.1, 0.32, CONCRETE, 0.01)
    box(0, 0.12, 0, w, 0.5, 0.24, SOIL)
    box(0, 3.3, 0, w, 0.8, 0.4, SOIL)
    for i in range(int(w * 6)):
        bush(random.uniform(0.2, w - 0.2), random.uniform(0.25, 0.5), 0.2,
             random.uniform(0.1, 0.17))
    for i in range(int(w * 4)):
        bush(random.uniform(0.2, w - 0.2), random.uniform(3.4, 3.9), 0.38,
             random.uniform(0.18, 0.32))
    tree(1.4, 3.6, 2.5)
    tree(w - 1.3, 3.6, 2.7)
    box(w / 2 - 1.0, 2.6, 0.4, 2.0, 0.42, 0.06, OAK, 0.01)
    box(w / 2 - 1.0, 3.0, 0.55, 2.0, 0.05, 0.4, OAK, 0.01)
    for a in (-0.9, 0.84):
        box(w / 2 + a, 2.65, 0, 0.06, 0.4, 0.4, BLACK)
    for i in range(int(w) + 1):
        if i:
            bar((i - 1, 2.2, 2.6), (i - 0.5, 2.2, 2.45), 0.006, BLACK)
            bar((i - 0.5, 2.2, 2.45), (i, 2.2, 2.6), 0.006, BLACK)
            ball(i - 0.5, 2.2, 2.4, 0.05, WARM)
    for i in range(0, int(w), 3):
        lamp(i + 1.5, 2, 2.6, 24, wide=1.2)
    place(w / 2 - 0.5, 2.6, 'front', 0, seat=0.02)
    place(w / 2 + 0.5, 2.6, 'front', 0, seat=0.02)
    place(2.6, 1.6, 'talk', 1)
    place(3.6, 1.6, 'talk', -1)
    place(w - 2.4, 1.4, 'hold', -1)


# A glass room on the highest floor.
def crown(w, k):
    high = (HIGH + STEP) * 0.76
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0, 0, 0, w, DEEP, 0.03, TERRAZZO)
    for i in range(8):
        x = i * w / 7
        t = 1 - abs(i - 3.5) / 3.5 * 0.45
        bar((x, 3.8, 0), (w / 2 + (x - w / 2) * 0.35, 2.4, high * 0.92),
            0.06, WHITE)
        bar((x, 0.4, 0), (w / 2 + (x - w / 2) * 0.35, 2.0, high * 0.92),
            0.04, WHITE)
    for z, r in ((high * 0.35, 0.78), (high * 0.65, 0.58), (high * 0.92,
                                                            0.36)):
        box(w / 2 - w * r / 2, 1.9, z, w * r, 0.4, 0.1, BRASS, 0.02)
    round_(w / 2, 2.2, high * 0.92, 0.12, 1.1, BRASS, 0.01)
    round_table(w / 2, 2.2, 0.9, WALNUT, 0.9)
    ball(w / 2, 2.2, 1.35, 0.42, light('crown', 'ffe0a0', 6))
    lamp(w / 2, 2.0, 3.0, 160, wide=2)
    fill(w / 2, 0, w, 60)
    for x in (2.5, 4.4, w - 4.4, w - 2.5):
        place(x, 1.6, 'hold' if x < 3 else 'stand', 1 if x < w / 2 else -1)


# #pragma mark - outside


def car_part(w, k):
    colors = ['a83430', '2c5a8c', 'd8d8d4', '3a3d44']
    body = material('car' + colors[k], rgb(colors[k]), 0.18, Metallic=0.4,
                    Coat_Weight=0.8)
    # From behind: 1.8 m wide.
    box(0.35, 1.0, 0.32, 1.8, 3.0, 0.55, body, 0.16)
    box(0.5, 1.5, 0.8, 1.5, 1.9, 0.62, body, 0.2)
    box(0.62, 1.47, 0.95, 1.26, 0.1, 0.36, BLACK, 0.06)
    for a in (0.42, 1.76):
        box(a, 0.97, 0.62, 0.32, 0.08, 0.13, light('tail', 'd02018', 0.7),
            0.03)
        box(a, 1.2, 0, 0.26, 0.6, 0.55, BLACK, 0.08)
    box(1.0, 0.96, 0.5, 0.5, 0.05, 0.13, WHITE, 0.01)
    lamp(1.25, -1, 3, 50, 'f0f4ff', 2).rotation_euler = (math.radians(50), 0,
                                                         0)


def train(w, k, tram=False):
    tone = ['1e7a68', 'c03830'][tram]
    body = material('train', rgb('d8dadc'), 0.22, Metallic=0.3)
    stripe = paint('train line', tone)
    y, d, top = 0.15, 1.9, 2.55
    box(0.5, y, 0.3, w - 1.0, d, 0.6, body, 0.05)
    box(0.5, y - 0.006, 0.72, w - 1.0, 0.02, 0.1, stripe)
    box(0.5, y, top, w - 1.0, d, 0.22, body, 0.08)
    box(0.5, y + d - 0.05, 0.9, w - 1.0, 0.05, 0.5, body)
    for x in (0.12, w - 0.62):
        n = box(x, y + 0.05, 0.3, 0.5, d - 0.1, 2.47, stripe, 0.16)
    box(0.08, y + 0.3, 1.5, 0.08, d - 0.6, 0.85, BLACK, 0.04)
    box(w - 0.16, y + 0.3, 1.5, 0.08, d - 0.6, 0.85, BLACK, 0.04)
    seat = paint('train seat', 'c89030' if not tram else '3a6a84')
    for i in range(int((w - 1.4) / 2.4)):
        x = 1.0 + i * 2.4
        box(x + 0.5, y + d - 0.5, 1.28, 1.3, 0.42, 0.08, seat, 0.03)
        box(x + 0.5, y + d - 0.13, 1.3, 1.3, 0.07, 0.5, seat, 0.03)
        bar((x, y + 0.9, 0.9), (x, y + 0.9, top), 0.016, YELLOW)
        box(x + 0.2, y + 0.85, top - 0.03, 1.8, 0.12, 0.03, COOL)
        lamp(x + 1.1, y + 0.9, top - 0.05, 18, 'fff4e4', 1.6, 0.2)
        for a in (0.5, 1.6):
            round_(x + a, y + 0.18, 0.12, 0.2, 0.12, STEEL,
                   turn=(math.radians(90), 0, 0))
    if tram:
        bar((w / 2 - 0.5, 1, top + 0.2), (w / 2 + 0.2, 1, top + 0.75), 0.02,
            BLACK)
    fill(w / 2, 0, w, 30)


def tram(w, k):
    train(w, k, True)


def street(w, k, stop=False):
    box(-1, 0, -SLAB, w + 2, 2.4, SLAB, textured('street', '4c4e52',
                                                 '5a5c60', 0.9, 6, bump=0.3))
    box(-1, 2.4, -SLAB, w + 2, 6, SLAB + 0.1, tiles(
        'pavement', 'b0aca4', '8c8880', 0.8, 0.6, 0.6))
    for y in (0.55, 1.65):
        box(-1, y, 0, w + 2, 0.07, 0.012, STEEL)
    for x in ((1.6, w - 1.6) if stop else (3, w - 5)):
        tree(x, 4.4, 4.2)
        round_(x, 4.4, 0.1, 0.5, 0.05, SOIL)
    if stop:
        return
    x = w / 2
    bar((x, 3.4, 0.1), (x, 3.4, 4.0), 0.04, BLACK)
    ball(x, 3.4, 4.1, 0.16, light('street lamp', 'ffe0b0', 14 if
                                  parts.EVENING else 1))
    if parts.EVENING:
        lamp(x, 3.2, 3.9, 160, wide=0.6)
    box(x + 2, 3.6, 0.5, 1.8, 0.45, 0.06, OAK, 0.01)
    for a in (2.1, 3.6):
        box(x + a, 3.65, 0.1, 0.06, 0.4, 0.4, BLACK)


def tram_stop(w, k):
    street(w, k, True)
    box(4, 2.6, 0.1, 6, 1.6, 0.18, CONCRETE, 0.01)
    for a in (4.4, 9.5):
        box(a, 3.9, 0.28, 0.08, 0.08, 2.4, STEEL)
    box(4.2, 2.8, 2.68, 5.6, 1.5, 0.08, GLASS)
    box(4.2, 2.8, 2.66, 5.6, 0.06, 0.12, paint('train line', 'c03830'))
    box(4.4, 3.98, 0.5, 5.1, 0.03, 1.9, GLASS)
    box(5.2, 3.5, 0.68, 2.6, 0.4, 0.05, OAK, 0.01)
    words('TOWER SQUARE', 7, 3.9, 2.25, 0.24, BLACK)
    lamp(7, 3.2, 2.6, 40 if parts.EVENING else 6, wide=2)
    place(5.8, 3.4, 'front', 0, seat=0.28)
    place(8.6, 3.0, 'hold', -1, seat=0.28)
    place(9.4, 3.0, 'stand', -1, seat=0.28)


def soil(w, k):
    box(-1, 0, -1, w + 2, 0.5, 9, textured('ground', '5a4836', '74604a',
                                           0.95, 1.6, bump=1.0))
    for _ in range(int(w * 5)):
        ball(random.uniform(0.3, w - 0.3), 0.02, random.uniform(0.2, 6.4),
             random.uniform(0.04, 0.16), textured(
                 'stone', '8c8474', 'a49c8c', 0.9, 6), random.uniform(.5, 1))


# The city far behind the tower: "k" 0 near, 1 far.
def skyline(w, k):
    random.seed(40 + k)
    x = -4.0
    while x < w + 4:
        a = random.uniform(3.5, 9)
        h = random.uniform(8, 30 - 12 * k) * (1.6 if random.random() < 0.15
                                              else 1)
        tone = random.choice([('8c98a8', 'a8aeb4'), ('a89c8c', 'b8b0a4'),
                              ('78889c', '8494a8'), ('9c9890', 'b0aca4')])
        if k:
            tone = ('9cb0c4', 'a8bccc')
        y = 30 + random.uniform(0, 8)
        box(x, y, -2, a, 5, h, textured('house ' + tone[0], *tone, 0.8, 2))
        lit = light('window lit', 'ffd090', 2.4)
        dark = material('window dark', rgb('4c5c70'), 0.2)
        for i in range(int(a / 1.1)):
            for j in range(int(h / 1.7)):
                on = parts.EVENING and random.random() < 0.36
                if on or not k:
                    box(x + 0.35 + i * 1.1, y - 0.04, j * 1.7 - 0.6, 0.6,
                        0.05, 1.0, lit if on else dark)
        x += a + random.uniform(-0.5, 1.5)


# name: what makes it, width in meters, floors, how many looks, and where it
# stands. "cut": the picture is see-through where nothing is.
ROOMS = [
    ('floor', plain_floor, 8, 1, 1),
    ('lobby', lobby, 8, 1, 2),
    ('empty', empty_room, 13, 1, 1),
    ('home-small', home_small, 7, 1, 3),
    ('home-medium', home_medium, 9, 1, 3),
    ('home-large', home_large, 13, 1, 3),
    ('office', office, 8, 1, 3),
    ('hotel-single', hotel_single, 4, 1, 2),
    ('hotel-double', hotel_double, 6, 1, 2),
    ('hotel-suite', hotel_suite, 10, 1, 1),
    ('fast-food', fast_food, 14, 1, 2),
    ('coffee-bar', coffee_bar, 9, 1, 2),
    ('restaurant', restaurant, 15, 1, 2),
    ('shop', shop, 8, 1, 3),
    ('cinema', cinema, 18, 2, 1),
    ('party-hall', party_hall, 18, 2, 1),
    ('housekeeping', housekeeping, 8, 1, 1),
    ('security', security, 8, 1, 1),
    ('medical', medical, 12, 1, 1),
    ('recycling', recycling, 12, 2, 1),
    ('parking', parking, 3, 1, 1),
    ('ramp', ramp, 9, 1, 1),
    ('metro', metro, 30, 2, 1),
    ('stairs', stairwell, 4, 1, 1),
    ('escalator', escalator, 7, 1, 1),
    ('shaft', shaft, 2, 1, 3),
    ('roof-garden', roof_garden, 10, 1, 1),
    ('crown', crown, 14, 2, 1),
    ('bridge', bridge, 8, 1, 1),
    ('cabin', cabin, 2, 1, 3),
    ('car', car_part, 3, 1, 4),
    ('train', train, 12, 1, 1),
    ('tram', tram, 12, 1, 1),
    ('street', street, 24, 2, 1),
    ('tram-stop', tram_stop, 14, 2, 1),
    ('soil', soil, 12, 2, 1),
    ('skyline', skyline, 96, 1, 2),
]
MESSY = ('hotel-single', 'hotel-double', 'hotel-suite')
CUT = ('roof-garden', 'crown', 'bridge', 'cabin', 'car', 'train', 'tram',
       'street', 'tram-stop', 'skyline')
# These look the same by day and in the evening.
ONE_TIME = ('housekeeping', 'recycling', 'parking', 'ramp', 'metro', 'cinema',
            'cabin', 'car', 'soil', 'train', 'stairs', 'shaft')
WIDE_SHAFT = 3	# the express lift


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    for l in list(bpy.data.lights):
        bpy.data.lights.remove(l)


def jobs():
    out = []
    for name, make, w, floors, looks in ROOMS:
        for k in range(looks):
            wide = WIDE_SHAFT if name in ('shaft', 'cabin') and k == 1 else w
            out.append(('%s-%d' % (name, k), name, make, wide, floors, (k,)))
        if name in MESSY:
            out.append(('%s-messy' % name, name, make, w, floors, (0, True)))
    return out


def setup_light():
    scene = bpy.context.scene
    world = scene.world = bpy.data.worlds.new('world')
    world.use_nodes = True
    b = world.node_tree.nodes['Background']
    b.inputs['Color'].default_value = (*rgb('8890a4' if parts.EVENING else
                                            'e0e8f0'), 1)
    b.inputs['Strength'].default_value = 0.3 if parts.EVENING else 1.0


def add_sun(k=2.6):
    sun = bpy.data.lights.new('sun', 'SUN')
    sun.energy, sun.angle, sun.color = k, 0.02, rgb('fff0d8')
    o = bpy.data.objects.new('sun', sun)
    o.rotation_euler = (math.radians(52), 0, math.radians(-32))
    bpy.context.scene.collection.objects.link(o)


def render(folder, samples, part, names):
    scene = bpy.context.scene
    setup_light()
    r, c = scene.render, scene.cycles
    r.engine = 'CYCLES'
    c.samples = samples
    c.use_adaptive_sampling = c.use_denoising = True
    c.max_bounces, c.diffuse_bounces, c.glossy_bounces = 6, 3, 2
    c.transparent_max_bounces = 12
    c.caustics_reflective = c.caustics_refractive = False
    c.sample_clamp_indirect = 4
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.view_settings.exposure = 0.75 if parts.EVENING else -0.2
    # A quick look: a third of the size
    r.resolution_percentage = 33 if 'DRAFT' in os.environ else 100
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    camera = bpy.data.cameras.new('camera')
    camera.type = 'ORTHO'
    camera.clip_end = 200
    which, of = part
    for i, (file, name, make, w, floors, args) in enumerate(jobs()):
        path = os.path.join(folder, '%s-%s.png' % (
            file, 'evening' if parts.EVENING else 'day'))
        if names and name not in names or i % of != which \
                or parts.EVENING and name in ONE_TIME or os.path.exists(path):
            continue
        start = time.time()
        clear()
        random.seed(file)
        make(w, *args)
        if not parts.EVENING:
            add_sun()
        dots = PIXELS if name != 'skyline' else 16
        high = 432 * floors if name != 'skyline' else 720
        r.resolution_x, r.resolution_y = w * dots, high
        r.film_transparent = name in CUT
        camera.ortho_scale = max(r.resolution_x, r.resolution_y) / dots
        o = bpy.data.objects.new('camera', camera)
        scene.collection.objects.link(o)
        middle = high / dots / 2 / math.cos(TILT) - (
            SLAB if name != 'skyline' else 0)
        o.location = (w / 2, -30 * math.cos(TILT), middle
                      + 30 * math.sin(TILT))
        if name == 'skyline':
            o.location = (w / 2, -30, 20)
        o.rotation_euler = (math.radians(90) - (
            TILT if name != 'skyline' else 0), 0, 0)
        scene.camera = o
        r.filepath = path
        bpy.ops.render.render(write_still=True)
        print('Made %s in %.0f s' % (path, time.time() - start), flush=True)


def write_places(path):
    lines = ['/*', ' * SPDX-FileCopyrightText: 2026 R5 Operating System '
             'Contributors', ' * SPDX-License-Identifier: MIT', ' *',
             ' * Where people can be in the rooms. Written by art/rooms.py.',
             ' */', '#ifndef PLACES_H', '#define PLACES_H', '', '',
             'enum Doing {', '\tkStand, kHold, kTalk, kWork, kBack, kSit, '
             'kFront', '};', '', '', '// x and y in meters from the left and '
             'the front of the room. "side": -1 left, 1', '// right, 0 to '
             'us, 2 away from us. What is below "low" is behind a counter.',
             'struct Place {', '\tfloat\tx;', '\tfloat\ty;', '\tDoing\tdoing;',
             '\tint\t\tside;', '\tfloat\tlow;', '\tbool\tstaff;',
             '\tfloat\tz;', '};', '', '']
    index = []
    for name, make, w, floors, looks in ROOMS:
        clear()
        PLACES.clear()
        random.seed(name)
        make(w, 0)
        if PLACES:
            what = ''.join(p.capitalize() for p in name.split('-'))
            lines.append('static const Place k%sPlaces[] = {' % what)
            for x, y, do, side, low, staff, seat in PLACES:
                lines.append('\t{ %gf, %gf, k%s, %d, %gf, %s, %gf },' % (
                    round(x, 2), round(y, 2), do.capitalize(), side, low,
                    'true' if staff else 'false', round(seat, 2)))
            lines[-1] = lines[-1][:-1]
            lines += ['};', '']
    text = '\n'.join(lines + ['', '#endif\t// PLACES_H', ''])
    # The compiler takes no "2f".
    import re
    text = re.sub(r'(?<![\w.])(-?\d+)f\b', r'\1.0f', text)
    with open(path, 'w', newline='\n') as f:
        f.write(text)


args = sys.argv[sys.argv.index('--') + 1:]
if args[0] == '--places':
    write_places(args[1])
else:
    parts.EVENING = args[1] == 'evening'
    a, b = args[3].split('/')
    render(args[0], int(args[2]), (int(a), int(b)), args[4:])
