"""LAST OUT: the safe zone on Raven's Gate's west island: the FOB Bravo compound (owner, 2026-12-12).

First version (LO_SafeArea2) walled FOB Bravo, Bravo Town and the ring road. The owner then made it smaller:
"left side is safe zone, we can make smaller just a casino a armor to gear up at and get a vehicle the rest is all
crime related". So the safe zone is the compound inside the HESCO fence (x -103500..-81500, y -13000..13000):

    Gates       one in each fence gap (north and south on the FOB road, x -92500): towers, a sign, closed steel
                leaves. TargetPoints "SafeGate_<North|South>_In" (inside) / "_Out" (outside) mark where the gate
                puts you; GAME_SYSTEMS' ALOSafeGate (place_stations) does the fade and the move.
    Casino      where the barracks were (north-west): roulette and blackjack with croupiers, the barter door at
                its back.
    Gear up     the quartermaster row facing the casino (kit locker, Cash Stash, unlock board) and the personal
                lockers; the armory (lo_fob) stands across the road.
    Vehicles    the vehicle depot hangars (lo_fob) and a motor pool terminal on their apron ("FOB_MotorPool").

Everything outside the fence, Bravo Town included, is crime ground again (Wilds). add_safe_area() removes the old
wall, gates and North Plaza (folder F), puts trees back where they were cleared, and builds this. Bump TAG to
rebuild. models() (build_art.py) makes SM_LO_SafeCasino and SM_LO_FobGate.
"""
import math
import random

import unreal

from lo_materials import log
from lo_model import Model, wanted
import lo_islands as isl
from lo_isle_kit import FLOOR, T, box, lamp, wall, windows

TAG = "LO_SafeArea6"   # 6: casino tables apart, both facing the door
STATIONS_TAG = "LO_SafeStations2"   # gate actors, desks, locker and the barter door
F = "Islands/Safe"

# The compound (lo_islands.add_fob): HESCO fence with a 1600 gap on the FOB road, north and south
CX, CY = -92500, 0
KX0, KX1, KY0, KY1 = CX - 11000, CX + 11000, CY - 13000, CY + 13000
SAFE = (KX0, KX1, KY0, KY1)
GATE_HALF = 700       # half the opening between the gate towers
GATE_H = 500          # height of the closed leaves
GATE_STEP = 2200      # where the gate puts you, out from the fence
# name, fence y, direction into the compound (+1 = +Y); the south one lands behind the hangars, facing along them
GATES = (("North", KY0, 1), ("South", KY1, -1))

# The old walled version, for putting the trees back (LO_SafeArea2)
OLD_WALL = (-116500, -68500, -28500, 28500)
OLD_PLAZA = (-97500, -87500, -23300, -15700)
OLD_ROADS = ((-72000, isl.WEST[1], isl.NORTH_Y - 1400, isl.NORTH_Y + 1400), (-72000, isl.WEST[1], isl.SOUTH_Y - 1400, isl.SOUTH_Y + 1400))

# Casino where the barracks stood, front to +X; the quartermaster row across a paved square, facing it
CASINO_W, CASINO_D, CASINO_H = 2600, 3600, 560
CASINO = (-99800, -8200)
SQUARE = (-102900, -93300, -12300, -4300)   # paved, and where the barracks were cleared
QM = (-94300, -8200)


# ---------------------------------------------------------------- meshes

