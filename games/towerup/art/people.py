# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Makes people for the pictures of TowerUp, from the base mesh, the shapes and
# the skeleton of MakeHuman (CC0). Clothes, hair and postures are made here.

import json
import math
import os

import bpy
import numpy as np

# The folder with base.obj and the others of MakeHuman; see README.md.
MH = os.environ.get('MAKEHUMAN', os.path.join(os.path.dirname(
    os.path.abspath(__file__)), 'makehuman'))

_cache = {}


def _load():
    if _cache:
        return _cache
    verts, faces, group = [], {}, None
    with open(os.path.join(MH, 'base.obj')) as f:
        for line in f:
            p = line.split()
            if not p:
                continue
            if p[0] == 'v':
                verts.append([float(v) for v in p[1:4]])
            elif p[0] == 'g':
                group = p[1]
            elif p[0] == 'f':
                faces.setdefault(group, []).append(
                    [int(v.split('/')[0]) - 1 for v in p[1:]])
    with open(os.path.join(MH, 'default.mhskel')) as f:
        skeleton = json.load(f)
    with open(os.path.join(MH, 'weights.mhw')) as f:
        weights = json.load(f)['weights']
    bones = skeleton['bones']
    order = []

    def add(name):
        if name in order:
            return
        if bones[name]['parent']:
            add(bones[name]['parent'])
        order.append(name)
    for name in bones:
        add(name)
    table = np.zeros((len(verts), len(order)), np.float32)
    for name, pairs in weights.items():
        i = order.index(name)
        for v, w in pairs:
            table[int(v), i] = w
    total = table.sum(1, keepdims=True)
    table = np.divide(table, total, out=np.zeros_like(table), where=total > 0)
    table[total[:, 0] == 0, order.index('head')] = 1
    _cache.update(verts=np.array(verts), faces=faces, bones=bones,
                  joints=skeleton['joints'], order=order, weights=table,
                  main=np.array(order)[table.argmax(1)])
    return _cache


def _target(name):
    key = 't:' + name
    if key not in _cache:
        rows = []
        with open(os.path.join(MH, 'targets', name + '.target')) as f:
            for line in f:
                if line[0] != '#' and line.strip():
                    rows.append([float(v) for v in line.split()])
        _cache[key] = np.array(rows) if rows else np.zeros((0, 4))
    return _cache[key]


def _turn(axis, degrees):
    a = math.radians(degrees)
    c, s = math.cos(a), math.sin(a)
    return {'x': np.array([[1, 0, 0], [0, c, -s], [0, s, c]]),
            'y': np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]),
            'z': np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])}[axis]


# Postures: for a bone, turns around the axes of the model (x: to its left,
# y: up, z: to the front), in degrees. The model stands with its arms away
# from its body.
def _arm(side, down, forward=0, bend=0, inward=0):
    s = 1 if side == 'L' else -1
    return {'upperarm01.' + side: [('z', -s * down), ('x', -forward)],
            'lowerarm01.' + side: [('x', -bend), ('y', -s * inward)]}


POSES = {
    'stand': {**_arm('L', 47, -10, -4), **_arm('R', 47, -10, 0),
              'head': [('y', 12)]},
    'walk': {**_arm('L', 47, 26, 22), **_arm('R', 47, -24, 14),
             'upperleg01.L': [('x', 20)], 'lowerleg01.L': [('x', 26)],
             'upperleg01.R': [('x', -26)], 'lowerleg01.R': [('x', 8)]},
    'hold': {**_arm('L', 47, 6, 84, 26), **_arm('R', 47, -10, 0),
             'head': [('x', 14)]},
    'work': {**_arm('L', 47, 30, 58, 14), **_arm('R', 47, 30, 58, 14),
             'head': [('x', 12)]},
    'talk': {**_arm('L', 47, 8, 54, 4), **_arm('R', 47, -10, 4),
             'head': [('y', -14)]},
    'sit': {**_arm('L', 47, 14, 32, 16), **_arm('R', 47, 14, 32, 16),
            'upperleg01.L': [('x', -86)], 'lowerleg01.L': [('x', 84)],
            'upperleg01.R': [('x', -86)], 'lowerleg01.R': [('x', 84)],
            'head': [('x', 8)]},
    # Of the builders
    'strike': {**_arm('L', 47, 100, 70, 6), **_arm('R', 47, 34, 40, 10),
               'head': [('x', -4)]},
    'struck': {**_arm('L', 47, 62, 18, 6), **_arm('R', 47, 34, 40, 10),
               'head': [('x', 4)]},
    'kneel': {**_arm('L', 47, 44, 40, 16), **_arm('R', 47, 50, 30, 18),
              'upperleg01.L': [('x', -88)], 'lowerleg01.L': [('x', 92)],
              'upperleg01.R': [('x', 4)], 'lowerleg01.R': [('x', 86)],
              'foot.R': [('x', 40)], 'head': [('x', 24)]},
    'carry': {**_arm('L', 47, 10, 82, 8), **_arm('R', 47, 10, 82, 8)},
    'signal': {**_arm('L', 47, 150, 10, 0), **_arm('R', 47, -6, 20, 0),
               'head': [('x', -14)]},
    'wipe': {**_arm('L', 47, 84, 10, 4), **_arm('R', 47, 40, 10, 4)},
    'reach': {**_arm('L', 47, 128, 18, 4), **_arm('R', 47, 128, 18, 4),
              'head': [('x', -22)]},
}


