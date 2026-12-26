# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# What the rooms of TowerUp are made of: materials, simple shapes, lamps and
# furniture. Everything has its real size in meters: x to the right, y into the
# building, z up.

import math
import random

import bmesh
import bpy

from people import material, rgb

TILT = math.radians(9)
PIXELS = 128	# to a meter
STEP = 432 / PIXELS / math.cos(TILT)	# 432 pixels from floor to floor
SLAB = 0.32
HIGH = STEP - SLAB	# inside a floor
DEEP = 4.2
CITY = 'ffcf90'

scene = bpy.context.scene
SEASON = 1
EVENING = False	# set by the program


# #pragma mark - materials


def textured(name, one, two, rough, scale, stretch=(1, 1, 1), bump=0.0):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = material(name, rgb(one), rough)
    t = m.node_tree
    b = t.nodes['Principled BSDF']
    at = t.nodes.new('ShaderNodeNewGeometry')
    size = t.nodes.new('ShaderNodeMapping')
    size.inputs['Scale'].default_value = stretch
    noise = t.nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value = scale
    noise.inputs['Detail'].default_value = 6
    ramp = t.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.35
    ramp.color_ramp.elements[1].position = 0.68
    ramp.color_ramp.elements[0].color = (*rgb(one), 1)
    ramp.color_ramp.elements[1].color = (*rgb(two), 1)
    t.links.new(at.outputs['Position'], size.inputs['Vector'])
    t.links.new(size.outputs['Vector'], noise.inputs['Vector'])
    t.links.new(noise.outputs['Fac'], ramp.inputs['Fac'])
    t.links.new(ramp.outputs['Color'], b.inputs['Base Color'])
    if bump:
        n = t.nodes.new('ShaderNodeBump')
        n.inputs['Strength'].default_value = bump
        n.inputs['Distance'].default_value = 0.01
        t.links.new(noise.outputs['Fac'], n.inputs['Height'])
        t.links.new(n.outputs['Normal'], b.inputs['Normal'])
    return m


def tiles(name, one, line, rough, wide, high, gap=0.012, wall=False,
          two=None):
    m = material(name, rgb(one), rough)
    t = m.node_tree
    at = t.nodes.new('ShaderNodeNewGeometry')
    turn = t.nodes.new('ShaderNodeMapping')
    if wall:
        turn.inputs['Rotation'].default_value = (math.radians(-90), 0, 0)
    brick = t.nodes.new('ShaderNodeTexBrick')
    brick.offset = 0.5 if two else 0
    brick.inputs['Color1'].default_value = (*rgb(one), 1)
    brick.inputs['Color2'].default_value = (*rgb(two or one), 1)
    brick.inputs['Mortar'].default_value = (*rgb(line), 1)
    brick.inputs['Scale'].default_value = 1
    brick.inputs['Mortar Size'].default_value = gap / 2
    brick.inputs['Brick Width'].default_value = wide
    brick.inputs['Row Height'].default_value = high
    t.links.new(at.outputs['Position'], turn.inputs['Vector'])
    t.links.new(turn.outputs['Vector'], brick.inputs['Vector'])
    t.links.new(brick.outputs['Color'],
                t.nodes['Principled BSDF'].inputs['Base Color'])
    return m


def light_material(name, color, strength):
    m = material(name, (0, 0, 0), 0.5)
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Emission Color'].default_value = (*rgb(color), 1)
    b.inputs['Emission Strength'].default_value = strength
    return m


def glass(name='glass', color=(0.85, 0.95, 0.95), clear=0.86):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t = m.node_tree
    t.nodes.clear()
    out = t.nodes.new('ShaderNodeOutputMaterial')
    mix = t.nodes.new('ShaderNodeMixShader')
    mix.inputs['Fac'].default_value = 1 - clear
    through = t.nodes.new('ShaderNodeBsdfTransparent')
    through.inputs['Color'].default_value = (*color, 1)
    shine = t.nodes.new('ShaderNodeBsdfGlossy')
    shine.inputs['Roughness'].default_value = 0.03
    t.links.new(through.outputs[0], mix.inputs[1])
    t.links.new(shine.outputs[0], mix.inputs[2])
    t.links.new(mix.outputs[0], out.inputs[0])
    return m


