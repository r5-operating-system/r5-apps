# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Two more places to build: an island in a warm sea and a city in the desert.

import math
import random

import parts
from parts import *  # noqa: F401,F403

room = None


def palm(x, y, high, lean=0.0, size=1.0):
    bark = textured('palm bark', '7c6448', '9c8464', 0.95, 6, bump=0.8)
    leaf = [textured('palm leaf %d' % i, *c, 0.7, 4) for i, c in enumerate((
        ('2c6c34', '4c9444'), ('3c7c38', '68a84c')))]
    last, top = (x, y, -0.5), None
    for i in range(1, 9):
        p = i / 8
        top = (x + lean * p * p, y, -0.5 + (high + 0.5) * p)
        bar(last, top, (0.2 - 0.09 * p) * size, bark)
        last = top
    for i in range(11):
        a = i / 11 * 2 * math.pi + x
        out, reach = math.cos(a), (1.9 + 0.5 * (i % 3)) * size
        edge, under = [], []
        for t in range(8):
            p = t / 7
            px = top[0] + out * reach * p
            pz = top[2] + size * (0.75 * p * (1 + 0.4 * math.sin(a)) - 1.75
                                  * p * p)
            wide = 0.34 * size * math.sin(math.pi * min(1, p + 0.12)) + 0.02
            edge.append((px, pz + wide * 0.4))
            under.append((px, pz - wide * (1.2 if t % 2 else 0.55)))
        room.flat(edge + under[::-1], top[1] - 0.4 * math.sin(a), 0.03,
                  leaf[i % 2])
    for i in range(4):
        ball(top[0] + 0.16 * size * math.cos(i * 1.6), top[1] - 0.2,
             top[2] - 0.12, 0.15 * size, room.paint('coconut', '5c3c20'))


def lit(chance):
    return light('window lit', 'ffd090', 2.4) if parts.EVENING \
        and random.random() < chance else material('window dark',
                                                   rgb('4c5c70'), 0.2)


# #pragma mark - the island


