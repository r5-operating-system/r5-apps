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
         art=('3c5a4c', 'c8c09c'), rug=('3a4a60', '58708c')),
    # A loft, a dark blue one, and one from the seventies
    dict(wall=BRICK, floor=CONCRETE, front='2c2e34', sofa=textured(
        'leather', '7a4a2c', '8c5838', 0.4, 6), pillow=LINEN, wood=WALNUT,
         art=('28282c', 'd8d0c0'), rug=('8c8478', 'a8a094')),
    dict(wall=textured('night blue', '2c405c', '364c6a', 0.9, 2),
         floor=PARQUET, front='d8c8a0', sofa=textured(
             'mustard', 'c0902c', 'd0a03c', 0.95, 40, bump=0.4),
         pillow=LINEN, wood=OAK, art=('d8a860', 'e8dcc4'),
         rug=('c0a878', 'd4c090')),
    dict(wall=wallpaper('retro', 'd8b878', 'c87838', 0.3),
         floor=textured('cork', 'a87850', 'b88860', 0.8, 30),
         front='6c8c4c', sofa=textured('olive', '6c7034', '7c8040', 0.95, 40,
                                       bump=0.4), pillow=RUST, wood=WALNUT,
         art=('c87838', '6c8c4c'), rug=('c05c28', 'e0a848'))]


# What makes a home someone's own, against the wall from "x" on
def own_things(x, k):
    if k % 6 == 1:
        # a record player
        box(x, DEEP - 0.5, 0.35, 1.1, 0.42, 0.4, WALNUT, 0.01)
        for a in (0.05, 1.0):
            box(x + a, DEEP - 0.45, 0, 0.05, 0.3, 0.35, WALNUT)
        round_(x + 0.35, DEEP - 0.3, 0.76, 0.16, 0.012, BLACK)
        box(x + 0.7, DEEP - 0.4, 0.75, 0.3, 0.25, 0.3, BLACK, 0.01)
    elif k % 6 == 3:
        # a bicycle on the wall
        for a in (0.0, 0.95):
            ring(x + 0.35 + a, DEEP - 0.14, 1.75, 0.3, BLACK)
        for a, b in (((0.35, 1.75), (0.8, 2.15)), ((0.8, 2.15), (1.15, 2.1)),
                     ((1.15, 2.1), (0.72, 1.72)), ((0.72, 1.72), (0.35, 1.75)),
                     ((0.72, 1.72), (0.8, 2.15)), ((1.15, 2.1), (1.3, 1.75))):
            bar((x + a[0], DEEP - 0.14, a[1]), (x + b[0], DEEP - 0.14, b[1]),
                0.02, RED)
    elif k % 6 == 4:
        # a telescope
        for a, b in ((-0.3, 0), (0.3, 0), (0, -0.3)):
            bar((x + 0.5 + a, 3.3 + b, 0), (x + 0.5, 3.3, 1.1), 0.018, OAK)
        bar((x + 0.15, 3.3, 0.95), (x + 0.95, 3.4, 1.5), 0.06, BRASS)
    elif k % 6 == 5:
        # an old television
        box(x, DEEP - 0.55, 0, 1.2, 0.45, 0.4, WALNUT, 0.02)
        box(x + 0.2, DEEP - 0.6, 0.42, 0.8, 0.5, 0.6, paint('tv', 'd86830'),
            0.06)
        box(x + 0.26, DEEP - 0.62, 0.5, 0.5, 0.03, 0.44, light(
            'tv screen', '90b8c8', 1.2), 0.04)
        for a in (0.05, -0.25):
            bar((x + 0.6, DEEP - 0.3, 1.0), (x + 0.6 + a, DEEP - 0.3, 1.4),
                0.008, STEEL)
    elif k % 6 == 2:
        cabinet(x, 1.1, 0.7, OAK, 2)
        ball(x + 0.55, DEEP - 0.3, 0.9, 0.17, light('paper lamp', 'fff0d0',
                                                    3))
        lamp(x + 0.55, DEEP - 0.5, 0.95, 8)
    else:
        plant(x + 0.5, 3.6, 0, 1.5)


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
    if k % 2:
        own_things(6.0, k) if k != 3 else plant(6.6, 3.6, 0, 1.6)
    else:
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
    if k == 3:
        own_things(6.4, 3)
    else:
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
    window(11.2, 0.25 if k < 3 else 1.1, 1.5, 2.4 if k < 3 else 1.3)
    if k >= 3:
        own_things(11.2, 5 if k == 3 else k)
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


OFFICES = [
    # wall, floor, wood, the name on the wall
    (PLASTER, CARPET, OAK, None),
    (BLUEGRAY, PARQUET, OAK, None),
    (textured('warm gray', 'b8ac9c', 'c4b8a8', 0.9, 2), CARPET, OAK, None),
    (textured('white wall', 'd0ccc4', 'dad6ce', 0.9, 2), CONCRETE, WHITE,
     'STUDIO'),
    (textured('law', '2c4438', '344c40', 0.8, 2), PARQUET, WALNUT, None),
    (BRICK, CONCRETE, OAK, 'HELLO'),
    (textured('drawing room', '8fa0a8', '9baab0', 0.9, 2), PARQUET, WHITE,
     None),
    (textured('news', '34404c', '3e4a58', 0.9, 2), CARPET, WALNUT, None)]


