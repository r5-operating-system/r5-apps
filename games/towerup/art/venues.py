# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Places to eat, drink, live and sleep in TowerUp, each with its own plan,
# furniture and light. `room` is the module rooms.py.

import math
import random

import offices
import parts
from parts import *  # noqa: F401,F403
from offices import (arcade, beanbag, blinds, ceiling_fan, chesterfield,
                     cloth, color, fireplace, neon, swivel, tall_window)

room = None
UP = (math.radians(90), 0, 0)


# #pragma mark - furniture


def disc(x, z, r, mat, y=DEEP - 0.1, deep=0.04):
    round_(x, y, z - deep / 2, r, deep, mat, sides=48, turn=UP)


def half(x, y, z, r, mat, flat=1.0):
    ball(x, y, z, r, mat, flat)


# Two benches and a table between them, seen from their side
def booth(x, mat, top=WHITE, y=1.6, wide=1.9, high=1.12, people=True):
    for a, side in ((0, 1), (wide - 0.55, -1)):
        box(x + a, y, 0, 0.55, 1.25, 0.44, mat, 0.04)
        b = x + a + (0 if side > 0 else 0.41)
        box(b, y, 0.4, 0.14, 1.25, high - 0.4, mat, 0.05)
        if people:
            room.place(x + a + (0.32 if side > 0 else 0.23), y + 0.55, 'sit',
                       side)
    box(x + wide / 2 - 0.36, y + 0.08, 0.72, 0.72, 1.05, 0.05, top, 0.015)
    round_(x + wide / 2, y + 0.6, 0, 0.04, 0.72, STEEL)
    round_(x + wide / 2, y + 0.6, 0, 0.22, 0.02, STEEL)


def stool(x, y, mat, high=0.72, ring_mat=STEEL):
    round_(x, y, high, 0.18, 0.08, mat)
    round_(x, y, high + 0.01, 0.185, 0.03, ring_mat)
    round_(x, y, 0, 0.03, high, STEEL)
    round_(x, y, 0, 0.19, 0.025, STEEL)


# A tall screen on which one orders
def kiosk(x, y, value):
    m = color('kiosk', value, 0.3)
    box(x - 0.26, y, 0, 0.52, 0.16, 1.85, m, 0.04)
    box(x - 0.21, y - 0.012, 0.85, 0.42, 0.02, 0.9, light(
        'kiosk screen', 'fff0d8', 1.4), 0.01)
    for r in range(3):
        for i in range(2):
            box(x - 0.17 + i * 0.18, y - 0.02, 0.95 + r * 0.25, 0.15, 0.01,
                0.2, light('kiosk %d' % ((r + i) % 3), [
                    'e88030', 'c84030', '60a040'][(r + i) % 3], 1.2))


# Menus with light behind them
def boards(x, z, n, w, h, back, draw=None, y=DEEP - 0.12):
    for i in range(n):
        a = x + i * (w + 0.05)
        box(a, y, z, w, 0.05, h, BLACK, 0.01)
        box(a + 0.03, y - 0.01, z + 0.03, w - 0.06, 0.01, h - 0.06, light(
            'menu ' + back, back, 1.1))
        if draw:
            draw(a + w * 0.3, z + h * 0.5, y - 0.09)
        for r in range(4):
            box(a + w * 0.58, y - 0.02, z + 0.09 + r * (h - 0.12) / 4,
                w * (0.32 - 0.05 * (r % 2)), 0.01, 0.025, WHITE)


def burger(x, z, r, y):
    bun = textured('bun', 'c87c30', 'dc9440', 0.45, 6)
    green, meat = color('salad', '58a038', 0.6), color('meat', '5a2c1a', 0.7)
    form = ball(x, y, z + r * 0.18, r, bun, 0.62)
    form.scale = (1, 0.5, 0.62)
    box(x - r, y - r * 0.55, z - r * 0.12, 2 * r, r, r * 0.3, meat, r * 0.12)
    box(x - r * 1.08, y - r * 0.6, z + r * 0.12, 2.16 * r, r, r * 0.1, green,
        r * 0.04)
    box(x - r * 1.02, y - r * 0.62, z - r * 0.02, 2.04 * r, r, r * 0.09,
        color('cheese', 'f8b820'), r * 0.03)
    box(x - r * 0.98, y - r * 0.55, z - r * 0.46, 1.96 * r, r, r * 0.32, bun,
        r * 0.13)
    for i in range(12):
        a = random.uniform(-0.7, 0.7)
        s = ball(x + a * r, y - r * random.uniform(0.3, 0.46), z + r * (
            0.72 - 0.4 * a * a), r * 0.045, WHITE)
        s.scale = (1, 1, 1.5)


def drumstick(x, z, r, y):
    crust = textured('crust', 'b8641c', 'd88830', 0.7, 22, bump=1.0)
    o = ball(x, y, z + r * 0.2, r * 0.72, crust)
    o.scale = (0.85, 0.7, 1.15)
    bar((x, y, z - r * 0.4), (x + r * 0.12, y, z - r * 1.05), r * 0.12, WHITE)
    for a in (-0.1, 0.12):
        ball(x + r * (0.12 + a), y, z - r * 1.08, r * 0.15, WHITE)


# A cock that everyone knows from far away: body, tail, comb
def rooster(x, z, s, y):
    white, red = color('cock', 'f6f2e8', 0.6), color('comb', 'd8302c', 0.5)
    o = ball(x, y, z, 0.42 * s, white)
    o.scale = (1.1, 0.35, 0.85)
    o = ball(x - 0.34 * s, y, z + 0.4 * s, 0.22 * s, white)
    o.scale = (1, 0.4, 1.15)
    o = ball(x - 0.22 * s, y, z + 0.2 * s, 0.26 * s, white)
    o.scale = (0.9, 0.35, 1.2)
    for i in range(3):
        ball(x - (0.43 - 0.1 * i) * s, y, z + (0.65 + 0.03 * (i == 1)) * s,
             0.085 * s, red)
    ball(x - 0.5 * s, y, z + 0.24 * s, 0.07 * s, red, 1.5)
    round_(x - 0.6 * s, y, z + 0.33 * s, 0.07 * s, 0.16 * s, YELLOW, 0.004,
           turn=(0, math.radians(-90), 0))
    ball(x - 0.4 * s, y - 0.09 * s, z + 0.45 * s, 0.035 * s, BLACK)
    for i, c in enumerate(('d8302c', 'f4b820', '2c78c0', 'f4b820')):
        a = math.radians(35 + i * 22)
        o = ball(x + 0.42 * s + 0.2 * s * math.cos(a), y, z + 0.1 * s
                 + 0.34 * s * math.sin(a), 0.26 * s, color('tail', c))
        o.scale = (0.32, 0.25, 1.1)
        o.rotation_euler = (0, math.radians(55 - i * 20), 0)
    o = ball(x + 0.08 * s, y - 0.1 * s, z - 0.02 * s, 0.24 * s, color(
        'wing', 'e8dcc4', 0.7))
    o.scale = (1.1, 0.3, 0.7)
    for a in (-0.1, 0.12):
        bar((x + a * s, y, z - 0.3 * s), (x + a * s, y, z - 0.58 * s),
            0.03 * s, YELLOW)
        bar((x + (a - 0.13) * s, y, z - 0.58 * s), (x + (a + 0.05) * s, y,
                                                   z - 0.58 * s), 0.025 * s,
            YELLOW)


def tray_stand(x, value, y=3.4):
    box(x, y, 0, 0.62, 0.6, 1.2, color('bin', value, 0.4), 0.03)
    box(x + 0.12, y - 0.012, 0.75, 0.38, 0.02, 0.2, BLACK, 0.01)
    for i in range(6):
        box(x + 0.06, y + 0.08, 1.2 + i * 0.022, 0.5, 0.42, 0.016, RED)


def staff_counter(xs):
    for x in xs:
        room.place(x, 3.2, 'stand', 0, 1.07, True)


# #pragma mark - fast food


# A large burger chain: screens to order on, a tube to climb through
def big_bun(w):
    red, cream = color('bun red', 'd03828', 0.35), color('bun cream',
                                                         'f4e8d0', 0.8)
    room.shell(w, cream, tiles('bun floor', 'd8d0c0', 'a89c88', 0.18, 0.6,
                               0.6))
    box(0.08, DEEP - 0.06, 0, w - 0.16, 0.04, 0.95, red, 0.004)
    # the counter, with the kitchen behind it
    box(0.3, DEEP - 0.09, 0.9, 5.0, 0.05, 0.72, STEEL)
    for i in range(2):
        box(0.5 + i * 2.5, 3.55, 0, 2.2, 0.55, 1.2, STEEL, 0.02)
    boards(0.4, 1.68, 4, 1.15, 0.68, 'a83020',
           lambda x, z, y: burger(x, z, 0.17, y))
    counter = room.counter
    counter(0.4, 4.7, red, WHITE)
    box(0.38, 2.27, 0.5, 4.74, 0.03, 0.14, YELLOW)
    for x in (1.2, 2.75, 4.3):
        box(x - 0.2, 2.4, 1.07, 0.4, 0.26, 0.26, BLACK, 0.02)
    staff_counter((1.9, 3.5))
    # the large sign
    disc(6.55, 1.75, 0.72, YELLOW)
    burger(6.55, 1.72, 0.46, DEEP - 0.35)
    words('BIG BUN', 8.55, DEEP - 0.12, 1.72, 0.52, light(
        'sign ffd040', 'ffd040', 6))
    for x in (5.95, 7.0):
        kiosk(x, 2.9, 'd03828')
    room.place(5.95, 1.95, 'back', 2)
    booth(7.6, red, color('table', 'f0e4cc', 0.3))
    room.table(9.8, 1.75, 0.8, 0.8, color('table', 'f0e4cc', 0.3))
    for a, s in ((9.55, 1), (10.85, -1)):
        chair(a, 2.15, 0, YELLOW, 90 if s > 0 else -90)
        room.place(a + 0.02 * s, 2.1, 'sit', s)
    # the corner to play in
    grid = color('net', '3c4c60')
    box(11.25, 1.35, 0, 2.6, 2.75, 0.3, color('pool', '2c78c0', 0.4), 0.05)
    balls = ['e8453c', '3c9ce0', 'f4c020', '48b058']
    for i in range(230):
        ball(random.uniform(11.42, 13.7), random.uniform(1.5, 3.9),
             random.uniform(0.3, 0.38), 0.085, color('play', balls[i % 4],
                                                     0.35))
    tube = color('tube', 'f4b820', 0.35)
    points = [(13.3, 3.1, 0.55), (13.3, 3.1, 1.5), (13.0, 3.1, 1.95),
              (12.4, 3.0, 2.05), (11.95, 2.8, 1.7), (11.7, 2.5, 1.0),
              (11.65, 2.2, 0.5)]
    for a, b in zip(points, points[1:]):
        bar(a, b, 0.3, tube)
        ball(*b, 0.3, tube)
    for a in points[1:-1]:
        o = ball(a[0], a[1] - 0.16, a[2], 0.17, glass(
            'port', (0.5, 0.8, 1.0), 0.5))
    for x in (11.3, 13.75):
        bar((x, 1.4, 0), (x, 1.4, 2.35), 0.035, grid)
    bar((11.3, 1.4, 2.35), (13.75, 1.4, 2.35), 0.035, grid)
    for i in range(1, 9):
        bar((11.3 + i * 0.272, 1.4, 1.0), (11.3 + i * 0.272, 1.4, 2.35),
            0.005, grid)
    room.spots(w, 1.9, 42)
    room.place(5.4, 1.2, 'hold', 1)
    fill(w / 2, 0, w, 30)