CONCRETE = textured('concrete', 'a8a49a', 'c0bcb0', 0.85, 3, bump=0.3)
DARK = textured('dark concrete', '55565a', '6c6d70', 0.85, 3, bump=0.3)
PLASTER = textured('plaster', 'cfccc4', 'd8d5cd', 0.9, 2)
CREAM = textured('cream', 'dcc89c', 'e4d3ab', 0.9, 2)
BLUEGRAY = textured('bluegray', '8fa0b0', '9baab8', 0.9, 2)
OAK = textured('oak', '9a6c40', 'c0925c', 0.42, 3, (1, 12, 12), 0.15)
WALNUT = textured('walnut', '4c3222', '6e4a30', 0.4, 3, (1, 14, 14), 0.15)
WOOD_UP = textured('oak up', '9a6c40', 'c0925c', 0.45, 3, (14, 14, 1), 0.15)
PARQUET = tiles('parquet', 'a87a4c', '5c3c22', 0.35, 1.1, 0.14, 0.004,
                two='8c6038')
TERRAZZO = textured('terrazzo', 'b8b4aa', 'dcd8ce', 0.18, 60)
METRO_TILE = tiles('metro tile', 'e6e6e0', '9a9a94', 0.16, 0.3, 0.15, 0.01,
                   True, 'dadad4')
GREEN_TILE = tiles('green tile', '1f6a5c', '143c36', 0.14, 0.3, 0.15, 0.01,
                   True, '257866')
BRICK = tiles('brick', '9a5a44', 'b8a898', 0.85, 0.26, 0.09, 0.014, True,
              '8a4c38')
CARPET = textured('carpet', '4a5868', '586878', 0.98, 90, bump=0.6)
STEEL = material('steel', rgb('b4b8bc'), 0.28, Metallic=1.0)
BLACK = material('black', rgb('1c1d20'), 0.4)
WHITE = material('white', rgb('e8e8e4'), 0.35)
BRASS = material('brass', rgb('c89a4c'), 0.25, Metallic=1.0)
YELLOW = material('yellow', rgb('f2b800'), 0.35)
RED = material('red', rgb('a83430'), 0.5)
LEAF = textured('leaf', '2c5a2c', '5c8c48', 0.5, 20)
SOIL = textured('soil', '4a3626', '6a4e36', 0.95, 4, bump=0.8)
FABRIC = textured('fabric', '58707a', '687f88', 0.95, 40, bump=0.4)
RUST = textured('rust fabric', '9a4a30', 'ac5a3c', 0.95, 40, bump=0.4)
LINEN = textured('linen', 'dcd8cc', 'eae6dc', 0.95, 30, bump=0.4)
GLASS = glass()
WARM = light_material('warm', 'ffd8a0', 9)
COOL = light_material('cool', 'f0f4ff', 6)


# Squares of two colors, seen from above
def checked(name, one, two, size):
    m = material(name, rgb(one), 0.5)
    t = m.node_tree
    at = t.nodes.new('ShaderNodeNewGeometry')
    move = t.nodes.new('ShaderNodeVectorMath')
    move.inputs[1].default_value = (0.0011, 0.0013, 0.0017)
    check = t.nodes.new('ShaderNodeTexChecker')
    check.inputs['Color1'].default_value = (*rgb(one), 1)
    check.inputs['Color2'].default_value = (*rgb(two), 1)
    check.inputs['Scale'].default_value = 1 / size
    t.links.new(at.outputs['Position'], move.inputs[0])
    t.links.new(move.outputs[0], check.inputs['Vector'])
    t.links.new(check.outputs['Color'],
                t.nodes['Principled BSDF'].inputs['Base Color'])
    return m


# Upright stripes on a wall
def wallpaper(name, one, two, wide):
    m = material(name, rgb(one), 0.9)
    t = m.node_tree
    at = t.nodes.new('ShaderNodeNewGeometry')
    wave = t.nodes.new('ShaderNodeTexWave')
    wave.inputs['Scale'].default_value = 0.314 / wide
    mix = t.nodes.new('ShaderNodeValToRGB')
    mix.color_ramp.elements[0].position = 0.45
    mix.color_ramp.elements[0].color = (*rgb(one), 1)
    mix.color_ramp.elements[1].position = 0.55
    mix.color_ramp.elements[1].color = (*rgb(two), 1)
    t.links.new(at.outputs['Position'], wave.inputs['Vector'])
    t.links.new(wave.outputs['Color'], mix.inputs['Fac'])
    t.links.new(mix.outputs['Color'],
                t.nodes['Principled BSDF'].inputs['Base Color'])
    return m


