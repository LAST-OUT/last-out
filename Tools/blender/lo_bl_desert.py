"""LAST OUT: desert plants to match the owner's screenshots (dry yellow scrub in clumps on golden sand).

  SM_LO_Grass   replaces the green grass tuft everywhere it is scattered: a dry desert scrub, about 80 cm tall,
                thin forking twigs in pale straw and grey, small dry leaf flakes at the tips. Low poly for scatter.
Run: blender -b --factory-startup --python Tools/blender/lo_bl_desert.py -- <out folder> [names]
"""
import math
import os
import random
import sys

import bmesh
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402

EXTRA = {
    "DryTwig": dict(color=(0.36, 0.28, 0.14), rough=0.85, wear=0.0, grime=0.25),
    "DryLeaf": dict(color=(0.6, 0.45, 0.14), rough=0.8, wear=0.0, grime=0.2),
}


def paints():
    p = lo_bl.paints()
    for key, args in EXTRA.items():
        if key not in p:
            p[key] = lo_bl.paint("P_" + key, **args)


def tube(bm, a, b, ra, rb, sides=5):
    """A tapered twig from a to b (Blender metres)."""
    axis = (b - a).normalized()
    side = axis.cross(Vector((0, 0, 1)) if abs(axis.z) < 0.95 else Vector((1, 0, 0))).normalized()
    up = axis.cross(side)
    rings = []
    for p, r in ((a, ra), (b, rb)):
        ring = []
        for i in range(sides):
            t = 2 * math.pi * i / sides
            ring.append(bm.verts.new(p + (side * math.cos(t) + up * math.sin(t)) * r))
        rings.append(ring)
    for i in range(sides):
        j = (i + 1) % sides
        bm.faces.new((rings[0][i], rings[0][j], rings[1][j], rings[1][i]))
    bm.faces.new(list(reversed(rings[1])))


def flake(bm, at, size, rng):
    """A small bent leaf: two triangles folded along a random direction."""
    d = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.3, 1))).normalized()
    s = d.cross(Vector((0, 0, 1))).normalized() if abs(d.z) < 0.95 else Vector((1, 0, 0))
    tip = at + d * size
    mid = at + d * size * 0.5
    v0, v1 = bm.verts.new(at), bm.verts.new(tip)
    vl, vr = bm.verts.new(mid + s * size * 0.28 + Vector((0, 0, size * 0.08))), bm.verts.new(mid - s * size * 0.28 + Vector((0, 0, size * 0.08)))
    for a, b, c in ((v0, vl, v1), (v0, v1, vr)):
        bm.faces.new((a, b, c))
        back = [bm.verts.new(p.co + d.cross(s).normalized() * 0.0004) for p in (a, c, b)]  # back face, a hair behind
        bm.faces.new(back)


def scrub(seed=7):
    m = Model("SM_LO_Grass")
    rng = random.Random(seed)
    wood, leaves = bmesh.new(), bmesh.new()
    tips = []

    def grow(start, direction, length, radius, depth):
        end = start + direction * length
        tube(wood, start, end, radius, radius * 0.55)
        if depth == 0 or length < 0.08:
            tips.append(end)
            return
        for _ in range(2 if depth > 1 else 3):
            d = (direction + Vector((rng.uniform(-0.7, 0.7), rng.uniform(-0.7, 0.7), rng.uniform(-0.1, 0.5)))).normalized()
            grow(end, d, length * rng.uniform(0.55, 0.75), radius * 0.6, depth - 1)
        tips.append(end)

    for i in range(11):
        yaw = 2 * math.pi * i / 11 + rng.uniform(-0.25, 0.25)
        lean = rng.uniform(0.35, 0.95)
        d = Vector((math.cos(yaw) * math.sin(lean), math.sin(yaw) * math.sin(lean), math.cos(lean))).normalized()
        base = Vector((rng.uniform(-0.04, 0.04), rng.uniform(-0.04, 0.04), -0.02))
        grow(base, d, rng.uniform(0.26, 0.4), 0.009, 2)
    for t in tips:
        for _ in range(6):
            flake(leaves, t + Vector((rng.uniform(-0.03, 0.03), rng.uniform(-0.03, 0.03), rng.uniform(-0.03, 0.02))), rng.uniform(0.035, 0.06), rng)
    m._add(wood, "DryTwig", (0, 0, 0), 0, 0, 0, smooth=True)
    m._add(leaves, "DryLeaf", (0, 0, 0), 0, 0, 0, smooth=False)
    return m


ASSETS = {"SM_LO_Grass": scrub}


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    root = args[0]
    names = args[1:] or list(ASSETS)
    for name in names:
        lo_bl.reset()
        lo_bl.PAINTS.clear()
        paints()
        ASSETS[name]().save(root)


main()
