# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Makes the pictures of the game from what rooms.py and figures.py rendered:
#
#   python3 pack.py <folder of the renders> <folder of the game's pictures>
#       WebP, large and small (a quarter)
#   python3 pack.py --raw <folder of the game's pictures> <folder>
#       for tests/towerup_picture.cpp
#
# Needs Pillow.

import concurrent.futures
import glob
import os
import struct
import sys

from PIL import Image

SMALL = 4


def pack_one(job):
    path, out, small = job
    image = Image.open(path).convert('RGBA')
    if image.getextrema()[3][0] == 255:
        image = image.convert('RGB')
    image.save(out, 'WEBP', quality=90, method=6)
    half = image.convert('RGBa') if image.mode == 'RGBA' else image
    half = half.resize((image.width // SMALL, image.height // SMALL),
                       Image.LANCZOS).convert(image.mode)
    half.save(small, 'WEBP', quality=94, method=6)


def pack(source, folder):
    for size in ('large', 'small'):
        os.makedirs(os.path.join(folder, size), exist_ok=True)
    files = glob.glob(os.path.join(source, '*.png')) \
        + glob.glob(os.path.join(source, 'people', 'person-*.png')) \
        + [path for name in ('builder', 'cleaner', 'dog', 'cat') for path
           in glob.glob(os.path.join(source, 'people', name + '-*.png'))]
    jobs = []
    for path in sorted(files):
        name = os.path.splitext(os.path.basename(path))[0] + '.webp'
        out = os.path.join(folder, 'large', name)
        small = os.path.join(folder, 'small', name)
        if os.path.exists(small) \
                and os.path.getmtime(small) > os.path.getmtime(path):
            continue
        jobs.append((path, out, small))
    # not on every processor: the renders may still run
    with concurrent.futures.ProcessPoolExecutor(6) as pool:
        for job, _ in zip(jobs, pool.map(pack_one, jobs)):
            print(os.path.basename(job[0]))


def raw(folder, out):
    for path in glob.glob(os.path.join(folder, '*', '*.webp')):
        size = os.path.basename(os.path.dirname(path))
        name = os.path.splitext(os.path.basename(path))[0] + '.raw'
        target = os.path.join(out, size, name)
        if os.path.exists(target) \
                and os.path.getmtime(target) > os.path.getmtime(path):
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        image = Image.open(path).convert('RGBA')
        with open(target, 'wb') as file:
            file.write(struct.pack('<II', *image.size))
            file.write(image.tobytes('raw', 'BGRA'))


if __name__ == '__main__':
    if sys.argv[1] == '--raw':
        raw(sys.argv[2], sys.argv[3])
    else:
        pack(sys.argv[1], sys.argv[2])
