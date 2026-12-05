"""LAST OUT props made in Blender. Pivot = centre of the box the game gives the object; +X is the side people use.
Run: blender -b --factory-startup --python Tools/blender/lo_bl_props.py -- <SourceArt/Blender> [SM_LO_Name ...]
"""
import math
import os
import random
import sys

from mathutils import Vector, noise

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402


def door(m, hinge_x, hinge_y, z, width, height, thick, angle, mat, side=1):
    """A hinged door. angle 0 = closed along +Y (side=1) or -Y (side=-1); positive swings it out toward +X."""
    a = math.radians(angle)
    dx, dy = math.sin(a), math.cos(a) * side
    cx, cy = hinge_x + dx * width / 2.0, hinge_y + dy * width / 2.0
    yaw = -angle * side
    m.box(cx, cy, z, thick, width, height, mat, yaw=yaw)
    return cx, cy, yaw


def key_box():
    """Garage station (30 deep, 80 wide, 120 tall): a post-mounted key cabinet, one door open on the hooks."""
    m = Model("SM_LO_KeyBox")
    m.box(-2, 0, -58, 34, 56, 4, "DarkSteel")
    for y in (-20, 20):
        m.box(-6, y, -57, 10, 4, 2.5, "Steel")  # anchor plates
    m.box(-6, 0, -14, 9, 9, 84, "Olive")
    m.box(-7, 0, 26.5, 13, 34, 4, "OliveDark")  # bracket under the cabinet
    # Cabinet shell, front at x = 1
    m.box(-7, 0, 30, 14, 76, 3, "Olive").box(-7, 0, 59, 16, 80, 3, "Olive")
    for y in (-37, 37):
        m.box(-7, y, 44, 14, 2.5, 30, "Olive")
    m.box(-13, 0, 44, 2.5, 76, 30, "OliveDark")
    # Inside: hook rail with keys and fobs
    m.box(-11, 0, 52, 2, 70, 3, "Steel")
    for i, y in enumerate(range(-30, 34, 10)):
        m.cyl(-7, y, 52, 0.5, 8, "Steel", axis="x", seg=8)
        m.torus(-3.5, y, 48, 1.6, 0.35, "Brass", axis="y")
        if i % 3 == 2:
            continue
        if i % 2:
            m.box(-3.5, y, 42.5, 1.4, 3.4, 6, "Black", bevel=0.4).box(-2.7, y, 44, 0.3, 1.0, 1.0, "LampRed", bevel=0)
        else:
            m.box(-3.5, y, 41.5, 0.4, 4, 6.5, "Paper", bevel=0.1).box(-3.5, y, 45, 1.0, 1.2, 1.2, "Steel", bevel=0)
            m.box(-3.2, y, 42, 0.3, 2.6, 0.5, "Red" if i % 4 else "Blue", bevel=0)
    m.box(-11, 0, 36, 2, 70, 2, "Steel")
    for y in (-26, -12, 6, 20):
        m.cyl(-7, y, 36, 0.5, 8, "Steel", axis="x", seg=8)
        m.box(-3.5, y, 31.5, 1.2, 2.4, 5, "Black", bevel=0.3)
    # Left door shut with the stencil, right door swung open
    m.box(1, -18.5, 44, 2, 37, 29, "Olive")
    m.text(2.2, -18.5, 47, "KEYS", 7.5, "Sand", depth=0.4)
    m.box(1.8, -3, 40, 1.5, 2, 6, "DarkSteel")  # latch
    door(m, 1, 37, 44, 37, 29, 2, 105, "Olive", side=-1)
    m.box(1.5, 0, 31, 1, 76, 3, "Hazard", bevel=0.2)
    # Padlock hanging open, amber lamp on top, a small serial plate
    m.torus(3.5, -1, 37, 1.3, 0.4, "Steel", axis="x").box(3.5, -1, 34.5, 2, 3, 3.2, "Brass", bevel=0.4)
    m.cyl(-7, 28, 62.5, 2.4, 3, "DarkSteel").cyl(-7, 28, 65, 2.0, 3, "LampAmber", bevel=0.4)
    m.box(-1.8, 0, 6, 0.4, 14, 5, "Steel", bevel=0.1)
    return m


