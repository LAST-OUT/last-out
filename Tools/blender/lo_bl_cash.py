"""LAST OUT: money and casino chips. Our own note design (green face, border, oval medallion, 100s), not a real bill.

Notes are drawn twice real size so a dropped pile reads from a car. Long side along Y.
  SM_LO_Cash1  up to $1,000      a loose fan of notes with a clip
  SM_LO_Cash2  up to $10,000     one banded brick
  SM_LO_Cash3  up to $20,000     two bricks, the top one turned
  SM_LO_Cash4  $21,000 and up    five bricks: three below, two across
  SM_LO_Chips  casino chip stacks (red, green, blue, black, white), edge spots
Run: blender -b --factory-startup --python Tools/blender/lo_bl_cash.py -- <out folder> [names]
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402

L, W = 31.0, 13.4  # note length (Y) and width (X), cm
EXTRA = {
    "NoteFace": dict(color=(0.16, 0.3, 0.14), rough=0.8, wear=0.0, grime=0.25, bump=0.15),
    "NoteInk": dict(color=(0.03, 0.09, 0.04), rough=0.75, wear=0.0, grime=0.1, bump=0.1),
    "NoteLight": dict(color=(0.45, 0.56, 0.36), rough=0.8, wear=0.0, grime=0.2, bump=0.1),
    "NoteEdge": dict(color=(0.5, 0.56, 0.4), rough=0.9, wear=0.0, grime=0.35, bump=0.5, stripes=((0.22, 0.32, 0.18), 0.18, "z")),
    "Band": dict(color=(0.78, 0.7, 0.45), rough=0.7, wear=0.0, grime=0.3, bump=0.2),
    "BandInk": dict(color=(0.32, 0.24, 0.08), rough=0.7, wear=0.0, grime=0.1),
    "ChipRed": dict(color=(0.62, 0.05, 0.04), rough=0.4, wear=0.05, grime=0.15),
    "ChipGreen": dict(color=(0.1, 0.5, 0.12), rough=0.4, wear=0.05, grime=0.15),
    "ChipBlue": dict(color=(0.05, 0.32, 0.7), rough=0.4, wear=0.05, grime=0.15),
    "ChipBlack": dict(color=(0.03, 0.03, 0.035), rough=0.4, wear=0.05, grime=0.15),
    "ChipWhite": dict(color=(0.82, 0.82, 0.8), rough=0.4, wear=0.05, grime=0.15),
}


def paints():
    p = lo_bl.paints()
    for key, args in EXTRA.items():
        if key not in p:
            p[key] = lo_bl.paint("P_" + key, **args)


def note_face(m, x, y, z, yaw=0.0):
    """The printed top of a note at height z (a thin skin over the stack)."""
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def at(dx, dy):
        return x + dx * c - dy * s, y + dx * s + dy * c

    px, py = at(0, 0)
    m.box(px, py, z + 0.04, W - 0.3, L - 0.3, 0.08, "NoteFace", yaw=yaw, bevel=0.02)
    # Border: four thin dark strips.
    for dx, dy, sx, sy in ((0, L / 2 - 1.2, W - 1.6, 0.35), (0, -L / 2 + 1.2, W - 1.6, 0.35), (W / 2 - 1.0, 0, 0.35, L - 2.0), (-W / 2 + 1.0, 0, 0.35, L - 2.0)):
        qx, qy = at(dx, dy)
        m.box(qx, qy, z + 0.1, sx, sy, 0.05, "NoteInk", yaw=yaw, bevel=0.0)
    # Oval medallion off centre, with a light ring.
    qx, qy = at(0, -3.0)
    m.cyl(qx, qy, z + 0.1, 3.6, 0.06, "NoteLight", seg=28, bevel=0.0)
    m.cyl(qx, qy, z + 0.13, 2.9, 0.06, "NoteInk", seg=28, bevel=0.0)
    m.cyl(qx, qy, z + 0.16, 1.6, 0.05, "NoteFace", seg=20, bevel=0.0)
    # Big 100s in two corners and a small seal.
    for dx, dy in ((W / 2 - 3.4, L / 2 - 4.2), (-W / 2 + 3.4, -L / 2 + 4.6)):
        qx, qy = at(dx, dy)
        m.text(qx, qy, z + 0.1, "100", 2.6, "NoteInk", depth=0.08, facing="z")
    qx, qy = at(-2.8, 6.5)
    m.cyl(qx, qy, z + 0.1, 1.3, 0.06, "NoteInk", seg=18, bevel=0.0)
    qx, qy = at(2.6, 8.0)
    m.box(qx, qy, z + 0.1, 0.6, 7.0, 0.05, "NoteInk", yaw=yaw, bevel=0.0)


def brick(m, x, y, z, yaw=0.0, banded=True, height=4.6):
    """One stack of notes standing on z."""
    m.box(x, y, z + height / 2, W, L, height, "NoteEdge", yaw=yaw, bevel=0.25)
    note_face(m, x, y, z + height, yaw)
    if banded:
        m.box(x, y, z + height / 2, W + 0.25, 7.0, height + 0.25, "Band", yaw=yaw, bevel=0.1)
        m.box(x, y, z + height + 0.14, W - 2.0, 0.5, 0.05, "BandInk", yaw=yaw, bevel=0.0)
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        m.text(x - 2.2 * c, y - 2.2 * s, z + height + 0.14, "$10,000", 1.4, "BandInk", depth=0.06, facing="z")


def cash(level):
    paints()
    m = Model("SM_LO_Cash{}".format(level))
    m.collision = "box"
    if level == 1:
        # A thin stack with a few loose notes fanned on top and a steel clip.
        brick(m, 0, 0, 0, 0, banded=False, height=1.4)
        for i, (dx, dy, yaw) in enumerate(((1.6, 1.2, 14), (-1.2, -0.8, -9), (0.4, 2.6, 31))):
            z = 1.4 + 0.12 * i
            m.box(dx, dy, z + 0.05, W, L, 0.1, "NoteEdge", yaw=yaw, bevel=0.02)
            note_face(m, dx, dy, z + 0.1, yaw)
        m.box(0, -L / 2 + 3, 1.0, W * 0.5, 1.2, 2.6, "Steel", bevel=0.2)
    elif level == 2:
        brick(m, 0, 0, 0, 3)
    elif level == 3:
        brick(m, 0, 0, 0, -4)
        brick(m, 0.8, 1.0, 4.6, 78)
    else:
        for i, (dx, dy, yaw) in enumerate(((-W - 0.4, 0, 2), (0, 0.6, -3), (W + 0.4, -0.4, 5))):
            brick(m, dx, dy, 0, yaw)
        brick(m, -4.5, -1, 4.6, 86)
        brick(m, 6, 3, 4.6, 74)
    return m


def chips():
    """Five stacks of casino chips of different heights, plus two chips lying loose."""
    paints()
    m = Model("SM_LO_Chips")
    m.collision = "box"
    colors = ("ChipRed", "ChipGreen", "ChipBlue", "ChipBlack", "ChipWhite")
    spots = {"ChipRed": "ChipWhite", "ChipGreen": "ChipWhite", "ChipBlue": "ChipWhite", "ChipBlack": "ChipWhite", "ChipWhite": "ChipBlue"}
    r, h = 2.0, 0.42  # chips drawn about half again real size
    stacks = ((0, 0, 12), (4.6, 0.6, 8), (2.2, 4.2, 15), (-4.4, 1.4, 6), (-1.8, -4.4, 10))
    for (sx, sy, count), color in zip(stacks, colors):
        for i in range(count):
            wob = 0.06 * math.sin(i * 1.7 + sx)
            z = i * h + h / 2
            m.cyl(sx + wob, sy - wob, z, r, h * 0.94, color, seg=28, bevel=0.06)
            for k in range(6):
                a = math.radians(k * 60 + i * 11)
                m.box(sx + wob + math.cos(a) * (r - 0.02), sy - wob + math.sin(a) * (r - 0.02), z, 0.12, 0.7, h * 0.96, spots[color],
                      yaw=math.degrees(a), bevel=0.0)
        top = count * h
        m.cyl(sx, sy, top + 0.01, r * 0.62, 0.04, spots[color], seg=24, bevel=0.0)
        m.cyl(sx, sy, top + 0.03, r * 0.5, 0.04, color, seg=24, bevel=0.0)
    for (lx, ly), color in (((7.4, -3.0), "ChipRed"), ((-6.6, -3.6), "ChipBlack")):
        m.cyl(lx, ly, h / 2, r, h * 0.94, color, seg=28, bevel=0.06)
        m.cyl(lx, ly, h + 0.01, r * 0.62, 0.04, spots[color], seg=24, bevel=0.0)
    return m


def loot_bag():
    """The dropped raid bag: a stuffed black duffel, 66 long (X), 38 wide, 32 tall, pivot at its middle (like the
    old one). Two carry straps, a zip along the top with notes poking out, end panels and a side pocket."""
    paints()
    lo_bl.PAINTS.setdefault("Nylon", lo_bl.paint("P_Nylon", color=(0.03, 0.032, 0.035), rough=0.75, wear=0.0, grime=0.35, bump=0.35, weave=160.0))
    lo_bl.PAINTS.setdefault("Webbing", lo_bl.paint("P_Webbing", color=(0.32, 0.05, 0.03), rough=0.8, wear=0.0, grime=0.3, bump=0.4, weave=90.0))
    m = Model("SM_LO_LootBag")
    m.collision = "box"
    m.bag(0, 0, -18, 64, 36, 30, "Nylon", yaw=90, seed=3)
    for x in (-31.5, 31.5):
        m.cyl(x, 0, -2.5, 13.5, 2.0, "Nylon", axis="x", seg=28, bevel=0.8)
        m.torus(x + (1.2 if x > 0 else -1.2), 0, -2.5, 11.5, 0.5, "Webbing", axis="x")
    # Zip along the top with a pull, notes sticking out of the gap.
    m.box(0, 0, 12.4, 50, 1.4, 0.8, "DarkSteel", bevel=0.2)
    m.box(14, 1.6, 12.6, 3.0, 1.2, 0.6, "Steel", bevel=0.2)
    for i, (x, yaw) in enumerate(((-12, 8), (-6, -14), (4, 20))):
        m.box(x, 0, 14.0 + i * 0.1, W * 0.75, 2.2, 4.2, "NoteFace", yaw=90 + yaw, roll=12 - i * 9, bevel=0.05)
    # Straps: webbing bands round the bag and two handles meeting over the top.
    for x in (-13, 13):
        # Band down each side and over the top, then a handle loop rising from the two side seams.
        m.torus(x, 0, -3, 16.2, 0.6, "Webbing", axis="x")
        m.torus(x, 0, 12, 10, 0.7, "Webbing", axis="x")
        m.cyl(x, 0, 22, 1.5, 7, "Rubber", axis="y", seg=14, bevel=0.3)
    # Side pocket.
    m.box(0, 17.6, -5, 26, 2.4, 14, "Nylon", bevel=1.0)
    m.box(0, 18.9, 1.0, 22, 0.4, 0.6, "DarkSteel", bevel=0.05)
    return m


ASSETS = {"SM_LO_Cash{}".format(i): (lambda i=i: cash(i)) for i in (1, 2, 3, 4)}
ASSETS["SM_LO_LootBag"] = loot_bag
ASSETS["SM_LO_Chips"] = chips


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    root = args[0]
    names = args[1:] or list(ASSETS)
    for name in names:
        lo_bl.reset()
        lo_bl.PAINTS.clear()
        ASSETS[name]().save(root)


main()
