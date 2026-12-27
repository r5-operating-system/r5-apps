# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Ten offices of TowerUp, each with its own plan, furniture and light, and the
# furniture that more rooms use. `room` is the module rooms.py.

import math
import random

import parts
from parts import *  # noqa: F401,F403
from people import material, rgb

room = None


def color(name, value, rough=0.45, metal=0.0):
    return material(name + ' ' + value, rgb(value), rough, Metallic=metal)


def cloth(value, other=None):
    return textured('cloth ' + value, value, other or value, 0.95, 40,
                    bump=0.4)


# #pragma mark - furniture


def swivel(x, y, mat, turn=0, high=0.47, back=0.55):
    form = [box(-0.24, -0.23, high - 0.03, 0.48, 0.46, 0.07, mat, 0.03),
            box(-0.22, 0.21, high + 0.1, 0.44, 0.05, back, mat, 0.03),
            box(-0.03, 0.2, high - 0.05, 0.06, 0.03, 0.3, BLACK),
            round_(0, 0, 0.1, 0.03, high - 0.12, STEEL)]
    for i in range(5):
        a = i * 2 * math.pi / 5
        form.append(bar((0, 0, 0.12), (0.27 * math.cos(a),
                                       0.27 * math.sin(a), 0.05), 0.016,
                        BLACK))
        form.append(ball(0.27 * math.cos(a), 0.27 * math.sin(a), 0.035, 0.035,
                         BLACK))
    hold(form, x, y, 0, turn)


# Who sits behind it looks at us. `x` is its middle.
def screen_back(x, y, z, w=0.56, mat=BLACK):
    box(x - w / 2, y, z + 0.12, w, 0.03, w * 0.6, mat, 0.01)
    box(x - 0.03, y + 0.01, z, 0.06, 0.03, 0.2, mat)
    box(x - 0.13, y - 0.05, z, 0.26, 0.18, 0.012, mat, 0.004)


def tube_screen(x, y, z, mat):
    box(x - 0.2, y, z + 0.06, 0.4, 0.34, 0.36, mat, 0.03)
    box(x - 0.13, y - 0.1, z + 0.1, 0.26, 0.12, 0.26, mat, 0.03)
    box(x - 0.24, y, z, 0.48, 0.4, 0.07, mat, 0.01)


def typewriter(x, y, z, mat):
    box(x - 0.17, y, z, 0.34, 0.3, 0.09, mat, 0.03)
    box(x - 0.15, y + 0.02, z + 0.08, 0.3, 0.14, 0.08, mat, 0.03)
    bar((x - 0.21, y + 0.04, z + 0.18), (x + 0.21, y + 0.04, z + 0.18), 0.022,
        BLACK)
    box(x - 0.11, y + 0.04, z + 0.18, 0.22, 0.005, 0.2, WHITE)


def papers(x, y, z, n=8):
    for i in range(n):
        o = box(x, y, z + i * 0.012, 0.22, 0.3, 0.01, WHITE)
        o.rotation_euler = (0, 0, random.uniform(-0.12, 0.12))


def files(x, n, mat, rows=4, w=0.47, y=None):
    y = DEEP - 0.62 if y is None else y
    for i in range(n):
        box(x + i * (w + 0.01), y, 0, w, 0.58, rows * 0.33 + 0.05, mat, 0.01)
        for r in range(rows):
            z = 0.05 + r * 0.33
            box(x + i * (w + 0.01) + 0.025, y - 0.012, z, w - 0.05, 0.02, 0.3,
                mat, 0.006)
            box(x + i * (w + 0.01) + w / 2 - 0.07, y - 0.03, z + 0.2, 0.14,
                0.02, 0.02, STEEL)
            box(x + i * (w + 0.01) + w / 2 - 0.05, y - 0.02, z + 0.09, 0.1,
                0.01, 0.05, WHITE)


def bankers_lamp(x, y, z, power=9):
    round_(x, y, z, 0.08, 0.02, BRASS)
    bar((x, y, z), (x, y, z + 0.32), 0.012, BRASS)
    o = round_(x, y, z + 0.24, 0.06, 0.32, light('green shade', '2c9c5c', 1.6),
               turn=(0, math.radians(90), 0))
    o.location = (x, y - 0.03, z + 0.33)
    lamp(x, y - 0.05, z + 0.26, power, 'ffe0a0', 0.25)


# A low leather one with a round back. `x`, `y`: its left front corner
def chesterfield(x, y, w, mat):
    box(x + 0.1, y, 0.12, w - 0.2, 0.85, 0.2, mat, 0.04)
    n = max(1, round((w - 0.5) / 0.65))
    for i in range(n):
        box(x + 0.25 + i * (w - 0.5) / n, y - 0.02, 0.3,
            (w - 0.5) / n - 0.015, 0.7, 0.17, mat, 0.06)
    box(x + 0.12, y + 0.65, 0.3, w - 0.24, 0.2, 0.46, mat, 0.05)
    o = round_(x + w / 2, y + 0.77, 0, 0.13, w - 0.1, mat)
    o.rotation_euler = (0, math.radians(90), 0)
    o.location = (x + w / 2, y + 0.77, 0.76)
    for a in (0.13, w - 0.13):
        o = round_(x + a, y + 0.4, 0, 0.13, 0.86, mat)
        o.rotation_euler = (math.radians(90), 0, 0)
        o.location = (x + a, y + 0.4, 0.62)
        box(x + a - 0.11, y, 0.1, 0.22, 0.84, 0.5, mat, 0.03)
    for i in range(int((w - 0.5) / 0.22)):
        for r in range(2):
            ball(x + 0.36 + i * 0.22 + 0.11 * r, y + 0.645, 0.52 + r * 0.13,
                 0.014, BLACK)
    for a in (0.12, w - 0.12):
        round_(x + a, y + 0.08, 0, 0.03, 0.1, BRASS)


def beanbag(x, y, value, r=0.42):
    mat = cloth(value)
    ball(x, y, r * 0.52, r, mat, 0.66)
    ball(x + 0.05, y + r * 0.45, r * 1.05, r * 0.62, mat, 0.85)