def fuse_box():
    """House security box (16 deep, 50 wide, 70 tall) on a wall: door open on four fuse holders."""
    m = Model("SM_LO_FuseBox")
    m.box(-6, 0, 0, 4, 50, 70, "OliveDark")  # back plate
    m.box(-1, 0, 33.5, 12, 50, 3, "Olive").box(-1, 0, -33.5, 12, 50, 3, "Olive")
    for y in (-23.5, 23.5):
        m.box(-1, y, 0, 12, 3, 64, "Olive")
    # Rail and fuses: green, blue, purple, red
    m.box(-3, 0, 8, 2, 40, 4, "Steel")
    for i, (y, color) in enumerate(zip((-15, -5, 5, 15), ("Green", "Blue", "Purple", "Red"))):
        m.box(-1.5, y, 8, 3, 7, 22, "Black", bevel=0.5)
        m.cyl(1.2, y, 8, 2.6, 13, color, seg=16)
        m.cyl(1.2, y, 15.5, 2.8, 2.5, "Brass", seg=16).cyl(1.2, y, 0.5, 2.8, 2.5, "Brass", seg=16)
        m.box(0.2, y, -7, 0.4, 7, 3, "Paper", bevel=0.1)
        m.box(0.4, y, 22, 0.6, 2, 2, "LampGreen" if i < 3 else "LampRed", bevel=0)
    # Main switch on the lower half
    m.box(-2, 8, -18, 4, 16, 16, "DarkSteel").box(1, 8, -18, 2, 4, 10, "Steel")
    m.cyl(3, 8, -12, 1.2, 8, "Steel", axis="x", seg=10).box(7, 8, -12, 2.5, 7, 3, "Red", bevel=0.6)
    m.text(0.2, -10, -18, "MAIN", 3.5, "Sand", depth=0.3)
    # Door swung out on the left hinge; hazard band on the frame, stencil underneath
    door(m, 5, -25, 0, 50, 68, 2, 110, "Olive", side=1)
    m.box(5.3, 0, 33.5, 0.8, 50, 3, "Hazard", bevel=0.2)
    m.text(5.3, 0, -33.5, "SECURITY", 2.6, "Yellow", depth=0.3)
    # Conduits into the wall below
    for y in (-12, 12):
        m.cyl(-2, y, -45, 2.2, 20, "DarkSteel", seg=12)
        m.torus(-2, y, -36, 2.5, 0.6, "Steel")
    return m


def handcuffs():
    """Worn handcuffs. Pivot between the wrists; +X runs from the left wrist to the right one, so each ring
    circles a wrist along X. The game places it between the two hand bones."""
    m = Model("SM_LO_Handcuffs")
    for side in (-1, 1):
        x = side * 6.5
        m.torus(x, 0, 0, 3.7, 0.55, "Steel", axis="x")  # the closed ring
        m.box(x, 0, -3.9, 1.8, 2.6, 1.8, "DarkSteel", bevel=0.3)  # lock body under the wrist
        m.box(x, 0, -4.2, 0.4, 1.0, 0.6, "Black", bevel=0)  # key hole
        m.cyl(x - side * 1.3, 0, -3.9, 0.6, 1.2, "Steel", axis="x", seg=10)  # swivel
    # Short chain between the swivels
    for i, x in enumerate((-3.6, -2.0, -0.4, 1.2, 2.8)):
        m.torus(x + 0.4, 0, -3.9, 0.85, 0.22, "Steel", axis="y" if i % 2 else "z")
    return m


# ---------------------------------------------------------------- field props (pivot on the ground, same size as the old ones)

def sandbags():
    """A low wall of filled bags, three courses, running along Y (260 long, 45 deep, about 65 high)."""
    m = Model("SM_LO_Sandbags", tex=2048)
    m.collision = "box"
    rng = random.Random(7)
    seed = 0
    for level in range(3):
        count = 5 if level % 2 == 0 else 4
        for i in range(count):
            y = -104 + i * 52 + (26 if level % 2 else 0)
            seed += 1
            m.bag(rng.uniform(-3, 3), y + rng.uniform(-2, 2), level * 20.5, 60, 42 + rng.uniform(-3, 3), 25, "Burlap" if rng.random() > 0.3 else "BurlapOlive",
                  yaw=rng.uniform(-5, 5), roll=rng.uniform(-3, 3), seed=seed)
    return m


