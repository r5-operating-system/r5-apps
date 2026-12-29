#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""Makes the levels of Abombniball: AbombLevels.cpp.

A level begins with a shape. A way for the ball is laid over it first, and
the floor follows from that way, so that every level can be done. The
numbers are always the same: run it again and the file does not change.

    make-levels.py            writes the file
    make-levels.py --check    fails when the file is not up to date
"""

import math
import pathlib
import sys

SIDE = 10
STEPS = {"l": (-1, 0), "r": (1, 0), "u": (0, -1), "d": (0, 1)}
PUSHES = {"l": "<", "r": ">", "u": "^", "d": "v"}
TARGET = pathlib.Path(__file__).with_name("AbombLevels.cpp")


class Dice:
    """Numbers that are the same with every version of Python."""

    def __init__(self, seed):
        self.state = seed * 2654435761 % 2**32 or 1

    def below(self, count):
        self.state ^= self.state << 13 & 0xffffffff
        self.state ^= self.state >> 17
        self.state ^= self.state << 5 & 0xffffffff
        return self.state % count

    def chance(self, percent):
        return self.below(100) < percent


# Shapes: whether a square belongs to it, from -4.5 to 4.5 both ways
SHAPES = {
    "plain": lambda x, y: abs(x) < 3 and abs(y) < 3,
    "square": lambda x, y: abs(x) < 4 and abs(y) < 4,
    "full": lambda x, y: True,
    "ring": lambda x, y: max(abs(x), abs(y)) > 2,
    "round": lambda x, y: x * x + y * y < 23,
    "diamond": lambda x, y: abs(x) + abs(y) < 6,
    "plus": lambda x, y: min(abs(x), abs(y)) < 2,
    "cross": lambda x, y: abs(abs(x) - abs(y)) < 2,
    "bars": lambda x, y: int(y + 4.5) % 3 != 2,
    "islands": lambda x, y: abs(x) != 1.5 and abs(y) != 1.5,
    "stairs": lambda x, y: abs(x - y) < 4,
    "hourglass": lambda x, y: abs(x) < abs(y) + 1.1,
    "heart": lambda x, y: (abs(x) + max(y, -1.6) < 4.6
                           and not (y < -4 and abs(abs(x) - 2.5) > 1.1)),
    "checks": lambda x, y: int(x + 4.5) // 2 % 2 == int(y + 4.5) // 2 % 2
    or abs(x) < 1 or abs(y) < 1,
    "frame": lambda x, y: max(abs(x), abs(y)) > 4
    or max(abs(x), abs(y)) < 2 or min(abs(x), abs(y)) < 1,
    "zigzag": lambda x, y: int(y + 4.5) % 2 == 0
    or (x > 4 if int(y + 4.5) % 4 == 1 else x < -4),
}

# Shape, bombs, moves, percent jumps, percent arrows, percent of the unused
# floor that stays, seconds to think
LEVELS = [
    ("plain", 3, 14, 0, 0, 100, 14),
    ("plus", 3, 18, 0, 0, 100, 12),
    ("bars", 3, 18, 14, 0, 100, 12),
    ("ring", 4, 24, 0, 8, 100, 11),
    ("square", 4, 26, 0, 0, 70, 11),
    ("islands", 4, 26, 20, 0, 100, 10),
    ("diamond", 5, 28, 6, 8, 80, 10),
    ("round", 5, 32, 0, 10, 60, 10),
    ("stairs", 5, 32, 8, 8, 80, 9),
    ("cross", 5, 32, 14, 0, 70, 9),
    ("heart", 6, 34, 6, 10, 70, 9),
    ("zigzag", 5, 36, 12, 6, 80, 9),
    ("hourglass", 6, 36, 8, 10, 60, 8),
    ("checks", 6, 38, 14, 8, 60, 8),
    ("full", 6, 42, 0, 10, 40, 8),
    ("frame", 7, 42, 12, 10, 60, 8),
    ("islands", 7, 42, 24, 12, 50, 7),
    ("round", 7, 44, 8, 12, 30, 7),
    ("bars", 8, 46, 16, 12, 40, 7),
    ("diamond", 8, 46, 10, 14, 20, 6),
    ("checks", 8, 50, 16, 12, 30, 6),
    ("square", 8, 50, 10, 14, 10, 6),
    ("ring", 9, 54, 12, 14, 20, 5),
    ("full", 10, 60, 14, 14, 15, 5),
]


def walk(dice, floor, moves, jumps, arrows):
    """A way over the floor: the squares, the moves, and the arrows."""
    squares = sorted(floor)
    at = squares[dice.below(len(squares))]
    way = [at]
    signs = []
    pushed = {}
    visits = {at: 1}
    while len(signs) < moves:
        if at in pushed:
            sign = pushed[at]
        else:
            choices = []
            for name, (dx, dy) in STEPS.items():
                for reach in (1, 2):
                    to = (at[0] + dx * reach, at[1] + dy * reach)
                    seen = visits.get(to, 0)
                    if to not in floor or seen > 1:
                        continue
                    weight = 1 if seen else 6
                    # On in the same direction looks better than a tangle.
                    if signs and signs[-1].lower() == name:
                        weight *= 2
                    if reach == 2:
                        if not jumps:
                            continue
                        choices += [name.upper()] * (weight if
                                                     dice.chance(jumps) else 0)
                    else:
                        choices += [name] * weight
            if not choices:
                return None
            sign = choices[dice.below(len(choices))]
            if len(way) > 1 and visits[at] == 1 and dice.chance(arrows):
                pushed[at] = sign
        dx, dy = STEPS[sign.lower()]
        reach = 2 if sign.isupper() else 1
        at = (at[0] + dx * reach, at[1] + dy * reach)
        if at not in floor:
            return None
        way.append(at)
        signs.append(sign)
        visits[at] = visits.get(at, 0) + 1
        if visits[at] > 3:
            return None
    if at in pushed:
        return None
    return way, signs, pushed, visits


def place_bombs(way, pushed, count):
    """The moves that end on a bomb: spread over the way, the last at its
    end, and on no square where the ball was before."""
    first = {}
    for i, square in enumerate(way):
        first.setdefault(square, i)
    free = [i for square, i in first.items() if i > 1 and square not in pushed]
    end = len(way) - 1
    if first[way[end]] != end:
        return None
    result = []
    for number in range(1, count):
        wish = end * number / count
        left = [i for i in free if i < end - 1
                and (not result or i > result[-1] + 1)]
        if not left:
            return None
        result.append(min(left, key=lambda i: (abs(i - wish), i)))
    return result + [end]


def make(number, level):
    shape, count, moves, jumps, arrows, rest, think = level
    floor = {(x, y) for x in range(SIDE) for y in range(SIDE)
             if SHAPES[shape](x - 4.5, y - 4.5)}
    dice = Dice(number + 1)
    best = None
    for _ in range(1000):
        found = walk(dice, floor, moves, jumps, arrows)
        if found is None:
            continue
        way, signs, pushed, visits = found
        bombs = place_bombs(way, pushed, count)
        paid = sum(1 for i, sign in enumerate(signs)
                   if sign.isupper() and way[i] not in pushed)
        if bombs is None or (jumps and paid == 0) or (arrows and not pushed):
            continue
        # The way that comes nearest to all corners of the shape
        score = len(visits) + 3 * len(pushed)
        if best is None or score > best[0]:
            best = score, way, signs, pushed, visits, bombs, paid
    if best is None:
        sys.exit(f"level {number + 1}: no way found")
    _, way, signs, pushed, visits, bombs, paid = best

    tiles = []
    for y in range(SIDE):
        for x in range(SIDE):
            square = (x, y)
            times = visits.get(square, 0)
            band = "bgr"[int(max(abs(x - 4.5), abs(y - 4.5))) % 3]
            if square in pushed:
                sign = pushed[square]
                tiles.append(sign if sign.isupper() else PUSHES[sign])
            elif times > 2 or square == way[0] and times:
                tiles.append("s")
            elif times == 2:
                tiles.append("2")
            elif times or square in floor and dice.chance(rest):
                tiles.append(band)
            else:
                tiles.append(".")
    seconds = []
    before = 0
    for bomb in bombs:
        seconds.append(math.ceil((bomb - before) * 0.7 + think))
        before = bomb
    way_signs = "".join(sign for i, sign in enumerate(signs)
                        if way[i] not in pushed)
    rows = ["".join(tiles[y * SIDE:(y + 1) * SIDE]) for y in range(SIDE)]
    places = [f"{{ {way[bomb][0]}, {way[bomb][1]}, {time} }}"
              for bomb, time in zip(bombs, seconds)]
    return rows, way[0], paid, places, way_signs


def text():
    lines = ["""/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The levels of Abombniball. Made by make-levels.py: change that file.
 */


#include "AbombLevels.h"


const AbombLevel kAbombLevels[kAbombLevelCount] = {"""]
    for number, level in enumerate(LEVELS):
        rows, start, jumps, bombs, way = make(number, level)
        lines.append(f"\t// {number + 1}: {level[0]}\n\t{{")
        lines += [f'\t\t"{row}"' + ("," if row is rows[-1] else "")
                  for row in rows]
        lines.append(f"\t\t{start[0]}, {start[1]}, {jumps}, {len(bombs)},")
        lines.append("\t\t{")
        for i in range(0, len(bombs), 4):
            end = "," if i + 4 < len(bombs) else ""
            lines.append("\t\t\t" + ", ".join(bombs[i:i + 4]) + end)
        lines.append("\t\t},")
        lines.append(f'\t\t"{way}"')
        lines.append("\t}" + ("," if number + 1 < len(LEVELS) else ""))
    return "\n".join(lines) + "\n};\n"


def main():
    made = text()
    if "--check" in sys.argv[1:]:
        if TARGET.read_text(encoding="utf-8") != made:
            sys.exit("AbombLevels.cpp is not up to date: run make-levels.py")
        print("levels: ok")
        return
    TARGET.write_text(made, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
