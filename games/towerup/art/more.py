# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# More rooms with a plan of their own: small and large homes, coffee bars,
# hotel rooms, shops and places to eat. `room` is the module rooms.py.

import math
import random

import offices
import parts
from parts import *  # noqa: F401,F403
from offices import (arcade, beanbag, ceiling_fan, chesterfield, cloth, color,
                     fireplace, globe, neon, papers, tall_window)
from venues import (boards, booth, burger, disc, kiosk, stained, stool,
                    tray_stand)

room = None

GOLD = material('gold leaf', rgb('d8a848'), 0.25, Metallic=1.0)


def wood_of(name, one, two, rough=0.5):
    return textured(name, one, two, rough, 3, (1, 12, 12), 0.12)


# A bed whose foot is at the left, seen from its side
def day_bed(x, y, w, wood, sheet, messy=False, deep=0.95, high=0.32):
    box(x, y, 0.08, w, deep, high - 0.08, wood, 0.03)
    box(x + 0.03, y + 0.03, high, w - 0.06, deep - 0.06, 0.16, LINEN, 0.05)
    if messy:
        for i in range(4):
            o = box(x + 0.25 + i * 0.27, y - 0.02, high + 0.13, 0.42,
                    deep - 0.1, 0.14, sheet, 0.06)
            o.rotation_euler = (0, random.uniform(-.2, .2), random.uniform(
                -.2, .2))
    else:
        box(x + 0.02, y - 0.02, high + 0.08, w * 0.7, deep, 0.12, sheet, 0.05)
    box(x + w - 0.5, y + 0.1, high + 0.14, 0.42, deep - 0.25, 0.15, WHITE,
        0.06)


def tall_lamp(x, y, value, power=26, high=1.6):
    round_(x, y, 0, 0.14, 0.03, BLACK)
    round_(x, y, 0, 0.015, high, BLACK)
    ball(x, y, high + 0.08, 0.16, light('globe ' + value, value, 3.2))
    lamp(x, y - 0.1, high, power, value, 0.3)


# #pragma mark - small homes, 7 meters


# A painter works and sleeps in one room
def painter(w):
    room.shell(w, textured('studio wall', 'd4d0c8', 'e0dcd4', 0.95, 3,
                           bump=0.2), textured('studio floor', '8c7458',
                                               'a48c6c', 0.8, 3, (1, 8, 8)))
    splash = ['d84838', '3c78b0', 'f0c030', '58a060', '8c5ca8']
    for i in range(70):
        round_(random.uniform(2.4, 5.4), random.uniform(0.5, 2.6), 0.012,
               random.uniform(0.02, 0.09), 0.004, color(
                   'splash ' + splash[i % 5], splash[i % 5]), sides=12)
    tall_window(0.35, 1.9, 3, BLACK, 0.7, 1.75, 2)
    # Large pictures against the wall
    for i, (x, z, a, b, c, d) in enumerate((
            (2.6, 1.15, 1.0, 1.2, 'e0503c', 'f4c848'),
            (3.8, 1.3, 0.8, 0.95, '24487c', '88c8d8'),
            (4.8, 0.02, 1.2, 1.0, '3c6c4c', 'e8d8a0'))):
        box(x, DEEP - 0.08, z, a, 0.05, b, WHITE)
        box(x + 0.02, DEEP - 0.09, z + 0.02, a - 0.04, 0.02, b - 0.04,
            textured('canvas %d' % i, c, d, 0.8, 2.2))
        for n in range(9):
            o = box(x + 0.15 + random.random() * (a - 0.45), DEEP - 0.1,
                    z + 0.15 + random.random() * (b - 0.35), 0.3, 0.01, 0.045,
                    color('splash ' + splash[(n + i) % 5], splash[
                        (n + i) % 5]))
            o.rotation_euler = (0, random.uniform(0, 3), 0)
    # The easel
    x, y = 3.5, 2.3
    for a in (-0.3, 0.3):
        bar((x + a * 1.3, y, 0), (x + a * 0.3, y + 0.15, 1.9), 0.022, OAK)
    bar((x, y + 0.7, 0), (x, y + 0.18, 1.8), 0.022, OAK)
    box(x - 0.45, y - 0.02, 0.72, 0.9, 0.06, 0.04, OAK)
    box(x - 0.42, y, 0.77, 0.84, 0.03, 0.95, WHITE)
    for i, c in enumerate(('f0c030', 'e08838', '3c78b0')):
        disc(x - 0.13 + 0.14 * i, 1.35 - 0.12 * i, 0.2 - 0.03 * i, color(
            'splash ' + c, c), y - 0.01 - 0.005 * i, 0.01)
    room.place(2.75, 2.1, 'work', 1)
    # Pots with brushes on a cart
    room.table(4.5, 2.4, 0.75, 0.5, STEEL, 0.62)
    for i in range(4):
        round_(4.6 + i * 0.17, 2.55, 0.62, 0.055, 0.14, color(
            'pot ' + splash[i], splash[i]))
        for n in range(3):
            bar((4.6 + i * 0.17, 2.55, 0.7), (4.57 + i * 0.17 + n * 0.03,
                                             2.55, 0.98), 0.007, OAK)
    day_bed(5.35, 2.7, 1.5, OAK, cloth('b85c40'))
    pendant(3.6, 1.9, 2.05, 34, STEEL)
    room.spots(w, 2.4, 30)
    room.place(6.2, 1.5, 'stand', -1)
    fill(w / 2, 0, w, 24)


# The cabin of a sailor on land
def sailor(w):
    navy = color('navy', '1c3450', 0.5)
    deck = wood_of('ship wood', '7c4c28', 'a06c3c', 0.35)
    room.shell(w, color('hull white', 'e8ecec', 0.7), deck)
    for i in range(int(w / 0.22)):
        box(0.08 + i * 0.22, DEEP - 0.05, 0, 0.205, 0.03, 1.0, navy, 0.004)
    bar((0, DEEP - 0.12, 1.05), (w, DEEP - 0.12, 1.05), 0.03, BRASS)
    for x in (0.95, 3.4, 5.9):
        ring_of(x, 1.72, 0.42, BRASS, 0.06)
        disc(x, 1.72, 0.4, light('port sea', '88c4dc' if not parts.EVENING
                                 else '24305c', 0.9), DEEP - 0.06, 0.02)
        box(x - 0.36, DEEP - 0.09, 1.42, 0.72, 0.01, 0.22, color(
            'port water', '3c80a0'))
    # A bed in the wall with drawers below it
    box(4.35, 2.9, 0, 2.5, 1.2, 0.62, deck, 0.02)
    for i in range(3):
        box(4.42 + i * 0.82, 2.87, 0.1, 0.76, 0.04, 0.44, deck, 0.01)
        ball(4.8 + i * 0.82, 2.85, 0.32, 0.025, BRASS)
    day_bed(4.38, 2.92, 2.44, deck, cloth('2c5078', '3c6490'), False, 1.1,
            0.58)
    # A table with a map, a wheel on the wall, a ship in a bottle
    room.table(1.35, 1.75, 1.5, 0.75, deck, 0.74)
    box(1.55, 1.85, 0.745, 1.0, 0.5, 0.008, color('map', 'e8d8a8', 0.9))
    for i in range(6):
        box(1.65 + i * 0.13, 1.9 + 0.05 * (i % 3), 0.755, 0.09, 0.1, 0.004,
            color('map land', '88a070'))
    globe(2.6, 2.1, 0.75, 0.13)
    for a, s in ((0.95, 1), (3.2, -1)):
        chair(a, 2.1, 0, deck, 90 * s)
        room.place(a, 2.05, 'sit', s)
    x, z = 2.18, 1.75
    ring_of(x, z, 0.3, deck, 0.045)
    for i in range(8):
        a = i * math.pi / 4
        bar((x, DEEP - 0.14, z), (x + 0.42 * math.cos(a), DEEP - 0.14,
                                 z + 0.42 * math.sin(a)), 0.02, deck)
    disc(x, z, 0.07, BRASS, DEEP - 0.17)
    x = 4.62
    ring_of(x, 1.72, 0.24, RED, 0.07)
    for i in range(4):
        a = i * math.pi / 2 + 0.78
        ball(x + 0.24 * math.cos(a), DEEP - 0.12, 1.72 + 0.24 * math.sin(a),
             0.085, WHITE)
    for x in (2.1, 5.4):
        round_(x, 2.1, 2.1, 0.08, 0.18, light('oil lamp', 'ffd080', 6))
        round_(x, 2.1, 2.28, 0.11, 0.05, BRASS, 0.03)
        round_(x, 2.1, 2.06, 0.1, 0.04, BRASS)
        bar((x, 2.1, 2.3), (x, 2.1, HIGH), 0.006, BRASS)
        lamp(x, 2.0, 2.0, 34, 'ffd090', 0.3)
    room.spots(w, 2.6, 24)
    room.place(3.9, 1.4, 'stand', -1)
    fill(w / 2, 0, w, 24)


def ring_of(x, z, r, mat, thick=0.03, y=DEEP - 0.12):
    n = 28
    for i in range(n):
        a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
        bar((x + r * math.cos(a), y, z + r * math.sin(a)),
            (x + r * math.cos(b), y, z + r * math.sin(b)), thick, mat)


# Orange, brown and round: the seventies
def seventies(w):
    orange, brown = color('s orange', 'e07828', 0.5), color(
        's brown', '6c3c20', 0.5)
    room.shell(w, color('s wall', 'e8c888', 0.95), textured(
        'shag', 'a8582c', 'c87038', 0.98, 60, bump=1.0))
    for i in range(12):
        for j in range(4):
            x, z = 0.42 + i * 0.56, 0.45 + j * 0.6
            for r, m, y in ((0.26, orange, 0.04), (0.18, color(
                    's cream', 'f4e0b0'), 0.045), (0.1, brown, 0.05)):
                disc(x, z, r, m, DEEP - y, 0.008)
    # A round sofa in a pit of cushions
    for i in range(4):
        box(0.4 + i * 0.75, 2.7, 0.0, 0.73, 1.0, 0.38, cloth('b84c20',
                                                          'cc6028'), 0.1)
        box(0.4 + i * 0.75, 3.45, 0.3, 0.73, 0.28, 0.5, cloth('b84c20',
                                                           'cc6028'), 0.1)
    for i, c in enumerate(('f0c040', '7c4c24', 'f4e0b0')):
        ball(0.8 + i * 0.95, 3.25, 0.56, 0.2, cloth(c), 0.85)
    room.place(1.2, 2.75, 'front', 0)
    room.place(2.7, 2.75, 'front', 0)
    round_(1.9, 1.5, 0, 0.3, 0.05, WHITE, sides=36)
    round_(1.9, 1.5, 0.05, 0.05, 0.3, WHITE, 0.03)
    round_(1.9, 1.5, 0.34, 0.45, 0.04, WHITE, sides=36)
    # The chair like a ball, on one foot
    x, y = 4.25, 2.3
    round_(x, y, 0, 0.32, 0.04, STEEL, sides=32)
    round_(x, y, 0.04, 0.04, 0.2, STEEL)
    ball(x, y + 0.15, 0.78, 0.6, WHITE)
    o = ball(x, y - 0.32, 0.78, 0.47, cloth('d8482c'))
    o.scale = (1, 0.42, 1)
    room.place(x, y - 0.35, 'front', 0, 0, False, 0.05)
    # A television like the helmet of an astronaut
    box(5.2, 3.3, 0, 1.4, 0.6, 0.55, brown, 0.03)
    ball(5.6, 3.55, 0.86, 0.3, color('tv', 'f4f0e4', 0.3))
    o = ball(5.6, 3.36, 0.86, 0.23, light('tv old', '88b0c0', 1.2))
    o.scale = (1.1, 0.5, 0.85)
    round_(6.25, 3.5, 0.55, 0.12, 0.1, STEEL, 0.06)
    round_(6.25, 3.5, 0.65, 0.1, 0.42, light('lava', 'ff5030', 3.5), 0.05)
    # Lamps
    round_(3.3, 2.1, 1.75, 0.38, 0.22, orange, 0.2, 36)
    round_(3.3, 2.1, 1.97, 0.2, 0.1, orange, 0.05, 36)
    bar((3.3, 2.1, 2.05), (3.3, 2.1, HIGH), 0.008, WHITE)
    lamp(3.3, 2.1, 1.72, 40, wide=0.6)
    tall_lamp(6.75, 2.4, 'ffb050', 22, 1.25)
    plant(3.45, 3.6, 0, 1.4, WHITE)
    room.spots(w, 2.6, 24)
    room.place(5.6, 1.5, 'stand', -1)
    fill(w / 2, 0, w, 24, 'ffd8a8')


# Everything folds: a home as a machine
def smart(w):
    pale, birch = color('smart', 'eef0f2', 0.3), wood_of(
        'birch', 'd8b888', 'e8cca0')
    room.shell(w, pale, color('smart floor', 'c4c8cc', 0.15))
    # One wall of doors; behind them a kitchen, a bed and a desk
    for i in range(8):
        box(0.15 + i * 0.84, DEEP - 0.6, 0, 0.82, 0.58, 2.45, birch if i in (
            2, 3, 6) else pale, 0.008)
        box(0.9 + i * 0.84, DEEP - 0.62, 0.95, 0.03, 0.03, 0.4, STEEL)
    box(0.2, DEEP - 0.63, 0.92, 1.6, 0.05, 1.0, color('niche', '2c343c'))
    box(0.2, DEEP - 0.75, 0.87, 1.6, 0.2, 0.04, STEEL)
    for i in range(3):
        round_(0.45 + i * 0.4, DEEP - 0.7, 0.91, 0.08, 0.14, STEEL)
    box(0.2, DEEP - 0.66, 1.88, 1.6, 0.03, 0.03, light('smart strip',
                                                     'a0e8ff', 8))
    # The bed that comes down
    box(1.86, 1.9, 0.38, 1.6, 1.75, 0.09, birch, 0.02)
    box(1.9, 1.88, 0.47, 1.52, 1.75, 0.16, LINEN, 0.05)
    box(1.88, 1.84, 0.56, 1.56, 1.2, 0.12, cloth('5c88a0', '6c98b0'), 0.05)
    box(1.95, 3.1, 0.62, 0.65, 0.42, 0.14, WHITE, 0.06)
    box(2.7, 3.1, 0.62, 0.65, 0.42, 0.14, WHITE, 0.06)
    for a in (1.95, 3.32):
        box(a, 1.95, 0, 0.05, 0.05, 0.4, STEEL)
    box(1.86, DEEP - 0.66, 0.6, 1.6, 0.04, 1.4, color('niche 2', '3c5c74'))
    box(1.9, DEEP - 0.69, 1.98, 1.52, 0.03, 0.03, light('smart strip',
                                                      'a0e8ff', 8))
    # A desk that folds out, and a screen
    box(5.2, 2.55, 0.74, 1.6, 1.05, 0.04, birch, 0.01)
    bar((5.3, 2.6, 0), (5.3, 2.6, 0.74), 0.02, STEEL)
    bar((6.7, 2.6, 0), (6.7, 2.6, 0.74), 0.02, STEEL)
    box(5.3, DEEP - 0.68, 0.95, 1.4, 0.05, 0.8, BLACK, 0.02)
    box(5.33, DEEP - 0.7, 0.98, 1.34, 0.02, 0.74, light('smart screen',
                                                      '58a8e0', 1.0))
    offices.swivel(6.0, 1.95, WHITE, 180)
    room.place(6.0, 1.95, 'back', 2, 0.74)
    # A cleaner that drives around, and a helper that flies
    round_(4.2, 1.1, 0.01, 0.2, 0.08, WHITE, sides=36)
    round_(4.2, 1.1, 0.09, 0.05, 0.01, light('robot', '50ff90', 6))
    ball(4.3, 2.2, 1.7, 0.13, WHITE)
    box(4.2, 2.06, 1.68, 0.2, 0.03, 0.06, light('robot eye', '50d8ff', 7))
    room.place(4.35, 1.6, 'stand', 1)
    for i in range(3):
        box(0.8 + i * 2.2, 2, HIGH - 0.04, 1.1, 0.06, 0.03, COOL)
        lamp(1.35 + i * 2.2, 1.9, HIGH - 0.1, 34, 'e4f0ff', 1, 0.2)
    fill(w / 2, 0, w, 24, 'eef4ff')


# #pragma mark - large homes, 13 meters