def fence_hesco():
    """One metre of HESCO: a welded wire basket lined with geotextile, filled with earth, two bags on top.
    100 long (Y), 60 deep, liner bulging between the wires. The game repeats and stretches it along a yard."""
    m = Model("SM_LO_FenceHesco", tex=2048)
    sx, sy, sz = 56.0, 96.0, 66.0
    cy, cx, cz = sy / 10.0, sx / 6.0, sz / 7.0

    def warp(u, p):
        a = Vector((abs(u.x), abs(u.y), abs(u.z)))
        q = Vector(p)
        if a.z >= 0.499 and u.z > 0:  # earth fill, sunk a little below the rim, heaped in the middle
            heap = (1 - (2 * u.x) ** 2) * (1 - (2 * u.y) ** 4)
            q.z += -4 + heap * 3 + noise.noise(p / 6.0) * 1.6 + noise.noise(p / 1.7) * 0.5
            return q
        if a.z >= 0.499:
            return q
        bump = noise.noise(p / 4.0) * 0.4
        if a.x >= 0.499:  # long faces
            s = abs(math.sin(math.pi * (p.y + sy / 2) / cy) * math.sin(math.pi * (p.z + sz / 2) / cz))
            q.x += math.copysign(1.8 * s + bump, u.x)
        elif a.y >= 0.499:
            s = abs(math.sin(math.pi * (p.x + sx / 2) / cx) * math.sin(math.pi * (p.z + sz / 2) / cz))
            q.y += math.copysign(1.8 * s + bump, u.y)
        return q
    m.grid_box(0, 0, sz / 2, sx, sy, sz, "Liner", cuts=48, warp=warp)
    # Wire grid just proud of the flat liner, so the cloth bulges out between the wires
    for side in (-1, 1):
        for k in range(11):
            y = -sy / 2 + k * cy
            m.cyl(side * (sx / 2 + 0.3), y, sz / 2 + 1, 0.35, sz + 2, "Wire", seg=6, bevel=0)
        for k in range(8):
            z = k * cz
            m.cyl(side * (sx / 2 + 0.3), 0, z + 0.5, 0.35, sy, "Wire", axis="y", seg=6, bevel=0)
            m.cyl(0, side * (sy / 2 + 0.3), z + 0.5, 0.35, sx, "Wire", axis="x", seg=6, bevel=0)
        for k in range(7):
            x = -sx / 2 + k * cx
            m.cyl(x, side * (sy / 2 + 0.3), sz / 2 + 1, 0.35, sz + 2, "Wire", seg=6, bevel=0)
        # Joining coil at each end, a thicker spiral rod
        for corner in (-1, 1):
            m.cyl(corner * (sx / 2 + 0.3), side * (sy / 2 + 0.3), sz / 2 + 1, 0.7, sz + 2, "Wire", seg=8, bevel=0)
    m.bag(0, -24, sz - 3, 58, 40, 22, "BurlapOlive", yaw=86, seed=31)
    m.bag(1, 25, sz - 3, 56, 40, 22, "Burlap", yaw=93, roll=3, seed=32)
    return m


JERSEY = [(-32, 0), (32, 0), (32.5, 1), (32.5, 9), (31.5, 10.5), (14.5, 29), (13.8, 31), (9.4, 82), (8.4, 84), (-8.4, 84), (-9.4, 82), (-13.8, 31), (-14.5, 29), (-31.5, 10.5), (-32.5, 9), (-32.5, 1)]