def fireplace(x, w=1.5, mat=None, y=None):
    mat = mat or WHITE
    y = DEEP - 0.4 if y is None else y
    box(x, y, 0, w, 0.4, 1.12, mat, 0.01)
    box(x - 0.08, y - 0.08, 1.12, w + 0.16, 0.48, 0.07, mat, 0.01)
    for a in (0.06, w - 0.22):
        box(x + a, y - 0.04, 0, 0.16, 0.06, 1.12, mat, 0.01)
    box(x + 0.32, y - 0.012, 0.02, w - 0.64, 0.02, 0.78, BLACK)
    for i in range(3):
        o = round_(x + w / 2 - 0.12 + 0.12 * i, y - 0.08, 0.08, 0.05, 0.42,
                   WALNUT)
        o.rotation_euler = (0, math.radians(90), 0.3 * (i - 1))
        o.location = (x + w / 2, y - 0.08, 0.1 + 0.05 * i)
    for i in range(9):
        a = x + w / 2 + (i - 4) * 0.055
        h = 0.3 - 0.05 * abs(i - 4) + random.uniform(0, 0.12)
        round_(a, y - 0.05, 0.16, 0.05, h, light('flame%d' % (i % 3), [
            'ff7a20', 'ffb040', 'ff5a18'][i % 3], 7), 0.004, 8)
    lamp(x + w / 2, y - 0.25, 0.5, 22, 'ff9040', 0.4)


def blinds(x, z, w, h, mat=WHITE, y=DEEP - 0.2):
    n = int(h / 0.085)
    for i in range(n):
        o = box(x, y, z + i * 0.085, w, 0.07, 0.008, mat)
        o.rotation_euler = (math.radians(28), 0, 0)
    for a in (0.1, w - 0.1):
        box(x + a, y, z, 0.01, 0.01, h, mat)


def ceiling_fan(x, y=2.1):
    bar((x, y, HIGH), (x, y, HIGH - 0.4), 0.02, BRASS)
    round_(x, y, HIGH - 0.52, 0.12, 0.14, BRASS)
    for i in range(4):
        o = box(0.12, -0.08, 0, 0.72, 0.16, 0.015, WALNUT, 0.005)
        hold([o], x, y, HIGH - 0.46, i * 90 + 24)
    ball(x, y, HIGH - 0.56, 0.08, WARM)
    lamp(x, y, HIGH - 0.66, 34, wide=0.4)


def neon(points, y, value, power=9, thick=0.014):
    mat = light('neon ' + value, value, power)
    for a, b in zip(points, points[1:]):
        bar((a[0], y, a[1]), (b[0], y, b[1]), thick, mat)


# A wall that is full of plants
def green_wall(x, z, w, h, y=DEEP - 0.1):
    box(x, y, z, w, 0.06, h, color('moss', '2c4a26', 0.95))
    greens = [LEAF, textured('leaf light', '6c9c3c', '94bc58', 0.5, 20),
              textured('leaf dark', '1f4a30', '34684a', 0.5, 20)]
    for i in range(int(w * h * 75)):
        a, b = random.uniform(0.03, w - 0.03), random.uniform(0.03, h - 0.03)
        kind = greens[int((math.sin(a * 2.3) + math.sin(b * 3.1 + a) + 2)
                          / 4.01 * 3)]
        leaf = ball(x + a, y - random.uniform(0.01, 0.1), z + b, 0.1, kind)
        leaf.scale = (1, 0.35, 0.55)
        leaf.rotation_euler = (random.uniform(-0.6, 0.6),
                               random.uniform(-0.9, 0.9), 0)


# A window to the floor, with thin bars
def tall_window(x, w, bars=3, frame=BLACK, z=0.1, h=2.8, rows=1):
    window(x, z, w, h)
    y = DEEP - 0.14
    for i in range(bars + 1):
        box(x + i * w / bars - 0.02, y, z, 0.04, 0.05, h, frame)
    for r in range(rows + 1):
        box(x, y, z + r * h / rows - 0.02, w, 0.05, 0.04, frame)


def arcade(x, y, value, turn=0):
    m = color('arcade', value)
    form = [box(-0.32, 0, 0, 0.64, 0.7, 0.95, m, 0.02),
            box(-0.32, 0.25, 0.95, 0.64, 0.45, 0.85, m, 0.02),
            box(-0.32, 0.12, 1.6, 0.64, 0.58, 0.24, m, 0.02),
            box(-0.26, 0.105, 1.63, 0.52, 0.02, 0.17,
                light('arcade top', 'ffd040', 3)),
            box(-0.25, 0.235, 1.02, 0.5, 0.02, 0.48,
                light('arcade screen', '3cc8e8', 2)),
            box(-0.32, -0.12, 0.88, 0.64, 0.36, 0.07, BLACK, 0.01)]
    for i in range(5):
        form.append(box(-0.17 + 0.09 * i, 0.225, 1.3 - 0.05 * (i % 2), 0.05,
                        0.01, 0.05, light('arcade %d' % (i % 2),
                                          ['ff5080', 'f8f060'][i % 2], 4)))
    form.append(ball(-0.12, 0, 1.02, 0.035, RED))
    form.append(bar((-0.12, 0, 0.94), (-0.12, 0, 1.0), 0.01, STEEL))
    for i in range(3):
        form.append(round_(0.04 + 0.08 * i, 0, 0.95, 0.025, 0.02, YELLOW))
    hold(form, x, y, 0, turn)


def water_cooler(x, y=3.7):
    box(x - 0.17, y, 0, 0.34, 0.34, 0.95, WHITE, 0.02)
    round_(x, y + 0.17, 0.95, 0.14, 0.38, glass('water', (0.45, 0.75, 0.95),
                                               0.7))
    for a in (-0.06, 0.06):
        box(x + a - 0.015, y - 0.04, 0.72, 0.03, 0.05, 0.05,
            RED if a > 0 else color('cold', '3070c0'))


def globe(x, y, z, r=0.18):
    ball(x, y, z + r + 0.1, r, textured('globe', '2c6890', 'c8a860', 0.4, 5))
    ring(x, y, z + r + 0.1, r + 0.025, BRASS, 0.01)
    round_(x, y, z, 0.1, 0.09, BRASS, 0.02)


# #pragma mark - the offices