def skyline_isle(w, k):
    """0 huts and palms on the beach, 1 the sea with a volcano"""
    random.seed(100 + k)
    far = room.far
    if k:
        box(-1, 56, -4, w + 2, 0.2, 14.2, far('warm sea far', '58b4cc',
                                              '3c5c90'))
        box(-1, 55, -4, w + 2, 0.2, 10.5, far('warm sea', '38a0bc',
                                              '304c80'))
        box(-1, 54, -4, w + 2, 0.2, 7.0, far('lagoon', '5cccc8', '386c94'))
        for _ in range(130):
            z = random.uniform(0.5, 9.4)
            box(random.uniform(0, w - 3), 53, z, random.uniform(0.6, 2.8),
                0.1, 0.05 + 0.06 * (10 - z) / 10, far('warm foam', 'c4f0ec',
                                                      '88a4c8'))
        # The volcano, with a crown of fire and smoke
        rnd = random.Random(4)
        left, right = [], []
        for i in range(13):
            p = i / 12
            out = 20 * (1 - p) ** 1.7 + 3.0
            z = 6 + 25 * p
            left.append((58 - out + rnd.uniform(-.3, .3), z))
            right.append((58 + out * 1.1 + rnd.uniform(-.3, .3), z))
        rim = [(56.2, 30.2), (57.4, 29.6), (58.8, 30.0), (60.2, 29.5)]
        # Light of its own, so that no shadow falls over its foot
        evening = parts.EVENING
        room.flat(left + rim + right[::-1], 51, 1, light(
            'volcano', '3c4464' if evening else '6c8c88',
            0.5 if evening else 0.9))
        green = [(x + 1.2, 6 + (z - 6) * 0.52 + rnd.uniform(-.8, .8))
                 for x, z in left[:9]]
        green2 = [(x - 1.2, 6 + (z - 6) * 0.52 + rnd.uniform(-.8, .8))
                  for x, z in right[:9]]
        room.flat([(left[0][0], 6)] + green + green2[::-1] + [
            (right[0][0], 6)], 50.94, 0.05, light(
                'volcano green', '2c4850' if evening else '58965c',
                0.5 if evening else 0.9))
        fire = light('lava', 'ff6828', 7 if parts.EVENING else 2.4)
        for path in (((57.4, 29.7), (57.0, 26.5), (57.9, 23.5), (57.2, 20.5)),
                     ((59.6, 29.7), (60.4, 27), (59.9, 25))):
            for a, b in zip(path, path[1:]):
                bar((a[0], 50.9, a[1]), (b[0], 50.9, b[1]), 0.22, fire)
        for i in range(12):
            ball(58.6 + i * 0.55 + rnd.uniform(-.5, .5), 52, 31.6 + i * 0.62,
                 1.0 + i * 0.17, far('smoke %d' % (i % 2), ('d8dce0',
                                                            'c8d0d8')[i % 2],
                                     ('6c6480', '5c5878')[i % 2], 0.4), 0.8)
        # Small islands and boats with a float at the side
        for x, r in ((14, 3.6), (84, 4.6)):
            room.flat([(x - r, 8.6)] + [(x - r + i * r / 4, 8.6 + r * 0.55
                                         * math.sin(i * math.pi / 8)
                                         + rnd.uniform(0, 0.4))
                                        for i in range(1, 8)] + [
                      (x + r, 8.6)], 50, 0.4, far('islet', '58986c',
                                                  '304c5c'))
            box(x - r - 0.6, 49.8, 8.35, 2 * r + 1.2, 0.2, 0.3, far(
                'islet sand', 'f0dcac', '707894'))
        for x, c in ((29, 'f09040'), (38, 'e84c60')):
            room.flat([(x, 6.6), (x + 3.2, 6.6), (x + 3.7, 7.2),
                       (x - 0.5, 7.2)], 48, 0.2, room.paint('canoe', '6c3c24'))
            room.flat([(x + 1.5, 7.4), (x + 1.7, 12), (x + 3.6, 11.2),
                       (x + 3.0, 7.6)], 48, 0.1, room.paint('sail ' + c, c))
        return
    sand = textured('white sand', 'ecd8a8', 'f8ecc8', 0.95, 3, bump=0.4)
    for i in range(30):
        ball(i / 29 * w, 36, -2.4, random.uniform(3.2, 4.8), sand, 0.6)
    straw = textured('hut thatch', 'a08048', 'c4a464', 0.95, 9, (5, 1, 1),
                     0.8)
    wood = textured('hut wood', '8c6440', 'a88058', 0.8, 4)
    # Huts on poles; the walk between them is a bridge
    box(2, 33.5, 1.5, w - 4, 0.6, 0.16, wood)
    for i in range(int(w / 2.4)):
        box(2.4 + i * 2.4, 33.4, -1, 0.16, 0.2, 2.6, wood)
    for x in (5, 15.5, 36, 47, 66, 78, 88):
        a = random.uniform(4.0, 5.0)
        for i in range(4):
            box(x + 0.2 + i * (a - 0.6) / 3, 31.4, -1.5, 0.18, 0.3, 3.4, wood)
        box(x, 31, 1.7, a, 3, 2.3, textured('hut wall', 'c89c60', 'dcb87c',
                                            0.9, 6))
        box(x - 0.4, 30.8, 1.6, a + 0.8, 3.2, 0.16, wood)
        for i in range(3):
            q = i * 0.55
            room.flat([(x - 1.1 + q, 3.6 + i * 0.95), (x + a + 1.1 - q,
                                                      3.6 + i * 0.95),
                       (x + a + 0.2 - q * 1.5, 5.2 + i * 0.75),
                       (x - 0.2 + q * 1.5, 5.2 + i * 0.75)], 30.4 + i * 0.1,
                      3, straw)
        box(x + 0.6, 30.9, 2.3, 0.9, 0.1, 1.0, lit(0.8))
        box(x + a - 1.5, 30.9, 1.8, 0.9, 0.1, 1.7, lit(0.6))
        if parts.EVENING:
            ball(x + a + 0.6, 30.6, 3.1, 0.2, light('hut lamp', 'ffb060', 9))
    for _ in range(26):
        x = random.uniform(1, w - 1)
        palm(x, 29 + random.uniform(-1, 1), random.uniform(5.5, 11),
             random.uniform(-2, 2), 1.5)
    for _ in range(60):
        ball(random.uniform(0, w), 29, 0.4, random.uniform(0.5, 1.3),
             textured('bush', '2c6c3c', '58a050', 0.8, 6, bump=1.0), 0.8)