def barrier():
    """Jersey barrier, 240 long: chipped cast concrete, lifting loops on top, drain slots at the foot."""
    m = Model("SM_LO_Barrier")
    m.collision = "box"
    m.extrude(0, 0, 0, JERSEY, 240, "RawConcrete", slices=40, rough=0.9, seed=3)
    for y in (-70, 70):
        m.torus(0, y, 84, 5, 0.9, "RustSteel", axis="x")
    for y in (-60, 60):
        for side in (-1, 1):
            m.box(side * 32.4, y, 4, 1.2, 30, 6, "Black", bevel=0.3)
    # A run of rust from each loop down the side
    for y in (-70, 70):
        for side in (-1, 1):
            m.box(side * 11.3, y + 2, 64, 0.4, 3.5, 34, "RustSteel", pitch=0, roll=side * 5, bevel=0)
    return m


def barrel():
    """A steel drum, olive paint worn through, two rolling hoops, dented. 56 across, 87 tall."""
    m = Model("SM_LO_Barrel")
    m.collision = "box"
    profile = [(1.0, 0.6), (25.6, 0.6), (27.4, 1.2), (28.2, 2.6), (27.5, 3.8), (27.8, 5.5), (27.8, 26.5), (28.7, 28.3), (28.7, 30.3), (27.8, 32),
               (27.8, 54.5), (28.7, 56.3), (28.7, 58.3), (27.8, 60), (27.8, 81.5), (27.5, 83.2), (28.2, 84.4), (27.6, 86.2), (26.0, 86.6), (25.4, 85.3), (1.0, 85.3)]
    m.tint = (0.27, 0.29, 0.14)  # olive; maps repaint single drums through MI_LO_B_Barrel_<Surface>
    m.lathe(0, 0, 0, profile, "DrumBase", seg=40, dent=1.3, seed=5)
    m.cyl(12, 0, 86.3, 4.2, 2.2, "DarkSteel", seg=12, bevel=0.3).cyl(-12, 4, 86, 2.8, 1.6, "DarkSteel", seg=10, bevel=0.2)
    m.box(12, 0, 87.6, 1.2, 5, 0.8, "DarkSteel", bevel=0.1)
    return m


def crate():
    """Supply crate, 84 deep, 100 wide, 74 tall: olive boards with framing battens, rope handles, stencils."""
    m = Model("SM_LO_Crate")
    m.collision = "box"
    W, D, H = 100.0, 84.0, 74.0
    # Boards: four per side, a hair apart so the gaps show
    for i in range(4):
        z = 4 + (i + 0.5) * (H - 8) / 4
        h = (H - 8) / 4 - 0.6
        for side in (-1, 1):
            m.box(side * (D / 2 - 1.2), 0, z, 2.4, W - 4, h, "OliveWood", bevel=0.4)
            m.box(0, side * (W / 2 - 1.2), z, D - 4, 2.4, h, "OliveWood", bevel=0.4)
    for i in range(5):
        m.box(0, -W / 2 + 2 + (i + 0.5) * (W - 4) / 5, H - 1.5, D - 2, (W - 4) / 5 - 0.6, 3, "OliveWood", bevel=0.4)
    m.box(0, 0, 2, D - 2, W - 2, 4, "Planks", bevel=0.4)
    # Framing battens round every face
    for side in (-1, 1):
        x = side * (D / 2 + 0.6)
        m.box(x, 0, 5, 2.2, W + 1, 7, "OliveWood", bevel=0.5).box(x, 0, H - 5, 2.2, W + 1, 7, "OliveWood", bevel=0.5)
        for y in (-1, 1):
            m.box(x, y * (W / 2 - 3), H / 2, 2.2, 7, H - 2, "OliveWood", bevel=0.5)
        m.box(x, 0, H / 2, 2.0, 6, H - 14, "OliveWood", roll=side * 0, pitch=0, yaw=0, bevel=0.5)
        y2 = side * (W / 2 + 0.6)
        m.box(0, y2, 5, D + 1, 2.2, 7, "OliveWood", bevel=0.5).box(0, y2, H - 5, D + 1, 2.2, 7, "OliveWood", bevel=0.5)
        # Rope handle on each end, through two cleats
        for x2 in (-14, 14):
            m.box(x2, y2 + side * 1.6, 46, 6, 2.5, 8, "Planks", bevel=0.5)
        m.cyl(0, y2 + side * 4.2, 43, 1.1, 30, "Rope", axis="x", seg=8, bevel=0)
    # Steel corner caps and hasps on the lid
    for sx in (-1, 1):
        for sy in (-1, 1):
            for z in (2.5, H - 2.5):
                m.box(sx * (D / 2 - 1), sy * (W / 2 - 1), z, 6, 6, 5.5, "DarkSteel", bevel=0.6)
    for y in (-28, 28):
        m.box(D / 2 + 1.8, y, H - 7, 0.6, 5, 10, "DarkSteel", bevel=0.2).cyl(D / 2 + 2.4, y, H - 10, 0.9, 3, "Steel", axis="y", seg=8, bevel=0)
    m.text(D / 2 + 1.75, 0, 40, "SUPPLY 04", 8.5, "Sand", depth=0.2)
    m.text(D / 2 + 1.75, 0, 27, "LOT 26-117  2 x 75 KG", 3.6, "Sand", depth=0.2)
    return m