# One of the postures of someone who walks; "t" goes from 0 to 1 in two steps.
def walking(t):
    pose = {'head': [('x', 3)]}
    for side, at in (('L', t), ('R', t + 0.5)):
        a = 2 * math.pi * at
        swing = math.sin(a)
        # The knee bends while the leg comes to the front.
        knee = 7 + 46 * max(0.0, math.cos(a - 0.25)) ** 2 * (
            math.cos(a - 0.25) > 0)
        pose['upperleg01.' + side] = [('x', -4 - 23 * swing)]
        pose['lowerleg01.' + side] = [('x', knee)]
        pose['foot.' + side] = [('x', 6 * swing)]
        pose.update(_arm(side, 47, -18 * swing - 12, 2 - 10 * swing))
    return pose


def _pose(verts, pose):
    d = _load()
    close = {'upperleg01.L': ('z', -5), 'upperleg01.R': ('z', 5),
             'foot.L': ('z', 5), 'foot.R': ('z', -5)}
    joint = {k: verts[v].mean(0) for k, v in d['joints'].items()}
    world = {}
    for name in d['order']:
        bone = d['bones'][name]
        m = np.eye(4)
        turns = list((POSES[pose] if isinstance(pose, str) else pose).get(
            name, []))
        if name in close:
            turns.append(close[name])
        if turns:
            r = np.eye(3)
            for axis, degrees in turns:
                r = _turn(axis, degrees) @ r
            head = joint[bone['head']]
            m[:3, :3] = r
            m[:3, 3] = head - r @ head
        parent = bone['parent']
        world[name] = world[parent] @ m if parent else m
    all_ = np.stack([world[n] for n in d['order']])
    mixed = np.einsum('vb,bij->vij', d['weights'], all_)
    return np.einsum('vij,vj->vi', mixed,
                     np.hstack([verts, np.ones((len(verts), 1))]))[:, :3]


def material(name, color, rough=0.6, **more):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1)
    b.inputs['Roughness'].default_value = rough
    for key, value in more.items():
        b.inputs[key.replace('_', ' ')].default_value = value
    return m