# A young company: a slide, a hill of cushions, everything in bright colors
def campus(w):
    bright = ['e8453c', '3c78e0', 'f4b820', '38a058']
    room.shell(w, color('campus wall', 'eceae4', 0.9),
               textured('campus floor', 'd4b484', 'e0c498', 0.45, 3,
                        (1, 12, 12), 0.1))
    window(0.35, 0.95, 2.7, 1.75)
    # rounds of color on the wall
    for x, z, r, c in ((4.0, 1.5, 0.62, 2), (4.75, 2.25, 0.42, 0),
                       (3.75, 2.55, 0.27, 3)):
        round_(x, DEEP - 0.04, z, r, 0.03, color('campus', bright[c], 0.8),
               sides=48, turn=(math.radians(90), 0, 0))
    # the slide, with steps to it at the back
    red = color('slide', bright[0], 0.25)
    box(6.55, 2.6, 0, 1.35, 1.5, 1.72, color('platform', bright[1], 0.6),
        0.02)
    for i in range(3):
        box(6.55 + 0.5 * i, 2.58, 0.35 + 0.36 * i, 0.35, 0.03, 0.22,
            color('campus', bright[2], 0.8), 0.02)
    points = [(6.85, 1.86), (6.45, 1.66), (5.95, 1.12), (5.45, 0.58),
              (5.0, 0.32), (4.5, 0.26)]
    for (x, z), (x2, z2) in zip(points, points[1:]):
        for y in (2.85, 3.55):
            bar((x, y, z + 0.12), (x2, y, z2 + 0.12), 0.05, red)
        d = math.hypot(x2 - x, z2 - z)
        o = box(0, 0, 0, d + 0.02, 0.72, 0.04, red)
        o.location = (x, 2.84, z)
        o.rotation_euler = (0, math.atan2(z - z2, x2 - x), 0)
    for x in (6.6, 7.8):
        bar((x, 2.7, 1.72), (x, 2.7, 2.5), 0.02, WHITE)
    bar((6.6, 2.7, 2.5), (7.8, 2.7, 2.5), 0.02, WHITE)
    room.place(7.3, 3.2, 'talk', -1, 0, seat=1.72)
    # a long table on trestles, with stools in four colors
    room.table(1.0, 1.5, 2.9, 1.1, WHITE, 0.74)
    for i in range(3):
        x = 1.45 + i * 1.0
        swivel(x, 2.95, cloth(bright[i]), 0, back=0.35)
        screen_back(x, 2.2, 0.74, 0.5, WHITE)
        room.place(x, 2.9, 'front', 0, 0.74)
    round_(3.6, 1.8, 0.74, 0.05, 0.12, YELLOW)
    # grass with bean bags
    box(4.35, 0.6, 0.012, 2.9, 1.55, 0.03, textured(
        'grass', '4c9440', '74b858', 0.98, 70, bump=1.0), 0.01)
    beanbag(4.95, 1.35, bright[2])
    beanbag(6.6, 1.3, bright[1])
    round_(5.8, 1.15, 0.04, 0.24, 0.3, WHITE)
    for i in range(5):
        bar((0.4 + i * 1.75, 2, HIGH), (0.4 + i * 1.75, 2, 2.62), 0.006,
            BLACK)
        ball(0.4 + i * 1.75, 2, 2.5, 0.14, light('globe ' + bright[i % 4],
                                                 bright[i % 4], 2.2))
    plant(0.35, 3.5, 0, 1.6, YELLOW)
    room.spots(w, 1.9, 46)
    fill(w / 2, 0, w, 24)


# Forty years ago: steel desks in a row, typewriters, a wall of drawers
def typing_pool(w):
    brown = textured('panel', '6c4426', '84562f', 0.5, 3, (14, 14, 1), 0.1)
    steel = color('old steel', '7c8468', 0.45)
    room.shell(w, textured('old wall', 'c8b484', 'd4c294', 0.9, 2),
               checked('old floor', 'a09070', '6c5c44', 0.4))
    for i in range(22):
        box(0.1 + i * w / 22, DEEP - 0.07, 0, w / 22 - 0.02, 0.05, 1.05,
            brown, 0.004)
    box(0, DEEP - 0.1, 1.05, w, 0.08, 0.05, brown, 0.005)
    window(0.6, 1.25, 1.7, 1.35)
    blinds(0.55, 1.2, 1.8, 0.75, color('blind', 'd8caa0'))
    files(4.35, 7, steel, 4)
    for i in range(4):
        box(4.45 + i * 0.85, DEEP - 0.55, 1.37, 0.4, 0.36, 0.26,
            textured('carton', 'a87c4c', 'b88c5c', 0.9, 8), 0.01)
    round_(3.25, DEEP - 0.08, 1.97, 0.25, 0.05, WHITE,
           turn=(math.radians(90), 0, 0))
    box(3.24, DEEP - 0.14, 2.0, 0.02, 0.01, 0.19, BLACK)
    box(3.24, DEEP - 0.14, 2.0, 0.14, 0.01, 0.02, BLACK)
    ring(3.25, DEEP - 0.12, 2.0, 0.25, BLACK, 0.014)
    for i in range(3):
        x = 0.75 + i * 2.35
        box(x, 1.5, 0.7, 1.55, 0.8, 0.05, color('linoleum', '4c5c40', 0.4),
            0.01)
        for a in (0.02, 1.13):
            box(x + a, 1.54, 0.05, 0.4, 0.72, 0.65, steel, 0.01)
            for r in range(3):
                box(x + a + 0.03, 1.528, 0.09 + r * 0.2, 0.34, 0.02, 0.18,
                    steel, 0.005)
                box(x + a + 0.15, 1.51, 0.17 + r * 0.2, 0.1, 0.02, 0.02,
                    STEEL)
        swivel(x + 0.78, 2.65, color('seat', '7c3c24', 0.5), 0, back=0.3)
        typewriter(x + 0.62, 1.7, 0.75, color('machine', [
            '3c6c70', 'a84830', '4c4c50'][i]))
        papers(x + 1.05, 1.65, 0.75, 14)
        box(x + 0.08, 1.75, 0.75, 0.2, 0.2, 0.06, BLACK, 0.02)
        bar((x + 0.04, 1.85, 0.85), (x + 0.32, 1.85, 0.85), 0.025, BLACK)
        room.place(x + 0.78, 2.6, 'front', 0, 0.75)
    plant(2.85, 3.6, 0, 1.1, color('pot', 'a85c34'))
    room.strips(w, 2.0, 40)
    room.place(7.75, 1.4, 'hold', -1)
    fill(w / 2, 0, w, 22, 'ffe0a8')