def street_isle(w, k):
    """0 when it is dry, 1 in the months of flowers"""
    box(-1, 0, -SLAB, w + 2, 2.4, SLAB, textured('coral street', 'a89c88',
                                                 'c0b4a0', 0.9, 6, bump=0.3))
    room.rails(w)
    sand = textured('white sand', 'ecd8a8', 'f8ecc8', 0.95, 3, bump=0.4)
    box(-1, 2.4, -SLAB, w + 2, 1.3, SLAB + 0.1, tiles(
        'teak', '9c6c40', '6c4828', 0.7, 3.2, 0.2, 0.015))
    box(-1, 3.7, -SLAB, w + 2, 5, SLAB + 0.12, sand)
    palm(2.6, 5.4, 5.6, 1.1)
    palm(w - 3.4, 5.2, 6.2, -1.3)
    palm(w - 1.6, 5.8, 4.4, 0.5)
    # A stall in an old boat, a board to surf on, a hammock
    x = 6.2
    box(x, 4.4, 0.1, 2.8, 0.8, 1.0, room.paint('stall', '38a8a8'), 0.05)
    box(x - 0.1, 4.3, 1.1, 3.0, 1.0, 0.07, OAK)
    for a in (x + 0.05, x + 2.65):
        round_(a, 4.8, 0, 0.05, 2.6, OAK)
    straw = textured('hut thatch', 'a08048', 'c4a464', 0.95, 9, (5, 1, 1),
                     0.8)
    room.flat([(x - 0.6, 2.35), (x + 3.4, 2.35), (x + 2.4, 3.4),
               (x + 0.4, 3.4)], 4.2, 1.2, straw)
    for i, c in enumerate(('f0a020', 'e8503c', '60b048', 'f0d040', 'e8503c')):
        ball(x + 0.4 + i * 0.5, 4.5, 1.28, 0.13, room.paint('fruit ' + c, c))
    words('COCO', x + 1.4, 4.38, 0.42, 0.42, WHITE)
    for i, (c, d) in enumerate((('f05c50', 'f8e8c8'), ('38a8c8', 'f8d048'))):
        a = 11.2 + i * 0.7
        o = ball(a, 5.0, 1.15, 1.1, room.paint('board ' + c, c))
        o.scale = (0.26, 0.06, 1)
        o = ball(a, 4.96, 1.15, 1.02, room.paint('board ' + d, d))
        o.scale = (0.07, 0.07, 1)
    for a in (14.0, 17.0):
        round_(a, 4.9, 0.1, 0.07, 1.7, OAK)
    for i in range(10):
        p, q = i / 10, (i + 1) / 10
        for y in (4.7, 4.9, 5.1):
            bar((14 + 3 * p, y, 1.55 - 0.85 * math.sin(p * math.pi)),
                (14 + 3 * q, y, 1.55 - 0.85 * math.sin(q * math.pi)), 0.09,
                room.paint('hammock %d' % (i % 2), ('e86c50', 'f8e0b0')[i % 2]))
    for a in (4.4, 12.8, w - 5.6):
        bar((a, 3.95, 0.1), (a, 3.95, 1.5), 0.045, OAK)
        ball(a, 3.95, 1.62, 0.13, light('torch', 'ff9838', 14 if
                                        parts.EVENING else 2), 1.5)
        if parts.EVENING:
            lamp(a, 3.6, 1.8, 70, 'ffa860', 0.5)
    for _ in range(90 if k else 34):
        a = random.uniform(0.2, w - 0.2)
        if 6 < a < 18 and random.random() < 0.8:
            continue
        c = random.choice(['f0508c', 'f8b030', 'f8f0f0', 'e83c50'])
        z = random.uniform(0.25, 0.7)
        bar((a, 4.9, 0.1), (a, 4.9, z), 0.02, LEAF)
        ball(a, 4.85, z, 0.1, room.paint('hibiscus ' + c, c), 0.7)


