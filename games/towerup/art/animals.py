# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Renders the pets of TowerUp: for each a sheet with 11 pictures beside each
# other, 176 x 144 pixels each, seen like the rooms: eight of a step, standing,
# sitting and lying. They look to the right; the game mirrors them.
#
#   blender -b --factory-startup -P animals.py -- <folder> <samples> [name ...]

import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
bpy.ops.wm.read_factory_settings(use_empty=True)

import numpy as np  # noqa: E402
from parts import ball, material, rgb, round_, textured  # noqa: E402

TILT = math.radians(9)
PIXELS = 128
WIDE, HIGH = 176, 144
FOOT = 16

# "leg", "long" and "thick" are parts of the height of a dog of 0.62 meters.
PETS = {
    'dog-0': dict(size=0.62, coat=('c89858', 'e0b87c'), ears='hang'),
    'dog-1': dict(size=0.46, coat=('5c2c18', '84452a'), ears='hang', leg=0.34,
                  long=1.55, thick=0.86, snout=1.3),
    'dog-2': dict(size=0.40, coat=('dcd8d0', 'f8f6f0'), ears='up', curly=True,
                  thick=1.2, snout=0.8),
    'dog-3': dict(size=0.60, coat=('18181c', 'f0ece4'), ears='half',
                  spots=5.5, tail=1.3),
    'cat-0': dict(size=0.33, coat=('c86c28', 'f0a858'), cat=True, spots=26),
    'cat-1': dict(size=0.33, coat=('17171b', '26262c'), cat=True),
    'cat-2': dict(size=0.33, coat=('5c5c64', 'a8a8b0'), cat=True, spots=24),
}


def line(points, radii, n=9):
    out = []
    for (a, b), (r, s) in zip(zip(points, points[1:]), zip(radii, radii[1:])):
        for i in range(n):
            t = i / n
            out.append((tuple(p + (q - p) * t for p, q in zip(a, b)),
                        r + (s - r) * t))
    out.append((points[-1], radii[-1]))
    return out


# One smooth skin around all of these balls
def skin(balls, mat, unit, curly=False):
    v, f = [], []
    around, up = 14, 8
    for (x, y, z), r in balls:
        at = len(v)
        for i in range(up + 1):
            p = math.pi * i / up
            for j in range(around):
                q = 2 * math.pi * j / around
                v.append((x + r * math.sin(p) * math.cos(q),
                          y + r * math.sin(p) * math.sin(q),
                          z + r * math.cos(p)))
        for i in range(up):
            for j in range(around):
                k = (j + 1) % around
                f.append((at + i * around + j, at + (i + 1) * around + j,
                          at + (i + 1) * around + k, at + i * around + k))
    mesh = bpy.data.meshes.new('skin')
    mesh.from_pydata(v, [], f)
    mesh.materials.append(mat)
    o = bpy.data.objects.new('skin', mesh)
    bpy.context.scene.collection.objects.link(o)
    one = o.modifiers.new('one', 'REMESH')
    one.mode, one.voxel_size, one.use_smooth_shade = 'VOXEL', unit * 0.017, \
        True
    soft = o.modifiers.new('soft', 'SMOOTH')
    soft.iterations = 7
    if curly:
        noise = bpy.data.textures.new('curls', 'CLOUDS')
        noise.noise_scale = 0.022
        curls = o.modifiers.new('curls', 'DISPLACE')
        curls.texture, curls.texture_coords = noise, 'GLOBAL'
        curls.strength = 0.035
    return o