# #pragma mark - parts


def finish(o, mat, bevel):
    o.data.materials.append(mat)
    if bevel:
        m = o.modifiers.new('bevel', 'BEVEL')
        m.width = bevel
        m.segments = 2
        for p in o.data.polygons:
            p.use_smooth = True
        w = o.modifiers.new('normals', 'WEIGHTED_NORMAL')
        w.keep_sharp = True
    return o


# From the left, front, lower corner.
def box(x, y, z, w, d, h, mat, bevel=0.0):
    v = [(a, b, c) for a in (0, w) for b in (0, d) for c in (0, h)]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6),
         (0, 2, 6, 4), (1, 5, 7, 3)]
    mesh = bpy.data.meshes.new('box')
    mesh.from_pydata(v, [], f)
    o = bpy.data.objects.new('box', mesh)
    o.location = (x, y, z)
    scene.collection.objects.link(o)
    return finish(o, mat, bevel)


SHAPES = {}


# Made once for every size and material. The bpy.ops that do the same look at
# the whole scene each time, which took minutes.
def shape(key, mat, make):
    mesh = SHAPES.get((key, mat.name))
    if mesh is None:
        mesh = bpy.data.meshes.new('shape')
        form = bmesh.new()
        make(form)
        form.to_mesh(mesh)
        form.free()
        mesh.shade_smooth()
        mesh.set_sharp_from_angle(angle=0.7)
        mesh.materials.append(mat)
        SHAPES[key, mat.name] = mesh
    o = bpy.data.objects.new('shape', mesh)
    scene.collection.objects.link(o)
    return o


def cone(mat, radius, top, h, sides):
    return shape(('cone', radius, top, h, sides), mat, lambda form:
                 bmesh.ops.create_cone(form, cap_ends=True, segments=sides,
                                       radius1=radius, radius2=top, depth=h))


def round_(x, y, z, radius, h, mat, top=None, sides=24, turn=None):
    o = cone(mat, radius, radius if top is None else top, h, sides)
    o.location = (x, y, z + h / 2)
    o.rotation_euler = turn or (0, 0, 0)
    return o


def ball(x, y, z, radius, mat, flat=1.0):
    o = shape(('ball', radius), mat, lambda form:
              bmesh.ops.create_icosphere(form, subdivisions=3, radius=radius))
    o.location = (x, y, z)
    o.scale = (1, 1, flat)
    return o


def bar(a, b, radius, mat):
    d = [q - p for p, q in zip(a, b)]
    length = math.sqrt(sum(v * v for v in d))
    o = cone(mat, radius, radius, length, 12)
    o.location = [(p + q) / 2 for p, q in zip(a, b)]
    o.rotation_euler = (0, math.acos(d[2] / length), math.atan2(d[1], d[0]))
    return o


# Upright, as a wheel
def ring(x, y, z, radius, mat, thick=0.022):
    n = 20
    for i in range(n):
        a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
        bar((x + radius * math.cos(a), y, z + radius * math.sin(a)),
            (x + radius * math.cos(b), y, z + radius * math.sin(b)), thick,
            mat)


def lamp(x, y, z, power, color='ffd2a0', wide=0.5, deep=None, down=True):
    light = bpy.data.lights.new('lamp', 'AREA')
    light.shape = 'RECTANGLE'
    light.size = wide
    light.size_y = deep or wide
    light.energy = power
    light.color = rgb(color)
    o = bpy.data.objects.new('lamp', light)
    o.location = (x, y, z)
    if not down:
        o.rotation_euler = (math.pi, 0, 0)
    scene.collection.objects.link(o)
    return o


def words(text, x, y, z, size, mat):
    curve = bpy.data.curves.new('text', 'FONT')
    curve.body = text
    curve.size = size
    curve.extrude = 0.004
    curve.align_x = 'CENTER'
    o = bpy.data.objects.new('text', curve)
    o.location = (x, y, z)
    o.rotation_euler = (math.radians(90), 0, 0)
    curve.materials.append(mat)
    scene.collection.objects.link(o)


