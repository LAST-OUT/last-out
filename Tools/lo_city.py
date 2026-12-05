"""LAST OUT: modern street set. Cars, palms, shopfronts, parasols, and the Outfitter and holding cell added to the maps.

All shapes are our own. Nothing here copies another game's assets, names or layouts.
"""
import math
import random
import unreal

import lo_real
from lo_model import Model, wanted

TAG = "LO_City1"


def street(mats):
    if wanted("SM_LO_PalmA"):
        for name, seed, height in (("SM_LO_PalmA", 3, 640), ("SM_LO_PalmB", 8, 480)):
            m = Model()
            lo_real.palm(m, random.Random(seed), height)
            m.save(name, mats, [(0, 0, 150, 34, 34, 300)], 40)
    if wanted("SM_LO_Shopfront"):
        # Glass shopfront, 300 wide and 300 high. Pivot on the ground at the wall face, +X is the street.
        m = Model()
        m.box(0, 0, 150, 6, 292, 268, "GlowShop", bevel=0)
        for y in (-148, 0, 148):
            m.box(8, y, 150, 14, 7, 300, "Char", bevel=1)
        for z in (9, 225, 293):
            m.box(8, 0, z, 14, 300, 8 if z > 9 else 18, "Char", bevel=1)
        m.box(14, 12, 110, 5, 3, 50, "Steel", bevel=0.5)
        rng = random.Random(6)
        for y in (-104, -54, 54, 104):
            m.box(7, y, 70, 2, 40, 5, "WarmWood", bevel=0).box(7, y, 130, 2, 40, 5, "WarmWood", bevel=0)
            for z in (84, 144):
                m.box(7.4, y + rng.uniform(-8, 8), z, 1.6, rng.uniform(12, 26), rng.uniform(16, 26), rng.choice(("CarRed", "CarBlue", "FreightOchre", "White")), bevel=0)
        m.save("SM_LO_Shopfront", mats, False)
        # Sloped canvas awning, 300 wide
        for name, cloth in (("SM_LO_AwningRed", "ClothRed"), ("SM_LO_AwningTeal", "ClothTeal")):
            m = Model()
            for i in range(10):
                m.box(62, -135 + i * 30, -22, 134, 30, 3, "White" if i % 2 else cloth, pitch=-18, bevel=0)
                m.box(125, -135 + i * 30, -54, 3, 30, 20, "White" if i % 2 else cloth, bevel=0)
            for y in (-146, 146):
                m.cyl(60, y, -36, 1.6, 124, "Steel", seg=8, pitch=60)
            m.save(name, mats, False)
        # Wood-slat facade panel, 300 wide, 200 high, pivot at its centre
        m = Model()
        m.box(1, 0, 0, 4, 300, 200, "Char", bevel=0)
        for i in range(20):
            m.box(6, 0, -95 + i * 10, 6, 300, 7, "WarmWood", bevel=0.4)
        m.save("SM_LO_Slats", mats, False)
        # Wide modern window, 240 x 130, pivot at its centre
        for name, pane in (("SM_LO_Pane", "ShopGlass"), ("SM_LO_PaneLit", "GlowShop")):
            m = Model()
            m.box(0, 0, 0, 4, 236, 126, pane, bevel=0)
            for y in (-118, 0, 118):
                m.box(4, y, 0, 10, 6, 132, "Char", bevel=0.5)
            for z in (-64, 64):
                m.box(4, 0, z, 10, 242, 6, "Char", bevel=0.5)
            m.save(name, mats, False)
        m = Model()
        m.cyl(0, 0, 118, 2.5, 236, "Steel", seg=10).cyl(0, 0, 4, 26, 8, "Concrete", seg=18)
        m.cyl(0, 0, 226, 130, 44, "ClothRed", seg=10, top=4).cyl(0, 0, 75, 40, 4, "WarmWood", seg=22)
        for a in (40, 160, 280):
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            m.box(c * 74, s * 74, 45, 38, 38, 4, "WarmWood", yaw=a).box(c * 92, s * 92, 68, 4, 38, 40, "WarmWood", yaw=a, pitch=6)
            for dx, dy in ((-14, -14), (-14, 14), (14, -14), (14, 14)):
                m.cyl(c * 74 + dx, s * 74 + dy, 22, 1.4, 44, "Steel", seg=6)
        m.save("SM_LO_Cafe", mats, [(0, 0, 40, 80, 80, 80)])
        # Cell bars, 300 wide, 280 high, pivot on the ground
        m = Model()
        for i in range(21):
            m.cyl(0, -145 + i * 14.5, 140, 1.8, 280, "Steel", seg=8)
        for z in (6, 140, 274):
            m.box(0, 0, z, 7, 300, 7, "Char", bevel=0.8)
        m.save("SM_LO_Bars", mats, [(0, 0, 140, 12, 300, 280)])