def rgb(text):
    v = [int(text[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
                 for c in v)


def _cloth(text, rough=0.85):
    m = material('cloth ' + text, rgb(text), rough, Sheen_Weight=0.25)
    if 'weave' not in m.node_tree.nodes:
        t = m.node_tree
        noise = t.nodes.new('ShaderNodeTexNoise')
        noise.name = 'weave'
        noise.inputs['Scale'].default_value = 9
        noise.inputs['Detail'].default_value = 5
        bump = t.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = 0.5
        bump.inputs['Distance'].default_value = 0.03
        t.links.new(noise.outputs['Fac'], bump.inputs['Height'])
        t.links.new(bump.outputs['Normal'],
                    t.nodes['Principled BSDF'].inputs['Normal'])
    return m


def _normals(verts, faces):
    n = np.zeros_like(verts)
    for f in faces:
        a = np.cross(verts[f[1]] - verts[f[0]], verts[f[2]] - verts[f[0]])
        for v in f:
            n[v] += a
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)


def _smooth(verts, faces, times):
    verts = verts.copy()
    edges = {(a, b) for f in faces for a, b in zip(f, f[1:] + f[:1])}
    edges |= {(b, a) for a, b in edges}
    e = np.array(list(edges))
    count = np.bincount(e[:, 0], minlength=len(verts))[:, None]
    used = count[:, 0] > 0
    for _ in range(times):
        total = np.zeros_like(verts)
        np.add.at(total, e[:, 0], verts[e[:, 1]])
        verts[used] = 0.5 * verts[used] + 0.5 * total[used] / count[used]
    return verts


def _mesh(name, verts, faces, mat, parent, thick=0.0, level=1, mats=None,
          which=None):
    used = sorted({v for f in faces for v in f})
    index = {v: i for i, v in enumerate(used)}
    mesh = bpy.data.meshes.new(name)
    # From the model's axes and decimeters to those of the scene.
    p = verts[used] / 10
    mesh.from_pydata([(x, -z, y) for x, y, z in p], [],
                     [[index[v] for v in f] for f in faces])
    for m in (mats or [mat]):
        mesh.materials.append(m)
    if which is not None:
        mesh.polygons.foreach_set('material_index', which)
    mesh.polygons.foreach_set('use_smooth', [True] * len(faces))
    o = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(o)
    o.parent = parent
    if thick:
        m = o.modifiers.new('thick', 'SOLIDIFY')
        m.thickness = thick
        m.offset = 1
    if level:
        m = o.modifiers.new('round', 'SUBSURF')
        m.levels = m.render_levels = level
    return o


SKINS = {'caucasian': ['e3b394', 'd9a382', 'eac3a8'],
         'asian': ['ddb08a', 'cf9d74', 'e4bd98'],
         'african': ['6b4530', '8a5a3e', '4d3225']}

LEG = ('upperleg', 'lowerleg', 'pelvis', 'root')
FOOT = ('foot', 'toe')
HAND = ('wrist', 'finger', 'metacarpal')


# A cloth with bands that shine, between these heights in meters
def _striped(name, color, bands):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = material(name, rgb(color), 0.7)
    t = m.node_tree
    where = t.nodes.new('ShaderNodeSeparateXYZ')
    t.links.new(t.nodes.new('ShaderNodeTexCoord').outputs['Object'],
                where.inputs[0])
    all_ = None
    for low, high in bands:
        near = t.nodes.new('ShaderNodeMath')
        near.operation = 'COMPARE'
        near.inputs[1].default_value = (low + high) / 2
        near.inputs[2].default_value = (high - low) / 2
        t.links.new(where.outputs['Z'], near.inputs[0])
        if all_ is not None:
            both = t.nodes.new('ShaderNodeMath')
            both.operation = 'MAXIMUM'
            t.links.new(all_.outputs[0], both.inputs[0])
            t.links.new(near.outputs[0], both.inputs[1])
            near = both
        all_ = near
    mix = t.nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    mix.inputs['A'].default_value = (*rgb(color), 1)
    mix.inputs['B'].default_value = (*rgb('e4e8ec'), 1)
    b = t.nodes['Principled BSDF']
    t.links.new(all_.outputs[0], mix.inputs['Factor'])
    t.links.new(mix.outputs['Result'], b.inputs['Base Color'])
    b.inputs['Emission Color'].default_value = (*rgb(color), 1)
    b.inputs['Emission Strength'].default_value = 0.12
    return m


# On the head, however it is turned
def _helmet(rest, posed, eye, color, parent):
    main = _cache['main']
    body = sorted({i for f in _cache['faces']['body'] for i in f})
    head = [i for i in body if main[i] == 'head' and rest[i][1] > eye[1]]
    a, b = rest[head], posed[head]
    ma, mb = a.mean(0), b.mean(0)
    u, _, vt = np.linalg.svd((a - ma).T @ (b - mb))
    turn = (vt.T @ np.diag([1, 1, np.sign(np.linalg.det(vt.T @ u.T))]) @ u.T)
    low, high = a.min(0), a.max(0)
    mid = (low + high) / 2
    wide = (high[0] - low[0]) / 2 + 0.2
    deep = (high[2] - low[2]) / 2 + 0.22
    foot = eye[1] + 0.42
    tall = high[1] - foot + 0.3
    verts, faces = [], []
    around, up = 28, 8
    # The brim, a peak at the front, then the shell
    rows = [(1.1, -0.03), (1.0, 0.0)] + [
        (math.cos(i / up * math.pi / 2), math.sin(i / up * math.pi / 2))
        for i in range(1, up + 1)]
    for k, (r, y) in enumerate(rows):
        for i in range(around):
            t = i / around * 2 * math.pi
            peak = 0.3 * max(0, math.cos(t)) ** 2 if k == 0 else 0
            verts.append((mid[0] + wide * r * math.sin(t), foot + tall * y
                          - peak * 0.25,
                          mid[2] + (deep * r + peak) * math.cos(t)))
    for k in range(len(rows) - 1):
        for i in range(around):
            j = (i + 1) % around
            faces.append([k * around + i, k * around + j,
                          (k + 1) * around + j, (k + 1) * around + i])
    verts = (turn @ (np.array(verts) - ma).T).T + mb
    _mesh('helmet', verts, faces, material('helmet ' + color, rgb(color),
                                           0.25), parent, 0.004, 1)


# In the left hand, the one that is nearest to us
def _tool(posed, main, tool, parent):
    hand = posed[[i for i in range(len(main))
                  if main[i].endswith('.L') and main[i].startswith(
                      ('metacarpal', 'finger'))]].mean(0)
    elbow = posed[main == 'lowerarm01.L'].mean(0)
    along = (hand - elbow) / np.linalg.norm(hand - elbow)
    across = np.cross((1, 0, 0), along)

    def rod(a, b, r, mat):
        n = 10
        d = (b - a) / np.linalg.norm(b - a)
        u = np.cross(d, (0.3, 0.9, 0.1))
        u /= np.linalg.norm(u)
        w = np.cross(d, u)
        verts = [p + r * (math.cos(i / n * 2 * math.pi) * u
                          + math.sin(i / n * 2 * math.pi) * w)
                 for p in (a, b) for i in range(n)]
        faces = [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n)]
        faces += [list(range(n))[::-1], list(range(n, 2 * n))]
        _mesh('tool', np.array(verts), faces, mat, parent, 0, 0)
    steel = material('tool steel', (0.45, 0.47, 0.5), 0.3, Metallic=1.0)
    grip = material('tool grip', rgb('b06a2c'), 0.6)
    if tool == 'hammer':
        rod(hand + across * 0.5, hand - across * 2.4, 0.13, grip)
        top = hand - across * 2.4
        rod(top - along * 0.55, top + along * 0.75, 0.27, steel)
    elif tool == 'drill':
        rod(hand + along * 0.2, hand + along * 1.6, 0.4,
            material('drill', rgb('e8b400'), 0.4))
        rod(hand + along * 1.6, hand + along * 3.0, 0.1, steel)
    elif tool == 'squeegee':
        top = hand + along * 1.5
        rod(hand - along * 0.6, top, 0.12, material('handle', rgb('f2b800'),
                                                    0.4))
        rod(top - across * 1.7, top + across * 1.7, 0.14, steel)
        rod(top - across * 1.75 + along * 0.2, top + across * 1.75
            + along * 0.2, 0.09, material('rubber', rgb('1c1d20'), 0.6))
    elif tool == 'bucket':
        low = hand + np.array((0, -2.9, 0))
        pail = material('pail', rgb('d83c34'), 0.35)
        rod(hand + np.array((0, 0, -1.1)), hand + np.array((0, 0, 1.1)), 0.06,
            steel)
        for z in (-1.1, 1.1):
            rod(hand + np.array((0, 0, z)), low + np.array((0, 1.6, z * 1.1)),
                0.05, steel)
        for i in range(8):
            t = i / 8
            rod(low + np.array((0, t * 1.7, 0)), low + np.array((
                0, t * 1.7 + 0.24, 0)), 0.95 + t * 0.35, pail)
        rod(low + np.array((0, 1.7, 0)), low + np.array((0, 1.95, 0)), 1.2,
            material('foam', rgb('f4f8fc'), 0.9))
    elif tool == 'torch':
        rod(hand, hand + along * 1.7 + np.array((0, -0.5, 0)), 0.12, steel)