# A partner's room with a fire, dark wood and leather
def chambers(w):
    red = color('mahogany', '4c2016', 0.3)
    green = textured('club green', '1f3c2e', '284a38', 0.85, 2)
    leather = textured('oxblood', '5c1c18', '702620', 0.35, 7)
    room.shell(w, green, PARQUET)
    n = 11
    for i in range(n):
        x = 0.12 + i * (w - 0.2) / n
        box(x, DEEP - 0.07, 0, (w - 0.2) / n - 0.05, 0.04, 1.0, red, 0.006)
        box(x + 0.09, DEEP - 0.09, 0.16, (w - 0.2) / n - 0.23, 0.03, 0.66,
            red, 0.012)
    box(0, DEEP - 0.12, 1.0, w, 0.1, 0.06, red, 0.01)
    box(0, DEEP - 0.16, HIGH - 0.16, w, 0.14, 0.16, red, 0.03)
    room.books(0.2, 2.1, 7, wood=red)
    fireplace(3.15, 1.7, textured('dark marble', '2c2a2c', '5c5450', 0.15, 3))
    picture(3.4, 1.4, 1.2, 1.25, '6c4a2c', 'c8a058')
    for a in (3.02, 5.0):
        round_(a, DEEP - 0.12, 1.85, 0.06, 0.16, light('shade', 'ffdca8', 3),
               0.09)
        lamp(a, DEEP - 0.3, 1.85, 9, wide=0.2)
    room.books(5.75, 2.1, 7, wood=red)
    room.rug(1.6, 0.8, 5.2, 2.2, '6c2024', '94402c')
    box(4.95, 1.55, 0, 2.1, 0.85, 0.72, red, 0.015)
    for a in (0.08, 0.76, 1.44):
        box(5.0 + a, 1.535, 0.1, 0.52, 0.03, 0.52, red, 0.012)
    box(4.88, 1.48, 0.72, 2.24, 0.98, 0.06, red, 0.015)
    box(5.35, 1.6, 0.782, 1.3, 0.6, 0.006, color('desk leather', '1f4c38'))
    bankers_lamp(5.3, 1.95, 0.785, 12)
    papers(6.05, 1.65, 0.79, 5)
    globe(6.85, 1.95, 0.785, 0.15)
    swivel(6.0, 2.85, leather, 0, back=0.75)
    room.place(6.0, 2.8, 'front', 0, 0.78)
    chesterfield(1.1, 1.75, 2.0, leather)
    room.place(2.1, 1.85, 'front', 0)
    room.round_table(3.6, 1.5, 0.3, red, 0.5)
    for a in (0, 0.13):
        round_(3.54 + a, 1.45, 0.5, 0.03, 0.09, GLASS)
    room.place(4.2, 2.5, 'stand', 1)
    room.spots(w, 2.7, 24)
    fill(w / 2, 0, w, 20, 'ffd8a0')


# White, glass and air: one long table, and a room of glass to meet in
def glass_box(w):
    white = color('bright', 'f2f2f0', 0.5)
    room.shell(w, white, color('poured', 'c4c6c8', 0.12))
    tall_window(0.25, 4.3, 4, STEEL, 0.08, 2.9)
    line = light('line', 'f4f8ff', 7)
    box(0.4, 1.9, HIGH - 0.03, 4.0, 0.06, 0.03, line)
    lamp(2.4, 1.95, HIGH - 0.08, 90, 'f4f8ff', 3.8, 0.2)
    # the table grows out of the floor
    box(0.7, 1.5, 0.71, 3.5, 1.0, 0.05, white, 0.02)
    box(0.7, 1.5, 0, 0.05, 1.0, 0.74, white, 0.01)
    box(4.15, 1.5, 0, 0.05, 1.0, 0.74, white, 0.01)
    for i in range(3):
        x = 1.3 + i * 1.12
        box(x - 0.42, 2.0, 0.92, 0.84, 0.025, 0.36, STEEL, 0.01)
        bar((x, 2.03, 0.76), (x, 2.03, 0.95), 0.015, STEEL)
        swivel(x, 2.85, cloth('d8dadc'), 0, back=0.6)
        room.place(x, 2.8, 'front', 0, 0.74)
    # the glass room
    rim = STEEL
    for x in (4.9, 7.8):
        box(x, 1.1, 0, 0.04, 0.04, HIGH, rim)
    box(4.9, 1.1, HIGH - 0.05, 2.94, 0.04, 0.05, rim)
    box(4.9, 1.1, 0, 2.94, 0.04, 0.04, rim)
    box(4.92, 1.11, 0.04, 2.9, 0.015, HIGH - 0.1, GLASS)
    box(4.9, 1.1, 0, 0.02, 3.0, HIGH, GLASS)
    box(5.0, DEEP - 0.06, 0, 2.85, 0.03, HIGH, color('deep blue', '1c4c8c',
                                                     0.8))
    room.screen(5.6, DEEP - 0.12, 1.25, 1.7, 0.95)
    for i in range(5):
        box(5.8 + i * 0.27, DEEP - 0.14, 1.36, 0.17, 0.01, 0.12 + 0.12 * i,
            light('bar', 'f4f8ff', 2))
    round_(6.4, 2.45, 0.7, 0.85, 0.04, white, sides=48)
    round_(6.4, 2.45, 0, 0.09, 0.7, STEEL)
    for a in (-1.1, 1.1):
        swivel(6.4 + a, 2.45, cloth('e87038'), 90 if a < 0 else -90, back=0.4)
        room.place(6.4 + a, 2.42, 'sit', 1 if a < 0 else -1)
    ring_light = light('ring', 'fff4e0', 6)
    for i in range(32):
        a, b = i * math.pi / 16, (i + 1) * math.pi / 16
        bar((6.4 + 0.6 * math.cos(a), 2.4 + 0.6 * math.sin(a), 2.45),
            (6.4 + 0.6 * math.cos(b), 2.4 + 0.6 * math.sin(b), 2.45), 0.02,
            ring_light)
    lamp(6.4, 2.4, 2.38, 46, 'fff4e0', 0.9)
    plant(4.62, 3.6, 0, 1.9, white)
    room.place(4.55, 0.7, 'talk', -1)
    fill(w / 2, 0, w, 18, 'f4f6ff')