def casino():
    """A bright single-storey hall: wide glass front with a double door, a red band, warm lights, a wine carpet."""
    w, d, h = CASINO_W, CASINO_D, CASINO_H
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    front = [(-180, 180, FLOOR, FLOOR + 260, "door")] + windows(y0 + T, y1 - T, FLOOR, 520, 360, 50, 260, skip=[(0, 0)])
    wall(m, "y", x1 - T / 2, y0, y1, -20, h, "HotelCream", front)
    box(m, x0 - 6, x1 + 6, y0 - 6, y1 + 6, -20, FLOOR, "Concrete")
    wall(m, "y", x0 + T / 2, y0, y1, -20, h, "HotelCream", [(-60, 60, FLOOR, FLOOR + 220, "door")])  # back door
    for y in (y0 + T / 2, y1 - T / 2):
        wall(m, "x", y, x0 + T, x1 - T, -20, h, "HotelCream", windows(x0 + T, x1 - T, FLOOR, 650, 260, 120, 160))
    box(m, x0 + T, x1 - T, y0 + T, y1 - T, FLOOR, FLOOR + 1, "ClothWine")       # carpet
    box(m, x0 - 30, x1 + 30, y0 - 30, y1 + 30, h, h + 30, "Roof")
    box(m, x1, x1 + 30, y0 - 30, y1 + 30, h - 90, h - 20, "CarRed")             # red band across the front
    for y in (y0, y1):
        box(m, x0 - 30, x1 + 30, y - 15, y + 15, h - 90, h - 20, "CarRed")
    # Canopy over the door on gold posts, a warm light under it
    box(m, x1, x1 + 360, -420, 420, FLOOR + 320, FLOOR + 334, "CarRed")
    for s in (-1, 1):
        m.cyl(x1 + 330, s * 390, FLOOR, 10, 320, "GoldMetal", seg=10)
    box(m, x1 + 120, x1 + 220, -60, 60, FLOOR + 312, FLOOR + 320, "GlowWarm")
    for k in range(4):
        lamp(m, 0, y0 + (k + 0.5) * d / 4, h, 200)
    # Bar along the back wall
    box(m, x0 + T + 160, x0 + T + 240, -700, 700, FLOOR, FLOOR + 105, "WarmWood")
    box(m, x0 + T + 150, x0 + T + 250, -710, 710, FLOOR + 105, FLOOR + 112, "GoldMetal")
    box(m, x0 + T, x0 + T + 40, -700, 700, FLOOR + 140, FLOOR + 150, "WarmWood")
    return m