# One person, with the feet on the floor at "at", turned by "turn" degrees.
def person(at, turn=0, sex='female', age='young', origin='caucasian',
           heavy=0.0, pose='stand', top='3d5a80', bottom='2b2f3a',
           hair='2b1d18', style='short', skirt=False, sleeves=True,
           shoes='1c1c20', jacket=None, skin=0, size=1.0, seat=0.0,
           helmet=None, vest=None, tool=None):
    d = _load()
    v = d['verts'].copy()
    for name, amount in (
            ('%s-%s-%s' % (origin, sex, age), 1.0),
            ('universal-%s-%s-averagemuscle-averageweight' % (sex, age),
             1.0 - heavy),
            ('universal-%s-%s-averagemuscle-maxweight' % (sex, age), heavy)):
        t = _target(name)
        if len(t):
            v[t[:, 0].astype(int)] += t[:, 1:] * amount
    rest = v
    main = d['main']
    body, tights = d['faces']['body'], d['faces']['helper-tights']
    eye_l = d['faces']['helper-l-eye']
    eye = rest[sorted({i for f in eye_l for i in f})].mean(0)
    crown = rest[sorted({i for f in body for i in f}), 1].max()

    def of(f, names):
        return sum(main[i].startswith(names) for i in f) * 2 >= len(f)

    waist = rest[main == 'spine04'][:, 1].mean()
    neck = rest[main == 'neck01'][:, 1].mean()
    posed = _pose(rest, pose)
    normal = _normals(posed, body)
    skin_text = SKINS[origin][skin % 3]
    skin_mat = material('skin ' + skin_text, rgb(skin_text), 0.5,
                        Subsurface_Weight=0.12, Subsurface_Scale=0.02)
    lip = tuple(c * f for c, f in zip(rgb(skin_text), (0.8, 0.5, 0.5)))
    lip_mat = material('lips ' + skin_text, lip, 0.4)
    hair_mat = material('hair ' + hair, rgb(hair), 0.45,
                        Specular_IOR_Level=0.6)

    o = bpy.data.objects.new('person', None)
    bpy.context.scene.collection.objects.link(o)

    # The skin, without what is under the clothes.
    center = [rest[f].mean(0) for f in body]
    scalp, shown, which = [], [], []
    low = rest[sorted({i for f in body for i in f}), 1].min()
    head_side = rest[:, 0][[i for i in range(len(rest))
                            if main[i] == 'head']].max()
    for f, c in zip(body, center):
        name = main[f[0]]
        if of(f, FOOT):
            continue
        # The ankle shows between the trousers and the shoe.
        covered = of(f, LEG) and not (skirt and of(f, ('lowerleg',))) \
            and c[1] > low + 1.2
        covered |= name.startswith(('spine', 'breast', 'shoulder', 'clavicle',
                                    'upperarm')) and c[1] < neck - 0.35
        if sleeves:
            covered |= name.startswith('lowerarm01')
        if covered:
            continue
        # The hair grows from a line that goes back from the forehead, around
        # the ears, to the neck.
        front = c[2] - eye[2]
        line = eye[1] + (0.62 if front > -0.55 else
                         0.62 + (front + 0.55) * 1.5)
        ear = abs(c[0]) > head_side * 0.86 and c[1] < eye[1] + 0.25
        if c[1] > max(line, eye[1] - 0.95) and not ear:
            scalp.append(f)
        k = 0
        dx, dy = abs(c[0]), c[1] - eye[1]
        if front > -0.35 and 0.19 < dy < 0.26 and 0.14 < dx < 0.52:
            k = 1
        mouth = main[f[0]].startswith(('oris', 'levator'))
        if mouth and dx < 0.27 and -0.76 < dy < -0.58 and front > 0.1:
            k = 2
        shown.append(f)
        which.append(k)
    _mesh('skin', posed, shown, None, o,
          mats=[skin_mat, hair_mat, lip_mat], which=which)

    if style != 'bald' and scalp:
        lift = {'short': 0.14, 'long': 0.2, 'curly': 0.5, 'bun': 0.13,
                'crop': 0.05}[style]
        h = _smooth(posed + normal * lift, scalp, 2)
        ob = _mesh('hair', h, scalp, hair_mat, o, 0.004, 2)
        t = bpy.data.textures.get('strands') or bpy.data.textures.new(
            'strands', 'CLOUDS')
        t.noise_scale = 0.03
        m = ob.modifiers.new('strands', 'DISPLACE')
        m.texture = t
        m.strength = 0.045 if style == 'curly' else 0.014
        m.mid_level = 0.4
        if style == 'long':
            long_ = [f for f in d['faces']['helper-hair']
                     if rest[f].mean(0)[1] > eye[1] - 2.9
                     and rest[f].mean(0)[2] < eye[2] - 0.2]
            if long_:
                ob = _mesh('long hair', _smooth(posed, long_, 2), long_,
                           hair_mat, o, 0.012, 1)
                m = ob.modifiers.new('strands', 'DISPLACE')
                m.texture = t
                m.strength = 0.012
        if style == 'bun':
            back = posed[main == 'head']
            c = back.mean(0)
            bpy.ops.mesh.primitive_uv_sphere_add(radius=0.055)
            b = bpy.context.object
            b.location = (c[0] / 10, -(back[:, 2].min() - 0.15) / 10,
                          (crown - 0.55 + c[1] - rest[main == 'head'].mean(0)
                           [1]) / 10)
            b.data.materials.append(hair_mat)
            b.parent = o
            bpy.ops.object.shade_smooth()

    white = material('eye', (0.75, 0.74, 0.72), 0.15)
    iris = material('iris', (0.03, 0.02, 0.015), 0.1)
    for side in ('l', 'r'):
        faces = d['faces']['helper-%s-eye' % side]
        c = rest[sorted({i for f in faces for i in f})]
        mid, edge = c.mean(0), c[:, 2].max()
        kind = [1 if np.hypot(*(rest[f].mean(0) - mid)[:2]) < 0.065
                and rest[f].mean(0)[2] > mid[2] else 0 for f in faces]
        _mesh('eye', posed, faces, None, o, mats=[white, iris], which=kind)

    # Clothes: the layer around the body, wider and with less of its shape.
    tight_normal = _normals(posed, tights)

    def wear(name, mat, test, wide, smooth, thick):
        faces = [f for f in tights if test(f, rest[f].mean(0))]
        if faces:
            shape = _smooth(posed + tight_normal * wide, faces, smooth)
            _mesh(name, shape, faces, mat, o, thick)

    def is_top(f, c):
        if of(f, HAND + FOOT) or c[1] > neck:
            return False
        if of(f, ('lowerarm',)):
            return sleeves
        return of(f, ('upperarm',)) or c[1] > waist - 0.95

    def is_bottom(f, c):
        return not of(f, FOOT) and c[1] < waist + 0.1 and not of(
            f, ('upperarm', 'lowerarm') + HAND) and c[1] > rest[:, 1].min() \
            + 0.5
    wear('top', _cloth(top), is_top, 0.17, 3, 0.004)
    if jacket:
        wear('jacket', _cloth(jacket),
             lambda f, c: is_top(f, c) and not (abs(c[0]) < 0.42
                                                and c[2] > 0.3),
             0.30, 4, 0.008)
    if vest:
        wear('vest', _striped('vest ' + vest, vest,
                              ((waist / 10 - 0.02, waist / 10 + 0.035),
                               (waist / 10 + 0.13, waist / 10 + 0.185))),
             lambda f, c: is_top(f, c) and not of(f, ('upperarm', 'lowerarm'))
             and c[1] < neck - 0.1, 0.27, 4, 0.006)
    if helmet:
        _helmet(rest, posed, eye, helmet, o)
    if tool:
        _tool(posed, main, tool, o)
    if skirt:
        faces = d['faces']['helper-skirt']
        low = rest[main == 'lowerleg01.L'][:, 1].max() - 0.4
        faces = [f for f in faces if rest[f].mean(0)[1] > low]
        _mesh('skirt', _smooth(posed, faces, 2), faces, _cloth(bottom), o,
              0.005)
    else:
        wear('trousers', _cloth(bottom), is_bottom, 0.13, 5, 0.004)
    foot = [f for f in body if of(f, FOOT)]
    foot_normal = _normals(posed, foot)
    _mesh('shoes', _smooth(posed + foot_normal * 0.09, foot, 5), foot,
          material('shoe ' + shoes, rgb(shoes), 0.35), o, 0.003)

    floor = posed[sorted({i for f in foot for i in f}), 1].min() / 10 - 0.009
    s = size
    o.scale = (s, s, s)
    o.location = (at[0], at[1], at[2] - floor * s + seat)
    o.rotation_euler = (0, 0, math.radians(turn))
    return o