# A factory once: brick, iron and a floor half way up
def loft(w):
    brick = tiles('loft brick', '9c5038', 'c4a890', 0.9, 0.24, 0.08, 0.012,
                  True, 'b06448')
    room.shell(w, brick, textured('loft floor', '84603c', 'a07c50', 0.6, 3,
                                  (1, 7, 7), 0.3))
    for x in (0.4, 3.0):
        tall_window(x, 2.3, 4, BLACK, 0.5, 1.95, 4)
    iron = color('beam', '2c3034', 0.5, 0.6)
    box(0, 1.9, 2.62, w, 0.16, 0.24, iron)
    for x in (6.0, 12.4):
        box(x, 2.5, 0, 0.16, 0.16, HIGH, iron)
    # The bed half way up, with an iron stair
    box(8.4, 2.1, 1.5, 4.0, 2.0, 0.1, iron)
    box(8.4, 2.1, 1.6, 4.0, 2.0, 0.04, OAK)
    box(9.7, 2.6, 1.64, 2.3, 1.3, 0.22, LINEN, 0.06)
    box(9.68, 2.55, 1.76, 1.6, 1.3, 0.16, cloth('c8a878', 'd4b888'), 0.06)
    box(11.5, 2.75, 1.84, 0.45, 0.9, 0.16, WHITE, 0.06)
    for i in range(9):
        a = 8.45 + i * 0.44
        bar((a, 2.12, 1.62), (a, 2.12, 2.3), 0.012, iron)
    bar((8.42, 2.12, 2.3), (12.4, 2.12, 2.3), 0.02, iron)
    for i in range(7):
        box(6.75 + i * 0.25, 1.95, 0.2 + i * 0.21, 0.3, 0.75, 0.035, OAK)
    bar((6.7, 1.95, 0.05), (8.45, 1.95, 1.5), 0.035, iron)
    bar((6.7, 1.95, 0.95), (8.45, 1.95, 2.3), 0.018, iron)
    # Below it the kitchen, in front of it a long bar
    room.kitchen(8.75, 4, iron)
    box(9.0, 1.6, 0, 2.9, 0.6, 0.98, brick, 0.01)
    box(8.9, 1.5, 0.98, 3.1, 0.8, 0.07, OAK, 0.02)
    for i in range(3):
        stool(9.5 + i * 0.95, 1.05, WALNUT, 0.68, iron)
    room.place(9.5, 1.0, 'back', 2, seat=0.26)
    lamp(10.4, 2.6, 1.48, 30, wide=2.4)
    # A sofa of leather, a motorcycle as a work of art
    chesterfield(2.9, 2.9, 2.4, textured('cognac', '8c4c24', 'a8602c', 0.4,
                                         10))
    room.rug(2.2, 1.0, 3.6, 1.7, '3c3c44', '6c4c3c')
    box(3.4, 1.5, 0.12, 1.3, 0.7, 0.2, OAK, 0.02)
    for a in (3.5, 4.5):
        ring_of(a, 0.1, 0.09, iron, 0.02, 1.48)
    room.place(3.6, 2.9, 'front', 0)
    room.place(4.5, 2.9, 'front', 0)
    for a in (0.75, 1.95):
        ring_of(a, 0.32, 0.27, BLACK, 0.065, 2.4)
        disc(a, 0.32, 0.1, STEEL, 2.38, 0.1)
    red = color('motor red', 'b82820', 0.2)
    o = ball(1.35, 2.4, 0.72, 0.3, red)
    o.scale = (1.3, 0.55, 0.6)
    box(1.45, 2.3, 0.72, 0.65, 0.22, 0.1, BLACK, 0.05)
    box(1.1, 2.3, 0.28, 0.5, 0.24, 0.3, STEEL, 0.05)
    bar((0.75, 2.4, 0.32), (1.05, 2.4, 1.0), 0.03, STEEL)
    bar((1.0, 2.2, 1.02), (1.1, 2.6, 1.02), 0.02, BLACK)
    bar((1.3, 2.28, 0.25), (2.1, 2.28, 0.3), 0.04, STEEL)
    ball(0.95, 2.33, 0.88, 0.09, light('head lamp', 'fff0c0', 3))
    for x in (1.4, 4.1, 7.4):
        pendant(x, 1.8, 1.95, 38, iron)
    plant(6.4, 3.4, 0, 1.6, BLACK)
    room.place(7.3, 1.3, 'talk', -1)
    fill(w / 2, 0, w, 28)


# A palace: gold, a bed with a roof, a piano
def royal(w):
    blue = wallpaper('royal paper', '2c4878', '345488', 0.3)
    room.shell(w, blue, textured('royal floor', '7c4c28', '9c6838', 0.2, 3,
                                 (1, 8, 8)))
    white = color('royal white', 'f0ece0', 0.4)
    box(0, DEEP - 0.07, 0, w, 0.06, 0.95, white)
    for i in range(10):
        a = 0.2 + i * 1.28
        for z, h in ((0.14, 0.66),):
            box(a, DEEP - 0.09, z, 1.1, 0.03, h, GOLD, 0.01)
            box(a + 0.03, DEEP - 0.1, z + 0.03, 1.04, 0.03, h - 0.06, white)
    box(0, DEEP - 0.11, 0.95, w, 0.09, 0.06, GOLD, 0.02)
    for x in (4.55, 8.1):
        window(x, 0.75, 1.3, 1.7)
        curtain(x - 0.35, 0.05, 0.42, 2.5, cloth('8c2030', 'a83040'))
        curtain(x + 1.25, 0.05, 0.42, 2.5, cloth('8c2030', 'a83040'))
    # The bed under its own roof
    for a in (0.5, 3.4):
        for y in (2.0, 3.85):
            round_(a, y, 0, 0.06, 2.25, GOLD)
            ball(a, y, 2.3, 0.09, GOLD)
    box(0.44, 1.95, 2.12, 3.05, 1.95, 0.12, cloth('8c2030', 'a83040'), 0.03)
    for i in range(12):
        ball(0.56 + i * 0.255, 1.95, 2.1, 0.13, cloth('8c2030', 'a83040'),
             0.8)
    curtain(0.42, 0.05, 0.42, 2.1, cloth('8c2030', 'a83040'))
    curtain(3.1, 0.05, 0.42, 2.1, cloth('8c2030', 'a83040'))
    room.bed(0.85, 2.2, cloth('d8c078', 'e4cc88'), GOLD)
    # A sofa and a small table on lion's feet
    m = cloth('3c6c5c', '4c7c6c')
    box(5.5, 2.7, 0.24, 2.2, 0.8, 0.22, m, 0.07)
    box(5.5, 3.35, 0.42, 2.2, 0.15, 0.6, m, 0.07)
    bar((5.5, 3.4, 1.03), (7.7, 3.4, 1.03), 0.035, GOLD)
    for a in (5.6, 7.6):
        round_(a, 2.8, 0, 0.03, 0.26, GOLD, 0.05)
        ball(a, 2.85, 0.62, 0.1, GOLD)
    room.place(6.1, 2.75, 'front', 0)
    room.place(7.1, 2.75, 'front', 0)
    room.rug(4.6, 0.8, 4.2, 1.6, '8c2030', 'd8b060')
    # A piano with its lid open
    black = color('piano', '101014', 0.08)
    for a, y in ((9.7, 2.1), (11.6, 2.1), (11.2, 3.5)):
        round_(a, y, 0, 0.05, 0.66, black, 0.07)
    box(9.5, 2.0, 0.62, 2.3, 1.7, 0.32, black, 0.1)
    box(9.42, 2.2, 0.68, 0.2, 1.3, 0.05, WHITE)
    o = box(0, 0, 0, 2.2, 0.03, 0.95, black, 0.01)
    o.location = (9.6, 3.4, 0.95)
    o.rotation_euler = (math.radians(-38), 0, 0)
    round_(8.95, 2.6, 0, 0.19, 0.48, cloth('8c2030'))
    room.place(8.95, 2.55, 'work', 1, 0, False, 0.02)
    for i, x in enumerate((9.9, 11.0, 12.1)):
        box(x, DEEP - 0.1, 1.3, 0.85, 0.04, 1.0, GOLD, 0.03)
        box(x + 0.08, DEEP - 0.12, 1.38, 0.69, 0.02, 0.84, textured(
            'royal art %d' % i, *[('3c2c1c', '8c6c3c'), ('24384c', '6c8898'),
                                  ('4c2820', 'a07048')][i], 0.7, 2.4))
        o = ball(x + 0.42, DEEP - 0.13, 1.86, 0.13, color('face', 'd8b090'))
        o.scale = (0.85, 0.2, 1.1)
        o = ball(x + 0.42, DEEP - 0.125, 1.5, 0.26, color(
            'robe %d' % i, ['7c2430', '2c4c3c', '3c3464'][i]))
        o.scale = (1.1, 0.12, 0.8)
    room.chandelier(6.6, 1.9, 2.02, 0.5)
    room.chandelier(10.6, 1.9, 2.02, 0.42)
    room.spots(w, 2.6, 26)
    room.place(4.2, 1.4, 'stand', 1)
    room.place(12.3, 1.4, 'talk', -1)
    fill(w / 2, 0, w, 30, 'ffe0b8')


# Plants on every wall, cushions on the floor, a swing
def boho(w):
    clay = textured('boho wall', 'd8a888', 'e4b89c', 0.95, 3, bump=0.2)
    room.shell(w, clay, textured('boho floor', 'b88c5c', 'cca474', 0.7, 3,
                                 (1, 8, 8), 0.2))
    # An arch painted on the wall
    for r, c in ((1.0, 'c86c48'), (0.78, 'e8c488'), (0.56, '88a088')):
        disc(2.0, 1.2, r, color('arch ' + c, c, 0.9), DEEP - 0.05
             - (1.0 - r) * 0.2, 0.01)
        box(2.0 - r, DEEP - 0.056 - (1.0 - r) * 0.2, 0, 2 * r, 0.01, 1.2,
            color('arch ' + c, c, 0.9))
    # A bed of pallets
    pine = wood_of('pine', 'd0a468', 'e0b87c')
    for i in range(3):
        box(0.7 + i * 0.87, 1.9, 0.02, 0.85, 1.7, 0.2, pine, 0.01)
    box(0.7, 1.9, 0.22, 2.6, 1.7, 0.2, LINEN, 0.07)
    box(0.68, 1.85, 0.36, 2.64, 1.05, 0.12, cloth('e8dcc8', 'f0e8d8'), 0.05)
    for i, c in enumerate(('c86c48', 'e8b858', '6c8c78', 'd89888')):
        o = box(0.85 + i * 0.6, 3.2, 0.42, 0.55, 0.18, 0.45, cloth(c), 0.08)
        o.rotation_euler = (math.radians(-18), 0, random.uniform(-.1, .1))
    for i in range(15):
        bar((1.05 + i * 0.13, DEEP - 0.12, 1.95), (
            1.05 + i * 0.13, DEEP - 0.12, 1.45 - 0.25 * math.sin(
                i / 14 * math.pi)), 0.018, LINEN)
    bar((0.95, DEEP - 0.12, 1.97), (2.97, DEEP - 0.12, 1.97), 0.022, OAK)
    # The swing
    for a in (4.55, 5.35):
        bar((a, 2.3, 0.62), (a, 2.3, HIGH), 0.014, LINEN)
    box(4.42, 2.05, 0.56, 1.06, 0.5, 0.06, OAK, 0.02)
    room.place(4.95, 2.2, 'front', 0, 0, False, 0.1)
    window(4.1, 0.95, 1.7, 1.45)
    window(9.5, 0.95, 1.7, 1.45)
    # A low table with cushions around it
    room.rug(6.1, 0.8, 3.2, 1.9, 'b84c34', 'e8c078')
    round_(7.7, 1.7, 0.02, 0.32, 0.28, textured('rattan', 'b88c4c', 'd0a460',
                                               0.8, 30, bump=0.6), 0.5, 32)
    round_(7.7, 1.7, 0.3, 0.6, 0.04, pine, sides=36)
    round_(7.7, 1.65, 0.34, 0.09, 0.12, BRASS, 0.05)
    for a, c in ((6.65, 'e8b858'), (8.75, '6c8c78'), (7.4, 'c86c48')):
        round_(a, 1.9 if a != 7.4 else 2.7, 0.02, 0.33, 0.18, cloth(c),
               sides=30)
    room.place(6.68, 1.85, 'sit', 1, 0, False, -0.25)
    room.place(8.72, 1.85, 'sit', -1, 0, False, -0.25)
    # Plants, plants
    for x, h, p in ((3.75, 1.7, 'c86c48'), (6.2, 1.9, 'e8dcc8'),
                    (9.2, 1.4, '6c8c78'), (12.6, 2.1, 'c86c48')):
        plant(x, 3.5, 0, h, color('pot ' + p, p))
    for i in range(9):
        x, n = 3.6 + i * 1.05, 4 + (i * 5) % 5
        round_(x, 2.9, 2.42, 0.13, 0.15, color('hang pot', 'e8dcc8'), 0.16)
        for j in range(n):
            for s in (-1, 1):
                ball(x + s * (0.12 + 0.02 * j), 2.85, 2.45 - j * 0.12, 0.07,
                     LEAF, 0.8)
    room.kitchen(11.3, 2, color('boho kitchen', '6c8c78'))
    room.shelves(9.3, 1.9, 1, lambda x, y, z, i: round_(
        x, y, z, 0.07, 0.16, color('mug %d' % (i % 3), [
            'c86c48', 'e8c488', '88a088'][i % 3]), 0.09), 0.3, OAK, 0.4, 0.35)
    for i in range(24):
        ball(3.4 + i * 0.4, 2.2, 2.32 - 0.12 * abs(math.sin(i * 0.52)), 0.04,
             WARM)
    room.spots(w, 2.6, 34)
    room.place(10.6, 1.6, 'stand', 1)
    room.place(3.9, 1.2, 'talk', 1)
    fill(w / 2, 0, w, 28)


