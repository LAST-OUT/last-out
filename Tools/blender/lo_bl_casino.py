"""LAST OUT: Black Perch casino tables, remodelled after the owner's reference pictures. Same size and frame as the
old generated ones so the placed tables keep working: centred, floor at z=-40, felt at about z=31, players on +X,
the house on -X.

  SM_LO_RouletteTable   120 deep (X) x 280 wide (Y): wheel well at -Y, number layout, black padded rail, float
  SM_LO_RouletteWheel   the spinning part (the game turns it): black rim, numbered ring, red/black pockets, cone
  SM_LO_BlackjackTable  110 deep (X) x 210 wide (Y): D-shaped felt, black arm rest, seven boxes, rack, shoe
Run: blender -b --factory-startup --python Tools/blender/lo_bl_casino.py -- <out folder> [names]
"""
import math
import os
import sys

import bmesh

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402

EXTRA = {
    "Cabinet": dict(color=(0.07, 0.028, 0.014), rough=0.3, wear=0.06, bare=(0.2, 0.09, 0.04), grime=0.2, grain=26.0),
    "Felt": dict(color=(0.005, 0.11, 0.07), rough=0.95, wear=0.0, grime=0.12, bump=0.25, weave=200.0),
    "FeltLine": dict(color=(0.85, 0.85, 0.8), rough=0.9, wear=0.0, grime=0.1),
    "Rail": dict(color=(0.022, 0.022, 0.025), rough=0.42, wear=0.05, grime=0.15, bump=0.35),
    "RimBlack": dict(color=(0.03, 0.03, 0.034), rough=0.22, wear=0.03, grime=0.08),
    "CellRed": dict(color=(0.55, 0.03, 0.03), rough=0.6, wear=0.0, grime=0.1),
    "CellBlack": dict(color=(0.015, 0.015, 0.017), rough=0.6, wear=0.0, grime=0.08),
    "CellGreen": dict(color=(0.02, 0.4, 0.1), rough=0.6, wear=0.0, grime=0.08),
    "WheelRed": dict(color=(0.22, 0.02, 0.02), rough=0.3, wear=0.0, grime=0.08),
    "Ivory": dict(color=(0.86, 0.85, 0.8), rough=0.35, wear=0.0, grime=0.05),
    "CardBack": dict(color=(0.5, 0.04, 0.05), rough=0.5, wear=0.0, grime=0.05),
    "Pocket": dict(color=(0.015, 0.015, 0.017), rough=0.6, wear=0.0, grime=0.05),
    "ChipRed": dict(color=(0.62, 0.05, 0.04), rough=0.4, wear=0.05, grime=0.1),
    "ChipGreen": dict(color=(0.06, 0.42, 0.14), rough=0.4, wear=0.05, grime=0.1),
    "ChipBlue": dict(color=(0.05, 0.3, 0.65), rough=0.4, wear=0.05, grime=0.1),
    "ChipBlack": dict(color=(0.03, 0.03, 0.035), rough=0.4, wear=0.05, grime=0.1),
    "ChipWhite": dict(color=(0.84, 0.84, 0.82), rough=0.4, wear=0.05, grime=0.1),
}
CHIPS = ("ChipRed", "ChipGreen", "ChipBlue", "ChipBlack", "ChipWhite")
REDS = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36}
WHEEL = [0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26]
# Where the wheel sits on the roulette table (table frame, cm). The game puts SM_LO_RouletteWheel here and spins it.
WHEEL_AT = (-4.0, -88.0, 31.0)


def paints():
    p = lo_bl.paints()
    for key, args in EXTRA.items():
        if key not in p:
            p[key] = lo_bl.paint("P_" + key, **args)