# The nineties: gray booths, beige computers, a cooler for the talk
def cubicles(w):
    gray = cloth('8c94a4', '98a0b0')
    beige = color('beige', 'cfc4a4', 0.6)
    room.shell(w, textured('booth wall', 'c4c4bc', 'cecec6', 0.9, 2),
               textured('booth carpet', '4c5464', '5a6272', 0.98, 90,
                        bump=0.6))
    # a ceiling of plates with tubes of light
    for i in range(int(w / 0.6) + 1):
        box(i * 0.6, 0.02, HIGH - 0.03, 0.02, DEEP, 0.03, WHITE)
    window(5.75, 1.0, 1.9, 1.6)
    blinds(5.7, 0.95, 2.0, 1.65)
    for i in range(4):
        x = 0.25 + i * 1.72
        for z, high, d in ((0, 1.32, 0.05),):
            box(x, 1.35, z, 0.05, 1.8, high, gray, 0.01)
            if i < 3:
                box(x, 3.1, z, 1.72, d, high, gray, 0.01)
        box(x, 1.33, 1.32, 0.05, 1.85, 0.03, WHITE, 0.005)
        box(x, 3.08, 1.32, 1.72, 0.09, 0.03, WHITE, 0.005)
        if i == 3:
            break
        box(x + 0.05, 2.35, 0.7, 1.67, 0.75, 0.04, beige, 0.01)
        side = 1 if i % 2 else -1
        sx = x + (0.45 if side < 0 else 1.25)
        tube_screen(sx, 2.62, 0.74, beige)
        box(sx - 0.17, 2.6, 0.86, 0.34, 0.012, 0.26, light(
            'old screen', '58c088', 1.4), 0.02)
        box(sx - 0.22, 2.4, 0.745, 0.44, 0.15, 0.025, beige, 0.004)
        swivel(x + 0.86, 1.8, cloth('3c4860'), 180)
        room.place(x + 0.86, 1.85, 'back', 2)
        for j in range(4):
            box(x + 0.2 + 0.36 * j, 3.06, 1.0 + 0.09 * (j % 2), 0.17, 0.02,
                0.17, color('memo', ['f0d060', 'f0a0b0', 'f4f4f0',
                                     'a0d0e8'][(i + j) % 4], 0.9))
        round_(x + (1.3 if side < 0 else 0.4), 2.65, 0.74, 0.04, 0.1,
               [RED, WHITE, YELLOW][i])
    box(5.41, 1.35, 0, 0.05, 1.8, 1.32, gray, 0.01)
    water_cooler(6.2, 3.5)
    box(6.9, 3.35, 0, 0.8, 0.7, 0.95, beige, 0.03)
    box(6.95, 3.4, 0.95, 0.7, 0.6, 0.12, color('copier', '6c6a64'), 0.02)
    papers(7.15, 3.45, 1.07, 6)
    plant(5.72, 3.7, 0, 1.3, color('pot', '8c6c50'))
    room.place(5.9, 2.4, 'hold', 1)
    room.place(6.7, 2.4, 'talk', -1)
    room.strips(w, 2.0, 46)
    fill(w / 2, 0, w, 26, 'f4f4f0')


# A wall of screens, desks in two rows, one above the other
def trading_floor(w):
    room.shell(w, color('night wall', '161c28', 0.9), textured(
        'night carpet', '20283a', '28324a', 0.98, 90, bump=0.6))
    box(0.3, DEEP - 0.1, 1.3, w - 0.6, 0.06, 1.17, BLACK, 0.01)
    up, down = light('up', '40e890', 3.4), light('down', 'ff5048', 3.4)
    for i in range(5):
        x = 0.4 + i * 1.46
        box(x, DEEP - 0.12, 1.56, 1.4, 0.02, 0.86, light(
            'board', '14305c', 1.0), 0.01)
        value = random.uniform(0.3, 0.6)
        for j in range(16):
            new = min(0.7, max(0.08, value + random.uniform(-0.13, 0.15)))
            box(x + 0.08 + j * 0.079, DEEP - 0.135, 1.6
                + min(value, new), 0.05, 0.01, abs(new - value) + 0.03,
                up if new > value else down)
            value = new
    # the band of prices
    box(0.3, DEEP - 0.13, 1.33, w - 0.6, 0.02, 0.2, BLACK)
    for i in range(19):
        words(random.choice(['+1.2', '-0.4', '+0.7', '+3.1', '-2.0']),
              0.6 + i * 0.39, DEEP - 0.14, 1.37, 0.13,
              [up, down][i % 3 == 1])
    box(0.1, 2.35, 0, w - 0.2, 1.75, 0.42, color('step', '2c3448', 0.7),
        0.01)
    box(0.1, 2.33, 0.36, w - 0.2, 0.02, 0.03, light('edge', '3c80f0', 4))
    glow = light('monitor glow', '3c78c8', 1.0)
    for row, (y, z, n) in enumerate(((2.55, 0.42, 4), (1.0, 0, 4))):
        for i in range(n):
            x = 0.55 + i * 1.85 + 0.35 * (row == 0)
            if x > w - 1.6:
                continue
            box(x, y, z + 0.7, 1.5, 0.65, 0.04, color('trade desk', '3c4458',
                                                     0.4), 0.01)
            box(x + 0.03, y + 0.04, z, 1.44, 0.03, 0.7, color(
                'trade desk', '3c4458', 0.4))
            for j in range(3):
                screen_back(x + 0.27 + j * 0.48, y + 0.2, z + 0.74, 0.44)
                box(x + 0.09 + j * 0.48, y + 0.19, z + 1.12, 0.06, 0.01,
                    0.012, glow)
            room.place(x + 0.75, y + 1.0, 'front', 0, z + 0.74, seat=z)
    for i in range(4):
        x = 1 + i * 2
        round_(x, 2.0, HIGH - 0.1, 0.09, 0.1, BLACK)
        lamp(x, 1.7, HIGH - 0.12, 26, 'dce8ff', 0.3)
    fill(w / 2, 0, w, 20, 'b8ccff')


