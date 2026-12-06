"""LAST OUT: walk-in buildings for the Raven's Gate islands (Tools/lo_islands.py places them).

Each building is one mesh with real door and window holes, floors, two-lane stairs up every storey and a stair
hut on the roof. Front on +X, pivot on the ground in the middle. The first slot is the outside wall, so a placed
copy can be repainted. Collision is the exact shape, so people walk in and up the stairs.
Built by build_art.py (models()).
"""
import math

from lo_model import Model, wanted

FH = 360        # storey height
T = 24          # wall thickness
FLOOR = 10      # ground floor top
LANE = 120      # stair lane width
RUN = 540       # stair length (18 steps of 30)

# name: (depth on X, width on Y, floors, outside wall, kind)
BUILDINGS = {
    "SM_LO_IsleOffice3": (1800, 1800, 3, "CleanWhite", "office"),
    "SM_LO_IsleOffice5": (1800, 1800, 5, "CleanWhite", "office"),
    "SM_LO_IsleFlat2": (1000, 1400, 2, "Plaster", "flat"),
    "SM_LO_IsleFlat3": (1000, 1400, 3, "Plaster", "flat"),
    "SM_LO_IsleFlat4": (1000, 1400, 4, "Plaster", "flat"),
    "SM_LO_IsleRuin3": (1000, 1400, 3, "Ruin", "ruin"),
    "SM_LO_IsleRuin4": (1000, 1400, 4, "Ruin", "ruin"),
    "SM_LO_IsleHouse2": (900, 1100, 2, "Plaster", "flat"),
    "SM_LO_IsleShackA": (600, 700, 1, "Plaster", "shack"),
    "SM_LO_IsleShackB": (700, 900, 1, "Brick", "shack"),
    "SM_LO_IsleShed": (400, 500, 1, "Siding", "shed"),
    "SM_LO_IsleBarracks": (1100, 3400, 1, "Green", "barracks"),
    "SM_LO_IsleWarehouse": (3600, 5200, 1, "Siding", "warehouse"),
}


def size(name):
    w, d = BUILDINGS[name][:2]
    return w, d


def top_of(name):
    w, d, floors, wall, kind = BUILDINGS[name]
    return {"shed": 280, "shack": 300, "warehouse": 820, "barracks": 340}.get(kind, FLOOR + floors * FH)


def lanes(w, d):
    """Stair lane centres on X and the run from ya to yb on Y."""
    a = -w / 2 + T + LANE / 2 + 10
    ya = -d / 2 + T + 200
    return a, a + LANE, ya, ya + RUN


def floor_z(f):
    return FLOOR + f * FH


def loot_spot(name, f):
    """Where a loot spot stands on floor f: (x, y, yaw), facing into the room, clear of the stairs and the door."""
    w, d = size(name)
    return (w / 2 - T - 260, d / 2 - T - 70, -90)


def door_spot(name):
    w, d = size(name)
    kind = BUILDINGS[name][4]
    y = d * 0.25 if kind in ("office", "flat", "ruin") else 0.0
    return (w / 2 - T / 2, y, 0.0)


# ---------------------------------------------------------------- mesh helpers