def office(w, k):
    wall, floor, wood, name = OFFICES[k]
    shell(w, wall, floor)
    window(0.5, 0.9, 2.6, 1.7)
    if k == 7:
        for i in range(4):
            screen(3.45 + (i % 2) * 0.95, DEEP - 0.12, 1.2 + (i // 2) * 0.6,
                   0.9, 0.54)
    else:
        window(3.6, 0.9, 1.6, 1.7)
    if k == 0:
        box(5.7, DEEP - 0.09, 0.95, 1.6, 0.04, 1.1, WHITE, 0.01)
        for i in range(12):
            box(5.85 + 0.33 * (i % 4), DEEP - 0.1, 1.75 - 0.27 * (i // 4),
                0.2, 0.01, 0.18, paint('note', ['f0d060', 'e88c70', '80b8d8',
                                                'a0c880'][i % 4]))
    elif k == 1:
        books(5.7, 1.7, 5, wood=WALNUT)
    elif k == 2:
        picture(5.8, 1.2, 1.4, 0.9, 'a8443a', 'e0c080')
        cabinet(5.7, 1.6, 0.8, OAK, 3)
    elif k == 3:
        for i, c in enumerate((('d84838', 'f0c040'), ('2c5a8c', 'e8e0d0'),
                               ('f0c040', '2c2e34'))):
            picture(5.6 + i * 0.62, 1.15, 0.54, 0.75, *c)
        sign(name, 6.5, 2.02, 0.26, 'ff9070', 5)
        cabinet(5.6, 1.8, 0.75, YELLOW, 3)
    elif k == 4:
        box(0.08, DEEP - 0.07, 0, w - 0.16, 0.05, 0.85, WALNUT)
        books(5.5, 2.2, 6, wood=WALNUT)
        rug(1.2, 1.2, 4.4, 1.9, '7c2c2c', 'a04c40')
    elif k == 5:
        sign(name, 6.4, 1.75, 0.5, '80ffc8', 7)
        for a, c in ((5.75, 'c03c34'), (6.9, '3c7a8c')):
            o = ball(a, 3.3, 0.3, 0.38, paint('bag', c), 0.8)
    elif k == 6:
        box(5.6, DEEP - 0.1, 1.0, 1.9, 0.05, 1.15, paint('plan', '2c5a94'))
        for i in range(5):
            box(5.8 + i * 0.3, DEEP - 0.11, 1.2 + 0.1 * (i % 3), 0.22, 0.01,
                0.5, paint('plan line', '7ca4d0'))
        cabinet(5.6, 1.9, 0.75, WHITE, 3)
        for i in range(5):
            box(5.7 + i * 0.34, DEEP - 0.42, 0.75, 0.2, 0.2,
                random.uniform(0.1, 0.34), LINEN)
    else:
        for i in range(3):
            round_(5.9 + i * 0.65, DEEP - 0.08, 1.75, 0.24, 0.03, WHITE,
                   turn=(math.radians(90), 0, 0))
            box(5.89 + i * 0.65, DEEP - 0.12, 1.75, 0.02, 0.01, 0.18, BLACK)
            box(5.89 + i * 0.65, DEEP - 0.12, 1.75, 0.12, 0.01, 0.02, BLACK)
        cabinet(5.6, 1.9, 0.9, WALNUT, 3)
    desk(1.3, 1, wood)
    desk(3.2, -1, wood)
    desk(6.0, 1, wood)
    plant(4.95, 3.4, 0, 1.4)
    if k in (4, 5):
        spots(w, 2.0, 42)
    else:
        strips(w)
    place(7.3, 1.3, 'talk', -1)


# wall, two colors of the cover, curtain, art
HOTELS = [
    (BLUEGRAY, ('4c6478', '5c7488'), LINEN, ('3c5a4c', 'c8c09c')),
    (textured('wine', '7c4844', '88524c', 0.9, 2), ('c8b48c', 'd8c49c'),
     LINEN, ('3c5a4c', 'c8c09c')),
    (wallpaper('stripes', 'd8ccb0', 'c0b08c', 0.25), ('8c3b34', '9c4a40'),
     RUST, ('a8443a', 'e0c080')),
    (textured('forest wall', '3c5448', '465e52', 0.9, 2),
     ('d8d0bc', 'e4dccc'), textured('moss', '6c7c4c', '7c8c58', 0.95, 30),
     ('c89a4c', 'e8dcc4')),
    (textured('rose wall', 'c8a49c', 'd2aea6', 0.9, 2),
     ('5c4468', '6c5478'), LINEN, ('7a5c8c', 'e8c8b8')),
    (WOOD_UP, ('2c405c', '3c506c'), LINEN, ('2c5a78', 'e8e0d0'))]


def hotel_single(w, k, messy=False):
    wall, cover, drape, art = HOTELS[k]
    shell(w, wall, CARPET if k < 5 else PARQUET)
    bed(0.55, 1.1, textured('duvet%d' % k, *cover, 0.95, 12, bump=0.6),
        WALNUT, messy)
    bedside(1.8)
    window(2.45, 0.8, 1.0, 1.7)
    curtain(2.2, 0.1, 0.25, 2.75, drape)
    curtain(3.5, 0.1, 0.25, 2.75, drape)
    picture(0.7, 1.5, 0.8, 0.55, *art)
    lamp(2, 2, HIGH - 0.05, 22, wide=0.8)
    place(3.0, 2.2, 'back', 2)
    place(2.4, 1.3, 'stand', -1)


def hotel_double(w, k, messy=False):
    wall, cover, drape, art = HOTELS[k]
    if k < 2:
        wall = [textured('dusk', '6c7c84', '788890', 0.9, 2), CREAM][k]
    shell(w, wall, CARPET if k != 5 else PARQUET)
    bed(1.0, 1.8, textured('duvet%d' % k, *cover, 0.95, 12, bump=0.6),
        WALNUT, messy)
    bedside(0.4)
    bedside(3.0)
    if k % 3 == 2:
        picture(1.15, 1.5, 0.7, 0.75, *art)
        picture(1.95, 1.5, 0.7, 0.75, *reversed(art))
    else:
        picture(1.35, 1.5, 1.1, 0.7, *art)
    window(4.0, 0.6, 1.3, 2.0)
    curtain(3.7, 0.1, 0.3, 2.75, drape)
    curtain(5.4, 0.1, 0.3, 2.75, drape)
    if k == 3:
        plant(3.72, 3.2, 0, 1.3)
    lamp(3, 2, HIGH - 0.05, 32, wide=0.8)
    place(4.5, 2.3, 'back', 2)
    place(3.6, 1.3, 'talk', 1)
    place(4.8, 1.3, 'stand', -1)


def hotel_suite(w, k, messy=False):
    wall, cover, drape, seat = [
        (textured('suite', '4c5c58', '586864', 0.9, 2), ('b89c6c', 'c8ac7c'),
         RUST, LINEN),
        (textured('royal', '6c2c38', '783440', 0.9, 2), ('d8c088', 'e4d098'),
         textured('gold cloth', 'b08838', 'c49c48', 0.6, 20), LINEN),
        (textured('white wall', 'd0ccc4', 'dad6ce', 0.9, 2),
         ('2c5a78', '3c6a88'), LINEN, FABRIC),
        (WOOD_UP, ('d8d0bc', 'e4dccc'), textured('moss', '6c7c4c', '7c8c58',
                                                 0.95, 30), LINEN)][k]
    shell(w, wall, PARQUET)
    bed(0.9, 2.0, textured('duvet s%d' % k, *cover, 0.95, 12, bump=0.6),
        WALNUT, messy)
    bedside(0.35)
    bedside(3.05)
    picture(1.2, 1.5, 1.4, 0.8, 'c89a4c', '3c5a4c')
    box(3.75, DEEP - 0.4, 0, 0.08, 0.4, HIGH, BRASS)
    window(4.3, 0.3, 2.4, 2.3)
    curtain(4.0, 0.1, 0.3, 2.8, drape)
    curtain(6.75, 0.1, 0.3, 2.8, drape)
    sofa(7.4, 2.8, 1.9, seat, RUST)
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


# the band and the seats, the wall, the light, the name, and what is on the
# menu: shape and two colors
FAST = [
    ('a83430', 'f2c040', 'ffcc60', 'QUICK BITE', 'bun', 'a8642c', 'd8a058'),
    ('2c6a8c', 'f0e4c8', '80d0f0', 'NOODLE BAR', 'bowl', 'e8e0d0', 'd8a048'),
    ('3c7a3c', 'f0e0c0', 'ff8060', 'SLICE', 'pizza', 'e0a040', 'c03c28'),
    ('d87828', '3c8c8c', 'ffe070', 'TACO TIME', 'taco', 'e8b848', '5c9c3c'),
    ('d86c8c', 'e8f0ec', 'ff90b0', 'SCOOP', 'ice', 'f0c8d0', 'a87850'),
    ('5c8c3c', 'e4ead0', 'b0f080', 'GREEN BOWL', 'bowl', '6c9c3c', 'd84838'),
    ('7c4c9c', 'f0e4f4', 'e0a0ff', 'RING', 'ring', 'e888b0', '6c4428'),
    ('c89030', '2c2e34', 'ffc850', 'CRISPY', 'bun', 'c88028', 'e8a840')]


# On a menu: "x" and "z" are its middle.
def dish(what, x, z, one, two, y=DEEP - 0.17):
    a = textured('dish ' + one, one, one, 0.6, 30)
    b = paint('dish', two)
    flat = (math.radians(90), 0, 0)
    if what == 'bun':
        ball(x, y, z + 0.03, 0.1, a, 0.6)
        round_(x, y - 0.0, z - 0.05, 0.1, 0.04, b)
        box(x - 0.09, y - 0.08, z - 0.09, 0.18, 0.1, 0.035, a, 0.01)
    elif what == 'bowl':
        round_(x, y, z - 0.09, 0.05, 0.11, WHITE, 0.12)
        for i in range(7):
            ball(x - 0.08 + 0.027 * i, y, z + 0.03 + 0.02 * (i % 2), 0.035,
                 a if i % 2 else b)
    elif what == 'pizza':
        round_(x, y, z - 0.01, 0.13, 0.02, a, turn=flat)
        round_(x, y - 0.014, z - 0.01, 0.105, 0.02, b, turn=flat)
        for i in range(5):
            ball(x + 0.06 * math.cos(i * 1.26), y - 0.03,
                 z + 0.06 * math.sin(i * 1.26), 0.02, a)
    elif what == 'taco':
        ball(x, y, z - 0.03, 0.12, a)
        for i in range(6):
            ball(x - 0.09 + 0.036 * i, y - 0.05, z + 0.08 - 0.012 * abs(
                i - 2.5), 0.03, b)
        box(x - 0.14, y - 0.12, z - 0.17, 0.28, 0.24, 0.1, BLACK)
    elif what == 'ice':
        round_(x, y, z - 0.13, 0.01, 0.16, paint('cone', 'c8924c'), 0.07)
        ball(x, y, z + 0.05, 0.08, a)
        ball(x, y, z + 0.13, 0.06, b)
    else:
        for i in range(12):
            ball(x + 0.075 * math.cos(i * 0.524), y,
                 z + 0.075 * math.sin(i * 0.524), 0.042, a if i % 3 else b)


def fast_food(w, k):
    one, two, neon, name, what, c, d = FAST[k]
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
            dish(what, 1.2 + i * 1.45 + j * 0.32, 2.0, c, d)
    for i in range(2):
        box(1.4 + i * 2, 2.4, 1.07, 0.4, 0.3, 0.3, BLACK, 0.02)
    if k in (4, 6):
        showcase(2.2, 0.9, one=c, two=d)
    box(3.1, 3.4, 0, 1.5, 0.6, 1.5, STEEL, 0.02)
    sign(name, 9.2, 1.96, 0.32, neon, 6)
    seats((6.6, 8.7, 10.8, 12.7), paint('seat', one), WHITE, 14)
    strips(w, 3.2, 36)
    place(1.7, 3.2, 'stand', 0, 1.07, True)
    place(3.6, 3.2, 'stand', 0, 1.07, True)
    place(1.7, 1.6, 'back', 2)
    place(3.6, 1.5, 'back', 2)


def coffee_bar(w, k):
    wall, seat, name = [
        (GREEN_TILE, RUST, 'MORNING LIGHT'),
        (tiles('blue tile', '2c4a6c', '1c3048', 0.14, 0.3, 0.15, 0.01, True,
               '345880'), RUST, 'BLUE CUP'),
        (BRICK, BLACK, 'THE BEAN'),
        (tiles('tea tile', 'd8d4c0', 'a8a490', 0.14, 0.15, 0.15, 0.01, True),
         paint('tea chair', '5c8c6c'), 'TEA HOUSE'),
        (tiles('red tile', '8c3028', '5c1c18', 0.14, 0.3, 0.15, 0.01, True,
               '983830'), WALNUT, 'RED KETTLE'),
        (textured('pink wall', 'dcb0a8', 'e4bab2', 0.9, 2),
         paint('mint chair', '78b0a0'), 'SWEET CORNER')][k]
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
    sign(name, 6.6, 1.98, 0.26)
    picture(4.6, 1.05, 0.7, 0.7, '7c3c30', 'e0c080')
    picture(6.1, 1.0, 1.0, 0.75, '2c5a78', 'd8a860')
    picture(7.9, 1.05, 0.7, 0.7, '3c5a4c', 'c8c09c')
    seats((5.5, 7.6), seat)
    for a in (0.9, 2.2, 3.5):
        pendant(a, 2.2, 1.95, 20, BRASS)
    fill(w / 2, 0, w, 22)
    place(1.95, 3.2, 'stand', 0, 1.07, True)
    place(2.9, 1.5, 'back', 2)
    place(3.8, 1.4, 'stand', -1)


def restaurant(w, k):
    wall, panel, cloth, seat, name = [
        (textured('wine dark', '5c2c2c', '683434', 0.8, 2), WALNUT, LINEN,
         WALNUT, None),
        (textured('forest', '2c4438', '344c40', 0.8, 2), WALNUT, LINEN,
         WALNUT, None),
        (textured('paper wall', 'd8ccb0', 'e0d4b8', 0.9, 2), OAK, OAK,
         BLACK, 'SAKURA'),
        (textured('terracotta', 'c88858', 'd49464', 0.9, 2), BRICK,
         checked('checked', 'c83c30', 'f0ece0', 0.11), OAK, 'TRATTORIA'),
        (textured('saffron', 'd08028', 'dc8c34', 0.9, 2),
         paint('purple panel', '5c2c58'), textured(
             'purple cloth', '6c3464', '783c70', 0.9, 20), BRASS, 'SAFFRON'),
        (textured('harbour', '2c5878', '346484', 0.9, 2), WHITE,
         checked('blue checked', '3c74a0', 'f0f0ec', 0.11), WHITE,
         'HARBOUR'),
        (BRICK, WALNUT, WALNUT, textured('leather', '7a4a2c', '8c5838', 0.4,
                                         6), 'EMBER'),
        (textured('white wall', 'd0ccc4', 'dad6ce', 0.9, 2), CONCRETE, BLACK,
         YELLOW, 'PLATE')][k]
    shell(w, wall, PARQUET)
    box(0.08, DEEP - 0.07, 0, w - 0.16, 0.05, 1.0, panel)
    box(0.08, DEEP - 0.08, 1.0, w - 0.16, 0.06, 0.05, BRASS)
    if name:
        sign(name, 6.5, 1.85, 0.42, 'ffe0a8', 5)
    if k == 2:
        for x in (1.0, 3.6, 9.4, 11.6):
            ball(x, 3.2, 2.0, 0.24, light('lantern', 'ff7848', 2.6), 1.15)
            round_(x, 3.2, 2.26, 0.09, 0.05, BLACK)
        window(2.0, 1.2, 1.2, 1.1)
        window(9.9, 1.2, 1.2, 1.1)
    elif k == 5:
        for x in (1.6, 3.4, 9.6, 11.2):
            round_(x, DEEP - 0.1, 1.75, 0.38, 0.05, BRASS,
                   turn=(math.radians(90), 0, 0))
            round_(x, DEEP - 0.14, 1.75, 0.3, 0.05, light(
                'porthole', '70b0d0', 1.2), turn=(math.radians(90), 0, 0))
    elif k == 6:
        for x in (1.4, 9.4):
            box(x, DEEP - 0.3, 1.05, 1.8, 0.3, 0.9, BLACK, 0.02)
            for i in range(9):
                ball(x + 0.2 + i * 0.17, DEEP - 0.33, 1.16 + 0.05 * (i % 3),
                     0.09, light('embers', 'ff6a20', 4), 1.3)
            lamp(x + 0.9, DEEP - 0.6, 1.4, 14, 'ff9050')
    elif k in (3, 4):
        for x in (1.4, 9.4):
            box(x, DEEP - 0.3, 1.3, 2.0, 0.26, 0.04, OAK)
            for i in range(11):
                round_(x + 0.12 + i * 0.175, DEEP - 0.17, 1.34, 0.05, 0.24,
                       material('bottle', rgb('1c4a30'), 0.1) if k == 3
                       else BRASS, 0.03)
    else:
        for i in range(5):
            x = 1.9 + i * 2.75
            if name and 4 < x < 9:
                continue
            picture(x, 1.35, 0.9, 0.95, *[
                ('c89a4c', '3c5a4c'), ('a8443a', 'e0c080'),
                ('2c5a78', 'd8a860')][i % 3])
    for i, x in enumerate((2.2, 5.1, 8.0, 10.9)):
        table(x - 0.5, 1.6, 1.0, 0.85, cloth)
        if k not in (2, 6, 7):
            box(x - 0.52, 1.58, 0.5, 1.04, 0.9, 0.25, cloth, 0.02)
        round_(x, 2.0, 0.75, 0.02, 0.2, BRASS)
        ball(x, 2.0, 0.98, 0.025, WARM)
        for a in (-0.28, 0.28):
            round_(x + a, 1.85, 0.75, 0.13, 0.015, WHITE)
        chair(x - 0.85, 2.05, 0, seat, 90)
        chair(x + 0.85, 2.05, 0, seat, -90)
        pendant(x, 2.0, 1.85, 22, BRASS if k != 7 else BLACK)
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


# A cupboard with things on its shelves; "thing" gets their place and number.
def shelves(x, w, rows, thing, every=0.3, wood=OAK, high=0.42, z=0.35):
    box(x, DEEP - 0.05, 0, w, 0.03, z + rows * high, wood)
    for r in range(rows + 1):
        box(x, DEEP - 0.42, z + r * high - 0.03, w, 0.38, 0.03, wood, 0.004)
    for a in (0, w - 0.04):
        box(x + a, DEEP - 0.42, 0, 0.04, 0.38, z + rows * high, wood)
    n = int((w - 0.1) / every)
    for r in range(rows):
        for i in range(n):
            thing(x + 0.05 + (i + 0.5) * (w - 0.1) / n, DEEP - 0.24,
                  z + r * high, r * n + i)


TOYS = ['d84838', 'f0b830', '3c8cc0', '5ca048', 'e888b0', '7c5ca8']


def shop_clothes(w):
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


def shop_books(w):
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


def shop_flowers(w):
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


def shop_bakery(w):
    shell(w, tiles('bakery tile', 'e8dcc4', 'b8a888', 0.2, 0.15, 0.15, 0.01,
                   True), PARQUET)
    crust = textured('crust', '8c5020', 'c8843c', 0.7, 14)

    def loaf(x, y, z, i):
        if i % 3 == 2:
            for a in (-0.06, 0.02, 0.1):
                o = bar((x + a, y, z), (x + a + 0.05, y, z + 0.36), 0.035,
                        crust)
        else:
            ball(x, y, z + 0.07, 0.12, crust, 0.65)
    shelves(0.4, 4.2, 4, loaf, 0.3)
    counter(0.5, 3.8, OAK, WHITE, 1.7, True)
    showcase(0.8, 3.2, 1.75)
    sign('GOLDEN CRUST', 6.2, 1.9, 0.3, 'ffe0a8', 5)
    round_table(6.6, 1.9)
    chair(5.95, 2.0, 0, OAK, 90)
    place(2.4, 2.9, 'stand', 0, 1.07, True)
    place(2.6, 1.0, 'back', 2)
    place(5.97, 1.95, 'sit', 1)


def shop_toys(w):
    shell(w, textured('sky wall', '88b8d4', '94c2dc', 0.9, 2),
          checked('toy floor', 'e8e4d8', 'd8b860', 0.5))

    def toy(x, y, z, i):
        c = paint('toy', TOYS[i * 5 % 6])
        if i % 4 == 0:
            ball(x, y, z + 0.12, 0.12, c)
        elif i % 4 == 1:
            for j in range(3):
                box(x - 0.08 + 0.02 * j, y - 0.06, z + j * 0.11, 0.14, 0.14,
                    0.1, paint('toy', TOYS[(i + j) % 6]), 0.01)
        elif i % 4 == 2:
            ball(x, y, z + 0.09, 0.09, textured('bear', 'a8743c', 'b8844c',
                                                0.95, 40))
            ball(x, y - 0.02, z + 0.23, 0.07, textured(
                'bear', 'a8743c', 'b8844c', 0.95, 40))
            for a in (-0.05, 0.05):
                ball(x + a, y - 0.02, z + 0.29, 0.027, textured(
                    'bear', 'a8743c', 'b8844c', 0.95, 40))
        else:
            box(x - 0.12, y - 0.05, z + 0.05, 0.24, 0.12, 0.09, c, 0.02)
            box(x - 0.05, y - 0.05, z + 0.13, 0.11, 0.12, 0.08, c, 0.02)
            for a in (-0.07, 0.07):
                round_(x + a, y - 0.06, z + 0.045, 0.045, 0.03, BLACK,
                       turn=(math.radians(90), 0, 0))
    shelves(0.4, 2.6, 5, toy, 0.31, WHITE)
    shelves(5.6, 2.0, 5, toy, 0.31, WHITE)
    # a small train on a table
    table(3.3, 1.6, 1.9, 0.9, OAK, 0.55)
    for i in range(4):
        box(3.5 + i * 0.4, 1.95, 0.6, 0.33, 0.16, 0.15 + 0.12 * (i == 0),
            paint('toy', TOYS[i]), 0.02)
    sign('TOY BOX', 4.3, 1.85, 0.36, 'ffe880', 5)
    place(2.0, 2.4, 'back', 2)
    place(3.0, 1.4, 'talk', 1)


def shop_music(w):
    shell(w, textured('plum', '4c3048', '583a54', 0.9, 2), PARQUET)
    for x in (0.4, 2.3):
        box(x, 2.6, 0, 1.7, 0.9, 0.75, WALNUT, 0.01)
        for r in range(2):
            for i in range(22):
                o = box(x + 0.08 + i * 0.072, 2.65 + r * 0.42, 0.72, 0.012,
                        0.34, 0.3, _cloth(['a8443a', '3a4660', 'c8bca4',
                                           'c89a4c', '7a5c8c', '2c2e34']
                                          [(i * 5 + r) % 6]))
    for i in range(4):
        x = 0.8 + i * 0.85
        round_(x, DEEP - 0.08, 1.75, 0.3, 0.02, BLACK,
               turn=(math.radians(90), 0, 0))
        round_(x, DEEP - 0.1, 1.75, 0.1, 0.02, paint('label', TOYS[i]),
               turn=(math.radians(90), 0, 0))
    for i in range(4):
        x = 5.4 + i * 0.6
        c = paint('guitar', ['a83430', 'c88c3c', '2c2e34', '3c7a8c'][i])
        ball(x, DEEP - 0.12, 1.15, 0.17, c)
        ball(x, DEEP - 0.12, 1.36, 0.13, c)
        box(x - 0.025, DEEP - 0.2, 1.4, 0.05, 0.03, 0.62, WALNUT)
        box(x - 0.04, DEEP - 0.2, 2.02, 0.08, 0.03, 0.14, BLACK)
    counter(5.4, 2.0, WALNUT, BLACK, 2.0)
    sign('VINYL', 4.55, 1.55, 0.3, 'ff90c0', 6)
    place(1.4, 2.0, 'back', 2)
    place(3.3, 1.9, 'back', 2)
    place(6.4, 2.95, 'stand', 0, 1.07, True)


def shop_electronics(w):
    shell(w, textured('white wall', 'd0ccc4', 'dad6ce', 0.9, 2), CONCRETE)
    box(0.08, DEEP - 0.05, 0.9, w - 0.16, 0.03, 1.55, paint('tech', '24405c'))
    for i in range(6):
        x = 0.5 + i * 1.2
        box(x, DEEP - 0.12, 1.15, 1.05, 0.04, 0.64, BLACK, 0.01)
        box(x + 0.03, DEEP - 0.13, 1.18, 0.99, 0.02, 0.58, light(
            'show %d' % (i % 3), ['58a0e0', 'e08850', '70c880'][i % 3], 1.5))
    for x in (0.8, 3.2, 5.6):
        table(x, 1.7, 1.7, 0.8, WHITE, 0.85)
        for i in range(4):
            o = box(x + 0.15 + i * 0.4, 1.9, 0.86, 0.26, 0.2, 0.015, BLACK,
                    0.004)
            box(x + 0.16 + i * 0.4, 2.1, 0.87, 0.24, 0.015, 0.17, light(
                'screen', '88b0d8', 0.8))
    sign('PIXEL', 4.0, 2.0, 0.34, 'a0e0ff', 6)
    place(1.6, 1.3, 'back', 2)
    place(4.3, 1.3, 'hold', 1)


def shop_hair(w):
    shell(w, textured('mint wall', 'a8ccc0', 'b2d4c8', 0.9, 2),
          checked('hair floor', '2c2e34', 'e4e4e0', 0.45))
    for i in range(3):
        x = 0.6 + i * 1.75
        box(x, DEEP - 0.08, 0.95, 1.2, 0.04, 1.2, BRASS, 0.02)
        box(x + 0.05, DEEP - 0.1, 1.0, 1.1, 0.03, 1.1, textured(
            'mirror', 'a8b4bc', 'b8c4cc', 0.04, 1))
        box(x, DEEP - 0.5, 0.82, 1.2, 0.42, 0.04, WHITE, 0.01)
        for j in range(5):
            round_(x + 0.15 + j * 0.2, DEEP - 0.25, 0.86, 0.035, 0.16,
                   paint('toy', TOYS[(i + j) % 6]))
        round_(x + 0.6, 2.7, 0, 0.24, 0.03, STEEL)
        round_(x + 0.6, 2.7, 0, 0.04, 0.42, STEEL)
        box(x + 0.32, 2.45, 0.42, 0.56, 0.52, 0.12, RED, 0.04)
        box(x + 0.32, 2.4, 0.5, 0.56, 0.1, 0.5, RED, 0.04)
        place(x + 1.15 if i != 1 else x + 0.05, 2.9, 'work',
              -1 if i != 1 else 1, 0, True)
    for i in range(2):
        chair(6.1 + i * 0.75, 3.3, 0, BLACK)
        place(6.1 + i * 0.75, 3.2, 'front', 0)
    sign('CURL', 6.5, 1.75, 0.45, 'ffb0d0', 6)


def shop_shoes(w):
    shell(w, CREAM, CARPET)

    def shoe(x, y, z, i):
        c = _cloth(['2c2e34', 'a8443a', '7a4a2c', 'e8dcc4', '3a4660'][i % 5])
        for a in (-0.06, 0.06):
            box(x + a - 0.045, y - 0.12, z, 0.08, 0.25, 0.05, c, 0.02)
            box(x + a - 0.045, y + 0.02, z + 0.03, 0.08, 0.11, 0.09, c, 0.02)
    shelves(0.4, 3.0, 6, shoe, 0.33, WALNUT, 0.33)
    shelves(5.3, 2.3, 6, shoe, 0.33, WALNUT, 0.33)
    box(3.6, 1.9, 0.2, 1.5, 0.5, 0.22, RUST, 0.05)
    for a in (3.7, 4.9):
        box(a, 2.0, 0, 0.06, 0.3, 0.2, BRASS)
    sign('SOLE', 4.35, 1.8, 0.4, 'fff0d8', 5)
    place(4.35, 2.05, 'front', 0)
    place(2.2, 2.3, 'back', 2)


def shop_fruit(w):
    shell(w, GREEN_TILE, tiles('market floor', 'b8a890', '887860', 0.5, 0.4,
                               0.4))
    for i in range(8):
        for r in range(3):
            x = 0.4 + i * 0.62
            b = box(x, 3.4 - r * 0.45, 0.85 - r * 0.25, 0.58, 0.42, 0.16,
                    OAK, 0.005)
            c = ['d84028', 'f0a020', '5ca030', 'f0d040', '8c3c68', 'd86820',
                 '3c7a2c', 'c0d040'][(i + r * 3) % 8]
            for a in range(5):
                for d in range(3):
                    ball(x + 0.08 + a * 0.105, 3.47 - r * 0.45 + d * 0.12,
                         1.03 - r * 0.25 + random.uniform(0, 0.03), 0.055,
                         paint('fruit', c))
    box(0.3, 2.7, 2.25, 5.2, 1.3, 0.05, checked('awning', '3c8c4c', 'f0ece0',
                                                0.3))
    counter(6.0, 1.6, OAK, OAK, 2.1, True)
    box(6.3, 2.3, 1.07, 0.4, 0.3, 0.25, STEEL, 0.02)
    sign('FRESH', 6.8, 1.85, 0.36, 'c8ff90', 5)
    place(6.9, 3.0, 'stand', 0, 1.07, True)
    place(1.8, 1.7, 'back', 2)
    place(4.0, 1.6, 'hold', -1)


def shop_care(w):
    shell(w, WHITE, tiles('med floor', 'd8dcd8', 'b0b8b4', 0.2, 0.6, 0.6))

    def pack(x, y, z, i):
        c = paint('pack', ['e8e8e4', '78c0a8', '80b0d8', 'f0c890', 'e0a0a8']
                  [i * 3 % 5])
        if i % 2:
            box(x - 0.07, y - 0.05, z, 0.14, 0.1, 0.24, c, 0.005)
        else:
            round_(x, y, z, 0.05, 0.2, c, 0.045)
            round_(x, y, z + 0.2, 0.03, 0.04, WHITE)
    shelves(0.4, 3.4, 6, pack, 0.2, WHITE, 0.33)
    counter(4.6, 2.6, paint('care', '3c9c7c'), WHITE)
    box(5.6, DEEP - 0.12, 1.55, 0.7, 0.06, 0.22, light('cross', '40e090', 5))
    box(5.84, DEEP - 0.12, 1.31, 0.22, 0.06, 0.7, light('cross', '40e090',
                                                       5))
    plant(7.5, 3.3, 0, 1.5)
    place(5.9, 3.2, 'stand', 0, 1.07, True)
    place(2.0, 2.4, 'back', 2)
    place(5.9, 1.5, 'back', 2)


def shop_bikes(w):
    shell(w, BRICK, CONCRETE)
    for i, (x, y, z) in enumerate(((0.9, 2.2, 0), (3.2, 2.5, 0),
                                   (1.2, 3.8, 1.35), (3.4, 3.8, 1.35))):
        c = paint('bike', ['3c8cc0', 'd84838', '3c7a4c', 'f0b830'][i])
        for a in (0.0, 1.05):
            ring(x + a, y, z + 0.34, 0.33, BLACK)
        for a, b in (((0, 0.34), (0.32, 0.82)), ((0.32, 0.82), (0.86, 0.78)),
                     ((0.86, 0.78), (0.45, 0.32)), ((0.45, 0.32), (0, 0.34)),
                     ((0.45, 0.32), (0.28, 0.95)), ((0.82, 0.98),
                                                    (1.05, 0.34))):
            bar((x + a[0], y, z + a[1]), (x + b[0], y, z + b[1]), 0.02, c)
        box(x + 0.16, y - 0.06, z + 0.95, 0.26, 0.12, 0.05, BLACK, 0.02)
        bar((x + 0.8, y - 0.22, z + 1.0), (x + 0.8, y + 0.22, z + 1.0),
            0.015, STEEL)
    table(5.6, 2.6, 1.9, 0.7, OAK, 0.85)
    for i in range(7):
        bar((5.7 + i * 0.26, DEEP - 0.08, 1.3), (5.7 + i * 0.26, DEEP - 0.08,
                                                 1.6), 0.018, STEEL)
    sign('PEDAL', 6.5, 1.9, 0.36, 'ffe070', 6)
    place(6.4, 2.2, 'back', 2, 0, True)
    place(2.7, 1.5, 'stand', -1)


def shop_jewels(w):
    shell(w, textured('velvet', '2c2c48', '363654', 0.95, 3), PARQUET)
    for x in (0.5, 3.0, 5.5):
        box(x, 2.3, 0, 2.0, 0.6, 0.85, WALNUT, 0.01)
        box(x, 2.3, 0.85, 2.0, 0.6, 0.3, GLASS)
        for i in range(8):
            c = [BRASS, STEEL][i % 2]
            ring(x + 0.2 + i * 0.23, 2.55, 0.96, 0.055, c, 0.012)
            ball(x + 0.2 + i * 0.23, 2.55, 1.025, 0.022, light(
                'gem', ['a0e0ff', 'ff80a0', '90ffb0'][i % 3], 3))
        lamp(x + 1, 2.5, 2.3, 26, 'fff4e8', 1.2, 0.3)
    for x in (0.9, 2.6, 5.4, 6.8):
        box(x, DEEP - 0.12, 1.3, 0.6, 0.08, 0.75, BRASS, 0.02)
        box(x + 0.05, DEEP - 0.14, 1.35, 0.5, 0.05, 0.65, LINEN)
        ring(x + 0.3, DEEP - 0.17, 1.68, 0.16, BRASS, 0.014)
    sign('GLEAM', 4.4, 1.75, 0.4, 'fff0c0', 6)
    place(4.0, 3.2, 'stand', 0, 0.9, True)
    place(4.1, 1.7, 'back', 2)


def shop_sweets(w):
    shell(w, wallpaper('candy', 'f4d0d8', 'f8f0ec', 0.3),
          checked('hair floor pink', 'e8a0b0', 'f4ece8', 0.45))

    def jar(x, y, z, i):
        c = paint('toy', TOYS[i * 5 % 6])
        round_(x, y, z, 0.11, 0.24, GLASS)
        for j in range(12):
            ball(x + random.uniform(-.06, .06), y + random.uniform(-.06, .06),
                 z + 0.04 + 0.013 * j, 0.035, c)
        round_(x, y, z + 0.24, 0.1, 0.03, WHITE)
    shelves(0.4, 4.4, 5, jar, 0.29, WHITE)
    counter(5.2, 2.2, paint('candy counter', 'd86c8c'), WHITE, 2.1)
    for i in range(6):
        bar((5.5 + i * 0.3, 2.4, 1.07), (5.5 + i * 0.3, 2.4, 1.32), 0.01,
            WHITE)
        ball(5.5 + i * 0.3, 2.4, 1.38, 0.075, paint('toy', TOYS[i]))
    sign('SWEETS', 6.4, 1.9, 0.36, 'ff80a8', 6)
    place(6.3, 3.0, 'stand', 0, 1.07, True)
    place(2.4, 2.2, 'back', 2)
    place(4.6, 1.5, 'hold', 1)


SHOPS = [shop_clothes, shop_books, shop_flowers, shop_bakery, shop_toys,
         shop_music, shop_electronics, shop_hair, shop_shoes, shop_fruit,
         shop_care, shop_bikes, shop_jewels, shop_sweets]


def shop(w, k):
    SHOPS[k](w)
    spots(w, 2.0, 40)
    if not any(p[5] for p in PLACES):
        place(7.2, 1.7, 'stand', -1, 0, True)


def pub(w, k):
    wall, panel, top, seat, name, tone = [
        (textured('pub red', '6c2c28', '783430', 0.8, 2), WALNUT, WALNUT,
         RUST, 'THE LIFT', 'ffd890'),
        (textured('harbour', '2c5878', '346484', 0.9, 2), OAK, OAK, WHITE,
         'OLD ANCHOR', 'a0e0ff'),
        (textured('midnight', '1c2440', '24304c', 0.9, 2), BLACK, STEEL,
         paint('violet', '7c4cb0'), 'MOONLIGHT', 'd080ff'),
        (BRICK, WALNUT, WALNUT, RED, 'JAZZ CELLAR', 'ffb060'),
        (textured('pitch', '2c5434', '34603c', 0.9, 2), OAK, OAK, BLACK,
         'THIRD HALF', 'ffffff'),
        (textured('wine wall', '4c2434', '582c3e', 0.9, 2), OAK, WALNUT,
         LINEN, 'WINE ROOM', 'ffc8a0')][k]
    shell(w, wall, PARQUET)
    box(0.08, DEEP - 0.07, 0, w - 0.16, 0.05, 0.95, panel)
    # behind the bar
    colors = [material('bottle', rgb('1c4a30'), 0.1), BRASS, RUST,
              material('blue bottle', rgb('24508c'), 0.1),
              material('clear bottle', rgb('c8d8d8'), 0.05)]
    for r in range(3):
        z = 1.2 + r * 0.38
        box(0.5, DEEP - 0.3, z, 4.6, 0.24, 0.03, panel)
        box(0.5, DEEP - 0.08, z + 0.04, 4.6, 0.02, 0.03, light(
            'bar line ' + tone, tone, 2.2))
        for i in range(24):
            h = random.uniform(0.16, 0.25)
            x = 0.62 + i * 0.19
            round_(x, DEEP - 0.18, z + 0.03, 0.036, h, colors[(i * 3 + r) % 5])
            round_(x, DEEP - 0.18, z + 0.03 + h, 0.013, 0.07, BLACK)
    counter(0.4, 4.9, panel, top, 2.3)
    bar((0.5, 2.15, 0.2), (5.2, 2.15, 0.2), 0.025, BRASS)
    for i in range(4):
        x = 2.2 + i * 0.13
        round_(x, 2.6, 1.07, 0.018, 0.3, BRASS)
        box(x - 0.02, 2.58, 1.34, 0.04, 0.04, 0.12, [BLACK, RED, YELLOW,
                                                     WHITE][i])
    for i in range(5):
        x = 0.9 + i * 1.0
        round_(x, 1.75, 0.72, 0.18, 0.07, seat)
        round_(x, 1.75, 0, 0.025, 0.72, STEEL)
        round_(x, 1.75, 0, 0.2, 0.02, STEEL)
        if i in (0, 2, 3):
            place(x, 1.72, 'sit', 1 if i != 3 else -1, 0, seat=0.32)
        pendant(x, 2.4, 1.95, 13, BRASS)
    seats((6.9, 9.2), seat, top, 14)
    if k == 3:
        # a piano
        box(10.3, 3.2, 0, 1.4, 0.7, 1.2, BLACK, 0.02)
        box(10.35, 2.95, 0.68, 1.3, 0.28, 0.06, WHITE)
        round_(11.0, 2.4, 0, 0.18, 0.48, BLACK)
        place(11.0, 2.35, 'back', 2, 0, True)
    elif k == 4:
        screen(9.9, DEEP - 0.12, 1.2, 1.7, 1.0)
        box(9.95, DEEP - 0.14, 1.25, 1.6, 0.01, 0.9, light('grass', '58b050',
                                                          1.3))
        place(10.6, 1.8, 'back', 2)
        place(11.3, 1.6, 'back', 2)
    elif k in (0, 1):
        round_(10.8, DEEP - 0.12, 1.7, 0.36, 0.05, BLACK,
               turn=(math.radians(90), 0, 0))
        for r, c in ((0.3, LINEN), (0.2, RED), (0.1, LEAF), (0.04, RED)):
            round_(10.8, DEEP - 0.15 - 0.01 * (0.3 - r) * 10, 1.7, r, 0.03, c,
                   turn=(math.radians(90), 0, 0))
        lamp(10.8, 3.4, 2.3, 10)
        place(10.4, 1.6, 'hold', 1)
    else:
        sofa(10.0, 2.85, 1.7, seat, LINEN)
        place(10.9, 3.05, 'front', 0, seat=0.02)
    sign(name, 7.95, 1.85, 0.36, tone, 7)
    fill(w / 2, 0, w, 20)
    lamp(8, 2, HIGH - 0.05, 20, 'ffc890', 3)
    place(1.6, 3.2, 'stand', 0, 1.07, True)
    place(3.9, 3.2, 'hold', 0, 1.07, True)
    place(5.9, 1.3, 'talk', -1)


def cinema(w, k):
    wall, seat, name = [
        (textured('cinema', '4c1c24', '58242c', 0.95, 2), RED, 'LUMEN'),
        (textured('cinema blue', '1c2c4c', '24365a', 0.95, 2),
         paint('blue seat', '2c5a9c'), 'ORBIT'),
        (textured('cinema green', '1c3c34', '24483e', 0.95, 2),
         paint('gold seat', 'b88830'), 'PALACE')][k]
    shell(w, wall, textured('red carpet', '5c1820', '702028', 0.98, 80,
                            bump=0.6), 2)
    high = HIGH + STEP
    box(0.3, 3.7, 1.5, 0.3, 0.4, 4.2, RUST)
    # The screen stands at the left, turned a little to us.
    s = box(0, 0, 0, 0.1, 3.4, 3.3, light('film%d' % k, ['b8d4f0', 'f0b080',
                                                    '90e0b0'][k], 2.2))
    s.location = (1.5, 0.6, 2.0)
    s.rotation_euler = (0, 0, math.radians(14))
    # What is on: mountains, a city at sunset, a wood
    for i in range(9):
        y = 0.75 + i * 0.36
        h = [0.5 + 1.1 * abs(math.sin(i * 1.1)),
             0.4 + 1.7 * ((i * 5) % 7) / 7, 1.2 + 0.7 * ((i * 3) % 5) / 5][k]
        b = box(0, 0, 0, 0.02, 0.34, h, material(
            'shape%d' % k, rgb(['4c6c94', '5c2c3c', '1c5038'][k]), 1))
        b.location = (1.62 - (y - 0.6) * math.sin(math.radians(14)),
                      0.6 + (y - 0.6) * math.cos(math.radians(14)), 2.0)
        b.rotation_euler = (0, 0, math.radians(14))
    lamp(3.2, 2.0, 5.2, 60, 'a8c8f0', 2.0)
    for r in range(6):
        x, z = 5.4 + r * 1.75, r * 0.42
        box(x - 0.5, 0.2, 0, 1.76 if r < 5 else 6, DEEP - 0.2, z + 0.01,
            DARK)
        box(x - 0.52, 0.18, z - 0.02, 0.03, DEEP - 0.3, 0.03, WARM)
        for y in (1.0, 1.9, 2.8):
            box(x - 0.1, y, z + 0.38, 0.5, 0.6, 0.12, seat, 0.04)
            b = box(x + 0.34, y, z + 0.4, 0.14, 0.6, 0.68, seat, 0.05)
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
    sign(name, 12.0, 5.0, 0.6, 'ffb0a0', 5)
    fill(10, STEP, 18, 26, 'ffc8b0')


def party_hall(w, k):
    wall, drape, cloth = [
        (textured('hall', 'c8b898', 'd4c4a4', 0.9, 2), RED, LINEN),
        (textured('night blue', '2c405c', '364c6a', 0.9, 2), LINEN,
         textured('gold cloth', 'b08838', 'c49c48', 0.6, 20)),
        (textured('rose wall', 'c8a49c', 'd2aea6', 0.9, 2),
         paint('green drape', '3c6c58'), WHITE)][k]
    shell(w, wall, PARQUET, 2)
    high = HIGH + STEP
    for i in range(5):
        x = 0.8 + i * 4
        box(x, DEEP - 0.25, 0, 0.45, 0.2, high, WHITE, 0.02)
        if i < 4:
            box(x + 1.1, DEEP - 0.06, 1.0, 2.2, 0.04, 4.0,
                textured('mirror hall', '8c7c5c', 'a8987c', 0.15, 1))
            curtain(x + 0.75, 0.6, 0.4, 4.6, drape)
            curtain(x + 3.2, 0.6, 0.4, 4.6, drape)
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
        round_(x, 2.0, 0.1, 0.8, 0.66, cloth)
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


# Over the lobby, which is higher here: a walk along the wall with a rail of
# glass.
def gallery(w, k):
    shell(w, PLASTER, TERRAZZO, walls=False)
    for i in range(int(w / 0.25)):
        if i % 16 < 7:
            box(i * 0.25, DEEP - 0.1, 0, 0.18, 0.06, HIGH, WOOD_UP, 0.006)
    # Where the lobby below is open
    box(-1, 0.1, 0.0, w + 2, 1.55, 0.02, DARK)
    box(-1, 1.62, 0, w + 2, 0.03, 1.0, GLASS)
    bar((-1, 1.63, 1.02), (w + 1, 1.63, 1.02), 0.025, BRASS)
    for i in range(5):
        round_(i * 2.0, 1.63, 0, 0.02, 1.0, STEEL)
    for i in range(2):
        x = 2 + i * 4
        bar((x, 0.9, HIGH), (x, 0.9, 1.7), 0.012, BLACK)
        for a, z in ((-0.45, 1.75), (0.0, 1.5), (0.45, 1.75)):
            ball(x + a, 0.9, z, 0.17, WARM)
        bar((x - 0.45, 0.9, 1.75), (x + 0.45, 0.9, 1.75), 0.015, BRASS)
        lamp(x, 0.6, 1.4, 60, 'ffdcae', 0.6)
    spots(w, 2.8, 30)


# Someone who comes over the roofs once a year
def sleigh(w, k):
    red = material('sleigh', rgb('a82c28'), 0.3, Coat_Weight=0.6)
    for y in (1.0, 1.9):
        bar((0.6, y, 0.5), (3.4, y, 0.5), 0.05, BRASS)
        bar((3.4, y, 0.5), (3.9, y, 0.95), 0.05, BRASS)
        for x in (1.1, 2.8):
            bar((x, y, 0.5), (x, y, 0.85), 0.04, BRASS)
    box(0.7, 0.95, 0.85, 2.6, 1.0, 0.75, red, 0.2)
    box(0.6, 0.95, 1.3, 0.5, 1.0, 0.8, red, 0.2)
    box(0.75, 0.93, 1.5, 2.5, 1.04, 0.07, BRASS, 0.02)
    ball(1.35, 1.45, 1.9, 0.5, SOIL, 1.1)
    # In a red coat, and the light at the front
    ball(2.35, 1.4, 1.75, 0.36, red, 1.3)
    ball(2.35, 1.35, 2.28, 0.16, paint('face', 'dcae90'))
    ball(2.38, 1.27, 2.17, 0.15, WHITE)
    round_(2.33, 1.35, 2.36, 0.17, 0.07, WHITE)
    round_(2.31, 1.35, 2.43, 0.12, 0.2, red)
    ball(2.2, 1.35, 2.68, 0.06, WHITE)
    fur = paint('fur', '7a5638')
    for x in (5.4, 7.6):
        ball(x, 1.4, 1.55, 0.55, fur, 0.62)
        ball(x - 0.45, 1.4, 1.52, 0.33, fur)
        bar((x + 0.4, 1.4, 1.7), (x + 0.75, 1.4, 2.15), 0.13, fur)
        ball(x + 0.86, 1.4, 2.2, 0.17, fur, 0.85)
        ball(x + 1.04, 1.38, 2.15, 0.08, fur)
        for y in (1.25, 1.55):
            bar((x + 0.76, y, 2.32), (x + 0.6, y, 2.75), 0.022, OAK)
            bar((x + 0.68, y, 2.53), (x + 0.86, y, 2.78), 0.018, OAK)
            bar((x + 0.35, y, 1.3), (x + 0.75, y, 0.95), 0.06, fur)
            bar((x + 0.75, y, 0.95), (x + 0.6, y, 0.6), 0.045, fur)
            bar((x - 0.45, y, 1.3), (x - 0.8, y, 1.0), 0.06, fur)
            bar((x - 0.8, y, 1.0), (x - 1.05, y, 0.75), 0.045, fur)
    ball(8.75, 1.36, 2.14, 0.055, light('nose', 'ff3020', 9))
    bar((3.3, 1.2, 1.6), (7.9, 1.2, 1.75), 0.012, WALNUT)
    lamp(2.5, -1.5, 4, 120, 'fff0dc', 2).rotation_euler = (
        math.radians(35), 0, 0)
    lamp(7, -1.5, 4, 120, 'fff0dc', 2).rotation_euler = (
        math.radians(35), 0, 0)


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


# #pragma mark - under the street


# A flat shape of points (x, z), upright, as the fin of a fish
def flat(points, y, deep, mat):
    n = len(points)
    v = [(x, y, z) for x, z in points] + [(x, y + deep, z) for x, z in points]
    f = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
    f += [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    mesh = bpy.data.meshes.new('flat')
    mesh.from_pydata(v, [], f)
    o = bpy.data.objects.new('flat', mesh)
    bpy.context.scene.collection.objects.link(o)
    return finish(o, mat, 0)


def poster(x, z, w, h, one, two, y=DEEP):
    box(x - 0.05, y - 0.09, z - 0.05, w + 0.1, 0.07, h + 0.1, STEEL, 0.01)
    box(x, y - 0.1, z, w, 0.02, h, light('poster ' + one, one, 1.1))
    ball(x + w * 0.5, y - 0.1, z + h * 0.62, w * 0.27,
         light('poster ' + two, two, 1.1)).scale = (1, 0.08, 1)
    for i, part in enumerate((0.7, 0.5)):
        box(x + w * (1 - part) / 2, y - 0.115, z + h * (0.2 - i * 0.09),
            w * part, 0.01, h * 0.045, WHITE)


def bench(x, y, wide=1.8, legs=BLACK):
    box(x, y, 0.42, wide, 0.4, 0.06, OAK, 0.01)
    for a in (0.12, wide - 0.22):
        box(x + a, y + 0.05, 0, 0.1, 0.3, 0.42, legs)


def station_hall(w, k):
    wall, one, two, booth = (
        (METRO_TILE, '1e7a68', 'd8803c', '2c5a8c'),
        (tiles('hall blue', '4c7ca0', '30506c', 0.16, 0.3, 0.15, 0.01, True,
               '5888ac'), 'f0f0ea', 'f2b800', '9a4a30'))[k]
    shell(w, wall, TERRAZZO, slab=CONCRETE, walls=False)
    box(-1, DEEP - 0.045, 2.16, w + 2, 0.03, 0.1, paint('line' + one, one))
    box(-1, DEEP - 0.045, 2.03, w + 2, 0.03, 0.1, paint('line' + two, two))
    for x in (7.2, 22.8):       # departures
        box(x - 1.75, 3.0, 1.72, 3.5, 0.1, 0.72, BLACK, 0.02)
        for r, t in enumerate(('1  CITY CENTER   2', '2  HARBOR        4')):
            words(t, x, 2.98, 2.15 - r * 0.29, 0.2, light('board', 'ffc040',
                                                          5))
        for a in (-1.4, 1.4):
            bar((x + a, 3.05, 2.4), (x + a, 3.05, HIGH), 0.015, STEEL)
    for i in range(5):          # gates
        x = 12.65 + i * 1.1
        box(x, 2.0, 0, 0.28, 1.2, 1.0, STEEL, 0.03)
        box(x + 0.04, 1.98, 0.7, 0.2, 0.02, 0.12, light('go', '40e080', 6))
        if i < 4:
            for a in (0.3, 0.72):
                box(x + a, 2.5, 0.15, 0.36, 0.03, 0.75, GLASS)
    words('PLATFORMS', w / 2, DEEP - 0.08, 1.62, 0.3, BLACK if k == 0
          else WHITE)
    box(1.0, 3.2, 0, 2.6, 0.7, 1.95, paint('tickets' + booth, booth), 0.03)
    words('TICKETS', 2.3, 3.18, 1.62, 0.24, WHITE)
    for i in range(3):
        x = 1.15 + i * 0.82
        box(x, 3.18, 0.98, 0.62, 0.03, 0.46, light('screen', '9cd0f0', 1.6))
        box(x + 0.16, 3.17, 0.78, 0.3, 0.03, 0.06, BLACK)
    place(1.7, 2.3, 'back', 2)
    counter(26.2, 2.4, WALNUT)
    box(26.2, 3.45, 1.3, 2.4, 0.4, 0.05, OAK)
    for i in range(9):
        c = ('c84830', 'f0c040', '4c8c5c', '3c7a9c')[i % 4]
        box(26.3 + i * 0.25, 3.5, 1.35, 0.17, 0.2, 0.2 + i % 3 * 0.05,
            paint('goods' + c, c), 0.01)
    words('KIOSK', 27.4, DEEP - 0.08, 1.78, 0.26, BLACK if k == 0 else WHITE)
    place(27.4, 2.8, 'stand', 0, 1.0, True)
    place(25.6, 1.4, 'hold', 1)
    for x in (9.5, 20.5):
        bench(x - 0.9, 3.0, legs=STEEL)
        place(x - 0.35, 2.95, 'front', 0)
    for x in (11.4, 18.8):
        plant(x, 3.5, 0, 1.6)
    posters = (('d8d0b8', 'c84830'), ('2c5a7c', 'f0c040'), ('e8b070',
                                                            '2c6a5c'))
    for i, x in enumerate((4.6, 20.0, 24.9)):
        poster(x, 0.75, 0.75, 1.05, *posters[(i + k) % 3])
    strips(w, 3, 60)
    fill(w / 2, 0, w, 60, 'f0f4ff')


def archive(w, k):
    wall, colors = (
        (PLASTER, ('a87c4c', '8c6a44', '4c6a80', '9a4a30', 'c0a070')),
        (BLUEGRAY, ('5c7c5c', '7c9474', 'c0a870', '4c5c70', '8c4c3c')))[k]
    shell(w, wall, tiles('archive floor', '8c8478', '6c6458', 0.4, 0.4, 0.4))
    left, desk = ((0.35, 7.5), (2.75, 0.45))[k]
    for u in range(4):
        x = left + u * 1.75
        for a in (0, 1.55):
            box(x + a, DEEP - 0.75, 0, 0.06, 0.6, 2.75, STEEL)
        for r in range(5):
            z = 0.12 + r * 0.53
            box(x, DEEP - 0.75, z, 1.6, 0.6, 0.04, STEEL)
            for i in range(4):
                if random.random() < 0.88:
                    c = colors[(i * 3 + r + u) % 5]
                    box(x + 0.1 + i * 0.36, DEEP - 0.74, z + 0.04, 0.32,
                        0.5, random.choice((0.26, 0.34, 0.4)),
                        paint('file' + c, c), 0.01)
                    box(x + 0.19 + i * 0.36, DEEP - 0.75, z + 0.14, 0.14,
                        0.01, 0.08, WHITE)
    table(desk, 1.9, 1.9, 0.8)
    round_(desk + 1.5, 2.3, 0.74, 0.02, 0.4, BRASS)
    round_(desk + 1.5, 2.3, 1.1, 0.16, 0.14, paint('green shade', '2c6a4c'),
           0.09)
    lamp(desk + 1.5, 2.25, 1.08, 14, wide=0.2)
    for i in range(4):
        box(desk + 0.3, 2.1, 0.75 + i * 0.05, 0.4, 0.3, 0.045, LINEN)
    picture(desk + 0.2, 1.15, 1.5, 0.95, 'c8b890', '7c8c6c')
    # A stool with steps, to reach what is high up
    x = left + 2.9
    box(x, 2.5, 0, 0.5, 0.55, 0.22, WALNUT, 0.01)
    box(x, 2.77, 0.22, 0.5, 0.28, 0.22, WALNUT, 0.01)
    place(desk + 0.95, 1.55, 'back', 2, 0, True)
    strips(w, 2.5, 40)
    fill(w / 2, 0, w, 22)


def wine_cellar(w, k):
    wall = (BRICK, textured('cellar stone', '8c8272', 'b0a48e', 0.9, 2.2,
                            bump=0.6))[k]
    shell(w, wall, tiles('cellar floor', '7c5c44', '4c3828', 0.6, 0.5, 0.3,
                         two='6c4c38'))
    side = (math.radians(90), 0, 0)
    casks, racks, seat = ((0.35, 4.5, 8.95), (5.75, 0.45, 4.75))[k]
    for x, z in ((0.55, 0.62), (1.75, 0.62), (2.95, 0.62), (1.15, 1.62),
                 (2.35, 1.62)):
        x += casks
        round_(x, 3.2, z - 0.55, 0.56, 1.1, WALNUT, turn=side)
        round_(x, 2.63, z - 0.02, 0.5, 0.04, OAK, turn=side)
        for r in (0.56, 0.5):
            ring(x, 2.64, z, r, BLACK, 0.018)
        round_(x, 2.58, z - 0.32, 0.03, 0.08, BRASS, turn=side)
    for u in range(2):
        x = racks + u * 1.75
        box(x, DEEP - 0.5, 0, 1.65, 0.45, 2.4, OAK, 0.01)
        for r in range(7):
            for i in range(7):
                a, z = x + 0.17 + i * 0.22, 0.17 + r * 0.32
                round_(a, DEEP - 0.51, z - 0.02, 0.095, 0.03, BLACK,
                       turn=side)
                if random.random() < 0.9:
                    c = ('3c6a44', '7c2434', 'a88840')[(i + r) % 3]
                    round_(a, DEEP - 0.6, z - 0.1, 0.062, 0.2,
                           paint('bottle' + c, c), turn=side)
    round_table(seat, 2.0, 0.42, OAK, 1.0)
    for a, c in ((-0.2, '3c6a44'), (0.2, '7c2434')):
        round_(seat + a, 2.0, 1.0, 0.035, 0.2, paint('bottle' + c, c))
        round_(seat + a, 2.0, 1.2, 0.034, 0.1, paint('bottle' + c, c), 0.014)
    for a in (-0.05, 0.06):
        round_(seat + a, 1.85, 1.0, 0.014, 0.1, GLASS)
        round_(seat + a, 1.85, 1.1, 0.03, 0.09, GLASS, 0.035)
    place(seat - 0.6, 1.7, 'hold', 1, 0, True)
    for x in (casks + 1.75, racks + 1.7, seat):
        pendant(x, 1.9, 2.05, 60, BRASS)
    fill(w / 2, 0, w, 26)


def machine_room(w, k):
    shell(w, CONCRETE, DARK)
    boiler = paint('boiler', 'c84830')
    for i in range(2):
        x = 1.2 + i * 2.0
        round_(x, 3.0, 0.2, 0.78, 1.75, boiler)
        ball(x, 3.0, 1.95, 0.78, boiler, 0.3)
        box(x - 0.28, 2.18, 0.55, 0.56, 0.08, 0.5, BLACK, 0.02)
        box(x - 0.2, 2.16, 0.63, 0.4, 0.02, 0.3, light('fire', 'ff8a30', 6))
        round_(x, 2.2, 1.35, 0.15, 0.05, WHITE,
               turn=(math.radians(90), 0, 0))
        bar((x, 2.16, 1.37), (x + 0.07, 2.16, 1.45), 0.012, RED)
    for y, z, c in ((3.95, 2.28, '2c6a9c'), (3.8, 2.08, 'c8a030'),
                    (4.0, 1.88, '4c8c5c')):
        bar((-0.5, y, z), (w + 0.5, y, z), 0.08, paint('p' + c, c))
    for x in (5.2, 6.4):
        bar((x, 3.7, 0), (x, 3.7, 2.8), 0.08, paint('p2c6a9c', '2c6a9c'))
        ring(x, 3.5, 1.2, 0.2, RED)
        bar((x - 0.2, 3.5, 1.2), (x + 0.2, 3.5, 1.2), 0.016, RED)
    box(7.6, 3.2, 0, 3.8, 0.8, 1.95, paint('cabinet', '7c8c94'), 0.03)
    for i in range(3):
        x = 7.75 + i * 1.22
        box(x, 3.18, 0.15, 1.05, 0.02, 1.68, paint('door', '98a8b0'), 0.01)
        for j in range(4):
            box(x + 0.15 + j * 0.2, 3.16, 1.5, 0.1, 0.02, 0.1, light(
                'l%d' % (j % 3), ('40e080', 'ffc040', '60b0ff')[j % 3], 6))
        for j in range(5):
            box(x + 0.2, 3.165, 0.3 + j * 0.08, 0.65, 0.01, 0.025, BLACK)
    # The mechanic's box
    box(6.7, 2.0, 0, 0.62, 0.32, 0.28, RED, 0.02)
    bar((6.8, 2.16, 0.36), (7.22, 2.16, 0.36), 0.014, STEEL)
    place(9.4, 2.4, 'back', 2, 0, True)
    place(6.1, 2.6, 'work', -1, 0, True)
    strips(w, 3, 46)
    fill(w / 2, 0, w, 26)


def storage_boxes(w, k):
    shell(w, CONCRETE, tiles('store floor', '94948c', '6c6c64', 0.4, 0.5, 0.5))
    c = ('d8803c', '3c78a8', '4c9068')[k]
    for i in range(3):
        x = 0.3 + i * 2.55
        box(x, DEEP - 0.3, 0, 2.3, 0.2, 2.12, WHITE, 0.01)
        if i != (1, 2, 0)[k]:
            for r in range(13):
                box(x + 0.1, DEEP - 0.34, r * 0.145, 2.1, 0.06, 0.13,
                    paint('roll' + c, c), 0.02)
            box(x + 1.0, DEEP - 0.38, 0.2, 0.3, 0.05, 0.04, STEEL)
        else:
            box(x + 0.1, DEEP - 0.33, 0, 2.1, 0.03, 1.9, BLACK)
            for r, (a, b, h, m) in enumerate(((0.2, 0.7, 0.6, 'a87c4c'),
                    (0.95, 0.6, 0.45, '8c6a44'), (0.3, 0.5, 0.4, 'c0a070'))):
                box(x + a, DEEP - 0.8, 0.6 if r == 2 else 0, b, 0.5, h,
                    paint('box' + m, m), 0.01)
            for a in (1.1, 1.75):    # a bicycle
                ring(x + a, DEEP - 1.0, 0.33, 0.31, BLACK, 0.02)
            red = paint('bicycle', ('b83028', 'e0b030', 'c84870')[k])
            for a, b in (((1.1, .33), (1.32, .72)), ((1.32, .72), (1.68, .72)),
                         ((1.42, .33), (1.32, .8)), ((1.42, .33), (1.68, .72)),
                         ((1.1, .33), (1.42, .33)), ((1.75, .33), (1.66, .9))):
                bar((x + a[0], DEEP - 1.0, a[1]), (x + b[0], DEEP - 1.0, b[1]),
                    0.018, red)
            box(x + 1.22, DEEP - 1.05, 0.8, 0.22, 0.1, 0.05, BLACK, 0.02)
            place(x + 0.75, 2.4, 'back', 2)
        words(str(i + 1), x + 1.15, DEEP - 0.33, 1.9, 0.2, BLACK)
    strips(w, 2.6, 44)
    fill(w / 2, 0, w, 24)


def passage(w, k):
    wall, column, band, posters = (
        (CREAM, 'b08a5c', '7c4a34', (('d8d0b8', 'c84830'), ('2c5a7c',
                                                            'f0c040'))),
        (textured('passage white', 'd0dce0', 'dce6ea', 0.6, 2), '3c7a9c',
         '2c5c7c', (('f0c040', '3c5a9c'), ('e8e0d0', '4c9c74'))),
        (GREEN_TILE, 'c8a45c', 'c8a45c', (('e8b070', '2c6a5c'), ('7c2c44',
                                                                 'f0d8a0'))
         ))[k]
    shell(w, wall, TERRAZZO, walls=False)
    box(-1, 0.6, 0.012, w + 2, 0.5, 0.004, paint('band' + band, band))
    for i in range(3):
        x = i * 4 - 0.18
        box(x, DEEP - 0.3, 0, 0.36, 0.28, HIGH, paint('column' + column,
                                                      column), 0.02)
        box(x + 0.06, DEEP - 0.33, 1.75, 0.24, 0.03, 0.4, WARM)
    for i, x in enumerate((2, 6)):
        lamp(x, 2.2, HIGH - 0.1, 80, 'fff0dc', 2.2, 1.0)
        poster(x - 0.42, 0.8, 0.84, 1.2, *posters[i])
        bench(x - 0.9, 2.9)
        place(x - 0.4, 2.85, 'front', 0)
    plant(4, 3.3, 0, 1.7)
    fill(w / 2, 0, w, 24)


def show_case(x, i):
    box(x, 2.8, 0, 0.9, 0.7, 0.95, WHITE, 0.01)
    box(x + 0.03, 2.83, 0.95, 0.84, 0.64, 0.8, GLASS)
    c = ('b86838', '3c7a8c', 'c8a040', '8a5a9c')[i % 4]
    clay = paint('vase' + c, c)
    round_(x + 0.45, 3.15, 0.95, 0.1, 0.25, clay, 0.2)
    round_(x + 0.45, 3.15, 1.2, 0.2, 0.18, clay, 0.08)
    round_(x + 0.45, 3.15, 1.38, 0.08, 0.1, clay, 0.11)
    lamp(x + 0.45, 2.9, 2.6, 14, wide=0.2)


# A long animal that once lived where the tower stands: neck, back and tail
def bones(w):
    bone = paint('bone', 'e0d4b4')
    box(3.6, 1.7, 0, 10.0, 2.0, 0.28, WHITE, 0.02)
    line = []
    for i in range(41):
        t = i / 40
        line.append((4.0 + t * 8.4, 2.7, 2.2 + 0.55 * math.sin(t * 3.14)
                     + 6.0 * max(0, t - 0.72) - 2.2 * max(0, 0.3 - t)))
    for i, (a, b) in enumerate(zip(line, line[1:])):
        bar(a, b, 0.05, bone)
        ball(*a, 0.09, bone)
        if 13 < i < 27:
            deep = 1.0 * math.sin((i - 13) / 14 * 3.14) + 0.25
            for s in (-1, 1):
                out = (a[0] - 0.1, 2.7 + s * 0.45, a[2] - deep * 0.5)
                bar(a, out, 0.025, bone)
                bar(out, (a[0], 2.7 + s * 0.2, a[2] - deep), 0.022, bone)
    x, y, z = line[-1]
    # its head, with a snout and teeth
    flat(((x - 0.12, z - 0.1), (x - 0.02, z + 0.24), (x + 0.34, z + 0.22),
          (x + 0.86, z + 0.02), (x + 0.88, z - 0.1)), 2.5, 0.4, bone)
    flat(((x - 0.06, z - 0.16), (x + 0.82, z - 0.24), (x + 0.8, z - 0.32),
          (x + 0.1, z - 0.32)), 2.53, 0.34, bone)
    for i in range(6):
        round_(x + 0.34 + i * 0.09, 2.52, z - 0.19, 0.008, 0.1, WHITE, 0.022,
               sides=6)
    round_(x + 0.2, 2.5, z + 0.02, 0.06, 0.03, BLACK,
           turn=(math.radians(90), 0, 0))
    for x in (6.6, 9.3):
        for s in (-0.35, 0.35):
            bar((x, 2.7 + s, 2.6), (x + 0.2, 2.7 + s, 1.4), 0.06, bone)
            bar((x + 0.2, 2.7 + s, 1.4), (x, 2.7 + s, 0.35), 0.05, bone)
            box(x - 0.15, 2.6 + s, 0.28, 0.5, 0.2, 0.1, bone, 0.04)


# Statues, columns and a mosaic
def old_stones(w):
    marble = textured('marble', 'd8d2c4', 'f0ece0', 0.35, 4)
    gold = textured('mosaic', 'b88c3c', '3c7a7c', 0.4, 9)
    for x in (4.4, 13.6):
        box(x - 0.5, 2.7, 0, 1.0, 1.0, 0.3, marble, 0.02)
        for i in range(12):
            a = i * math.pi / 6
            round_(x + 0.3 * math.cos(a), 3.2 + 0.3 * math.sin(a), 0.3, 0.1,
                   4.0, marble, 0.08, 10)
        round_(x, 3.2, 0.3, 0.33, 4.0, marble, 0.27)
        round_(x, 3.2, 4.3, 0.3, 0.2, marble, 0.52)
        box(x - 0.55, 2.65, 4.5, 1.1, 1.1, 0.18, marble, 0.02)
    ring(9, DEEP - 0.08, 3.2, 1.35, gold, 0.1)
    ring(9, DEEP - 0.08, 3.2, 0.95, WALNUT, 0.05)
    ball(9, DEEP - 0.08, 3.2, 0.8, gold).scale = (1, 0.06, 1)
    for i in range(12):
        a = i * math.pi / 6
        ball(9 + 1.15 * math.cos(a), DEEP - 0.12, 3.2 + 1.15 * math.sin(a),
             0.09, RED).scale = (1, 0.3, 1)
    # A horse, a woman with a jug, and a thinker, each of simple shapes
    box(7.3, 1.9, 0, 3.4, 1.5, 0.4, DARK, 0.02)
    body = ball(9, 2.6, 1.55, 0.55, marble)
    body.scale = (1.7, 0.75, 0.8)
    for x, bend in ((8.35, -0.12), (8.6, 0.1), (9.45, -0.1), (9.75, 0.35)):
        bar((x, 2.6, 1.35), (x + bend, 2.6, 0.85), 0.11, marble)
        bar((x + bend, 2.6, 0.85), (x + bend * (0.2 if bend < 0.3 else 1.1),
            2.6, 0.45 if bend < 0.3 else 0.72), 0.07, marble)
    bar((9.7, 2.6, 1.75), (10.15, 2.6, 2.4), 0.2, marble)
    head = ball(10.32, 2.6, 2.42, 0.2, marble)
    head.scale = (1.7, 0.7, 0.75)
    head.rotation_euler = (0, 0.5, 0)
    for i in range(5):
        ball(9.62 + i * 0.1, 2.6, 2.02 + i * 0.13, 0.11, marble, 1.4)
    flat(((10.08, 2.5), (10.14, 2.74), (10.2, 2.52)), 2.55, 0.08, marble)
    bar((8.1, 2.6, 1.75), (7.75, 2.6, 1.0), 0.09, marble)
    for x, way in ((5.95, 1), (12.05, -1)):
        round_(x, 2.8, 0, 0.42, 0.55, DARK)
        round_(x, 2.8, 0.55, 0.3, 0.95, marble, 0.17)
        round_(x, 2.8, 1.45, 0.17, 0.45, marble, 0.2)
        ball(x, 2.8, 1.92, 0.2, marble, 0.5)
        ball(x, 2.8, 2.14, 0.13, marble, 1.2)
        bar((x + 0.19 * way, 2.8, 1.86), (x + 0.34 * way, 2.7, 1.55), 0.05,
            marble)
        round_(x + 0.38 * way, 2.65, 1.45, 0.07, 0.22, gold, 0.1)


# A rocket, the planets and a car that drove on the moon
def space(w):
    metal = material('rocket', rgb('e4e6e8'), 0.3)
    box(7.6, 1.9, 0, 2.8, 1.7, 0.3, DARK, 0.02)
    round_(9, 2.75, 0.9, 0.5, 2.9, metal)
    round_(9, 2.75, 3.8, 0.5, 1.0, metal, 0.12)
    round_(9, 2.75, 4.8, 0.12, 0.35, RED, 0.02)
    for z in (1.2, 3.55):
        round_(9, 2.75, z, 0.51, 0.16, RED)
    for s in (-1, 1):
        flat(((9 + s * 0.45, 1.9), (9 + s * 1.15, 0.7), (9 + s * 1.15, 0.35),
              (9 + s * 0.45, 0.9)), 2.7, 0.08, RED)
        bar((9 + s * 1.1, 2.75, 0.3), (9 + s * 1.1, 2.75, 0.5), 0.05, BLACK)
    round_(9, 2.75, 0.55, 0.42, 0.35, BLACK, 0.26)
    for z in (2.5, 3.05):
        round_(9, 2.26, z, 0.15, 0.04, STEEL, turn=(math.radians(90), 0, 0))
        round_(9, 2.23, z, 0.11, 0.04, light('port', '58b0f0', 1.2),
               turn=(math.radians(90), 0, 0))
    planets = ((2.4, 4.4, 0.26, 'c89060'), (4.2, 4.9, 0.4, '4c88c0'),
               (5.9, 4.1, 0.2, 'c05838'), (12.6, 4.5, 0.62, 'd0a878'),
               (15.2, 4.6, 0.42, 'd8c490'))
    for x, z, r, c in planets:
        ball(x, 3.0, z, r, textured('planet' + c, c, 'f0e0c8' if r > 0.5
                                    else '3c4048', 0.6, 3 / r, (0.3, 1, 4)))
        bar((x, 3.0, z + r), (x, 3.0, HIGH + STEP), 0.008, STEEL)
    # the rings of the last one
    x, z = planets[-1][:2]
    for r in (0.6, 0.68, 0.76):
        n = 28
        for i in range(n):
            a, b = (j * 2 * math.pi / n for j in (i, i + 1))
            bar((x + r * math.cos(a), 3 + r * math.sin(a), z + r * 0.3
                 * math.cos(a)), (x + r * math.cos(b), 3 + r * math.sin(b),
                                  z + r * 0.3 * math.cos(b)), 0.022, BRASS)
    box(12.0, 1.8, 0, 3.0, 1.7, 0.2, textured('moon', '8c8c88', 'b0b0a8', 0.95,
                                              5, bump=0.8), 0.02)
    for x in (12.6, 14.3):
        round_(x, 2.2, 0.2 + 0.15, 0.3, 0.16, STEEL,
               turn=(math.radians(90), 0, 0))
        ring(x, 2.1, 0.5, 0.3, BLACK, 0.03)
    box(12.45, 2.15, 0.62, 2.0, 0.9, 0.08, BRASS, 0.01)
    box(13.0, 2.2, 0.7, 0.45, 0.7, 0.35, WHITE, 0.03)
    box(12.88, 2.2, 0.7, 0.1, 0.7, 0.75, WHITE, 0.03)
    bar((14.2, 2.4, 0.7), (14.2, 2.4, 1.6), 0.02, STEEL)
    dish = round_(14.2, 2.4, 1.6, 0.06, 0.16, STEEL, 0.36)
    dish.rotation_euler = (0, 0.6, 0)
    poster(3.2, 0.9, 1.3, 1.9, '1c2450', 'e8e0c8')


def museum(w, k):
    shell(w, (paint('museum wall', '3c4a58'), paint('museum red', '6c3a34'),
              paint('museum night', '1c2438'))[k],
          (PARQUET, TERRAZZO, CARPET)[k], 2)
    (bones, old_stones, space)[k](w)
    if k < 2:
        for i, x in enumerate((0.7, 2.1, 14.7, 16.0)):
            show_case(x, i + k)
        if k == 0:
            picture(0.6, 2.7, 2.6, 1.8, 'b88c4c', '5c7c6c')
            picture(14.5, 2.7, 2.6, 1.8, '6c4c5c', 'c89c74')
    else:
        for i, x in enumerate((0.7, 16.3)):
            box(x, 2.8, 0, 1.0, 0.7, 0.95, WHITE, 0.01)
            box(x + 0.03, 2.83, 0.95, 0.94, 0.64, 0.7, GLASS)
            ball(x + 0.5, 3.15, 1.15, 0.2, textured('moon', '8c8c88',
                 'b0b0a8', 0.95, 5, bump=0.8), 0.8)
            lamp(x + 0.5, 2.9, 2.6, 14, wide=0.2)
    words('MUSEUM', w / 2 if k == 0 else 2.2 if k == 1 else 5.6,
          DEEP - 0.1, 5.2 if k == 0 else 4.3 if k == 1 else 3.1, 0.62,
          light('sign', 'ffe8c0', 4))
    for x in (4.6, 8.0, 11.4, 14.4):
        lamp(x, 1.5, 6.2, 170 if k < 2 else 190, wide=0.6)
    for x in (3.0, 5.4, 8.6, 11.8, 14.2, 16.6):
        place(x, 1.0, 'back', 2)
    for x in (6.6, 13.0):
        place(x, 1.1, 'hold', 1)
    fill(w / 2, STEP, w, 90)


def fish(x, y, z, s, side, m, dark):
    b = ball(x, y, z, 0.12, m)
    b.scale = (1.7 * s, 0.4, 0.85 * s)
    t = x - side * 0.17 * s
    flat(((t, z), (t - side * 0.17 * s, z + 0.11 * s),
          (t - side * 0.12 * s, z), (t - side * 0.17 * s, z - 0.11 * s)),
         y - 0.01, 0.02, m)
    flat(((x + side * 0.06 * s, z + 0.09 * s), (x - side * 0.08 * s,
          z + 0.17 * s), (x - side * 0.1 * s, z + 0.07 * s)), y - 0.01, 0.02,
         m)
    ball(x + side * 0.13 * s, y - 0.045, z + 0.02 * s, 0.017 * s, dark)


def shark(x, y, z, s, side, m):
    def at(points):
        return [(x + side * a * s, z + b * s) for a, b in points]
    flat(at(((1.45, 0.0), (1.2, 0.17), (0.7, 0.3), (0.1, 0.33), (-0.6, 0.22),
             (-1.2, 0.07), (-1.2, -0.05), (-0.6, -0.16), (0.1, -0.27),
             (0.8, -0.22), (1.25, -0.12))), y, 0.1, m)
    flat(at(((0.25, 0.3), (-0.05, 0.75), (-0.25, 0.27))), y + 0.02, 0.05, m)
    flat(at(((0.55, -0.2), (0.1, -0.62), (0.15, -0.2))), y - 0.05, 0.05, m)
    flat(at(((-1.12, 0.0), (-1.62, 0.52), (-1.38, 0.02), (-1.55, -0.32))),
         y + 0.02, 0.05, m)
    ball(x + side * 1.12 * s, y - 0.01, z + 0.04 * s, 0.03 * s, BLACK)


def jelly(x, y, z, s, m):
    top = ball(x, y, z, 0.3 * s, m, 0.75)
    top.scale = (1, 0.5, 0.75)
    for i in range(7):
        a = x + (i - 3) * 0.08 * s
        for j in range(5):
            bar((a + 0.04 * math.sin(i + j * 1.3) * s, y, z - j * 0.18 * s),
                (a + 0.04 * math.sin(i + j * 1.3 + 1.3) * s, y,
                 z - (j + 1) * 0.18 * s), 0.012 * s, m)


def aquarium(w, k):
    deep = k == 1
    shell(w, paint('deep blue', '142838'), DARK, 2)
    # Lighter towards the top, as when the sun is above it
    rows = 14
    for i in range(rows):
        part = i / (rows - 1)
        a, b = (((0x10, 0x50, 0x88), (0x34, 0x98, 0xd0)) if not deep else
                ((0x08, 0x14, 0x38), (0x18, 0x40, 0x80)))
        c = '%02x%02x%02x' % tuple(int(p + (q - p) * part) for p, q in
                                   zip(a, b))
        box(0.5, DEEP - 0.16, 0.7 + i * 4.9 / rows, w - 1, 0.05,
            4.9 / rows + 0.001, light('sea' + c, c, 0.85))
    y = DEEP - 0.36
    sand = textured('sand', 'c8b080', 'e0cc9c', 0.95, 9, bump=0.5) \
        if not deep else textured('deep sand', '3c4860', '56647c', 0.95, 9)
    n = 24
    flat([(0.5, 0.6)] + [(0.5 + i * (w - 1) / n, 0.86 + 0.12 * math.sin(
        i * 1.1) + 0.06 * math.sin(i * 2.7)) for i in range(n + 1)]
        + [(w - 0.5, 0.6)], y + 0.02, 0.15, sand)
    for x in (0.4, w / 2 - 0.1, w - 0.6):
        box(x, DEEP - 0.6, 0, 0.2, 0.5, 5.9, BLACK, 0.02)
    box(0.4, DEEP - 0.6, 0, w - 0.8, 0.5, 0.7, DARK, 0.02)
    box(0.4, DEEP - 0.6, 5.6, w - 0.8, 0.5, 0.3, BLACK)
    dark = paint('eye', '101418')
    rock = textured('reef', '5c5868', '7c7484', 0.9, 6, bump=0.8)
    for x, r in ((1.6, 0.5), (2.3, 0.36), (7.7, 0.42), (10.6, 0.55),
                 (11.4, 0.34), (16.4, 0.5)):
        ball(x, y + 0.1, 0.85, r, rock, 0.8).scale = (1.2, 0.3, 0.9)
    if not deep:
        for x, c, h in ((1.4, 'f07858', 0.8), (2.4, 'e868a0', 0.6),
                        (7.8, 'f0b840', 0.65), (10.4, 'c868d8', 0.9),
                        (11.3, 'f07858', 0.55), (16.3, 'f0b840', 0.8)):
            coral = light('coral' + c, c, 0.55)
            for a in (-0.55, -0.25, 0, 0.3, 0.6):
                end = (x + a * h, y - 0.05, 1.0 + h * (1 - abs(a) * 0.4))
                bar((x + a * 0.2, y - 0.05, 0.95), end, 0.045, coral)
                ball(*end, 0.075, coral)
        colors = ('ff9a30', 'ffd848', 'f05848', '9ce8f8')
        for i in range(44):
            c = colors[i % 4]
            fish(random.uniform(1.0, w - 1.2), y - random.uniform(0, 0.1),
                 random.uniform(1.7, 5.2), random.uniform(0.7, 1.4),
                 1 if i % 3 else -1, light('fish' + c, c, 0.8), dark)
        skin = light('shark', '7ca0b8', 0.62)
        shark(4.8, y - 0.02, 4.0, 1.1, 1, skin)
        shark(13.4, y - 0.02, 4.7, 0.7, -1, skin)
        weeds = ('38a868', '2c8c5c')
    else:
        glow = [light('jelly' + c, c, 0.95) for c in
                ('f090d8', 'a890ff', '88d8ff')]
        for i in range(15):
            jelly(1.3 + i * 1.1 + random.uniform(-0.25, 0.25),
                  y - 0.05 * (i % 3), 2.3 + i * 7 % 5 * 0.62,
                  random.uniform(0.7, 1.5), glow[i % 3])
        whale = light('whale', '1c3c70', 0.8)
        shark(12.9, DEEP - 0.24, 3.4, 2.0, -1, whale)
        for i in range(18):
            fish(random.uniform(1.0, w - 1.2), y, random.uniform(1.4, 5.2),
                 random.uniform(0.35, 0.6), 1 if i % 3 else -1,
                 light('spark', 'a0f0e0', 1.2), dark)
        weeds = ('2c4c80', '4c3c80')
    for i in range(22):
        x, h = random.uniform(0.9, w - 1), random.uniform(0.4, 1.2)
        m = light('weed' + weeds[i % 2], weeds[i % 2], 0.4)
        for j in range(4):
            bar((x + 0.06 * math.sin(i + j), y, 0.85 + h * j / 4),
                (x + 0.06 * math.sin(i + j + 1), y, 0.85 + h * (j + 1) / 4),
                0.035 - j * 0.007, m)
    for x in (4, 9, 14):
        lamp(x, 2.6, 5.4, 70, '58b0f0' if not deep else '7c70f0', 3)
        bench(x - 0.9, 1.8)
        place(x - 0.35, 1.7, 'back', 2)
    for x in (1.9, 6.4, 7.3, 11.2, 12.0, 16.2):
        place(x, 1.2, 'back', 2)
    fill(w / 2, STEP, w, 34, '9cc8f0')


# To lie on, with the head at one side
def lounger(x, y, side, towel):
    a = x if side > 0 else x + 0.65
    box(a, y, 0.28, 1.25, 0.62, 0.08, OAK, 0.02)
    box(a + 0.03, y + 0.04, 0.36, 1.19, 0.54, 0.07, towel, 0.02)
    for b in (0.1, 1.05):
        box(a + b, y + 0.03, 0, 0.07, 0.07, 0.28, OAK)
    back = box(0, 0, 0, 0.08, 0.62, 0.78, OAK, 0.02)
    back.location = (x + 0.66 if side < 0 else x + 1.17, y, 0.3)
    back.rotation_euler = (0, math.radians(-42 if side < 0 else 42), 0)
    cushion = box(0, 0.04, 0.1, 0.07, 0.54, 0.62, towel, 0.03)
    cushion.location = (back.location.x + (0.08 if side < 0 else -0.07),
                        y + 0.04, 0.36)
    cushion.rotation_euler = back.rotation_euler


def spa(w, k):
    wall, ground, stone, water, towel = (
        (tiles('spa tile', '8cb0a4', 'c8d8d0', 0.2, 0.3, 0.3, 0.01, True),
         textured('slate', '5c605c', '74786f', 0.4, 5),
         textured('stone', '9c968a', 'b8b2a4', 0.6, 6), '3cb4c0', LINEN),
        (textured('sandstone', 'b89468', 'd0b088', 0.85, 2.5, bump=0.4),
         textured('warm slate', '54463c', '6c5a4c', 0.4, 5),
         textured('dark stone', '4c443c', '645a50', 0.6, 6), '48b0a0',
         paint('towel', 'c86848')),
        (tiles('hammam', '2c6ca0', 'e0ecf4', 0.14, 0.22, 0.22, 0.012, True,
               '3880b4'),
         tiles('hammam floor', 'dcd8cc', 'a8a498', 0.3, 0.4, 0.4),
         textured('marble', 'd8d2c4', 'f0ece0', 0.35, 4), '30a8d0', WHITE)
    )[k]
    shell(w, wall, ground)
    box(4.0, 1.0, 0, 7.2, 2.9, 0.5, stone, 0.04)
    box(4.25, 1.25, 0.48, 6.7, 2.4, 0.035, light('water' + water, water,
                                                 0.6))
    for i in range(9):          # light on the water
        x, y = random.uniform(4.5, 9.8), random.uniform(1.4, 3.4)
        box(x, y, 0.517, random.uniform(0.4, 1.1), 0.03, 0.002,
            light('glint', 'c8f4f4', 0.9))
    for x in (4.75, 10.5):
        for i in range(5):
            ball(x + random.uniform(-.05, .05), 3.65, 0.56 + i * 0.13,
                 0.2 - i * 0.025, textured('rock', '6c685f', '8c887c', 0.8,
                                           5), 0.45)
    lounger(0.45, 1.5, -1, towel)
    lounger(1.7, 2.7, -1, towel)
    lounger(11.75, 1.5, 1, towel)
    place(1.75, 1.35, 'front', 0)
    place(12.35, 1.35, 'front', 0)
    place(3.0, 1.0, 'hold', 1)
    place(11.4, 0.9, 'stand', -1)
    place(5.4, 0.75, 'front', 0, seat=0.06)
    place(7.4, 0.75, 'front', 0, seat=0.06)
    place(9.6, 0.75, 'front', 0, seat=0.06)
    if k == 1:                  # a sauna
        box(12.0, DEEP - 0.5, 0, 1.85, 0.45, 2.2, WOOD_UP, 0.01)
        box(12.2, DEEP - 0.52, 0.25, 1.45, 0.03, 1.6, light(
            'sauna', 'f0a050', 1.2))
        for i in range(3):
            box(12.2, DEEP - 0.54, 0.55 + i * 0.4, 1.45, 0.02, 0.07, WALNUT)
        box(12.88, DEEP - 0.55, 0.25, 0.07, 0.03, 1.6, WALNUT)
    else:
        box(12.8, DEEP - 0.1, 0, 0.85, 0.06, 2.1, WOOD_UP, 0.01)
        round_(13.52, DEEP - 0.18, 1.0, 0.03, 0.08, BRASS)
    if k == 2:                  # arches
        for x in (5.4, 7.6, 9.8):
            ring(x, DEEP - 0.08, 1.22, 0.5, BRASS, 0.035)
            round_(x, DEEP - 0.05, 1.2, 0.5, 0.04, light(
                'niche', 'ffd8a0', 0.8), turn=(math.radians(90), 0, 0))
    else:
        for x in (4.9, 10.3):
            for i in range(3):  # candles
                round_(x + i * 0.16 - 0.16, 1.12, 0.5, 0.04, 0.1 + i % 2
                       * 0.05, WHITE)
                ball(x + i * 0.16 - 0.16, 1.12, 0.64 + i % 2 * 0.05, 0.02,
                     WARM, 1.6)
    for x in (3.5, 11.45):
        plant(x, 3.6, 0, 1.8, paint('pot', '3c4a48'))
    words('SPA', 7.6, DEEP - 0.08, 1.66 if k < 2 else 1.83, 0.5 if k < 2
          else 0.34, light('sign', 'ffe8c0', 4))
    for x in (2.0, 6.0, 9.2, 12.6):
        lamp(x, 2.0, HIGH - 0.1, 60, 'ffe0b8', 0.6)
    fill(w / 2, 0, w, 34)


# A parking space above the street: open to the air, with a rail
def garage(w, k):
    box(-1, 0, -SLAB, w + 2, DEEP, SLAB - 0.01, CONCRETE)
    box(-1, 0.03, -0.02, w + 2, DEEP, 0.03, DARK)
    box(-1, 0, HIGH, w + 2, DEEP, SLAB, CONCRETE)
    sky, town = (('1c2a50', 0.5), ('121830', 1)) if parts.EVENING else (
        ('a8d0f0', 1.1), ('86a8c8', 0.9))
    box(-1, DEEP + 0.3, -0.5, w + 2, 0.05, HIGH + 1,
        light('air' + sky[0], *sky))
    far = light('town' + town[0], *town) if not parts.EVENING \
        else material('far night', rgb(town[0]), 1)
    for i in range(6):
        high = 0.9 + i * 7 % 5 * 0.22
        box(i * 0.55, DEEP + 0.2, 0, 0.4, 0.04, high, far)
        if parts.EVENING:
            for _ in range(3):
                box(i * 0.55 + random.uniform(0.04, 0.33), DEEP + 0.19,
                    random.uniform(0.95, high + 0.1) if high > 1
                    else high - 0.06, 0.03, 0.01, 0.04,
                    light('far light', CITY, 4))
    box(-1, DEEP - 0.1, 0, w + 2, 0.1, 0.8, CONCRETE)
    for z in (0.95, 1.15):
        bar((-1, DEEP - 0.05, z), (w + 1, DEEP - 0.05, z), 0.03, STEEL)
    box(-0.12, DEEP - 0.35, 0, 0.24, 0.3, HIGH, CONCRETE)
    box(-0.14, DEEP - 0.37, 0.9, 0.28, 0.02, 0.3, YELLOW)
    for x in (-0.05, w - 0.05):
        box(x, 0.4, 0.012, 0.1, 3.2, 0.01, WHITE)
    box(w / 2 - 0.6, 1.8, HIGH - 0.05, 1.2, 0.15, 0.04, COOL)
    lamp(w / 2, 1.9, HIGH - 0.14, 30 if not parts.EVENING else 60, 'f0f4ff',
         1.1, 0.2)
    fill(w / 2, 0, w, 14, 'f0f4ff')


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
    elif k == 2:
        # letter boxes and a bench
        for r in range(4):
            for i in range(7):
                box(w / 2 + 0.7 + i * 0.36, DEEP - 0.3, 1.0 + r * 0.3, 0.34,
                    0.2, 0.28, BRASS, 0.012)
                box(w / 2 + 0.78 + i * 0.36, DEEP - 0.31, 1.18 + r * 0.3,
                    0.18, 0.012, 0.025, BLACK)
        box(w / 2 + 0.8, 2.9, 0.38, 2.2, 0.5, 0.09, OAK, 0.02)
        for a in (1.0, 2.7):
            box(w / 2 + a, 3.0, 0, 0.07, 0.3, 0.38, BLACK)
        place(w / 2 + 1.5, 3.0, 'front', 0, seat=0.02)
    elif k == 3:
        # a piano for who likes to play
        box(w / 2 + 1.0, 3.2, 0, 1.6, 0.7, 1.2, BLACK, 0.02)
        box(w / 2 + 1.05, 2.95, 0.68, 1.5, 0.28, 0.06, WHITE)
        round_(w / 2 + 1.8, 2.4, 0, 0.18, 0.48, BLACK)
        picture(w / 2 + 1.1, 1.5, 1.4, 0.8, 'c87838', '2c405c')
        place(w / 2 + 1.8, 2.35, 'back', 2)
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


SNOW = textured('snow', 'e0e6f0', 'f4f6fa', 0.8, 6, bump=0.3)


def bush(x, y, z, r, tall=False):
    leaf = LEAF
    if parts.SEASON == 0 and tall:
        leaf = random.choice([LEAF, textured('blossom', 'e8a8b8', 'f8d8e0',
                                             0.6, 20)])
    elif parts.SEASON == 2:
        leaf = textured(*random.choice([
            ('autumn a', 'a84c14', 'd88428'), ('autumn b', '8c2c14', 'c04c20'),
            ('autumn c', 'b88418', 'e0b040')]), 0.6, 20)
    b = ball(x, y, z + r * 0.6, r, leaf, random.uniform(0.7, 1.3))
    if parts.SEASON == 3:
        ball(x, y, z + r * 1.05, r * 0.86, SNOW, 0.62)
    b.data = b.data.copy()
    m = b.modifiers.new('leaves', 'DISPLACE')
    t = bpy.data.textures.get('leaves') or bpy.data.textures.new(
        'leaves', 'CLOUDS')
    t.noise_scale = 0.08
    m.texture = t
    m.strength = 0.22


def tree(x, y, high=2.6):
    bar((x, y, 0), (x, y, high * 0.55), 0.06, WALNUT)
    if parts.SEASON == 3:
        # Bare, with snow on it
        for _ in range(46):
            a = random.uniform(0, 6.28)
            t = random.uniform(0.35, 0.6) * high
            r = random.uniform(0.12, 0.26) * high
            m = (x + math.cos(a) * r * 0.6, y + math.sin(a) * r * 0.4,
                 t + r * 0.9)
            bar((x, y, t), m, 0.022, WALNUT)
            for _ in range(3):
                e = (m[0] + random.uniform(-.2, .2) * high * 0.6,
                     m[1] + random.uniform(-.1, .1), m[2] + random.uniform(
                         0.05, 0.17) * high)
                bar(m, e, 0.009, WALNUT)
            bar((m[0], m[1], m[2] + 0.012), ((x + m[0]) / 2, (y + m[1]) / 2,
                (t + m[2]) / 2 + 0.024), 0.014, SNOW)
        return
    for _ in range(16):
        a, r = random.uniform(0, 6.28), random.uniform(0, high * 0.2)
        bush(x + math.cos(a) * r, y + math.sin(a) * r * 0.6,
             high * random.uniform(0.5, 0.85), random.uniform(0.25, 0.42),
             True)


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
    if k == 0:
        tree(1.4, 3.6, 2.5)
        tree(w - 1.3, 3.6, 2.7)
    elif k == 1:
        # a pond with a small fountain
        box(0.5, 1.9, 0, 2.6, 1.2, 0.3, CONCRETE, 0.03)
        box(0.65, 2.05, 0.28, 2.3, 0.9, 0.03, material(
            'water', rgb('4c94b0'), 0.05))
        for i in range(24):
            a = i * 0.785
            t = (i % 6) / 5
            ball(1.8 + math.cos(a) * 0.4 * t, 2.5 + math.sin(a) * 0.25 * t,
                 0.4 + 0.9 * (1 - (2 * t - 0.7) ** 2) * 0.8, 0.035, GLASS)
        tree(w - 1.3, 3.6, 2.7)
    else:
        # vegetables, and a parasol
        for i in range(3):
            box(0.4 + i * 1.0, 2.5, 0, 0.8, 0.7, 0.4, OAK, 0.01)
            for j in range(6):
                bush(0.55 + i * 1.0 + 0.1 * j, 2.7 + 0.12 * (j % 3), 0.42,
                     0.09)
                ball(0.55 + i * 1.0 + 0.1 * j, 2.6, 0.5, 0.045, paint(
                    'fruit', ['d84028', 'f0a020', '8c3c68'][i]))
        round_(w - 1.8, 2.4, 0, 0.03, 2.3, WHITE)
        round_(w - 1.8, 2.4, 2.0, 1.2, 0.35, checked(
            'parasol', 'd84838', 'f0ece0', 0.4), 0.03)
        round_table(w - 1.8, 2.4, 0.4, WHITE)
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


def solar(w, k):
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0, 0.02, 0, w, 0.1, 0.18, CONCRETE, 0.01)
    cell = tiles('solar cells', '16284c', '7c94b4', 0.12, 0.17, 0.17, 0.012,
                 two='1c3260')
    for i in range(3):
        x = 0.35 + i * 2.5
        parts_ = [box(0, 0, 0, 2.3, 1.75, 0.05, STEEL, 0.01),
                  box(0.05, 0.05, 0.05, 2.2, 1.65, 0.012, cell)]
        o = bpy.data.objects.new('panel', None)
        bpy.context.scene.collection.objects.link(o)
        for p in parts_:
            p.parent = o
        o.location = (x, 1.0, 0.35)
        o.rotation_euler = (math.radians(40), 0, 0)
        for a in (0.2, 2.1):
            bar((x + a, 1.1, 0), (x + a, 1.1, 0.42), 0.025, STEEL)
            bar((x + a, 2.25, 0), (x + a, 2.25, 1.4), 0.025, STEEL)
    box(w - 0.42, 1.2, 0, 0.34, 0.3, 0.7, WHITE, 0.02)
    box(w - 0.36, 1.19, 0.45, 0.22, 0.02, 0.12, light('meter', '80ff90', 2))


def helipad(w, k):
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    deck = textured('deck', '3c4650', '46525c', 0.8, 5)
    box(0.1, 0.1, 0, w - 0.2, DEEP - 0.2, 0.12, deck, 0.02)
    # The letter and the ring lie flat: a little is all that is seen of it.
    for i in range(48):
        a = i * math.pi / 24
        o = box(-0.14, -0.05, 0, 0.28, 0.1, 0.012, YELLOW)
        o.location = (w / 2 + 3.6 * math.cos(a), 2.1 + 1.75 * math.sin(a),
                      0.121)
        o.rotation_euler = (0, 0, math.atan2(1.75 * math.cos(a),
                                             -3.6 * math.sin(a)))
    for x in (-0.95, 0.65):
        box(w / 2 + x, 1.1, 0.122, 0.3, 2.0, 0.012, WHITE)
    box(w / 2 - 0.7, 1.95, 0.122, 1.4, 0.3, 0.012, WHITE)
    for i in range(int(w) + 1):
        for y in (0.12, DEEP - 0.14):
            ball(min(w - 0.15, max(0.15, i)), y, 0.16, 0.05, light(
                'edge', '60ff90', 7))
    bar((w - 0.5, 3.9, 0), (w - 0.5, 3.9, 2.3), 0.025, STEEL)
    round_(w - 1.0, 3.9, 1.68, 0.17, 0.95, paint('sock', 'f07028'), 0.09,
           turn=(0, math.radians(-84), 0))
    if parts.EVENING:
        for x in (2, w - 2):
            lamp(x, 2, 2.9, 60, 'e8f0ff', 1)


def helicopter(w, k):
    white = paint('heli', 'e8ecf0')
    blue = paint('heli blue', '24507c')
    y = 2.1
    body = ball(4.6, y, 1.42, 1, white)
    body.scale = (1.75, 0.78, 0.8)
    band = ball(4.62, y, 1.3, 1, blue)
    band.scale = (1.765, 0.79, 0.5)
    front = ball(3.75, y - 0.03, 1.6, 1, material('heli glass', rgb(
        '18242e'), 0.05))
    front.scale = (0.98, 0.8, 0.56)
    for x in (4.75, 5.4):
        box(x, y - 0.8, 1.42, 0.5, 0.1, 0.42, material(
            'heli glass', rgb('18242e'), 0.05), 0.06)
    round_(7.9, y, -0.34, 0.36, 4.0, white, 0.12,
           turn=(0, math.radians(90), 0))
    box(9.6, y - 0.04, 1.5, 0.55, 0.08, 1.15, blue, 0.03)
    round_(4.9, y, 2.1, 0.3, 0.28, white, 0.16)
    round_(4.9, y, 2.36, 0.05, 0.3, STEEL)
    for a in (-0.62, 0.62):
        bar((3.2, y + a, 0.16), (6.3, y + a, 0.16), 0.045, BLACK)
        for x in (3.9, 5.6):
            bar((x, y + a, 0.16), (x, y + a * 0.5, 0.85), 0.035, BLACK)
    if k == 2:
        box(0.9, y - 0.09, 2.64, 8.0, 0.18, 0.03, BLACK)
        ring(9.9, y - 0.1, 2.0, 0.42, BLACK, 0.02)
    else:
        blur = parts.glass('blur', (0.75, 0.78, 0.8), 0.72)
        disc = round_(4.9, y, 2.64, 4.0, 0.015, blur, sides=48)
        # Less deep than it is, or it does not fit in the picture
        disc.scale = (1, 0.4, 1)
        for i in range(2):
            a = 0.35 + k * 0.8 + i * math.pi
            bar((4.9, y, 2.66), (4.9 + 4 * math.cos(a), y + 1.5 * math.sin(a),
                                 2.66), 0.05, BLACK)
        round_(9.9, y - 0.1, 2.0, 0.44, 0.02, blur,
               turn=(math.radians(90), 0, 0))
    ball(4.6, y, 0.62, 0.06, light('beacon', 'ff4030', 12))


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


# #pragma mark - going out, reading and working together


def curtains(x, w, high, z, mat, y=0.5, deep=3.4):
    # A stage curtain, seen from its side and from the front
    for i in range(int(w / 0.16)):
        round_(x + 0.08 + i * 0.16, y + deep, z, 0.1, high, mat)


def theater(w, k):
    wall, seat, name, tone = [
        (textured('theater red', '5c2024', '6c2a2c', 0.9, 2),
         paint('theater seat', '9c2c34'), 'THEATER', 'ffd890'),
        (textured('concert wood', '7a5230', '946840', 0.6, 3, (14, 14, 1)),
         paint('concert seat', '2c5864'), 'CONCERT HALL', 'f8e8c8')][k]
    shell(w, wall, textured('aisle%d' % k, ['4c1c20', '34404a'][k],
                            ['5c2428', '404e58'][k], 0.98, 80, bump=0.5), 2)
    high = HIGH + STEP
    box(0.08, 0.3, 0, 8.4, DEEP - 0.35, 0.85, WALNUT, 0.02)      # the stage
    box(0.08, 0.28, 0.85, 8.4, DEEP - 0.35, 0.03, PARQUET)
    if k == 0:
        # A play: a street in a small town, with a balcony and a moon
        box(0.2, DEEP - 0.12, 0.9, 7.9, 0.05, 4.4,
            light('stage sky', '24407c', 0.9))
        ball(6.6, DEEP - 0.2, 4.5, 0.36, light('stage moon', 'fff0c0', 4))
        for x, wide, tall, c in ((0.5, 1.9, 3.0, 'c88850'),
                                 (2.5, 1.7, 2.4, 'a85c4c'),
                                 (4.3, 1.8, 2.8, '7c8c5c')):
            box(x, 3.5, 0.88, wide, 0.3, tall, paint('set' + c, c))
            flat([(x - 0.12, 0.88 + tall), (x + wide + 0.12, 0.88 + tall),
                  (x + wide / 2, 1.6 + tall)], 3.45, 0.35, RUST)
            for i in range(2):
                box(x + 0.25 + i * 0.85, 3.47, 1.9, 0.45, 0.04, 0.6,
                    light('set window', 'ffd070', 3))
        box(0.7, 3.0, 2.35, 1.5, 0.5, 0.08, OAK)
        for i in range(8):
            bar((0.75 + i * 0.2, 3.0, 2.43), (0.75 + i * 0.2, 3.0, 2.95),
                0.02, WHITE)
        box(0.68, 2.97, 2.95, 1.55, 0.06, 0.06, WHITE)
        for x in (0.15, 7.5):
            curtains(x, 0.95, high - 1.5, 0.88, seat, 0.2)
        box(0.1, 0.9, high - 0.85, 8.4, 0.1, 0.85, seat)
        for i in range(14):
            ball(0.4 + i * 0.6, 0.9, high - 0.87, 0.24, seat, 0.5)
        place(3.6, 1.8, 'talk', 1, staff=True, seat=0.88)
        place(4.9, 1.8, 'talk', -1, staff=True, seat=0.88)
    else:
        # Wooden waves that carry the sound, and a grand piano
        for i in range(11):
            box(0.2 + i * 0.76, DEEP - 0.3 - 0.14 * (i % 2), 0.88, 0.7, 0.2,
                4.3 - 0.06 * abs(i - 5), OAK, 0.03)
        flat([(3.0, 1.72), (3.0, 1.98), (5.3, 1.98), (5.3, 1.72)], 1.6, 1.5,
             BLACK)
        flat([(3.0, 1.98), (3.0, 2.04), (4.95, 3.0), (5.35, 2.75),
              (5.3, 1.98)], 3.08, 0.05, BLACK)
        bar((4.6, 2.3, 1.98), (4.6, 3.05, 2.7), 0.02, BRASS)
        box(3.05, 1.75, 1.985, 2.2, 1.2, 0.01, BRASS)
        for x in (3.15, 4.2, 5.1):
            round_(x, 2.0, 0.88, 0.05, 0.85, BLACK)
        box(2.72, 1.7, 1.66, 0.34, 1.3, 0.07, WHITE)
        round_(2.15, 2.2, 0.88, 0.2, 0.5, BLACK)
        place(2.2, 2.2, 'sit', 1, staff=True, seat=0.9)
        for i in range(4):                          # chairs and stands
            x = 5.9 + (i % 2) * 1.0
            y = 1.3 + (i // 2) * 1.3
            chair(x, y, 0.88, BLACK, 90)
            bar((x - 0.45, y, 0.88), (x - 0.45, y, 1.9), 0.014, STEEL)
            box(x - 0.52, y - 0.2, 1.85, 0.03, 0.42, 0.3, WHITE)
            place(x, y, 'sit', -1, staff=True, seat=0.88)
        for i in range(5):                          # sound panels
            p = box(0.5 + i * 1.6, 1.4, 4.9 + 0.1 * (i % 2), 1.4, 1.9, 0.06,
                    OAK, 0.02)
            p.rotation_euler = (0, math.radians(-8 + 4 * i), 0)
    for i in range(4):
        x = 1.4 + i * 1.8
        round_(x, 1.0, high - 0.5, 0.12, 0.3, BLACK)
        lamp(x, 1.4, high - 0.6, 90, 'ffe4c0', 0.7)
    rows = 8
    for r in range(rows):
        x, z = 10.2 + r * 1.45, 0.12 + r * 0.3
        box(x - 0.45, 0.2, 0, 1.5 if r < rows - 1 else 5, DEEP - 0.2,
            z + 0.01, DARK)
        box(x - 0.47, 0.18, z - 0.02, 0.03, DEEP - 0.3, 0.03, WARM)
        for y in (0.9, 1.7, 2.5, 3.3):
            box(x - 0.1, y, z + 0.38, 0.48, 0.6, 0.12, seat, 0.04)
            b = box(x + 0.32, y, z + 0.4, 0.12, 0.6, 0.62, seat, 0.05)
            b.rotation_euler = (0, math.radians(8), 0)
        for y in (0.85, 1.65):
            place(x + 0.08, y, 'sit', -1, seat=z)
    # The balcony at the back
    box(15.2, 1.9, 3.25, 7, DEEP - 1.9, 0.18, WALNUT, 0.02)
    box(15.2, 1.86, 3.4, 7, 0.08, 0.62, wall, 0.02)
    box(15.15, 1.82, 4.0, 7, 0.14, 0.06, BRASS, 0.01)
    for i in range(6):
        ball(15.8 + i * 1.05, 1.82, 3.72, 0.08, light('box light', tone, 5))
        box(16.0 + i * 1.0, 3.0, 3.75, 0.5, 0.6, 0.75, seat, 0.05)
        place(16.25 + i, 2.8, 'sit', -1, low=0.46, seat=3.43)
    lamp(18.5, 1.6, 3.1, 40, 'ffd8a8', 4)
    for x in (10.6, 13.4):
        box(x, DEEP - 0.12, 3.2, 0.18, 0.08, 0.6, BRASS, 0.02)
        lamp(x + 0.09, DEEP - 0.35, 3.9, 16, wide=0.2)
    sign(name, 12.2, 4.75, 0.5, tone, 6)
    fill(12, STEP, 22, 46, 'ffd8b8')


def disco(w, k):
    one, two, three, name = [
        ('e040b0', '4080ff', '40e0d0', 'PULSE'),
        ('ff8030', 'f0d040', 'd83060', 'SUNSET')][k]
    dark = textured('disco wall%d' % k, ['201c34', '34201c'][k],
                    ['2a2444', '422a24'][k], 0.8, 2)
    shell(w, dark, textured('disco floor', '24242c', '30303a', 0.3, 6))
    tones = [light('tile ' + c, c, 2.2) for c in (one, two, three)]
    for i in range(8):                              # the floor lights up
        for j in range(4):
            box(3.7 + i * 0.86, 0.5 + j * 0.8, 0.012, 0.82, 0.76, 0.03,
                tones[(i * 2 + j) % 3], 0.01)
    # The desk of the DJ
    box(0.5, 2.6, 0, 2.6, 0.8, 1.05, BLACK, 0.03)
    for i in range(12):
        h = 0.15 + 0.6 * abs(math.sin(i * 1.3))
        box(0.62 + i * 0.2, 2.57, 0.15, 0.13, 0.03, h, tones[i % 3])
    for x in (0.95, 2.35):
        round_(x, 3.0, 1.06, 0.26, 0.03, STEEL)
        round_(x, 3.0, 1.09, 0.23, 0.012, BLACK)
        round_(x, 3.0, 1.102, 0.07, 0.006, tones[0])
    for x in (0.15, 3.15, 10.85):
        box(x, DEEP - 0.75, 0, 0.5, 0.6, 1.9, BLACK, 0.03)
        for z in (0.35, 0.95, 1.5):
            round_(x + 0.25, DEEP - 0.78, z, 0.19, 0.03, DARK,
                   turn=(math.radians(90), 0, 0))
    sign(name, 7.1, 1.55, 0.62, one, 9)
    for i in range(3):                              # lines along the wall
        box(3.9, DEEP - 0.09, 0.45 + i * 0.32, 6.6, 0.03, 0.05, tones[i])
    bar((4.0, 2, HIGH), (4.0, 2, 2.7), 0.012, STEEL)
    ball(4.0, 2, 2.42, 0.32, tiles('mirrors', 'e8ecf4', '586070', 0.06, 0.07,
                                   0.07, 0.006))
    for i, x in enumerate((4.2, 5.7, 8.5, 10.0)):
        round_(x, 1.6, HIGH - 0.35, 0.1, 0.25, BLACK)
        lamp(x, 1.6, HIGH - 0.4, 60, (one, two, three)[i % 3], 0.4)
    counter(11.7, 2.0, BLACK, STEEL, 2.4)
    for i in range(9):
        round_(11.8 + i * 0.22, DEEP - 0.18, 1.55, 0.04, 0.26, tones[i % 3])
    box(11.6, DEEP - 0.3, 1.5, 2.2, 0.25, 0.04, STEEL)
    lamp(7, 1.4, HIGH - 0.1, 26, 'c8c0ff', 6)
    fill(w / 2, 0, w, 22, 'b0a8e0')
    place(1.8, 3.6, 'hold', 0, 1.1, True)
    place(12.8, 3.3, 'stand', 0, 1.07, True)
    for x, y, side in ((4.6, 1.3, 1), (5.6, 2.2, -1), (6.6, 1.1, 1),
                       (7.7, 2.3, -1), (8.7, 1.3, -1), (9.7, 2.0, 1)):
        place(x, y, 'talk', side)
    place(11.6, 1.7, 'hold', -1)


def library(w, k):
    wall, wood, green = [
        (CREAM, WALNUT, paint('reading lamp', '2c6c4c')),
        (textured('library blue', '6c8898', '7c98a6', 0.9, 2), OAK,
         paint('reading lamp 2', 'c86c30'))][k]
    shell(w, wall, PARQUET)
    books(0.2, 4.6, 7, 0.12, wood)
    books(9.3, 4.5, 7, 0.12, wood)
    # The ladder on its rail
    bar((0.2, DEEP - 0.42, 2.45), (4.8, DEEP - 0.42, 2.45), 0.018, BRASS)
    for a in (3.0, 3.42):
        bar((a, 3.05, 0), (a, DEEP - 0.44, 2.45), 0.02, OAK)
    for i in range(7):
        t = (i + 1) / 8
        bar((3.0, 3.05 + 0.7 * t, 2.45 * t), (3.42, 3.05 + 0.7 * t, 2.45 * t),
            0.016, OAK)
    window(5.3, 0.95, 3.4, 1.7)
    box(5.2, 3.6, 0.42, 3.6, 0.55, 0.09, wood, 0.02)     # a seat below it
    box(5.25, 3.62, 0.5, 3.5, 0.5, 0.1, RUST if k == 0 else LINEN, 0.04)
    place(6.1, 3.4, 'front', 0, seat=0.08)
    table(5.0, 1.5, 4.1, 1.1, wood)                      # the long table
    for i in range(3):
        x = 5.7 + i * 1.35
        round_(x, 2.0, 0.74, 0.08, 0.02, BRASS)
        bar((x, 2.0, 0.74), (x, 2.0, 1.12), 0.012, BRASS)
        box(x - 0.2, 1.93, 1.1, 0.4, 0.14, 0.09, green, 0.03)
        lamp(x, 2.0, 1.08, 6, wide=0.3)
        o = box(x + 0.24, 1.68, 0.745, 0.32, 0.24, 0.02, WHITE)
        o.rotation_euler = (0, 0, 0.2 - 0.2 * i)
    for x, turn, side in ((4.62, 90, 1), (9.45, -90, -1)):
        chair(x, 2.05, 0, wood, turn)
        place(x, 2.0, 'sit', side)
    counter(10.6, 2.4, wood, TERRAZZO, 2.0)
    for i in range(5):
        box(10.8 + 0.02 * (i % 2), 2.2, 1.07 + i * 0.05, 0.36, 0.26, 0.045,
            _cloth(['a8443a', '3a4660', 'c89a4c', '2c5a4c', 'e8dcc4'][i]))
    screen(12.2, 2.35, 1.12, 0.5, 0.36)
    sofa(1.0, 1.7, 1.7, FABRIC if k == 0 else RUST, LINEN)
    place(1.9, 1.85, 'front', 0, seat=0.02)
    ball(3.5, 1.9, 0.86, 0.3, paint('globe', '3c84a8'))
    round_(3.5, 1.9, 0, 0.03, 0.6, BRASS)
    round_(3.5, 1.9, 0, 0.2, 0.03, BRASS)
    for x in (2.4, 7.0, 11.6):
        pendant(x, 2.0, 2.2, 44, BRASS)
    fill(w / 2, 0, w, 34)
    place(11.5, 2.9, 'stand', 0, 1.07, True)
    place(8.9, 3.1, 'back', 2)


def art_gallery(w, k):
    shell(w, WHITE if k == 0 else textured('gallery grey', '5c6068',
                                           '686c74', 0.9, 2),
          textured('gallery floor', 'b8b0a4', 'c4bcb0', 0.25, 4))
    frames = [BLACK, BRASS]
    y = DEEP - 0.1

    def frame(x, z, wide, tall, ground):
        box(x - 0.05, y + 0.02, z - 0.05, wide + 0.1, 0.06, tall + 0.1,
            frames[k])
        box(x, y, z, wide, 0.04, tall, ground)

    # Our own paintings: shapes, a landscape, stripes, and a round one
    frame(0.7, 0.85, 1.9, 1.5, LINEN)
    for cx, cz, r, c in ((1.2, 1.5, 0.42, 'd84838'), (1.9, 1.75, 0.3,
                         '2c5a9c'), (1.75, 1.2, 0.24, 'f0b830')):
        ball(cx, y - 0.01, cz, r, paint('dot' + c, c)).scale = (1, 0.05, 1)
    frame(3.4, 0.75, 2.6, 1.7, paint('sky', '88b8d0'))
    for i, c in enumerate(('6c94a8', '4c7c74', '2c5848')):
        flat([(3.4, 0.76), (3.4, 1.45 - i * 0.2), (4.1, 1.75 - i * 0.28),
              (4.8, 1.4 - i * 0.18), (5.4, 1.7 - i * 0.3), (6.0, 1.35 - i *
              0.18), (6.0, 0.76)], y - 0.02 - i * 0.01, 0.01,
             paint('hill' + c, c))
    ball(5.3, y - 0.01, 2.1, 0.16, paint('sun', 'f8e0a0')).scale = (1, .05, 1)
    frame(8.3, 0.75, 1.5, 1.7, BLACK)
    for i, c in enumerate(('e07030', 'f0c040', 'e8e0d0', '3c8c8c', '7c4c8c')):
        box(8.4 + i * 0.28, y - 0.02, 0.85, 0.22, 0.02, 0.5 + 0.22 * i,
            paint('stripe' + c, c))
    ball(11.0, y, 1.6, 0.85, frames[k]).scale = (1, 0.06, 1)
    ball(11.0, y - 0.02, 1.6, 0.78, paint('deep', '24406c')).scale = (1, .06,
                                                                      1)
    for i in range(9):
        a = i * 0.7
        ball(11 + 0.5 * math.cos(a) * i / 9, y - 0.05, 1.6 + 0.5 * math.sin(a)
             * i / 9, 0.09, paint('star', 'f0d890')).scale = (1, 0.2, 1)
    # Two sculptures
    box(6.6, 1.9, 0, 0.8, 0.7, 0.75, LINEN, 0.01)
    if k == 0:
        for i in range(5):
            ring(7.0, 2.25, 1.05 + i * 0.17, 0.3 - 0.04 * i, BRASS, 0.05)
    else:
        for i in range(7):
            b = box(6.72 + 0.03 * i, 2.0, 0.76 + i * 0.16, 0.5, 0.5, 0.15,
                    paint('stack%d' % i, ['d84838', 'e07030', 'f0b830',
                                          '5ca048', '3c8cc0', '4c5ca8',
                                          '8c4c98'][i]), 0.01)
            b.rotation_euler = (0, 0, 0.2 * i)
    box(12.5, 1.8, 0, 0.9, 0.8, 0.35, LINEN, 0.01)
    for i in range(3):
        ball(12.95 + 0.07 * (i - 1), 2.2, 0.7 + i * 0.52, 0.36 - 0.07 * i,
             textured('marble', 'd8d4cc', 'f0ece4', 0.15, 3), 1.05)
    box(3.7, 1.7, 0.4, 2.0, 0.55, 0.1, BLACK, 0.02)
    for a in (3.85, 5.45):
        box(a, 1.75, 0, 0.08, 0.45, 0.4, BLACK)
    place(4.6, 1.75, 'back', 2, seat=0)
    for x in (1.65, 4.7, 7.0, 9.05, 11.0, 12.9):
        round_(x, 2.7, HIGH - 0.24, 0.07, 0.2, BLACK)
        lamp(x, 2.9, HIGH - 0.27, 34, 'fff0dc', 0.4)
    box(0.3, 2.68, HIGH - 0.06, w - 0.6, 0.05, 0.05, BLACK)
    fill(w / 2, 0, w, 46, 'fff4e8')
    place(1.6, 2.2, 'back', 2)
    place(8.7, 2.2, 'stand', 0)
    place(10.4, 2.0, 'talk', 1)
    place(11.3, 2.0, 'talk', -1)


def conference(w, k):
    wall, seat = [(textured('meeting', 'c4ccd0', 'd0d6da', 0.9, 2), FABRIC),
                  (textured('meeting warm', 'd4c4a8', 'dccfb6', 0.9, 2),
                   RUST)][k]
    shell(w, wall, CARPET)
    # The hall, with a speaker
    box(0.08, 1.0, 0, 3.4, DEEP - 1.05, 0.28, WALNUT, 0.02)
    screen(0.5, DEEP - 0.14, 0.95, 2.9, 1.65)
    for i in range(6):
        box(0.9 + i * 0.4, DEEP - 0.17, 1.15, 0.26, 0.01, 0.22 + 0.16 * i,
            light('chart%d' % (i % 2), ['ffffff', 'ffb040'][i % 2], 2))
    box(3.0, 1.9, 0.28, 0.5, 0.5, 1.0, OAK, 0.02)
    place(2.7, 1.9, 'talk', 1, staff=True, seat=0.28)
    for r in range(6):
        x = 4.7 + r * 0.98
        for y in (0.9, 1.8, 2.7):
            chair(x, y, 0, seat, -90)
        place(x, 0.9, 'sit', -1)
        if r % 2:
            place(x, 1.8, 'sit', -1)
    # A meeting room behind glass
    for a in (10.7, 17.3):
        box(a, 0.3, 0, 0.05, DEEP - 0.35, HIGH, GLASS)
        box(a - 0.01, 0.28, 0, 0.07, 0.06, HIGH, BLACK)
    table(11.7, 1.4, 4.4, 1.3, OAK)
    for i in range(4):
        x = 12.2 + i * 1.05
        chair(x, 3.0, 0, seat, 0)
        if i % 2 == 0:
            place(x, 2.95, 'front', 0, 0.74)
        box(x - 0.18, 2.25, 0.745, 0.36, 0.25, 0.015, WHITE)
        round_(x + 0.3, 2.0, 0.745, 0.035, 0.1, GLASS)
    chair(11.25, 2.0, 0, seat, 90)
    place(11.25, 1.95, 'sit', 1)
    chair(16.6, 2.0, 0, seat, -90)
    place(16.6, 1.95, 'sit', -1)
    box(12.0, DEEP - 0.1, 0.95, 3.9, 0.05, 1.45, WHITE, 0.01)
    for i, c in enumerate(('f0c040', '60b8d8', 'e87878', '80c070', 'f0c040',
                           '60b8d8', 'e87878')):
        box(12.3 + (i % 5) * 0.62, DEEP - 0.12, 1.85 - (i // 5) * 0.55, 0.42,
            0.02, 0.36, paint('note' + c, c))
    # Coffee for the break
    box(18.0, 3.2, 0, 1.8, 0.7, 0.95, WALNUT, 0.02)
    box(18.2, 3.35, 0.95, 0.5, 0.4, 0.5, STEEL, 0.03)
    for i in range(6):
        round_(18.95 + (i % 3) * 0.18, 3.4 + (i // 3) * 0.2, 0.95, 0.05, 0.1,
               WHITE)
    place(18.7, 2.3, 'hold', 1)
    place(19.5, 2.1, 'hold', -1)
    sign('HALL A', 6.9, 2.0, 0.3, 'c8e0ff', 4)
    strips(w, 3.0, 40)
    fill(w / 2, 0, w, 26, 'f4f4ff')


def shared_office(w, k):
    wall, accent = [(BRICK, YELLOW), (textured('studio', 'c8d4c4', 'd4decf',
                                               0.9, 2),
                                      paint('coral', 'e06c50'))][k]
    shell(w, wall, textured('studio floor', 'b8a080', 'c8b090', 0.5, 3,
                            (1, 12, 12), 0.1))
    window(0.6, 0.95, 2.8, 1.6)
    # A telephone booth, a long table with laptops, a corner to sit
    box(3.9, 2.7, 0, 1.3, 1.4, 2.35, accent, 0.03)
    box(4.0, 2.67, 0.1, 1.1, 0.05, 2.1, GLASS)
    box(4.05, 3.9, 0.1, 1.0, 0.1, 2.1, DARK)
    lamp(4.5, 3.2, 2.2, 14)
    table(5.9, 1.6, 5.2, 1.2, OAK)
    for i in range(4):
        x = 6.5 + i * 1.3
        chair(x, 3.1, 0, [WHITE, accent][i % 2], 0)
        box(x - 0.18, 2.3, 0.745, 0.36, 0.25, 0.015, STEEL)
        s = box(x - 0.18, 2.28, 0.75, 0.36, 0.015, 0.25, STEEL)
        s.rotation_euler = (math.radians(12), 0, 0)
        if i != 2:
            place(x, 3.05, 'front', 0, 0.74)
        round_(x + 0.36, 2.1, 0.745, 0.04, 0.09, [RED, WHITE, FABRIC,
                                                  accent][i])
    for x in (7.2, 9.8):
        pendant(x, 2.1, 1.95, 32, BLACK)
    words('GOOD IDEAS', 8.5, DEEP - 0.08, 1.8, 0.42, WHITE if k == 0 else
          paint('coral', 'e06c50'))
    sofa(11.9, 2.7, 2.0, FABRIC, RUST if k == 0 else LINEN)
    round_table(12.6, 1.6, 0.4, OAK, 0.42)
    place(12.6, 2.9, 'front', 0, seat=0.02)
    books(14.3, 1.4, 5, 0.1, OAK)
    plant(11.5, 3.6, 0, 1.7)
    plant(0.6, 3.4, 0, 1.5)
    desk(1.3, 1, OAK, 1.6)
    place(3.6, 1.6, 'hold', 1)
    spots(w, 2.6, 40)
    fill(w / 2, 0, w, 26)


# #pragma mark - high up


def panorama_bar(w, k):
    # A glass pavilion: the sky is behind it, so there is no back wall.
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0.05, 0.05, 0, w - 0.1, DEEP - 0.1, 0.03, PARQUET)
    top = 2.75
    for i in range(6):
        x = 0.1 + i * (w - 0.26) / 5
        box(x, DEEP - 0.14, 0, 0.07, 0.08, top, WHITE)
        if i in (0, 5):
            box(x, 0.1, 0, 0.07, 0.08, top, WHITE)
    box(-0.0, 0.0, top, w, DEEP, 0.16, WHITE, 0.03)
    box(0.0, -0.02, top + 0.02, w, 0.03, 0.05, light('edge', 'ffd8a0', 6))
    box(0.1, DEEP - 0.1, 0.06, w - 0.2, 0.02, 0.9, GLASS)
    box(0.1, DEEP - 0.12, 0.96, w - 0.2, 0.05, 0.04, STEEL)
    counter(4.8, 4.4, paint('bar front', '2c4a5c'), WALNUT, 2.2, True)
    for i in range(5):
        x = 5.2 + i * 0.9
        round_(x, 1.6, 0.72, 0.18, 0.07, RUST)
        round_(x, 1.6, 0, 0.025, 0.72, STEEL)
        if i % 2 == 0:
            place(x, 1.58, 'sit', 1 if i < 3 else -1, seat=0.32)
    bar((4.8, 2.6, top), (4.8, 2.6, 2.05), 0.014, BRASS)
    bar((9.2, 2.6, top), (9.2, 2.6, 2.05), 0.014, BRASS)
    box(4.7, 2.45, 2.02, 4.6, 0.3, 0.03, BRASS)
    for i in range(18):
        round_(4.9 + i * 0.25, 2.6, 2.05, 0.035, 0.24, [
            material('green bottle', rgb('1c4a30'), 0.1), BRASS, RUST,
            WHITE][i % 4])
    for x in (1.5, 12.4):
        round_table(x, 2.2, 0.42, WALNUT)
        for a, t in ((-0.72, 90), (0.72, -90)):
            chair(x + a, 2.2, 0, paint('bar chair', 'c8683c'), t)
            place(x + a, 2.15, 'sit', 1 if a < 0 else -1)
        round_(x, 2.2, 0.74, 0.05, 0.12, light('candle', 'ffb860', 6))
    for x in (0.6, 13.4):
        plant(x, 3.5, 0, 1.2)
    for x in (1.5, 4.5, 7, 9.5, 12.4):
        pendant(x, 2.0, 2.15, 16, BRASS)
    place(7.0, 3.1, 'stand', 0, 1.07, True)
    place(10.6, 1.5, 'hold', -1)
    fill(w / 2, 0, w, 24)


def observatory(w, k):
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0, 0.05, 0, w, DEEP - 0.1, 0.05, TERRAZZO)
    # The round house, cut open: the back of the wall and of the dome
    wall = textured('observatory', 'dcd8cc', 'e8e4da', 0.8, 2)
    r, cy, low = 4.3, 2.1, 1.75
    n = 40
    for i in range(n):
        a = math.pi * i / n
        x = w / 2 + r * math.cos(a)
        p = box(-0.18, -0.05, 0, 0.36, 0.1, low, wall)
        p.location = (x, cy + 1.95 * math.sin(a), 0.05)
        p.rotation_euler = (0, 0, math.atan2(1.95 * math.cos(a), -r *
                                             math.sin(a)))
    metal = material('dome', rgb('9ab0bc'), 0.3, Metallic=0.6)
    inside = textured('night dome', '1c2c50', '24365c', 0.9, 3)
    for i in range(16):
        t0, t1 = (math.pi * j / 16 for j in (i, i + 1))
        if i in (9, 10):                    # the opening to the sky
            continue
        for rr, m, off in ((r, metal, 0.25), (r - 0.1, inside, 0.2)):
            pts = [(w / 2 + rr * math.cos(t0), low + rr * 0.86 * math.sin(t0)),
                   (w / 2 + rr * math.cos(t1), low + rr * 0.86 * math.sin(t1)),
                   (w / 2 + (rr - 0.09) * math.cos(t1), low + (rr - 0.09) *
                    0.86 * math.sin(t1)),
                   (w / 2 + (rr - 0.09) * math.cos(t0), low + (rr - 0.09) *
                    0.86 * math.sin(t0))]
            flat(pts, 1.6 - off, 2.4, m)
    ring(w / 2, 1.2, low, 0.01, BRASS)
    box(w / 2 - r - 0.1, 1.2, low - 0.05, 2 * r + 0.2, 0.14, 0.14, BRASS)
    # The telescope looks through the opening.
    at = (w / 2 + 0.6, 2.3, 1.55)
    way = (math.cos(math.radians(112)), 0, math.sin(math.radians(112)))
    def along(t, y=0.0):
        return (at[0] + way[0] * t, at[1] + y, at[2] + way[2] * t)
    round_(at[0], at[1], 0.05, 0.42, 0.9, BLUEGRAY, 0.24)
    ball(at[0], at[1], 1.2, 0.32, STEEL)
    bar(along(-0.9), along(2.1), 0.27, WHITE)
    bar(along(1.95), along(2.3), 0.33, paint('rim', '24507c'))
    bar(along(-1.2), along(-0.85), 0.1, BLACK)
    bar(along(-0.3, -0.36), along(1.0, -0.36), 0.07, BRASS)
    screen(1.9, 2.9, 0.95, 0.7, 0.45)
    box(1.7, 2.7, 0, 1.1, 0.6, 0.85, BLUEGRAY, 0.02)
    lamp(w / 2 - 1.8, 1.6, 3.0, 34, 'a8c0ff', 1.5)
    lamp(w / 2 + 2.0, 1.5, 2.6, 30, 'ffd8a0', 1.0)
    fill(w / 2, 0, w, 26, 'c8d4ff')
    place(w / 2 + 1.25, 1.8, 'stand', -1)
    place(2.6, 2.0, 'back', 2, 0, True)
    place(3.6, 1.4, 'talk', 1)


def turbine(w, k):
    box(0, 0, -SLAB, w, DEEP, SLAB, CONCRETE)
    box(0, 0.02, 0, w, 0.1, 0.18, CONCRETE, 0.01)
    round_(w / 2, 2.1, 0, 0.6, 0.25, CONCRETE)
    round_(w / 2, 2.1, 0.25, 0.17, 3.85, WHITE, 0.1)
    round_(w / 2, 2.35, 3.98, 0.2, 0.75, WHITE, 0.14,
           turn=(math.radians(90), 0, 0))
    box(w - 0.9, 2.6, 0, 0.6, 0.5, 0.9, paint('box', '3c7a5c'), 0.03)
    ball(w - 0.6, 2.58, 0.72, 0.04, light('power', '60ff90', 8))


# In a third of a turn it looks the same again, so a few pictures will do.
def blades(w, k):
    turn = 20 + 120 * k / 6
    ball(w / 2, 1.55, 4.15, 0.19, WHITE)
    for i in range(3):
        a = math.radians(90 + 120 * i + turn)
        dx, dz = math.cos(a), math.sin(a)
        px, pz = -dz, dx
        c = (w / 2, 4.15)
        flat([(c[0] + dx * 0.12 + px * 0.05, c[1] + dz * 0.12 + pz * 0.05),
              (c[0] + dx * 0.5 + px * 0.17, c[1] + dz * 0.5 + pz * 0.17),
              (c[0] + dx * 1.88 + px * 0.02, c[1] + dz * 1.88 + pz * 0.02),
              (c[0] + dx * 1.88 - px * 0.03, c[1] + dz * 1.88 - pz * 0.03),
              (c[0] + dx * 0.12 - px * 0.05, c[1] + dz * 0.12 - pz * 0.05)],
             1.52, 0.05, WHITE)


# What stands in a lobby, on its own: the lobby shows behind it.
def lobby_art(w, k):
    if k == 0:                              # a ribbon of brass
        box(2.9, 1.7, 0, 2.2, 0.9, 0.32, BLACK, 0.02)
        last = None
        for i in range(61):
            t = i / 60
            a = t * math.pi * 3
            p = (4 + 0.85 * math.cos(a) * (1 - 0.45 * t), 2.15 + 0.25 *
                 math.sin(a), 0.36 + 1.95 * t)
            if last:
                bar(last, p, 0.085, BRASS)
            last = p
        lamp(4, 0.8, 2.8, 30)
    elif k == 1:                            # a fountain
        for r, z, h in ((1.45, 0, 0.42), (0.75, 0.42, 0.55), (0.38, 0.97,
                                                              0.42)):
            round_(4, 2.2, z, r, h, TERRAZZO, r * 0.94 if z == 0 else r * 1.1)
            round_(4, 2.2, z + h - 0.03, r * 0.9, 0.04, material(
                'fountain', rgb('58a8c8'), 0.03))
        for i in range(60):
            a = i * 2.4
            t = (i % 10) / 9
            ball(4 + math.cos(a) * 0.62 * t, 2.2 + math.sin(a) * 0.4 * t,
                 1.45 + 0.62 * (1 - (2 * t - 0.75) ** 2), 0.035, GLASS)
        lamp(4, 1.0, 1.6, 22, 'c0e8ff')
    elif k == 2:                            # shapes that hang and turn
        bar((4, 2.1, HIGH), (4, 2.1, 2.5), 0.01, BLACK)
        for z, a, b, one, two in ((2.5, 2.4, 5.4, 'd84838', None),
                                  (2.1, 4.5, 6.2, 'f0b830', '3c8cc0'),
                                  (1.65, 1.9, 3.1, '5ca048', 'e07030')):
            bar((a, 2.1, z), (b, 2.1, z), 0.014, BLACK)
            for x, c in ((a, one), (b, two)):
                if c is None:
                    continue
                bar((x, 2.1, z), (x, 2.1, z - 0.22), 0.007, BLACK)
                ball(x, 2.1, z - 0.42, 0.27, paint('mobile' + c, c)).scale = (
                    1, 0.12, 0.8)
        bar((2.4, 2.1, 2.5), (2.5, 2.1, 1.65), 0.007, BLACK)
        bar((5.4, 2.1, 2.5), (5.35, 2.1, 2.1), 0.007, BLACK)
        lamp(4, 1.0, 2.9, 20)
    else:                                   # an old tree in a round bench
        round_(4, 2.2, 0, 1.35, 0.46, OAK)
        round_(4, 2.2, 0.44, 0.95, 0.06, SOIL)
        tree(4, 2.2, 2.6)
        lamp(4, 0.8, 2.9, 34)
        place(3.2, 1.05, 'front', 0, seat=0.02)


# #pragma mark - the finer class


MARBLE = textured('fine marble', 'd8d2c8', 'f0ece4', 0.12, 2)
# A deep green one with brass, and a light one with blue
FINE = [
    dict(wall=textured('fine wall', '3c4a56', '465662', 0.9, 2),
         velvet=textured('fine velvet', '1f4c4a', '2a605c', 0.9, 30,
                         bump=0.4), kitchen='1e3a44', pillow='d0a040',
         rug=('c8b890', 'dccca4'), curtain=LINEN, wood=WALNUT, panel=OAK,
         art=('d8a860', '1f4c4a')),
    dict(wall=textured('fine light', 'd4ccbc', 'ded6c8', 0.9, 2),
         velvet=textured('fine blue', '2c4c80', '365a94', 0.9, 30, bump=0.4),
         kitchen='e8e4dc', pillow='e0b0a0', rug=('8c98a8', 'a4b0bc'),
         curtain=textured('fine drape', '486088', '54709c', 0.9, 20),
         wood=OAK, panel=WHITE, art=('2c4c80', 'e8c8a0'))]


def chandelier(x, y, z, r=0.4):
    bar((x, y, HIGH), (x, y, z), 0.012, BRASS)
    ring(x, y, z, r, BRASS, 0.018)
    for i in range(10):
        a = i * math.pi / 5
        ball(x + r * math.cos(a), y + 0.25 * math.sin(a), z, 0.055, WARM)
    lamp(x, y, z - 0.08, 46, wide=0.8)


def fine_shell(w, s):
    shell(w, s['wall'], PARQUET)
    n = int(w / 1.5)
    for i in range(n):              # panels on the wall
        box(0.15 + i * (w - 0.2) / n, DEEP - 0.05, 0.12,
            (w - 0.2) / n - 0.12, 0.03, 0.62, s['panel'], 0.01)


def fine_window(x, w, s):
    window(x, 0.35, w, 2.3)
    curtain(x - 0.35, 0.1, 0.45, 2.7, s['curtain'])
    curtain(x + w - 0.1, 0.1, 0.45, 2.7, s['curtain'])


def fine_kitchen(x, w, s):
    box(x, DEEP - 0.65, 0, w, 0.6, 0.88, paint('fine kitchen', s['kitchen']),
        0.01)
    box(x - 0.05, DEEP - 0.68, 0.88, w + 0.1, 0.63, 0.05, MARBLE)
    box(x, DEEP - 0.05, 0.93, w, 0.02, 0.7, MARBLE)
    jars(x + 0.1, w - 0.2, 1.72, [BRASS, WHITE, s['velvet']])
    for i in range(int(w / 0.7)):
        box(x + 0.25 + i * 0.7, DEEP - 0.68, 0.72, 0.2, 0.015, 0.015, BRASS)
    lamp(x + w / 2, DEEP - 0.3, 1.66, 9, wide=w * 0.9, deep=0.04)


def fine_table(x, s, seats=2):
    round_table(x, 1.9, 0.6, s['wood'])
    for a, t in ((-0.85, 90), (0.85, -90))[:seats]:
        chair(x + a, 1.9, 0, s['velvet'], t)
        place(x + a, 1.85, 'sit', 1 if a < 0 else -1)
    round_(x, 1.9, 0.74, 0.07, 0.22, BRASS)
    for i in range(7):
        ball(x + random.uniform(-.13, .13), 1.9, 1.04 + random.uniform(
            0, .12), 0.05, paint('white petal', 'f0ece8'))


def fine_bed(x, w, s):
    n = int((w + 1.0) / 0.45)
    for i in range(n):              # a soft wall behind it
        box(x - 0.5 + i * (w + 1.0) / n, DEEP - 0.16, 0.3, (w + 1.0) / n -
            0.03, 0.09, 1.55, s['velvet'], 0.05)
    bed(x, w, paint('fine cover', s['pillow']), s['wood'])


def home_small_fine(w, k):
    s = FINE[k]
    fine_shell(w, s)
    fine_bed(0.6, 1.3, s)
    fine_window(3.0, 1.9, s)
    round_table(3.9, 1.9, 0.42, MARBLE)
    chair(3.2, 1.9, 0, s['velvet'], 90)
    place(3.2, 1.85, 'sit', 1)
    fine_kitchen(5.5, 1.35, s)
    chandelier(3.6, 2.0, 2.4, 0.34)
    place(5.9, 2.6, 'back', 2)
    place(2.5, 1.5, 'stand', 1)
    fill(w / 2, 0, w, 28)


def home_medium_fine(w, k):
    s = FINE[k]
    fine_shell(w, s)
    fine_window(3.1, 3.0, s)
    rug(0.5, 1.0, 3.6, 2.0, *s['rug'])
    sofa(0.5, 2.7, 2.3, s['velvet'], paint('fine pillow', s['pillow']))
    round_table(1.7, 1.7, 0.45, MARBLE, 0.4)
    place(1.5, 2.9, 'front', 0, seat=0.02)
    chandelier(4.4, 2.0, 2.35)
    fine_table(4.6, s)
    fine_kitchen(6.6, 2.2, s)
    place(7.6, 2.6, 'back', 2)
    place(3.0, 1.2, 'stand', 1)
    picture(0.9, 1.35, 1.4, 0.95, *s['art'])
    fill(w / 2, 0, w, 30)


def home_large_fine(w, k):
    s = FINE[k]
    fine_shell(w, s)
    fine_window(3.4, 3.4, s)
    rug(0.4, 1.0, 5.6, 2.0, *s['rug'])
    sofa(0.5, 2.7, 2.6, s['velvet'], paint('fine pillow', s['pillow']))
    round_table(1.9, 1.7, 0.5, MARBLE, 0.4)
    place(1.6, 2.9, 'front', 0, seat=0.02)
    place(2.5, 2.9, 'front', 0, seat=0.02)
    # A piano by the window
    flat([(4.3, 0.75), (4.3, 1.0), (6.2, 1.0), (6.2, 0.75)], 2.3, 1.2, BLACK)
    flat([(4.3, 1.0), (4.3, 1.05), (5.9, 1.95), (6.2, 1.7), (6.2, 1.0)], 3.45,
         0.05, BLACK)
    for x in (4.45, 5.3, 6.05):
        round_(x, 2.6, 0, 0.05, 0.75, BLACK)
    box(4.0, 2.35, 0.7, 0.34, 1.1, 0.07, WHITE)
    round_(3.6, 2.8, 0, 0.2, 0.5, s['velvet'])
    place(3.6, 2.7, 'sit', 1)
    chandelier(5.4, 2.0, 2.45, 0.3)
    fine_table(8.3, s)
    chandelier(8.3, 2.0, 2.35)
    fine_kitchen(9.9, 2.8, s)
    place(11.2, 2.6, 'back', 2)
    picture(0.9, 1.35, 1.6, 0.95, *s['art'])
    fill(w / 2, 0, w, 40)


def office_fine(w, k):
    s = FINE[k]
    shell(w, textured('fine office%d' % k, ['d8d0c0', 'c4ccd4'][k],
                      ['e2dbcc', 'd0d8de'][k], 0.9, 2),
          textured('fine carpet', '2c3a48', '384858', 0.98, 90, bump=0.6))
    window(0.5, 0.3, 4.4, 2.4)
    for i in range(12):
        box(5.3 + i * 0.22, DEEP - 0.09, 0, 0.17, 0.05, HIGH, WOOD_UP, 0.006)
    desk(1.1, 1, s['wood'], 1.7)
    desk(4.0, -1, s['wood'], 1.7)
    cabinet(5.6, 2.0, 0.8, s['wood'], 3)
    round_(6.1, DEEP - 0.3, 0.8, 0.12, 0.3, BRASS, 0.05)
    plant(7.45, 3.5, 0, 1.7, BRASS)
    picture(5.9, 1.4, 1.4, 0.9, *s['art'])
    chandelier(3.0, 2.0, 2.45, 0.5)
    pendant(6.6, 2.0, 2.2, 24, BRASS)
    place(6.3, 1.8, 'stand', -1)
    place(3.0, 1.2, 'hold', 1)
    fill(w / 2, 0, w, 30)


HOTEL_FINE = [('4c2c38', '583444'), ('2c4458', '365068')]


def hotel_fine_shell(w, k):
    shell(w, textured('fine hotel%d' % k, *HOTEL_FINE[k], 0.9, 2), textured(
        'fine hotel carpet', 'b8a888', 'c8b898', 0.98, 60, bump=0.5))


def hotel_single_fine(w, k, messy=False):
    s = FINE[k]
    hotel_fine_shell(w, k)
    fine_bed(0.6, 1.1, s)
    if messy:
        bed(0.6, 1.1, paint('fine cover', s['pillow']), s['wood'], True)
    window(2.6, 0.4, 1.0, 2.2)
    curtain(2.4, 0.1, 0.35, 2.7, s['curtain'])
    round_table(3.1, 2.0, 0.32, MARBLE, 0.5)
    chandelier(1.8, 1.9, 2.45, 0.28)
    place(2.4, 1.6, 'stand', 0)
    fill(w / 2, 0, w, 18)


def hotel_double_fine(w, k, messy=False):
    s = FINE[k]
    hotel_fine_shell(w, k)
    fine_bed(1.1, 1.7, s)
    if messy:
        bed(1.1, 1.7, paint('fine cover', s['pillow']), s['wood'], True)
    bedside(0.35)
    bedside(3.1)
    window(3.95, 0.4, 1.5, 2.2)
    curtain(3.7, 0.1, 0.4, 2.7, s['curtain'])
    curtain(5.35, 0.1, 0.4, 2.7, s['curtain'])
    round_table(4.7, 2.0, 0.36, MARBLE, 0.5)
    round_(4.7, 2.0, 0.5, 0.1, 0.18, STEEL)
    chandelier(2.7, 1.9, 2.45, 0.34)
    place(4.0, 1.5, 'stand', 1)
    place(3.6, 1.5, 'talk', 1)
    fill(w / 2, 0, w, 24)


def hotel_suite_fine(w, k, messy=False):
    s = FINE[k]
    hotel_fine_shell(w, k)
    fine_bed(0.9, 1.9, s)
    if messy:
        bed(0.9, 1.9, paint('fine cover', s['pillow']), s['wood'], True)
    bedside(3.0)
    fine_window(4.1, 2.4, s)
    # A bath on feet, by the window
    flat([(4.5, 0.78), (4.62, 0.4), (4.85, 0.18), (5.75, 0.18), (5.98, 0.4),
          (6.1, 0.78)], 1.6, 0.85, WHITE)
    box(4.44, 1.55, 0.76, 1.72, 0.95, 0.06, WHITE, 0.03)
    for i in range(9):
        ball(4.7 + i * 0.15, 1.95 + 0.1 * (i % 2), 0.83, 0.1, LINEN, 0.7)
    bar((6.02, 2.2, 0.8), (6.02, 2.2, 1.15), 0.02, BRASS)
    bar((6.02, 2.2, 1.15), (5.8, 2.2, 1.1), 0.02, BRASS)
    for x in (4.8, 5.8):
        ball(x, 1.8, 0.08, 0.08, BRASS)
    sofa(7.2, 2.7, 2.2, s['velvet'], LINEN)
    round_table(8.2, 1.7, 0.42, MARBLE, 0.42)
    place(8.0, 2.9, 'front', 0, seat=0.02)
    picture(7.6, 1.4, 1.5, 0.9, *s['art'])
    chandelier(3.2, 1.9, 2.4, 0.34)
    chandelier(8.2, 1.9, 2.4, 0.34)
    place(6.6, 1.4, 'stand', -1)
    fill(w / 2, 0, w, 34)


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
    if parts.SEASON == 3:
        # Snow, but not where people walk and the tram goes
        box(-1, 3.0, 0.1, w + 2, 5, 0.05, SNOW)
        for i in range(int(w * 1.5)):
            ball(i / 1.5 + random.uniform(-.2, .2), 2.38, 0.02,
                 random.uniform(0.16, 0.3), SNOW, 0.4)
    elif parts.SEASON == 2:
        for i in range(int(w * 9)):
            ball(random.uniform(0, w), random.uniform(2.5, 4.5), 0.11, 0.05,
                 paint('fallen', random.choice(['c06020', 'd89830',
                                                '9c3818'])), 0.2)
    elif parts.SEASON == 0:
        for i in range(int(w * 3)):
            a = random.uniform(-0.6, 0.6) + (3 if i % 2 else w - 5)
            ball(a, 4.0 + random.uniform(-.2, .3), 0.18, 0.05, paint(
                'tulip', random.choice(['d84858', 'f0c040', 'e888b0'])))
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
    # The picture is repeated, so no house is cut off by its sides.
    x = 0.3
    while w - x > 4:
        a = min(random.uniform(3.5, 9), w - x - 0.3)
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


# ---- the coast, the mountains and the feasts ----

def house(x, y, w, h, one, two, roof, lit=0.4, step=1.3, gable=True):
    """A small house with a pointed roof, for far away"""
    box(x, y, -2, w, 4, h + 2, textured('h ' + one, one, two, 0.85, 2))
    if gable:
        flat([(x - 0.25, h), (x + w + 0.25, h), (x + w / 2, h + w * 0.55)],
             y - 0.1, 4, paint('r ' + roof, roof))
    warm = light('window lit', 'ffd090', 2.4)
    dark = material('window dark', rgb('4c5c70'), 0.2)
    n = max(1, int((w - 0.6) / step))
    for i in range(n):
        for j in range(max(1, int((h + 0.4) / 1.8))):
            on = parts.EVENING and random.random() < lit
            box(x + (w - n * step) / 2 + i * step + 0.3, y - 0.05,
                j * 1.8 - 0.1, 0.65, 0.05, 1.0, warm if on else dark)


def far(name, day, evening, power=0.5):
    """What lies far away keeps some of the light of the sky."""
    return light(name, evening, power) if parts.EVENING \
        else material(name, rgb(day), 0.8)


def skyline_sea(w, k):
    random.seed(70 + k)
    if k:
        # The sea to the horizon, and what is on it
        box(-1, 50, -4, w + 2, 0.2, 13.5, far(
            'sea far', '6f9fbe', '4c6890'))
        box(-1, 49, -4, w + 2, 0.2, 9.2, far(
            'sea', '4f88ac', '38547c'))
        for _ in range(150):
            z = random.uniform(0.5, 8.6)
            box(random.uniform(0, w - 3), 48, z, random.uniform(0.6, 2.6),
                0.1, 0.05 + 0.06 * (9 - z) / 9, far(
                    'foam', 'a8c8da', '7890b4'))
        for x, s, c in ((17, 1.3, 'e8e4da'), (45, 1.0, 'd86848'),
                        (73, 1.6, 'f0ece4')):
            flat([(x, 7.4), (x + 2.6 * s, 7.4), (x + 3 * s, 7.4 + 0.6 * s),
                  (x - 0.3 * s, 7.4 + 0.6 * s)], 47, 0.2, paint('hull ' + c,
                                                               '3c5068'))
            flat([(x + 1.2 * s, 7.4 + 0.8 * s), (x + 2.9 * s, 7.4 + 0.8 * s),
                  (x + 1.3 * s, 7.4 + 4.4 * s)], 47, 0.1, paint('sail ' + c, c))
            flat([(x + 1.05 * s, 7.4 + 0.8 * s), (x, 7.4 + 0.8 * s),
                  (x + 1.05 * s, 7.4 + 3.6 * s)], 47, 0.1, paint('sail ' + c, c))
        # A lighthouse on a pier
        x = 86
        box(x - 5, 46, 3.5, 12, 1, 2.2, paint('pier', '6c6a66'))
        for i in range(6):
            round_(x, 46, 5.6 + i * 2.1, 1.25 - i * 0.1, 2.1, paint(
                'tower %d' % (i % 2), ('f0ece4', 'c43c30')[i % 2]))
        round_(x, 46, 18.2, 1.1, 0.25, BLACK)
        round_(x, 46, 18.4, 0.6, 1.2, light('beacon', 'ffe8a0',
                                            30 if parts.EVENING else 2))
        round_(x, 46, 19.6, 0.8, 0.7, paint('cap', 'a83028'), top=0.05)
        return
    # Dunes and a row of low houses, open to the sea in two places
    sand = textured('sand', 'd0b98c', 'e0cca4', 0.95, 3, bump=0.6)
    for i in range(34):
        ball(i / 34 * w + random.uniform(-1, 1), 34, -1.6,
             random.uniform(2.6, 4.4), sand, 0.62)
    colors = [('d8dce0', 'e4e8ea', '48586c'), ('e8d8b8', 'f0e4c8', '9c4a34'),
              ('a8c4cc', 'b8d0d8', '50606c'), ('e0b8a0', 'e8c8b4', '7c3c30')]
    x = 3
    while x < w - 7:
        if 24 < x < 36 or 62 < x < 72:
            x += 3
            continue
        a, c = random.uniform(3.4, 5.4), random.choice(colors)
        house(x, 31, a, random.uniform(3.6, 7.4), *c)
        x += a + random.uniform(0.1, 1.2)
    grass = textured('dune grass', '6c7c4c', '94a068', 0.9, 8)
    for _ in range(420):
        a = random.uniform(0.5, w - 0.5)
        bar((a, 29, 0.2), (a + random.uniform(-.5, .5), 29,
                           random.uniform(1.0, 1.9)), 0.035, grass)


def ridge(w, y, low, high, n, mat, snow, seed):
    """A row of peaks that repeats, with snow on the tops"""
    rnd = random.Random(seed)
    tops = []
    for i in range(n):
        x = (i + 0.5 + rnd.uniform(-.2, .2)) * w / n
        tops.append((x, rnd.uniform(low + (high - low) * 0.45, high),
                     w / n * rnd.uniform(0.75, 1.1)))
    for x, h, wide in tops:
        for shift in (-w, 0, w):
            a = x + shift
            if a + wide < -2 or a - wide > w + 2:
                continue
            left = [(a - wide, -3)]
            for i in range(1, 9):
                p = i / 9
                left.append((a - wide * (1 - p) + rnd.uniform(-.5, .5),
                             -3 + (h + 3) * p ** 1.12 + rnd.uniform(-.5, .5)))
            right = [(a + wide, -3)]
            for i in range(1, 9):
                p = i / 9
                right.append((a + wide * (1 - p) + rnd.uniform(-.5, .5),
                              -3 + (h + 3) * p ** 1.12 + rnd.uniform(-.5, .5)))
            flat([left[0]] + left[1:] + [(a, h)] + right[:0:-1] + [right[0]],
                 y, 1, mat)
            cut = h - (h - low) * 0.5
            cap = [p for p in left[1:] if p[1] > cut]
            cap2 = [p for p in right[1:] if p[1] > cut]
            if snow and cap and cap2:
                zig = []
                x0, x1 = cap[0][0], cap2[0][0]
                for i in range(1, 8):
                    zig.append((x0 + (x1 - x0) * i / 8, cut + (
                        -1.6 if i % 2 else 1.5) * rnd.uniform(0.4, 1)))
                flat(cap + [(a, h + 0.05)] + cap2[::-1] + zig[::-1],
                     y - 0.4, 0.3, snow)
            y -= 0.03


def pine(x, y, high, white=False):
    dark = textured('pine', '1f4030', '3a6444', 0.85, 7)
    round_(x, y, -1, 0.12 * high / 4, 1.5, WALNUT)
    for i in range(4):
        p = i / 4
        round_(x, y, -0.4 + high * (0.12 + 0.72 * p) * 1, high * 0.24
               * (1 - p * 0.72), high * 0.34, dark, top=0.02, sides=11)
        if white:
            # On the upper part of every ring of branches
            round_(x, y, -0.4 + high * (0.12 + 0.72 * p + 0.34 * 0.42),
                   high * 0.24 * (1 - p * 0.72) * 0.64, high * 0.34 * 0.62,
                   SNOW, top=0.02, sides=11)


def skyline_alps(w, k):
    """0 a village on the hills, 1 the peaks, 2 the village in the snow"""
    white = k == 2
    k %= 2
    random.seed(80 + k)
    dusk = parts.EVENING
    snow = far('far snow', 'eef4fa', 'a8b4d8', 0.7)
    if k:
        ridge(w, 52, 16, 40, 5, far(
            'peak far', '8ca4c0', '4c5c88'), snow, 5)
        ridge(w, 48, 10, 25, 7, far(
            'peak mid', '6c88a4', '3c4a74'), None, 9)
        return
    hill = SNOW if white else textured('alp', '4c7040', '6c8c50', 0.95, 2,
                                       bump=0.5)
    for i in range(17):
        ball(i / 16 * w, 40, -3, random.uniform(6, 9), hill, 0.7)
    for i in range(70):
        a = random.uniform(0, w)
        pine(a, 36 + random.uniform(-1, 1), random.uniform(4, 9), white)
    for x in (9, 28, 36.5, 58, 79):
        a = random.uniform(4.6, 5.6)
        box(x, 31, -2, a, 3, 4.6, textured('stone wall', 'd8d0c0',
                                          'e4dccc', 0.9, 4))
        box(x - 0.1, 30.8, 2.4, a + 0.2, 3, 2.3, WALNUT)
        flat([(x - 1, 4.5), (x + a + 1, 4.5), (x + a / 2, 4.5 + a * 0.42)],
             30.4, 4, SNOW if white else paint('chalet roof', '5c3426'))
        for i in range(3):
            for z in (0.4, 2.9):
                box(x + 0.6 + i * (a - 1.6) / 2, 30.6, z, 0.6, 0.1, 0.9,
                    light('window lit', 'ffd090', 2.4)
                    if dusk and random.random() < 0.6
                    else material('window dark', rgb('4c5c70'), 0.2))
    for i in range(26):
        pine(random.uniform(0, w), 28, random.uniform(3, 6), white)


def rails(w):
    for y in (0.55, 1.65):
        box(-1, y, 0, w + 2, 0.07, 0.012, STEEL)


def street_sea(w, k):
    """0 in spring and summer, 1 in autumn, 2 in winter"""
    box(-1, 0, -SLAB, w + 2, 2.4, SLAB, textured('street', '4c4e52',
                                                 '5a5c60', 0.9, 6, bump=0.3))
    rails(w)
    box(-1, 2.4, -SLAB, w + 2, 6, SLAB + 0.1, SNOW if k == 2 else tiles(
        'planks', 'b08c64', '6c5238', 0.7, 3.2, 0.24, 0.015))
    grass = textured('dune grass', '6c7c4c', '94a068', 0.9, 8)
    for x in (3.4, w - 5):
        ball(x, 5, -0.1, 1.3, textured('sand', 'd0b98c', 'e0cca4', 0.95, 3,
                                       bump=0.6), 0.35)
        for _ in range(60):
            a = random.uniform(-1, 1)
            bar((x + a * 0.8, 4.6, 0.2), (x + a * 1.2, 4.5, random.uniform(
                0.6, 1.25)), 0.014, grass)
    for i in range(int(w / 2) + 1):         # a rail along the beach
        bar((i * 2, 7, 0.1), (i * 2, 7, 1.15), 0.04, WHITE)
    for z in (0.6, 1.12):
        bar((-1, 7, z), (w + 1, 7, z), 0.03, WHITE)
    if k:                                   # a basket out of the wind
        box(7.4, 4.2, 0.1, 1.5, 0.9, 1.7, tiles('wicker', 'c8a468', '8c6c40',
                                                0.9, 0.16, 0.08), 0.05)
        box(7.55, 4.17, 0.55, 1.2, 0.05, 1.0, paint('canvas 0', '3c6c98'))
    x = w / 2
    bar((x, 3.4, 0.1), (x, 3.4, 4.0), 0.04, WHITE)
    ball(x, 3.4, 4.1, 0.16, light('street lamp', 'ffe0b0', 14 if
                                  parts.EVENING else 1))
    if parts.EVENING:
        lamp(x, 3.2, 3.9, 160, wide=0.6)
    for i, c in enumerate(() if k else ('d85040', '3c80b0')):  # chairs
        a = 7 + i * 1.7
        for b in (0, 0.6):
            bar((a + b * 0, 4 + b, 0.1), (a + 1.0, 4 + b, 1.15), 0.025, OAK)
            bar((a + 0.9, 4 + b, 0.1), (a + 0.2, 4 + b, 0.6), 0.025, OAK)
        flat([(a + 0.2, 0.42), (a + 0.55, 0.36), (a + 0.98, 1.1),
              (a + 0.92, 1.1)], 4, 0.6, paint('canvas %d' % i, c))
    bar((w - 8.2, 4.6, 0.1), (w - 8.2, 4.6, 4.9), 0.03, WHITE)
    flat([(w - 8.2, 4.8), (w - 6.9, 4.7), (w - 7.0, 4.1), (w - 8.2, 4.05)],
         4.6, 0.02, paint('flag', '3c80b0'))


def street_alps(w, k):
    white = k == 1
    box(-1, 0, -SLAB, w + 2, 2.4, SLAB, textured('street', '4c4e52',
                                                 '5a5c60', 0.9, 6, bump=0.3))
    rails(w)
    ground = SNOW if white else textured('meadow', '4c7a3c', '70984c', 0.95,
                                         7, bump=0.8)
    box(-1, 2.4, -SLAB, w + 2, 1.5, SLAB + 0.1, tiles(
        'cobble', '9c968c', '6c665e', 0.9, 0.3, 0.3))
    box(-1, 3.9, -SLAB, w + 2, 5, SLAB + 0.16, ground)
    for x, h in ((2.6, 5.2), (4.6, 3.8), (w - 4.4, 4.6), (w - 2.4, 6.2)):
        pine(x, 5.4, h, white)
    for i in range(9):
        x = 7 + i * 1.3
        bar((x, 4.4, 0.1), (x, 4.4, 0.95), 0.045, OAK)
        if i < 8:
            for z in (0.45, 0.8):
                bar((x, 4.4, z), (x + 1.3, 4.4, z), 0.035, OAK)
    x = w / 2
    bar((x, 3.4, 0.1), (x, 3.4, 3.4), 0.06, WALNUT)
    box(x - 0.22, 3.2, 3.3, 0.44, 0.44, 0.5, light(
        'lantern', 'ffd890', 10 if parts.EVENING else 1))
    round_(x, 3.42, 3.8, 0.42, 0.3, BLACK, top=0.03, sides=4)
    if parts.EVENING:
        lamp(x, 3.2, 3.2, 160, wide=0.6)
    if not white:
        for _ in range(50):
            ball(random.uniform(0, w), random.uniform(4.1, 4.7), 0.2, 0.05,
                 paint('flower', random.choice(['f0f0f0', 'e8c040',
                                                '9078d0'])))


def strings(w, high, n, colors, y=1.6):
    """Rows of small lights on a wire"""
    for r in range(n):
        for i in range(24):
            p = i / 24
            z = high - 0.75 * math.sin(p * math.pi) - r * 0.35
            q = high - 0.75 * math.sin((p + 1 / 24) * math.pi) - r * 0.35
            bar((p * w, y + r, z), ((p + 1 / 24) * w, y + r, q), 0.008, BLACK)
            if i % 2:
                ball(p * w, y + r, z - 0.07, 0.065, light(
                    'bulb ' + colors[(i // 2) % len(colors)],
                    colors[(i // 2) % len(colors)], 2.2))


def feast(w, k):
    """0 a summer party on the roof, 1 a spring market, 2 the evening of
    lights, 3 a harvest dinner"""
    if k == 0:
        w = 10                              # as wide as a roof garden
        for x in (0.15, w - 0.15):
            bar((x, 2, 0), (x, 2, 3.5), 0.05, BLACK)
        strings(w, 3.4, 2, ['ffd070', 'ff7080', '70c8ff', '90e090'])
        box(0.7, 2.6, 0, 2.2, 0.8, 1.05, BLACK, 0.03)
        for i in range(10):
            box(0.82 + i * 0.2, 2.57, 0.15, 0.13, 0.03, 0.2 + 0.6 * abs(
                math.sin(i * 1.3)), light('dj', 'e040b0', 1.6))
        for x in (0.2, 3.1):
            box(x, 2.9, 0, 0.45, 0.5, 1.7, BLACK, 0.03)
            for z in (0.4, 1.1):
                round_(x + 0.22, 2.88, z + 0.1, 0.17, 0.03, STEEL,
                       turn=(math.radians(90), 0, 0))
        for i in range(2):
            x = w - 4.2 + i * 2.4
            round_table(x, 2.2, 0.36, OAK, 1.05)
            round_(x, 2.2, 1.06, 0.05, 0.22, light('drink', ('ff9040',
                                                    '60d0a0')[i], 2))
            bar((x, 3.2, 0), (x, 3.2, 2.5), 0.03, WHITE)
            round_(x, 3.2, 2.3, 1.05, 0.5, paint('parasol %d' % i, (
                'f0c040', 'e86050')[i]), top=0.03, sides=10)
    elif k == 1:
        for n, (one, two) in enumerate((('d84848', 'f4ece0'), (
                '4c8c58', 'f4ece0'), ('e0a030', 'f4ece0'))):
            x = 0.3 + n * 4.1
            box(x, 2.6, 0.1, 3.2, 1.1, 0.85, OAK, 0.02)
            for a in (0.05, 3.15):
                bar((x + a, 2.6, 0.1), (x + a, 2.6, 2.6), 0.035, WHITE)
                bar((x + a, 3.7, 0.1), (x + a, 3.7, 2.8), 0.035, WHITE)
            for i in range(8):
                flat([(x - 0.15 + i * 0.44, 2.35), (x + 0.29 + i * 0.44, 2.35),
                      (x + 0.29 + i * 0.44, 2.95), (x - 0.15 + i * 0.44,
                                                    2.95)],
                     2.35, 1.4, paint('awn ' + (one, two)[i % 2],
                                      (one, two)[i % 2]))
            for i in range(9):
                a = x + 0.25 + i * 0.34
                if n == 0:
                    round_(a, 2.8, 0.95, 0.1, 0.2, paint('pot', 'a85c3c'))
                    ball(a, 2.8, 1.28, 0.16, paint('bloom', random.choice(
                        ['e86078', 'f0c040', 'f4f0f4', 'b070d0'])))
                elif n == 1:
                    for _ in range(4):
                        ball(a + random.uniform(-.1, .1), 2.8 + random.uniform(
                            -.1, .2), 1.02, 0.085, paint('fruit', random.choice(
                                ['d83c30', 'e89030', '70a840', 'e8c840'])))
                else:
                    round_(a, 2.8, 0.95, 0.13, 0.12, paint('cheese',
                           random.choice(['e8c050', 'd8a040', 'f0e0b0'])))
    elif k == 2:
        x = w / 2
        round_(x, 3, 0.1, 0.7, 0.35, WALNUT)
        for i in range(6):
            round_(x, 3, 0.4 + i * 0.95, 1.75 * (1 - i / 6.6), 1.45,
                   textured('pine', '1f4030', '3a6444', 0.85, 7), top=0.05,
                   sides=16)
        for i in range(120):
            a, z = i * 2.4, i / 120
            r = 1.72 * (1 - z * 0.96)
            if math.sin(a) > 0.45:
                continue
            ball(x + math.cos(a) * r, 3 + math.sin(a) * r, 0.65 + z * 5.6,
                 0.055, light('tree light', 'ffc860', 5))
        for i in range(7):
            a = 0.4 + i * 1.9 + (0.6 if i > 2 else 0)
            box(a, 2.7, 0.1, 0.3, 0.3, 0.42, light('candle', 'ffa040', 2.4))
            box(a - 0.03, 2.67, 0.5, 0.36, 0.36, 0.05, BLACK)
        lamp(x, 1.2, 3, 160, 'ffd090', 3, down=False)
    else:
        box(0.5, 2.2, 0.7, w - 1, 0.95, 0.06, OAK, 0.01)
        box(0.9, 2.18, 0.765, w - 1.8, 0.35, 0.005, paint('cloth', 'e8dcc4'))
        for x in (0.8, w / 2, w - 0.9):
            box(x, 2.3, 0, 0.1, 0.7, 0.7, OAK)
        for i in range(int((w - 1.6) / 0.55)):
            a = 0.95 + i * 0.55
            q = i % 6
            if q == 0:
                ball(a, 2.55, 0.85, 0.17, paint('pumpkin', 'd87828'), 0.75)
            elif q == 3:
                round_(a, 2.6, 0.76, 0.025, 0.24, WHITE)
                ball(a, 2.6, 1.05, 0.04, light('flame', 'ffb040', 30))
            elif q == 2:
                ball(a, 2.5, 0.82, 0.13, paint('bread', 'b87c3c'), 0.6)
            else:
                round_(a, 2.4, 0.765, 0.13, 0.015, WHITE)
        for x in (0.1, w - 0.1):
            bar((x, 3, 0), (x, 3, 3.3), 0.05, WALNUT)
        strings(w, 3.2, 1, ['ffc868'], 3)
        lamp(w / 2, 1.6, 2.8, 60, 'ffd090', 5)


def facade():
    """A wall with windows. In each, chance decides whether someone is home."""
    m = bpy.data.materials.new('facade')
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    b = n['Principled BSDF']
    b.inputs['Roughness'].default_value = 0.55

    def math_(op, a, c=0.0):
        o = n.new('ShaderNodeMath')
        o.operation = op
        for i, v in enumerate((a, c)):
            if hasattr(v, 'links'):
                l.new(v, o.inputs[i])
            else:
                o.inputs[i].default_value = v
        return o.outputs[0]
    at = n.new('ShaderNodeSeparateXYZ')
    l.new(n.new('ShaderNodeNewGeometry').outputs['Position'], at.inputs[0])
    x = math_('DIVIDE', at.outputs['X'], 0.3)
    z = math_('DIVIDE', at.outputs['Z'], 0.4)
    fx, fz = math_('FRACT', x), math_('FRACT', z)
    inside = math_('MULTIPLY', math_('MULTIPLY', math_('GREATER_THAN', fx, 0.24),
                                     math_('LESS_THAN', fx, 0.76)),
                   math_('MULTIPLY', math_('GREATER_THAN', fz, 0.22),
                         math_('LESS_THAN', fz, 0.74)))
    cell = n.new('ShaderNodeCombineXYZ')
    l.new(math_('FLOOR', x), cell.inputs[0])
    l.new(math_('FLOOR', z), cell.inputs[1])
    chance = n.new('ShaderNodeTexWhiteNoise')
    chance.noise_dimensions = '2D'
    l.new(cell.outputs[0], chance.inputs['Vector'])
    # only in front, not on the roofs
    way = n.new('ShaderNodeSeparateXYZ')
    l.new(n.new('ShaderNodeNewGeometry').outputs['Normal'], way.inputs[0])
    inside = math_('MULTIPLY', inside, math_('LESS_THAN',
                                             way.outputs['Y'], -0.5))
    lit = math_('MULTIPLY', inside, math_('GREATER_THAN',
                                          chance.outputs['Value'], 0.3))
    ramp = n.new('ShaderNodeValToRGB')
    for i, (where, color) in enumerate(((0.3, 'ff8a28'), (0.75, 'ffb850'),
                                        (1.0, 'ffe2a8'))):
        e = ramp.color_ramp.elements[i] if i < 2 \
            else ramp.color_ramp.elements.new(where)
        e.position, e.color = where, (*rgb(color), 1)
    l.new(chance.outputs['Value'], ramp.inputs[0])
    mix = n.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    l.new(inside, mix.inputs['Factor'])
    mix.inputs[6].default_value = (*rgb('33415e'), 1)
    mix.inputs[7].default_value = (*rgb('18202e'), 1)
    l.new(mix.outputs[2], b.inputs['Base Color'])
    l.new(ramp.outputs[0], b.inputs['Emission Color'])
    l.new(math_('MULTIPLY', lit, 1.5), b.inputs['Emission Strength'])
    return m


def title(w, k):
    """The name of the game: letters that are buildings, with a neon line."""
    def text(extrude, bevel, m, y):
        curve = bpy.data.curves.new('title', 'FONT')
        curve.body = 'TowerUp'
        curve.size = 6.4
        curve.offset = 0.1	# bold
        curve.space_character = 1.08
        curve.align_x = 'CENTER'
        curve.extrude = extrude
        curve.bevel_depth = bevel
        curve.fill_mode = 'NONE' if extrude == 0 else 'BOTH'
        curve.bevel_resolution = 3
        curve.materials.append(m)
        o = bpy.data.objects.new('title', curve)
        o.rotation_euler = (math.radians(90), 0, 0)
        o.location = (w / 2, y, 1.6)
        bpy.context.scene.collection.objects.link(o)
        bpy.context.view_layer.update()
        o.scale = (min(1, (w - 1.2) / o.dimensions.x),) * 3
        return o
    text(0.7, 0.03, facade(), 1.0)
    text(0, 0.035, light('title line', '38a8ff', 3.2), 0.2)
    # A mast with a red light, on the T
    box(2.55, 0.9, 5.45, 0.07, 0.07, 1.5, material('mast', rgb('c0c8d4'), 0.4))
    ball = light('mast light', 'ff2010', 5)
    box(2.5, 0.85, 6.9, 0.17, 0.17, 0.17, ball)


# name: what makes it, width in meters, floors, how many looks, and where it
# stands. "cut": the picture is see-through where nothing is.
ROOMS = [
    ('floor', plain_floor, 8, 1, 1),
    ('lobby', lobby, 8, 1, 4),
    ('empty', empty_room, 13, 1, 1),
    ('home-small', home_small, 7, 1, 6),
    ('home-medium', home_medium, 9, 1, 6),
    ('home-large', home_large, 13, 1, 6),
    ('office', office, 8, 1, 8),
    ('hotel-single', hotel_single, 4, 1, 6),
    ('hotel-double', hotel_double, 6, 1, 6),
    ('hotel-suite', hotel_suite, 10, 1, 4),
    ('fast-food', fast_food, 14, 1, 8),
    ('coffee-bar', coffee_bar, 9, 1, 6),
    ('restaurant', restaurant, 15, 1, 8),
    ('pub', pub, 12, 1, 6),
    ('shop', shop, 8, 1, 14),
    ('cinema', cinema, 18, 2, 3),
    ('party-hall', party_hall, 18, 2, 3),
    ('housekeeping', housekeeping, 8, 1, 1),
    ('security', security, 8, 1, 1),
    ('medical', medical, 12, 1, 1),
    ('recycling', recycling, 12, 2, 1),
    ('parking', parking, 3, 1, 1),
    ('ramp', ramp, 9, 1, 1),
    ('metro', metro, 30, 2, 1),
    ('station-hall', station_hall, 30, 1, 2),
    ('passage', passage, 8, 1, 3),
    ('museum', museum, 18, 2, 3),
    ('aquarium', aquarium, 18, 2, 2),
    ('spa', spa, 14, 1, 3),
    ('archive', archive, 10, 1, 2),
    ('wine-cellar', wine_cellar, 10, 1, 2),
    ('storage', storage_boxes, 8, 1, 3),
    ('machine-room', machine_room, 12, 1, 1),
    ('garage', garage, 3, 1, 1),
    ('stairs', stairwell, 4, 1, 1),
    ('escalator', escalator, 7, 1, 1),
    ('shaft', shaft, 2, 1, 3),
    ('roof-garden', roof_garden, 10, 1, 3),
    ('solar', solar, 8, 1, 1),
    ('helipad', helipad, 12, 1, 1),
    ('helicopter', helicopter, 12, 1, 3),
    ('crown', crown, 14, 2, 1),
    ('bridge', bridge, 8, 1, 1),
    ('gallery', gallery, 8, 1, 1),
    ('sleigh', sleigh, 10, 1, 1),
    ('cabin', cabin, 2, 1, 3),
    ('car', car_part, 3, 1, 4),
    ('train', train, 12, 1, 1),
    ('tram', tram, 12, 1, 1),
    ('street', street, 24, 2, 4),
    ('tram-stop', tram_stop, 14, 2, 1),
    ('soil', soil, 12, 2, 1),
    ('skyline', skyline, 96, 1, 2),
    ('title', title, 24, 1, 1),
    ('skyline-sea', skyline_sea, 96, 1, 2),
    ('skyline-alps', skyline_alps, 96, 1, 3),
    ('street-sea', street_sea, 24, 2, 3),
    ('street-alps', street_alps, 24, 2, 2),
    ('feast', feast, 13, 2, 4),
    ('theater', theater, 22, 2, 2),
    ('disco', disco, 14, 1, 2),
    ('library', library, 14, 1, 2),
    ('art-gallery', art_gallery, 14, 1, 2),
    ('conference', conference, 20, 1, 2),
    ('shared-office', shared_office, 16, 1, 2),
    ('panorama-bar', panorama_bar, 14, 1, 1),
    ('observatory', observatory, 12, 2, 1),
    ('turbine', turbine, 4, 2, 1),
    ('blades', blades, 4, 2, 6),
    ('lobby-art', lobby_art, 8, 1, 4),
    ('home-small-fine', home_small_fine, 7, 1, 2),
    ('home-medium-fine', home_medium_fine, 9, 1, 2),
    ('home-large-fine', home_large_fine, 13, 1, 2),
    ('office-fine', office_fine, 8, 1, 2),
    ('hotel-single-fine', hotel_single_fine, 4, 1, 2),
    ('hotel-double-fine', hotel_double_fine, 6, 1, 2),
    ('hotel-suite-fine', hotel_suite_fine, 10, 1, 2),
]
MESSY = ('hotel-single', 'hotel-double', 'hotel-suite', 'hotel-single-fine',
         'hotel-double-fine', 'hotel-suite-fine')
# Outside: a picture for each season, spring first
SEASONAL = ('roof-garden', 'tram-stop')
CUT = ('panorama-bar', 'observatory', 'turbine', 'blades', 'lobby-art',
       'roof-garden', 'solar', 'helipad', 'helicopter', 'crown', 'bridge', 'cabin', 'car', 'train', 'tram',
       'street', 'tram-stop', 'skyline', 'sleigh', 'title', 'skyline-sea',
       'skyline-alps', 'street-sea', 'street-alps', 'feast')
# These look the same by day and in the evening.
ONE_TIME = ('theater', 'disco', 'library', 'art-gallery', 'conference',
            'shared-office', 'blades', 'lobby-art', 'station-hall', 'passage', 'museum', 'aquarium', 'spa',
            'archive', 'wine-cellar', 'storage', 'machine-room',
            'helicopter', 'housekeeping', 'recycling', 'parking', 'ramp', 'metro', 'cinema',
            'cabin', 'car', 'sleigh', 'soil', 'train', 'stairs', 'shaft')
WIDE_SHAFT = 3	# the express lift


# The materials that every room uses; each of the others is of one room, and
# two rooms may give theirs the same name.
SHARED = set()


def clear():
    if not SHARED:
        SHARED.update(m.name for m in bpy.data.materials)
    for kind in (bpy.data.objects, bpy.data.lights):
        for one in list(kind):
            kind.remove(one)
    for key in [k for k in parts.SHAPES if k[1] not in SHARED]:
        del parts.SHAPES[key]
    kept = set(m.name for m in parts.SHAPES.values())
    for mesh in list(bpy.data.meshes):
        if mesh.name not in kept:
            bpy.data.meshes.remove(mesh)
    for m in list(bpy.data.materials):
        if m.name not in SHARED:
            bpy.data.materials.remove(m)


def jobs():
    out = []
    for name, make, w, floors, looks in ROOMS:
        for k in range(looks):
            wide = WIDE_SHAFT if name in ('shaft', 'cabin') and k == 1 else w
            if name in SEASONAL:
                for season in range(4):
                    out.append(('%s-%d-%d' % (name, k, season), name, make,
                                wide, floors, (k,), season))
                continue
            out.append(('%s-%d' % (name, k), name, make, wide, floors, (k,),
                        k if name == 'street' else 1))
            if name in MESSY:
                out.append(('%s-%d-messy' % (name, k), name, make, w, floors,
                            (k, True), 1))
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
    r.resolution_percentage = int(
        os.environ.get('DRAFT', '100'))
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    camera = bpy.data.cameras.new('camera')
    camera.type = 'ORTHO'
    camera.clip_end = 200
    which, of = part
    for i, (file, name, make, w, floors, args, season) in enumerate(jobs()):
        path = os.path.join(folder, '%s-%s.png' % (
            file, 'evening' if parts.EVENING else 'day'))
        if names and name not in names and file not in names \
                or i % of != which \
                or parts.EVENING and name in ONE_TIME \
                or not parts.EVENING and name == 'title' or os.path.exists(path):
            continue
        start = time.time()
        clear()
        random.seed(file)
        parts.SEASON = season
        make(w, *args)
        if not parts.EVENING:
            add_sun()
        dots = 16 if 'skyline' in name else {'title': 56}.get(name, PIXELS)
        high = 720 if 'skyline' in name else {'title': 480}.get(
            name, 432 * floors)
        r.resolution_x, r.resolution_y = w * dots, high
        r.film_transparent = name in CUT
        camera.ortho_scale = max(r.resolution_x, r.resolution_y) / dots
        o = bpy.data.objects.new('camera', camera)
        scene.collection.objects.link(o)
        middle = high / dots / 2 / math.cos(TILT) - (
            SLAB if 'skyline' not in name else 0)
        o.location = (w / 2, -30 * math.cos(TILT), middle
                      + 30 * math.sin(TILT))
        if 'skyline' in name:
            o.location = (w / 2, -30, 20)
        o.rotation_euler = (math.radians(90) - (
            TILT if 'skyline' not in name else 0), 0, 0)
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
        for k in range(looks):
            clear()
            PLACES.clear()
            random.seed(name)
            make(w, k)
            if not PLACES:
                continue
            what = 'k%s%d' % (''.join(p.capitalize()
                                      for p in name.split('-')), k)
            lines.append('static const Place %s[] = {' % what)
            for x, y, do, side, low, staff, seat in PLACES:
                lines.append('\t{ %gf, %gf, k%s, %d, %gf, %s, %gf },' % (
                    round(x, 2), round(y, 2), do.capitalize(), side, low,
                    'true' if staff else 'false', round(seat, 2)))
            lines[-1] = lines[-1][:-1]
            lines += ['};', '']
            index.append('\t{ "%s", %d, %s, %d },' % (name, k, what,
                                                     len(PLACES)))
    index[-1] = index[-1][:-1]
    lines += ['', 'static const struct {', '\tconst char*\t\tpicture;',
              '\tint\t\t\t\tlook;', '\tconst Place*\tplaces;',
              '\tint\t\t\t\tcount;', '} kPlaceLists[] = {'] + index + ['};',
                                                                     '']
    text = '\n'.join(lines + ['', '#endif\t// PLACES_H', ''])
    # The compiler takes no "2f".
    import re
    text = re.sub(r'(?<![\w.])(-?\d+)f\b', r'\1.0f', text)
    with open(path, 'w', newline='\n') as f:
        f.write(text)


import finds  # noqa: E402
import lands  # noqa: E402
import more  # noqa: E402
import offices  # noqa: E402
import venues  # noqa: E402
import works  # noqa: E402

BOOKS = (offices, venues, more)
for book in BOOKS + (finds, lands, works):
    book.room = sys.modules[__name__]


# The looks of rooms.py first, then the ones of the other files. A new look
# goes to the end: towers that were saved keep the numbers they have.
def with_new(name, make, w, floors, looks):
    new = [f for book in BOOKS for f in book.NEW.get(name, ())]

    def any_look(w, k, *rest):
        if k < looks:
            return make(w, k, *rest)
        return new[k - looks](w, *rest)
    return name, any_look, w, floors, looks + len(new)


ROOMS = [with_new(*r) for r in ROOMS] + lands.ROOMS + works.ROOMS
ROOMS += finds.ROOMS
CUT += tuple(r[0] for r in lands.ROOMS) + works.CUT
ONE_TIME += tuple(r[0] for r in finds.ROOMS + works.ROOMS)

args = sys.argv[sys.argv.index('--') + 1:]
if args[0] == '--places':
    write_places(args[1])
else:
    parts.EVENING = args[1] == 'evening'
    a, b = args[3].split('/')
    render(args[0], int(args[2]), (int(a), int(b)), args[4:])