# Drawing tables below a roof of beams, models of buildings
def architects(w):
    beam = textured('old beam', '7c5a38', '94704a', 0.7, 3, (1, 10, 10), 0.3)
    white = textured('lime', 'd8d4ca', 'e4e0d6', 0.95, 4, bump=0.4)
    room.shell(w, white, textured('planks', 'a08058', 'b8966c', 0.6, 3,
                                  (1, 9, 9), 0.2))
    for x in (0.1, 2.68, 5.28, 7.72):
        box(x, 3.7, 0, 0.18, 0.18, HIGH, beam, 0.01)
        if x < 7:
            bar((x + 0.1, 3.75, 2.2), (x + 0.85, 3.75, HIGH), 0.07, beam)
            bar((x + 2.55, 3.75, 2.2), (x + 1.8, 3.75, HIGH), 0.07, beam)
    box(0, 3.65, HIGH - 0.24, w, 0.22, 0.24, beam, 0.01)
    # a wide window in small squares
    tall_window(0.45, 2.1, 4, BLACK, 0.9, 1.7, 3)
    # plans on the wall
    box(3.0, DEEP - 0.06, 0.95, 2.1, 0.02, 1.35, color('cork', 'b08a5c',
                                                       0.95))
    for i in range(4):
        o = box(3.1 + i * 0.5, DEEP - 0.08, 1.05 + 0.32 * (i % 2), 0.44, 0.01,
                0.75, color('sheet', ['f4f2ea', '3c68a0'][i % 2], 0.9))
        for j in range(4):
            box(3.16 + i * 0.5, DEEP - 0.09, 1.15 + 0.32 * (i % 2) + j * 0.13,
                0.3 - 0.05 * j, 0.01, 0.012,
                [BLACK, WHITE][i % 2])
    for i in range(3):
        x = 0.8 + i * 1.75
        # a table that leans
        top = box(0, 0, 0, 1.3, 0.95, 0.035, WHITE, 0.006)
        top.location = (x, 1.55, 0.82)
        top.rotation_euler = (math.radians(24), 0, 0)
        plan = box(0, 0, 0, 0.9, 0.62, 0.006, color('sheet', [
            'f4f2ea', '3c68a0', 'e8e0c8'][i], 0.9))
        plan.location = (x + 0.2, 1.67, 0.92)
        plan.rotation_euler = (math.radians(24), 0, 0)
        for a in (0.12, 1.15):
            bar((x + a, 1.65, 0), (x + a, 2.15, 1.0), 0.022, beam)
            bar((x + a, 2.35, 0), (x + a, 1.95, 0.95), 0.022, beam)
        bar((x + 0.12, 2.0, 0.4), (x + 1.15, 2.0, 0.4), 0.018, beam)
        # its lamp on an arm
        bar((x + 1.2, 2.35, 1.2), (x + 1.35, 2.2, 1.65), 0.012, RED)
        bar((x + 1.35, 2.2, 1.65), (x + 0.95, 1.95, 1.85), 0.012, RED)
        round_(x + 0.92, 1.93, 1.72, 0.12, 0.13, RED, 0.04)
        lamp(x + 0.92, 1.93, 1.7, 11, wide=0.2)
        round_(x + 0.62, 2.85, 0.62, 0.18, 0.05, beam)
        round_(x + 0.62, 2.85, 0, 0.03, 0.62, BLACK)
        room.place(x + 0.62, 2.75, 'stand', 0, 1.2)
    # the models
    room.table(6.05, 1.9, 1.6, 1.3, OAK, 0.85)
    pale = color('card', 'ece6d8', 0.9)
    box(6.12, 1.97, 0.85, 1.46, 1.16, 0.03, color('model green', '8cb070',
                                                  0.95))
    for a, b, h, c in ((0.15, 0.2, 0.62, 0), (0.42, 0.15, 0.35, 0),
                       (0.75, 0.3, 0.95, 1), (1.08, 0.2, 0.5, 0),
                       (0.3, 0.65, 0.8, 0), (0.95, 0.75, 0.42, 0)):
        box(6.12 + a, 1.97 + b, 0.88, 0.2, 0.2, h, [pale, YELLOW][c], 0.003)
        for r in range(int(h / 0.1)):
            box(6.115 + a, 1.965 + b, 0.94 + r * 0.1, 0.21, 0.21, 0.01, WHITE)
    room.place(7.55, 1.3, 'talk', -1)
    # rolls of paper
    round_(5.72, 3.5, 0, 0.17, 0.42, beam)
    for i in range(7):
        a = i * 0.9
        bar((5.72 + 0.07 * math.cos(a), 3.5 + 0.07 * math.sin(a), 0.1),
            (5.72 + 0.17 * math.cos(a), 3.5 + 0.12 * math.sin(a), 0.98),
            0.028, WHITE)
    for x in (1.45, 3.2, 4.95, 6.85):
        pendant(x, 2.1, 2.25, 26, color('enamel', '2c4c44'))
    fill(w / 2, 0, w, 26)