def box(m, x0, x1, y0, y1, z0, z1, mat):
    if x1 - x0 > 0.5 and y1 - y0 > 0.5 and z1 - z0 > 0.5:
        m.box((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, x1 - x0, y1 - y0, z1 - z0, mat, bevel=0)


def piece(m, axis, c, p0, p1, q0, q1, mat, t=T):
    if axis == "x":
        box(m, p0, p1, c - t / 2, c + t / 2, q0, q1, mat)
    else:
        box(m, c - t / 2, c + t / 2, p0, p1, q0, q1, mat)


def wall(m, axis, c, a0, a1, z0, z1, mat, holes=(), t=T):
    """Wall along axis at c. holes: (h0, h1, hz0, hz1, kind), kind None (open), 'glass' or 'door'."""
    holes = [(max(a0, h[0]), min(a1, h[1]), h[2], h[3], h[4]) for h in holes if min(a1, h[1]) > max(a0, h[0])]
    cuts = sorted(set([a0, a1] + [v for h in holes for v in (h[0], h[1])]))
    for p0, p1 in zip(cuts, cuts[1:]):
        if p1 - p0 < 0.5:
            continue
        mid = (p0 + p1) / 2
        z = z0
        for hz0, hz1 in sorted((h[2], h[3]) for h in holes if h[0] <= mid <= h[1]):
            piece(m, axis, c, p0, p1, z, hz0, mat, t)
            z = max(z, hz1)
        piece(m, axis, c, p0, p1, z, z1, mat, t)
    for h0, h1, hz0, hz1, kind in holes:
        if kind == "glass":
            piece(m, axis, c, h0, h1, hz0, hz1, "Glass", 3)
            piece(m, axis, c, h0, h1, hz0 - 5, hz0, "Char", t + 8)
        elif kind == "door":
            for p in (h0, h1 - 6):
                piece(m, axis, c, p, p + 6, hz0, hz1, "Char", t + 6)
            piece(m, axis, c, h0, h1, hz1 - 6, hz1, "Char", t + 6)


def lamp(m, x, y, ceiling, size=130):
    """A warm light panel under a ceiling: Lumen lights the room from it."""
    box(m, x - size / 2, x + size / 2, y - size / 2, y + size / 2, ceiling - 6, ceiling, "GlowWarm")


def slab(m, z, x0, x1, y0, y1, hole=None, mat="Concrete", th=24):
    parts = [(x0, x1, y0, y1)]
    if hole:
        hx0, hx1, hy0, hy1 = hole
        parts = [(x0, x1, y0, hy0), (x0, x1, hy1, y1), (x0, hx0, hy0, hy1), (hx1, x1, hy0, hy1)]
    for a0, a1, b0, b1 in parts:
        box(m, a0, a1, b0, b1, z - th, z, mat)


def stairs(m, x, start, sgn, z, mat="Concrete", n=18, rise=None, tread=30.0, width=LANE - 10, axis="y"):
    """Steps up from z, starting at start and going sgn along axis (y by default), centred on x."""
    rise = FH / n if rise is None else rise
    for k in range(n):
        a = start + sgn * (tread * k + tread / 2)
        top = z + rise * (k + 1)
        if axis == "y":
            box(m, x - width / 2, x + width / 2, a - tread / 2 - 0.5, a + tread / 2 + 0.5, top - rise - 2, top, mat)
        else:
            box(m, a - tread / 2 - 0.5, a + tread / 2 + 0.5, x - width / 2, x + width / 2, top - rise - 2, top, mat)


def windows(a0, a1, z, every, width, sill, height, skip=()):
    out = []
    n = max(1, int((a1 - a0) // every))
    step = (a1 - a0) / n
    for i in range(n):
        c = a0 + step * (i + 0.5)
        if any(s0 - width / 2 - 30 < c < s1 + width / 2 + 30 for s0, s1 in skip):
            continue
        out.append((c - width / 2, c + width / 2, z + sill, z + sill + height, "glass"))
    return out


# ---------------------------------------------------------------- buildings

def storeyed(name):
    w, d, floors, wall_mat, kind = BUILDINGS[name]
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    top = floor_z(floors)
    office, ruin = kind == "office", kind == "ruin"
    win = (360, 220, 60, 230) if office else (300, 120, 90, 140)  # every, width, sill, height
    la, lb, ya, yb = lanes(w, d)
    door_y = door_spot(name)[1]
    # Outside walls with windows on every floor, the front door on the ground floor
    holes = {"front": [(door_y - 65, door_y + 65, FLOOR, FLOOR + 230, "door")], "back": [], "left": [], "right": []}
    for f in range(floors):
        z = floor_z(f)
        holes["front"] += windows(y0 + T, y1 - T, z, win[0], win[1], win[2], win[3], skip=[(door_y, door_y)] if f == 0 else ())
        holes["back"] += windows(y0 + T, y1 - T, z, win[0], win[1], win[2], win[3], skip=[(ya - 60, yb + 60)])
        holes["left"] += windows(x0 + T, x1 - T, z, win[0], win[1], win[2], win[3], skip=[(la - 70, lb + 70)])
        holes["right"] += windows(x0 + T, x1 - T, z, win[0], win[1], win[2], win[3])
    if ruin:  # shell holes blown through the walls
        holes["right"] = [h for h in holes["right"] if h[2] < floor_z(1)] + [(x0 + w * 0.25, x0 + w * 0.7, floor_z(1) + 40, top + 90, None)]
        holes["front"] = [h for h in holes["front"] if not (h[0] > 0 and h[2] > floor_z(floors - 1))] + [(y1 - d * 0.35, y1 - T, floor_z(floors - 1) + 60, top + 90, None)]
    parapet = top + 90
    wall(m, "y", x1 - T / 2, y0, y1, -20, parapet, wall_mat, holes["front"])
    box(m, x0 - 6, x1 + 6, y0 - 6, y1 + 6, -20, FLOOR, "Concrete")  # plinth
    wall(m, "y", x0 + T / 2, y0, y1, -20, parapet, wall_mat, holes["back"])
    wall(m, "x", y0 + T / 2, x0 + T, x1 - T, -20, parapet, wall_mat, holes["left"])
    wall(m, "x", y1 - T / 2, x0 + T, x1 - T, -20, parapet, wall_mat, holes["right"])
    # Floors and stairs: even storeys climb lane A towards +Y, odd ones lane B back towards -Y
    ix0, ix1, iy0, iy1 = x0 + T, x1 - T, y0 + T, y1 - T
    for f in range(floors):
        z = floor_z(f)
        lane, start, sgn = (la, ya, 1) if f % 2 == 0 else (lb, yb, -1)
        roof_flight = f == floors - 1
        if not (ruin and roof_flight):
            stairs(m, lane, start, sgn, z)
        hole = (lane - LANE / 2, lane + LANE / 2, ya, yb)
        upper = floor_z(f + 1)
        if not (ruin and roof_flight):
            for ly in ((-d * 0.25, d * 0.25) if office or d > 1300 else (0,)):
                lamp(m, x1 - w * 0.35, ly, upper - 24)
        if roof_flight:
            if ruin:
                # The roof half fell in: only the back half is left
                slab(m, upper, ix0, 0, iy0, iy1, None, "Concrete")
            else:
                slab(m, upper, ix0, ix1, iy0, iy1, hole, "Concrete")
        else:
            slab(m, upper, ix0, ix1, iy0, iy1, hole, "FloorBoards" if not office else "Concrete")
    if ruin:
        for k in range(3):
            box(m, x1 - 420 + k * 90, x1 - 280 + k * 60, y1 - 520 + k * 40, y1 - 300 - k * 30, FLOOR, FLOOR + 120 - k * 30, "Ruin")
    else:
        # Stair hut on the roof; its door is beside the top of the last flight
        lane = la if (floors - 1) % 2 == 0 else lb
        hx0, hx1 = x0 + T, lb + LANE / 2 + T
        if lane == la:
            hy0, hy1 = ya - 40, yb + 220
            door_side = [(yb + 40, yb + 180, top, top + 220, None)]
        else:
            hy0, hy1 = y0, yb + 40
            door_side = [(y0 + T + 20, ya - 20, top, top + 220, None)]
        wall(m, "y", hx1 - T / 2, hy0, hy1, top, top + 260, wall_mat, door_side)
        wall(m, "y", hx0 + T / 2, hy0, hy1, top, top + 260, wall_mat)
        if hy0 > y0:
            wall(m, "x", hy0 + T / 2, hx0 + T, hx1 - T, top, top + 260, wall_mat)
        wall(m, "x", hy1 - T / 2, hx0 + T, hx1 - T, top, top + 260, wall_mat)
        box(m, hx0 - 10, hx1 + 10, hy0 - 10, hy1 + 10, top + 260, top + 280, "Roof")
    # Roof edge cap and a plant box
    box(m, x0 - 10, x1 + 10, y0 - 10, y0 + T, parapet, parapet + 10, "Concrete")
    box(m, x0 - 10, x1 + 10, y1 - T, y1 + 10, parapet, parapet + 10, "Concrete")
    if not ruin:
        box(m, x1 - 420, x1 - 200, -120, 120, top, top + 110, "Steel")
    return m


def shack(name):
    w, d, floors, wall_mat, kind = BUILDINGS[name]
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    h = top_of(name)
    door = [(-60, 60, FLOOR, FLOOR + 215, "door")]
    side = windows(x0 + T, x1 - T, FLOOR, 400, 100, 100, 100)
    wall(m, "y", x1 - T / 2, y0, y1, -20, h, wall_mat, door)
    box(m, x0 - 4, x1 + 4, y0 - 4, y1 + 4, -20, FLOOR, "Concrete")
    wall(m, "y", x0 + T / 2, y0, y1, -20, h, wall_mat, windows(y0 + T, y1 - T, FLOOR, 500, 110, 100, 100) if kind == "shack" else ())
    wall(m, "x", y0 + T / 2, x0 + T, x1 - T, -20, h, wall_mat, side if kind == "shack" else ())
    wall(m, "x", y1 - T / 2, x0 + T, x1 - T, -20, h, wall_mat, side if kind == "shack" else ())
    lamp(m, 0, 0, h, 90)
    # Tin roof, a little lower at the back
    slope = math.degrees(math.atan2(40, w))
    m.box(0, 0, h + 26, w + 80, d + 70, 8, "Roof", pitch=slope, bevel=0)
    for y in (y0 + T, 0, y1 - T):
        box(m, x0 + T, x1 - T, y - 6, y + 6, h - 6, h + 10, "Wood")
    return m


def hall(name):
    """Barracks and warehouse: one tall room."""
    w, d, floors, wall_mat, kind = BUILDINGS[name]
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    h = top_of(name)
    if kind == "warehouse":
        front = [(-300, 300, FLOOR, FLOOR + 520, None), (y1 - 500, y1 - 380, FLOOR, FLOOR + 220, "door")]
        front += windows(y0 + T, y1 - T, FLOOR + 560, 600, 300, 0, 120, skip=[(-300, 300)])
        sides = windows(x0 + T, x1 - T, FLOOR + 560, 600, 300, 0, 120)
        back = windows(y0 + T, y1 - T, FLOOR + 560, 600, 300, 0, 120)
    else:
        front = [(-65, 65, FLOOR, FLOOR + 220, "door")] + windows(y0 + T, y1 - T, FLOOR, 340, 120, 90, 120, skip=[(0, 0)])
        back = windows(y0 + T, y1 - T, FLOOR, 340, 120, 90, 120)
        sides = [(-65, 65, FLOOR, FLOOR + 220, "door")]
    wall(m, "y", x1 - T / 2, y0, y1, -20, h, wall_mat, front)
    box(m, x0 - 6, x1 + 6, y0 - 6, y1 + 6, -20, FLOOR, "Concrete")
    wall(m, "y", x0 + T / 2, y0, y1, -20, h, wall_mat, back)
    wall(m, "x", y0 + T / 2, x0 + T, x1 - T, -20, h, wall_mat, sides)
    wall(m, "x", y1 - T / 2, x0 + T, x1 - T, -20, h, wall_mat, sides)
    box(m, x0 - 30, x1 + 30, y0 - 30, y1 + 30, h, h + 30, "Roof")
    for i in range(3 if kind == "barracks" else 4):
        lamp(m, 0, y0 + (i + 0.5) * d / (3 if kind == "barracks" else 4), h - (60 if kind == "warehouse" else 0), 180 if kind == "warehouse" else 120)
    if kind == "warehouse":
        # Steel trusses and a raised loading platform along the back wall
        for i in range(1, 6):
            y = y0 + i * d / 6
            box(m, x0 + T, x1 - T, y - 10, y + 10, h - 60, h, "Steel")
        box(m, x0 + T, x0 + T + 600, y0 + T, y1 - T, FLOOR, FLOOR + 110, "Concrete")
        stairs(m, y0 + T + 300, x0 + T + 600 + 180, -1, FLOOR, n=6, rise=110 / 6, tread=30, width=300, axis="x")
    return m


def shed(name):
    return shack(name)


def models(mats):
    for name, spec in BUILDINGS.items():
        if not wanted(name):
            continue
        kind = spec[4]
        m = storeyed(name) if kind in ("office", "flat", "ruin") else hall(name) if kind in ("warehouse", "barracks") else shack(name)
        m.save(name, mats, None, smooth=None)
