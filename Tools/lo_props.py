"""LAST OUT: modelled vehicles, street props, nature and building parts. Pivot on the ground unless noted."""
import math
import random
import unreal

import lo_real
from lo_model import CENTER, PRIM, Model, wanted


def vehicles(mats):
    if not wanted("SM_LO_Wheel"):
        return
    m = Model()
    m.cyl(0, 0, 0, 37, 26, "Rubber", seg=28)
    for i in range(20):
        a = math.radians(i * 18)
        m.box(36.5 * math.cos(a), 36.5 * math.sin(a), 0, 4, 7, 25, "Rubber", yaw=i * 18, bevel=0)
    m.cyl(0, 0, 0, 22, 28, "Steel", seg=20).cyl(0, 0, 0, 8, 32, "Char", seg=12)
    for i in range(5):
        a = math.radians(i * 72)
        m.cyl(14 * math.cos(a), 14 * math.sin(a), 0, 2, 31, "Char", seg=8)
    m.save("SM_LO_Wheel", mats, False)


def street(mats):
    if not wanted("SM_LO_Dish"):
        return
    m = Model()
    m.box(0, 0, 130, 588, 228, 248, "FreightTeal")
    for y in (-116, 116):
        for i in range(26):
            m.box(-275 + i * 22, y, 130, 11, 5, 226, "FreightTeal")
        m.box(0, y, 8, 600, 8, 16, "Steel").box(0, y, 252, 600, 8, 16, "Steel")
    for i in range(20):
        m.box(-275 + i * 29, 0, 256, 14, 222, 4, "FreightTeal", bevel=0)
    for x in (-296, 296):
        for y in (-114, 114):
            m.box(x, y, 130, 10, 14, 258, "Steel")
            for z in (6, 254):
                m.box(x, y, z, 14, 16, 14, "Char")
        m.box(x, 0, 8, 10, 236, 16, "Steel").box(x, 0, 252, 10, 236, 16, "Steel")
    for y in (-56, 56):
        m.box(297, y, 130, 6, 106, 224, "FreightTeal")
        for dy in (-20, 22):
            m.cyl(302, y + dy, 130, 2, 226, "Steel", seg=8).box(304, y + dy, 105, 6, 20, 4, "Steel")
        for z in (50, 130, 210):
            m.box(301, y * 1.85, z, 5, 10, 12, "Char")
    m.save("SM_LO_Container", mats)

    m = Model()
    for i in range(5):
        m.box(0, -38 + i * 19, 37, 78, 17.5, 72, "Wood", bevel=0.8)
    for z in (6, 68):
        m.box(0, 0, z, 84, 100, 8, "Wood").box(41, 0, z, 4, 102, 10, "Steel").box(-41, 0, z, 4, 102, 10, "Steel")
    m.box(41, 0, 37, 4, 8, 78, "Wood", roll=48)
    m.save("SM_LO_Crate", mats)

    m = Model()
    m.cyl(0, 0, 44, 28, 86, "FreightOchre", seg=24)
    for z in (3, 30, 58, 86):
        m.ring(0, 0, z, 28, 1.8, "FreightOchre")
    m.cyl(12, 0, 88, 4, 3, "Steel", seg=10).cyl(-12, 4, 88, 2.5, 3, "Steel", seg=10)
    m.save("SM_LO_Barrel", mats)

    m = Model()
    for i in range(7):
        m.box(0, -54 + i * 18, 14, 120, 13, 2.5, "Wood", bevel=0.4).box(0, -54 + i * 18, 1.5, 120, 11, 2.5, "Wood", bevel=0.4)
    for x in (-54, 0, 54):
        m.box(x, 0, 7.5, 10, 118, 9, "Wood", bevel=0.6)
    m.save("SM_LO_Pallet", mats)

    m = Model()
    m.prism([(-32, 0), (32, 0), (32, 10), (14, 30), (9, 84), (-9, 84), (-14, 30), (-32, 10)], 0, 0, 0, 240, "Concrete")
    for y in (-70, 70):
        m.box(0, y, 85, 5, 24, 3, "Steel").box(29, y, 8, 8, 26, 7, "Char")
    m.save("SM_LO_Barrier", mats)

    for name, glow in (("SM_LO_Lamp", "GlowWarm"), ("SM_LO_LampDead", "Glass")):
        m = Model()
        m.cyl(0, 0, 8, 20, 16, "Concrete", seg=12, top=16).cyl(0, 0, 230, 8, 440, "Steel", seg=12, top=5)
        m.box(8, 0, 60, 4, 10, 26, "Char").cyl(52, 0, 456, 3, 108, "Steel", seg=10, pitch=-78)
        m.box(112, 0, 472, 72, 26, 9, "Steel").box(114, 0, 466, 60, 20, 4, glow, bevel=0)
        m.save(name, mats)

    m = Model()
    rng = random.Random(4)
    for level in range(3):
        for i in range(5 - level % 2):
            m.ball(rng.uniform(-3, 3), -104 + i * 52 + (26 if level % 2 else 0), 13 + level * 21, 20, "Sand", ry=31, rz=13, steps=7)
    m.save("SM_LO_Sandbags", mats)

    m = Model()
    m.cyl(0, 0, 150, 92, 284, "Steel", seg=30)
    for z in (10, 100, 200, 290):
        m.ring(0, 0, z, 92, 3, "Rust")
    m.ball(0, 0, 290, 92, "Steel", rz=22, steps=12)
    for z in range(20, 300, 24):
        m.box(100, 0, z, 4, 36, 3, "Char", bevel=0)
    for y in (-18, 18):
        m.box(100, y, 155, 5, 4, 300, "Char", bevel=0)
    m.cyl(0, -100, 30, 7, 70, "Rust", axis="y", seg=12).ring(0, -140, 30, 13, 2, "FreightOchre", axis="y")
    m.save("SM_LO_Tank", mats)

    m = Model()
    m.box(0, 0, 10, 330, 180, 20, "Char").box(0, 0, 95, 310, 168, 150, "FreightOchre")
    for i in range(9):
        for y in (-85, 85):
            m.box(-110 + i * 12, y, 100, 5, 4, 90, "Char", bevel=0)
    m.box(86, 85, 105, 90, 4, 70, "Steel").box(86, 88, 122, 40, 3, 18, "GlowGreen", bevel=0)
    for i in range(4):
        m.cyl(66 + i * 14, 88, 92, 3, 4, "GlowEmber" if i == 1 else "White", axis="y", seg=8)
    m.cyl(-90, 30, 205, 9, 80, "Char", seg=14).cyl(40, 0, 174, 44, 10, "Steel", seg=20).ring(40, 0, 180, 44, 2, "Char")
    m.save("SM_LO_Generator", mats)

    # Market stall: counter and goods, open side +X
    m, rng = Model(), random.Random(12)
    m.box(-5, 0, 84, 120, 310, 6, "WarmWood", bevel=1.5)
    for y in range(-147, 148, 14):
        m.box(48, y, 42, 3, 13, 80, "WarmWood", bevel=0.5)
    m.box(51, 0, 14, 4, 306, 10, "Wood").box(51, 0, 72, 4, 306, 10, "Wood")
    for x, h in ((-64, 285), (74, 236)):
        for y in (-156, 156):
            m.cyl(x, y, h / 2, 3.2, h, "Steel", seg=12).cyl(x, y, 3, 9, 6, "Char", seg=12)
        m.cyl(x, 0, h - 4, 2.4, 312, "Steel", axis="y", seg=10)
    for y in (-156, 156):
        m.box(5, y, 258, 148, 4, 4, "Steel", pitch=-19.5, bevel=0)
    for i in range(12):  # striped cloth roof with a scalloped front edge
        y, cloth = -154 + i * 28, "ClothWhite" if i % 2 else "ClothTeal"
        m.box(8, y, 264, 178, 28, 1.6, cloth, pitch=-19.5, bevel=0).box(92, y, 224, 1.4, 28, 22, cloth, bevel=0).cyl(92, y, 213, 14, 1.4, cloth, axis="x", seg=18)
    # Tilted crates of produce
    for i, (fruit, r) in enumerate((("CarRed", 4.6), ("FreightOchre", 5.0), ("Green", 4.4), ("Rust", 5.0), ("CarRed", 3.6))):
        y = -122 + i * 61
        for dx, dz, sx, sz in ((-25, 7, 2, 16), (25, -3, 2, 14)):
            m.box(12 + dx, y, 97 + dz, sx, 54, sz, "Wood", pitch=-10, bevel=0.4)
        for s in (-1, 1):
            m.box(12, y + s * 26, 99, 52, 2, 14, "Wood", pitch=-10, bevel=0.4)
        m.box(12, y, 94, 50, 52, 3, "Wood", pitch=-10, bevel=0)
        for a in range(4):
            for c in range(5):
                px = -18 + a * 12 + rng.uniform(-1.5, 1.5)
                m.ball(12 + px, y - 20 + c * 10 + rng.uniform(-1, 1), 101 - px * 0.18 + rng.uniform(0, 2.5), r, fruit, steps=7)
        m.box(50, y, 100, 1.5, 26, 14, "White", pitch=-12, bevel=0)
    # Back shelf, jars, hanging lamp and scales
    m.box(-58, 0, 140, 24, 300, 3, "Wood").box(-58, 0, 186, 24, 300, 3, "Wood")
    for i in range(18):
        for z in (141.5, 187.5):
            h = rng.uniform(12, 24)
            m.cyl(-58 + rng.uniform(-4, 4), -138 + i * 16.2, z + h / 2, rng.uniform(4, 6.4), h, rng.choice(("ShopGlass", "FreightOchre", "Green", "White", "Rust", "FreightTeal")), seg=12)
    m.cyl(0, -70, 214, 0.6, 50, "Char", seg=5).ball(0, -70, 186, 8, "GlowWarm").cyl(0, 80, 214, 0.6, 50, "Char", seg=5).ball(0, 80, 186, 8, "GlowWarm")
    m.box(-28, 130, 97, 26, 30, 18, "Steel", bevel=3).cyl(-28, 130, 110, 15, 2.5, "Steel", seg=20)
    m.box(-62, -60, 34, 50, 70, 66, "Wood").box(-62, 50, 26, 50, 60, 50, "Wood", yaw=10)
    m.save("SM_LO_Stall", mats)

    m = Model()
    for i in range(3):
        m.box(-14 + i * 14, 0, 46, 12, 190, 5, "Wood").box(-26 - i * 2, 0, 62 + i * 14, 4, 190, 11, "Wood", pitch=8)
    for y in (-75, 75):
        m.box(0, y, 22, 44, 7, 44, "Char").box(-24, y, 62, 6, 7, 70, "Char", pitch=8)
    m.save("SM_LO_Bench", mats)

    m = Model()
    m.box(0, 0, 26, 90, 180, 52, "Concrete").box(0, 0, 52, 78, 168, 4, "Dirt")
    rng = random.Random(3)
    for i in range(9):
        lo_real.shrub(m, rng, rng.uniform(-16, 16), -66 + i * 16.5, 66 + rng.uniform(0, 14), rng.uniform(20, 27))
    m.save("SM_LO_Planter", mats)

    m = Model()
    for i in range(3):
        m.ring(0, 0, 11 + i * 21, 27, 11, "Rubber")
    m.save("SM_LO_Tires", mats)

    # Chain-link panel, three metres
    m = Model()
    for i in range(-9, 10):
        m.box(i * 22, 0, 110, 1.6, 1.6, 320, "Char", pitch=45, bevel=0).box(i * 22, 1.4, 110, 1.6, 1.6, 320, "Char", pitch=-45, bevel=0)
    m.keep_inside(290, 40, 200, 110)
    for x in (-146, 146):
        m.cyl(x, 0, 110, 4, 220, "Steel", seg=10)
    for z in (10, 210):
        m.cyl(0, 0, z, 2.5, 290, "Steel", axis="x", seg=8)
    m.save("SM_LO_Fence", mats, [(0, 0, 110, 300, 8, 220)])

    m = Model()
    m.box(0, 0, 110, 190, 150, 190, "Rust").box(0, 0, 210, 206, 166, 12, "Steel").box(0, 0, 12, 206, 166, 12, "Steel")
    for y in (-76, 76):
        m.box(0, y, 135, 150, 4, 80, "Glass").box(0, y * 1.02, 135, 8, 5, 84, "Steel")
    for x in (-96, 96):
        m.box(x, 0, 135, 4, 110, 80, "Glass")
    m.box(0, 0, 250, 12, 40, 90, "Steel").cyl(-17, 0, 292, 13, 10, "Char", axis="y").cyl(17, 0, 292, 13, 10, "Char", axis="y").box(0, 0, 280, 50, 14, 14, "Steel")
    m.save("SM_LO_Gondola", mats)

    m = Model()
    m.cyl(0, 0, 0, 60, 20, "White", axis="x", seg=28, top=95).cyl(34, 0, 0, 3, 60, "Steel", axis="x", seg=8).ball(64, 0, 0, 8, "Char").box(-22, 0, 0, 30, 30, 30, "Steel")
    m.save("SM_LO_Dish", mats, False)