# Fried chicken: buckets as lamps, checks and a cock on the wall
def clucky(w):
    blue = color('cluck blue', '1c4c8c', 0.4)
    yellow = color('cluck yellow', 'f4bc28', 0.5)
    room.shell(w, color('cluck wall', 'f6eedc', 0.9), checked(
        'cluck floor', 'e8dcc0', '1c4c8c', 0.35))
    box(0.08, DEEP - 0.06, 0, w - 0.16, 0.04, 1.1, tiles(
        'cluck tile', 'f4bc28', 'c89018', 0.2, 0.3, 0.15, 0.01, True,
        'f8c840'))
    disc(6.8, 1.78, 0.78, yellow)
    disc(6.8, 1.78, 0.68, blue, DEEP - 0.12)
    rooster(6.85, 1.62, 0.92, DEEP - 0.3)
    words('CLUCKY', 9.15, DEEP - 0.12, 1.78, 0.55, light(
        'sign fff0c0', 'fff0c0', 6))
    words('crispy since today', 9.15, DEEP - 0.12, 1.5, 0.2, blue)
    boards(0.4, 1.7, 3, 1.5, 0.66, '1c4080',
           lambda x, z, y: drumstick(x, z, 0.24, y))
    # the glass case with chicken under red lamps
    room.counter(0.4, 4.9, yellow, STEEL)
    for i in range(6):
        box(0.42 + i * 0.82, 2.27, 0.05, 0.4, 0.03, 0.9, blue)
    box(1.6, 2.32, 1.07, 2.3, 0.55, 0.5, GLASS)
    crust = textured('crust', 'b8641c', 'd88830', 0.7, 22, bump=1.0)
    for i in range(34):
        o = ball(1.72 + (i % 17) * 0.128, 2.45 + 0.14 * (i // 17),
                 1.13 + 0.03 * (i % 2), 0.07, crust)
        o.scale = (1.2, 0.8, 0.8)
    box(1.6, 2.32, 1.57, 2.3, 0.55, 0.05, STEEL)
    lamp(2.75, 2.5, 1.55, 16, 'ff8040', 2.0, 0.2)
    box(0.7, 3.5, 0, 3.9, 0.6, 1.15, STEEL, 0.02)
    # buckets, full to the rim
    for x, y, z in ((0.85, 2.5, 1.07), (4.4, 2.5, 1.07), (4.75, 2.45, 1.07)):
        round_(x, y, z, 0.12, 0.24, WHITE, 0.16)
        round_(x, y, z + 0.07, 0.137, 0.08, blue, 0.15)
        for i in range(6):
            ball(x + 0.09 * math.cos(i), y + 0.09 * math.sin(i), z + 0.27,
                 0.06, crust)
    staff_counter((1.2, 4.3))
    booth(6.0, blue, yellow)
    booth(8.2, blue, yellow)
    booth(10.4, blue, yellow)
    for x in (6.95, 9.15, 11.35):
        bar((x, 2.2, 2.2), (x, 2.2, HIGH), 0.008, BLACK)
        round_(x, 2.2, 1.95, 0.2, 0.28, WHITE, 0.14)
        round_(x, 2.2, 2.03, 0.187, 0.09, blue, 0.168)
        lamp(x, 2.2, 1.93, 22, wide=0.3)
    tray_stand(12.9, '1c4c8c')
    room.place(12.6, 1.5, 'hold', -1)
    room.place(2.7, 1.5, 'back', 2)
    room.strips(w, 2.8, 34)
    fill(w / 2, 0, w, 28)


# Square burgers in a room as from 1975: colored glass, wood and green
def square_deal(w):
    wood = textured('diner wood', '6c4024', '88542f', 0.45, 3, (14, 14, 1),
                    0.12)
    green = color('deal green', '2c5c44', 0.5)
    room.shell(w, textured('deal wall', 'd8bc88', 'e0c898', 0.9, 2), tiles(
        'quarry', '9c5438', '6c3824', 0.35, 0.3, 0.3))
    for i in range(38):
        box(0.1 + i * w / 38, DEEP - 0.06, 0, w / 38 - 0.02, 0.04, 1.15, wood,
            0.004)
    box(0, DEEP - 0.1, 1.15, w, 0.08, 0.05, wood, 0.005)
    boards(0.45, 1.65, 3, 1.4, 0.7, '2c5c44',
           lambda x, z, y: square(x, z, 0.19, y))
    room.counter(0.4, 4.6, wood, OAK)
    for i in range(5):
        box(0.55 + i * 0.9, 2.27, 0.15, 0.78, 0.03, 0.72, green, 0.01)
    box(1.0, 3.5, 0, 3.3, 0.6, 1.2, STEEL, 0.02)
    lamp(2.6, 3.3, 2.0, 24, wide=2)
    staff_counter((1.5, 3.4))
    box(5.9, DEEP - 0.12, 1.5, 3.0, 0.08, 0.78, wood, 0.02)
    words('SQUARE DEAL', 7.4, DEEP - 0.15, 1.8, 0.36, light(
        'sign ffe8b0', 'ffe8b0', 5))
    words('burgers with corners', 7.4, DEEP - 0.15, 1.6, 0.17, YELLOW)
    # the bar with salad below a roof of its own
    box(5.55, 2.4, 0, 2.3, 0.95, 0.85, wood, 0.02)
    box(5.5, 2.35, 0.85, 2.4, 1.05, 0.05, OAK, 0.01)
    greens = ['58a038', 'd83c2c', 'f0c030', 'e87828', 'f0e8d0', '7c3c6c']
    for i in range(6):
        x = 5.62 + i * 0.38
        box(x, 2.5, 0.9, 0.34, 0.7, 0.05, STEEL, 0.01)
        for j in range(14):
            ball(x + random.uniform(0.05, 0.29), 2.55 + random.uniform(
                0, 0.6), 0.96, 0.045, color('salad bar', greens[i], 0.6))
    for x in (5.6, 7.8):
        bar((x, 2.85, 0.9), (x, 2.85, 1.5), 0.02, BRASS)
    box(5.5, 2.55, 1.48, 2.4, 0.65, 0.05, green, 0.01)
    booth(8.6, green, OAK)
    booth(10.8, green, OAK)
    for x in (9.55, 11.75):
        stained(x, 2.2, 1.78)
    # a sofa by the window, as at home
    window(12.15, 1.3, 1.5, 1.1)
    curtain(11.95, 1.2, 0.25, 1.3, cloth('b85c30'))
    curtain(13.6, 1.2, 0.25, 1.3, cloth('b85c30'))
    plant(13.4, 3.3, 0, 1.2, BRASS)
    room.place(6.6, 1.7, 'back', 2)
    room.place(5.2, 1.2, 'hold', -1)
    room.spots(w, 2.4, 40)
    fill(w / 2, 0, w, 24, 'ffd8a0')


def square(x, z, r, y):
    bun = textured('bun', 'c87c30', 'dc9440', 0.45, 6)
    box(x - r, y - r / 2, z + r * 0.2, 2 * r, r, r * 0.62, bun, r * 0.24)
    box(x - r * 1.18, y - r * 0.65, z - r * 0.08, r * 2.36, r, r * 0.24,
        color('meat', '5a2c1a', 0.7), 0.004)
    box(x - r * 1.08, y - r * 0.66, z + r * 0.13, r * 2.16, r, r * 0.1,
        color('cheese', 'f8b820'), 0.003)
    box(x - r, y - r / 2, z - r * 0.4, 2 * r, r, r * 0.32, bun, r * 0.1)


# A lamp of colored glass
def stained(x, y, z):
    bar((x, y, z + 0.28), (x, y, HIGH), 0.008, BRASS)
    values = ['d84828', 'f0b030', '3c8c50', 'f0e0b0']
    for i in range(12):
        a = i * math.pi / 6
        o = box(-0.08, -0.01, -0.3, 0.16, 0.015, 0.32, light(
            'glass ' + values[i % 4], values[i % 4], 1.8))
        o.location = (x + 0.1 * math.cos(a), y + 0.1 * math.sin(a), z + 0.26)
        o.rotation_euler = (math.radians(38), 0, a - math.pi / 2 + math.pi)
    lamp(x, y, z - 0.05, 22, wide=0.3)


# Chrome, checks and a jukebox
def starlite(w):
    pink, mint = color('star pink', 'e05c84', 0.3), color(
        'star mint', '8cd0bc', 0.8)
    room.shell(w, mint, checked('star floor', 'ece8e0', '1c1c20', 0.4))
    for i in range(3):
        box(0.08, DEEP - 0.07, 0.95 + i * 0.09, w - 0.16, 0.04, 0.05, STEEL,
            0.015)
    box(0.08, DEEP - 0.05, 0, w - 0.16, 0.02, 0.92, pink)
    # the bar with stools
    box(0.4, 2.3, 0, 6.2, 0.7, 1.0, pink, 0.02)
    for i in range(4):
        box(0.38, 2.27, 0.14 + i * 0.22, 6.24, 0.04, 0.07, STEEL, 0.02)
    box(0.32, 2.2, 1.0, 6.36, 0.85, 0.06, WHITE, 0.02)
    box(0.32, 2.185, 1.0, 6.36, 0.03, 0.06, STEEL, 0.01)
    for i in range(7):
        x = 0.9 + i * 0.85
        stool(x, 1.65, color('star red', 'c8283c', 0.3))
        if i in (1, 2, 5):
            room.place(x, 1.62, 'back' if i == 5 else 'sit', 2 if i == 5
                       else (1 if i == 1 else -1), seat=0.33)
    staff_counter((2.1, 5.0))
    # milk shakes, and pies below glass
    for i in range(5):
        x = 0.8 + i * 0.22
        round_(x, 2.45, 1.06, 0.04, 0.2, color('shake', [
            'f0a0b8', 'f4e8c8', '8c5030', 'a8dcb8', 'f0a0b8'][i], 0.4), 0.06)
        ball(x, 2.45, 1.29, 0.055, WHITE)
        ball(x, 2.45, 1.345, 0.02, RED)
    for x in (3.4, 4.2):
        round_(x, 2.5, 1.06, 0.03, 0.12, STEEL)
        round_(x, 2.5, 1.17, 0.19, 0.02, STEEL)
        round_(x, 2.5, 1.19, 0.15, 0.08, textured('pie', 'c88838', 'e0a850',
                                                  0.6, 12), 0.17)
        ball(x, 2.5, 1.2, 0.2, GLASS, 0.9)
    box(1.0, 3.55, 0, 5, 0.55, 1.05, STEEL, 0.02)
    boards(0.6, 1.62, 3, 1.75, 0.6, '203848',
           lambda x, z, y: burger(x, z, 0.16, y))
    # a star with a tail of neon
    z0 = 1.8
    star = []
    for i in range(11):
        a, r = math.pi / 2 + i * math.pi / 5, 0.42 if i % 2 == 0 else 0.18
        star.append((7.3 + r * math.cos(a), z0 + r * math.sin(a)))
    neon(star, DEEP - 0.12, 'ffe060', 12, 0.02)
    words('STARLITE', 9.35, DEEP - 0.12, 1.62, 0.56, light(
        'sign ff70a0', 'ff70a0', 8))
    neon([(7.85, 1.5), (10.95, 1.5)], DEEP - 0.12, '60e0ff', 10, 0.016)
    booth(7.35, color('star red', 'c8283c', 0.3), WHITE)
    booth(9.6, color('star red', 'c8283c', 0.3), WHITE)
    # the jukebox
    x, y = 12.45, 3.2
    box(x - 0.45, y, 0, 0.9, 0.6, 1.15, color('juke', '7c2c1c', 0.3), 0.04)
    o = round_(x, y + 0.3, 0, 0.45, 0.6, color('juke', '7c2c1c', 0.3),
               sides=48, turn=UP)
    o.location = (x, y + 0.3, 1.15)
    for r, c in ((0.42, 'ffb030'), (0.34, 'ff5070'), (0.26, '50d0ff')):
        neon([(x - r, 0.15)] + [(x - r * math.cos(a * math.pi / 12), 1.15
                                 + r * math.sin(a * math.pi / 12))
                                for a in range(13)] + [(x + r, 0.15)],
             y - 0.02, c, 7, 0.024)
    box(x - 0.22, y - 0.02, 0.62, 0.44, 0.03, 0.5, light(
        'juke light', 'ffe8b0', 2))
    disc(x, 0.42, 0.17, BLACK, y - 0.02)
    lamp(x, 2.4, 1.2, 14, 'ff9050', 0.6)
    room.place(11.7, 1.7, 'talk', 1)
    room.spots(w, 1.9, 40)
    fill(w / 2, 0, w, 28)


# #pragma mark - homes


# Mats of straw, paper doors and a table near the floor
def tatami(w):
    wood = textured('hinoki', 'b88c58', 'cca470', 0.5, 3, (12, 12, 1), 0.1)
    dark = textured('dark cedar', '3c2818', '4c3422', 0.5, 3, (12, 12, 1))
    room.shell(w, textured('clay wall', 'd0bc94', 'dccaa4', 0.95, 30,
                           bump=0.3), textured('straw', 'b0ac70', 'c4c084',
                                               0.9, 60, (1, 0.06, 1), 0.3))
    for i in range(6):
        box(i * 1.8, 0.03, 0.012, 0.05, DEEP, 0.004, color(
            'mat edge', '24382c'))
    box(0, 2.1, 0.012, w, 0.05, 0.004, color('mat edge', '24382c'))
    # paper doors with light behind them
    paper = light('paper', 'fff4dc' if not parts.EVENING else 'c8a068', 0.9)
    box(0.4, DEEP - 0.08, 0, 3.7, 0.04, 2.25, paper)
    for i in range(3):
        x = 0.4 + i * 1.23
        box(x, DEEP - 0.12, 0, 0.06, 0.05, 2.3, dark)
        box(x + 1.17, DEEP - 0.12, 0, 0.06, 0.05, 2.3, dark)
        box(x, DEEP - 0.12, 0, 1.23, 0.05, 0.3, dark)
        for j in range(1, 4):
            box(x + j * 0.31, DEEP - 0.115, 0.3, 0.015, 0.03, 1.95, dark)
        for r in range(1, 6):
            box(x, DEEP - 0.115, 0.3 + r * 0.33, 1.2, 0.03, 0.015, dark)
    box(0, DEEP - 0.16, 2.27, w, 0.12, 0.1, dark)
    # the alcove with a scroll and a branch
    box(4.45, DEEP - 0.5, 0, 1.55, 0.48, 0.14, dark, 0.01)
    box(4.4, DEEP - 0.5, 0, 0.1, 0.12, HIGH, dark, 0.02)
    box(5.95, DEEP - 0.5, 0, 0.1, 0.12, HIGH, dark, 0.02)
    box(4.95, DEEP - 0.06, 0.75, 0.55, 0.01, 1.35, color('scroll', 'f4ecd8',
                                                         0.9))
    disc(5.22, 1.7, 0.14, RED, DEEP - 0.07, 0.01)
    for i in range(4):
        bar((5.05 + 0.08 * i, DEEP - 0.08, 0.95), (5.1 + 0.1 * i, DEEP - 0.08,
                                                 1.35 + 0.05 * i), 0.012,
            BLACK)
    round_(5.65, DEEP - 0.3, 0.14, 0.08, 0.22, color('vase', '2c4c64', 0.3),
           0.05)
    last = (5.65, DEEP - 0.3, 0.36)
    for i in range(5):
        at = (5.65 - 0.12 * i + 0.05 * (i % 2), DEEP - 0.3, 0.45 + 0.12 * i)
        bar(last, at, 0.01, dark)
        last = at
        for j in range(4):
            ball(at[0] + random.uniform(-.09, .09), at[1] - 0.03,
                 at[2] + random.uniform(-.07, .07), 0.03, color(
                     'blossom', 'f4b8c8', 0.7))
    # the small table, with cushions
    box(1.35, 1.55, 0.27, 1.8, 0.95, 0.05, dark, 0.015)
    for a in (1.45, 2.98):
        for b in (1.65, 2.35):
            box(a, b, 0, 0.07, 0.07, 0.28, dark)
    for x, c in ((0.95, '8c3430'), (3.5, '2c4c64')):
        box(x - 0.28, 1.75, 0.01, 0.56, 0.56, 0.09, cloth(c), 0.04)
    round_(2.2, 2.0, 0.32, 0.1, 0.12, BLACK, 0.12)
    for x in (1.75, 2.65):
        round_(x, 1.9, 0.32, 0.03, 0.05, WHITE, 0.045)
    room.place(3.2, 2.9, 'stand', -1)
    # a bed on the floor, and chests with steps
    box(6.6, 1.3, 0.01, 2.0, 1.05, 0.13, LINEN, 0.05)
    box(6.6, 1.27, 0.09, 1.45, 1.1, 0.1, cloth('3c5a78', '4c6c8c'), 0.05)
    box(8.15, 1.45, 0.13, 0.35, 0.72, 0.1, WHITE, 0.05)
    for i in range(4):
        h = 0.45 * (i + 1)
        box(6.5 + i * 0.58, DEEP - 0.52, 0, 0.57, 0.48, h, wood, 0.01)
        for r in range(i + 1):
            box(6.54 + i * 0.58, DEEP - 0.535, 0.04 + r * 0.45, 0.49, 0.02,
                0.37, wood, 0.006)
            box(6.72 + i * 0.58, DEEP - 0.55, 0.24 + r * 0.45, 0.13, 0.02,
                0.02, BLACK)
    for x, r in ((2.25, 0.34), (7.2, 0.26)):
        ball(x, 2.1, 2.2, r, light('rice lamp', 'fff0cc', 2.4), 0.82)
        bar((x, 2.1, 2.4), (x, 2.1, HIGH), 0.006, BLACK)
        lamp(x, 2.1, 1.85, 38, wide=0.6)
    room.place(5.4, 1.8, 'talk', 1)
    fill(w / 2, 0, w, 26)


# The eighties: zigzags, dots and furniture in every shape
def memphis(w):
    pink = color('m pink', 'f0a0b4', 0.9)
    teal, yellow = color('m teal', '28a8a0', 0.5), color('m yellow', 'f8cc30',
                                                       0.5)
    room.shell(w, pink, checked('m floor', 'f4f0e8', '24242c', 0.3))
    # shapes on the wall
    disc(1.0, 1.75, 0.5, yellow)
    for i in range(9):
        a, b = 2.0 + i * 0.22, 1.35 + 0.25 * (i % 2)
        bar((a, DEEP - 0.08, b), (a + 0.22, DEEP - 0.08, 1.35 + 0.25
                                 * ((i + 1) % 2)), 0.03, BLACK)
    for i in range(26):
        o = box(random.uniform(0.3, 8.6), DEEP - 0.05, random.uniform(
            0.9, 2.4), 0.16, 0.02, 0.03, [teal, yellow, WHITE, BLACK][i % 4])
        o.rotation_euler = (0, random.uniform(0, 3), 0)
    window(3.9, 1.0, 1.5, 1.35)
    # a kitchen in blocks of color
    for i, m in enumerate((teal, yellow, WHITE, color('m red', 'e8483c'))):
        box(0.3 + i * 0.65, DEEP - 0.66, 0, 0.64, 0.6, 0.88, m, 0.01)
        disc(0.62 + i * 0.65, 0.62, 0.05, BLACK, DEEP - 0.68)
    box(0.28, DEEP - 0.7, 0.88, 2.65, 0.66, 0.05, color(
        'm top', 'f4f0e8', 0.3), 0.01)
    round_(0.9, DEEP - 0.4, 0.93, 0.1, 0.2, color('m red', 'e8483c'), 0.03)
    # a table: a ball, a cone and a plate
    round_(3.0, 1.95, 0.7, 0.62, 0.05, teal, sides=40)
    round_(2.75, 1.95, 0, 0.17, 0.7, yellow, 0.02)
    ball(3.25, 1.95, 0.2, 0.2, color('m red', 'e8483c'))
    box(3.2, 1.9, 0.38, 0.1, 0.1, 0.33, BLACK)
    for x, s, m in ((2.0, 1, yellow), (4.0, -1, color('m red', 'e8483c'))):
        round_(x, 2.05, 0.43, 0.22, 0.05, m)
        box(x - 0.24 * s - 0.02, 1.85, 0.48, 0.04, 0.4, 0.5, m, 0.02)
        for a in (-0.13, 0.13):
            bar((x + a, 2.0, 0), (x + a, 2.0, 0.43), 0.02, BLACK)
        room.place(x, 2.0, 'sit', s)
    # the shelf that leans every way
    for i in range(4):
        o = box(5.75, DEEP - 0.42, 0.1 + i * 0.52, 1.1, 0.36, 0.06, [
            color('m red', 'e8483c'), yellow, teal, BLACK][i], 0.01)
    for i in range(3):
        for a, b in ((5.85, 6.15), (6.75, 6.45)) if i % 2 == 0 else (
                (6.15, 5.85), (6.45, 6.75)):
            bar((a, DEEP - 0.25, 0.16 + i * 0.52), (b, DEEP - 0.25,
                                                  0.62 + i * 0.52), 0.035,
                [teal, color('m red', 'e8483c'), yellow][i])
    ball(6.3, DEEP - 0.25, 1.9, 0.15, yellow)
    # a sofa of cushions, a television, stairs of light
    box(6.35, 2.3, 0.15, 2.1, 0.95, 0.28, teal, 0.02)
    for i, m in enumerate((yellow, color('m red', 'e8483c'), pink)):
        round_(6.7 + i * 0.7, 3.12, 0.4, 0.33, 0.14, m, sides=32, turn=(
            math.radians(80), 0, 0)).location = (6.7 + i * 0.7, 3.12, 0.72)
    for a in (6.45, 8.3):
        ball(a, 2.5, 0.1, 0.1, BLACK)
    room.place(7.0, 2.45, 'front', 0)
    room.rug(5.6, 0.75, 2.7, 1.3, 'f8cc30', 'f8d450')
    for i in range(5):
        box(5.85 + i * 0.5, 0.95, 0.03, 0.12, 0.9, 0.006, BLACK)
    for i in range(3):
        round_(8.62, 3.6, 0.3 + i * 0.45, 0.13, 0.4, light(
            'm lamp%d' % i, ['ff80a0', '60d0e0', 'ffe060'][i], 2.2))
    round_(8.62, 3.6, 0, 0.18, 0.3, BLACK, 0.12)
    pendant(3.0, 1.95, 1.95, 34, color('m red', 'e8483c'))
    room.spots(w, 2.3, 34)
    room.place(5.0, 1.3, 'talk', -1)
    fill(w / 2, 0, w, 28)


# Grandmother's room: roses on the wall, a stove, a clock, a cat
def grandmother(w):
    wood = textured('walnut gloss', '5c3820', '74492c', 0.3, 3, (1, 12, 12),
                    0.1)
    room.shell(w, wallpaper('rose paper', 'd8c8a8', 'cdb894', 0.16),
               textured('g floor', '7c5434', '946844', 0.4, 3, (1, 10, 10)))
    for i in range(20):
        for r in range(4):
            x, z = 0.25 + i * 0.46 + 0.23 * (r % 2), 1.2 + r * 0.34
            ball(x, DEEP - 0.03, z, 0.055, color('rose', 'b85c60', 0.9), 1)
            for a in (-0.06, 0.06):
                o = ball(x + a, DEEP - 0.03, z - 0.05, 0.035, LEAF)
    box(0, DEEP - 0.06, 0, w, 0.05, 1.0, color('g panel', 'e4dcc4', 0.6))
    box(0, DEEP - 0.09, 1.0, w, 0.08, 0.05, color('g panel', 'e4dcc4', 0.6))
    # a stove of iron, with a pipe
    iron = color('iron', '24262a', 0.4)
    box(0.4, 3.35, 0.15, 1.0, 0.65, 0.72, iron, 0.03)
    for a in (0.48, 1.28):
        round_(a, 3.5, 0, 0.035, 0.16, iron)
    box(0.36, 3.3, 0.86, 1.08, 0.74, 0.05, iron, 0.01)
    box(0.55, 3.33, 0.35, 0.42, 0.03, 0.3, light('embers', 'ff7830', 3), 0.01)
    round_(1.15, 3.8, 0.9, 0.08, 2.3, iron)
    ball(0.7, 3.55, 1.0, 0.13, color('kettle', '3c6ca0', 0.3), 0.8)
    lamp(0.75, 3.1, 0.6, 10, 'ff9040')
    # the cupboard with plates
    box(1.75, 3.6, 0, 1.45, 0.5, 0.85, wood, 0.015)
    box(1.8, 3.85, 0.85, 1.35, 0.25, 1.3, wood, 0.01)
    box(1.87, 3.83, 0.95, 1.21, 0.02, 1.12, color('g back', '4c3020'))
    for r in range(3):
        box(1.85, 3.68, 0.93 + r * 0.38, 1.25, 0.2, 0.025, wood)
        for i in range(4):
            disc(2.03 + i * 0.3, 1.09 + r * 0.38, 0.125, WHITE, 3.8, 0.02)
            disc(2.03 + i * 0.3, 1.09 + r * 0.38, 0.075, color(
                'delft', '3c64a8'), 3.785, 0.01)
    # the round table with a cloth to the floor
    round_(4.35, 2.1, 0.02, 0.72, 0.72, cloth('b8c8b0', 'ccd8c4'), 0.56, 40)
    round_(4.35, 2.1, 0.74, 0.58, 0.012, cloth('f4ecdc'), sides=40)
    round_(4.35, 2.0, 0.75, 0.07, 0.13, WHITE, 0.05)
    for a in (-0.3, 0.3):
        round_(4.35 + a, 2.0, 0.75, 0.03, 0.05, WHITE, 0.045)
    for x, s in ((3.4, 1), (5.3, -1)):
        chair(x, 2.15, 0, wood, 90 * s)
        room.place(x + 0.02 * s, 2.1, 'sit', s)
    # the clock
    box(5.7, 3.7, 0, 0.5, 0.35, 2.15, wood, 0.02)
    disc(5.95, 1.82, 0.19, color('dial', 'f4e8c8'), 3.69, 0.02)
    box(5.945, 3.66, 1.82, 0.012, 0.01, 0.14, BLACK)
    box(5.945, 3.66, 1.82, 0.1, 0.01, 0.012, BLACK)
    box(5.82, 3.69, 0.55, 0.26, 0.02, 0.9, BLACK)
    bar((5.95, 3.68, 1.4), (5.99, 3.68, 0.85), 0.01, BRASS)
    disc(5.99, 0.8, 0.07, BRASS, 3.68, 0.02)
    # her chair with ears, wool, and the cat
    rose = textured('g chair', '9c4c48', 'b06058', 0.95, 12, bump=0.4)
    box(7.0, 2.4, 0.12, 0.95, 0.85, 0.32, rose, 0.08)
    box(7.05, 3.05, 0.35, 0.85, 0.24, 0.85, rose, 0.1)
    for a in (7.0, 7.78):
        box(a, 2.45, 0.3, 0.18, 0.75, 0.38, rose, 0.08)
        box(a, 2.95, 0.7, 0.16, 0.32, 0.42, rose, 0.07)
    room.place(7.47, 2.5, 'front', 0)
    room.rug(5.9, 0.85, 2.7, 1.45, '7c3438', 'a05c50')
    cat = color('cat', 'd88838', 0.9)
    o = ball(6.4, 1.6, 0.13, 0.17, cat)
    o.scale = (1.35, 0.8, 0.75)
    ball(6.6, 1.5, 0.22, 0.09, cat)
    for a in (-0.05, 0.05):
        round_(6.6 + a, 1.5, 0.28, 0.025, 0.06, cat, 0.002)
    bar((6.2, 1.6, 0.1), (6.05, 1.45, 0.05), 0.025, cat)
    ball(8.2, 1.75, 0.09, 0.09, color('wool', '3c78a8', 0.95))
    ball(8.35, 1.6, 0.07, 0.07, color('wool', 'd85c4c', 0.95))
    window(6.75, 1.25, 1.3, 1.1)
    for a in (6.6, 7.95):
        curtain(a, 1.15, 0.28, 1.3, LINEN)
    room.floor_lamp(8.5, 3.4)
    for i, (x, z) in enumerate(((3.45, 1.55), (3.9, 1.85), (4.45, 1.5),
                                (4.9, 1.85), (3.4, 2.05), (5.3, 1.5))):
        picture(x, z, 0.3, 0.36 if i % 2 else 0.28, *[
            ('6c5c44', 'c8b48c'), ('3c5a4c', 'c8c09c')][i % 2])
    stained(4.35, 2.1, 1.95)
    room.spots(w, 2.6, 26)
    fill(w / 2, 0, w, 22, 'ffd8a8')


# A student: a bed up high, bottles, posters, a bicycle and laundry
def student(w):
    room.shell(w, textured('s wall', 'c8c4b8', 'd4d0c4', 0.95, 3, bump=0.2),
               textured('s floor', '9c8c74', 'ac9c84', 0.7, 3, (1, 8, 8),
                        0.2))
    pine = textured('pine', 'd0a468', 'e0b87c', 0.5, 3, (1, 10, 10), 0.1)
    # the bed on legs, with a desk below it
    for x in (0.25, 2.55):
        for y in (2.5, 3.9):
            box(x, y, 0, 0.09, 0.09, 2.05, pine, 0.01)
    box(0.25, 2.5, 1.5, 2.39, 1.5, 0.12, pine, 0.01)
    box(0.35, 2.55, 1.6, 2.2, 1.4, 0.17, LINEN, 0.05)
    for i in range(5):
        o = box(0.8 + i * 0.28, 2.42, 1.68 + 0.03 * (i % 2), 0.45, 1.2, 0.16,
                cloth('3c78a8', '4c8cbc'), 0.07)
        o.rotation_euler = (0, random.uniform(-0.2, 0.2), random.uniform(
            -0.2, 0.2))
    for i in range(5):
        bar((2.7, 2.45, 0.25 + i * 0.3), (3.05 - 0.05 * i, 2.45,
                                         0.25 + i * 0.3), 0.02, pine)
    bar((3.15, 2.45, 0), (2.75, 2.45, 1.75), 0.03, pine)
    bar((2.75, 2.45, 0), (2.6, 2.45, 1.75), 0.03, pine)
    box(0.45, 2.75, 0.72, 1.9, 0.8, 0.04, WHITE, 0.01)
    room.screen(0.8, 3.3, 0.85, 0.75, 0.45)
    swivel(1.3, 2.35, BLACK, 180)
    room.place(1.3, 2.35, 'back', 2)
    offices.papers(1.85, 2.85, 0.76, 12)
    lamp(1.3, 3.0, 1.45, 14)
    neon([(0.4, 1.45), (2.5, 1.45)], 2.52, 'b060ff', 8, 0.012)
    # posters at an angle
    for i, (x, z, c) in enumerate(((3.45, 1.35, ('e83c50', 'f8c830')),
                                   (4.15, 1.55, ('24487c', '60d0e0')),
                                   (4.8, 1.3, ('2c2c34', 'e8e0d0')))):
        o = box(x, DEEP - 0.04, z, 0.55, 0.01, 0.78, textured(
            'poster %d' % i, *c, 0.7, 2.5))
        o.rotation_euler = (0, math.radians([-4, 3, -2][i]), 0)
    # a sofa from crates, a table from a spool
    for i in range(2):
        for r in range(2):
            box(3.6 + i * 1.05, 2.5, r * 0.17, 1.02, 0.95, 0.03, pine)
            for a in (0, 0.45, 0.9):
                box(3.6 + i * 1.05 + a, 2.5, r * 0.17 + 0.03, 0.12, 0.95,
                    0.13, pine)
    box(3.6, 2.5, 0.35, 2.07, 0.95, 0.15, cloth('54605c', '64706c'), 0.05)
    for i, c in enumerate(('e8a030', '3c8c80', 'c84c50')):
        o = box(3.7 + i * 0.68, 3.15, 0.48, 0.58, 0.16, 0.5, cloth(c), 0.07)
        o.rotation_euler = (math.radians(-14), 0, random.uniform(-0.1, 0.1))
    room.place(4.2, 2.6, 'front', 0)
    round_(4.6, 1.5, 0.05, 0.42, 0.05, pine, sides=32)
    round_(4.6, 1.5, 0.05, 0.16, 0.35, pine)
    round_(4.6, 1.5, 0.4, 0.42, 0.05, pine, sides=32)
    box(4.4, 1.35, 0.45, 0.36, 0.36, 0.04, color('pizza box', 'd8c8a0'))
    for i in range(3):
        round_(4.85 + 0.09 * i, 1.4 + 0.1 * i, 0.45, 0.035, 0.2, color(
            'beer', '2c6c3c', 0.1), 0.02)
    # a kitchen of three cupboards, with a pile of dishes
    room.kitchen(6.15, 3, color('s kitchen', '4c8c7c'))
    for i in range(7):
        round_(7.65, DEEP - 0.42, 0.9 + i * 0.03, 0.12, 0.025, WHITE)
    box(8.1, 3.45, 0, 0.62, 0.62, 1.35, color('s fridge', 'e0503c', 0.3),
        0.05)
    for i in range(6):
        box(8.15 + 0.2 * (i % 3), 3.44, 0.75 + 0.25 * (i // 3), 0.14, 0.01,
            0.14, color('memo', ['f0d060', 'f0a0b0', 'f4f4f0'][i % 3]))
    # laundry on a line
    bar((5.6, 2.2, 2.32), (8.9, 2.2, 2.32), 0.008, BLACK)
    for i, c in enumerate(('d84c3c', 'f0ece0', '3c6ca0', '48a068', 'f0c040')):
        x = 5.85 + i * 0.6
        box(x, 2.2, 1.85, 0.38, 0.02, 0.46, cloth(c), 0.005)
        for a in (-0.1, 0.34):
            box(x + a, 2.2, 2.12, 0.14, 0.02, 0.18, cloth(c), 0.005)
    # the bicycle
    for a in (0, 1.0):
        ring(6.7 + a, 1.4, 0.34, 0.32, BLACK)
    for a, b in (((6.7, .34), (7.1, .8)), ((7.1, .8), (7.55, .8)),
                 ((7.55, .8), (7.15, .32)), ((7.15, .32), (6.7, .34)),
                 ((7.15, .32), (7.05, .9)), ((7.7, .34), (7.5, .98))):
        bar((a[0], 1.4, a[1]), (b[0], 1.4, b[1]), 0.02, YELLOW)
    box(6.93, 1.35, 0.9, 0.24, 0.1, 0.05, BLACK, 0.02)
    bar((7.35, 1.4, 0.98), (7.6, 1.4, 1.0), 0.016, BLACK)
    for i in range(12):
        ball(3.1 + i * 0.52, DEEP - 0.12, 2.42 - 0.08 * abs(math.sin(
            i * 0.9)), 0.045, WARM)
    beanbag(5.95, 1.7, '7c4cb0', 0.36)
    room.spots(w, 2.6, 34)
    room.place(5.4, 1.1, 'talk', -1)
    fill(w / 2, 0, w, 26)


# #pragma mark - restaurants


# Plates that go round on a belt, below lanterns
def sushi_belt(w):
    red, black = color('lacquer', 'a82420', 0.2), color('s black', '18181c',
                                                       0.3)
    room.shell(w, textured('ink', '2c3038', '383c46', 0.9, 2), textured(
        'slate', '3c4048', '4c5058', 0.4, 5, bump=0.3))
    # a wave on the wall
    for r in range(3):
        for i in range(17):
            x = 0.5 + i * 0.9 + 0.45 * (r % 2)
            for q, m in ((0.44, 'f0ece0'), (0.36, '3c6ca0'), (0.27, 'f0ece0'),
                         (0.19, '3c6ca0'), (0.1, 'f0ece0')):
                disc(x, 1.0 + r * 0.24, q, color('wave', m, 0.8),
                     DEEP - 0.03 - 0.02 * (2 - r) - (0.44 - q) * 0.03, 0.01)
    box(0, DEEP - 0.14, 0, w, 0.12, 0.95, black)
    disc(7.4, 1.95, 0.42, light('red sun', 'ff4030', 3))
    # the ring: a counter with a belt on it, the cooks inside
    box(1.2, 1.9, 0, 10.4, 0.5, 0.95, black, 0.03)
    box(1.2, 1.86, 0.12, 10.4, 0.03, 0.06, light('belt line', 'ff5040', 5))
    box(1.1, 1.8, 0.95, 10.6, 0.65, 0.05, red, 0.02)
    box(1.1, 2.2, 1.0, 10.6, 0.36, 0.05, STEEL, 0.01)
    fish = ['f08050', 'e84c48', 'f4e8d8', 'f0a878', '58a048', 'f8c840']
    for i in range(24):
        x = 1.35 + i * 0.435
        c = color('plate', ['3c6ca0', 'c83c34', 'e8b838', '3c8c5c'][i % 4],
                  0.25)
        round_(x, 2.38, 1.05, 0.08, 0.02, c, 0.14)
        for a in (-0.05, 0.05):
            box(x + a - 0.035, 2.32, 1.075, 0.07, 0.13, 0.04, WHITE, 0.015)
            box(x + a - 0.04, 2.31, 1.11, 0.08, 0.15, 0.025, color(
                'fish', fish[(i * 5) % 6]), 0.01)
    for i in range(9):
        x = 1.8 + i * 1.15
        stool(x, 1.35, red, 0.6, black)
        if i % 3 != 2:
            room.place(x, 1.32, 'back', 2, seat=0.2)
    for x in (3.0, 6.3, 9.6):
        room.place(x, 3.1, 'stand', 0, 1.05, True)
        box(x + 0.55, 3.3, 0, 1.4, 0.55, 0.95, OAK, 0.02)
        box(x + 0.7, 3.35, 0.95, 0.6, 0.35, 0.05, OAK)
    for i in range(12):
        x = 0.9 + i * 1.2
        c = i % 3 == 1
        round_(x, 2.6, 2.0, 0.12, 0.05, black)
        ball(x, 2.6, 2.2, 0.21, light('lantern %d' % c, ['ff6a48',
                                                       'fff0d0'][c], 2.4),
             1.05)
        round_(x, 2.6, 2.38, 0.1, 0.05, black)
        bar((x, 2.6, 2.4), (x, 2.6, HIGH), 0.006, BLACK)
        lamp(x, 2.5, 1.98, 13, 'ffb080', 0.3)
    # small curtains over the door
    bar((12.3, 3.6, 2.1), (14.4, 3.6, 2.1), 0.025, OAK)
    for i in range(4):
        box(12.38 + i * 0.5, 3.58, 1.45, 0.46, 0.015, 0.65, cloth('24406c'),
            0.004)
        disc(12.61 + i * 0.5, 1.78, 0.12, WHITE, 3.57, 0.008)
    plant(12.2, 3.3, 0, 1.5, black)
    plant(14.6, 2.9, 0, 1.3, black)
    room.place(13.2, 1.8, 'talk', -1)
    fill(w / 2, 0, w, 24, 'ffd0b0')


# Paris: mirrors in arches, long red benches, brass and marble
def brasserie(w):
    cream, gold = color('b cream', 'e8dcc0', 0.6), BRASS
    red = textured('b red', '8c2024', 'a02c2c', 0.5, 12)
    room.shell(w, cream, tiles('b floor', 'e4dcc8', '8c8070', 0.2, 0.3, 0.3,
                               0.02))
    for i in range(12):
        for j in range(3):
            o = box(-0.12, -0.12, 0.02, 0.24, 0.24, 0.012, BLACK)
            o.location = (0.7 + i * 1.25 + 0.62 * (j % 2), 0.5 + j * 0.75,
                          0.02)
            o.rotation_euler = (0, 0, math.radians(45))
    mirror = textured('old mirror', '8c8470', 'c8bc9c', 0.25, 1.2)
    for i in range(5):
        x = 1.35 + i * 2.15
        box(x - 0.7, DEEP - 0.08, 1.0, 1.4, 0.05, 0.9, gold, 0.01)
        disc(x, 1.88, 0.7, gold, DEEP - 0.055, 0.05)
        disc(x, 1.88, 0.62, mirror, DEEP - 0.115, 0.02)
        box(x - 0.62, DEEP - 0.125, 1.05, 1.24, 0.02, 0.83, mirror)
        for a in (-1.08, 1.08):
            if i == 0 or a > 0:
                box(x + a - 0.1, DEEP - 0.14, 0.95, 0.2, 0.12, 1.5, cream,
                    0.02)
                box(x + a - 0.16, DEEP - 0.18, 2.32, 0.32, 0.16, 0.14, gold,
                    0.03)
                for b in (-0.09, 0.09):
                    ball(x + a + b, DEEP - 0.25, 1.72, 0.07, light(
                        'opal', 'fff0d0', 4))
                lamp(x + a, DEEP - 0.4, 1.7, 9, wide=0.2)
    box(0.15, 3.35, 0.1, 10.8, 0.7, 0.36, red, 0.06)
    box(0.15, 3.85, 0.4, 10.8, 0.24, 0.6, red, 0.08)
    bar((0.15, 3.95, 1.03), (10.95, 3.95, 1.03), 0.022, gold)
    marble = textured('b marble', 'd8d2c8', 'f0ece4', 0.12, 2)
    cane = textured('cane', 'b07838', 'c89048', 0.5, 20)
    for i in range(6):
        x = 1.1 + i * 1.8
        round_(x, 2.35, 0.72, 0.42, 0.035, marble, sides=40)
        round_(x, 2.35, 0, 0.03, 0.72, BLACK)
        for a in range(3):
            bar((x, 2.35, 0.12), (x + 0.25 * math.cos(a * 2.1), 2.35 + 0.25
                                 * math.sin(a * 2.1), 0.02), 0.018, BLACK)
        round_(x, 2.3, 0.755, 0.03, 0.2, color('candle', 'f4ecd8'))
        ball(x, 2.3, 0.99, 0.025, WARM)
        round_(x + 0.2, 2.2, 0.755, 0.012, 0.1, GLASS, 0.045)
        round_(x - 0.17, 2.18, 0.755, 0.12, 0.012, WHITE)
        room.place(x, 3.15, 'front', 0, 0.75)
        if i % 2 == 0:
            chair(x + 0.72, 2.3, 0, cane, -90)
            room.place(x + 0.7, 2.25, 'sit', -1)
    # the bar of zinc
    box(11.5, 2.3, 0, 3.1, 0.65, 1.05, WALNUT, 0.02)
    for i in range(4):
        box(11.6 + i * 0.75, 2.27, 0.12, 0.65, 0.04, 0.8, red, 0.02)
    box(11.42, 2.2, 1.05, 3.26, 0.82, 0.06, STEEL, 0.02)
    for r in range(2):
        box(11.6, DEEP - 0.3, 1.25 + r * 0.36, 2.9, 0.24, 0.025, gold)
        for i in range(17):
            c = ['1c4a30', '7c2c1c', 'c8d8d8', 'c89a4c'][(i + r) % 4]
            round_(11.72 + i * 0.165, DEEP - 0.18, 1.275 + r * 0.36, 0.035,
                   0.2, color('b bottle', c, 0.1), 0.02)
    staff_counter((12.6,))
    room.place(13.4, 1.6, 'back', 2)
    for x in (2.6, 6.2, 9.8):
        room.chandelier(x, 1.9, 2.05, 0.42)
        words('CHEZ ODETTE', 13.05, DEEP - 0.12, 1.98, 0.3, gold)
    fill(w / 2, 0, w, 26, 'ffe0b0')


# A cave with vines, water that falls and a tiger
def jungle(w):
    rock = textured('rock', '4c4a40', '6c6858', 0.95, 2.2, bump=1.0)
    room.shell(w, textured('jungle wall', '1f3c30', '2c5440', 0.95, 2),
               textured('jungle floor', '6c5438', '806644', 0.8, 3, (1, 6, 6),
                        0.3))
    offices.green_wall(0.1, 0.9, 4.4, 1.55)
    offices.green_wall(9.6, 0.9, 5.2, 1.55)
    # the water
    for i in range(46):
        side = -1 if i % 2 else 1
        ball(7.05 + side * random.uniform(1.0, 2.3), random.uniform(3.4, 4.0),
             random.uniform(0.1, 2.6), random.uniform(0.25, 0.5), rock, 0.8)
    for i in range(24):
        ball(random.uniform(5.6, 8.5), random.uniform(3.6, 4.0),
             random.uniform(2.3, 2.8), 0.3, rock)
    fall = glass('fall', (0.55, 0.85, 0.95), 0.45)
    box(6.0, DEEP - 0.3, 0.2, 2.1, 0.04, 2.3, light('water back', '58b8d0',
                                                    0.8))
    for i in range(26):
        x = 6.05 + i * 0.079
        round_(x, DEEP - 0.42 + 0.05 * math.sin(i * 1.7), 0.2, 0.05,
               2.25, fall if i % 3 else light('foam', 'd8f4ff', 0.9))
    round_(7.05, 3.15, 0.0, 1.45, 0.16, rock, sides=30)
    round_(7.05, 3.15, 0.15, 1.25, 0.02, light('pool', '3ca8b8', 0.7),
           sides=30)
    for i in range(20):
        ball(6.1 + i * 0.1, 3.62, 0.2, 0.08, light('foam', 'd8f4ff', 0.9),
             0.6)
    lamp(7.05, 3.2, 2.4, 40, 'a0e8ff', 1.2)
    # palms
    bark = textured('bark', '5c4028', '745438', 0.95, 12, bump=0.8)
    for x, y, h in ((4.9, 3.1, 2.1), (9.35, 2.9, 2.2), (0.5, 2.9, 1.95),
                    (14.4, 2.9, 2.05)):
        round_(x, y, 0, 0.09, h, bark, 0.06)
        for i in range(9):
            a = i * 0.7
            for t in range(1, 8):
                o = ball(x + math.cos(a) * 0.11 * t, y + 0.07 * t
                         * math.sin(a), h + 0.05 * t - 0.015 * t * t, 0.12,
                         LEAF)
                o.scale = (1.0, 0.7, 0.14)
                o.rotation_euler = (0, 0.12 * t, a)
    # tables: slices of a tree, with seats of stumps
    slab = textured('slab', 'a87848', 'c89864', 0.45, 2.4, (1, 7, 7), 0.2)
    for i, x in enumerate((1.8, 3.9, 10.6, 12.8)):
        round_(x, 1.9, 0.68, 0.5, 0.07, slab, sides=20)
        round_(x, 1.9, 0, 0.16, 0.68, bark, 0.12)
        round_(x, 1.8, 0.75, 0.05, 0.1, light('jar', 'ffb050', 4))
        lamp(x, 1.7, 1.3, 9, 'ffb050', 0.2)
        for a, s in ((-0.75, 1), (0.75, -1)):
            round_(x + a, 1.95, 0, 0.2, 0.45, bark)
            round_(x + a, 1.95, 0.45, 0.2, 0.02, slab)
            room.place(x + a, 1.92, 'sit', s)
        for a in (-0.25, 0.25):
            round_(x + a, 1.85, 0.75, 0.13, 0.015, LEAF)
            ball(x + a, 1.85, 0.79, 0.055, color('dish', ['e87838', 'e8c040']
                                                 [i % 2]))
    # the tiger on his rock
    tiger, stripe = color('tiger', 'e08828', 0.9), color('t black', '1c1814')
    ball(8.95, 2.2, 0.15, 0.6, rock, 0.65)
    o = ball(8.95, 2.1, 0.72, 0.27, tiger)
    o.scale = (1.7, 0.8, 0.8)
    ball(8.45, 2.0, 0.92, 0.19, tiger)
    for a in (-0.05, 0.05):
        ball(8.4 + a, 1.84, 0.85, 0.07, WHITE)
    for a in (-0.16, 0.16):
        ball(8.44 + a, 1.95, 0.84, 0.09, WHITE)
    ball(8.39, 1.76, 0.89, 0.03, color('nose', 'd86c6c'))
    for i, a in enumerate((-0.07, 0, 0.07)):
        bar((8.43 + a, 1.83, 1.08), (8.42 + a * 0.6, 1.81, 1.0), 0.012,
            stripe)
    for q in (-1, 1):
        for i in range(2):
            bar((8.43 + 0.19 * q, 1.93, 0.95 - 0.07 * i), (
                8.43 + 0.11 * q, 1.84, 0.93 - 0.06 * i), 0.012, stripe)
    for a in (8.55, 9.2):
        bar((a, 1.95, 0.62), (a - 0.25, 1.75, 0.5), 0.07, tiger)
        ball(a - 0.27, 1.73, 0.5, 0.08, WHITE)
    for a in (-0.13, 0.13):
        ball(8.45 + a, 2.0, 1.08, 0.055, tiger)
        ball(8.45 + a, 1.96, 1.08, 0.03, WHITE)
        ball(8.41 + a * 0.6, 1.83, 0.97, 0.02, light('eye', 'f8f060', 3))
    for i in range(6):
        o = ball(8.68 + i * 0.12, 2.09, 0.73, 0.235 - 0.015 * abs(i - 2),
                 stripe)
        o.scale = (0.1, 0.98, 0.98)
    bar((9.38, 2.1, 0.75), (9.7, 2.0, 0.5), 0.04, tiger)
    bar((9.7, 2.0, 0.5), (9.85, 1.95, 0.7), 0.04, stripe)
    # vines
    for i in range(34):
        x = random.uniform(0.2, 14.8)
        n = random.randint(3, 8)
        y = random.uniform(1.4, 3.2)
        for j in range(n):
            o = ball(x + 0.03 * math.sin(j), y, HIGH - 0.1 - j * 0.12, 0.08,
                     LEAF)
            o.scale = (0.8, 0.5, 1)
    words('JUNGLE', 7.05, 2.7, 1.75, 0.5, light('sign a0ff90', 'a0ff90', 7))
    for x in (2.8, 11.8):
        lamp(x, 2.2, HIGH - 0.05, 40, 'e0ffb0', 1.4)
    room.place(5.7, 1.4, 'hold', -1, 0, True)
    fill(w / 2, 0, w, 24, 'e8ffd0')


# #pragma mark - pubs


# Palm leaves, masks and a boat over the bar
def tiki(w):
    bamboo = textured('bamboo', 'c8a050', 'dcb868', 0.45, 5, (10, 10, 1))
    straw = textured('thatch', 'a88448', 'c8a460', 0.95, 30, (6, 1, 1), 0.8)
    room.shell(w, textured('tiki wall', '1c4450', '265864', 0.9, 2), textured(
        'deck', '7c5434', '946844', 0.6, 3, (1, 8, 8), 0.3))
    for i in range(int(w / 0.12)):
        round_(0.12 + i * 0.12, DEEP - 0.08, 0, 0.055, 1.05, bamboo)
    for z in (0.3, 0.8):
        bar((0, DEEP - 0.15, z), (w, DEEP - 0.15, z), 0.02, straw)
    # the bar under its own roof
    for i in range(38):
        round_(0.55 + i * 0.12, 2.28, 0, 0.058, 1.02, bamboo)
    box(0.35, 2.12, 1.02, 4.85, 0.85, 0.07, OAK, 0.03)
    for x in (0.55, 5.0):
        round_(x, 2.3, 1.0, 0.06, 1.35, bamboo)
    for i in range(120):
        x = 0.1 + random.random() * 5.3
        o = box(x, 2.0 + random.uniform(-0.15, 0.1), 1.9 + random.uniform(
            0, 0.12), 0.06, 0.02, 0.5, straw)
        o.rotation_euler = (math.radians(-38), random.uniform(-0.12, 0.12), 0)
    for r in range(2):
        box(0.7, DEEP - 0.3, 1.2 + r * 0.38, 4.2, 0.24, 0.03, bamboo)
        for i in range(17):
            c = ['c84828', '2c7c6c', 'e8b030', '4c2c6c', 'c8d8d8'][
                (i * 3 + r) % 5]
            round_(0.85 + i * 0.245, DEEP - 0.18, 1.23 + r * 0.38, 0.045,
                   0.2, color('t bottle', c, 0.15), 0.025)
    lamp(2.8, 3.4, 1.95, 26, 'ffb060', 3, 0.3)
    fruit = ['f0a020', 'e84c3c', '58b048']
    for i in range(4):
        x = 1.0 + i * 1.05
        round_(x, 2.35, 1.09, 0.05, 0.16, textured('nut', '5c3c20', '7c5430',
                                                   0.9, 20), 0.075)
        bar((x, 2.35, 1.22), (x + 0.07, 2.3, 1.38), 0.008, YELLOW)
        ball(x - 0.05, 2.33, 1.28, 0.035, color('fruit', fruit[i % 3]))
    for i in range(4):
        x = 1.1 + i * 1.1
        round_(x, 1.6, 0, 0.13, 0.7, bamboo, 0.17)
        round_(x, 1.6, 0.7, 0.19, 0.07, cloth(['c84828', 'e8b030'][i % 2]))
        if i != 2:
            room.place(x, 1.57, 'sit', 1 if i < 2 else -1, seat=0.3)
    staff_counter((1.6, 3.9))
    # the tall heads
    for x, h, c in ((5.85, 1.95, '7c4c28'), (11.55, 2.15, '6c3c24')):
        m = textured('totem ' + c, c, 'a06c3c', 0.8, 6, bump=0.5)
        round_(x, 3.4, 0, 0.3, h, m, 0.27)
        for z in (h * 0.7,):
            for a in (-0.12, 0.12):
                box(x + a - 0.08, 3.06, z, 0.16, 0.08, 0.13, WHITE, 0.03)
                box(x + a - 0.035, 3.04, z + 0.02, 0.07, 0.04, 0.09, BLACK)
            box(x - 0.055, 3.0, z - 0.3, 0.11, 0.14, 0.34, m, 0.03)
            box(x - 0.22, 3.05, z - 0.62, 0.44, 0.08, 0.24, color(
                'mouth', '3c1810'), 0.04)
            for i in range(5):
                box(x - 0.19 + i * 0.08, 3.03, z - 0.5, 0.06, 0.05, 0.09,
                    WHITE, 0.01)
            box(x - 0.29, 3.04, z + 0.17, 0.58, 0.12, 0.09, color(
                'brow', 'd8a030'), 0.03)
    # the boat that hangs
    hull = textured('hull', 'a84c28', 'c0603c', 0.5, 5)
    for i in range(41):
        t = (i - 20) / 20
        o = ball(8.7 + t * 1.75, 2.7, 2.18 + 0.3 * t ** 4, 0.17, hull)
        o.scale = (0.6, 0.8, 1.0 - 0.72 * t * t)
        o = ball(8.7 + t * 1.8, 2.66, 2.33 + 0.3 * t ** 4, 0.045, straw)
    bar((7.7, 2.7, 2.3), (7.7, 2.7, HIGH), 0.008, straw)
    bar((9.7, 2.7, 2.3), (9.7, 2.7, HIGH), 0.008, straw)
    # tables with a sunshade of leaves
    for x in (7.4, 9.95):
        round_(x, 1.9, 0.7, 0.46, 0.05, OAK, sides=30)
        round_(x, 1.9, 0, 0.06, 0.7, bamboo)
        round_(x, 1.85, 0.75, 0.05, 0.12, light('tiki lamp', 'ff9040', 5))
        lamp(x, 1.7, 1.2, 10, 'ff9040', 0.2)
        for a, s in ((-0.72, 1), (0.72, -1)):
            m = textured('rattan', 'b88c4c', 'd0a460', 0.8, 30, bump=0.6)
            round_(x + a, 2.0, 0.2, 0.27, 0.25, m, 0.3)
            for t in range(9):
                b = math.radians(-62 + t * 15.5)
                bar((x + a - 0.26 * s * math.cos(b), 2.0 + 0.26 * math.sin(b),
                     0.42), (x + a - 0.36 * s * math.cos(b), 2.0 + 0.4
                             * math.sin(b), 1.25 - 0.004 * abs(-62 + t
                                                             * 15.5)), 0.035,
                    m)
            room.place(x + a, 1.95, 'sit', s)
    words('KOKO MOON', 8.7, DEEP - 0.12, 1.45, 0.42, light(
        'sign ffa040', 'ffa040', 7))
    for i in range(9):
        x = 5.9 + i * 0.7
        ball(x, 2.3, 2.38 - 0.1 * math.sin(i * 0.8), 0.1, light(
            'float %d' % (i % 3), ['40d0b0', 'ffb040', 'ff6050'][i % 3], 2.6))
    room.place(6.6, 1.2, 'talk', 1)
    room.spots(w, 2.6, 26)
    fill(w / 2, 0, w, 22, 'ffd8a8')


# Doors that swing, a piano, a lamp made from a wheel
def saloon(w):
    plank = textured('barn', '7c5434', '9a7048', 0.8, 3, (10, 10, 0.8), 0.5)
    dark = textured('bar wood', '4c2c18', '644026', 0.35, 3, (1, 12, 12),
                    0.15)
    room.shell(w, plank, textured('saloon floor', '6c4c30', '84603c', 0.8, 3,
                                  (1, 7, 7), 0.4))
    for i in range(int(w / 0.3)):
        box(0.08 + i * 0.3, DEEP - 0.05, 0, 0.28, 0.03, HIGH, plank, 0.006)
    # a mirror over the bar, with a frame that is cut
    mirror = material('mirror', rgb('b8c4c8'), 0.08, Metallic=1.0)
    box(1.55, DEEP - 0.12, 1.1, 2.5, 0.06, 1.15, dark, 0.03)
    box(1.67, DEEP - 0.14, 1.2, 2.26, 0.03, 0.92, mirror)
    for x in (0.55, 4.15):
        for r in range(3):
            box(x, DEEP - 0.3, 1.15 + r * 0.36, 0.95, 0.24, 0.03, dark)
            for i in range(5):
                round_(x + 0.12 + i * 0.18, DEEP - 0.18, 1.18 + r * 0.36,
                       0.045, 0.18, color('w bottle', ['7c4c18', 'a87828',
                                                       '3c4c30'][(i + r) % 3],
                                          0.12), 0.02)
    box(0.35, 2.3, 0, 5.0, 0.7, 1.05, dark, 0.02)
    for i in range(7):
        box(0.45 + i * 0.7, 2.27, 0.15, 0.6, 0.04, 0.75, dark, 0.03)
    box(0.25, 2.2, 1.05, 5.2, 0.88, 0.07, dark, 0.03)
    bar((0.4, 2.1, 0.2), (5.3, 2.1, 0.2), 0.03, BRASS)
    barrel = textured('barrel', '7c5230', '946640', 0.6, 5, (12, 12, 1), 0.3)
    for i in range(4):
        x = 1.0 + i * 1.15
        round_(x, 1.6, 0, 0.17, 0.33, barrel, 0.21)
        round_(x, 1.6, 0.33, 0.21, 0.33, barrel, 0.17)
        for z in (0.12, 0.52):
            round_(x, 1.6, z, 0.205, 0.03, BLACK)
        if i in (0, 3):
            room.place(x, 1.57, 'sit', 1 if i == 0 else -1, seat=0.22)
    staff_counter((2.0, 4.2))
    for i in range(3):
        round_(1.5 + i * 0.16, 2.4, 1.12, 0.03, 0.08, GLASS)
    # the doors
    box(5.95, DEEP - 0.12, 0, 0.1, 0.1, 2.2, dark)
    box(7.65, DEEP - 0.12, 0, 0.1, 0.1, 2.2, dark)
    box(5.95, DEEP - 0.12, 2.15, 1.8, 0.1, 0.12, dark)
    box(6.05, DEEP - 0.06, 0, 1.6, 0.02, 2.15, light(
        'street', 'f8d090' if not parts.EVENING else '30386c', 0.9))
    for a in (6.07, 6.87):
        box(a, DEEP - 0.16, 0.55, 0.76, 0.05, 1.1, plank, 0.01)
        for i in range(7):
            o = box(a + 0.08, DEEP - 0.19, 0.65 + i * 0.13, 0.6, 0.05, 0.03,
                    dark)
            o.rotation_euler = (math.radians(30), 0, 0)
    words('SALOON', 6.85, DEEP - 0.16, 2.28, 0.24, BRASS)
    # the piano
    box(8.2, 3.35, 0, 1.6, 0.65, 1.25, dark, 0.02)
    box(8.25, 3.08, 0.68, 1.5, 0.3, 0.07, WHITE)
    for i in range(18):
        box(8.3 + i * 0.08, 3.18, 0.75, 0.035, 0.2, 0.02, BLACK)
    for a in (8.35, 9.65):
        round_(a, 3.4, 1.25, 0.03, 0.14, color('candle', 'f4ecd8'))
        ball(a, 3.4, 1.41, 0.025, WARM)
    round_(9.0, 2.6, 0, 0.16, 0.5, barrel)
    room.place(9.0, 2.55, 'back', 2, 0, True)
    box(8.4, DEEP - 0.09, 1.55, 0.5, 0.02, 0.7, color('wanted', 'e8d4a0',
                                                      0.95))
    words('WANTED', 8.65, DEEP - 0.1, 2.11, 0.105, BLACK)
    box(8.51, DEEP - 0.1, 1.72, 0.28, 0.01, 0.32, color('w dark', '6c5434'))
    words('5000', 8.65, DEEP - 0.1, 1.6, 0.1, BLACK)
    # horns
    ball(9.55, DEEP - 0.12, 1.98, 0.13, LINEN, 1.2)
    for s in (-1, 1):
        last = (9.55 + 0.08 * s, DEEP - 0.14, 2.05)
        for i in range(1, 6):
            at = (9.55 + s * (0.08 + 0.1 * i), DEEP - 0.14, 2.05 + 0.012 * i
                  * i)
            bar(last, at, 0.04 - 0.006 * i, LINEN)
            last = at
    # a table for cards
    round_(10.7, 1.9, 0.7, 0.62, 0.05, dark, sides=36)
    round_(10.7, 1.9, 0.75, 0.54, 0.008, color('felt', '2c6c44', 0.95),
           sides=36)
    round_(10.7, 1.9, 0, 0.08, 0.7, dark)
    for i in range(5):
        o = box(10.35 + i * 0.16, 1.7 + 0.05 * (i % 2), 0.76, 0.09, 0.13,
                0.004, [WHITE, RED][i % 2])
        o.rotation_euler = (0, 0, i)
    for i in range(3):
        round_(10.5 + i * 0.13, 2.1, 0.76, 0.035, 0.04 + 0.03 * i, [
            RED, YELLOW, WHITE][i])
    for x, s in ((9.75, 1), (11.65, -1)):
        chair(x, 1.95, 0, dark, 90 * s)
        room.place(x + 0.02 * s, 1.92, 'sit', s)
    room.place(10.7, 2.75, 'front', 0, 0.76)
    # the wheel
    for x in (3.0, 9.0):
        n = 24
        for i in range(n):
            a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
            bar((x + 0.62 * math.cos(a), 2 + 0.62 * math.sin(a), 2.2),
                (x + 0.62 * math.cos(b), 2 + 0.62 * math.sin(b), 2.2), 0.03,
                dark)
            if i % 4 == 0:
                bar((x, 2, 2.2), (x + 0.62 * math.cos(a), 2 + 0.62
                                 * math.sin(a), 2.2), 0.018, dark)
                round_(x + 0.62 * math.cos(a), 2 + 0.62 * math.sin(a), 2.22,
                       0.035, 0.13, light('oil lamp', 'ffd080', 6), 0.02)
        bar((x, 2, 2.2), (x, 2, HIGH), 0.012, BLACK)
        lamp(x, 1.9, 2.15, 46, 'ffc070', 0.9)
    room.spots(w, 3, 14)
    fill(w / 2, 0, w, 24, 'ffd098')


# A bar in a ship between the stars
def space_bar(w):
    hull = color('hull', 'd4d8dc', 0.35)
    room.shell(w, color('deep hull', '262c3a', 0.5), color('s floor',
                                                           '2c3440', 0.15))
    # round windows with a planet
    for x, r in ((6.9, 0.62), (8.65, 0.8), (10.45, 0.62)):
        disc(x, 1.62, r + 0.12, hull, DEEP - 0.08)
        disc(x, 1.62, r, light('void', '0a1028', 0.6), DEEP - 0.12, 0.03)
        for i in range(26):
            a, b = random.uniform(0, 6.28), r * 0.93 * math.sqrt(
                random.random())
            ball(x + b * math.cos(a), DEEP - 0.15, 1.62 + b * math.sin(a),
                 random.uniform(0.006, 0.014), light('star', 'ffffff', 9))
        for i in range(8):
            a = i * math.pi / 4
            ball(x + (r + 0.06) * math.cos(a), DEEP - 0.13, 1.62 + (r + 0.06)
                 * math.sin(a), 0.022, STEEL)
    disc(8.8, 1.42, 0.42, textured('planet', 'd87838', 'f0c070', 0.8, 2.4,
                                   (0.5, 1, 5)), DEEP - 0.16, 0.02)
    o = ball(8.8, DEEP - 0.19, 1.42, 0.68, light('planet ring', 'f0d8a0',
                                                 1.4))
    o.scale = (1, 0.02, 0.08)
    o.rotation_euler = (0, math.radians(-14), 0)
    # ribs of the ship
    for x in (0.1, 5.75, 11.6):
        box(x, DEEP - 0.25, 0, 0.3, 0.25, HIGH, hull, 0.06)
        box(x + 0.12, DEEP - 0.265, 0.2, 0.06, 0.02, 2.2, light(
            'rib', '50d8ff', 7))
    # the bar: one long curve of light
    box(0.7, 2.3, 0, 4.6, 0.7, 1.0, hull, 0.18)
    for z, c in ((0.12, '50d8ff'), (0.86, 'ff50c0')):
        box(0.85, 2.285, z, 4.3, 0.03, 0.035, light('bar ' + c, c, 9))
    box(0.55, 2.2, 1.0, 4.9, 0.85, 0.06, color('s top', '14181f', 0.1), 0.03)
    for i in range(7):
        x = 1.0 + i * 0.62
        c = ['50ff90', 'ff60c0', '50c0ff', 'ffd040'][i % 4]
        round_(x, DEEP - 0.35, 1.15, 0.13, 1.05, glass('vat', (0.8, 0.95, 1),
                                                       0.75))
        round_(x, DEEP - 0.35, 1.15, 0.115, 0.35 + 0.55 * random.random(),
               light('vat ' + c, c, 2.2))
        for z in (1.1, 2.18):
            round_(x, DEEP - 0.35, z, 0.15, 0.06, STEEL)
    lamp(2.9, 3.2, 1.9, 18, 'a0c0ff', 3, 0.3)
    for i in range(4):
        x = 1.2 + i * 1.15
        round_(x, 1.6, 0.68, 0.2, 0.05, hull)
        round_(x, 1.6, 0.64, 0.17, 0.03, light('seat', '50d8ff', 7))
        round_(x, 1.6, 0, 0.03, 0.66, STEEL)
        if i != 1:
            room.place(x, 1.57, 'sit', 1 if i == 0 else -1, seat=0.24)
        round_(x + 0.3, 2.4, 1.06, 0.01, 0.12, light('drink %d' % (i % 2), [
            '50ff90', 'ff60c0'][i % 2], 3), 0.055)
    # the one behind the bar is a robot
    x = 3.9
    round_(x, 3.2, 0.95, 0.24, 0.5, hull, 0.28)
    ball(x, 3.2, 1.66, 0.21, hull, 0.85)
    box(x - 0.15, 3.0, 1.62, 0.3, 0.04, 0.09, light('visor', '50ffd0', 6),
        0.03)
    bar((x, 3.2, 1.8), (x, 3.2, 1.98), 0.01, STEEL)
    ball(x, 3.2, 2.0, 0.03, light('tip', 'ff4040', 9))
    for s in (-1, 1):
        bar((x + 0.27 * s, 3.15, 1.38), (x + 0.45 * s, 2.95, 1.15), 0.045,
            STEEL)
    staff_counter((1.8,))
    # seats like eggs
    for x, s, c in ((6.75, 1, 'ff70a0'), (8.25, -1, 'ff70a0'),
                    (9.3, 1, '60c0ff'), (10.8, -1, '60c0ff')):
        round_(x, 2.0, 0, 0.24, 0.04, STEEL)
        round_(x, 2.0, 0, 0.04, 0.32, STEEL)
        o = ball(x - 0.13 * s, 2.15, 0.78, 0.48, WHITE)
        o.scale = (0.62, 0.85, 1.05)
        o = ball(x + 0.08 * s, 2.02, 0.72, 0.4, cloth(c))
        o.scale = (0.62, 0.85, 0.95)
        room.place(x + 0.1 * s, 1.68, 'sit', s, 0, seat=0.02)
    for x in (7.5, 10.05):
        round_(x, 1.85, 0.62, 0.4, 0.04, WHITE, sides=36)
        round_(x, 1.85, 0.6, 0.36, 0.02, light('table light', 'ff50c0', 6),
               sides=36)
        round_(x, 1.85, 0, 0.05, 0.6, STEEL, 0.03)
        for a in (-0.15, 0.12):
            round_(x + a, 1.8, 0.66, 0.01, 0.12, light('drink 0', '50ff90',
                                                       3), 0.055)
    words('ZERO G', 3.0, DEEP - 0.55, 2.24, 0.3, light('sign ff70d0',
                                                      'ff70d0', 8))
    for i in range(int(w / 1.5)):
        x = 0.9 + i * 1.5
        box(x, 1.9, HIGH - 0.04, 0.8, 0.08, 0.03, light('s strip', 'c0e0ff',
                                                        6))
        lamp(x + 0.4, 1.9, HIGH - 0.08, 20, 'c0d8ff', 0.8, 0.2)
    room.place(5.9, 1.3, 'talk', -1)
    fill(w / 2, 0, w, 20, 'c0d0ff')


# #pragma mark - hotel rooms


# A hut in the snow
def chalet(w, messy=False):
    log = textured('log', '8c5c34', 'a87444', 0.7, 3, (1, 14, 14), 0.4)
    room.shell(w, log, textured('h floor', '7c5434', '946844', 0.5, 3,
                                (1, 9, 9), 0.2))
    for i in range(9):
        o = round_(0, 0, 0, 0.17, w, log)
        o.rotation_euler = (0, math.radians(90), 0)
        o.location = (w / 2, DEEP - 0.08, 0.17 + i * 0.34)
    room.bed(0.55, 1.8, textured('plaid', '9c2c28', 'b84038', 0.95, 9), log,
             messy)
    fur = textured('fur', 'd8ccb4', 'f0e8d4', 0.98, 50, bump=1.0)
    box(0.6, 2.0, 0.53, 1.7, 0.75, 0.09, fur, 0.04)
    for s in (0.75, 1.0):
        bar((1.45 - s * 0.55, DEEP - 0.3, 1.45), (1.45 + s * 0.55, DEEP
                                                 - 0.32, 2.2), 0.022, RED)
        bar((1.45 + s * 0.55, DEEP - 0.3, 1.45), (1.45 - s * 0.55, DEEP
                                                 - 0.32, 2.2), 0.022, RED)
    stone = textured('field stone', '6c6860', '98948a', 0.95, 5, bump=1.0)
    fireplace(3.0, 1.35, stone)
    box(3.2, DEEP - 0.35, 1.18, 0.95, 0.3, 2.0, stone, 0.02)
    box(4.62, DEEP - 0.3, 0.92, 1.2, 0.1, 1.3, textured(
        'pine', 'd0a468', 'e0b87c', 0.5, 3, (1, 10, 10), 0.1), 0.02)
    box(4.72, DEEP - 0.32, 1.02, 1.0, 0.03, 1.1, light('alp sky', 'a8d0f0'
        if not parts.EVENING else '283460', 0.8))
    for a, h, q in ((4.95, 0.55, 0.36), (5.4, 0.78, 0.42)):
        o = round_(a, DEEP - 0.3, 1.02, q, h, light(
            'alp', 'f4f8ff' if not parts.EVENING else '7080a8', 0.8), 0.01, 4)
        o.scale = (0.75, 0.08, 1)
    box(5.2, DEEP - 0.36, 1.02, 0.045, 0.05, 1.1, OAK)
    box(4.72, DEEP - 0.36, 1.55, 1.0, 0.05, 0.045, OAK)
    for i in range(12):
        ball(4.76 + i * 0.08, DEEP - 0.36, 1.03, 0.06, color('snow', 'f4f8ff'))
    o = ball(3.75, 1.35, 0.03, 0.7, fur)
    o.scale = (1.2, 0.65, 0.05)
    room.table(4.7, 2.7, 0.75, 0.6, log, 0.5)
    round_(5.05, 2.95, 0.5, 0.045, 0.1, RED)
    pendant(3.0, 2.1, 2.05, 34, color('copper', 'b06840', 0.3, 1.0))
    room.place(4.4, 1.7, 'hold', -1)
    room.place(2.9, 1.5, 'stand', 1)
    room.spots(w, 2.9, 18)
    fill(w / 2, 0, w, 18, 'ffd098')


# A tent of cloth in the grass
def safari(w, messy=False):
    canvas = textured('canvas', 'd0b888', 'dcc698', 0.95, 40, bump=0.3)
    brown = textured('camp wood', '5c3820', '74492c', 0.4, 3, (1, 12, 12))
    room.shell(w, canvas, textured('camp floor', '94704a', 'a88258', 0.7, 3,
                                   (1, 8, 8), 0.3))
    # the roof of cloth hangs from the middle
    for i in range(13):
        x = 0.05 + i * (w - 0.1) / 12
        t = abs(i - 6) / 6
        box(x - 0.02, 0.6, HIGH - 0.35 - 0.5 * t, 0.05, 3.5, 0.03, brown)
    for s in (-1, 1):
        o = box(0, 0, 0, w / 2 + 0.05, 3.6, 0.02, canvas)
        o.location = (w / 2 if s > 0 else 0, 0.5, HIGH - 0.33 if s > 0
                      else HIGH - 0.85)
        o.rotation_euler = (0, math.radians(9.8 * s), 0)
    # open at the back: the plain with a tree
    view = light('plain sky', 'f8c878' if not parts.EVENING else '40305c',
                 0.95)
    box(3.55, DEEP - 0.08, 0.35, 2.1, 0.03, 1.85, view)
    box(3.55, DEEP - 0.1, 0.35, 2.1, 0.02, 0.5, light('plain', 'c89440'
        if not parts.EVENING else '2c2438', 0.7))
    disc(5.1, 1.2, 0.19, light('low sun', 'fff0c0', 2.5), DEEP - 0.085, 0.01)
    bar((4.2, DEEP - 0.13, 0.8), (4.25, DEEP - 0.13, 1.35), 0.025, BLACK)
    o = ball(4.25, DEEP - 0.12, 1.42, 0.42, color('acacia', '4c4c20', 0.9))
    o.scale = (1.1, 0.05, 0.28)
    for a in (3.5, 5.62):
        box(a, DEEP - 0.16, 0.3, 0.07, 0.08, 1.95, brown)
    curtain(3.25, 0.1, 0.32, 2.2, canvas)
    curtain(5.62, 0.1, 0.3, 2.2, canvas)
    # the bed, with a net over it
    room.bed(0.75, 1.75, cloth('b87c48', 'c88c58'), brown, messy)
    net = glass('net', (0.98, 0.97, 0.92), 0.72)
    for i in range(20):
        a = i / 19
        bar((1.62, 2.8, 2.42), (0.6 + 2.05 * a, 1.95, 0.5), 0.016, net)
    round_(1.62, 2.8, 2.38, 0.3, 0.05, brown)
    # a trunk, zebra on the floor, a lantern
    box(0.9, 1.15, 0, 1.4, 0.55, 0.45, textured('trunk', '6c4020', '84542c',
                                                0.5, 8), 0.03)
    for a in (1.15, 1.95):
        box(a, 1.14, 0, 0.07, 0.57, 0.46, BRASS, 0.004)
    zebra = wallpaper('zebra', 'f0ece0', '24201c', 0.11)
    o = ball(4.1, 1.5, 0.03, 0.75, zebra)
    o.scale = (1.25, 0.65, 0.04)
    swivel_chair = brown
    for a in (3.55, 4.1):
        bar((a, 2.55, 0), (7.65 - a, 2.75, 0.5), 0.02, swivel_chair)
        bar((a, 2.95, 0), (7.65 - a, 2.8, 0.5), 0.02, swivel_chair)
    box(3.5, 2.5, 0.45, 0.65, 0.5, 0.04, canvas, 0.01)
    box(3.5, 2.98, 0.5, 0.65, 0.04, 0.45, canvas, 0.01)
    room.place(3.82, 2.6, 'front', 0)
    for x, z in ((2.95, 2.05), (0.3, 1.9)):
        round_(x, 2.4, z, 0.08, 0.2, light('lantern warm', 'ffc060', 5))
        round_(x, 2.4, z + 0.2, 0.1, 0.04, BLACK, 0.03)
        round_(x, 2.4, z - 0.03, 0.1, 0.03, BLACK)
        bar((x, 2.4, z + 0.2), (x, 2.4, HIGH - 0.3), 0.008, BLACK)
        lamp(x, 2.3, z - 0.05, 26, 'ffc060', 0.3)
    room.place(3.1, 1.3, 'talk', 1)
    fill(w / 2, 0, w, 26, 'ffd8a0')


# Berths in a wall, each with its own light
def capsules(w, messy=False):
    shell_ = color('pod', 'eceef0', 0.25)
    room.shell(w, color('pod wall', '3c4454', 0.6), color('pod floor',
                                                        '5c6470', 0.15))
    glows = ['50c8ff', 'ff70b0', 'ffc050', '70e0a0', 'b080ff', '50c8ff']
    for i in range(3):
        for r in range(2):
            x, z = 0.2 + i * 1.42, 0.25 + r * 1.08
            c = glows[i * 2 + r]
            box(x, 2.6, z, 1.36, 1.55, 1.02, shell_, 0.1)
            box(x + 0.12, 2.56, z + 0.12, 1.12, 0.1, 0.78, color(
                'pod dark', '1c2028'), 0.09)
            box(x + 0.17, 2.52, z + 0.17, 1.02, 0.07, 0.68, light(
                'pod in ' + c, c, 0.55), 0.08)
            box(x + 0.17, 2.46, z + 0.17, 1.02, 0.12, 0.13, LINEN, 0.05)
            box(x + 0.72 if messy else x + 0.17, 2.44, z + 0.24, 0.55, 0.12,
                0.1, cloth('6c88a8' if r else 'a8687c'), 0.04)
            box(x + 0.93, 2.44, z + 0.28, 0.24, 0.1, 0.1, WHITE, 0.04)
            box(x + 0.17, 2.5, z + 0.8, 1.02, 0.03, 0.02, light(
                'edge ' + c, c, 8))
            words(str(i * 2 + r + 1), x + 0.28, 2.42, z + 0.6, 0.16, WHITE)
    for a in (1.58, 3.0):
        for b in (-0.09, 0.09):
            bar((a + b, 2.35, 0), (a + b, 2.35, 2.05), 0.014, STEEL)
        for i in range(6):
            bar((a - 0.09, 2.35, 0.3 + i * 0.3), (a + 0.09, 2.35, 0.3 + i
                                                 * 0.3), 0.012, STEEL)
    # lockers, a mirror, a place to sit
    for i in range(3):
        for r in range(3):
            box(4.62 + i * 0.42, 3.6, 0.1 + r * 0.7, 0.4, 0.5, 0.68, color(
                'locker', ['f0c040', 'eceef0', '50a8d0'][(i + r) % 3], 0.4),
                0.02)
            ball(4.92 + i * 0.42, 3.59, 0.44 + r * 0.7, 0.02, STEEL)
    round_(5.2, 2.3, 0, 0.36, 0.42, cloth('f0c040'), sides=36)
    room.place(5.2, 2.2, 'front', 0)
    room.place(3.9, 1.4, 'stand', -1)
    room.place(2.2, 1.6, 'back', 2)
    for x in (1.4, 4.4):
        box(x - 0.6, 1.9, HIGH - 0.04, 1.2, 0.08, 0.03, COOL)
        lamp(x, 1.8, HIGH - 0.1, 40, 'e0ecff', 1.1, 0.2)
    if messy:
        for i in range(4):
            box(4.0 + 0.4 * i, 1.2 + 0.2 * (i % 2), 0.02, 0.4, 0.35, 0.08,
                WHITE, 0.04)
    fill(w / 2, 0, w, 20, 'e0e8ff')


SETS = [('fast-new', [big_bun, clucky, square_deal, starlite], 14),
        ('home-new', [tatami, memphis, grandmother, student], 9),
        ('restaurant-new', [sushi_belt, brasserie, jungle], 15),
        ('pub-new', [tiki, saloon, space_bar], 12),
        ('hotel-new', [chalet, safari, capsules], 6)]


def rooms():
    return [(name, lambda w, k, makes=makes: makes[k](w), w, 1, len(makes))
            for name, makes, w in SETS]
