# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Renders the people of TowerUp: for each a sheet with 14 pictures beside each
# other, 192 x 272 pixels each, seen like the rooms. They look to the right;
# the game mirrors them. Run with Blender 4.5:
#
#   MAKEHUMAN=<folder> blender -b --factory-startup -P figures.py -- \
#       <folder> <samples> <part>/<parts> [number ...]

import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
bpy.ops.wm.read_factory_settings(use_empty=True)

import numpy as np  # noqa: E402
from people import person, rgb, walking  # noqa: E402

TILT = math.radians(9)
PIXELS = 128
WIDE, HIGH = 192, 272
FOOT = 24	# pixels between the feet and the lower edge

F, M = 'female', 'male'
A, B, C = 'african', 'asian', 'caucasian'


def p(sex, age, origin, top, bottom, hair, style, **more):
    return dict(sex=sex, age=age, origin=origin, top=top, bottom=bottom,
                hair=hair, style=style, **more)


# The order is that of the enum in People.h: 16 visitors, residents and
# workers, 4 children, and who works for the tower.
PEOPLE = [
    p(F, 'young', C, 'c89a4c', '30384c', 'b8783c', 'bun', skin=2),
    p(M, 'young', A, '4868b0', '30303c', '15100e', 'crop'),
    p(F, 'young', B, 'e8e0d0', '3b4a68', '14100e', 'long'),
    p(M, 'young', C, 'e8e8e4', '30303c', '5a3420', 'short', jacket='384858'),
    p(F, 'young', A, 'e8b030', '202028', '1a1210', 'curly', skirt=True),
    p(M, 'young', B, '6c8a54', '6e6456', '14100e', 'short', heavy=0.5),
    p(F, 'old', C, '7a5c8c', '4a4438', 'd0d0d4', 'bun', heavy=0.4),
    p(M, 'old', A, 'c8bca4', '3a3a40', 'a8a8ac', 'crop', jacket='5c5248'),
    p(F, 'young', C, 'd8d0c0', '30384c', '8c3b2e', 'long', jacket='8c3b34'),
    p(M, 'young', A, 'a8443a', '3b4a68', '15100e', 'crop', skin=2),
    p(F, 'young', B, 'f0f0ec', '30303c', '14100e', 'bun', skirt=True),
    p(M, 'young', C, '3a6a84', '705840', 'c89858', 'short', skin=2),
    p(F, 'young', A, 'e8e8e4', '202028', '1a1210', 'bun', jacket='384858',
      skin=1),
    p(M, 'old', C, '5a7a78', '4a4438', 'c8c8cc', 'short'),
    p(F, 'old', B, 'c86848', '4a3a5c', 'a8a8ac', 'short', skirt=True),
    p(M, 'young', B, 'd8d8d4', '202028', '14100e', 'crop', jacket='2b2f3a'),
    p(F, 'child', C, 'e8b030', '4868b0', 'a8683c', 'long'),
    p(M, 'child', A, 'c84840', '3b4a68', '1a1210', 'crop'),
    p(F, 'child', B, '7ab0a0', '705840', '14100e', 'long'),
    p(M, 'child', C, '4c8cc0', '4a4438', '6b4326', 'short'),
    p(F, 'young', C, '6aa8b8', '3c6a80', '6b4326', 'bun'),	# cleaner
    p(M, 'young', A, '2c3a58', '1c2438', '15100e', 'crop', heavy=0.3),
    # guard
    p(F, 'young', B, 'f0f4f4', 'd8e4e0', '14100e', 'bun'),	# nurse
    p(M, 'young', C, 'e07828', '3a4660', '5a3420', 'short'),	# mechanic
    p(M, 'young', C, 'f4f4f0', '2b2f3a', '3a2418', 'short', heavy=0.4),
    # cook
    p(F, 'young', A, '2b2f3a', '2b2f3a', '1a1210', 'curly'),	# waiter
]

# Who builds. Their sheet has eight pictures more.
BUILDERS = [
    p(M, 'young', C, '3a4a68', '4a4438', '5a3420', 'crop', helmet='f2c010',
      vest='f06a18', shoes='6a4a2c', heavy=0.3),
    p(F, 'young', A, '4a5058', '2c3a58', '1a1210', 'crop', helmet='f0f0ec',
      vest='c8e020', shoes='6a4a2c'),
    p(M, 'young', B, '8a3c34', '3a3a40', '14100e', 'crop', helmet='2c6cb8',
      vest='f06a18', shoes='3a2c20'),
    p(M, 'old', C, '55605a', '3b4a68', 'c8c8cc', 'crop', helmet='f2c010',
      vest='c8e020', shoes='6a4a2c', heavy=0.5),
]
WORK = [('strike', 'hammer'), ('struck', 'hammer'), ('kneel', 'torch'),
        ('reach', 'drill'), ('carry', None), ('signal', None)]