def nature(mats):
    if not wanted("SM_LO_Rubble"):
        return
    for name, seed, squash in (("SM_LO_RockA", 1, 0.7), ("SM_LO_RockB", 7, 0.5), ("SM_LO_RockC", 13, 1.1)):
        m = Model()
        shape = unreal.Transform(unreal.Vector(0, 0, 30), unreal.Rotator(), unreal.Vector(1, 0.8, squash))
        PRIM.append_sphere_box(m.mesh, m.options("Ruin"), shape, 100, 14, 14, 14, CENTER)
        m.rough(34, 0.011, seed).rough(9, 0.04, seed + 1).save(name, mats, None, 28)
    for name, seed, height in (("SM_LO_PineA", 2, 620), ("SM_LO_PineB", 5, 460)):
        m, rng = Model(), random.Random(seed)
        m.cyl(0, 0, height * 0.5, height * 0.028, height, "Bark", seg=9, top=2)
        for i in range(20):
            t = i / 20
            z, r = height * (0.16 + 0.8 * t), (height * 0.25 * (1 - t) + 12) * rng.uniform(0.85, 1.1)
            for k in range(11 - i // 4):
                a = k * 360 / (11 - i // 4) + rng.uniform(-12, 12) + i * 31
                drop = rng.uniform(8, 26) - t * 30
                # A branch with side twigs, all thin blades
                lo_real.flat_leaf(m, 0, 0, z, r, r * 0.3, a, -drop, "Leaf")
                c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
                for q in (0.3, 0.5, 0.7):
                    for side in (-1, 1):
                        lo_real.flat_leaf(m, c * r * q, s * r * q, z - r * q * math.tan(math.radians(drop)), r * 0.42 * (1.2 - q), r * 0.11, a + side * 48, -drop - 8, "Leaf")
        lo_real.flat_leaf(m, 0, 0, height * 0.93, height * 0.1, 12, 0, 90, "Leaf")
        m.save(name, mats, [(0, 0, 150, 30, 30, 300)], 50)
    m, rng = Model(), random.Random(9)
    m.cyl(0, 0, 170, 16, 340, "Bark", seg=9, top=6)
    for i in range(9):
        z, a, ln = 140 + i * 22, rng.uniform(0, 360), rng.uniform(80, 170)
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        m.cyl(c * ln * 0.36, s * ln * 0.36, z + ln * 0.33, 5, ln, "Bark", seg=6, top=1, yaw=a, pitch=-48)
    m.save("SM_LO_DeadTree", mats, [(0, 0, 150, 30, 30, 300)])
    m, rng = Model(), random.Random(21)
    for i in range(26):
        a, r, h = rng.uniform(0, 360), rng.uniform(0, 26), rng.uniform(18, 42)
        m.cyl(math.cos(math.radians(a)) * r, math.sin(math.radians(a)) * r, h * 0.48, 1.6, h, "Grass", seg=3, top=0.1, yaw=a, pitch=-rng.uniform(4, 26))
    m.save("SM_LO_Grass", mats, False)
    m, rng = Model(), random.Random(33)
    for i in range(18):
        s = rng.uniform(8, 30)
        m.box(rng.uniform(-75, 75), rng.uniform(-75, 75), s * 0.25, s * 1.4, s, s * 0.6, rng.choice(("Concrete", "Brick", "Ruin", "Concrete")),
              yaw=rng.uniform(0, 360), pitch=rng.uniform(-25, 25), roll=rng.uniform(-20, 20))
    for i in range(3):
        m.cyl(rng.uniform(-50, 50), rng.uniform(-50, 50), 16, 1, 90, "Rust", seg=6, yaw=rng.uniform(0, 360), pitch=70)
    m.save("SM_LO_Rubble", mats, False)


def building_parts(mats):
    """Pivot on the wall face, +X faces out."""
    if not wanted("SM_LO_Gable"):
        return
    for name, pane in (("SM_LO_Window", "GlowWarm"), ("SM_LO_WindowDark", "Glass")):
        m = Model()
        m.box(0, 0, 0, 4, 92, 122, pane, bevel=0)
        for y in (-48, 48):
            m.box(3, y, 0, 10, 8, 132, "Wood")
        for z in (-63, 63):
            m.box(3, 0, z, 10, 104, 8, "Wood")
        m.box(3, 0, 0, 5, 4, 122, "Wood").box(3, 0, 16, 5, 92, 4, "Wood").box(8, 0, -70, 22, 116, 6, "Concrete")
        for y in (-74, 74):
            m.box(3, y, 0, 4, 42, 124, "FreightTeal")
            for i in range(8):
                m.box(5.5, y, -50 + i * 14, 2, 34, 9, "FreightTeal", pitch=-20, bevel=0)
        m.save(name, mats, False)
    m = Model()
    m.box(0, 0, 108, 6, 100, 216, "Wood")
    for y in (-25, 25):
        for z in (60, 150):
            m.box(4, y, z, 3, 34, 66, "Wood")
    for y in (-56, 56):
        m.box(3, y, 112, 12, 12, 224, "Concrete")
    m.box(3, 0, 226, 14, 128, 12, "Concrete").ball(8, 38, 104, 3.5, "Steel").box(14, 0, 4, 46, 130, 8, "Concrete").box(30, 0, 250, 70, 150, 6, "Roof", pitch=-12)
    m.save("SM_LO_HouseDoor", mats, False)
    # Unit gable: ridge along Y, 100 each way, pivot at the eaves. Scaled to the building.
    m = Model()
    m.prism([(-50, 0), (50, 0), (0, 100)], 0, 0, 0, 100, "Roof")
    m.save("SM_LO_Gable", mats)


def build(mats):
    vehicles(mats)
    street(mats)
    nature(mats)
    building_parts(mats)