# Plants on the walls, wood, and chairs that hang
def greenhouse(w):
    pale = textured('birch', 'd0b48c', 'e0c8a0', 0.5, 3, (1, 12, 12), 0.1)
    room.shell(w, textured('sand wall', 'd8ccb4', 'e2d8c2', 0.95, 2), pale)
    green_wall(0.1, 0.9, 2.5, 2.15)
    box(0.1, DEEP - 0.35, 0.55, 2.5, 0.3, 0.35, pale, 0.02)
    tall_window(2.95, 2.5, 2, pale, 0.35, 2.4)
    green_wall(5.75, 0.05, 2.15, 3.0)
    words('grow', 6.85, DEEP - 0.24, 1.72, 0.62, light(
        'sign fff4d8', 'fff4d8', 6))
    # a table from one tree, with a tree in the middle
    box(0.8, 1.55, 0.7, 3.3, 1.05, 0.08, textured(
        'slab', 'a87848', 'c89864', 0.45, 2.4, (1, 7, 7), 0.2), 0.03)
    for a in (1.05, 3.65):
        bar((a, 1.7, 0), (a + 0.2, 2.0, 0.7), 0.03, BLACK)
        bar((a + 0.25, 2.5, 0), (a + 0.05, 2.1, 0.7), 0.03, BLACK)
    round_(2.45, 2.15, 0, 0.09, 2.2, textured('bark', '5c4028', '745438', 0.95,
                                              12, bump=0.8), 0.05)
    for i in range(90):
        a, b = random.uniform(0, 6.28), random.uniform(0, 1)
        r = 0.62 * math.sqrt(random.random())
        leaf = ball(2.45 + r * math.cos(a), 2.15 + 0.5 * r * math.sin(a),
                    2.05 + b * 0.75 * (1 - r), 0.11, LEAF)
        leaf.scale = (1, 0.6, 0.3)
        leaf.rotation_euler = (a, b, a)
    for x in (1.35, 3.5):
        swivel(x, 2.95, cloth('d8c8a4'), 0, back=0.4)
        screen_back(x, 2.15, 0.78, 0.46, STEEL)
        room.place(x, 2.9, 'front', 0, 0.78)
    # hanging chairs
    for x in (5.0, 6.9):
        bar((x, 2.3, 1.85), (x, 2.3, HIGH), 0.012, BLACK)
        for i in range(9):
            a = math.pi * i / 8
            bar((x - 0.45 * math.cos(a), 2.3, 1.15 + 0.7 * math.sin(a)),
                (x - 0.3 * math.cos(a), 2.6, 0.5 + 0.1 * math.sin(a)), 0.014,
                pale)
        for i in range(14):
            a, b = i * math.pi / 13, (i + 1) * math.pi / 13
            if i < 13:
                bar((x - 0.45 * math.cos(a), 2.3, 1.15 + 0.7 * math.sin(a)),
                    (x - 0.45 * math.cos(b), 2.3, 1.15 + 0.7 * math.sin(b)),
                    0.03, pale)
                bar((x - 0.45 * math.cos(a), 2.3, 1.15 - 0.65 * math.sin(a)),
                    (x - 0.45 * math.cos(b), 2.3, 1.15 - 0.65 * math.sin(b)),
                    0.03, pale)
        ball(x, 2.4, 0.64, 0.36, cloth('ece4d0'), 0.35)
    room.place(5.0, 2.3, 'front', 0, seat=0.18)
    round_(5.95, 1.8, 0, 0.28, 0.42, pale)
    round_(5.95, 1.8, 0.42, 0.05, 0.1, WHITE)
    for x, h in ((4.5, 1.7), (7.6, 1.5), (0.4, 1.2)):
        plant(x, 1.9 if x > 7 else 3.4, 0, h, color('clay', 'b8704c', 0.9))
    for i in range(6):
        x = 0.7 + i * 1.32
        round_(x, 2.0, 2.72, 0.17, 0.16, color('basket', 'c8a068', 0.9), 0.08)
        bar((x, 2, 2.85), (x, 2, HIGH), 0.006, BLACK)
        lamp(x, 2, 2.7, 24, wide=0.3)
    room.place(7.2, 1.1, 'hold', -1)
    fill(w / 2, 0, w, 26)


# They make games: dark, with lines of colored light
def game_studio(w):
    dark = color('studio dark', '191622', 0.85)
    room.shell(w, dark, textured('rubber', '22202a', '2c2a36', 0.6, 40))
    # soft plates on the wall
    for i in range(7):
        for j in range(3):
            c = ['2c2440', '3a2c5a', '241e34'][(i * 2 + j) % 3]
            box(0.25 + i * 0.42, DEEP - 0.1, 1.45 + j * 0.42, 0.4, 0.06, 0.4,
                cloth(c), 0.02)
    neon([(0.15, 1.36), (3.35, 1.36), (3.7, 1.75), (3.7, 2.85), (5.2, 2.85),
          (5.55, 2.5), (5.55, 1.36), (7.85, 1.36)], DEEP - 0.1, 'ff3ca0', 9)
    neon([(0.15, 1.28), (3.4, 1.28), (3.78, 1.7), (3.78, 2.77), (5.15, 2.77),
          (5.47, 2.45), (5.47, 1.28), (7.85, 1.28)], DEEP - 0.1, '30c8ff', 9)
    words('LEVEL UP', 4.63, DEEP - 0.1, 2.15, 0.33, light(
        'sign f8f060', 'f8f060', 8))
    # shelves with figures
    for r in range(3):
        box(5.8, DEEP - 0.3, 1.55 + r * 0.45, 1.95, 0.26, 0.03, BLACK)
        box(5.8, DEEP - 0.3, 1.545 + r * 0.45, 1.95, 0.02, 0.008, light(
            'shelf line', '9040ff', 7))
        for i in range(6):
            c = ['f0c040', '40c0a0', 'e85050', '5080f0', 'f080c0',
                 'e8e8e8'][(i + r * 2) % 6]
            x = 5.97 + i * 0.32
            round_(x, DEEP - 0.18, 1.58 + r * 0.45, 0.07, 0.16, color(
                'toy', c), 0.04)
            ball(x, DEEP - 0.18, 1.79 + r * 0.45, 0.065, color('toy', c))
    for i in range(3):
        x = 0.55 + i * 1.75
        glow = ['ff3ca0', '30c8ff', '9040ff'][i]
        box(x, 1.6, 0.7, 1.55, 0.75, 0.05, BLACK, 0.01)
        box(x, 1.59, 0.71, 1.55, 0.01, 0.02, light('edge ' + glow, glow, 9))
        for a in (0.08, 1.4):
            box(x + a, 1.7, 0, 0.07, 0.5, 0.7, BLACK, 0.01)
        o = box(x + 0.2, 1.95, 0.9, 1.15, 0.03, 0.4, BLACK, 0.01)
        box(x + 0.72, 1.98, 0.75, 0.08, 0.04, 0.2, BLACK)
        lamp(x + 0.78, 2.2, 0.95, 9, glow, 0.9, 0.3, down=False)
        # the box with the light in it
        box(x + 1.0, 1.7, 0.1, 0.25, 0.5, 0.52, BLACK, 0.01)
        ring(x + 1.125, 1.69, 0.35, 0.09, light('edge ' + glow, glow, 9),
             0.008)
        swivel(x + 0.72, 2.8, color('racer', ['c02c60', '2068a0',
                                              '6030b0'][i], 0.5), 0, back=0.85)
        room.place(x + 0.72, 2.75, 'front', 0, 0.75)
    arcade(6.35, 2.35, 'c83c50')
    arcade(7.25, 2.35, '2c60b8')
    room.place(6.3, 1.55, 'back', 2)
    lamp(6.8, 1.9, 2.4, 24, 'c090ff', 0.6)
    for x, c in ((1.5, 'ff70c0'), (3.6, '70c8ff'), (5.4, 'b080ff')):
        lamp(x, 2.4, HIGH - 0.1, 44, c, 0.8)
    fill(w / 2, 0, w, 22, 'c0b0ff')