# Children live here: a tent, a slide from the bed, trains on the floor
def family(w):
    room.shell(w, textured('family wall', 'a8c8d0', 'b4d2da', 0.95, 2),
               PARQUET)
    toys = ['e8503c', '3c90c8', 'f4c030', '58b060']
    # Hills and clouds on the wall
    for x, r in ((1.0, 1.1), (2.6, 0.9), (4.0, 1.2)):
        disc(x, 0.05, r, color('hill %d' % (r > 1), ['88b878', '6ca868'][
            r > 1], 0.9), DEEP - 0.04 - (r > 1) * 0.02, 0.01)
    for x, z in ((0.8, 2.05), (3.0, 2.2), (4.3, 1.95)):
        for a, r in ((-0.2, 0.13), (0, 0.19), (0.22, 0.14)):
            disc(x + a, z, r, WHITE, DEEP - 0.05, 0.01)
    # A bed like a house, with a slide
    red = color('t red', toys[0], 0.4)
    for a in (0.35, 2.45):
        for y in (2.4, 3.7):
            box(a, y, 0, 0.09, 0.09, 1.75, WHITE)
        bar((a + 0.045, 2.44, 1.75), (1.45, 2.44, 2.35), 0.045, red)
    box(0.35, 2.4, 1.0, 2.2, 1.4, 0.09, WHITE)
    box(0.42, 2.45, 1.09, 2.05, 1.25, 0.15, LINEN, 0.05)
    box(0.4, 2.4, 1.18, 1.5, 1.25, 0.12, cloth('f4c030', 'f8d050'), 0.05)
    box(0.45, 2.7, 0.02, 1.9, 1.1, 0.3, cloth('3c90c8'), 0.06)
    for i in range(6):
        t = i / 6
        a, b = (2.55 + 1.4 * t, 1.02 - 0.95 * math.sin(t * 1.5)), (
            2.55 + 1.4 * (t + 1 / 6), 1.02 - 0.95 * math.sin((t + 1 / 6)
                                                             * 1.5))
        for y in (2.5, 2.65, 2.8, 2.95):
            bar((a[0], y, a[1]), (b[0], y, b[1]), 0.09, red)
    # The tent
    for a, b in ((4.45, 5.15), (5.85, 5.15)):
        bar((a, 2.6, 0), (b + (0.1 if a < 5 else -0.1), 2.8, 1.95), 0.022,
            OAK)
    for i in range(6):
        p, q = i / 6, (i + 1) / 6
        room.flat([(4.5 + p * 1.3, 0.02), (4.5 + q * 1.3, 0.02),
                   (5.15, 1.72)], 2.75, 0.02, cloth(
                       ['f0ece0', 'e87858'][i % 2]))
    room.flat([(4.95, 0.03), (5.35, 0.03), (5.15, 1.1)], 2.72, 0.02, color(
        'tent in', '4c3c34'))
    # Trains on a ring of rails
    for i in range(30):
        a = i * 2 * math.pi / 30
        o = box(-0.09, -0.02, 0.01, 0.18, 0.04, 0.02, OAK)
        o.location = (4.9 + 0.75 * math.cos(a), 1.25 + 0.38 * math.sin(a),
                      0.02)
        o.rotation_euler = (0, 0, a)
    for i in range(3):
        box(4.55 + i * 0.3, 0.82, 0.05, 0.25, 0.13, 0.13 + 0.07 * (i == 2),
            color('t %d' % i, toys[i], 0.4), 0.02)
    for i in range(16):
        s = 0.12
        box(6.3 + (i % 4) * 0.14, 1.1 + 0.1 * (i // 8), 0.01 + (i // 4)
            * 0.12, s, s, s, color('t %d' % (i * 7 % 4), toys[i * 7 % 4],
                                   0.4), 0.01)
    room.place(3.9, 1.3, 'talk', 1)
    # The room where all sit: a long sofa, a table with six chairs
    room.sofa(6.6, 2.9, 2.5, cloth('5c7c98', '6c8ca8'), cloth('f4c030'))
    room.place(7.3, 2.95, 'front', 0)
    room.place(8.3, 2.95, 'front', 0)
    window(7.0, 1.15, 1.7, 1.2)
    room.table(9.9, 1.8, 1.9, 0.85, OAK, 0.74)
    for i, c in enumerate(toys):
        a = 9.55 if i == 0 else 12.15 if i == 3 else 10.0 + i * 0.4
        if i in (0, 3):
            chair(a, 2.2, 0, color('t %d' % i, c, 0.4), 90 if i == 0 else -90)
            room.place(a, 2.15, 'sit', 1 if i == 0 else -1)
        round_(10.2 + i * 0.42, 2.05, 0.74, 0.1, 0.015, WHITE)
    ball(10.85, 2.25, 0.82, 0.1, color('t 0', toys[0], 0.4))
    room.kitchen(10.0, 4, color('family kitchen', 'f4f0e4'))
    for i in range(7):
        picture(5.95 + (i % 3) * 0.33, 1.55 + (i // 3) * 0.3, 0.26, 0.22,
                toys[i % 4], toys[(i + 1) % 4])
    for i in range(12):
        o = room.flat([(6.2 + i * 0.32, 2.32), (6.46 + i * 0.32, 2.32),
                       (6.33 + i * 0.32, 2.1)], 3.0, 0.01, color(
                           't %d' % (i % 4), toys[i % 4], 0.4))
    pendant(10.85, 2.1, 1.95, 40, color('t 2', toys[2], 0.4))
    room.spots(w, 2.4, 40)
    fill(w / 2, 0, w, 30)


# #pragma mark - coffee bars, 9 meters


# Vienna: newspapers on sticks, velvet and cakes as high as a hat
def vienna(w):
    wood = wood_of('mahogany', '5c2c1c', '7c4028', 0.25)
    room.shell(w, wallpaper('vienna paper', 'c8b078', 'd4bc88', 0.24),
               parquet_star())
    box(0, DEEP - 0.07, 0, w, 0.06, 1.2, wood)
    for i in range(7):
        box(0.2 + i * 1.26, DEEP - 0.1, 0.15, 1.05, 0.04, 0.88, wood, 0.03)
    box(0, DEEP - 0.12, 1.2, w, 0.1, 0.06, wood, 0.02)
    box(0.35, 2.3, 0, 3.1, 0.7, 1.05, wood, 0.03)
    box(0.28, 2.22, 1.05, 3.25, 0.85, 0.05, textured(
        'b marble', 'd8d2c8', 'f0ece4', 0.12, 2), 0.02)
    box(0.55, 2.35, 1.1, 2.0, 0.5, 0.62, GLASS)
    cakes = [('6c3820', 'f4e4d0'), ('f0b8c0', 'f8f0e8'), ('e8c060', '8c4c24'),
             ('8c2c38', 'f8f0e8')]
    for i in range(8):
        x, z = 0.78 + (i % 4) * 0.5, 1.12 + 0.3 * (i // 4)
        a, b = cakes[(i * 3 + i // 4) % 4]
        for n in range(3):
            round_(x, 2.6, z + n * 0.055, 0.18, 0.055, color(
                'cake ' + (a if n % 2 == 0 else b), a if n % 2 == 0 else b))
        ball(x, 2.6, z + 0.18, 0.03, RED)
    box(0.55, 2.35, 1.4, 2.0, 0.5, 0.012, GLASS)
    # The machine of copper with an eagle's height
    round_(3.05, 2.65, 1.1, 0.17, 0.55, color('copper', 'b06840', 0.25, 1.0))
    ball(3.05, 2.65, 1.65, 0.17, color('copper', 'b06840', 0.25, 1.0))
    ball(3.05, 2.65, 1.88, 0.05, BRASS)
    room.place(1.5, 3.2, 'stand', 0, 1.1, True)
    velvet = textured('velvet', '6c1c34', '8c2c44', 0.9, 14, bump=0.3)
    marble = textured('b marble', 'd8d2c8', 'f0ece4', 0.12, 2)
    box(4.2, 3.3, 0.08, 4.6, 0.75, 0.38, velvet, 0.07)
    box(4.2, 3.8, 0.4, 4.6, 0.25, 0.62, velvet, 0.09)
    for i, x in enumerate((4.95, 6.5, 8.05)):
        round_(x, 2.3, 0.72, 0.38, 0.035, marble, sides=36)
        round_(x, 2.3, 0, 0.03, 0.72, BLACK)
        round_(x, 2.3, 0, 0.22, 0.03, BLACK)
        round_(x - 0.1, 2.2, 0.755, 0.04, 0.06, WHITE, 0.055)
        round_(x + 0.15, 2.2, 0.755, 0.1, 0.012, STEEL)
        room.place(x, 3.05, 'front', 0, 0.75)
        if i != 1:
            s = 1 if i == 0 else -1
            chair(x - 0.7 * s, 2.3, 0, wood, 90 * s)
            room.place(x - 0.68 * s, 2.25, 'sit', s)
    for i in range(4):
        box(3.75 + i * 0.09, DEEP - 0.2, 1.3, 0.03, 0.03, 0.75, wood)
        box(3.74 + i * 0.09, DEEP - 0.19, 1.35, 0.05, 0.1, 0.6, color(
            'paper', 'e8e4d8', 0.9))
    for x in (5.0, 7.0):
        box(x, DEEP - 0.09, 1.38, 1.3, 0.05, 0.85, BRASS, 0.03)
        box(x + 0.06, DEEP - 0.11, 1.44, 1.18, 0.03, 0.73, textured(
            'old mirror', '8c8470', 'c8bc9c', 0.25, 1.2))
    room.chandelier(6.6, 1.9, 2.1, 0.42)
    pendant(1.9, 2.2, 2.05, 30, BRASS)
    room.spots(w, 2.6, 26)
    fill(w / 2, 0, w, 24, 'ffdcb0')


def parquet_star():
    return textured('vienna floor', '7c4c28', '9c6c3c', 0.25, 5, (1, 3, 9),
                    0.1)


# Sacks of beans and a roaster as big as a car
def roastery(w):
    concrete = textured('raw wall', '8c8c88', 'a0a09c', 0.95, 2, bump=0.4)
    room.shell(w, concrete, textured('raw floor', '6c6c6c', '7c7c7c', 0.5, 3))
    iron = color('beam', '2c3034', 0.5, 0.6)
    copper = color('copper', 'b06840', 0.25, 1.0)
    # The roaster
    x = 1.9
    round_(0, 0, 0, 0.62, 1.2, iron, sides=40, turn=(
        0, math.radians(90), 0)).location = (x - 0.1, 3.1, 1.12)
    round_(x - 0.6, 2.45, 0.35, 0.55, 0.16, copper, sides=40)
    round_(x - 0.6, 2.45, 0.5, 0.5, 0.02, textured('beans', '3c1c10',
                                                   '6c3820', 0.6, 40,
                                                   bump=1.0), sides=40)
    round_(x - 0.6, 2.45, 0, 0.09, 0.35, iron)
    disc(x - 0.62 + 0.62, 1.12, 0.45, copper, 2.52, 0.05)
    disc(x, 1.12, 0.15, light('fire', 'ff8030', 5), 2.48, 0.03)
    round_(x, 3.1, 1.7, 0.16, 0.34, iron, 0.4, 32)
    for a in (x - 0.5, x + 0.5):
        box(a - 0.07, 2.85, 0, 0.14, 0.5, 0.55, iron)
    round_(x + 0.75, 3.7, 1.0, 0.12, 2.2, STEEL)
    # Sacks
    jute = textured('jute', 'b09468', 'c8ac80', 0.98, 50, bump=0.8)
    for x, y, z in ((3.35, 3.2, 0), (4.05, 3.3, 0), (3.7, 3.25, 0.5),
                    (0.5, 1.6, 0)):
        o = ball(x, y, z + 0.27, 0.36, jute)
        o.scale = (1.0, 0.8, 0.82)
        words('COFFEE', x, y - 0.31, z + 0.22, 0.1, WALNUT)
    # The bar of steel, with lamps on pipes
    box(4.9, 2.3, 0, 3.7, 0.7, 1.0, concrete, 0.01)
    box(4.8, 2.2, 1.0, 3.9, 0.9, 0.07, OAK, 0.02)
    box(5.2, 2.45, 1.07, 0.95, 0.5, 0.42, STEEL, 0.05)
    for i in range(3):
        bar((5.38 + i * 0.28, 2.4, 1.25), (5.38 + i * 0.28, 2.2, 1.22), 0.02,
            BLACK)
    for i in range(3):
        round_(6.55 + i * 0.35, 2.55, 1.07, 0.08, 0.05, GLASS)
        round_(6.55 + i * 0.35, 2.55, 1.32, 0.03, 0.14, GLASS, 0.09)
        bar((6.55 + i * 0.35, 2.7, 1.07), (6.55 + i * 0.35, 2.7, 1.45), 0.01,
            BRASS)
    room.place(7.9, 3.2, 'stand', 0, 1.07, True)
    room.place(5.7, 3.2, 'stand', 0, 1.07, True)
    for i in range(4):
        stool(5.3 + i * 0.9, 1.6, OAK, 0.7, iron)
    room.place(6.2, 1.57, 'sit', 1, seat=0.3)
    room.place(8.0, 1.57, 'sit', -1, seat=0.3)
    for r in range(2):
        box(4.9, DEEP - 0.3, 1.35 + r * 0.42, 3.7, 0.26, 0.04, OAK)
        for i in range(12):
            round_(5.05 + i * 0.31, DEEP - 0.17, 1.39 + r * 0.42, 0.08, 0.2,
                   color('tin %d' % (i % 3), ['2c3034', 'b06840',
                                              'd8d4c8'][i % 3], 0.4))
    neon([(3.0, 1.75), (3.0, 1.95), (3.5, 1.95), (3.5, 1.75), (3.0, 1.75)],
         DEEP - 0.1, 'ffd080', 9)
    neon([(3.5, 1.9), (3.62, 1.88), (3.62, 1.8), (3.5, 1.79)], DEEP - 0.1,
         'ffd080', 9)
    for a in (3.15, 3.35):
        neon([(a, 2.02), (a + 0.05, 2.1), (a, 2.18), (a + 0.05, 2.26)],
             DEEP - 0.1, 'ffffff', 7)
    bar((0, 2.2, 2.62), (w, 2.2, 2.62), 0.03, copper)
    for i in range(6):
        x = 0.9 + i * 1.45
        bar((x, 2.2, 2.6), (x, 2.2, 2.2), 0.01, BLACK)
        ball(x, 2.2, 2.12, 0.08, light('bulb old', 'ffb860', 9))
        lamp(x, 2.1, 2.05, 24, 'ffc890', 0.3)
    room.place(4.4, 1.4, 'talk', -1)
    fill(w / 2, 0, w, 24)


# Coffee with cats
def cat_cafe(w):
    room.shell(w, color('cat wall', 'f0d4cc', 0.95), textured(
        'cat floor', 'd0a878', 'e0bc8c', 0.6, 3, (1, 8, 8), 0.1))
    birch = wood_of('birch', 'd8b888', 'e8cca0')
    # Shelves to walk on, all over the wall
    steps = [(3.4, 1.0), (4.2, 1.35), (5.0, 1.7), (5.9, 1.95), (6.9, 1.65),
             (7.7, 1.25)]
    for x, z in steps:
        box(x, DEEP - 0.42, z, 0.62, 0.4, 0.05, birch, 0.01)
    ring_of(6.45, 1.25, 0.24, birch, 0.045, DEEP - 0.3)
    coats = ['d88838', '5c5c64', 'f0ece4', '2c2a2c', 'c8a070']

    def cat(x, y, z, k, sits=True, s=1.0, side=1):
        m = color('cat ' + coats[k], coats[k], 0.95)
        o = ball(x, y, z + 0.13 * s, 0.14 * s, m)
        o.scale = (0.9, 0.8, 1.15) if sits else (1.5, 0.8, 0.75)
        h = (x + (0.05 if sits else 0.2) * s * side, y - 0.05,
             z + (0.32 if sits else 0.2) * s)
        ball(*h, 0.095 * s, m)
        for a in (-0.055, 0.055):
            round_(h[0] + a * s, h[1], h[2] + 0.06 * s, 0.03 * s, 0.07 * s, m,
                   0.003)
            ball(h[0] + a * 0.7 * s, h[1] - 0.085 * s, h[2] + 0.01, 0.014
                 * s, color('cat eye', '70c060', 0.1))
        bar((x - 0.12 * s * side, y, z + 0.05), (x - 0.27 * s * side,
                                               y - 0.05, z + 0.12), 0.028
            * s, m)
    cat(4.5, DEEP - 0.3, 1.4, 0)
    cat(6.2, DEEP - 0.3, 2.0, 2, False, 1, -1)
    cat(8.0, DEEP - 0.3, 1.3, 3)
    cat(3.65, DEEP - 0.3, 1.05, 4, False)
    # The tree to scratch
    post = textured('sisal', 'c8ac80', 'd8c098', 0.98, 40, (1, 1, 6), 0.9)
    round_(8.35, 2.9, 0, 0.36, 0.06, birch, sides=30)
    round_(8.35, 2.9, 0.06, 0.08, 1.1, post)
    round_(8.35, 2.9, 0.62, 0.3, 0.05, birch, sides=30)
    round_(8.35, 2.9, 1.14, 0.3, 0.06, cloth('e8a0a0'), sides=30)
    cat(8.35, 2.7, 0.67, 1)
    # A small counter with a sign
    room.counter(0.4, 2.4, color('cat front', 'e8a0a0'), birch)
    box(1.7, 2.45, 1.07, 0.7, 0.45, 0.4, STEEL, 0.05)
    for i in range(4):
        round_(0.7 + i * 0.2, 2.5, 1.07, 0.05, 0.1, WHITE, 0.06)
    room.place(1.2, 3.2, 'stand', 0, 1.07, True)
    disc(1.5, 1.8, 0.4, color('cat sign', 'e8787c'), DEEP - 0.08)
    for a in (-0.25, 0.25):
        room.flat([(1.5 + a - 0.13, 2.08), (1.5 + a + 0.13, 2.08), (
            1.5 + a * 1.25, 2.38)], DEEP - 0.12, 0.03, color('cat sign',
                                                             'e8787c'))
    for a in (-0.14, 0.14):
        ball(1.5 + a, DEEP - 0.14, 1.86, 0.045, WHITE)
        for n in (-1, 0, 1):
            bar((1.5 + a * 0.8, DEEP - 0.14, 1.72), (
                1.5 + a * 2.6, DEEP - 0.14, 1.72 + 0.05 * n), 0.008, WHITE)
    # Tables near the floor and cushions
    for x in (4.3, 6.7):
        round_(x, 1.9, 0.62, 0.42, 0.04, birch, sides=34)
        round_(x, 1.9, 0, 0.05, 0.62, WHITE)
        round_(x, 1.9, 0, 0.24, 0.03, WHITE, sides=30)
        round_(x - 0.15, 1.8, 0.66, 0.04, 0.07, WHITE, 0.055)
        for a, s in ((-0.75, 1), (0.75, -1)):
            chair(x + a, 1.95, 0, color('cat chair', '88b0a8'), 90 * s)
            room.place(x + a, 1.9, 'sit', s)
    cat(5.5, 1.2, 0, 0, True, 1.1)
    cat(3.2, 1.3, 0, 1, False, 1.1)
    ball(5.05, 1.05, 0.06, 0.06, color('wool', '3c78a8', 0.95))
    for x in (2.75, 4.7, 6.9):
        pendant(x, 1.9, 2.0, 32, color('cat lamp', 'f8f0e8'))
    room.spots(w, 2.4, 30)
    fill(w / 2, 0, w, 26)


# Books up to the ceiling with a ladder on a rail
def book_cafe(w):
    green = color('book green', '24443c', 0.6)
    room.shell(w, green, textured('book floor', '5c3820', '74492c', 0.4, 3,
                                  (1, 8, 8)))
    oak = wood_of('dark oak', '4c301c', '644028', 0.5)
    room.books(3.0, 5.8, 6, 0.1, oak)
    bar((3.0, DEEP - 0.5, 2.28), (8.8, DEEP - 0.5, 2.28), 0.022, BRASS)
    for a in (5.5, 5.95):
        bar((a, 2.95, 0), (a, DEEP - 0.5, 2.36), 0.025, oak)
    for i in range(7):
        t = (i + 0.6) / 7.6
        bar((5.5, 2.95 + 0.75 * t, 2.36 * t), (5.95, 2.95 + 0.75 * t,
                                              2.36 * t), 0.018, oak)
    # The counter at the left, with a board to write on
    box(0.35, 2.3, 0, 2.3, 0.7, 1.05, oak, 0.02)
    for i in range(3):
        box(0.43 + i * 0.75, 2.27, 0.15, 0.66, 0.03, 0.75, green, 0.01)
    box(0.28, 2.2, 1.05, 2.45, 0.85, 0.05, BRASS, 0.01)
    box(0.55, 2.45, 1.1, 0.75, 0.45, 0.42, BRASS, 0.06)
    for i in range(3):
        round_(1.6 + i * 0.32, 2.5, 1.1, 0.12, 0.02, WHITE)
        round_(1.6 + i * 0.32, 2.5, 1.12, 0.09, 0.07, textured(
            'muffin', '8c5020', 'c8843c', 0.7, 14), 0.11)
    room.place(1.6, 3.2, 'stand', 0, 1.1, True)
    box(0.45, DEEP - 0.09, 1.35, 2.1, 0.05, 0.95, oak, 0.02)
    box(0.52, DEEP - 0.11, 1.42, 1.96, 0.03, 0.81, color('board', '20282c',
                                                       0.95))
    words('Chapter One', 1.5, DEEP - 0.13, 1.92, 0.27, WHITE)
    for i in range(3):
        box(0.75, DEEP - 0.125, 1.77 - i * 0.12, 1.0 - 0.15 * (i % 2), 0.01,
            0.025, WHITE)
        box(2.05, DEEP - 0.125, 1.77 - i * 0.12, 0.22, 0.01, 0.025, YELLOW)
    # Deep chairs with a lamp
    for x, s, c in ((3.6, 1, '8c3c2c'), (7.9, -1, 'a8783c')):
        m = textured('wing ' + c, c, c, 0.9, 10, bump=0.3)
        box(x - 0.4, 1.9, 0.12, 0.8, 0.8, 0.32, m, 0.08)
        box(x - 0.4 if s > 0 else x + 0.22, 1.9, 0.35, 0.18, 0.8, 0.72, m,
            0.07)
        box(x - 0.36, 2.55, 0.35, 0.72, 0.18, 0.35, m, 0.07)
        room.place(x + 0.05 * s, 2.05, 'sit', s, 0, False, -0.04)
    round_(4.6, 1.9, 0.5, 0.3, 0.03, oak, sides=30)
    round_(4.6, 1.9, 0, 0.03, 0.5, BRASS)
    for i in range(3):
        box(4.45 + 0.02 * i, 1.8, 0.53 + i * 0.05, 0.3, 0.22, 0.045, cloth(
            ['8c3c2c', '3c5c78', 'c8a050'][i]), 0.005)
    round_(6.7, 1.9, 0.72, 0.42, 0.035, oak, sides=34)
    round_(6.7, 1.9, 0, 0.04, 0.72, BRASS)
    round_(6.55, 1.8, 0.755, 0.045, 0.07, WHITE, 0.055)
    room.place(6.0, 1.4, 'hold', 1)
    room.rug(3.2, 0.8, 5.2, 1.7, '6c2c28', 'b88c50')
    for x in (4.6, 6.7):
        stained(x, 2.0, 1.95)
    lamp(1.5, 2.0, HIGH - 0.1, 30, wide=0.8)
    room.spots(w, 2.4, 34)
    fill(w / 2, 0, w, 22, 'ffd8a8')


# #pragma mark - hotel rooms


# 4 meters: a hut on the beach
def beach_hut(w, messy=False):
    white = color('hut white', 'f0f4f0', 0.7)
    blue = color('hut blue', '4898b8', 0.6)
    room.shell(w, white, textured('white wood', 'd8d0c0', 'e8e0d0', 0.7, 3,
                                  (1, 7, 7), 0.3))
    for i in range(int(w / 0.25)):
        box(0.06 + i * 0.25, DEEP - 0.05, 0, 0.235, 0.03, HIGH, white
            if i % 2 else blue, 0.004)
    window(2.6, 1.1, 1.0, 1.1)
    room.bed(0.35, 1.45, cloth('e8a048' if not messy else 'e8a048',
                              'f0b060'), white, messy)
    # An oar, a net with floats, a board as a table
    bar((1.0, DEEP - 0.12, 1.75), (2.2, DEEP - 0.12, 2.15), 0.02, OAK)
    o = ball(0.95, DEEP - 0.12, 1.72, 0.17, blue)
    o.scale = (1.4, 0.2, 0.6)
    o = box(2.35, 1.6, 0.42, 1.35, 0.45, 0.05, color('coral', 'e8705c'),
            0.02)
    for a in (2.6, 3.45):
        round_(a, 1.8, 0, 0.03, 0.43, OAK)
    round_(3.0, 1.8, 0.47, 0.05, 0.16, GLASS, 0.06)
    for i in range(5):
        ball(2.55 + i * 0.12, 1.75, 0.5, 0.035, color('shell', 'f0d8c8'))
    plant(3.6, 3.4, 0, 1.4, blue)
    pendant(2.4, 2.0, 2.05, 36, textured('rattan', 'b88c4c', 'd0a460', 0.8,
                                         30))
    room.place(2.3, 1.3, 'stand', -1)
    room.spots(w, 2, 30)
    fill(w / 2, 0, w, 16)


# 4 meters: a cabin of a night train
def night_train(w, messy=False):
    wood = wood_of('train wood', '6c3420', '8c4c2c', 0.2)
    room.shell(w, wood, textured('train carpet', '24344c', '2c4060', 0.95,
                                 30))
    for i in range(4):
        box(0.12 + i * 0.96, DEEP - 0.07, 0.15, 0.86, 0.04, 0.8, wood, 0.02)
    # The land goes by outside
    view = [('88b8d8', '7ca058'), ('20284c', '1c2c38')][parts.EVENING]
    box(1.35, DEEP - 0.1, 1.05, 1.5, 0.05, 1.05, BRASS, 0.05)
    box(1.42, DEEP - 0.12, 1.12, 1.36, 0.03, 0.91, light('sky train', view[0],
                                                       0.8))
    for i in range(5):
        o = ball(1.6 + i * 0.25, DEEP - 0.125, 1.21, 0.2, light(
            'land train', view[1], 0.6))
        o.scale = (0.55, 0.05, 0.7)
    box(1.42, DEEP - 0.13, 1.12, 1.36, 0.01, 0.1, light('land train', view[1],
                                                       0.6))
    # Two beds above each other
    for z in (0.35, 1.52):
        box(0.12, 2.2, z, 1.12, 1.85, 0.1, wood, 0.02)
        box(0.16, 2.2, z + 0.1, 1.05, 1.8, 0.13, LINEN, 0.05)
        o = box(0.14, 2.16, z + 0.18, 1.09, 1.2, 0.11, cloth(
            '8c2830', 'a03840'), 0.05)
        if messy:
            o.rotation_euler = (0.05, 0.12, 0.2)
        box(0.35, 3.4, z + 0.23, 0.66, 0.42, 0.14, WHITE, 0.06)
        lamp(0.7, 3.4, z + 0.85, 6, 'ffc070', 0.2)
    for a in (1.3, 1.6):
        bar((a, 2.15, 0), (a, 2.15, 1.75), 0.016, BRASS)
    for i in range(5):
        bar((1.3, 2.15, 0.3 + i * 0.3), (1.6, 2.15, 0.3 + i * 0.3), 0.014,
            BRASS)
    # A chair of red velvet, a table that folds, bags in the net
    m = textured('train seat', '8c2830', 'a03840', 0.9, 14, bump=0.3)
    box(2.95, 2.9, 0.1, 0.95, 0.95, 0.36, m, 0.07)
    box(2.95, 3.6, 0.4, 0.95, 0.24, 0.85, m, 0.09)
    room.place(3.4, 2.95, 'front', 0)
    box(1.85, 3.3, 0.72, 0.85, 0.75, 0.04, wood, 0.01)
    bar((2.27, 3.4, 0), (2.27, 3.4, 0.72), 0.025, BRASS)
    round_(2.5, 3.6, 0.76, 0.02, 0.22, BRASS)
    round_(2.5, 3.6, 0.95, 0.12, 0.14, light('train lamp', 'ffd090', 4),
           0.06)
    lamp(2.5, 3.3, 0.95, 12, 'ffd090', 0.2)
    for a in (2.95, 3.85):
        bar((a, 3.55, 2.02), (a, DEEP, 2.02), 0.015, BRASS)
    bar((2.9, 3.55, 2.02), (3.9, 3.55, 2.02), 0.018, BRASS)
    box(3.0, 3.6, 2.05, 0.6, 0.42, 0.32, textured('trunk', '6c4020', '84542c',
                                                 0.5, 8), 0.04)
    room.place(2.35, 1.4, 'stand', 1)
    room.spots(w, 1.9, 26)
    fill(w / 2, 0, w, 16, 'ffd8a8')


# 4 meters: loud colors and dots
def pop_art(w, messy=False):
    room.shell(w, color('pop yellow', 'f8d028', 0.8), color(
        'pop floor', '2c2c34', 0.2))
    pink = color('pop pink', 'f05088', 0.6)
    for i in range(18):
        for j in range(12):
            r = 0.075 * max(0, 1.2 - math.hypot(i - 14, j - 9) / 9)
            if r > 0.01:
                disc(0.15 + i * 0.22, 0.35 + j * 0.19, r, pink, DEEP - 0.03,
                     0.008)
    # A cloud with a cry in it
    star = []
    for i in range(24):
        a, r = i * math.pi / 12, 0.62 if i % 2 else 0.42
        star.append((1.05 + 1.05 * r * math.cos(a) * 1.25, 1.78 + r
                     * math.sin(a)))
    room.flat(star, DEEP - 0.08, 0.02, color('pop red', 'e83828'))
    star = [(1.05 + (x - 1.05) * 0.86, 1.78 + (z - 1.78) * 0.86)
            for x, z in star]
    room.flat(star, DEEP - 0.1, 0.02, WHITE)
    words('WOW!', 1.05, DEEP - 0.14, 1.65, 0.4, color('pop blue', '2070d8'))
    room.bed(0.3, 1.5, cloth('2070d8', '3080e8'), pink, messy)
    # A sofa like lips
    red = color('pop lips', 'e02840', 0.35)
    for a, z, r in ((-0.35, 0.62, 0.3), (0.35, 0.62, 0.3)):
        o = ball(2.95 + a, 2.9, z, r, red)
        o.scale = (1.5, 0.6, 0.85)
    o = ball(2.95, 2.6, 0.33, 0.45, red)
    o.scale = (1.75, 0.9, 0.5)
    room.place(2.95, 2.35, 'front', 0)
    box(2.3, DEEP - 0.09, 1.35, 1.3, 0.04, 0.95, BLACK)
    for i in range(4):
        c = [('f05088', 'f8d028'), ('28b0a8', 'f05088'), ('2070d8', 'f8f0e0'),
             ('f8d028', 'e83828')][i]
        x, z = 2.33 + (i % 2) * 0.63, 1.38 + (i // 2) * 0.45
        box(x, DEEP - 0.11, z, 0.61, 0.02, 0.43, color('pop %d' % i, c[0]))
        o = round_(x + 0.3, DEEP - 0.12, z + 0.05, 0.09, 0.2, color(
            'can %d' % i, c[1]))
        o.scale = (1, 0.1, 1)
        round_(x + 0.3, DEEP - 0.125, z + 0.25, 0.035, 0.1, color(
            'can %d' % i, c[1])).scale = (1, 0.1, 1)
    tall_lamp(2.05, 3.2, 'ff80b0', 16, 1.2)
    room.spots(w, 1.9, 40)
    room.place(3.65, 1.4, 'stand', -1)
    fill(w / 2, 0, w, 20)


# 10 meters: a palace on the Nile
def pharaoh(w, messy=False):
    stone = textured('temple', 'c8a468', 'd8b880', 0.9, 3, bump=0.4)
    room.shell(w, stone, tiles('temple floor', 'd8c090', '9c7c48', 0.3, 0.8,
                               0.8))
    blue, red = color('nile blue', '1c5c98', 0.4), color('nile red',
                                                         'b83c28', 0.5)
    for x in (0.35, 3.75, 6.3, 9.65):
        round_(x, 3.75, 0, 0.27, 0.18, stone)
        round_(x, 3.75, 0.18, 0.2, 1.85, stone, 0.17)
        for i, m in enumerate((blue, GOLD, red, GOLD)):
            round_(x, 3.75, 1.72 + i * 0.08, 0.2, 0.05, m)
        round_(x, 3.75, 2.03, 0.18, 0.4, blue, 0.36)
        for i in range(8):
            a = i * math.pi / 4
            ball(x + 0.27 * math.cos(a), 3.75 + 0.27 * math.sin(a), 2.28,
                 0.06, GOLD, 1.5)
    # Signs on the wall
    for i in range(44):
        x, z = 4.2 + (i % 11) * 0.185, 0.95 + (i // 11) * 0.3
        m = (blue, red, BLACK)[i % 3]
        k = (i * 7) % 5
        if k == 0:
            disc(x, z, 0.055, m, DEEP - 0.03, 0.01)
        elif k == 1:
            box(x - 0.06, DEEP - 0.035, z, 0.12, 0.01, 0.03, m)
            box(x - 0.06, DEEP - 0.035, z - 0.06, 0.12, 0.01, 0.03, m)
        elif k == 2:
            room.flat([(x - 0.06, z - 0.06), (x + 0.06, z - 0.06),
                       (x, z + 0.07)], DEEP - 0.035, 0.01, m)
        elif k == 3:
            bar((x, DEEP - 0.03, z - 0.08), (x, DEEP - 0.03, z + 0.03), 0.012,
                m)
            disc(x, z + 0.05, 0.035, m, DEEP - 0.03, 0.01)
        else:
            o = ball(x, DEEP - 0.03, z, 0.07, m)
            o.scale = (1, 0.1, 0.5)
    # A sun with wings over the bed
    disc(2.05, 1.92, 0.2, GOLD, DEEP - 0.08)
    for s in (-1, 1):
        for i in range(7):
            o = box(0, 0, 0, 0.62 - i * 0.05, 0.02, 0.055, (blue, GOLD, red)[
                i % 3], 0.01)
            o.location = (2.05 + s * 0.2 - (0.62 - i * 0.05 if s < 0 else 0),
                          DEEP - 0.09, 1.98 - i * 0.058)
    room.bed(0.95, 2.2, cloth('f0e8d0', 'f8f0dc'), GOLD, messy)
    for a in (0.8, 3.15):
        ball(a + 0.03, 1.9, 0.86, 0.13, GOLD)
        box(a - 0.06, 1.88, 0, 0.17, 0.2, 0.75, GOLD, 0.03)
    # The one of stone, with a cloth of stripes
    x = 7.95
    for i in range(9):
        room.flat([(x - 0.62 + i * 0.03, 0.45 + i * 0.13), (
            x + 0.62 - i * 0.03, 0.45 + i * 0.13), (
                x + 0.6 - i * 0.045, 0.58 + i * 0.13), (
                    x - 0.6 + i * 0.045, 0.58 + i * 0.13)], DEEP - 0.3 - 0.0,
                  0.12, (blue, GOLD)[i % 2])
    o = ball(x, DEEP - 0.4, 1.12, 0.3, GOLD)
    o.scale = (0.85, 0.5, 1.15)
    for a in (-0.1, 0.1):
        o = ball(x + a, DEEP - 0.55, 1.17, 0.05, WHITE)
        o.scale = (1, 0.3, 0.5)
        ball(x + a, DEEP - 0.57, 1.17, 0.022, BLACK)
    box(x - 0.04, DEEP - 0.58, 0.55, 0.08, 0.06, 0.3, blue, 0.02)
    ball(x, DEEP - 0.5, 1.62, 0.06, GOLD, 1.6)
    box(x - 0.8, DEEP - 0.6, 0, 1.6, 0.58, 0.45, stone, 0.03)
    # A bath in the floor, steps with cushions
    round_(5.1, 1.9, 0, 0.95, 0.28, stone, sides=8)
    round_(5.1, 1.9, 0.28, 0.82, 0.015, light('bath nile', '40c0d0', 0.8),
           sides=8)
    for i in range(9):
        ball(5.1 + 0.6 * math.cos(i * 2.2), 1.9 + 0.5 * math.sin(i * 2.2),
             0.31, 0.06, color('lotus', 'f0a8c8'), 0.6)
    box(7.0, 2.3, 0, 1.9, 0.75, 0.42, cloth('b83c28', 'c84c34'), 0.07)
    for a in (7.2, 8.7):
        o = round_(0, 0, 0, 0.11, 0.7, GOLD, turn=(math.radians(-90), 0, 0))
        o.location = (a - 0.25 if a < 8 else a + 0.2, 2.32, 0.5)
    room.place(7.5, 2.3, 'front', 0)
    room.place(8.4, 2.3, 'front', 0)
    for x in (3.55, 6.3, 9.4):
        round_(x, 1.7, 0, 0.05, 0.95, GOLD)
        round_(x, 1.7, 0.95, 0.06, 0.15, GOLD, 0.2)
        ball(x, 1.7, 1.2, 0.12, light('flame', 'ff9838', 7), 1.5)
        lamp(x, 1.5, 1.45, 34, 'ffb468', 0.4)
    room.place(4.0, 1.2, 'stand', -1)
    room.spots(w, 2.6, 28)
    if messy:
        for i in range(5):
            box(3.3 + i * 0.45, 0.9 + 0.2 * (i % 2), 0.02, 0.4, 0.3, 0.07,
                WHITE, 0.03)
    fill(w / 2, 0, w, 26, 'ffd8a0')


# 10 meters: below the sea, fish swim past the bed
def under_sea(w, messy=False):
    room.shell(w, color('deep blue', '0c2c4c', 0.6), color(
        'pearl floor', 'c8d8dc', 0.08))
    water = light('sea wall', '2088b0' if not parts.EVENING else '14406c',
                  0.75)
    box(0.3, DEEP - 0.1, 0.4, 9.4, 0.05, 2.1, water)
    for x in (0.2, 2.55, 4.95, 7.35, 9.7):
        box(x - 0.05, DEEP - 0.5, 0.3, 0.14, 0.5, 2.6, STEEL, 0.03)
    for i in range(30):
        x = random.uniform(0.4, 9.6)
        c = ['e8705c', 'f0b048', 'a060b0', 'f090a8'][i % 4]
        last = (x, DEEP - 0.16, 0.42)
        for n in range(random.randint(2, 5)):
            at = (last[0] + random.uniform(-.1, .1), last[1], last[2]
                  + random.uniform(0.08, 0.16))
            bar(last, at, 0.035, color('coral ' + c, c))
            last = at
        ball(last[0], last[1], last[2], 0.055, color('coral ' + c, c))
    dark = color('fish dark', '1c2830')
    for i in range(13):
        x, z = 0.8 + i * 0.7, 1.1 + ((i * 7) % 10) * 0.11
        room.fish(x, DEEP - 0.32, z, 0.9 + 0.25 * (i % 3), 1 if i % 3 else -1,
                  color('fish %d' % (i % 4), ['f8a030', 'f0e050', '60c8f0',
                                              'f06080'][i % 4]), dark)
    room.shark(7.6, DEEP - 0.2, 1.95, 0.8, -1, color('shark', '7c98a8'))
    for x, z in ((3.7, 1.9), (6.1, 1.5)):
        room.jelly(x, DEEP - 0.2, z, 0.8, light('jelly', 'f0a0e0', 1.6))
    # A bed in a shell
    shell_ = color('shell pink', 'f0c8c0', 0.25)
    for i in range(11):
        a = math.pi * (i + 0.5) / 11
        bar((2.1, 3.55, 0.35), (2.1 + 1.45 * math.cos(a), 3.6, 0.35 + 1.45
                               * math.sin(a)), 0.2, shell_)
        ball(2.1 + 1.45 * math.cos(a), 3.6, 0.35 + 1.45 * math.sin(a), 0.21,
             shell_)
    round_(2.1, 2.6, 0.05, 1.25, 0.28, shell_, 1.35, 40)
    round_(2.1, 2.6, 0.33, 1.25, 0.17, LINEN, 1.22, 40)
    round_(2.1, 2.45, 0.48, 1.2, 0.08, cloth('58b0b8', '68c0c8'), 1.15,
           40) if not messy else [box(
               1.2 + i * 0.4, 1.9, 0.48, 0.6, 0.9, 0.14, cloth(
                   '58b0b8', '68c0c8'), 0.06) for i in range(4)]
    for a in (1.65, 2.55):
        ball(a, 3.1, 0.62, 0.27, WHITE, 0.6)
    # A sofa like a wave, pearls as lamps
    for i in range(12):
        x = 5.2 + i * 0.22
        round_(x, 2.4 + 0.25 * math.sin(i * 0.55), 0, 0.33, 0.42, cloth(
            'e8f0f0'), sides=24)
    for i in range(12):
        x = 5.2 + i * 0.22
        round_(x, 2.72 + 0.25 * math.sin(i * 0.55), 0.35, 0.16, 0.42, cloth(
            'e8f0f0'), sides=24)
    room.place(5.8, 2.1, 'front', 0)
    room.place(7.2, 1.9, 'front', 0)
    round_(6.5, 1.2, 0.36, 0.4, 0.035, glass('sea glass', (0.6, 0.95, 0.95),
                                            0.6), sides=36)
    round_(6.5, 1.2, 0, 0.2, 0.36, shell_, 0.09)
    for x in (4.3, 6.5, 8.7):
        for n in range(4):
            ball(x + 0.17 * (n - 1.5), 1.9, 2.45 - 0.17 * ((n * 2) % 3),
                 0.1, light('pearl', 'e0f4ff', 4))
        lamp(x, 1.9, 2.1, 34, 'd0ecff', 0.6)
    lamp(2.1, 2.2, 2.3, 34, 'e0f0ff', 1)
    room.place(4.2, 1.3, 'stand', -1)
    room.place(8.9, 1.5, 'talk', -1)
    fill(w / 2, 0, w, 24, 'c8e8ff')


# 10 meters: a villa of glass with a pool
def villa(w, messy=False):
    room.shell(w, textured('villa wall', '3c3c40', '4c4c50', 0.8, 3),
               textured('villa floor', 'c8c4bc', 'd8d4cc', 0.15, 2))
    tall_window(4.3, 5.5, 4, BLACK, 0.05, 2.5)
    walnut = wood_of('villa wood', '6c4428', '845834')
    for i in range(26):
        box(0.15 + i * 0.155, DEEP - 0.07, 0, 0.11, 0.05, HIGH, walnut, 0.01)
    # A bed that hangs, with light below it
    box(0.7, 2.0, 0.24, 2.9, 2.0, 0.12, walnut, 0.02)
    box(0.85, 2.1, 0.19, 2.6, 1.8, 0.03, light('float', 'ffd8a0', 6))
    lamp(2.1, 2.2, 0.2, 10, 'ffd8a0', 2, 1)
    box(0.95, 2.05, 0.36, 2.4, 1.85, 0.22, LINEN, 0.07)
    if messy:
        for i in range(4):
            box(1.0 + i * 0.5, 1.95, 0.52, 0.75, 1.1, 0.15, cloth('4c5460'),
                0.07).rotation_euler = (0, 0, random.uniform(-.3, .3))
    else:
        box(0.93, 2.0, 0.5, 2.44, 1.2, 0.12, cloth('4c5460', '5c6470'), 0.05)
    for a in (1.05, 2.2):
        box(a, 3.45, 0.58, 1.05, 0.42, 0.3, WHITE, 0.09)
    # The pool goes to the edge of the city
    box(4.5, 0.55, 0, 3.3, 1.55, 0.34, textured('villa stone', '5c5c60',
                                              '6c6c70', 0.4, 4), 0.02)
    box(4.65, 0.7, 0.34, 3.0, 1.25, 0.012, light('villa pool', '30b8d8',
                                               0.9))
    for i in range(7):
        box(4.8 + i * 0.4, 0.8 + 0.12 * (i % 4), 0.355, 0.35, 0.03, 0.003,
            light('foam', 'd8f4ff', 0.9))
    # A fire in a line, a long chair
    box(8.05, 2.7, 0, 1.75, 0.5, 0.5, BLACK, 0.02)
    for i in range(16):
        round_(8.2 + i * 0.098, 2.95, 0.5, 0.045, random.uniform(
            0.12, 0.28), light('flame', 'ff9838', 7), 0.004, 8)
    lamp(8.9, 2.5, 0.8, 16, 'ff9848', 1.2, 0.3)
    leather = textured('black hide', '1c1c20', '2c2c30', 0.35, 12)
    box(5.2, 2.75, 0.3, 1.9, 0.7, 0.13, leather, 0.05)
    o = box(5.2, 3.0, 0.4, 0.75, 0.6, 0.13, leather, 0.05)
    o.rotation_euler = (0, math.radians(38), 0)
    for a in (5.4, 6.9):
        bar((a, 2.85, 0), (a + 0.15, 2.85, 0.3), 0.02, STEEL)
    room.place(6.4, 2.7, 'front', 0, 0, False, -0.05)
    round_(9.4, 1.6, 0, 0.3, 1.0, walnut, 0.25)
    round_(9.4, 1.6, 1.0, 0.32, 0.03, BLACK)
    for a in (-0.1, 0.1):
        round_(9.4 + a, 1.6, 1.03, 0.01, 0.12, GLASS, 0.04)
    for x in (5.5, 7.4, 9.0):
        for n in range(3):
            bar((x + 0.18 * n, 2.4, HIGH), (x + 0.18 * n, 2.4, 2.0 + 0.16
                                            * n), 0.005, BLACK)
            ball(x + 0.18 * n, 2.4, 1.94 + 0.16 * n, 0.075, light(
                'villa bulb', 'ffe0b0', 7))
        lamp(x + 0.18, 2.3, 1.95, 28, wide=0.5)
    room.spots(w, 2.4, 26)
    room.place(3.95, 1.4, 'stand', 1)
    room.place(8.6, 1.5, 'hold', -1)
    fill(w / 2, 0, w, 24)


# #pragma mark - shops, 8 meters


def pets(w):
    room.shell(w, color('pet wall', 'b8d8a8', 0.95), tiles(
        'pet floor', 'e4e0d4', 'b0aca0', 0.3, 0.5, 0.5))
    dark = color('fish dark', '1c2830')
    # A wall of water
    for i in range(6):
        x, z = 0.35 + (i % 3) * 1.12, 0.55 + (i // 3) * 0.85
        box(x, 3.6, z, 1.05, 0.5, 0.72, light('tank', '3c9cc0', 0.7), 0.01)
        box(x - 0.01, 3.55, z - 0.04, 1.07, 0.55, 0.05, BLACK)
        box(x - 0.01, 3.55, z + 0.7, 1.07, 0.55, 0.05, BLACK)
        for n in range(5):
            c = ['f8a030', 'f0e050', 'f06080', '60e0c0'][(n + i) % 4]
            room.fish(x + 0.18 + n * 0.17, 3.56, z + 0.2 + ((n * 3 + i) % 4)
                      * 0.12, 0.55, 1 if n % 2 else -1, color('p' + c, c),
                      dark)
        for n in range(4):
            bar((x + 0.2 + n * 0.2, 3.57, z + 0.02), (
                x + 0.22 + n * 0.2, 3.57, z + 0.25), 0.012, LEAF)
    box(0.35, 3.55, 0, 3.3, 0.55, 0.5, OAK, 0.01)
    # Birds in cages, a dog, rabbits
    for i, x in enumerate((4.35, 5.3)):
        round_(x, 3.0, 1.2, 0.3, 0.04, BRASS, sides=30)
        for n in range(12):
            a = n * math.pi / 6
            bar((x + 0.28 * math.cos(a), 3 + 0.28 * math.sin(a), 1.24),
                (x + 0.28 * math.cos(a), 3 + 0.28 * math.sin(a), 1.75), 0.007,
                BRASS)
            bar((x + 0.28 * math.cos(a), 3 + 0.28 * math.sin(a), 1.75),
                (x, 3, 2.0), 0.007, BRASS)
        bar((x, 3, 2.0), (x, 3, HIGH), 0.01, BRASS)
        m = color('bird %d' % i, ['e83c38', '38a0e0'][i], 0.7)
        o = ball(x, 3.0, 1.5, 0.09, m)
        o.scale = (0.9, 0.8, 1.5)
        ball(x + 0.03, 2.97, 1.67, 0.065, m)
        round_(x + 0.09, 2.96, 1.66, 0.02, 0.06, YELLOW, 0.002, turn=(
            0, math.radians(90), 0))
        bar((x - 0.15, 3, 1.38), (x + 0.15, 3, 1.38), 0.01, OAK)
    box(4.2, 1.7, 0, 1.6, 0.8, 0.5, OAK, 0.02)
    box(4.25, 1.75, 0.5, 1.5, 0.7, 0.06, color('straw', 'e0c878', 0.95))
    for i, c in enumerate(('f0ece4', 'a87850', '6c6c70')):
        x = 4.55 + i * 0.45
        m = color('bun ' + c, c, 0.95)
        ball(x, 2.0, 0.65, 0.12, m, 0.95)
        ball(x + 0.09, 1.93, 0.75, 0.075, m)
        for a in (0.06, 0.12):
            o = ball(x + a, 1.95, 0.88, 0.03, m)
            o.scale = (0.7, 0.5, 2.4)
    dog = color('dog', 'c89858', 0.95)
    o = ball(3.5, 1.3, 0.38, 0.2, dog)
    o.scale = (1.35, 0.75, 0.85)
    ball(3.8, 1.25, 0.62, 0.14, dog)
    ball(3.92, 1.2, 0.58, 0.07, WHITE)
    ball(3.98, 1.17, 0.61, 0.025, BLACK)
    for a in (-0.09, 0.09):
        o = ball(3.78 + a, 1.25, 0.62, 0.05, WALNUT)
        o.scale = (0.6, 0.8, 1.7)
    for a in (3.32, 3.42, 3.62, 3.72):
        bar((a, 1.3, 0.3), (a, 1.3, 0.02), 0.045, dog)
    bar((3.24, 1.3, 0.45), (3.1, 1.3, 0.65), 0.03, dog)
    room.shelves(6.0, 1.8, 4, lambda x, y, z, i: box(
        x - 0.1, y - 0.08, z, 0.2, 0.18, 0.3, color('feed %d' % (i % 4), [
            'e8a030', '3c80b0', 'c84c3c', '6ca048'][i % 4]), 0.03), 0.28,
        WHITE)
    words('PAWS', 2.0, 3.5, 2.2, 0.27, light('sign d0ffa0', 'd0ffa0', 6))
    room.spots(w, 2, 40)
    room.place(2.1, 2.0, 'back', 2)
    room.place(6.6, 1.8, 'hold', -1)
    fill(w / 2, 0, w, 26)


def comics(w):
    room.shell(w, color('comic wall', '3858b0', 0.9), color(
        'comic floor', '34343c', 0.4))
    bright = ['e83c30', 'f8d030', '38b0e0', '50b850', 'f08030', 'b050c0']
    for x, n in ((0.3, 9), (5.0, 9)):
        for r in range(4):
            box(x, DEEP - 0.35, 0.3 + r * 0.5, n * 0.3, 0.33, 0.04, WHITE)
            for i in range(n):
                k = (i * 5 + r * 3) % 6
                o = box(x + 0.03 + i * 0.3, DEEP - 0.3, 0.34 + r * 0.5, 0.25,
                        0.02, 0.38, color('c %d' % k, bright[k]))
                o.rotation_euler = (math.radians(-8), 0, 0)
                disc(x + 0.155 + i * 0.3, 0.5 + r * 0.5, 0.075, color(
                    'c %d' % ((k + 2) % 6), bright[(k + 2) % 6]),
                    DEEP - 0.33, 0.01)
                box(x + 0.05 + i * 0.3, DEEP - 0.34, 0.64 + r * 0.5, 0.21,
                    0.01, 0.05, WHITE)
    # A hero as tall as a person
    x, y = 4.0, 3.2
    red, blue = color('hero red', 'e02c28', 0.4), color('hero blue',
                                                        '2858d0', 0.4)
    round_(x, y, 0, 0.42, 0.25, STEEL, sides=36)
    for a in (-0.12, 0.12):
        bar((x + a * 1.4, y, 0.3), (x + a, y, 0.95), 0.09, blue)
        ball(x + a * 1.4, y - 0.04, 0.34, 0.12, red, 0.8)
    round_(x, y, 0.9, 0.17, 0.52, blue, 0.27)
    round_(x, y, 0.9, 0.185, 0.07, YELLOW)
    ball(x, y, 1.65, 0.14, color('hero skin', 'c89068'))
    ball(x, y + 0.03, 1.72, 0.14, BLACK)
    for s in (-1, 1):
        bar((x + 0.27 * s, y, 1.38), (x + 0.42 * s, y - 0.05, 1.1), 0.07,
            blue)
        bar((x + 0.42 * s, y - 0.05, 1.1), (x + 0.2 * s, y - 0.12, 0.95),
            0.06, blue)
    room.flat([(x - 0.27, 1.42), (x + 0.27, 1.42), (x + 0.62, 0.45),
               (x + 0.2, 0.52), (x - 0.2, 0.4), (x - 0.62, 0.5)], y + 0.18,
              0.03, red)
    disc(x, 1.22, 0.1, YELLOW, y - 0.27, 0.02)
    star = [(4.0 + (0.62 if i % 2 else 0.44) * 1.2 * math.cos(
        i * math.pi / 10), 2.06 + (0.34 if i % 2 else 0.24) * math.sin(
            i * math.pi / 10)) for i in range(20)]
    room.flat(star, DEEP - 0.1, 0.02, YELLOW)
    words('KAPOW', 4.0, DEEP - 0.15, 1.98, 0.25, red)
    # Boxes to look through
    for i, x in enumerate((1.0, 2.5, 5.6)):
        room.table(x, 1.6, 1.3, 0.8, OAK, 0.62)
        box(x + 0.05, 1.65, 0.66, 1.2, 0.7, 0.18, WHITE, 0.01)
        for n in range(20):
            box(x + 0.09 + n * 0.057, 1.72, 0.7, 0.02, 0.55, 0.3, color(
                'c %d' % (n % 6), bright[(n * 5) % 6]))
    room.place(1.6, 1.25, 'back', 2)
    room.place(3.6, 1.6, 'hold', -1)
    room.place(7.3, 1.7, 'stand', -1, 0, True)
    room.spots(w, 1.8, 48)
    fill(w / 2, 0, w, 28)


def cheese(w):
    wood = wood_of('cheese wood', '7c5430', '98693f')
    room.shell(w, tiles('cheese tile', 'f0ece0', '3c6c98', 0.2, 0.3, 0.3,
                        0.012, True), tiles('cheese floor', '9c5438',
                                            '6c3824', 0.4, 0.4, 0.4))
    rind = [color('rind %d' % i, c, 0.6) for i, c in enumerate((
        'f0b830', 'e88820', 'c83028', '3c3430', 'f4e8c8'))]

    def wheel(x, y, z, i):
        round_(x, y, z, 0.17, 0.12, rind[(i * 3) % 5], sides=30)
        if i % 2:
            round_(x, y, z + 0.12, 0.17, 0.12, rind[(i * 3 + 1) % 5],
                   sides=30)
        else:
            box(x - 0.06, y - 0.175, z + 0.03, 0.12, 0.01, 0.06, WHITE)
    room.shelves(0.4, 4.9, 4, wheel, 0.4, wood, 0.42, 0.35)
    room.counter(0.5, 4.6, wood, WHITE)
    box(0.8, 2.35, 1.07, 3.2, 0.5, 0.42, GLASS)
    for i in range(9):
        x = 1.0 + i * 0.34
        m = rind[i % 5]
        cut = color('cheese in', 'f8dc78', 0.6)
        if i % 2:
            room.flat([(x - 0.13, 1.08), (x + 0.13, 1.08), (x + 0.13, 1.3)],
                      2.5, 0.22, cut)
            for a, z in ((0.03, 1.14), (0.08, 1.2)):
                disc(x + a, z, 0.02, rind[0], 2.49, 0.01)
        else:
            round_(x, 2.6, 1.08, 0.13, 0.16, m, sides=26)
            box(x - 0.1, 2.46, 1.09, 0.2, 0.02, 0.14, cut)
    room.place(2.6, 3.0, 'stand', 0, 1.07, True)
    room.place(3.4, 1.5, 'back', 2)
    box(4.3, 2.4, 1.07, 0.45, 0.35, 0.08, STEEL, 0.02)
    box(4.35, 2.42, 1.15, 0.35, 0.3, 0.02, STEEL)
    # The largest one, and a barrel of olives
    box(5.7, 2.5, 0, 1.7, 1.0, 0.45, wood, 0.02)
    round_(6.5, 3.0, 0.45, 0.52, 0.42, rind[0], sides=44)
    words('1928', 6.5, 2.46, 0.58, 0.2, rind[2])
    round_(6.35, 2.9, 0.87, 0.25, 0.2, rind[2], sides=34)
    for a in (5.75, 7.5):
        round_(a, 1.7, 0, 0.21, 0.35, wood, 0.26)
        round_(a, 1.7, 0.35, 0.26, 0.35, wood, 0.21)
        round_(a, 1.7, 0.7, 0.19, 0.03, textured('olive', '5c6c28', '3c4c1c',
                                                0.3, 24, bump=1.0))
        for z in (0.12, 0.55):
            round_(a, 1.7, z, 0.255, 0.03, BLACK)
    room.sign('SAY CHEESE', 6.55, 1.75, 0.27, 'ffe080', 5)
    for x in (1.5, 3.5):
        pendant(x, 2.2, 2.1, 34, WHITE)
    lamp(6.5, 1.8, HIGH - 0.1, 36, wide=1)
    room.place(5.0, 1.3, 'hold', 1)
    fill(w / 2, 0, w, 26)


def antiques(w):
    room.shell(w, wallpaper('antique paper', '3c4c3c', '465846', 0.3),
               textured('g floor', '7c5434', '946844', 0.4, 3, (1, 10, 10)))
    wood = wood_of('walnut gloss', '5c3820', '74492c', 0.3)
    # Clocks that all tell another time
    for i in range(7):
        x, z = 0.55 + (i % 4) * 0.55, 1.4 + 0.52 * (i // 4)
        r = 0.2 - 0.03 * (i % 3)
        ring_of(x, z, r, [BRASS, wood][i % 2], 0.03, DEEP - 0.08)
        disc(x, z, r, color('dial', 'f4e8c8'), DEEP - 0.06, 0.01)
        for a, l in ((i * 1.3, 0.6), (i * 2.9, 0.8)):
            bar((x, DEEP - 0.09, z), (x + r * l * math.cos(a), DEEP - 0.09,
                                     z + r * l * math.sin(a)), 0.009, BLACK)
    box(0.4, 3.5, 0, 1.9, 0.55, 0.85, wood, 0.02)
    for i in range(3):
        for r in range(2):
            box(0.46 + i * 0.61, 3.48, 0.1 + r * 0.37, 0.57, 0.03, 0.33, wood,
                0.015)
            ball(0.75 + i * 0.61, 3.46, 0.27 + r * 0.37, 0.022, BRASS)
    globe(0.75, 3.7, 0.86, 0.17)
    round_(1.75, 3.75, 0.85, 0.09, 0.32, color('vase', '2c4c64', 0.3), 0.05)
    # The horn that plays
    box(2.75, 2.7, 0, 0.6, 0.55, 0.7, wood, 0.02)
    box(2.8, 2.75, 0.7, 0.5, 0.45, 0.16, wood, 0.02)
    round_(3.05, 2.95, 0.86, 0.19, 0.015, BLACK, sides=30)
    o = round_(3.05, 3.0, 0, 0.04, 0.62, BRASS, 0.34, 34)
    o.location = (3.15, 3.1, 1.0)
    o.rotation_euler = (math.radians(38), 0, 0)
    # A knight, a rocking horse, a chandelier
    x, y = 4.35, 3.3
    box(x - 0.35, y - 0.3, 0, 0.7, 0.6, 0.15, wood, 0.02)
    for a in (-0.13, 0.13):
        bar((x + a, y, 0.2), (x + a, y, 0.9), 0.085, STEEL)
        ball(x + a, y - 0.03, 0.55, 0.1, STEEL)
        o = ball(x + a, y - 0.1, 0.2, 0.1, STEEL)
        o.scale = (0.8, 1.5, 0.6)
    round_(x, y, 0.85, 0.25, 0.2, STEEL, 0.17)
    round_(x, y, 1.02, 0.17, 0.4, STEEL, 0.27)
    ball(x, y, 1.68, 0.17, STEEL, 1.15)
    box(x - 0.13, y - 0.18, 1.67, 0.26, 0.05, 0.03, BLACK)
    round_(x, y, 1.84, 0.02, 0.3, RED, 0.09)
    for s in (-1, 1):
        ball(x + 0.3 * s, y, 1.4, 0.13, STEEL)
        bar((x + 0.32 * s, y, 1.35), (x + 0.36 * s, y - 0.12, 0.95), 0.06,
            STEEL)
    bar((x + 0.38, y - 0.15, 0.15), (x + 0.38, y - 0.15, 2.0), 0.02, wood)
    round_(x + 0.38, y - 0.15, 2.0, 0.05, 0.25, STEEL, 0.003, 4)
    m = color('horse', 'd8c0a0', 0.6)
    x = 5.75
    o = ball(x, 1.9, 0.62, 0.2, m)
    o.scale = (1.7, 0.8, 0.9)
    bar((x + 0.28, 1.9, 0.68), (x + 0.5, 1.9, 1.02), 0.1, m)
    o = ball(x + 0.58, 1.9, 1.03, 0.1, m)
    o.scale = (1.6, 0.8, 0.8)
    for a in (1.84, 1.96):
        round_(x + 0.52, a, 1.1, 0.03, 0.11, m, 0.004)
    ball(x + 0.62, 1.82, 1.07, 0.02, BLACK)
    for i in range(6):
        ball(x + 0.2 + i * 0.05, 1.93, 0.78 + i * 0.07, 0.06, WALNUT)
    for i in range(4):
        ball(x - 0.34 - i * 0.04, 1.9, 0.72 - i * 0.09, 0.05, WALNUT)
    bar((x + 0.5, 1.8, 0.98), (x + 0.12, 1.76, 0.84), 0.012, RED)
    for a in (-0.28, 0.28):
        bar((x + a * 0.8, 1.9, 0.5), (x + a * 1.3, 1.9, 0.13), 0.045, m)
    for i in range(10):
        t, u = (i - 5) / 5, (i - 4) / 5
        bar((x + 0.62 * t, 1.9, 0.05 + 0.13 * t * t), (
            x + 0.62 * u, 1.9, 0.05 + 0.13 * u * u), 0.03, RED)
    box(x - 0.13, 1.72, 0.74, 0.28, 0.36, 0.07, RED, 0.03)
    chesterfield(5.6, 3.1, 2.1, textured('a green', '2c4c3c', '3c5c4c', 0.5,
                                         10))
    for i in range(4):
        picture(5.5 + i * 0.6, 1.35 + 0.1 * (i % 2), 0.48, 0.6, *[
            ('3c2c1c', '8c6c3c'), ('24384c', '6c8898'), ('5c3c2c', 'c89868'),
            ('2c3c2c', '88986c')][i])
    words('OLD & GOOD', 6.6, DEEP - 0.12, 2.18, 0.22, light(
        'sign ffe0a8', 'ffe0a8', 5))
    room.rug(2.6, 0.8, 4.6, 1.4, '7c3438', 'b88c50')
    stained(2.0, 2.0, 1.95)
    room.chandelier(5.2, 1.9, 2.1, 0.36)
    room.spots(w, 2.2, 32)
    room.place(1.6, 1.7, 'back', 2)
    room.place(3.7, 1.4, 'hold', -1)
    fill(w / 2, 0, w, 24)


def magic(w):
    plum = textured('magic wall', '2c1c44', '3c2858', 0.9, 3)
    room.shell(w, plum, textured('magic floor', '3c2c28', '54403a', 0.6, 3,
                                 (1, 8, 8), 0.3))
    wood = wood_of('witch wood', '3c2418', '503222')
    glow = ['60f0a0', 'f070d0', '60b8ff', 'ffc040', 'b080ff']

    def bottle(x, y, z, i):
        c = glow[(i * 3) % 5]
        ball(x, y, z + 0.09, 0.09, light('brew ' + c, c, 1.6))
        round_(x, y, z + 0.15, 0.03, 0.12, GLASS)
        round_(x, y, z + 0.26, 0.035, 0.04, OAK)
    room.shelves(0.35, 2.6, 4, bottle, 0.3, wood, 0.42, 0.35)
    room.books(5.9, 1.9, 6, 0.1, wood)
    # The kettle over a green fire
    x, y = 4.3, 2.6
    ball(x, y, 0.62, 0.42, color('kettle iron', '1c1c20', 0.4), 0.9)
    round_(x, y, 0.86, 0.38, 0.07, color('kettle iron', '1c1c20', 0.4),
           sides=36)
    round_(x, y, 0.92, 0.33, 0.02, light('brew 60f0a0', '60f0a0', 1.6),
           sides=36)
    for i in range(9):
        ball(x + random.uniform(-.25, .25), y - 0.1, 0.95 + 0.11 * i,
             0.07 - 0.005 * i, light('bubble', 'a0ffc8', 1.2))
    for i in range(8):
        a = i * math.pi / 4
        round_(x + 0.25 * math.cos(a), y + 0.2 * math.sin(a), 0, 0.06,
               0.28, light('green fire', '50ff70', 5), 0.004, 8)
    lamp(x, y - 0.4, 1.1, 26, '80ffb0', 0.6, 0.6)
    # A crystal ball, hats, brooms, stars
    round_(1.7, 1.7, 0, 0.5, 0.72, cloth('5c2c7c', '6c3c8c'), 0.42, 36)
    ball(1.7, 1.65, 0.94, 0.2, glass('crystal', (0.8, 0.85, 1.0), 0.35))
    ball(1.7, 1.65, 0.94, 0.1, light('crystal in', 'b080ff', 4))
    round_(1.7, 1.65, 0.72, 0.16, 0.05, BRASS, 0.1)
    lamp(1.7, 1.4, 1.3, 9, 'b090ff', 0.2)
    for i in range(3):
        a = 3.35 + i * 0.75
        round_(a, DEEP - 0.35, 1.45, 0.27, 0.025, color(
            'hat', '1c1c28', 0.8), sides=30)
        round_(a, DEEP - 0.35, 1.47, 0.16, 0.48, color('hat', '1c1c28', 0.8),
               0.01, 24)
        round_(a, DEEP - 0.35, 1.48, 0.165, 0.06, color(
            'band ' + glow[i], glow[i]), 0.145)
        box(a - 0.2, DEEP - 0.5, 1.4, 0.4, 0.45, 0.04, wood)
    for i in range(3):
        a = 5.35 + i * 0.16
        bar((a, 3.7, 0.4), (a + 0.12, DEEP - 0.1, 1.9), 0.018, wood)
        round_(a, 3.7, 0.05, 0.12, 0.38, color('broom', 'b08c4c', 0.95), 0.03)
    owl = color('owl', 'a08060', 0.95)
    o = ball(6.3, 3.3, 1.02, 0.14, owl)
    o.scale = (0.9, 0.8, 1.3)
    ball(6.3, 3.25, 1.23, 0.11, owl)
    for a in (-0.045, 0.045):
        ball(6.3 + a, 3.14, 1.25, 0.035, light('owl eye', 'ffd040', 3))
    round_(6.3, 3.3, 0, 0.03, 0.88, BRASS)
    round_(6.3, 3.3, 0, 0.18, 0.03, BRASS)
    for i in range(18):
        x = 0.4 + i * 0.43
        z = 2.28 + 0.12 * math.sin(i * 1.9)
        pts = []
        for n in range(10):
            a, r = math.pi / 2 + n * math.pi / 5, 0.07 if n % 2 == 0 else 0.03
            pts.append((x + r * math.cos(a), z + r * math.sin(a)))
        room.flat(pts, 2.9, 0.02, light('star gold', 'ffe080', 4))
    words('HOCUS & POCUS', 4.3, DEEP - 0.12, 1.12, 0.21, light(
        'sign d8a0ff', 'd8a0ff', 6))
    room.spots(w, 2, 22)
    room.place(1.7, 2.5, 'front', 0, 0.75, True)
    room.place(3.1, 1.4, 'hold', -1)
    room.place(5.9, 1.5, 'talk', -1)
    fill(w / 2, 0, w, 18, 'd8c0ff')


def sports(w):
    room.shell(w, color('sport wall', 'e4e8ea', 0.9), color(
        'court', 'd07838', 0.25))
    for x in (2.2, 5.8):
        box(x, 0, 0.012, 0.06, DEEP, 0.004, WHITE)
    n = 40
    for i in range(n):
        a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
        bar((4 + 1.3 * math.cos(a), 1.9 + 1.1 * math.sin(a), 0.012),
            (4 + 1.3 * math.cos(b), 1.9 + 1.1 * math.sin(b), 0.012), 0.025,
            WHITE)
    # A wall to climb
    grip = ['e83c30', 'f8c030', '38a0e0', '50b850']
    box(5.7, DEEP - 0.3, 0, 2.2, 0.28, HIGH, textured(
        'climb', '8c9098', 'a0a4ac', 0.95, 3, bump=0.6), 0.02)
    for i in range(34):
        ball(5.9 + random.random() * 1.8, DEEP - 0.33, 0.2 + random.random()
             * 2.15, random.uniform(0.05, 0.1), color('grip %d' % (i % 4),
                                                    grip[i % 4]), 0.7)
    bar((6.8, DEEP - 0.42, 0.9), (6.8, DEEP - 0.42, HIGH), 0.014, YELLOW)
    # A board with a ring, boards and balls
    box(3.35, DEEP - 0.12, 1.45, 1.3, 0.06, 0.92, WHITE, 0.01)
    box(3.75, DEEP - 0.14, 1.55, 0.5, 0.02, 0.4, color('grip 0', grip[0]))
    box(3.79, DEEP - 0.15, 1.59, 0.42, 0.02, 0.32, WHITE)
    ring(4.0, DEEP - 0.42, 1.52, 0.24, color('grip 0', grip[0]))
    for i in range(10):
        a = i * math.pi / 5
        bar((4 + 0.24 * math.cos(a), DEEP - 0.42 + 0.2 * math.sin(a), 1.52),
            (4 + 0.13 * math.cos(a + 0.4), DEEP - 0.42 + 0.12 * math.sin(
                a + 0.4), 1.18), 0.008, WHITE)
    sort = [('e07028', None), ('f0f0f0', None), ('c8e040', None),
            ('38a0e0', None)]
    for r in range(3):
        box(0.35, 3.4, 0.25 + r * 0.42, 1.7, 0.6, 0.03, STEEL)
        for i in range(6):
            c = sort[(i + r) % 4][0]
            ball(0.52 + i * 0.27, 3.6, 0.4 + r * 0.42, 0.125, color(
                'ball ' + c, c, 0.6))
    for i in range(5):
        o = ball(0.5 + i * 0.32, DEEP - 0.12, 1.95, 0.5, color(
            'deck %d' % (i % 4), grip[i % 4]))
        o.scale = (0.24, 0.1, 0.9)
        disc(0.5 + i * 0.32, 1.95, 0.08, WHITE, DEEP - 0.18, 0.01)
    for i in range(3):
        a = 2.45 + i * 0.3
        bar((a, 3.8, 0.05), (a + 0.05, DEEP - 0.08, 1.9), 0.03, color(
            'grip %d' % i, grip[i]))
    # Shoes on a step, someone made of plastic who runs
    for i in range(2):
        box(2.6 + i * 0.5, 1.8 + i * 0.35, 0, 1.4 - i * 0.5, 0.35, 0.3 + 0.25
            * i, WHITE, 0.01)
    for i in range(4):
        o = ball(2.8 + (i % 3) * 0.38, 1.9, 0.36, 0.09, color(
            'grip %d' % i, grip[i]))
        o.scale = (1.7, 0.8, 0.8)
    words('GO!', 5.05, DEEP - 0.12, 1.65, 0.5, color('grip 0', grip[0]))
    for i in range(3):
        box(1 + i * 2.5, 2.0, HIGH - 0.04, 1.4, 0.1, 0.03, COOL)
        lamp(1.7 + i * 2.5, 1.9, HIGH - 0.1, 46, 'f4f8ff', 1.4, 0.2)
    room.place(1.4, 2.2, 'back', 2)
    room.place(4.9, 1.5, 'stand', 1)
    room.place(6.8, 2.3, 'back', 2)
    fill(w / 2, 0, w, 28)


# #pragma mark - more to eat and to drink


# 14 meters: tacos out of an old bus
def taco_bus(w):
    room.shell(w, textured('taco wall', '28a0a0', '34b0ac', 0.9, 2), tiles(
        'taco floor', 'e8c890', 'c08848', 0.5, 0.35, 0.35))
    for i in range(40):
        room.flat([(i * 0.35, 0), (i * 0.35 + 0.35, 0), (i * 0.35 + 0.175,
                                                        0.42)], DEEP - 0.05,
                  0.02, color('zig %d' % (i % 3), ['e84c3c', 'f8c030',
                                                  'e878a0'][i % 3]))
    # The bus
    x0, red, cream = 0.7, color('bus', 'e8603c', 0.2), color('bus top',
                                                          'f8f0dc', 0.3)
    box(x0, 2.2, 0.32, 5.2, 1.5, 0.75, red, 0.16)
    box(x0 + 0.1, 2.25, 1.0, 5.0, 1.4, 1.05, cream, 0.2)
    box(x0 - 0.02, 2.17, 1.0, 5.24, 0.06, 0.06, STEEL, 0.02)
    box(x0 + 1.3, 2.2, 1.12, 2.6, 0.1, 0.75, color('bus in', '3c2c28'))
    lamp(x0 + 2.6, 2.6, 1.95, 22, wide=2, deep=0.2)
    box(x0 + 1.2, 1.85, 1.05, 2.8, 0.4, 0.05, OAK, 0.01)
    room.flat([(x0 + 1.1, 1.92), (x0 + 4.1, 1.92), (x0 + 4.1, 2.02),
               (x0 + 1.1, 2.02)], 1.75, 0.5, color('bus sun', 'f8c030'))
    for i in range(10):
        disc(x0 + 1.25 + i * 0.3, 1.92, 0.15, color('sun %d' % (i % 2), [
            'f8c030', 'f8f0dc'][i % 2]), 1.74, 0.02)
    box(x0 + 0.25, 2.22, 1.15, 0.8, 0.05, 0.65, light('bus glass', 'a8d8e8',
                                                    0.7), 0.05)
    box(x0 + 4.2, 2.22, 1.15, 0.75, 0.05, 0.65, light('bus glass', 'a8d8e8',
                                                    0.7), 0.05)
    for a in (x0 + 0.95, x0 + 4.25):
        disc(a, 0.36, 0.36, BLACK, 2.18, 0.2)
        disc(a, 0.36, 0.18, STEEL, 2.06, 0.03)
    for z in (0.62,):
        ball(x0 + 0.02, 2.4, z, 0.12, light('bus lamp', 'fff0c0', 3))
    room.place(x0 + 2.0, 2.9, 'stand', 0, 1.1, True)
    room.place(x0 + 3.4, 2.9, 'stand', 0, 1.1, True)
    room.place(x0 + 2.7, 1.2, 'back', 2)
    words('TACO BUS', x0 + 2.6, 2.17, 0.58, 0.36, cream)
    # Cactuses and tables with a sunshade
    green = textured('cactus', '3c8048', '58a05c', 0.7, 8, (6, 6, 1))
    for x, h in ((6.6, 1.7), (13.4, 1.9)):
        round_(x, 3.3, 0, 0.3, 0.4, color('pot c', 'c8602c'), 0.36)
        round_(x, 3.3, 0.35, 0.17, h - 0.35, green)
        ball(x, 3.3, h, 0.17, green)
        for s, z in ((-1, h * 0.55), (1, h * 0.68)):
            bar((x, 3.3, z), (x + 0.38 * s, 3.3, z), 0.1, green)
            bar((x + 0.38 * s, 3.3, z), (x + 0.38 * s, 3.3, z + 0.38), 0.1,
                green)
            ball(x + 0.38 * s, 3.3, z + 0.38, 0.1, green)
        ball(x, 3.2, h + 0.16, 0.07, color('cactus bloom', 'f060a0'))
    for i, x in enumerate((8.0, 10.1, 12.2)):
        round_(x, 1.9, 0.72, 0.45, 0.04, color('taco table', [
            'f8c030', 'e878a0', 'f8c030'][i], 0.4), sides=34)
        round_(x, 1.9, 0, 0.025, 1.95, WHITE)
        round_(x, 1.9, 1.75, 0.78, 0.3, cloth(['e84c3c', 'f8c030', '28a0a0'][
            i]), 0.02, 10)
        for a, s in ((-0.72, 1), (0.72, -1)):
            chair(x + a, 1.95, 0, color('taco chair', 'e84c3c'), 90 * s)
            room.place(x + a, 1.9, 'sit', s)
        for a in (-0.18, 0.2):
            o = round_(x + a, 1.75, 0.76, 0.1, 0.05, color('taco', 'e8b050',
                                                         0.7), sides=24, turn=(
                                                             math.radians(90),
                                                             0, 0))
            o.location = (x + a, 1.8, 0.83)
            ball(x + a, 1.76, 0.9, 0.05, LEAF)
    # Paper flags on lines
    for r in range(2):
        for i in range(26):
            x = 6.2 + i * 0.3 if r else 6.35 + i * 0.3
            c = ['e84c3c', 'f8c030', 'e878a0', '58b060', 'f8f0dc'][(i + r) % 5]
            box(x, 2.6 + r * 0.6, 2.18 - 0.09 * abs(math.sin(i * 0.4)), 0.24,
                0.006, 0.24, color('flag ' + c, c))
    # A guitar and a hat
    o = ball(8.9, DEEP - 0.12, 1.2, 0.2, color('guitar', 'c87830', 0.3))
    ball(8.9, DEEP - 0.12, 1.45, 0.15, color('guitar', 'c87830', 0.3))
    box(8.87, DEEP - 0.22, 1.5, 0.06, 0.04, 0.5, WALNUT)
    round_(11.1, DEEP - 0.12, 1.4, 0.48, 0.03, color('hat s', 'e8c060'),
           sides=36, turn=(math.radians(78), 0, 0))
    ball(11.1, DEEP - 0.22, 1.42, 0.2, color('hat s', 'e8c060'), 1.1)
    room.spots(w, 2, 42)
    fill(w / 2, 0, w, 30)


# 14 meters: an oven of stone
def slice_(w):
    brick = tiles('pizza brick', 'b06040', 'd8c0a4', 0.9, 0.24, 0.08, 0.012,
                  True, 'c07450')
    room.shell(w, color('pizza wall', 'f0e8d4', 0.95), checked(
        'pizza floor', 'f0ece0', 'b8302c', 0.4))
    # The oven
    round_(2.0, 3.6, 0, 1.15, 1.0, brick, sides=40)
    ball(2.0, 3.6, 1.0, 1.15, brick, 1.0)
    disc(2.0, 1.15, 0.44, BLACK, 2.46, 0.1)
    box(1.56, 2.36, 0.95, 0.88, 0.12, 0.22, BLACK)
    for i in range(9):
        round_(1.72 + i * 0.07, 2.36, 0.98, 0.04, random.uniform(0.14, 0.36),
               light('pizza fire', 'ff7820', 7), 0.004, 8)
    lamp(2.0, 2.0, 1.2, 14, 'ff8c40', 0.4, 0.4)
    ring_of(2.0, 1.15, 0.47, color('stone arch', 'd8ccb4', 0.8), 0.07, 2.42)
    box(1.4, 2.0, 0.86, 1.2, 0.45, 0.08, color('stone arch', 'd8ccb4', 0.8),
        0.02)
    round_(2.0, 3.6, 2.0, 0.2, 1.1, brick)

    def pizza(x, y, z, r, turn=None):
        round_(x, y, z, r, 0.025, textured('crust', 'b8641c', 'd88830', 0.7,
                                           22), sides=34)
        round_(x, y, z + 0.02, r * 0.87, 0.012, color('sauce', 'f0b040',
                                                    0.5), sides=34)
        for i in range(8):
            a = i * 2.4
            round_(x + r * 0.55 * math.cos(a) * (0.4 + 0.6 * (i % 2)), y + r
                   * 0.55 * math.sin(a) * (0.4 + 0.6 * (i % 2)), z + 0.03,
                   r * 0.15, 0.008, [RED, LEAF][i % 3 == 0], sides=14)
    # The counter
    room.counter(3.6, 3.6, brick, WHITE)
    for i in range(3):
        pizza(4.1 + i * 0.95, 2.55, 1.08, 0.33)
    room.place(4.5, 3.2, 'stand', 0, 1.07, True)
    room.place(6.4, 3.2, 'stand', 0, 1.07, True)
    room.place(3.1, 2.6, 'work', -1, 0, True)
    bar((2.7, 2.2, 1.05), (3.55, 2.5, 1.45), 0.02, OAK)
    boards(3.8, 1.62, 3, 1.05, 0.68, '3c6c48', lambda x, z, y: (
        disc(x, z, 0.2, textured('crust', 'b8641c', 'd88830', 0.7, 22), y,
             0.02), disc(x, z, 0.17, color('sauce', 'f0b040', 0.5), y - 0.02,
                         0.02), [disc(x + 0.09 * math.cos(a), z + 0.09
                                      * math.sin(a), 0.035, RED, y - 0.04,
                                      0.02) for a in (0.3, 2.2, 4.4)]))
    # A slice as a sign
    crust = textured('crust', 'b8641c', 'd88830', 0.7, 22)
    room.flat([(8.0, 2.25), (9.0, 2.25), (8.5, 1.25)], DEEP - 0.12, 0.05,
              color('sauce', 'f0b040', 0.5))
    bar((7.98, DEEP - 0.14, 2.26), (9.02, DEEP - 0.14, 2.26), 0.07, crust)
    for x, z in ((8.35, 2.0), (8.68, 1.95), (8.5, 1.65)):
        disc(x, z, 0.09, RED, DEEP - 0.15, 0.02)
    words('SLICE & CO', 11.0, DEEP - 0.12, 1.75, 0.5, light(
        'sign ff6040', 'ff6040', 6))
    words('by the slice, by the meter', 11.0, DEEP - 0.12, 1.5, 0.2, color(
        'slice green', '3c6c48'))
    # Tables with a cloth of checks
    for i, x in enumerate((8.6, 10.7, 12.8)):
        room.table(x - 0.5, 1.8, 1.0, 0.8, OAK, 0.72)
        box(x - 0.54, 1.76, 0.6, 1.08, 0.88, 0.14, checked(
            'cloth', 'f4f0e8', 'c83830', 0.12), 0.01)
        pizza(x, 2.1, 0.745, 0.24)
        round_(x + 0.38, 2.3, 0.74, 0.05, 0.12, color('chianti', '3c5c2c',
                                                    0.1))
        round_(x + 0.38, 2.3, 0.86, 0.015, 0.12, color('chianti', '3c5c2c',
                                                     0.1))
        for a, s in ((-0.85, 1), (0.85, -1)):
            chair(x + a, 2.15, 0, WALNUT, 90 * s)
            room.place(x + a, 2.1, 'sit', s)
        lamp(x, 1.9, HIGH - 0.1, 26, wide=0.8)
    for i in range(20):
        ball(3.8 + i * 0.52, 3.3, 2.42 - 0.06 * (i % 3), 0.05, color(
            'garlic', 'f0e8d8'))
    room.place(7.5, 1.4, 'hold', -1)
    room.spots(w, 2.2, 36)
    fill(w / 2, 0, w, 28)


# 15 meters: a hall of knights
def castle(w):
    stone = tiles('castle stone', '7c7870', '4c4a46', 0.95, 0.7, 0.36, 0.02,
                  True, '8c8880')
    room.shell(w, stone, tiles('castle floor', '5c5850', '3c3a36', 0.7, 0.8,
                               0.5, 0.02))
    wood = wood_of('castle wood', '4c2c18', '644026', 0.6)
    # Colors hang on the wall
    for i, x in enumerate((1.0, 4.4, 10.6, 13.8)):
        a, b = [('b02c28', 'e8c050'), ('24508c', 'f0ece0')][i % 2]
        room.flat([(x - 0.42, 2.4), (x + 0.42, 2.4), (x + 0.42, 1.2),
                   (x, 0.95), (x - 0.42, 1.2)], DEEP - 0.1, 0.02, cloth(a))
        room.flat([(x, 2.1), (x + 0.24, 1.8), (x, 1.4), (x - 0.24, 1.8)],
                  DEEP - 0.12, 0.02, cloth(b))
        bar((x - 0.5, DEEP - 0.12, 2.4), (x + 0.5, DEEP - 0.12, 2.4), 0.025,
            wood)
    # Shields with swords
    for x in (2.7, 12.2):
        for s in (-1, 1):
            bar((x - 0.5 * s, DEEP - 0.12, 1.15), (x + 0.45 * s, DEEP - 0.12,
                                                  2.15), 0.022, STEEL)
            bar((x - 0.42 * s - 0.09, DEEP - 0.13, 1.35 - 0.09 * s),
                (x - 0.42 * s + 0.09, DEEP - 0.13, 1.21 + 0.05 * s), 0.02,
                BRASS)
        room.flat([(x - 0.3, 1.98), (x + 0.3, 1.98), (x + 0.28, 1.6),
                   (x, 1.25), (x - 0.28, 1.6)], DEEP - 0.18, 0.05, RED)
        disc(x, 1.68, 0.1, BRASS, DEEP - 0.21)
    # The hearth, high enough to stand in
    box(6.0, 3.3, 0, 0.45, 0.85, 1.6, stone, 0.02)
    box(8.55, 3.3, 0, 0.45, 0.85, 1.6, stone, 0.02)
    box(5.85, 3.2, 1.6, 3.3, 0.95, 0.28, stone, 0.02)
    box(6.4, 3.35, 1.88, 2.2, 0.8, 1.3, stone, 0.02)
    box(6.45, DEEP - 0.06, 0, 2.1, 0.03, 1.6, BLACK)
    for i in range(26):
        round_(6.75 + random.random() * 1.5, 3.7, 0.14, 0.07, random.uniform(
            0.3, 0.8), light('hearth', 'ff7820', 6), 0.004, 8)
    for i in range(5):
        o = round_(0, 0, 0, 0.08, 1.5, wood, turn=(0, math.radians(90), 0))
        o.location = (6.75, 3.55 + 0.08 * i, 0.09 + 0.05 * (i % 2))
    bar((6.4, 3.45, 0.95), (8.6, 3.45, 0.95), 0.02, BLACK)
    o = ball(7.5, 3.45, 0.95, 0.25, textured('crust', 'b8641c', 'd88830', 0.7,
                                            22))
    o.scale = (1.7, 0.9, 0.9)
    lamp(7.5, 2.8, 1.1, 60, 'ff8c40', 1.6, 1)
    # Two long tables with benches
    for x in (0.7, 9.3):
        box(x, 1.75, 0.68, 4.9, 0.85, 0.09, wood, 0.02)
        for a in (0.5, 4.2):
            box(x + a, 1.85, 0, 0.16, 0.65, 0.68, wood, 0.02)
        box(x, 2.95, 0.4, 4.9, 0.3, 0.07, wood, 0.02)
        for i in range(5):
            a = x + 0.55 + i * 0.95
            round_(a, 1.95, 0.77, 0.16, 0.02, wood)
            o = ball(a, 1.95, 0.83, 0.07, textured(
                'crust', 'b8641c', 'd88830', 0.7, 22))
            round_(a + 0.3, 2.0, 0.77, 0.055, 0.14, BRASS, 0.065)
            if i % 2 == 0:
                room.place(a, 2.85, 'front', 0, 0.78)
        round_(x + 2.45, 2.2, 0.77, 0.03, 0.35, BLACK)
        for s in (-0.18, 0, 0.18):
            round_(x + 2.45 + s, 2.2, 1.08, 0.022, 0.12, color('candle',
                                                             'f4ecd8'))
            ball(x + 2.45 + s, 2.2, 1.23, 0.025, WARM)
        lamp(x + 2.45, 1.9, 1.35, 16, 'ffb860', 0.4)
    for a in (0.5, 5.7, 9.2, 14.45):
        bar((a, DEEP - 0.1, 1.45), (a, DEEP - 0.3, 1.65), 0.03, BLACK)
        ball(a, DEEP - 0.33, 1.78, 0.1, light('torch', 'ff9838', 10), 1.6)
        lamp(a, DEEP - 0.6, 1.9, 24, 'ffa858', 0.4)
    for x in (3.1, 11.8):
        for i in range(20):
            p, q = i * math.pi / 10, (i + 1) * math.pi / 10
            bar((x + 0.7 * math.cos(p), 2 + 0.6 * math.sin(p), 2.25),
                (x + 0.7 * math.cos(q), 2 + 0.6 * math.sin(q), 2.25), 0.035,
                BLACK)
            if i % 3 == 0:
                ball(x + 0.7 * math.cos(p), 2 + 0.6 * math.sin(p), 2.4, 0.035,
                     WARM)
        bar((x, 2, 2.25), (x, 2, HIGH), 0.015, BLACK)
        lamp(x, 1.9, 2.2, 44, 'ffc880', 1)
    room.place(6.3, 1.4, 'hold', 1, 0, True)
    room.place(8.5, 1.4, 'stand', -1)
    fill(w / 2, 0, w, 26, 'ffd0a0')


# 15 meters: tables on a square in Italy
def piazza(w):
    room.shell(w, textured('italy sky', '88b8dc', '98c4e4', 0.95, 0.6),
               tiles('piazza', 'c8b090', '9c8460', 0.8, 0.4, 0.3, 0.02))
    walls = [('e0a060', 'ecb074'), ('d87c58', 'e48c68'), ('ecd090', 'f4dca4'),
             ('c86850', 'd4785c')]
    x = 0.08
    for i, a in enumerate((3.4, 2.9, 4.0, 4.5)):
        one, two = walls[i]
        m = textured('casa ' + one, one, two, 0.95, 2.5, bump=0.3)
        box(x, DEEP - 0.3, 0, a, 0.28, HIGH, m, 0.01)
        shut = color('shut %d' % (i % 2), ['3c7050', '48708c'][i % 2])
        for n in range(int(a / 1.25)):
            b = x + 0.35 + n * 1.25
            box(b, DEEP - 0.33, 1.42, 0.55, 0.04, 0.8, light(
                'casa glass', 'ffd890' if parts.EVENING else '6c8894',
                1.6 if parts.EVENING else 0.4))
            for c in (b - 0.3, b + 0.57):
                box(c, DEEP - 0.36, 1.4, 0.28, 0.04, 0.84, shut, 0.01)
                for r in range(6):
                    box(c + 0.03, DEEP - 0.375, 1.46 + r * 0.13, 0.22, 0.02,
                        0.06, shut)
            box(b - 0.1, DEEP - 0.5, 1.26, 0.75, 0.2, 0.13, color(
                'box', 'a85830'), 0.01)
            for q in range(9):
                ball(b - 0.05 + q * 0.08, DEEP - 0.48, 1.42 + 0.03 * (q % 2),
                     0.06, [RED, LEAF, color('geranium', 'f06080')][q % 3])
        if i in (0, 2):
            round_(x + a / 2, DEEP - 0.32, 0.8, 0.45, 0.03, WALNUT, sides=30,
                   turn=UP_)
            box(x + a / 2 - 0.45, DEEP - 0.36, 0, 0.9, 0.04, 0.8, WALNUT)
        x += a
    # A fountain
    st = color('fountain', 'd8d0c0', 0.7)
    round_(7.5, 2.6, 0, 1.0, 0.36, st, sides=8)
    round_(7.5, 2.6, 0.36, 0.88, 0.02, light('fountain water', '60c0d8', 0.7),
           sides=8)
    round_(7.5, 2.6, 0.3, 0.12, 0.75, st)
    round_(7.5, 2.6, 1.0, 0.15, 0.12, st, 0.48, 30)
    round_(7.5, 2.6, 1.12, 0.07, 0.3, st)
    ball(7.5, 2.6, 1.5, 0.12, st)
    for i in range(12):
        a = i * math.pi / 6
        last = (7.5, 2.6, 1.6)
        for t in range(1, 6):
            p = t / 5
            at = (7.5 + 0.7 * p * math.cos(a), 2.6 + 0.6 * p * math.sin(a),
                  1.6 + 0.35 * p - 1.55 * p * p)
            bar(last, at, 0.012, light('drops', 'd0f0ff', 1.2))
            last = at
    # Tables below white shades
    for i, x in enumerate((1.6, 4.4, 10.6, 13.4)):
        round_(x, 1.8, 0.72, 0.45, 0.03, checked('cloth', 'f4f0e8', 'c83830',
                                                0.12), sides=34)
        round_(x, 1.8, 0.5, 0.47, 0.23, checked('cloth', 'f4f0e8', 'c83830',
                                               0.12), 0.45, 34)
        round_(x, 1.8, 0, 0.03, 0.6, BLACK)
        round_(x, 1.8, 0.75, 0.1, 0.02, WHITE, 0.13)
        ball(x, 1.8, 0.79, 0.07, textured('pasta', 'f0c860', 'd8a840', 0.7,
                                         40), 0.6)
        ball(x, 1.77, 0.83, 0.035, RED)
        for a, s in ((-0.72, 1), (0.72, -1)):
            chair(x + a, 1.85, 0, WALNUT, 90 * s)
            room.place(x + a, 1.8, 'sit', s)
    for i in range(30):
        ball(0.3 + i * 0.5, 2.3, 2.32 - 0.16 * abs(math.sin(i * 0.45)), 0.05,
             WARM)
        bar((0.3 + i * 0.5, 2.3, 2.36 - 0.16 * abs(math.sin(i * 0.45))),
            (0.8 + i * 0.5, 2.3, 2.36 - 0.16 * abs(math.sin(
                (i + 1) * 0.45))), 0.006, BLACK)
    # A red scooter
    red = color('scooter', 'e03028', 0.2)
    for a in (8.95, 9.75):
        disc(a, 0.16, 0.16, BLACK, 1.5, 0.08)
        disc(a, 0.16, 0.07, STEEL, 1.44, 0.03)
    o = ball(9.68, 1.5, 0.42, 0.22, red)
    o.scale = (1.3, 0.55, 0.9)
    box(9.0, 1.42, 0.2, 0.6, 0.18, 0.06, red, 0.03)
    o = box(9.0, 1.42, 0.2, 0.09, 0.2, 0.62, red, 0.04)
    bar((8.93, 1.5, 0.2), (9.12, 1.5, 0.95), 0.03, STEEL)
    box(9.42, 1.4, 0.6, 0.5, 0.2, 0.08, BLACK, 0.04)
    ball(9.0, 1.45, 0.82, 0.08, light('scooter lamp', 'fff0c0', 2))
    room.place(6.1, 1.3, 'hold', -1, 0, True)
    room.place(8.4, 1.1, 'talk', -1)
    room.spots(w, 1.9, 56)
    fill(w / 2, 0, w, 40)


UP_ = (math.radians(90), 0, 0)


# 12 meters: green, wood and a fiddle
def irish(w):
    green = color('irish', '1c4c34', 0.4)
    wood = wood_of('irish wood', '5c2c18', '7c4024', 0.3)
    room.shell(w, color('irish wall', 'd8bc80', 0.95), wood_of(
        'irish floor', '6c4428', '84583a'))
    box(0, DEEP - 0.07, 0, w, 0.06, 1.1, green)
    for i in range(10):
        box(0.15 + i * 1.19, DEEP - 0.1, 0.15, 1.05, 0.04, 0.78, green, 0.03)
    box(0, DEEP - 0.12, 1.1, w, 0.1, 0.06, wood, 0.02)
    # The bar with its own front of a shop
    box(0.4, 2.3, 0, 5.0, 0.7, 1.05, wood, 0.02)
    for i in range(7):
        box(0.5 + i * 0.7, 2.27, 0.15, 0.6, 0.04, 0.72, green, 0.03)
    box(0.3, 2.2, 1.05, 5.2, 0.85, 0.06, wood, 0.03)
    for x in (0.4, 2.05, 3.7, 5.3):
        box(x - 0.06, 2.5, 1.1, 0.12, 0.12, 1.2, wood, 0.02)
    box(0.3, 2.42, 2.12, 5.2, 0.28, 0.32, green, 0.02)
    words("O'MALLEY", 2.9, 2.4, 2.18, 0.24, BRASS)
    for r in range(2):
        box(0.5, DEEP - 0.3, 1.3 + r * 0.38, 4.8, 0.24, 0.03, wood)
        for i in range(20):
            round_(0.65 + i * 0.235, DEEP - 0.18, 1.33 + r * 0.38, 0.045, 0.2,
                   color('i bottle %d' % (i % 4), [
                       '2c5c34', 'a86c20', '7c3018', 'd8c890'][i % 4], 0.12),
                   0.02)
    lamp(2.9, 3.4, 2.05, 24, wide=3, deep=0.2)
    for i in range(4):
        x = 2.4 + i * 0.22
        round_(x, 2.5, 1.11, 0.025, 0.28, BRASS)
        box(x - 0.025, 2.42, 1.36, 0.05, 0.06, 0.16, [BLACK, RED, green,
                                                    YELLOW][i], 0.015)
    for i, x in enumerate((0.95, 1.5, 4.2)):
        round_(x, 2.4, 1.11, 0.045, 0.15, color('stout', '1c0c08', 0.1), 0.055)
        round_(x, 2.4, 1.26, 0.056, 0.03, color('head', 'f0e0c0'))
    room.place(1.5, 3.2, 'stand', 0, 1.1, True)
    room.place(4.3, 3.2, 'stand', 0, 1.1, True)
    for i in range(5):
        stool(0.9 + i * 1.0, 1.6, green, 0.72, BRASS)
        if i in (0, 3):
            room.place(0.9 + i, 1.57, 'sit', 1 if i == 0 else -1, seat=0.32)
    # A corner to play music, on a small stage
    box(9.3, 2.0, 0, 2.55, 2.1, 0.2, wood, 0.02)
    room.rug(9.5, 2.1, 2.2, 1.5, '7c2c28', 'c8a050')
    round_(11.2, 3.3, 0.2, 0.32, 0.5, RED, sides=34)
    for z in (0.22, 0.66):
        round_(11.2, 3.3, z, 0.335, 0.05, BRASS, sides=34)
    round_(11.2, 3.3, 0.7, 0.31, 0.015, WHITE, sides=34)
    fid = color('fiddle', 'a85020', 0.15)
    ball(9.75, DEEP - 0.15, 1.42, 0.13, fid)
    ball(9.75, DEEP - 0.15, 1.62, 0.1, fid)
    box(9.73, DEEP - 0.2, 1.68, 0.04, 0.03, 0.4, BLACK)
    bar((9.95, DEEP - 0.12, 1.3), (10.1, DEEP - 0.12, 2.0), 0.01, OAK)
    harp = GOLD
    bar((10.55, 3.4, 0.25), (10.35, 3.4, 1.45), 0.04, harp)
    bar((10.35, 3.4, 1.45), (10.9, 3.4, 1.25), 0.04, harp)
    bar((10.9, 3.4, 1.25), (10.55, 3.4, 0.25), 0.05, harp)
    for i in range(8):
        t = (i + 1) / 9
        bar((10.35 + 0.55 * t, 3.4, 1.45 - 0.2 * t), (
            10.55 + 0.33 * t, 3.4, 0.28 + 0.95 * t), 0.005, WHITE)
    room.place(9.8, 2.6, 'hold', 1, 0, True, 0.2)
    # Snugs
    for x in (6.1,):
        for a in (0, 2.5):
            box(x + a, 2.0, 0, 0.12, 2.1, 1.55, wood, 0.02)
            box(x + a + 0.02, 2.05, 1.55, 0.08, 1.9, 0.45, glass(
                'snug', (0.4, 0.75, 0.5), 0.4))
        booth(x + 0.25, green, wood, 2.1, 2.1, 1.1)
        stained(x + 1.3, 2.4, 1.85)
    clover = color('clover', '3c9048')
    for i, x in enumerate((6.7, 7.4, 8.1)):
        for a in (90, 210, 330):
            disc(x + 0.085 * math.cos(math.radians(a)), 1.8 + 0.085
                 * math.sin(math.radians(a)), 0.08, clover, DEEP - 0.08, 0.02)
        bar((x, DEEP - 0.1, 1.76), (x + 0.05, DEEP - 0.1, 1.58), 0.015,
            clover)
    for x in (5.75, 10.4):
        pendant(x, 1.9, 2.05, 30, BRASS)
    room.place(8.95, 1.3, 'talk', -1)
    room.spots(w, 2.6, 28)
    fill(w / 2, 0, w, 24, 'ffd8a0')


NEW = {
    'home-small': [painter, sailor, seventies, smart],
    'home-large': [loft, royal, boho, family],
    'coffee-bar': [vienna, roastery, cat_cafe, book_cafe],
    'hotel-single': [beach_hut, night_train, pop_art],
    'hotel-suite': [pharaoh, under_sea, villa],
    'shop': [pets, comics, cheese, antiques, magic, sports],
    'fast-food': [taco_bus, slice_],
    'restaurant': [castle, piazza],
    'pub': [irish],
}
