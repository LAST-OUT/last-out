"""LAST OUT: the walled safe area on Raven's Gate's west island (owner, 2026-12-12).

The owner's words: "add to the main map, a safe area with shops and ect and get rid of rook and move the black jack
and roulette to that safe area, to get out of this area players will walk or drive up to a big gate and then be put
into the other side of it". Owner's answers: FOB Bravo + Bravo Town are the safe area; Black Perch goes; Rook's jobs
become terminals here; the gate fades and moves you to the other side, no loading.

    Wall        a tall concrete wall round FOB Bravo, Bravo Town and the ring road, gaps only at the two gates.
    Gates       one on each bridge road (north and south, on the east wall): towers, closed steel leaves, a sign,
                floodlights. TargetPoints "SafeGate_<North|South>_In" / "_Out" mark where the gate puts you
                (GAME_SYSTEMS' gate actor reads them; place_stations() adds the actor once the class exists).
    North Plaza on the FOB road north of the compound: a casino hall with the roulette and blackjack tables (moved
                from Black Perch) and their croupiers; a quartermaster row and a locker shed with TargetPoints
                "SafeStation_<Kit|Stash|Board|Locker|Barter>" for the terminals that replace Rook.

models() (build_art.py) makes SM_LO_SafeCasino and SM_LO_SafeGate; add_safe_area() (build_content.py, after the
town) adds the rest. Bump TAG to rebuild: actors in folder F are removed first.
"""
import math

import unreal

from lo_materials import log
from lo_model import Model, wanted
import lo_islands as isl
from lo_isle_kit import FLOOR, T, box, lamp, wall, windows

TAG = "LO_SafeArea2"
STATIONS_TAG = "LO_SafeStations1"   # gate actors, desks, lockers and the barter door (once GAME_SYSTEMS' classes exist)
F = "Islands/Safe"

# The wall: outside the ring road (lo_islands.add_fob: cx +- 22000, cy +- 26000, 1200 wide)
WX0, WX1, WY0, WY1 = -116500, -68500, -28500, 28500
WALL_H, WALL_T = 900, 150
GATES = (("North", isl.NORTH_Y), ("South", isl.SOUTH_Y))   # both bridge roads cross the east wall
GATE_GAP = 1500       # half the opening left in the wall
GATE_STEP = 2200      # where the gate puts you, out from the wall

# North Plaza on the FOB road (x -92500), between the compound fence (y -13000) and the ring road (y -26000)
PX, PY = -92500, -19500
PLAZA = (PX - 5000, PX + 5000, PY - 3800, PY + 3800)
CASINO_W, CASINO_D, CASINO_H = 2600, 3600, 560
CASINO = (PX - 3800, PY)      # west of the road, front to +X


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


def gate():
    """The gate across a road on the Y axis: two towers, a lintel with a sign board, two closed steel leaves."""
    m = Model()
    half = GATE_GAP - 300
    th = WALL_H + 500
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
        box(m, -30, 30, y0 + 10, y1 - 10, 0, WALL_H, "Steel")
        for k in range(5):
            z = 120 + k * 170
            box(m, -40, 40, y0 + 10, y1 - 10, z, z + 30, "Char")
        box(m, -42, 42, y0 + 10, y1 - 10, 0, 60, "FreightOchre")
    box(m, -40, 40, -half, half, WALL_H, WALL_H + 40, "Char")
    return m


def models(mats):
    if wanted("SM_LO_SafeCasino"):
        casino().save("SM_LO_SafeCasino", mats, None, smooth=None)
    if wanted("SM_LO_SafeGate"):
        gate().save("SM_LO_SafeGate", mats, None, smooth=None)


# ---------------------------------------------------------------- map

def marker(b, tag, x, y, yaw):
    t = b.spawn(unreal.TargetPoint, x, y, isl.TOP + 100, yaw, F + "/Markers", tag)
    t.tags = [unreal.Name(tag), unreal.Name(TAG)]
    return t