# One man, one desk, and a case that never closed: an old detective agency
def agency(w):
    dark = textured('smoke wall', '6c5c44', '7c6a50', 0.95, 2)
    wood = textured('old desk', '4a2f1c', '644026', 0.45, 3, (1, 12, 12), 0.2)
    room.shell(w, dark, textured('worn floor', '5c4028', '745236', 0.7, 3,
                                 (1, 9, 9), 0.3))
    for i in range(18):
        box(0.1 + i * w / 18, DEEP - 0.06, 0, w / 18 - 0.03, 0.04, 1.1, wood,
            0.005)
    box(0, DEEP - 0.1, 1.1, w, 0.08, 0.05, wood, 0.005)
    # the door with the name on its glass
    box(0.35, DEEP - 0.12, 0, 1.15, 0.1, 2.35, wood, 0.01)
    box(0.52, DEEP - 0.135, 1.05, 0.81, 0.02, 1.1, light(
        'frosted', 'f0dca0', 1.1))
    words('PRIVATE', 0.925, DEEP - 0.15, 1.72, 0.15, BLACK)
    words('INVESTIGATOR', 0.925, DEEP - 0.15, 1.52, 0.095, BLACK)
    ball(1.4, DEEP - 0.17, 1.0, 0.035, BRASS)
    # a coat and a hat
    bar((2.05, 3.6, 0), (2.05, 3.6, 1.95), 0.022, wood)
    for a in (-0.18, 0.18):
        bar((2.05, 3.6, 1.7), (2.05 + a, 3.55, 1.88), 0.014, wood)
    box(1.86, 3.5, 0.75, 0.36, 0.16, 0.98, cloth('a88c5c', 'b89a68'), 0.07)
    round_(2.05, 3.6, 1.93, 0.2, 0.02, cloth('4c4034'))
    round_(2.05, 3.6, 1.94, 0.12, 0.13, cloth('4c4034'), 0.1)
    # light through the blinds
    window(3.0, 1.15, 2.3, 1.5)
    blinds(2.95, 1.1, 2.4, 1.58, color('blind', 'c8b484'))
    # what hangs together: photographs and red string
    box(5.7, DEEP - 0.07, 1.25, 2.05, 0.03, 1.35, color('cork', 'a07c50',
                                                        0.95))
    pins = [(5.95, 2.3), (6.6, 2.4), (7.4, 2.2), (6.1, 1.65), (6.85, 1.8),
            (7.45, 1.55)]
    for i, (x, z) in enumerate(pins):
        box(x - 0.12, DEEP - 0.09, z - 0.22, 0.24, 0.01, 0.26, color(
            'photo', ['e8dcc0', 'd0d0c8', '8c8478'][i % 3], 0.8))
        box(x - 0.09, DEEP - 0.095, z - 0.15, 0.18, 0.01, 0.16, color(
            'photo dark', ['5c5448', '4c5058'][i % 2], 0.8))
    for a, b in ((0, 1), (1, 2), (0, 3), (1, 4), (4, 5), (3, 4), (2, 5)):
        bar((pins[a][0], DEEP - 0.11, pins[a][1]), (pins[b][0], DEEP - 0.11,
                                                    pins[b][1]), 0.006, RED)
    files(5.75, 2, color('green steel', '4c5c4c'), 3)
    # the safe
    box(6.95, 3.35, 0, 0.75, 0.7, 0.95, color('safe', '2c3430', 0.4), 0.03)
    ring(7.32, 3.32, 0.55, 0.12, BRASS, 0.016)
    round_(7.32, 3.36, 0.52, 0.05, 0.05, BRASS, turn=(math.radians(90), 0, 0))
    room.rug(2.4, 0.9, 3.9, 1.9, '5c2c28', '7c4434')
    # the desk
    box(3.2, 1.5, 0, 0.55, 0.85, 0.72, wood, 0.01)
    box(4.75, 1.5, 0, 0.55, 0.85, 0.72, wood, 0.01)
    box(3.1, 1.42, 0.72, 2.3, 1.0, 0.06, wood, 0.012)
    bankers_lamp(3.45, 1.95, 0.78, 20)
    box(4.7, 1.8, 0.78, 0.22, 0.2, 0.09, BLACK, 0.03)
    bar((4.64, 1.9, 0.92), (4.98, 1.9, 0.92), 0.028, BLACK)
    typewriter(5.12, 1.65, 0.78, BLACK)
    papers(3.85, 1.6, 0.78, 6)
    round_(4.45, 1.7, 0.78, 0.035, 0.24, glass('whisky', (0.85, 0.5, 0.15),
                                              0.75))
    swivel(4.25, 2.85, color('green leather', '2c4034', 0.4), 0, back=0.6)
    room.place(4.25, 2.8, 'front', 0, 0.78)
    chair(1.9, 1.7, 0, wood, 90)
    room.place(1.95, 1.7, 'sit', 1)
    ceiling_fan(4.3)
    lamp(6.7, 2.6, HIGH - 0.1, 30, 'ffc880', 0.4)
    lamp(1.0, 2.6, HIGH - 0.1, 22, 'ffc880', 0.4)
    room.place(6.5, 1.6, 'stand', 1)
    fill(w / 2, 0, w, 15, 'ffd090')


NEW_OFFICES = [campus, typing_pool, chambers, glass_box, cubicles,
               trading_floor, architects, greenhouse, game_studio, agency]


def new_office(w, k):
    NEW_OFFICES[k](w)