def gate(half=GATE_HALF, leaf_h=GATE_H):
    """The gate across a road on the Y axis: two towers, a lintel with a sign board, two closed steel leaves."""
    m = Model()
    th = leaf_h + 500
    for s in (-1, 1):
        y = s * (half + 300)
        box(m, -350, 350, y - 300, y + 300, -20, th, "Concrete")
        box(m, -380, 380, y - 330, y + 330, th, th + 40, "Armour")
        for k in range(3):  # slit windows on the road side of each tower
            box(m, -352, -350, y - 120 + k * 120 - 20, y - 120 + k * 120 + 20, th - 300, th - 120, "Char")
    box(m, -250, 250, -half - 600, half + 600, th - 260, th, "Concrete")           # lintel
    box(m, -262, -250, -half, half, th - 240, th - 20, "Char")                     # sign board, road side out
    box(m, 250, 262, -half, half, th - 240, th - 20, "Char")                       # and in
    # Closed leaves: framed steel with ribs, a yellow stripe at the foot
    for s in (-1, 1):
        y0, y1 = (0, half) if s > 0 else (-half, 0)
        box(m, -30, 30, y0 + 10, y1 - 10, 0, leaf_h, "Steel")
        for k in range(int((leaf_h - 120) // 170) + 1):
            z = 120 + k * 170
            box(m, -40, 40, y0 + 10, y1 - 10, z, z + 30, "Char")
        box(m, -42, 42, y0 + 10, y1 - 10, 0, 60, "FreightOchre")
    box(m, -40, 40, -half, half, leaf_h, leaf_h + 40, "Char")
    return m


def models(mats):
    if wanted("SM_LO_SafeCasino"):
        casino().save("SM_LO_SafeCasino", mats, None, smooth=None)
    if wanted("SM_LO_FobGate"):
        gate().save("SM_LO_FobGate", mats, None, smooth=None)


# ---------------------------------------------------------------- map

def marker(b, tag, x, y, yaw):
    t = b.spawn(unreal.TargetPoint, x, y, isl.TOP + 100, yaw, F + "/Markers", tag)
    t.tags = [unreal.Name(tag), unreal.Name(TAG)]
    return t


def ground_boxes(b):
    """Footprints of things standing on the ground (buildings, props, stations), to keep new trees off them."""
    found = []
    for a in b.actors.get_all_level_actors():
        if isinstance(a, (unreal.StaticMeshActor, unreal.LOInteractableActor, unreal.PlayerStart)):
            at, half = a.get_actor_bounds(False)
            if half.x < 3000 and half.y < 3000 and at.z - half.z < isl.TOP + 260 and at.z + half.z > isl.TOP + 12:
                found.append((at.x - half.x, at.x + half.x, at.y - half.y, at.y + half.y))
    return found


TREES_TAG = "LO_SafeTrees1"   # trees put back once only


def restore_nature(b, seed=12):
    """Trees and grass back on the old wall band, the old North Plaza and the old gate roads (LO_SafeArea2 cleared them)."""
    if any(a.actor_has_tag(TREES_TAG) for a in b.actors.get_all_level_actors()):
        return 0, 0
    b.box(CX, CY, -3120, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [unreal.Name(TREES_TAG)]
    x0, x1, y0, y1 = OLD_WALL
    band = 1500
    areas = [(x0 - band, x1 + band, y0 - band, y0 + band), (x0 - band, x1 + band, y1 - band, y1 + band),
             (x0 - band, x0 + band, y0, y1), (x1 - band, x1 + band, y0, y1), OLD_PLAZA] + list(OLD_ROADS)
    rx0, rx1, ry0, ry1 = CX - 22000, CX + 22000, CY - 26000, CY + 26000   # ring road (lo_islands.add_fob)
    taken = ground_boxes(b)

    def ok(x, y, road_gap):
        if not isl.in_octo(x, y, isl.WEST, 2500) or isl.inside(x, y, SAFE, 1200):
            return False
        if any(abs(v - r) < road_gap for v, r in ((x, rx0), (x, rx1), (y, ry0), (y, ry1))) and isl.inside(x, y, (rx0, rx1, ry0, ry1), road_gap):
            return False
        if abs(x - CX) < road_gap and isl.inside(x, y, (rx0, rx1, ry0, ry1)):
            return False
        if x > rx1 - 600 and any(abs(y - gy) < road_gap + 100 for gy in (isl.NORTH_Y, isl.SOUTH_Y)):
            return False
        if math.hypot(x - (CX + 15500), y - CY) < 2600:   # helipad
            return False
        return not any(a0 - 300 < x < a1 + 300 and b0 - 300 < y < b1 + 300 for a0, a1, b0, b1 in taken)

    rng = random.Random(seed)
    area = sum((a1 - a0) * (b1 - b0) for a0, a1, b0, b1 in areas)
    island = (isl.WEST[1] - isl.WEST[0]) * (isl.WEST[3] - isl.WEST[2])
    want_trees, want_grass = int(900 * area / island), int(2400 * area / island)
    scatters = {}
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOScatter) and str(a.get_folder_path()) == isl.F + "/FOB":
            mesh = a.get_editor_property("mesh")
            if mesh:
                scatters[mesh.get_name()] = a
    trees = [n for n in ("SM_LO_Oak", "SM_LO_OakSmall", "SM_LO_PineA", "SM_LO_PineB") if n in scatters]
    added = {}

    def spot():
        a0, a1, b0, b1 = rng.choices(areas, weights=[(q[1] - q[0]) * (q[3] - q[2]) for q in areas])[0]
        return rng.uniform(a0, a1), rng.uniform(b0, b1)

    for kind, count, gap in (("tree", want_trees, 1100), ("grass", want_grass, 800)):
        for _ in range(count * 6):
            if sum(len(v) for k, v in added.items() if (k == "SM_LO_Grass") == (kind == "grass")) >= count:
                break
            x, y = spot()
            if not ok(x, y, gap):
                continue
            name = rng.choice(trees) if kind == "tree" else "SM_LO_Grass"
            if name not in scatters:
                continue
            s = rng.uniform(1.3, 2.3) if kind == "tree" else rng.uniform(1.4, 2.6)
            added.setdefault(name, []).append(unreal.Transform(unreal.Vector(x, y, isl.TOP), unreal.Rotator(0, 0, rng.uniform(0, 360)), unreal.Vector(s, s, s)))
    for name, items in added.items():
        a = scatters[name]
        a.set_editor_property("items", list(a.get_editor_property("items")) + items)
    return sum(len(v) for k, v in added.items() if k != "SM_LO_Grass"), len(added.get("SM_LO_Grass", []))


def clear_square(b):
    """Barracks, their doors and anything else standing in the casino square (lo_islands put the barracks there)."""
    x0, x1, y0, y1 = SQUARE
    gone = 0
    for a in list(b.actors.get_all_level_actors()):
        folder = str(a.get_folder_path())
        if isinstance(a, (unreal.LOScatter, unreal.LOZoneVolume)) or not folder.startswith(("Islands/FOB", "Gameplay/LootSpots", "Islands/Rooms")):
            continue
        if folder.startswith("Islands/FOBBuildings"):
            continue
        if isinstance(a, unreal.TextRenderActor) and str(a.text_render.get_editor_property("text")) == "BARRACKS":
            b.actors.destroy_actor(a)
            gone += 1
            continue
        at, half = a.get_actor_bounds(False)
        if x0 - 300 <= at.x - half.x and at.x + half.x <= x1 + 300 and y0 - 300 <= at.y - half.y and at.y + half.y <= y1 + 300:
            b.actors.destroy_actor(a)
            gone += 1
    return gone


def gates(b):
    f = F + "/Gates"
    th = GATE_H + 500
    for a in b.actors.get_all_level_actors():   # lo_islands' "FOB BRAVO" over the north gap: the gate's sign says it now
        if isinstance(a, unreal.TextRenderActor) and str(a.text_render.get_editor_property("text")) == "FOB BRAVO":
            p = a.get_actor_location()
            if abs(p.x - CX) < 500 and abs(p.y - KY0) < 800:
                b.actors.destroy_actor(a)
    for name, fy, d in GATES:
        b.prop("SM_LO_FobGate", CX, fy, 0, 90 * d, f)   # local -X (the "out" board) faces away from the compound
        b.text("SAFE ZONE", CX, fy + d * 264, th - 130, 90 * d, 120, (255, 225, 150), f)              # read from inside
        b.text("FOB BRAVO - SAFE ZONE", CX, fy - d * 264, th - 130, -90 * d, 90, (255, 225, 150), f)  # read from outside
        for s in (-1, 1):
            for side in (-1, 1):
                b.point(CX + s * (GATE_HALF + 300), fy + side * 500, th - 100, (1.0, 0.9, 0.7), 3000, 1600, f)
        if name == "South":   # the hangars stand behind the south gate: land in the lane behind them, facing west
            marker(b, "SafeGate_South_In", CX, fy - GATE_STEP, 180)
        else:
            marker(b, "SafeGate_{}_In".format(name), CX, fy + d * GATE_STEP, 90 * d)
        marker(b, "SafeGate_{}_Out".format(name), CX, fy - d * GATE_STEP, -90 * d)


def square(b):
    import lo_downtown  # Kit.npc places the croupiers the way Black Perch did
    f = F + "/Square"
    x0, x1, y0, y1 = SQUARE
    b.box((x0 + x1) / 2, (y0 + y1) / 2, isl.TOP + 3, x1 - x0, y1 - y0, 6, "Pavement", f)
    for dx, dy in ((-1600, -3400), (-1600, 3400), (2200, -3400), (2200, 3400)):
        b.prop("SM_LO_Planter", -96300 + dx, -8200 + dy, 0, 0, f)
    # Casino: front to +X, across the square from the quartermaster
    cx, cy = CASINO
    a = b.prop("SM_LO_SafeCasino", cx, cy, 0, 0, f)
    comp = a.static_mesh_component
    slot = comp.get_material_index("Glass")
    if slot >= 0 and isl.GLASS[0]:
        comp.set_material(slot, isl.GLASS[0])
    b.text("CASINO", cx + CASINO_W / 2 + 32, cy, CASINO_H - 55, 0, 120, (255, 210, 120), f)
    for s in (-1, 1):
        b.point(cx, cy + s * CASINO_D / 4, CASINO_H - 80, (1.0, 0.8, 0.6), 5000, 1800, f)
    k = lo_downtown.Kit(b)
    k.f = f + "/Casino"
    z = FLOOR
    # Both tables face the front door (+X), 22 m apart, so E only ever sees the one in front of you
    rx, ry = cx + 200, cy - 1100
    t = b.spawn(unreal.LORouletteTable, rx, ry, z + 40, 0, F + "/Gameplay", "SafeRoulette")
    t.set_actor_scale3d(unreal.Vector(1.2, 2.8, 0.8))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_RouletteTable"))
    t.set_editor_property("tags", [unreal.Name("SafeRoulette"), unreal.Name(TAG)])
    k.npc("Settler", rx - 110, ry, z, 0, [(rx - 110, ry - 90)], 10, 25)
    k.sign("ROULETTE", rx - 300, ry, 330, 0, 60, (255, 70, 60))
    jx, jy = cx + 200, cy + 1100
    t = b.spawn(unreal.LOBlackjackTable, jx, jy, z + 40, 0, F + "/Gameplay", "SafeBlackjack")
    t.set_actor_scale3d(unreal.Vector(1.1, 2.1, 0.8))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_BlackjackTable"))
    t.set_editor_property("tags", [unreal.Name("SafeBlackjack"), unreal.Name(TAG)])
    t.get_editor_property("sign").set_text("")
    k.npc("Settler", jx - 110, jy, z, 0, [(jx - 110, jy + 90)], 10, 30)
    k.sign("BLACKJACK", jx - 300, jy, 330, 0, 56, (90, 255, 140))
    marker(b, "SafeStation_Barter", cx - CASINO_W / 2 - 150, cy, 180)  # the casino's back door
    # Quartermaster row: three bays under one roof, fronts to -X (the casino), a station marker in each, well apart
    qx, qy = QM
    b.box(qx + 250, qy, 170, 60, 4200, 340, "Siding", f)                 # back wall
    b.box(qx - 100, qy, 360, 900, 4400, 24, "Roof", f)                    # roof
    for dy in (-2100, -700, 700, 2100):
        b.box(qx - 480, qy + dy, 175, 24, 24, 350, "Steel", f)
    for i, (kind, title) in enumerate((("Kit", "KIT LOCKER"), ("Stash", "CASH STASH"), ("Board", "UNLOCK BOARD"))):
        y = qy + (i - 1) * 1400
        marker(b, "SafeStation_" + kind, qx + 50, y, 180)
        b.text(title, qx + 214, y, 290, 180, 50, (150, 225, 240), f)
        b.point(qx - 100, y, 320, (1.0, 0.88, 0.7), 1500, 700, f)
    b.text("QUARTERMASTER", qx - 560, qy, 410, 180, 90, (255, 225, 150), f)
    # Personal lockers on the square's north edge, fronts to +Y
    lx, ly = -96800, -11700
    for i in range(6):
        b.prop("SM_LO_Locker", lx - 275 + i * 110, ly - 120, 0, 90, f)
    b.text("PERSONAL LOCKERS", lx, ly - 80, 260, 90, 46, (150, 225, 240), f)
    marker(b, "SafeStation_Locker", lx, ly + 100, 90)


def add_safe_area(b):
    """After the town and the FOB buildings. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    old = 0
    for a in everything:
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)
            old += 1
    if not isl.GLASS[0]:
        isl.GLASS[0] = unreal.EditorAssetLibrary.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")
    cleared = clear_square(b)
    trees, grass = restore_nature(b)
    gates(b)
    square(b)
    zone(b)
    starts(b)
    # Get a vehicle: a motor pool terminal on the depot apron, in front of the hangars (the vehicle comes out 5 m ahead)
    m = b.spawn(b.c["BP_MotorPool"], CX - 4500, 5700, isl.TOP + 50, -90, F + "/Gameplay", "FOB_MotorPool")
    m.set_editor_property("tags", [unreal.Name("FOB_MotorPool"), unreal.Name(TAG)])
    b.text("MOTOR POOL", CX - 4500, 5950, 330, -90, 70, (240, 220, 170), F + "/Gameplay")
    b.box(CX, CY, -3100, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("safe zone = FOB compound: {} old safe-area actors and {} barracks pieces removed, {} trees and {} tufts put back".format(old, cleared, trees, grass))
    return True


# ---------------------------------------------------------------- zone, starts and stations

def zone_row(core):
    """DT_Zones row for the safe zone: no PvP, no masks."""
    return dict(core, Name="SafeArea", DisplayName="Safe Zone", bAllowPvP=False, bAllowMaskUp=False)


def zone(b):
    """The compound is SafeArea, above FOB Bravo's own volume (priority 5)."""
    x0, x1, y0, y1 = SAFE
    v = b.spawn(unreal.LOZoneVolume, (x0 + x1) / 2, (y0 + y1) / 2, 1000, 0, F + "/Zones", "Zone_SafeArea")
    v.set_editor_property("zone_id", "SafeArea")
    v.set_editor_property("priority", 6)
    v.get_editor_property("box").set_box_extent(unreal.Vector((x1 - x0) / 2, (y1 - y0) / 2, 3000))


def starts(b):
    """Where new and returning Settlers arrive: on the casino square, facing across it."""
    for i in range(8):
        x = -97600 if i % 2 == 0 else -95600
        y = -10600 + (i // 2) * 1500
        a = b.spawn(unreal.PlayerStart, x, y, isl.TOP + 100, 0 if i % 2 == 0 else 180, F + "/Starts", "SafeStart")
        a.set_editor_property("player_start_tag", "Settler")
        a.tags = [unreal.Name("SafeStart"), unreal.Name(TAG)]


def place_stations(b):
    """Gate actors, desks, the locker and the barter door on the markers. Waits until the classes are built."""
    if not all(hasattr(unreal, c) for c in ("LOSafeGate", "LOSafeDesk")):
        return False
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(STATIONS_TAG) for a in everything) or not any(a.actor_has_tag(TAG) for a in everything):
        return False
    marks = {}
    for a in everything:
        for t in a.tags:
            if str(t).startswith(("SafeGate_", "SafeStation_")):
                marks[str(t)] = a
        if str(a.get_folder_path()).startswith(F + "/Stations"):
            b.actors.destroy_actor(a)
    f = F + "/Stations"
    tags = [unreal.Name(STATIONS_TAG)]
    for name, fy, d in GATES:
        g = b.spawn(unreal.LOSafeGate, CX, fy, isl.TOP + 400, 90, f, "SafeGate_" + name)
        g.set_editor_property("gate_name", name)
        g.set_editor_property("box_extent", unreal.Vector(300, GATE_HALF, 400))  # local Y spans the opening
        g.tags = tags
    for kind, service in (("Kit", "KIT"), ("Stash", "STASH"), ("Board", "BOARD")):
        m = marks["SafeStation_" + kind]
        p, r = m.get_actor_location(), m.get_actor_rotation()
        d = b.spawn(unreal.LOSafeDesk, p.x, p.y, isl.TOP + 50, r.yaw, f, "SafeDesk_" + kind)
        d.set_editor_property("service", getattr(unreal.LODeskService, service))
        d.tags = tags
    m = marks["SafeStation_Locker"]
    p, r = m.get_actor_location(), m.get_actor_rotation()
    d = b.spawn(unreal.LOLocker, p.x, p.y, isl.TOP + 50, r.yaw, f, "SafeLocker")
    d.tags = tags
    m = marks["SafeStation_Barter"]
    p, r = m.get_actor_location(), m.get_actor_rotation()
    size = (0.3, 1.4, 2.4)
    d = b.spawn(unreal.LOBarterDoor, p.x, p.y, isl.TOP + size[2] * 50, r.yaw, f, "SafeBarter")
    d.set_actor_scale3d(unreal.Vector(*size))
    d.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_BarterDoor"))
    d.tags = tags
    log("safe zone stations: 2 gates, 3 desks, locker, barter door")
    return True