TYRE = [(17.5, 1.5), (22, 0.2), (28, 0.6), (31.2, 2.6), (32.6, 5.6), (33, 10.5), (32.6, 15.4), (31.2, 18.4), (28, 20.4), (22, 20.8), (17.5, 19.5), (16.2, 15), (16.0, 10.5), (16.2, 6), (17.5, 1.5)]


def tires():
    """Three worn car tyres, stacked a little off true."""
    m = Model("SM_LO_Tires")
    m.collision = "box"
    rng = random.Random(4)
    for i in range(3):
        m.lathe(rng.uniform(-2, 2), rng.uniform(-2, 2), i * 20.5, TYRE, "Tyre", seg=56, tread=(30, 0.9, 32.4), dent=0.0, yaw=rng.uniform(0, 90),
                pitch=rng.uniform(-2.5, 2.5), roll=rng.uniform(-2.5, 2.5), caps=False)
    return m


def container():
    """Twenty-foot shipping container, 592 long (X), 232 wide, 258 tall, doors at +X. Baked in light paint: the
    tint (rust red here) and the maps' paint choices colour it."""
    m = Model("SM_LO_Container", tex=2048)
    m.collision = "box"
    m.tint = (0.5, 0.2, 0.1)
    paint = "ContainerBase"
    m.box(0, 0, 9, 586, 226, 10, "DarkSteel")
    for side in (-1, 1):
        m.corrugated(0, side * 110, 130, 572, 232, paint, yaw=side * 90, dent=1.6, seed=side + 2)
        m.box(0, side * 112, 251, 592, 9, 9, paint, bevel=0.8).box(0, side * 112, 11, 592, 10, 16, paint, bevel=0.8)
        for x in (-292, 292):
            m.box(x, side * 110, 130, 12, 13, 244, paint, bevel=0.8)
            for z in (6, 253):
                m.box(x, side * 110, z, 17, 17, 14, "DarkSteel", bevel=0.6)
        m.box(250, side * 114.8, 238, 16, 2.5, 8, "DarkSteel", bevel=0.4)  # vents
        m.box(-250, side * 114.8, 238, 16, 2.5, 8, "DarkSteel", bevel=0.4)
    m.corrugated(-290, 0, 130, 214, 232, paint, yaw=180, dent=1.0, seed=7)

    def roof(u, p):
        q = Vector(p)
        if u.z > 0.49:
            q.z += noise.noise(p / 90.0) * 1.6 - abs(u.y) * 1.0
        return q
    m.grid_box(0, 0, 250, 576, 218, 3, paint, cuts=14, warp=roof, smooth=False)
    # Door end: frame, two corrugated leaves, four locking bars with cams and handles, hinges
    m.box(293, 0, 247, 12, 230, 15, paint, bevel=0.8).box(293, 0, 14, 12, 230, 16, paint, bevel=0.8)
    for side in (-1, 1):
        m.corrugated(293, side * 56, 130, 110, 218, paint, pitch=30, depth=2.6, dent=0.6, seed=side + 9)
        for k, z in enumerate((40, 98, 162, 220)):
            m.box(298, side * 111, z, 5, 7, 12, "DarkSteel", bevel=0.4)
    for y in (-86, -28, 28, 86):
        m.cyl(300, y, 130, 1.6, 226, "Steel", seg=10, bevel=0)
        for z in (20, 240):
            m.box(300, y, z, 5, 7, 9, "DarkSteel", bevel=0.5)
        m.box(301.5, y + 7, 112, 3, 16, 3, "DarkSteel", bevel=0.4).box(299, y + 13, 112, 4, 4, 9, "DarkSteel", bevel=0.4)
    m.text(299.6, 0, 247, "LOCU 482913 7", 7.0, "White", depth=0.25)
    return m