# ---------------------------------------------------------------- Maps

def cell(b, x, y, yaw_sign, words):
    """Barred room, 8 x 6 m, with its open-barred side towards yaw_sign on Y."""
    f = "Gameplay/Cell"
    w, d, h = 800, 600, 300
    back = y - yaw_sign * d / 2
    front = y + yaw_sign * d / 2
    b.box(x, y, 3, w, d, 6, "Concrete", f)
    b.box(x, back, h / 2, w, 24, h, "Plaster", f)
    for s in (-1, 1):
        b.box(x + s * w / 2, y, h / 2, 24, d, h, "Plaster", f)
    b.box(x, y, h + 8, w + 60, d + 60, 18, "Blue", f)
    for i in (-1, 0, 1):
        b.prop("SM_LO_Bars", x + i * 262, front, 6, 90, f, scale=(1, 0.9, 1.03))
    b.box(x, front, h - 2, w, 14, 14, "Blue", f, solid=False)
    for s in (-1, 1):
        b.box(x + s * 270, back + yaw_sign * 55, 48, 190, 70, 12, "WarmWood", f)
        b.box(x + s * 270, back + yaw_sign * 55, 22, 180, 12, 40, "Steel", f)
    b.box(x, y, h - 8, 120, 24, 8, "GlowShop", f, solid=False)
    b.point(x, y, h - 40, (0.9, 0.95, 1.0), 4000, 900, f)
    b.text(words, x, front + yaw_sign * 22, h + 34, 90 * yaw_sign, 46, (190, 215, 255))
    a = b.spawn(unreal.LOHoldingCell, x, y, 6, 90 * yaw_sign, "Gameplay", "HoldingCell")
    a.set_editor_property("tags", [TAG])


def outfitter(b, x, y, yaw):
    a = b.spawn(b.c["BP_Outfitter"], x, y, 50, yaw, "Gameplay", "Outfitter")
    a.set_editor_property("tags", [TAG])


def clear(b, taken, x, y, r):
    return not any(x0 - r < x < x1 + r and y0 - r < y < y1 + r for x0, x1, y0, y1 in taken)


def footprint(b):
    found = []
    for a in b.actors.get_all_level_actors():
        if isinstance(a, (unreal.StaticMeshActor, unreal.LOInteractableActor, unreal.PlayerStart, unreal.LOAmbientNpc)):
            at, half = a.get_actor_bounds(False)
            if half.x < 3000 and half.y < 3000 and at.z - half.z < 260 and at.z + half.z > 12:
                found.append((at.x - half.x, at.x + half.x, at.y - half.y, at.y + half.y))
    return found


def pavement(b, x0, x1, y, folder):
    b.box((x0 + x1) / 2, y, 4, x1 - x0, 330, 10, "Pavement", folder)
    b.box((x0 + x1) / 2, y - math.copysign(168, y), 5, x1 - x0, 16, 14, "Concrete", folder)


def mow(b, rects):
    """Takes grass and stones off ground that has just been paved."""
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOScatter):
            items = a.get_editor_property("items")
            keep = [t for t in items if not any(x0 < t.translation.x < x1 and y0 < t.translation.y < y1 for x0, x1, y0, y1 in rects)]
            if len(keep) != len(items):
                a.set_editor_property("items", keep)