def clear_nature(b):
    """Trees and grass off the wall line and out of the plaza."""
    band = WALL_T / 2 + 700

    def blocked(x, y):
        if isl.inside(x, y, PLAZA, 400):
            return True
        # Both gate roads, from inside the ring road out to the island's edge
        if any(isl.inside(x, y, (WX1 - 3500, isl.WEST[1], gy - 1400, gy + 1400)) for _, gy in GATES):
            return True
        on_x = WX0 - band <= x <= WX1 + band and min(abs(y - WY0), abs(y - WY1)) < band
        on_y = WY0 - band <= y <= WY1 + band and min(abs(x - WX0), abs(x - WX1)) < band
        return on_x or on_y

    removed = 0
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOScatter) and not str(a.get_folder_path()).startswith(isl.F + "/Hesco"):
            items = list(a.get_editor_property("items"))
            keep = [t for t in items if not blocked(t.translation.x, t.translation.y)]
            if len(keep) != len(items):
                removed += len(items) - len(keep)
                a.set_editor_property("items", keep)
    return removed


def walls(b):
    gaps = [(WX1, gy, GATE_GAP + 100) for _, gy in GATES]
    for ax, ay, bx, by in ((WX0, WY0, WX1, WY0), (WX1, WY0, WX1, WY1), (WX1, WY1, WX0, WY1), (WX0, WY1, WX0, WY0)):
        isl.wall_line(b, ax, ay, bx, by, WALL_H, WALL_T, "Concrete", F + "/Wall", gaps, piece=2000)
        isl.wall_line(b, ax, ay, bx, by, 40, WALL_T + 40, "Armour", F + "/Wall", gaps, piece=2000, base=WALL_H)
    # A pillar at each corner and every 40 m along the sides
    for x0, y0, x1, y1 in ((WX0, WY0, WX1, WY0), (WX1, WY0, WX1, WY1), (WX1, WY1, WX0, WY1), (WX0, WY1, WX0, WY0)):
        n = max(1, int(math.hypot(x1 - x0, y1 - y0) // 4000))
        for i in range(n + 1):
            x, y = x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n
            if any(math.hypot(x - gx, y - gy) < GATE_GAP + 400 for gx, gy, _ in gaps):
                continue
            b.box(x, y, WALL_H / 2 + 60, 320, 320, WALL_H + 120, "Concrete", F + "/Wall")


def gates(b):
    f = F + "/Gates"
    for name, gy in GATES:
        b.prop("SM_LO_SafeGate", WX1, gy, 0, 0, f)
        th = WALL_H + 500
        b.text("SAFE ZONE", WX1 - 264, gy, th - 130, 180, 150, (255, 225, 150), f)             # read from inside
        b.text("FOB BRAVO - SAFE ZONE", WX1 + 264, gy, th - 130, 0, 120, (255, 225, 150), f)  # read from outside
        for s in (-1, 1):
            for side in (-1, 1):
                b.point(WX1 + side * 500, gy + s * (GATE_GAP - 100), th - 100, (1.0, 0.9, 0.7), 4000, 2200, f)
        marker(b, "SafeGate_{}_In".format(name), WX1 - GATE_STEP, gy, 180)
        marker(b, "SafeGate_{}_Out".format(name), WX1 + GATE_STEP, gy, 0)
        # A guard booth on the inside, beside the road, on the side away from the wall corner
        bx = WX1 - 900
        by = gy + (GATE_GAP + 600) * (1 if gy < 0 else -1)
        b.box(bx, by, 130, 300, 300, 260, "Concrete", f)
        b.box(bx, by, 270, 380, 380, 20, "Armour", f)
        b.box(bx + 152, by, 170, 6, 220, 60, "ShopGlass", f, solid=False)


def plaza(b):
    import lo_downtown  # Kit.npc places the croupiers the way Black Perch did
    f = F + "/Plaza"
    x0, x1, y0, y1 = PLAZA
    b.box(PX, PY, isl.TOP + 3, x1 - x0, y1 - y0, 6, "Pavement", f)
    for dx in (-3200, 3200):
        for dy in (-3000, 3000):
            b.prop("SM_LO_Planter", PX + dx, PY + dy, 0, 0, f)
    b.text("NORTH PLAZA", PX, y0 - 200, 520, 90, 160, (255, 235, 170), f)
    # Casino: front to the road (+X)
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
    rx, ry = cx + 200, cy - 800
    t = b.spawn(unreal.LORouletteTable, rx, ry, z + 40, 0, F + "/Gameplay", "SafeRoulette")
    t.set_actor_scale3d(unreal.Vector(1.2, 2.8, 0.8))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_RouletteTable"))
    t.set_editor_property("tags", [unreal.Name("SafeRoulette"), unreal.Name(TAG)])
    k.npc("Settler", rx - 110, ry, z, 0, [(rx - 110, ry - 90)], 10, 25)
    k.sign("ROULETTE", rx - 300, ry, 330, 0, 60, (255, 70, 60))
    jx, jy = cx + 200, cy + 900
    t = b.spawn(unreal.LOBlackjackTable, jx, jy, z + 40, -90, F + "/Gameplay", "SafeBlackjack")
    t.set_actor_scale3d(unreal.Vector(1.1, 2.1, 0.8))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_BlackjackTable"))
    t.set_editor_property("tags", [unreal.Name("SafeBlackjack"), unreal.Name(TAG)])
    t.get_editor_property("sign").set_text("")
    k.npc("Settler", jx, jy + 95, z, -90, [(jx + 80, jy + 95)], 10, 30)
    k.sign("BLACKJACK", jx, jy + 300, 330, -90, 56, (90, 255, 140))
    marker(b, "SafeStation_Barter", cx - CASINO_W / 2 - 150, cy, 180)  # the casino's back door, off the plaza
    # Quartermaster row east of the road: three bays under one roof, a station marker in each, well apart
    qx, qy = PX + 3200, PY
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
    # Locker shed by the ring road side of the plaza
    lx, ly = PX + 2200, y0 + 600
    for i in range(6):
        b.prop("SM_LO_Locker", lx - 275 + i * 110, ly - 120, 0, 90, f)
    b.text("PERSONAL LOCKERS", lx, ly - 80, 260, 90, 46, (150, 225, 240), f)
    marker(b, "SafeStation_Locker", lx, ly + 100, 90)


def add_safe_area(b):
    """After the town. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    for a in everything:
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)
    if not isl.GLASS[0]:
        isl.GLASS[0] = unreal.EditorAssetLibrary.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")
    trimmed = clear_nature(b)
    walls(b)
    gates(b)
    plaza(b)
    zone(b)
    starts(b)
    b.box(PX, PY, -3100, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("safe area: wall, {} gates, north plaza with casino; {} trees and tufts cleared".format(len(GATES), trimmed))
    return True


# ---------------------------------------------------------------- zone, starts and stations

def zone_row(core):
    """DT_Zones row for inside the wall (build_content merges it): safe, no PvP, no masks."""
    return dict(core, Name="SafeArea", DisplayName="Safe Zone", bAllowPvP=False, bAllowMaskUp=False)


def zone(b):
    """Inside the wall is SafeArea; FOB Bravo's own volume (priority 5) still names the compound."""
    v = b.spawn(unreal.LOZoneVolume, (WX0 + WX1) / 2, (WY0 + WY1) / 2, 1000, 0, F + "/Zones", "Zone_SafeArea")
    v.set_editor_property("zone_id", "SafeArea")
    v.set_editor_property("priority", 4)
    v.get_editor_property("box").set_box_extent(unreal.Vector((WX1 - WX0) / 2, (WY1 - WY0) / 2, 3000))


def starts(b):
    """Where new and returning Settlers arrive: round the North Plaza, facing the road."""
    for i in range(8):
        x = PX + (-1300 if i % 2 == 0 else 1300)
        y = PY - 2400 + (i // 2) * 1600
        a = b.spawn(unreal.PlayerStart, x, y, isl.TOP + 100, 0 if i % 2 == 0 else 180, F + "/Starts", "SafeStart")
        a.set_editor_property("player_start_tag", "Settler")
        a.tags = [unreal.Name("SafeStart"), unreal.Name(TAG)]


def place_stations(b):
    """Gate actors, desks, lockers and the barter door on the markers. Waits until the classes are built."""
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
    for name, gy in GATES:
        g = b.spawn(unreal.LOSafeGate, WX1, gy, isl.TOP + 400, 0, f, "SafeGate_" + name)
        g.set_editor_property("gate_name", name)
        g.set_editor_property("box_extent", unreal.Vector(300, GATE_GAP - 300, 400))  # the whole opening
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
    log("safe area stations: 2 gates, 3 desks, locker, barter door")
    return True