def plant(x, y, z, high=1.3, pot=WHITE):
    round_(x, y, z, 0.15, 0.32, pot, 0.2)
    for i in range(26):
        a, t = random.uniform(0, 6.28), random.uniform(0.35, 1)
        out = 0.34 * t * random.uniform(0.5, 1.1)
        end = (x + math.cos(a) * out, y + math.sin(a) * out,
               z + 0.3 + (high - 0.3) * t)
        bar((x, y, z + 0.3), end, 0.006, LEAF)
        leaf = ball(*end, 0.11, LEAF, 0.18)
        leaf.rotation_euler = (random.uniform(-.7, .7),
                               random.uniform(-.7, .7), a)
        leaf.scale = (1, 0.5, 0.12)


def pendant(x, y, low, power, shade=BLACK, floor=0):
    top = floor + HIGH
    bar((x, y, floor + low + 0.2), (x, y, top), 0.006, BLACK)
    round_(x, y, floor + low, 0.2, 0.2, shade, 0.05)
    ball(x, y, floor + low + 0.03, 0.055, WARM)
    lamp(x, y, floor + low - 0.03, power, wide=0.3)


# A view of the city by day or in the evening, on the wall at the back.
def window(x, z, w, h):
    y = DEEP - 0.06
    box(x - 0.06, y - 0.03, z - 0.06, w + 0.12, 0.05, h + 0.12, WHITE, 0.01)
    view = light_material('night', '1c2a50', 0.5) if EVENING \
        else light_material('sky', 'a8d0f0', 1.3)
    far = material('far night', rgb('121830'), 1) if EVENING \
        else light_material('far day', '86a8c8', 0.9)
    box(x, y - 0.045, z, w, 0.02, h, view)
    for i in range(int(w * 9)):
        a, b = random.uniform(0, w - 0.14), random.uniform(0.15, h * 0.62)
        box(x + a, y - 0.05, z, 0.14, 0.012, b, far)
        if EVENING:
            for _ in range(3):
                box(x + a + random.uniform(0.01, 0.1), y - 0.056,
                    z + random.uniform(0.03, b), 0.018, 0.01, 0.026,
                    light_material('far light', CITY, 4))
    box(x + w / 2 - 0.02, y - 0.07, z, 0.04, 0.04, h, WHITE)


def curtain(x, z, w, h, mat):
    n = max(3, int(w / 0.07))
    for i in range(n):
        round_(x + (i + 0.5) * w / n, DEEP - 0.2 + 0.02 * (i % 2), z,
               w / n * 0.62, h, mat, sides=10)


def picture(x, z, w, h, one, two):
    y = DEEP - 0.05
    box(x, y, z, w, 0.04, h, BLACK, 0.004)
    box(x + 0.03, y - 0.005, z + 0.03, w - 0.06, 0.01, h - 0.06,
        textured('art ' + one, one, two, 0.7, 2.2))


def chair(x, y, z, mat, turn=0, high=0.46):
    parts = [box(-0.21, -0.21, high - 0.05, 0.42, 0.42, 0.05, mat, 0.015),
             box(-0.21, 0.18, high, 0.42, 0.04, 0.42, mat, 0.015)]
    for a in (-0.18, 0.15):
        for b in (-0.18, 0.15):
            parts.append(box(a, b, 0, 0.03, 0.03, high - 0.04, BLACK))
    hold(parts, x, y, z, turn)


def hold(parts, x, y, z, turn):
    o = bpy.data.objects.new('group', None)
    scene.collection.objects.link(o)
    for p in parts:
        p.parent = o
    o.location = (x, y, z)
    o.rotation_euler = (0, 0, math.radians(turn))


# Soft light from the open front, so that the faces are not dark.
def fill(x, z, w, power, color='ffe2bc'):
    o = lamp(x, 0.15, z + HIGH - 0.12, power, color, w * 0.9, 0.35)
    o.rotation_euler = (math.radians(48), 0, 0)
    o.visible_camera = False
    o.visible_glossy = False


def light(name, color, strength):
    return light_material(name, color, strength)