def generator():
    """Towable diesel generator on a skid, 330 long, 180 wide, about 250 to the top of the exhaust."""
    m = Model("SM_LO_Generator", tex=2048)
    m.collision = "box"
    for y in (-78, 78):
        m.box(0, y, 8, 334, 14, 16, "DarkSteel", bevel=1)
    for x in (-140, 0, 140):
        m.box(x, 0, 10, 14, 170, 8, "DarkSteel", bevel=0.8)
    m.box(-150, 0, 10, 40, 22, 10, "DarkSteel").torus(-172, 0, 10, 7, 1.6, "DarkSteel", axis="y")  # tow eye

    def housing(u, p):
        q = Vector(p)
        q += Vector((0, 0, 1)) * noise.noise(p / 70.0) * 0.5 if u.z > 0.49 else Vector()
        return q
    m.grid_box(0, 0, 95, 306, 166, 150, "Olive", cuts=10, warp=housing, smooth=False)
    m.box(0, 0, 171, 312, 172, 4, "OliveDark", bevel=1)
    # Louvre banks on both long sides, an access door with handles on +Y
    for side in (-1, 1):
        for i in range(12):
            m.box(-118 + i * 9, side * 84, 100, 6, 3, 80, "OliveDark", pitch=0, roll=side * 25, bevel=0.3)
        m.box(-62, side * 83.6, 100, 116, 1, 90, "Black", bevel=0)
    m.box(60, 84, 95, 120, 1.5, 120, "Olive", bevel=0.5)
    for z in (70, 120):
        m.box(112, 86, z, 3, 3, 12, "Steel", bevel=0.3)
    # Control panel under a hood on +X: gauges, three lamps, breaker
    m.box(154, 40, 120, 3, 70, 50, "Black", bevel=0.4).box(160, 40, 147, 16, 76, 3, "Olive", pitch=12, bevel=0.5)
    for i, y in enumerate((18, 40, 62)):
        m.cyl(156, y, 128, 6, 2, "Steel", axis="x", seg=16, bevel=0.2).cyl(157, y, 128, 5, 1, "Paper", axis="x", seg=16, bevel=0)
        m.cyl(156, y, 108, 1.8, 2, ("LampGreen", "LampAmber", "LampRed")[i], axis="x", seg=10, bevel=0)
    m.box(156, -10, 118, 4, 14, 20, "DarkSteel", bevel=0.5).box(159, -10, 121, 3, 3, 8, "Red", bevel=0.3)
    m.text(155.6, 40, 100, "GEN SET 60 KW", 4.0, "Yellow", depth=0.2)
    # Exhaust stack with a rain flap, fuel filler, lifting eye, cable reel on the end
    m.cyl(-100, 40, 205, 7, 70, "RustSteel", seg=16, bevel=0.3).box(-100, 46, 241, 15, 4, 1, "RustSteel", pitch=0, roll=-30, bevel=0.2)
    m.cyl(-30, -60, 176, 6, 6, "DarkSteel", seg=14, bevel=0.4).cyl(0, 0, 182, 5, 8, "DarkSteel", seg=12, bevel=0.4).torus(0, 0, 192, 6, 1.5, "DarkSteel", axis="x")
    for x in (-156, -170):
        m.cyl(x, 0, 80, 24, 2, "DarkSteel", axis="x", seg=24, bevel=0.3)
    m.cyl(-163, 0, 80, 19, 12, "Black", axis="x", seg=24, bevel=1.0)
    m.box(-80, 84.2, 150, 40, 0.6, 10, "Hazard", bevel=0)
    return m