def pet(pose, size, coat, ears='up', leg=0.52, long=1.0, thick=1.0, snout=1.0,
        tail=1.0, curly=False, cat=False, spots=8):
    u = size
    fur = textured('fur ' + coat[0], *coat, 0.85, spots, bump=0.35)
    if spots != 8 and not cat:
        ramp = [n for n in fur.node_tree.nodes if n.type == 'VALTORGB'][0]
        ramp.color_ramp.elements[0].position = 0.47
        ramp.color_ramp.elements[1].position = 0.5
    dark = material('nose', rgb('d88c84' if cat else '141416'), 0.25)
    eye = material('eye', rgb('8ca830' if cat else '1c100a'), 0.08)
    black = material('pupil', rgb('0a0a0c'), 0.05)
    body = long * u * (0.98 if cat else 0.80)
    hip = leg * u
    r = 0.165 * u * thick * (1.08 if cat else 1.06)
    chest, back = (0, 0, hip + r * 0.9), (-body, 0, hip + r * 0.95)
    drop = 0.0
    if pose == 'sit':
        back = (-body * 0.55, 0, r * 1.1)
        chest = (0, 0, hip + r * 1.0)
    elif pose == 'lie':
        chest, back = (0, 0, r * 0.95), (-body, 0, r * 0.95)
        drop = 1.0
    middle = tuple((a + b) / 2 for a, b in zip(chest, back))
    middle = (middle[0], 0, middle[2] + r * (0.04 if pose != 'sit' else 0.25))
    balls = line([chest, middle, back], [r * 1.2, r * (1.12 if cat else 0.86),
                                         r * 1.04], 12)
    # The legs: from the hip or the shoulder to the knee and to the foot
    thin = 0.056 * u
    for front in (True, False):
        for side in (-1, 1):
            root = chest if front else back
            y = side * r * 0.62
            swing = bend = 0.0
            if isinstance(pose, float):
                t = pose + (0 if front else 0.5) + (0 if side < 0 else 0.5)
                a = 2 * math.pi * t
                swing = 0.5 * math.sin(a)
                bend = 0.75 * max(0.0, math.cos(a))
            top = (root[0] + (0.02 if front else -0.03) * u, y,
                   root[2] - r * 0.25)
            if drop or pose == 'sit' and not front:
                reach = 0.42 if front or pose == 'sit' else 0.3
                knee = (top[0] + (0.02 if front else 0.18) * u, y * 1.35,
                        r * 0.62)
                foot = (top[0] + reach * u, y * 1.35, thin * 0.8)
                balls += line([top, knee, foot], [r * 0.62, thin * 1.5, thin],
                              8)
                continue
            length = top[2] - thin * 0.8
            up = length * 0.5
            knee = (top[0] + math.sin(swing) * up + (0 if front else 0.05 * u),
                    y, top[2] - math.cos(swing) * up)
            low = swing - bend
            foot = (knee[0] + math.sin(low) * up - (0 if front else 0.05 * u),
                    y, max(thin * 0.8, knee[2] - math.cos(low) * up))
            toe = (foot[0] + 0.055 * u, y, foot[2])
            balls += line([top, knee, foot, toe], [
                r * (0.55 if front else 0.72), thin * 1.15, thin * 0.85,
                thin], 7)
    # Neck and head
    head = (chest[0] + (0.24 if not cat else 0.27) * u, 0, chest[2]
            + (0.36 if not cat else 0.24) * u * (0.6 if drop else 1))
    if pose == 'sit':
        head = (chest[0] + 0.14 * u, 0, chest[2] + 0.42 * u)
    wide = 0.15 * u if not cat else 0.2 * u
    balls += line([chest, head], [r * 0.85, wide * 0.8], 8)
    balls += [(head, wide)]
    nose = (head[0] + (0.27 * snout if not cat else 0.16) * u, 0,
            head[2] - 0.045 * u)
    balls += line([head, nose], [wide * 0.72, wide * (0.42 if not cat
                                                     else 0.4)], 6)
    # The tail
    base = (back[0] - r * 0.7, 0, back[2] + r * 0.35)
    n = 9
    points = []
    for i in range(n + 1):
        t = i / n
        if drop or pose == 'sit':
            points.append((base[0] - t * 0.3 * u, -t * 0.1 * u, max(
                thin, base[2] * (1 - t * 1.6))))
        elif cat:
            points.append((base[0] - math.sin(t * 2.2) * 0.22 * u, 0,
                           base[2] + t * 0.5 * u))
        else:
            points.append((base[0] - t * 0.28 * u * tail, 0, base[2]
                           + math.sin(t * 1.5) * 0.3 * u * tail))
    balls += line(points, [thin * (0.95 - 0.045 * i) for i in range(n + 1)],
                  3)
    skin(balls, fur, u, curly)
    # The ears
    for side in (-1, 1):
        y = side * wide * 0.72
        x, z = head[0] - 0.02 * u, head[2]
        if ears == 'hang':
            skin(line([(x, y, z + wide * 0.6), (x - 0.01 * u, y * 1.55, z),
                       (x + 0.01 * u, y * 1.5, z - wide * 1.0)],
                      [0.03 * u, 0.05 * u, 0.032 * u], 7), textured(
                          'ear ' + coat[0], coat[0], coat[0], 0.9, 8), u)
        else:
            tall = 1.7 if ears == 'up' else 1.4
            skin(line([(x, y, z + wide * 0.6), (x + (0 if ears == 'up' else
                       0.05) * u, y * 1.1, z + wide * tall)],
                      [0.05 * u, 0.01 * u], 9), fur, u)
        ball(head[0] + wide * (0.72 if cat else 0.66), side * wide * 0.5,
             head[2] + wide * 0.28, (0.026 if not cat else 0.036) * u, eye)
        if cat:
            ball(head[0] + wide * 0.89, side * wide * 0.54, head[2]
                 + wide * 0.28, 0.017 * u, black)
    ball(nose[0] + wide * (0.36 if not cat else 0.32), 0, nose[2] + 0.02 * u,
         (0.036 if not cat else 0.018) * u, dark)
    if not cat:
        # A collar
        a = tuple(p + (q - p) * 0.52 for p, q in zip(chest, head))
        d = math.atan2(head[0] - chest[0], head[2] - chest[2])
        o = round_(a[0], 0, a[2] - 0.02 * u, r * 0.98, 0.05 * u, material(
            'collar', rgb('c83028'), 0.5), turn=(0, d, 0), sides=32)
        o.scale = (1, 1, 1)