# Who cleans the windows, with two pictures more
CLEANERS = [
    p(M, 'young', B, '4ca0d0', '2c4a78', '14100e', 'crop', helmet='f0f0ec',
      shoes='2c3038'),
    p(F, 'young', C, '4ca0d0', '2c4a78', 'b8783c', 'bun', helmet='f0f0ec',
      shoes='2c3038'),
]
WASH = [('wipe', 'squeegee'), ('carry', 'bucket')]

# Eight of a step, and one for each value of "Doing" after kStand in Places.h
SIDE = 72
PICTURES = [(walking(i / 8), SIDE) for i in range(8)] + [
    ('stand', 24), ('talk', SIDE - 6), ('hold', 40), ('sit', SIDE),
    ('sit', 8), ('work', 172)]


def main(folder, samples, part, wanted):
    scene = bpy.context.scene
    world = scene.world = bpy.data.worlds.new('world')
    world.use_nodes = True
    b = world.node_tree.nodes['Background']
    b.inputs['Color'].default_value = (*rgb('f0ece4'), 1)
    b.inputs['Strength'].default_value = 0.75
    for at, power, size, color in (((1.5, -3, 4.5), 190, 2.5, 'fff0dc'),
                                   ((-3, -1, 3.0), 60, 2.0, 'dce8ff'),
                                   ((0.5, 3, 3.5), 90, 1.5, 'fff4e4')):
        light = bpy.data.lights.new('lamp', 'AREA')
        light.energy, light.size, light.color = power, size, rgb(color)
        o = bpy.data.objects.new('lamp', light)
        o.location = at
        d = [t - v for t, v in zip((0, 0, 1), at)]
        o.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0,
                            math.atan2(d[1], d[0]) - math.pi / 2)
        scene.collection.objects.link(o)
    camera = bpy.data.cameras.new('camera')
    camera.type = 'ORTHO'
    camera.ortho_scale = max(WIDE, HIGH) / PIXELS
    o = bpy.data.objects.new('camera', camera)
    middle = (HIGH / 2 - FOOT) / PIXELS / math.cos(TILT)
    o.location = (0, -30 * math.cos(TILT), middle + 30 * math.sin(TILT))
    o.rotation_euler = (math.radians(90) - TILT, 0, 0)
    scene.collection.objects.link(o)
    scene.camera = o
    r, c = scene.render, scene.cycles
    r.engine = 'CYCLES'
    c.samples, c.use_denoising, c.use_adaptive_sampling = samples, True, True
    c.max_bounces = 4
    r.resolution_x, r.resolution_y = WIDE, HIGH
    r.film_transparent = True
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.view_settings.exposure = -0.55
    keep = set(bpy.data.objects)
    which, of = part
    everyone = [('person-%02d' % i, look, [(q, s, None) for q, s in PICTURES])
                for i, look in enumerate(PEOPLE)]
    everyone += [('builder-%d' % i, look, [(q, s, None) for q, s in PICTURES]
                  + [(q, SIDE, tool) for q, tool in WORK])
                 for i, look in enumerate(BUILDERS)]
    everyone += [('cleaner-%d' % i, look, [(q, s, None) for q, s in PICTURES]
                  + [(q, SIDE, tool) for q, tool in WASH])
                 for i, look in enumerate(CLEANERS)]
    for number, (name, look, pictures) in enumerate(everyone):
        if number % of != which or wanted and name not in wanted:
            continue
        path = os.path.join(folder, name + '.png')
        if os.path.exists(path):
            continue
        start = time.time()
        sheet = np.zeros((HIGH, WIDE * len(pictures), 4), np.float32)
        for i, (pose, turn, tool) in enumerate(pictures):
            person((0, 0, 0), turn, pose=pose, tool=tool, **look)
            r.filepath = os.path.join(folder, 'part-%02d.png' % number)
            bpy.ops.render.render(write_still=True)
            image = bpy.data.images.load(r.filepath)
            image.alpha_mode = 'STRAIGHT'
            sheet[:, i * WIDE:(i + 1) * WIDE] = np.array(
                image.pixels[:]).reshape(HIGH, WIDE, 4)
            bpy.data.images.remove(image)
            for o in list(bpy.data.objects):
                if o not in keep:
                    bpy.data.objects.remove(o)
        os.remove(r.filepath)
        out = bpy.data.images.new('sheet', sheet.shape[1], HIGH, alpha=True)
        out.alpha_mode = 'STRAIGHT'
        out.pixels = sheet.ravel()
        out.filepath_raw = path
        out.file_format = 'PNG'
        out.save()
        bpy.data.images.remove(out)
        print('Made %s in %.0f s' % (path, time.time() - start), flush=True)


args = sys.argv[sys.argv.index('--') + 1:]
a, b = args[2].split('/')
main(args[0], int(args[1]), (int(a), int(b)), args[3:])