def add_gate(b):
    """Raven's Gate: bright lived-in Core street, Outfitter, holding cell. Runs after every other layer."""
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    f = "Core/City"
    for side in (-1, 1):
        pavement(b, -6900, -1100, side * 640, f)
    cell(b, -1500, -4080, 1, "HOLDING CELL")
    mow(b, [(-6950, -1050, -820, -440), (-6950, -1050, 440, 820), (-1950, -1050, -4420, -3700)])
    outfitter(b, -3050, 1150, -90)
    b.prop("SM_LO_Stall", -3050, 1450, 0, -90, f)
    # BLUEFOR base front (y = -1650) and sides
    n = "Core/Checkpoint"
    b.box(-2100, -1900, 392, 740, 540, 24, "CarWhite", n)
    b.box(-2100, -1900, 40, 716, 516, 80, "Concrete", n)
    b.box(-2100, -1645, 235, 704, 8, 30, "CarWhite", n, solid=False)
    for x in (-2360, -1840):
        b.prop("SM_LO_Pane", x, -1648, 150, 90, n, scale=(1, 0.62, 0.9), solid=False)
    for side, yaw in ((-1, 180), (1, 0)):
        b.prop("SM_LO_Pane", -2100 + side * 352, -1900, 210, yaw, n, solid=False)
    b.box(-2300, -1900, 440, 130, 110, 80, "Steel", n)
    b.box(-1860, -2000, 560, 8, 8, 330, "Steel", n, shape="Cylinder")
    b.box(-1860, -1935, 690, 3, 120, 70, "Blue", n, solid=False)
    taken = footprint(b)
    for i, x in enumerate(range(-6650, -1300, 640)):
        for side in (-1, 1):
            y = side * 775  # residents walk at 700
            if clear(b, taken, x, y, 30):
                b.prop("SM_LO_PalmA" if (i + side) % 3 else "SM_LO_PalmB", x, y, 0, i * 67, f, scale=0.95 + (i % 4) * 0.08)
    cars = [(-5750, -360, 0, "SM_LO_CarA"), (-4650, 360, 180, "SM_LO_CarB"), (-2900, -360, 0, "SM_LO_CarC"), (-2450, -1250, 90, "SM_LO_CarPolice"), (-1780, -1250, 90, "SM_LO_CarPolice")]
    for x, y, yaw, name in cars:
        if clear(b, taken, x, y, 110):
            b.prop(name, x, y, 88, yaw, f)
    for x, y in ((-5500, 1050), (-5850, 1250), (-5500, 1480)):
        if clear(b, taken, x, y, 90):
            b.prop("SM_LO_Cafe", x, y, 0, x % 90, f)
    return True


def add_outskirts(b):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    f = "City"
    for side in (-1, 1):
        pavement(b, -9000, -3100, side * 640, f)
    cell(b, -8300, -3800, 1, "LOWFIELD HOLDING CELL")
    outfitter(b, -8600, -350, 0)
    mow(b, [(-9050, -3050, -820, -440), (-9050, -3050, 440, 820), (-8750, -7850, -4150, -3400)])
    taken = footprint(b)
    for i, x in enumerate(range(-8900, 9000, 720)):
        for side in (-1, 1):
            pool = side < 0 and any(abs(x - p) < 750 for p in (-8500, -2500, 3500))  # vehicles drive out here
            if not pool and clear(b, taken, x, side * 700, 40) and (x < -3000 or (i + side) % 3 == 0):
                b.prop("SM_LO_PalmA" if i % 2 else "SM_LO_PalmB", x, side * 700, 0, i * 71, f, scale=0.9 + (i % 5) * 0.08)
    for x, y, yaw, name in ((-7400, -360, 0, "SM_LO_CarB"), (-5900, 360, 180, "SM_LO_CarC"), (-4100, -360, 0, "SM_LO_CarA")):
        if clear(b, taken, x, y, 110):
            b.prop(name, x, y, 85, yaw, f)
    return True