PICTURES = [i / 8 for i in range(8)] + ['stand', 'sit', 'lie']


def main(folder, samples, wanted):
    scene = bpy.context.scene
    world = scene.world = bpy.data.worlds.new('world')
    world.use_nodes = True
    b = world.node_tree.nodes['Background']
    b.inputs['Color'].default_value = (*rgb('f0ece4'), 1)
    b.inputs['Strength'].default_value = 0.75
    for at, power, size in (((1.0, -2.2, 3.2), 110, 2.0),
                            ((-2, -1, 2.0), 30, 2.0)):
        lamp = bpy.data.lights.new('lamp', 'AREA')
        lamp.energy, lamp.size = power, size
        o = bpy.data.objects.new('lamp', lamp)
        o.location = at
        d = [t - v for t, v in zip((0, 0, 0.3), at)]
        o.rotation_euler = (math.atan2(math.hypot(d[0], d[1]), -d[2]), 0,
                            math.atan2(d[1], d[0]) - math.pi / 2)
        scene.collection.objects.link(o)
    camera = bpy.data.cameras.new('camera')
    camera.type, camera.ortho_scale = 'ORTHO', WIDE / PIXELS
    o = bpy.data.objects.new('camera', camera)
    middle = (HIGH / 2 - FOOT) / PIXELS / math.cos(TILT)
    o.location = (-0.12, -30 * math.cos(TILT), middle + 30 * math.sin(TILT))
    o.rotation_euler = (math.radians(90) - TILT, 0, 0)
    scene.collection.objects.link(o)
    scene.camera = o
    r, c = scene.render, scene.cycles
    r.engine = 'CYCLES'
    c.samples, c.use_denoising, c.use_adaptive_sampling = samples, True, True
    c.max_bounces = 4
    r.resolution_x, r.resolution_y = WIDE, HIGH
    r.film_transparent = True
    r.image_settings.file_format, r.image_settings.color_mode = 'PNG', 'RGBA'
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.view_settings.exposure = -0.4
    keep = set(bpy.data.objects)
    for name, look in PETS.items():
        path = os.path.join(folder, name + '.png')
        if wanted and name not in wanted or os.path.exists(path):
            continue
        sheet = np.zeros((HIGH, WIDE * len(PICTURES), 4), np.float32)
        for i, pose in enumerate(PICTURES):
            pet(pose, **look)
            r.filepath = os.path.join(folder, 'part-%s.png' % name)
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
        out.filepath_raw, out.file_format = path, 'PNG'
        out.save()
        print('Made', path, flush=True)


args = sys.argv[sys.argv.index('--') + 1:]
main(args[0], int(args[1]), args[2:])