def pallet():
    """Wooden pallet, 120 by 126, worn boards with gaps, one cracked."""
    m = Model("SM_LO_Pallet")
    rng = random.Random(9)
    for i in range(7):
        y = -54 + i * 18
        m.box(rng.uniform(-1, 1), y, 13.5, 120, 13 - rng.uniform(0, 1.5), 2.4, "Planks", yaw=rng.uniform(-0.6, 0.6), bevel=0.5)
        if i % 2 == 0:
            m.box(0, y, 1.4, 120, 11, 2.4, "Planks", bevel=0.5)
    for x in (-54, 0, 54):
        m.box(x, 0, 7.5, 10, 120, 9, "Planks", bevel=0.8)
        for y in (-54, 0, 54):
            for d in (-3, 3):
                m.cyl(x + d, y, 14.9, 0.5, 0.4, "DarkSteel", seg=6, bevel=0)
    m.box(30, 18, 13.6, 34, 13.2, 2.6, "Planks", yaw=3, roll=4, bevel=0.4)  # a cracked board lifting
    return m


def street_lamp(name, lit):
    """Cobra-head street light: concrete footing, tapered galvanised pole, curved arm reaching +X, head at 112, 472."""
    m = Model(name)
    m.collision = "complex"  # a box round the arm would block the pavement under it
    m.lathe(0, 0, 0, [(22, 0), (22, 14), (18, 17), (10, 18), (10, 17.9)], "RawConcrete", seg=20, smooth=False)
    m.lathe(0, 0, 14, [(11, 0), (11, 4), (8.5, 5), (8, 30), (6.5, 300), (5.2, 445), (4.6, 450), (0.5, 451)], "Wire", seg=20)
    for i in range(4):  # anchor bolts
        a = math.radians(45 + i * 90)
        m.cyl(math.cos(a) * 9.5, math.sin(a) * 9.5, 19.5, 1.0, 4, "RustSteel", seg=6, bevel=0)
    m.box(8.8, 0, 60, 2.5, 10, 24, "DarkSteel", bevel=0.4)  # access hatch
    # Arm: a short bend out of the pole top, then a gentle rise to the head
    pts = [(0, 440), (8, 452), (22, 461), (45, 467), (75, 471), (100, 473)]
    for (ax, az), (bx, bz) in zip(pts, pts[1:]):
        length = math.hypot(bx - ax, bz - az)
        m.cyl((ax + bx) / 2, 0, (az + bz) / 2, 3.0, length + 1.5, "Wire", axis="x", seg=12, bevel=0, pitch=-math.degrees(math.atan2(bz - az, bx - ax)))
    head = "LampAmber" if lit else "Glass"

    def shell(u, p):
        q = Vector(p)
        q.z *= 1 - 0.55 * (2 * u.x) ** 2 if u.z > 0 else 1  # rounded back
        q.y *= 1 - 0.25 * (2 * u.x) ** 4
        return q
    m.grid_box(116, 0, 476, 70, 28, 12, "Steel", cuts=6, warp=shell)
    m.box(118, 0, 469.5, 56, 20, 1.5, head, bevel=0.3)
    m.box(86, 0, 474, 8, 12, 8, "DarkSteel", bevel=0.5)
    if not lit:
        m.box(130, 4, 469, 10, 7, 1.2, "Black", yaw=20, bevel=0)  # a broken corner
    return m


ASSETS = {"SM_LO_KeyBox": key_box, "SM_LO_FuseBox": fuse_box, "SM_LO_Handcuffs": handcuffs,
          "SM_LO_Sandbags": sandbags, "SM_LO_FenceHesco": fence_hesco, "SM_LO_Barrier": barrier, "SM_LO_Barrel": barrel,
          "SM_LO_Crate": crate, "SM_LO_Tires": tires, "SM_LO_Container": container,
          "SM_LO_Generator": generator, "SM_LO_Pallet": pallet,
          "SM_LO_Lamp": lambda: street_lamp("SM_LO_Lamp", True), "SM_LO_LampDead": lambda: street_lamp("SM_LO_LampDead", False)}


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    root = args[0]
    names = args[1:] or list(ASSETS)
    for name in names:
        lo_bl.reset()
        lo_bl.PAINTS.clear()
        ASSETS[name]().save(root)


main()