def prism(m, pts, z0, z1, mat, smooth=False):
    """A flat-topped slab: the outline pts [(x, y)] in cm, from z0 to z1."""
    bm = bmesh.new()
    lo = [bm.verts.new((x / 100.0, -y / 100.0, z0 / 100.0)) for x, y in pts]
    hi = [bm.verts.new((x / 100.0, -y / 100.0, z1 / 100.0)) for x, y in pts]
    n = len(pts)
    bm.faces.new(list(reversed(lo)))
    bm.faces.new(hi)
    for i in range(n):
        bm.faces.new((lo[i], lo[(i + 1) % n], hi[(i + 1) % n], hi[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    return m._add(bm, mat, (0, 0, 0), 0, 0, 0, smooth)


def band(m, outer, inner, z0, z1, mat):
    """A slab between two open outlines of the same point count (a rail round an edge)."""
    bm = bmesh.new()
    rings = []
    for pts, z in ((outer, z0), (outer, z1), (inner, z1), (inner, z0)):
        rings.append([bm.verts.new((x / 100.0, -y / 100.0, z / 100.0)) for x, y in pts])
    n = len(outer)
    for a, b in zip(rings, rings[1:] + rings[:1]):
        for i in range(n - 1):
            bm.faces.new((a[i], a[i + 1], b[i + 1], b[i]))
    for i in (0, n - 1):  # close both ends
        bm.faces.new([r[i] for r in rings])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    return m._add(bm, mat, (0, 0, 0), 0, 0, 0, True)


def turn_last(m, yaw):
    """Turns the last part (text) about its own centre by a game yaw."""
    m.parts[-1].rotation_euler[2] += -math.radians(yaw)


def chip_stack(m, x, y, z, count, color, r=2.0):
    h = 0.42 * count
    edge = "ChipWhite" if color != "ChipWhite" else "ChipBlue"
    m.cyl(x, y, z + h / 2, r, h, color, seg=24, bevel=0.08)
    for i in range(1, count, 2):  # light edge bands so the stack reads as chips
        m.cyl(x, y, z + i * 0.42, r + 0.04, 0.12, edge, seg=24, bevel=0.0)
    m.cyl(x, y, z + h + 0.02, r * 0.6, 0.04, edge, seg=20, bevel=0.0)


def chip_rack(m, x, y, z, slots, depth=14.0):
    """The house rack: a black tray with chip rolls lying in it, pattern as on a real float."""
    pattern = ("ChipRed", "ChipRed", "ChipWhite", "ChipWhite", "ChipGreen", "ChipGreen", "ChipBlack", "ChipBlack", "ChipGreen", "ChipBlack",
               "ChipRed", "ChipBlue")
    width = slots * 4.8 + 2
    m.box(x, y, z + 0.6, depth + 3, width + 2, 3.2, "RimBlack", bevel=0.5)
    m.box(x, y, z + 1.2, depth, width - 1, 2.4, "Pocket", bevel=0.2)
    for i in range(slots):
        sy = y - width / 2 + 3.4 + i * 4.8
        color = pattern[i % len(pattern)]
        m.cyl(x, sy, z + 3.0, 2.2, depth - 1.0, color, axis="x", seg=20, bevel=0.1)
        for k in range(6):
            m.cyl(x - depth / 2 + 1.6 + k * (depth - 3.2) / 5, sy, z + 3.0, 2.24, 0.12, "ChipWhite" if color != "ChipWhite" else "ChipBlue", axis="x", seg=20, bevel=0.0)


def card(m, x, y, z, yaw, face=True):
    m.box(x, y, z, 8.8, 6.2, 0.25, "Ivory" if face else "CardBack", yaw=yaw, bevel=0.05)
    if face:
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        pip = "CellRed" if int(abs(x * 7 + y * 3)) % 2 else "CellBlack"
        for dx, dy in ((2.6, 1.6), (-2.6, -1.6), (2.6, -1.6), (-2.6, 1.6), (0, 0)):
            m.box(x + dx * c - dy * s, y + dx * s + dy * c, z + 0.15, 0.9, 0.9, 0.06, pip, yaw=yaw + 45, bevel=0.0)


# ---------------------------------------------------------------- roulette

def roulette():
    paints()
    m = Model("SM_LO_RouletteTable", tex=2048)
    m.collision = "box"
    m.box(0, 0, -37, 100, 260, 6, "Black", bevel=0.5)
    m.box(0, 0, -6, 106, 266, 56, "Cabinet", bevel=1.0)
    for y in (-96, -32, 32, 96):  # raised panels on the players' face
        m.box(53.5, y, -6, 1.2, 54, 40, "Cabinet", bevel=0.6)
    m.box(0, 0, 25, 120, 280, 8, "Cabinet", bevel=1.5)
    m.box(1, 6, 29.6, 104, 258, 1.4, "Felt", bevel=0.2)
    # Black padded rail round the players' side and both ends, brass trim on the house side.
    m.box(55, 0, 31.5, 12, 282, 7, "Rail", bevel=3.0)
    for y in (-135, 135):
        m.box(0, y, 31.0, 118, 12, 6, "Rail", bevel=2.8)
    m.box(-58, 0, 30.5, 3, 268, 3, "Brass", bevel=0.5)
    # The wheel well (the wheel itself is SM_LO_RouletteWheel, spun by the game).
    wx, wy, wz = WHEEL_AT
    m.lathe(wx, wy, wz - 1, [(41, 0), (46, 0), (46, 8), (44.5, 9.5), (41, 9.5)], "RimBlack", seg=64, caps=False)
    m.cyl(wx, wy, wz - 0.5, 41, 1.0, "Pocket", seg=48, bevel=0.0)

    # Betting layout, as on the reference: zero on top, 3 x 12 numbers, column bets, dozens and outside bets.
    z = 30.4
    for c in range(12):
        for r in range(3):
            n = c * 3 + (3 - r)
            x, y = -24 + r * 16, -21.25 + c * 11.5
            m.box(x, y, z, 16, 11.5, 0.5, "FeltLine", bevel=0.0)
            m.box(x, y, z + 0.2, 14.8, 10.3, 0.5, "CellRed" if n in REDS else "CellBlack", bevel=0.0)
            m.text(x, y, z + 0.5, str(n), 5.4, "Ivory", depth=0.2, facing="z")
    m.box(-8, -33, z, 48, 12, 0.5, "FeltLine", bevel=0.0).box(-8, -33, z + 0.2, 46.8, 10.8, 0.5, "CellGreen", bevel=0.0)
    m.text(-8, -33, z + 0.5, "0", 6.5, "Ivory", depth=0.2, facing="z")
    for r in range(3):
        m.box(-24 + r * 16, 117, z, 16, 11.5, 0.5, "FeltLine", bevel=0.0).box(-24 + r * 16, 117, z + 0.2, 14.8, 10.3, 0.5, "Felt", bevel=0.0)
        m.text(-24 + r * 16, 117, z + 0.5, "2to1", 3.4, "Ivory", depth=0.2, facing="z")
    for c, words in enumerate(("1st 12", "2nd 12", "3rd 12")):
        y = -27 + 23 + c * 46
        m.box(22, y, z, 12, 46, 0.5, "FeltLine", bevel=0.0).box(22, y, z + 0.2, 10.8, 44.8, 0.5, "Felt", bevel=0.0)
        m.text(22, y, z + 0.5, words, 4.6, "Ivory", depth=0.2, facing="z")
    outside = (("1to18", "Felt"), ("EVEN", "Felt"), ("", "CellRed"), ("", "CellBlack"), ("ODD", "Felt"), ("19to36", "Felt"))
    for i, (words, mat) in enumerate(outside):
        y = -27 + 11.5 + i * 23
        m.box(34, y, z, 12, 23, 0.5, "FeltLine", bevel=0.0).box(34, y, z + 0.2, 10.8, 21.8, 0.5, "Felt", bevel=0.0)
        if words:
            m.text(34, y, z + 0.5, words, 4.2, "Ivory", depth=0.2, facing="z")
        else:
            m.box(34, y, z + 0.6, 7, 7, 0.2, mat, yaw=45, bevel=0.0)
    m.cyl(-8, 24, z + 1.4, 2.0, 2.4, "Brass", seg=20, bevel=0.3)  # the dolly on the last number
    m.cyl(-8, 24, z + 3.0, 1.0, 1.2, "Ivory", seg=16, bevel=0.2)

    # The croupier's rack, and a few bets on the layout.
    chip_rack(m, -44, 70, 30.2, 10)
    for x, y, count, col in ((-24, 10, 4, 0), (-8, 52, 6, 2), (8, 94, 3, 1), (22, 40, 5, 3), (34, 95, 4, 4), (-24, 122, 2, 0)):
        chip_stack(m, x, y, z + 0.7, count, CHIPS[col])
    return m


def wheel():
    """Origin at the wheel's centre, bottom at z=0. Black bowl, ball track, numbered ring, pockets, cone and turret."""
    paints()
    m = Model("SM_LO_RouletteWheel", tex=2048)
    m.lathe(0, 0, 0, [(0, 0), (40, 0), (40, 7.5), (38.5, 9), (36, 8.6), (33, 6.6), (31.5, 6.2), (0, 6.2)], "RimBlack", seg=72)
    m.lathe(0, 0, 0, [(31.5, 6.2), (24, 6.2), (24, 6.6), (31.5, 6.6)], "WheelRed", seg=72, caps=False)
    n = len(WHEEL)
    step = 360.0 / n
    for i, num in enumerate(WHEEL):
        a = math.radians(i * step)
        color = "CellGreen" if num == 0 else "CellRed" if num in REDS else "CellBlack"
        # Number ring segment and its number, then the pocket below it.
        m.box(math.cos(a) * 27.6, math.sin(a) * 27.6, 6.8, 6.2, 4.4, 0.5, color, yaw=math.degrees(a), bevel=0.0)
        m.text(math.cos(a) * 27.8, math.sin(a) * 27.8, 7.1, str(num), 2.3, "Ivory", depth=0.12, facing="z")
        turn_last(m, math.degrees(a) - 90)
        m.box(math.cos(a) * 20.5, math.sin(a) * 20.5, 5.6, 6.2, 3.3, 0.6, color, yaw=math.degrees(a), bevel=0.0)
        fa = math.radians((i + 0.5) * step)
        m.box(math.cos(fa) * 20.6, math.sin(fa) * 20.6, 6.4, 7.0, 0.35, 1.4, "Brass", yaw=math.degrees(fa), bevel=0.0)
        m.box(math.cos(fa) * 27.6, math.sin(fa) * 27.6, 7.0, 6.4, 0.25, 0.3, "Brass", yaw=math.degrees(fa), bevel=0.0)
    m.lathe(0, 0, 4.8, [(0, 0), (24.2, 0), (24.2, 0.8), (0, 0.8)], "Pocket", seg=64)
    # Dark centre cone with a brass turret, as on the reference.
    m.lathe(0, 0, 5.4, [(0, 0), (17, 0), (16, 1.4), (12, 3.6), (6, 5.4), (3, 6.4), (0, 6.6)], "RimBlack", seg=48)
    m.lathe(0, 0, 11.8, [(0, 0), (2.6, 0), (1.3, 1.6), (1.1, 5), (1.8, 5.8), (0, 6.6)], "Brass", seg=20)
    for k in range(4):
        a = k * math.pi / 2
        m.cyl(math.cos(a) * 3.4, math.sin(a) * 3.4, 16.4, 0.4, 6.4, "Brass", axis="x", yaw=math.degrees(a), seg=8, bevel=0.0)
        m.ball(math.cos(a) * 6.6, math.sin(a) * 6.6, 16.4, 0.85, "Brass")
    m.ball(math.cos(math.radians(3 * step)) * 20.5, math.sin(math.radians(3 * step)) * 20.5, 6.8, 0.95, "Ivory")
    return m


# ---------------------------------------------------------------- blackjack

def d_outline(ax, ay, cx=-50.0, steps=48):
    """The blackjack D: straight dealer edge at cx, half ellipse towards +X."""
    pts = [(cx, -ay)]
    for i in range(steps + 1):
        t = -math.pi / 2 + math.pi * i / steps
        pts.append((cx + ax * math.cos(t), ay * math.sin(t)))
    pts.append((cx, ay))
    return pts


def arc(ax, ay, cx=-50.0, steps=48, t0=-90.0, t1=90.0):
    return [(cx + ax * math.cos(math.radians(t0 + (t1 - t0) * i / steps)), ay * math.sin(math.radians(t0 + (t1 - t0) * i / steps))) for i in range(steps + 1)]


def blackjack():
    paints()
    m = Model("SM_LO_BlackjackTable", tex=2048)
    m.collision = "box"
    prism(m, d_outline(80, 80, -44), -40, -34, "Black")
    prism(m, d_outline(86, 86, -46), -34, 18, "Cabinet")
    prism(m, d_outline(100, 100, -52), 18, 23, "Cabinet")
    prism(m, d_outline(105, 105, -55), 23, 28.6, "Rail")
    prism(m, d_outline(94, 95, -54), 28.6, 30.0, "Felt")
    m.box(-54.5, 0, 29.8, 2, 208, 2.4, "Rail", bevel=0.4)
    # Black padded arm rest round the curve, with a rounded crown.
    band(m, arc(105, 105, -55), arc(92, 92, -55), 28.6, 34.5, "Rail")
    band(m, arc(103, 103, -55), arc(94, 94, -55), 34.5, 36.4, "Rail")

    z = 30.0
    # Felt print: the white arc, the house rules, seven betting boxes.
    band(m, arc(58, 62, -50, 40, -68, 68), arc(56.8, 60.8, -50, 40, -68, 68), z, z + 0.4, "FeltLine")
    m.text(-16, 0, z + 0.3, "BLACKJACK PAYS 3 TO 2", 4.6, "FeltLine", depth=0.15, facing="z")
    m.text(-4, 0, z + 0.3, "INSURANCE PAYS 2 TO 1", 3.2, "FeltLine", depth=0.15, facing="z")
    for i, t in enumerate((-72, -48, -24, 0, 24, 48, 72)):
        a = math.radians(t)
        x, y = -50 + 78 * math.cos(a) * 1.02, 82 * math.sin(a)
        m.torus(x, y, z + 0.2, 7.6, 0.3, "FeltLine")
        chip_stack(m, x - 1.8 * math.sin(a), y + 2.4, z + 0.2, 4 + i % 4, CHIPS[i % 5])
        chip_stack(m, x + 1.8, y - 2.4, z + 0.2, 3 + (i * 2) % 5, CHIPS[(i + 2) % 5])
        cx, cy = -50 + 62 * math.cos(a), 66 * math.sin(a)
        if i % 3 != 2:
            card(m, cx, cy, z + 0.2, t + 10, True)
            card(m, cx - 1.4, cy + 2.2, z + 0.45, t - 4, True)
    # Dealer: hand, rack, shoe and discard holder.
    card(m, -32, -4, z + 0.2, 4, True)
    card(m, -32, 5, z + 0.2, -3, False)
    chip_rack(m, -44, 0, 29.6, 12)
    m.box(-40, 76, z + 5, 16, 12, 10, "Black", bevel=1.0)
    m.box(-36, 76, z + 9.6, 10, 10, 2, "Black", pitch=-18, bevel=0.6)
    m.box(-31.5, 76, z + 3, 1.0, 9, 6, "CardBack", bevel=0.1)
    m.box(-44, 76, z + 10.6, 7, 8.4, 1.0, "CardBack", bevel=0.1)
    m.box(-42, -78, z + 4, 12, 10, 8, "Glass", bevel=0.6)
    m.box(-42, -78, z + 3, 9.4, 6.6, 5, "Ivory", bevel=0.1)
    m.box(-50, -40, z + 0.3, 8, 4, 0.6, "Steel", bevel=0.2)  # drop slot plate
    return m


ASSETS = {"SM_LO_RouletteTable": roulette, "SM_LO_RouletteWheel": wheel, "SM_LO_BlackjackTable": blackjack}


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    root = args[0]
    names = args[1:] or list(ASSETS)
    for name in names:
        lo_bl.reset()
        lo_bl.PAINTS.clear()
        ASSETS[name]().save(root)


main()