# #pragma mark - the city in the desert


def skyline_desert(w, k):
    """0 the old town of clay, 1 dunes with new towers"""
    random.seed(120 + k)
    far = room.far
    if k:
        for y, base, c, e, n, seed in (
                (58, 12, 'dcb48c', '6c5878', 3, 1),
                (56, 8.5, 'e0a870', '5c4868', 4, 2),
                (54, 5.5, 'd89458', '503c5c', 3, 5)):
            top = [(w * i / 60, base + 3.0 * math.sin(2 * math.pi * n * i
                                                      / 60 + seed)
                    + 1.2 * math.sin(4 * math.pi * n * i / 60 + seed * 2))
                   for i in range(61)]
            room.flat([(0, -4)] + top + [(w, -4)], y, 0.3, far(
                'dune %d' % seed, c, e))
        # New towers behind the hot air
        glass_ = far('tower glass', '94b0bc', '505c84', 0.6)
        pale = far('tower pale', 'c8ccc4', '686c8c', 0.6)
        dots = light('window lit', 'ffd090', 2.4)
        shapes = [(24, 'sail'), (31, 'steps'), (37, 'slab'), (68, 'twist'),
                  (74, 'slab'), (79, 'needle')]
        for x, kind in shapes:
            if kind == 'sail':
                room.flat([(x, 2), (x, 27)] + [(x + 5.4 * math.sin(
                    p / 10 * math.pi / 2), 27 - 25 * p / 10)
                    for p in range(1, 11)], 57, 0.5, glass_)
                bar((x, 56.8, 2), (x, 56.8, 31), 0.16, pale)
                tops = 24
            elif kind == 'steps':
                for i in range(5):
                    box(x + i * 0.42, 57 - i * 0.06, 2, 4.4 - i * 0.84, 0.5, 9 + i * 4.6,
                        (pale, glass_)[i % 2])
                bar((x + 2.2, 57, 25), (x + 2.2, 57, 38), 0.13, pale)
                tops = 26
            elif kind == 'twist':
                for i in range(22):
                    a = 1.9 + 0.55 * math.sin(i * 0.45)
                    box(x + 1.5 - a + 0.3 * math.sin(i * 0.3), 57, 2 + i, 2
                        * a, 0.5, 0.94, (glass_, pale)[i % 2])
                tops = 22
            elif kind == 'needle':
                room.flat([(x, 2), (x + 3, 2), (x + 1.75, 30),
                           (x + 1.25, 30)], 57, 0.5, glass_)
                ball(x + 1.5, 57, 21, 1.6, pale, 0.6)
                bar((x + 1.5, 57, 29), (x + 1.5, 57, 37), 0.1, pale)
                tops = 18
            else:
                box(x, 57, 2, 3.4, 0.5, 17 + x % 5, glass_)
                tops = 17
            if parts.EVENING:
                for _ in range(26):
                    box(x + random.uniform(0.4, 2.4), 56.6, random.uniform(
                        11, max(13, tops)), 0.32, 0.05, 0.5, dots)
        # Camels in a row on the nearest dune
        dark = far('camel', '7c4c2c', '2c2038', 0.3)
        for i in range(5):
            x = 45 + i * 3.4
            z = 5.5 + 3.0 * math.sin(6 * math.pi * x / w + 5) + 1.2 \
                * math.sin(12 * math.pi * x / w + 10) + 1.0
            o = ball(x, 53, z + 0.6, 0.62, dark)
            o.scale = (1.25, 0.4, 0.62)
            for a in (-0.28, 0.24):
                ball(x + a, 53, z + 1.0, 0.24, dark, 1.2)
            bar((x + 0.65, 53, z + 0.65), (x + 1.05, 53, z + 1.35), 0.1, dark)
            ball(x + 1.18, 53, z + 1.42, 0.17, dark, 0.8)
            for a in (-0.5, -0.32, 0.36, 0.52):
                bar((x + a, 53, z + 0.5), (x + a, 53, z - 0.6), 0.065, dark)
        return
    x = 0.4
    clay = [('c89868', 'dcb080'), ('d8b488', 'e8c89c'), ('b88458', 'cc9c70'),
            ('e4d4b8', 'f0e4cc')]
    n = 0
    while w - x > 5:
        a = min(random.uniform(4.5, 8.5), w - x - 0.4)
        h = random.uniform(4.5, 10)
        one, two = random.choice(clay)
        wall = textured('clay ' + one, one, two, 0.95, 2.5, bump=0.4)
        y = 31 + random.uniform(0, 3)
        n += 1
        box(x, y, -2, a, 4, h + 2, wall, 0.12)
        for i in range(int(a / 0.75)):          # a crown on the roof
            box(x + 0.1 + i * 0.75, y, h, 0.4, 0.4, 0.5, wall, 0.05)
        for i in range(int(a / 0.9)):           # beams that stick out
            box(x + 0.4 + i * 0.9, y - 0.4, h - 0.9, 0.13, 0.5, 0.13, WALNUT)
        for i in range(int((a - 0.8) / 1.5)):
            for j in range(int((h - 1) / 2.3)):
                c = x + 0.75 + i * 1.5
                z = 0.5 + j * 2.3
                m = lit(0.42)
                box(c, y - 0.05, z, 0.62, 0.06, 0.8, m)
                round_(c + 0.31, y - 0.02, z + 0.8, 0.31, 0.04, m, sides=20,
                       turn=(math.radians(90), 0, 0))
        if n % 3 == 1:                          # a tower that catches wind
            b = x + a * 0.6
            box(b, y + 0.5, h, 1.8, 1.8, 4.4, wall, 0.08)
            for i in range(3):
                box(b + 0.25 + i * 0.48, y + 0.44, h + 2.3, 0.3, 0.1, 1.5,
                    room.paint('dark slit', '4c3424'))
            for i in range(3):
                bar((b - 0.3, y + 0.8, h + 1.3 + i * 1.2), (
                    b + 2.1, y + 0.8, h + 1.3 + i * 1.2), 0.06, WALNUT)
        elif n % 3 == 2:                        # a dome
            c = room.paint('dome %d' % (n % 2), ('3c94a0', 'e8d8b0')[n % 2])
            round_(x + a / 2, y + 2, h, 1.75, 0.8, wall)
            ball(x + a / 2, y + 2, h + 0.8, 1.7, c, 1.12)
            bar((x + a / 2, y + 2, h + 2.6), (x + a / 2, y + 2, h + 3.7),
                0.07, BRASS)
            ball(x + a / 2, y + 2, h + 3.1, 0.18, BRASS)
        x += a + random.uniform(-0.3, 0.9)
    for _ in range(15):
        palm(random.uniform(1, w - 1), 28.5, random.uniform(4.5, 8),
             random.uniform(-0.6, 0.6), 1.25)


def street_desert(w, k):
    """0 a day with a market, 1 the cool months with the well"""
    box(-1, 0, -SLAB, w + 2, 2.4, SLAB, textured('sand street', '9c8464',
                                                 'b49c78', 0.9, 6, bump=0.3))
    room.rails(w)
    box(-1, 2.4, -SLAB, w + 2, 6, SLAB + 0.1, tiles(
        'sand stone', 'd8bc90', 'a88c64', 0.9, 0.8, 0.5))
    palm(1.8, 5.2, 5.4, 0.3)
    palm(w - 2.0, 5.2, 6.0, -0.4)
    # Stalls with cloth above them and heaps of spices
    stripes = [('d85038', 'f4e4c4'), ('2c8494', 'f4e4c4'),
               ('e8a830', 'f4e4c4')]
    spices = ['e8a020', 'c84028', '7c9438', '8c4c24', 'f0d050']
    for n, x in enumerate((4.0, 8.0) if k else (4.0, 8.0, w - 7.6)):
        for a in (x, x + 2.9):
            bar((a, 4.3, 0.1), (a, 4.3, 2.3), 0.045, OAK)
        for i in range(10):
            room.flat([(x - 0.2 + i * 0.33, 2.25), (x + 0.13 + i * 0.33, 2.25),
                       (x + 0.2 + i * 0.27, 2.95), (x - 0.07 + i * 0.27
                                                    + 0.0, 2.95)], 4.0, 1.4,
                      room.paint('awning ' + stripes[n][i % 2], stripes[n][i % 2]))
            round_(x - 0.035 + i * 0.33, 4.0, 2.25, 0.165, 0.03, room.paint(
                'awning ' + stripes[n][i % 2], stripes[n][i % 2]), sides=16,
                turn=(math.radians(90), 0, 0))
        box(x + 0.1, 4.4, 0.1, 2.7, 0.8, 0.75, textured(
            'market wood', '8c6440', 'a88058', 0.8, 4))
        for i in range(5):
            round_(x + 0.38 + i * 0.52, 4.7, 0.85, 0.24, 0.1, room.paint(
                'basket', 'b08850'), 0.27)
            round_(x + 0.38 + i * 0.52, 4.7, 0.95, 0.22, 0.3, room.paint(
                'spice ' + spices[(i + n) % 5], spices[(i + n) % 5]),
                0.01)
    if k:                                       # a well with blue tiles
        x = w - 6.2
        blue = tiles('well tile', '2c84a0', 'e8dcc0', 0.3, 0.22, 0.22, 0.03)
        round_(x, 4.6, 0.1, 1.15, 0.6, blue, sides=8)
        round_(x, 4.6, 0.7, 1.0, 0.03, light('well', '60d0e0', 0.8), sides=8)
        round_(x, 4.6, 0.7, 0.1, 0.8, WHITE)
        round_(x, 4.6, 1.45, 0.45, 0.1, blue, 0.6, 8)
    x = w / 2
    bar((x + 0.4, 3.4, 0.1), (x + 0.4, 3.4, 3.2), 0.045, BLACK)
    for a, z in ((0.4, 3.3), (-0.1, 2.75), (0.9, 2.75)):
        ball(x + a, 3.4, z, 0.17, light('brass lamp', 'ffc070', 12 if
                                        parts.EVENING else 1.4), 1.35)
        round_(x + a, 3.4, z + 0.2, 0.1, 0.12, BRASS, 0.01)
    bar((x - 0.1, 3.4, 2.98), (x + 0.9, 3.4, 2.98), 0.025, BLACK)
    if parts.EVENING:
        lamp(x, 3.2, 2.7, 150, 'ffc080', 0.6)


ROOMS = [('skyline-isle', skyline_isle, 96, 1, 2),
         ('skyline-desert', skyline_desert, 96, 1, 2),
         ('street-isle', street_isle, 24, 2, 2),
         ('street-desert', street_desert, 24, 2, 2)]
