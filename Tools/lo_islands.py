"""LAST OUT: Raven's Gate grows to about 2 km2 of three islands, from the owner's layout sketch (2026-12-05).

Added once on top of the finished map. North is -Y, east is +X. The old slice stays where it is and becomes the
middle of the east island (Admin District, with the Harbour Exchange bank).

    West island     FOB Bravo, the safe base: barracks, armory, trader, mission terminal, vehicle depot.
    Middle island   Command Key: a walled octagon with four watchtowers and the BLUEFOR tower.
    East island     Research District (north, war-hit), Admin District (middle, inner city),
                    Logistics District (south, slums and yards), helipad in the north-east.
    North Bridge    west island to east island, north of the fortress, with a spur to its north gate.
    South Causeway  west island to east island along the fortress's south wall, with a spur to its south gate.

This pass is layout and ground textures only: no exits, loot or spawns. The old slice keeps its walls for now.
"""
import math
import random
import unreal

from lo_materials import EAL, MEL, ROOT, create, log
import lo_bay
import lo_isle_kit as kit

TAG = "LO_Islands1"
F = "Islands"

# Island outlines: x0, x1, y0, y1, corner cut
EAST = (-9250, 60000, -50000, 50000, 8000)
FORT = (-52000, -24000, -15000, 21000, 7000)
WEST = (-125000, -60000, -42000, 42000, 16000)
NORTH_Y, SOUTH_Y = -22800, 26600
BRIDGE_W = 1600
# The old slice and everything around it (exits, pier, gameplay): new buildings keep out.
SLICE = (-14000, 18000, -11500, 11500)
# The old slice ground, with the underground rooms and ramp shafts below it: no new ground there.
HOLE = (-9300, 10000, -4530, 4530)
# The bunker under the fortress yard: x0, x1, y0, y1. Floor at BUNKER_FLOOR, roof is the yard.
BUNKER = (-47500, -40500, -600, 6600)  # in the middle band: clear of the ground plates' corner pieces
BUNKER_FLOOR = -600
BUNKER_CEIL = -270
# Bunker rooms west to east: label, tier meant for its key door later, glow, two loot spots (objective, art)
BUNKER_ROOMS = (
    ("STORE", "Green", "GlowGreen", (("UWStoreRack", "SM_LO_StorageRack"), ("UWStoreLocker", "SM_LO_Locker"))),
    ("ARMOURY", "Green", "GlowGreen", (("ArmouryRack", "SM_LO_GunRack"), ("ArmouryLocker", "SM_LO_Locker"))),
    ("STRONGROOM", "Purple", "GlowPurple", (("UWStrongBoxes", "SM_LO_DepositBoxes"), ("UWStrongSafe", "SM_LO_Safe"))),
    ("VAULT", "Gold", "GlowGold", (("UWGoldRack", "SM_LO_GoldRack"), ("UWGoldCash", "SM_LO_CashTable"))),
)
BOUNDS = (-140000, 75000, -65000, 65000)

TOP = -3       # new ground sits just under the old slice ground (z = 0)
ROAD = 1.5


# ---------------------------------------------------------------- helpers

def octo_points(x0, x1, y0, y1, c):
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]


def in_octo(x, y, outline, pad=0):
    x0, x1, y0, y1, c = outline
    if not (x0 + pad < x < x1 - pad and y0 + pad < y < y1 - pad):
        return False
    return min(x - x0, x1 - x) + min(y - y0, y1 - y) > c + pad * 1.42


def octo(b, x0, x1, y0, y1, c, top, depth, mat, folder):
    """Flat plate with cut corners, top at z = top. c is one cut for every corner, or (x0y0, x1y0, x0y1, x1y1)."""
    cuts = c if isinstance(c, tuple) else (c, c, c, c)
    z = top - depth / 2
    ct, cb = max(cuts[0], cuts[1]), max(cuts[2], cuts[3])
    if y1 - cb > y0 + ct:
        b.box((x0 + x1) / 2, (y0 + y1 + ct - cb) / 2, z, x1 - x0, y1 - y0 - ct - cb, depth, mat, folder)
    for ya, yb, ca, cb2 in ((y0, y0 + ct, cuts[0], cuts[1]), (y1 - cb, y1, cuts[2], cuts[3])):
        if yb > ya:
            b.box((x0 + ca + x1 - cb2) / 2, (ya + yb) / 2, z, x1 - x0 - ca - cb2, yb - ya, depth, mat, folder)
    for cut, cx, cy, nx, ny in ((cuts[0], x0, y0, 1, 1), (cuts[1], x1, y0, -1, 1), (cuts[2], x0, y1, 1, -1), (cuts[3], x1, y1, -1, -1)):
        if cut > 0:  # a square on the cut line fills the inner half of the corner
            s = cut * math.sqrt(2)
            b.box(cx + nx * cut, cy + ny * cut, z, s, s, depth, mat, folder, yaw=45)


def octo_hole(b, x0, x1, y0, y1, c, top, depth, mat, folder, hole=HOLE):
    """octo() with the hole left open (the hole must stay clear of the cut corners)."""
    hx0, hx1, hy0, hy1 = max(hole[0], x0), min(hole[1], x1), max(hole[2], y0), min(hole[3], y1)
    if hx0 >= hx1 or hy0 >= hy1:
        octo(b, x0, x1, y0, y1, c, top, depth, mat, folder)
        return
    cuts = c if isinstance(c, tuple) else (c, c, c, c)
    if hy0 > y0:
        octo(b, x0, x1, y0, hy0, (cuts[0], cuts[1], 0, 0), top, depth, mat, folder)
    if hy1 < y1:
        octo(b, x0, x1, hy1, y1, (0, 0, cuts[2], cuts[3]), top, depth, mat, folder)
    for a0, a1 in ((x0, hx0), (hx1, x1)):
        if a1 > a0:
            b.box((a0 + a1) / 2, (hy0 + hy1) / 2, top - depth / 2, a1 - a0, hy1 - hy0, depth, mat, folder)


def wall_line(b, ax, ay, bx, by, height, thick, mat, folder, gaps=(), visible=True, piece=3000, base=0.0):
    """A wall from a to b in pieces, leaving out the pieces near any gap point."""
    n = max(1, int(math.hypot(bx - ax, by - ay) // piece) + 1)
    yaw = math.degrees(math.atan2(by - ay, bx - ax))
    step = math.hypot(bx - ax, by - ay) / n
    for i in range(n):
        t = (i + 0.5) / n
        px, py = ax + (bx - ax) * t, ay + (by - ay) * t
        if any(math.hypot(px - gx, py - gy) < gr for gx, gy, gr in gaps):
            continue
        a = b.box(px, py, base + height / 2, step + thick, thick, height, mat, folder, yaw=yaw)
        if not visible:
            c = a.static_mesh_component
            c.set_visibility(False)
            c.set_cast_shadow(False)
            c.set_collision_profile_name("InvisibleWall")


def coast_walls(b, outline, gaps):
    pts = octo_points(*outline)
    for i in range(len(pts)):
        (ax, ay), (bx, by) = pts[i], pts[(i + 1) % len(pts)]
        wall_line(b, ax, ay, bx, by, 1000, 40, "Concrete", F + "/Blockers", gaps, visible=False)


def road(b, x0, y0, x1, y1, w, folder, line=True):
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    length = math.hypot(x1 - x0, y1 - y0)
    yaw = math.degrees(math.atan2(y1 - y0, x1 - x0))
    b.box(cx, cy, ROAD - 2, length, w, 4, "Asphalt", folder, yaw=yaw)
    if line:
        b.box(cx, cy, ROAD + 1, length - 200, 22, 2, "White", folder, yaw=yaw, solid=False)


def sign(b, words, x, y, z, yaw, size, color, folder):
    """Road sign read from both sides, on two posts."""
    rad = math.radians(yaw)
    for turn in (0, 180):
        r = math.radians(yaw + turn)
        b.text(words, x + 6 * math.cos(r), y + 6 * math.sin(r), z, yaw + turn, size, color, folder)
    half = len(words) * size * 0.28
    for s in (-1, 1):
        px, py = x - math.sin(rad) * s * half, y + math.cos(rad) * s * half
        b.box(px, py, (z + size * 0.4) / 2, 22, 22, z + size * 0.4, "Steel", folder)


def inside(x, y, rect, pad=0):
    x0, x1, y0, y1 = rect
    return x0 - pad < x < x1 + pad and y0 - pad < y < y1 + pad


def deep_sea():
    """The sea with no shore: no shallows or surf anywhere. Same water, Shore pushed far away."""
    mi, new = create("MI_LO_SeaDeep", "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if new:
        MEL.set_material_instance_parent(mi, lo_bay.water_material())
        MEL.set_material_instance_scalar_parameter_value(mi, "Shore", 1.0e7)
        EAL.save_loaded_asset(mi)
    return mi


def sea(b, x0, x1, y0, y1, material):
    a = b.box((x0 + x1) / 2, (y0 + y1) / 2, lo_bay.WATER - 5, x1 - x0, y1 - y0, 10, "ShopGlass", F + "/Sea", solid=False)
    a.static_mesh_component.set_material(0, material)
    a.static_mesh_component.set_cast_shadow(False)


# ---------------------------------------------------------------- buildings

class Lots:
    """Keeps new buildings off roads, the old slice and each other."""

    def __init__(self):
        self.taken = [SLICE]

    def free(self, x, y, w, d, pad=150):
        r = (x - w / 2, x + w / 2, y - d / 2, y + d / 2)
        return not any(r[0] - pad < t[1] and r[1] + pad > t[0] and r[2] - pad < t[3] and r[3] + pad > t[2] for t in self.taken)

    def take(self, x, y, w, d):
        self.taken.append((x - w / 2, x + w / 2, y - d / 2, y + d / 2))

    def road(self, x0, y0, x1, y1, w):
        self.taken.append((min(x0, x1) - w / 2, max(x0, x1) + w / 2, min(y0, y1) - w / 2, max(y0, y1) + w / 2))


def turn(x, y, yaw):
    r = math.radians(yaw)
    return x * math.cos(r) - y * math.sin(r), x * math.sin(r) + y * math.cos(r)


def target(b, label, objective, art, x, y, z_floor, yaw):
    """A loot spot. Keys come later (locked_by stays empty); the label says which tier it is meant for."""
    a = b.spawn(b.c["BP_SupplyTarget"], x, y, z_floor + 50, yaw, "Gameplay/Islands", label)
    a.set_editor_property("objective_id", objective)
    a.set_editor_property("tags", [unreal.Name(label)])
    a.set_editor_property("art_mesh", EAL.load_asset("/Game/LastOut/Meshes/" + art))
    a.get_editor_property("sign").set_text("")
    a.set_editor_property("status_brightness", 0.35)
    return a


def door(b, x, y, z, yaw, width, folder):
    d = b.spawn(unreal.LODoor, x, y, z, yaw, folder + "/Doors", None)
    d.set_editor_property("size", unreal.Vector2D(width, 216))
    d.set_editor_property("leaf_material", b.m["WarmWood"])
    d.set_editor_property("handle_material", b.m["Steel"])
    return d


COUNT = {}
GLASS = [None]  # the clean glass the downtown uses (owned Fab pack); without it the panes stay opaque


def building(b, name, x, y, yaw, folder, paint=None, loot=None, rng=None, with_door=True):
    """A walk-in building from lo_isle_kit, its door, and maybe one loot spot: loot = (objective, art)."""
    a = b.prop(name, x, y, 0, yaw, folder, paint=paint)
    comp = a.static_mesh_component
    slot = comp.get_material_index("Glass")
    if slot >= 0 and GLASS[0]:
        comp.set_material(slot, GLASS[0])  # see-through, so daylight gets in
    kind = kit.BUILDINGS[name][4]
    if with_door and kind != "warehouse":
        dx, dy, dyaw = kit.door_spot(name)
        wx, wy = turn(dx, dy, yaw)
        door(b, x + wx, y + wy, kit.FLOOR, yaw + dyaw, 106 if kind in ("shack", "shed") else 118, folder)
    if loot:
        objective, art = loot
        floors = kit.BUILDINGS[name][2]
        f = (rng.randrange(max(1, floors - 1)) if kind == "ruin" else rng.randrange(floors)) if rng else 0
        lx, ly, lyaw = kit.loot_spot(name, f)
        wx, wy = turn(lx, ly, yaw)
        COUNT[objective] = COUNT.get(objective, 0) + 1
        target(b, "Isle{}{}".format(objective, COUNT[objective]), objective, art, x + wx, y + wy, kit.floor_z(f), yaw + lyaw)
    return a


def facing(lines, x, y):
    """Yaw that turns a building's front (+X) towards the nearest road."""
    best, yaw = 1e18, 0
    for axis, c, a0, a1 in lines:
        if axis == "x" and a0 <= x <= a1 and abs(y - c) < best:
            best, yaw = abs(y - c), (90 if c > y else -90)
        elif axis == "y" and a0 <= y <= a1 and abs(x - c) < best:
            best, yaw = abs(x - c), (0 if c > x else 180)
    return yaw


def footprint(name, yaw):
    w, d = kit.size(name)
    return (w, d) if yaw % 180 == 0 else (d, w)


def fill(b, lots, lines, rect, cell, choose, folder, rng, keep=0.9, ok=None):
    """A grid of walk-in buildings. choose(rng) -> (name, paint, loot or None)."""
    x0, x1, y0, y1 = rect
    y = y0 + cell / 2
    while y < y1 - cell / 2 + 1:
        x = x0 + cell / 2
        while x < x1 - cell / 2 + 1:
            if rng.random() < keep:
                name, paint, loot = choose(rng)
                px, py = x + rng.uniform(-0.08, 0.08) * cell, y + rng.uniform(-0.08, 0.08) * cell
                yaw = facing(lines, px, py)
                w, d = footprint(name, yaw)
                if lots.free(px, py, w, d) and (ok is None or all(ok(px + sx * w / 2, py + sy * d / 2) for sx in (-1, 1) for sy in (-1, 1))):
                    lots.take(px, py, w, d)
                    building(b, name, px, py, yaw, folder, paint, loot, rng)
            x += cell
        y += cell

def crater(b, x, y, r, folder):
    b.box(x, y, ROAD + 0.4, r * 2, r * 2, 2, "Char", folder, shape="Cylinder", solid=False)
    b.box(x, y, ROAD + 0.8, r * 1.2, r * 1.2, 2, "Ruin", folder, shape="Cylinder", solid=False)
    for i in range(5):
        a = i * 72
        b.prop("SM_LO_Rubble", x + math.cos(math.radians(a)) * r, y + math.sin(math.radians(a)) * r, 0, a, folder, scale=1.2, solid=False)


def tower(b, x, y, folder, h=900):
    """Watchtower: four legs, a cabin, a roof."""
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(x + sx * 170, y + sy * 170, h / 2, 30, 30, h, "Steel", folder)
    b.box(x, y, h, 460, 460, 30, "Concrete", folder)
    for sx in (-1, 1):
        b.box(x + sx * 220, y, h + 70, 20, 460, 110, "Sand", folder)
        b.box(x, y + sx * 220, h + 70, 460, 20, 110, "Sand", folder)
    b.box(x, y, h + 260, 520, 520, 20, "Armour", folder)
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(x + sx * 220, y + sy * 220, h + 160, 14, 14, 200, "Steel", folder, solid=False)


HESCO = []  # drawn by one scatter at the end; each line gets one invisible blocking box


def hesco_line(b, ax, ay, bx, by, folder):
    length = math.hypot(bx - ax, by - ay)
    n = max(1, int(length // 200))
    yaw = math.degrees(math.atan2(by - ay, bx - ax))
    for i in range(n):
        t = (i + 0.5) / n
        HESCO.append((ax + (bx - ax) * t, ay + (by - ay) * t, TOP, yaw - 90, 2.0))
    a = b.box((ax + bx) / 2, (ay + by) / 2, 64, length, 120, 128, "Dirt", folder, yaw=yaw)
    a.static_mesh_component.set_visibility(False)
    a.static_mesh_component.set_cast_shadow(False)


# ---------------------------------------------------------------- islands

def clear_old(b):
    """The old backdrop (ground, hills, skyline, trees) and sea are where the new islands go."""
    for a in list(b.actors.get_all_level_actors()):
        top = str(a.get_folder_path()).split("/")[0]
        if isinstance(a, unreal.StaticMeshActor):
            if (top == "Backdrop" and a.get_actor_location().z > -2000) or str(a.get_folder_path()) == "Bay/Sea":
                b.actors.destroy_actor(a)
        elif isinstance(a, unreal.LOScatter) and top == "Backdrop":
            mesh = a.get_editor_property("mesh")
            mountain = mesh and mesh.get_name().startswith("SM_LO_Mountain")
            keep = [t for t in a.get_editor_property("items") if mountain and not inside(t.translation.x, t.translation.y, BOUNDS, 25000)]
            a.set_editor_property("items", keep)


def add_sea(b):
    shore, deep = lo_bay.water_material(), deep_sea()
    y0, y1 = EAST[2] - 500, EAST[3] + 500
    sea(b, -159600, -9600, y0, y1, shore)  # the old coast keeps its shallows and surf
    sea(b, -159600, 160000, -150000, y0, deep)
    sea(b, -159600, 160000, y1, 150000, deep)
    sea(b, -9600, 160000, y0, y1, deep)


def ground(b, outline, mat, folder, hole=HOLE):
    x0, x1, y0, y1, c = outline
    octo_hole(b, x0, x1, y0, y1, c, TOP - 3, 900, "Cliff", folder, hole)
    return x0, x1, y0, y1, c


def add_bridges(b, lots):
    f = F + "/Bridges"
    for y, x0, x1, kind in ((NORTH_Y, WEST[1] - 200, EAST[0] + 300, "bridge"), (SOUTH_Y, WEST[1] - 200, EAST[0] + 300, "causeway")):
        length = x1 - x0
        if kind == "causeway":
            b.box((x0 + x1) / 2, y, -260, length, BRIDGE_W + 900, 500, "Cliff", f)  # rock fill
        b.box((x0 + x1) / 2, y, -30, length, BRIDGE_W, 60, "Concrete", f)
        road(b, x0, y, x1, y, BRIDGE_W - 300, f)
        for s in (-1, 1):
            b.box((x0 + x1) / 2, y + s * (BRIDGE_W / 2 - 20), 55, length, 40, 110, "Concrete", f)
        if kind == "bridge":
            x = x0 + 2000
            while x < x1 - 1000:
                for s in (-1, 1):
                    b.box(x, y + s * 500, -800, 220, 220, 1500, "Concrete", f, shape="Cylinder")
                b.prop("SM_LO_LampDead" if int(x) % 3 else "SM_LO_Lamp", x, y - BRIDGE_W / 2 + 80, 0, 90, f)
                x += 4000
    # Spurs into the fortress gates
    gx = (FORT[0] + FORT[1]) / 2
    for y0, y1 in ((NORTH_Y + BRIDGE_W / 2, FORT[2]), (FORT[3], SOUTH_Y - BRIDGE_W / 2)):
        b.box(gx, (y0 + y1) / 2, -30, 1200, abs(y1 - y0) + 40, 60, "Concrete", f)
        b.box(gx, (y0 + y1) / 2, -400, 1600, abs(y1 - y0), 700, "Cliff", f)
        road(b, gx, y0, gx, y1, 1000, f)
    sign(b, "NORTH BRIDGE", WEST[1] + 400, NORTH_Y - BRIDGE_W / 2 - 300, 420, 0, 120, (240, 230, 200), f)
    sign(b, "SOUTH CAUSEWAY", WEST[1] + 400, SOUTH_Y + BRIDGE_W / 2 + 300, 420, 0, 120, (240, 230, 200), f)


def add_fob(b, rng):
    """Zone A, FOB Bravo: the safe base on the west island."""
    f = F + "/FOB"
    x0, x1, y0, y1, c = ground(b, WEST, "Grass", f)
    octo(b, x0 + 1200, x1 - 1200, y0 + 1200, y1 - 1200, c - 500, TOP, 100, "Grass", f)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    # Ring road and the two bridge roads
    rx0, rx1, ry0, ry1 = cx - 22000, cx + 22000, cy - 26000, cy + 26000
    for ax, ay, bx, by in ((rx0, ry0, rx1, ry0), (rx1, ry0, rx1, ry1), (rx1, ry1, rx0, ry1), (rx0, ry1, rx0, ry0)):
        road(b, ax, ay, bx, by, 1200, f)
    for y in (NORTH_Y, SOUTH_Y):
        road(b, rx1, y, x1, y, 1300, f)
    road(b, cx, ry0, cx, ry1, 1000, f)
    # The compound: HESCO fence with a gate on each side
    kx0, kx1, ky0, ky1 = cx - 11000, cx + 11000, cy - 13000, cy + 13000
    b.box(cx, cy, TOP + 2, kx1 - kx0, ky1 - ky0, 6, "Dirt", f)
    for ax, ay, bx, by in ((kx0, ky0, cx - 800, ky0), (cx + 800, ky0, kx1, ky0), (kx1, ky0, kx1, ky1), (kx1, ky1, cx + 800, ky1), (cx - 800, ky1, kx0, ky1), (kx0, ky1, kx0, ky0)):
        hesco_line(b, ax, ay, bx, by, f)
    for x, y in ((kx0, ky0), (kx1, ky0), (kx0, ky1), (kx1, ky1)):
        tower(b, x, y, f, 700)
    # Barracks rows (north-west)
    for i in range(3):
        for j in range(2):
            x, y = kx0 + 3000 + j * 4200, ky0 + 2600 + i * 2400
            building(b, "SM_LO_IsleBarracks", x, y, 90 if i % 2 else -90, f, "Green")
    b.text("BARRACKS", kx0 + 5100, ky0 + 1500, 600, 90, 110, (220, 230, 210), f)
    # Armory (north-east): concrete bunker with a blue door
    ax, ay = kx1 - 4500, ky0 + 4500
    b.box(ax, ay, 260, 5000, 4000, 520, "Concrete", f)
    b.box(ax, ay, 540, 5300, 4300, 60, "Armour", f)
    b.box(ax - 2502, ay, 170, 4, 600, 340, "Blue", f, solid=False)
    for s in (-1, 1):
        b.prop("SM_LO_Sandbags", ax - 2800, ay + s * 700, 0, 90, f)
    b.text("ARMORY", ax - 2520, ay, 600, 180, 140, (130, 200, 255), f)
    # Trader (middle): open market stalls under a canopy
    tx, ty = cx, cy - 2500
    b.box(tx, ty, 420, 4200, 2600, 30, "ClothTeal", f, solid=False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(tx + sx * 2000, ty + sy * 1200, 210, 30, 30, 420, "Steel", f)
    for i in range(4):
        b.prop("SM_LO_Stall", tx - 1500 + i * 1000, ty, 0, 0, f)
    b.text("TRADER", tx, ty - 1350, 470, -90, 140, (255, 210, 130), f)
    # Mission terminal: a command post with a lit screen
    mx, my = cx, cy + 3000
    b.box(mx, my, 200, 2400, 1600, 400, "Siding", f)
    b.box(mx, my, 420, 2600, 1800, 40, "Roof", f)
    b.box(mx, my - 802, 220, 1400, 4, 160, "GlowBlue", f, solid=False)
    b.prop("SM_LO_Flag", mx + 1500, my - 900, 0, 0, f)
    b.text("MISSION TERMINAL", mx, my - 830, 450, -90, 110, (130, 220, 255), f)
    # Vehicle depot (south): open sheds with vehicles
    vx, vy = cx, ky1 - 4500
    for i in range(3):
        x = vx - 6000 + i * 6000
        b.box(x, vy + 1500, 300, 5200, 200, 600, "Roof", f)
        b.box(x, vy, 620, 5600, 3400, 40, "Roof", f)
        for sx in (-1, 1):
            b.box(x + sx * 2600, vy - 1500, 300, 40, 40, 600, "Steel", f)
        b.prop("SM_LO_Bulwark" if i != 1 else "SM_LO_Hauler", x, vy, 0, 90, f)
    b.box(vx, vy - 2600, TOP + 3, 18000, 1400, 6, "Concrete", f)
    b.text("VEHICLE DEPOT", vx, vy - 1900, 700, -90, 150, (240, 220, 170), f)
    b.prop("SM_LO_WaterTower", kx1 - 2500, cy - 4200, 0, 0, f)
    # Tents (west), stacked supply containers (east), a helipad outside the wire
    for i in range(4):
        for j in range(3):
            b.prop("SM_LO_Gable", kx0 + 2500 + i * 1500, cy + j * 1300, 0, 0, f, scale=(5.0, 8.0, 2.6), world=("Sand", "Green")[(i + j) % 2])
    for i in range(3):
        for j in range(4):
            for k in range(1 + (i + j) % 2):
                b.container(kx1 - 4200 + i * 1000, cy - 1200 + j * 1100, ("FreightTeal", "FreightOchre", "Rust")[(i + j + k) % 3], yaw=0, level=k)
    hx, hy = cx + 15500, cy
    b.box(hx, hy, TOP + 4, 3000, 3000, 8, "Concrete", f, shape="Cylinder")
    for ddx in (-500, 500):
        b.box(hx + ddx, hy, TOP + 9, 180, 1300, 2, "Paint", f, solid=False)
    b.box(hx, hy, TOP + 9, 900, 180, 2, "Paint", f, solid=False)
    for k in range(8):
        a = k * 45
        b.prop("SM_LO_Sandbags", hx + math.cos(math.radians(a)) * 1900, hy + math.sin(math.radians(a)) * 1900, 0, a + 90, f)
    b.prop("SM_LO_Generator", ax + 2800, ay + 1500, 0, 0, f)
    b.text("FOB BRAVO", cx, ky0 - 200, 650, -90, 260, (255, 235, 170), f)
    # Trees outside the compound
    trees = {"SM_LO_Oak": [], "SM_LO_OakSmall": [], "SM_LO_PineA": [], "SM_LO_PineB": []}
    tries = 0
    while sum(len(v) for v in trees.values()) < 900 and tries < 12000:
        tries += 1
        x, y = rng.uniform(x0 + 2500, x1 - 2500), rng.uniform(y0 + 2500, y1 - 2500)
        if inside(x, y, (kx0, kx1, ky0, ky1), 1200) or any(abs(y - ry) < 1200 for ry in (NORTH_Y, SOUTH_Y)) and x > rx1 - 600:
            continue
        if any(abs(v - r) < 1100 for v, r in ((x, rx0), (x, rx1), (y, ry0), (y, ry1))) and inside(x, y, (rx0, rx1, ry0, ry1), 700):
            continue
        if abs(x - cx) < 900 and inside(x, y, (rx0, rx1, ry0, ry1)):
            continue
        if not in_octo(x, y, WEST, 2500):
            continue
        if math.hypot(x - hx, y - hy) < 2600:
            continue
        trees[rng.choice(sorted(trees))].append((x, y, TOP, rng.uniform(0, 360), rng.uniform(1.3, 2.3)))
    for name, items in trees.items():
        b.scatter(name, items, None, 0, f)
    grass = []
    for i in range(2400):
        x, y = rng.uniform(x0 + 2000, x1 - 2000), rng.uniform(y0 + 2000, y1 - 2000)
        if in_octo(x, y, WEST, 2000) and not inside(x, y, (kx0, kx1, ky0, ky1), 300) and min(abs(x - rx0), abs(x - rx1), abs(y - ry0), abs(y - ry1), abs(x - cx)) > 800:
            grass.append((x, y, TOP, rng.uniform(0, 360), rng.uniform(1.4, 2.6)))
    b.scatter("SM_LO_Grass", grass, None, 9000, f)
    v = b.spawn(unreal.LOZoneVolume, cx, cy, 1000, 0, "Gameplay/Zones", "Zone_FOB")
    v.set_editor_property("zone_id", "LivingCore")
    v.get_editor_property("box").set_box_extent(unreal.Vector((x1 - x0) / 2, (y1 - y0) / 2, 3000))
    coast_walls(b, WEST, [(x1, NORTH_Y, BRIDGE_W), (x1, SOUTH_Y, BRIDGE_W)])


def add_fortress(b, rng):
    """Zone E, Command Key: walled octagon, four watchtowers, the BLUEFOR tower, piers to the south."""
    f = F + "/Fortress"
    x0, x1, y0, y1, c = ground(b, FORT, "Concrete", f, BUNKER)
    octo_hole(b, x0 + 800, x1 - 800, y0 + 800, y1 - 800, c - 300, TOP, 100, "Ruin", f, BUNKER)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    # Walls on an inset octagon, gates north and south
    wx0, wx1, wy0, wy1, wc = x0 + 1800, x1 - 1800, y0 + 1800, y1 - 1800, c - 700
    pts = octo_points(wx0, wx1, wy0, wy1, wc)
    gates = [(cx, wy0, 900), (cx, wy1, 900)]
    for i in range(len(pts)):
        (ax, ay), (bx, by) = pts[i], pts[(i + 1) % len(pts)]
        wall_line(b, ax, ay, bx, by, 900, 300, "Concrete", f, gates, piece=2400)
        wall_line(b, ax, ay, bx, by, 60, 420, "Armour", f, gates, piece=2400, base=900)
    for x, y in ((wx0 + wc / 2, wy0 + wc / 2), (wx1 - wc / 2, wy0 + wc / 2), (wx0 + wc / 2, wy1 - wc / 2), (wx1 - wc / 2, wy1 - wc / 2)):
        tower(b, x, y, f, 1300)
    for gy, s in ((wy0, -1), (wy1, 1)):
        for gx in (cx - 1000, cx + 1000):
            b.box(gx, gy, 600, 500, 500, 1200, "Concrete", f)
        b.box(cx, gy, 1150, 2500, 500, 120, "Concrete", f)
        b.prop("SM_LO_Barrier", cx - 250, gy + s * 900, 0, 0, f)
        b.prop("SM_LO_Roadblock", cx + 300, gy + s * 1400, 0, 0, f)
    road(b, cx, wy0 - 800, cx, wy1 + 800, 1000, f)
    road(b, wx0 + 1500, cy, wx1 - 1500, cy, 900, f)
    # BLUEFOR tower: the tall landmark, seen from every island
    b.box(cx, cy, 1200, 2400, 2400, 2400, "Concrete", f)
    b.box(cx, cy, 3400, 1500, 1500, 2000, "Armour", f)
    for i in range(6):
        b.box(cx, cy, 2600 + i * 330, 1510, 1510, 70, "Char", f, solid=False)
    b.box(cx, cy, 4460, 1900, 1900, 120, "Concrete", f)
    b.box(cx, cy, 5400, 40, 40, 1800, "Steel", f, shape="Cylinder")
    b.box(cx + 400, cy, 4800, 400, 400, 600, "White", f, shape="Sphere")
    b.box(cx, cy, 6300, 80, 80, 80, "GlowGold", f, shape="Sphere", solid=False)
    b.point(cx, cy, 6300, (1.0, 0.6, 0.2), 20000, 3000, f)
    b.box(cx, cy - 1202, 300, 900, 4, 600, "GoldMetal", f, solid=False)
    b.text("BLUEFOR COMMAND", cx, cy - 1230, 700, -90, 160, (255, 205, 110), f)
    # Yard: HESCO, sandbags, containers, a helipad
    for gx, gy in ((wx0 + 3500, cy - 6000), (wx1 - 3500, cy - 6000), (wx0 + 3500, cy + 6000), (wx1 - 3500, cy + 6000)):
        for k in range(3):
            b.container(gx + rng.uniform(-300, 300), gy + k * 300, rng.choice(("FreightTeal", "FreightOchre", "Rust")), yaw=90, level=0)
    for gx in (cx - 4200, cx + 4200):
        hesco_line(b, gx, cy - 3000, gx, cy + 3000, f)
    hx, hy = cx, cy + 9500
    b.box(hx, hy, TOP + 4, 2600, 2600, 8, "Concrete", f, shape="Cylinder")
    for dx, sy in ((-500, 1200), (500, 1200)):
        b.box(hx + dx, hy, TOP + 9, 160, sy, 2, "Paint", f, solid=False)
    b.box(hx, hy, TOP + 9, 900, 160, 2, "Paint", f, solid=False)
    for x in (cx - 2500, cx + 2500):
        for y in (cy - 2500, cy + 2500):
            b.prop("SM_LO_Sandbags", x, y, 0, 45, f)
    # Piers to the south
    for px in (x0 + 5000, x1 - 5000):
        for i in range(6):
            b.prop("SM_LO_Pier", px, y1 + 200 + i * 400, -10, 90, f)
    b.text("COMMAND KEY", cx, wy0 - 400, 900, 90, 220, (255, 200, 120), f)
    add_bunker(b)
    # The yard: sheds with crates, kept off the roads, the tower, the helipad and the bunker
    lots = Lots()
    lots.taken = [(cx - 600, cx + 600, wy0, wy1), (wx0, wx1, cy - 550, cy + 550), (cx - 1600, cx + 1600, cy - 1600, cy + 1600),
                  (cx - 1600, cx + 1600, cy + 7900, cy + 11100), (cx - 4500, cx + 4500, cy - 3200, cy + 3200),
                  (BUNKER[0] - 300, BUNKER[1] + 1500, BUNKER[2] - 300, BUNKER[3] + 300)]
    for gx, gy in ((wx0 + 3500, cy - 6000), (wx1 - 3500, cy - 6000), (wx0 + 3500, cy + 6000), (wx1 - 3500, cy + 6000)):
        lots.take(gx, gy + 300, 1400, 1600)
    lines = [("y", cx, wy0, wy1), ("x", cy, wx0, wx1)]
    inner = (wx0, wx1, wy0, wy1, wc)

    def yard_ok(x, y):
        return in_octo(x, y, inner, 900)

    def shed_pick(g):
        loot = (("BunkerCache", "SM_LO_Crate") if g.random() < 0.6 else ("MilitaryPost", "SM_LO_GunRack")) if g.random() < 0.5 else None
        return "SM_LO_IsleShed", g.choice(("Siding", "Green", "Rust", "Armour")), loot
    fill(b, lots, lines, (wx0 + 900, wx1 - 900, wy0 + 900, wy1 - 900), 1500, shed_pick, f + "/Yard", rng, 0.42, yard_ok)
    for i in range(160):  # crate stacks and pallets between the sheds
        x, y = rng.uniform(wx0 + 1000, wx1 - 1000), rng.uniform(wy0 + 1000, wy1 - 1000)
        if yard_ok(x, y) and lots.free(x, y, 260, 260, 60):
            lots.take(x, y, 260, 260)
            yaw = rng.choice((0, 90)) + rng.uniform(-8, 8)
            b.prop("SM_LO_Pallet", x, y, 0, yaw, f + "/Yard")
            for k in range(rng.randrange(1, 4)):
                b.prop(rng.choice(("SM_LO_Crate", "SM_LO_Crate", "SM_LO_Barrel")), x + rng.uniform(-30, 30), y + rng.uniform(-30, 30), 15 + k * 73, yaw + rng.uniform(-10, 10), f + "/Yard")
    coast_walls(b, FORT, [(cx, y0, 1500), (cx, y1, 1500), (x0 + 5000, y1, 600), (x1 - 5000, y1, 600)])


def steps(b, x, y_c, start, sgn, z, n, rise, tread, width, mat, folder):
    """n steps up from z, starting at x = start and going sgn along X, centred on y_c."""
    for k in range(n):
        a = start + sgn * (tread * k + tread / 2)
        top = z + rise * (k + 1)
        b.box(a, y_c, top - (rise + 4) / 2, tread + 1, width, rise + 4, mat, folder)


def add_bunker(b):
    """Under the fortress yard: two stair huts, a corridor, four rooms. Doorways wait for key doors."""
    f = F + "/Bunker"
    X0, X1, Y0, Y1 = BUNKER
    FZ, CZ, W = BUNKER_FLOOR, BUNKER_CEIL, 60
    b.box((X0 + X1) / 2, (Y0 + Y1) / 2, FZ - 10, X1 - X0, Y1 - Y0, 20, "Concrete", f)
    for x, y, sx, sy in (((X0 + X1) / 2, Y0 + W / 2, X1 - X0, W), ((X0 + X1) / 2, Y1 - W / 2, X1 - X0, W), (X0 + W / 2, (Y0 + Y1) / 2, W, Y1 - Y0), (X1 - W / 2, (Y0 + Y1) / 2, W, Y1 - Y0)):
        b.box(x, y, (FZ - 20 + TOP) / 2, sx, sy, TOP - FZ + 20, "Concrete", f)
    # Two stairs in the corridor lane, one at each end, rising to the yard
    lane0, lane1 = Y0 + W, Y0 + W + 240
    run, n = 900.0, 30
    rise = (TOP - FZ) / n
    for start, sgn in ((X0 + W + 150 + run, -1), (X1 - W - 150 - run, 1)):
        steps(b, 0, (lane0 + lane1) / 2, start, sgn, FZ, n, rise, run / n, lane1 - lane0, "Concrete", f)
    # Roof: the yard surface, open over the two stair runs
    openings = ((X0 + W + 150, X0 + W + 150 + run), (X1 - W - 150 - run, X1 - W - 150))
    roof = (CZ + TOP) / 2
    b.box((X0 + X1) / 2, (lane1 + Y1 - W) / 2, roof, X1 - X0 - 2 * W, Y1 - W - lane1, TOP - CZ, "Ruin", f)
    cuts = sorted([X0 + W, X1 - W] + [v for o in openings for v in o])
    for a0, a1 in zip(cuts, cuts[1:]):
        if not any(o[0] <= (a0 + a1) / 2 <= o[1] for o in openings) and a1 - a0 > 1:
            b.box((a0 + a1) / 2, (lane0 + lane1) / 2, roof, a1 - a0, lane1 - lane0, TOP - CZ, "Ruin", f)
    # Huts over the stairs, open at the top of each flight
    for (o0, o1), sgn in zip(openings, (-1, 1)):
        hy0, hy1 = Y0 + W / 2, lane1 + 20
        far = o1 if sgn < 0 else o0  # the bottom end of the flight: closed
        b.box((o0 + o1) / 2, hy1 + 20, TOP + 125, o1 - o0 + 80, 40, 250, "Concrete", f)
        b.box(far + (20 if sgn < 0 else -20), (hy0 + hy1) / 2, TOP + 125, 40, hy1 - hy0 + 40, 250, "Concrete", f)
        b.box((o0 + o1) / 2, Y0 + W / 2, TOP + 125, o1 - o0 + 80, W, 250, "Concrete", f)
        b.box((o0 + o1) / 2, (hy0 + hy1) / 2 + 10, TOP + 262, o1 - o0 + 140, hy1 - hy0 + 120, 24, "Armour", f)
        open_x = o0 - 60 if sgn < 0 else o1 + 60
        b.text("BUNKER", open_x + (-8 if sgn < 0 else 8), (hy0 + hy1) / 2, TOP + 180, 180 if sgn < 0 else 0, 50, (255, 210, 130), f)
    # Corridor wall with a doorway into each room, and the room walls
    wall_y = Y0 + 700
    xs = [X0 + W + i * (X1 - X0 - 2 * W) / len(BUNKER_ROOMS) for i in range(len(BUNKER_ROOMS) + 1)]
    doors = [((xs[i] + xs[i + 1]) / 2 - 80, (xs[i] + xs[i + 1]) / 2 + 80) for i in range(len(BUNKER_ROOMS))]
    cuts = sorted([X0 + W, X1 - W] + [v for d in doors for v in d])
    for a0, a1 in zip(cuts, cuts[1:]):
        mid = (a0 + a1) / 2
        inside_door = any(d0 <= mid <= d1 for d0, d1 in doors)
        z0 = FZ + 230 if inside_door else FZ
        b.box(mid, wall_y, (z0 + CZ) / 2, a1 - a0, 30, CZ - z0, "Concrete", f)
    for x in xs[1:-1]:
        b.box(x, (wall_y + Y1 - W) / 2, (FZ + CZ) / 2, 30, Y1 - W - wall_y, CZ - FZ, "Concrete", f)
    for i, (label, tier, glow, loot) in enumerate(BUNKER_ROOMS):
        mx = (xs[i] + xs[i + 1]) / 2
        b.box(mx, wall_y - 18, FZ + 245, 170, 6, 14, glow, f, solid=False)  # the key colour this door will want
        b.text(label, mx, wall_y - 20, FZ + 262, -90, 34, (240, 230, 210), f)
        for k, (objective, art) in enumerate(loot):
            target(b, "Bunker{}{}_{}".format(tier, k + 1, label.title()), objective, art, mx + (-420 if k == 0 else 420), Y1 - W - 90, FZ, -90)
        for k in range(3):
            b.prop("SM_LO_Crate", xs[i] + 140, wall_y + 600 + k * 500, FZ, k * 17, f)
        b.prop("SM_LO_Pallet", xs[i + 1] - 160, wall_y + 900, FZ, 90, f)
        for k in range(3):
            ly = wall_y + (Y1 - W - wall_y) * (k + 0.5) / 3
            b.box(mx, ly, CZ - 4, 80, 80, 6, "GlowLamp", f, solid=False)
            b.point(mx, ly, CZ - 40, (1.0, 0.82, 0.6), 4000, 1500, f)
    for i in range(5):
        x = X0 + 800 + i * (X1 - X0 - 1600) / 4
        b.box(x, (Y0 + wall_y) / 2 + 100, CZ - 4, 60, 60, 6, "GlowLamp", f, solid=False)
        b.point(x, (Y0 + wall_y) / 2 + 100, CZ - 40, (1.0, 0.85, 0.65), 2000, 1100, f)


def add_east(b, rng):
    """Zones B, C, D on the east island, around the old slice."""
    f = F + "/East"
    x0, x1, y0, y1, c = ground(b, EAST, "Ruin", f)
    lots = Lots()
    # Zone ground: war-hit north, slum rings, inner city, yards south
    X0, X1, Y0, Y1 = x0, x1 - 1500, y0 + 1500, y1 - 1500
    cc = c - 1000
    plates = (
        ("Ruin", X0, X1, Y0, -16000, (cc, cc, 0, 0)),
        ("Dirt", X0, X1, -16000, -10000, (0, 0, 0, 0)),
        ("Concrete", X0, 32000, -10000, 10000, (0, 0, 0, 0)),
        ("Dirt", 32000, X1, -10000, 10000, (0, 0, 0, 0)),
        ("Dirt", X0, X1, 10000, 16000, (0, 0, 0, 0)),
        ("Dirt", X0, 22000, 16000, Y1, (0, 0, cc, 0)),
        ("Concrete", 22000, X1, 16000, Y1, (0, 0, 0, cc)),
    )
    for mat, a0, a1, b0, b1, cuts in plates:
        octo_hole(b, a0, a1, b0, b1, cuts, TOP, 100, mat, f + "/Ground")
    # Beach on the rest of the west coast (the old beach covers y = -30000..30000)
    run, drop = 2600.0, 330.0
    pitch = math.degrees(math.atan2(drop, run))
    for ya, yb in ((y0 + c, -30000), (30000, y1 - c)):
        b.box(-9250 - run / 2, (ya + yb) / 2, -drop / 2 - 50, math.hypot(run, drop) + 8, yb - ya, 100, "Beach", f + "/Ground", pitch=pitch)
    # Roads
    r = f + "/Roads"
    lines = []
    for ya, yb in ((y0 + c, -4600), (4600, y1 - c)):
        road(b, -8150, ya, -8150, yb, 1100, r)
        lots.road(-8150, ya, -8150, yb, 1100)
        lines.append(("y", -8150, ya, yb))
    for x in (20000, 44000):
        road(b, x, Y0 + 800, x, Y1 - 800, 1400, r)
        lots.road(x, Y0, x, Y1, 1400)
        lines.append(("y", x, Y0, Y1))
    for y, xa in ((-32000, -8150), (-13000, -8150), (0, 18000), (13000, -8150), (32000, -8150)):
        road(b, xa, y, X1 - 800, y, 1300, r)
        lots.road(xa, y, X1, y, 1300)
        lines.append(("x", y, xa, X1))
    for y in (NORTH_Y, SOUTH_Y):
        road(b, x0 + 200, y, -8150, y, 1300, r)
        lots.road(x0 - 2000, y, -6000, y, 1600)
    # Landmark lots first, so the filler blocks go round them
    for x, y, w, d in ((35500, -6000, 4400, 3000), (35500, 6000, 4400, 3000), (10000, 22500, 3400, 4400), (40000, 44500, 5600, 4600),
                       (37000, 27500, 3600, 2400), (47000, 37000, 3600, 2400), (32000, -40000, 7600, 5600), (20000, -16600, 14400, 2200),
                       (X1 - 5000, Y0 + 5000, 3600, 3600)):
        lots.take(x, y, w, d)
    # Zone C inner city (east of the slice): offices and civic blocks along clean streets
    walls = ("Plaster", "HotelCream", "HotelPink", "HotelMint", "Brick", "Concrete", "CleanWhite")
    city = f + "/AdminDistrict"
    def inner(g):
        if g.random() < 0.55:
            loot = ("ShopSafe", "SM_LO_Safe") if g.random() < 0.5 else ("TechShelf", "SM_LO_ShelfTech")
            return g.choice(("SM_LO_IsleOffice3", "SM_LO_IsleOffice5")), g.choice(walls), loot if g.random() < 0.5 else None
        return g.choice(("SM_LO_IsleFlat3", "SM_LO_IsleFlat4")), g.choice(walls), ("FlatStash", "SM_LO_Dresser") if g.random() < 0.45 else None
    fill(b, lots, lines, (18000, 32000, -10000, 10000), 3400, inner, city, rng, 0.95)
    for y in range(-9000, 9500, 1500):
        if abs(y) > 900:
            b.prop("SM_LO_PalmA" if y % 3000 else "SM_LO_PalmB", 20000 - 820, y, 0, y % 360, city)
    # Clinic and police station on the inner city's east edge
    for (px, py), name, wall, glow, words, color in (((35500, -6000), "police", "CleanWhite", "GlowBlue", "POLICE", (120, 180, 255)),
                                                    ((35500, 6000), "clinic", "CleanWhite", "GlowGreen", "CLINIC", (140, 255, 160))):
        lots.take(px, py, 4400, 3000)
        # Front to the west, towards the avenue
        building(b, "SM_LO_IsleOffice3", px, py, 180, city, wall, ("ArmouryLocker", "SM_LO_Locker") if name == "police" else ("PharmacyShelf", "SM_LO_ShelfMeds"), rng)
        b.box(px - 902, py - 700, 330, 4, 900, 120, glow, city, solid=False)
        b.text(words, px - 920, py - 700, 1150, 180, 150, color, city)
        if name == "police":
            for k in range(3):
                b.prop("SM_LO_CarPolice", px - 3000, py - 900 + k * 900, 88, 0, city)
    # Slums: the ring around the inner city
    slum = f + "/Slums"

    def slum_pick(g):
        if g.random() < 0.12:
            return "SM_LO_IsleHouse2", g.choice(("Plaster", "HotelCream", "Brick")), ("FlatStash", "SM_LO_Dresser") if g.random() < 0.4 else None
        return g.choice(("SM_LO_IsleShackA", "SM_LO_IsleShackB")), g.choice(("Plaster", "Brick", "Siding", "Wood", "Rust", "HotelMint")), \
            ("FlatStash", "SM_LO_StashBox") if g.random() < 0.3 else None
    for rect in ((X0 + 1200, X1, -16000, -10000), (32000, X1, -10000, 10000), (X0 + 1200, X1, 10000, 16000), (X0 + 1200, 22000, 16000, Y1)):
        fill(b, lots, lines, rect, 1300, slum_pick, slum, rng, 0.82)
    for i in range(40):
        x, y = rng.uniform(X0 + 2000, X1 - 2000), rng.choice((rng.uniform(-15500, -10500), rng.uniform(10500, 15500)))
        if lots.free(x, y, 600, 300, 50):
            b.prop("SM_LO_Wreck", x, y, 0, rng.uniform(0, 360), slum)
            lots.take(x, y, 600, 300)
    # Zone D logistics yards: warehouses, containers, a gas station, a construction site
    yard = f + "/LogisticsDistrict"
    for i, (x, y) in enumerate(((27000, 20500), (35000, 20500), (51000, 20500), (27000, 27500), (51000, 27500), (27000, 37000), (35000, 37000), (51000, 44000))):
        yaw = facing(lines, x, y)
        w, d = footprint("SM_LO_IsleWarehouse", yaw)
        if lots.free(x, y, w, d, 100):
            lots.take(x, y, w, d)
            building(b, "SM_LO_IsleWarehouse", x, y, yaw, yard, rng.choice(("Siding", "FreightTeal", "Brick")), ("FreightCage", "SM_LO_SupplyCage") if rng.random() < 0.7 else None, rng)
    for gx, gy in ((37000, 27500), (47000, 37000)):
        for i in range(4):
            for j in range(3):
                for k in range(rng.randrange(1, 3)):
                    b.container(gx - 1500 + i * 280 * 3, gy - 900 + j * 700, rng.choice(("FreightTeal", "FreightOchre", "Rust")), yaw=0, level=k)
        lots.take(gx, gy, 3600, 2400)
    gx, gy = 10000, 22500  # gas station
    lots.take(gx, gy, 3400, 2600)
    b.box(gx, gy, 520, 2600, 1600, 40, "CleanWhite", yard)
    b.box(gx, gy, 470, 2620, 1620, 60, "CarRed", yard, solid=False)
    for sx in (-1, 1):
        b.box(gx + sx * 900, gy, 250, 40, 40, 500, "White", yard)
        b.prop("SM_LO_Petrol", gx + sx * 600, gy, 0, 0, yard)
    building(b, "SM_LO_IsleShackB", gx, gy + 1800, -90, yard, "CleanWhite", ("ShopTill", "SM_LO_Till"), rng)
    b.text("FUEL", gx, gy - 820, 520, -90, 140, (255, 120, 90), yard)
    sx0, sy0 = 40000, 44500  # construction site: a steel frame and a crane
    lots.take(sx0, sy0, 5000, 4000)
    for i in range(4):
        for j in range(3):
            b.box(sx0 - 1800 + i * 1200, sy0 - 1200 + j * 1200, 900, 40, 40, 1800, "FreightOchre", yard)
    for lvl in (600, 1200, 1800):
        b.box(sx0, sy0, lvl, 3700, 2500, 30, "Concrete", yard, solid=lvl == 600)
    b.box(sx0 + 2600, sy0, 1800, 120, 120, 3600, "FreightOchre", yard)
    b.box(sx0 + 1600, sy0, 3600, 3600, 100, 100, "FreightOchre", yard)
    hesco_line(b, sx0 - 2600, sy0 + 2100, sx0 + 2600, sy0 + 2100, yard)
    # Zone B research district: the war has been through here
    war = f + "/ResearchDistrict"
    dx, dy = 32000, -40000  # data center
    lots.take(dx, dy, 7200, 5200)
    # A warehouse shell turned to face the avenue, white, with server rows inside (purple key later)
    building(b, "SM_LO_IsleWarehouse", dx, dy, 180, war, "CleanWhite")
    for i in range(4):
        b.box(dx - 1200 + i * 800, dy, 870 + 120, 600, 600, 240, "CarWhite", war)
    for i, sy in enumerate((-1800, -600, 600, 1800)):
        target(b, "DataServer{}".format(i + 1), "OfficeServer", "SM_LO_ServerRack", dx + 700, dy + sy, kit.FLOOR, 180)
        b.prop("SM_LO_ServerRack", dx + 300, dy + sy, kit.FLOOR, 0, war)
    for i in range(6):
        b.box(dx - 1832, dy - 1800 + i * 720, 300, 4, 120, 500, "GlowPurple", war, solid=False)
    b.prop("SM_LO_Generator", dx - 3900, dy + 1600, 0, 0, war)
    b.prop("SM_LO_Generator", dx - 3900, dy + 2300, 0, 0, war)
    b.text("DATA CENTER", dx - 1840, dy + 900, 900, 180, 160, (200, 150, 255), war)
    kx, ky = 20000, -16600  # checkpoint into the war zone on the main avenue
    for s in (-1, 1):
        tower(b, kx + s * 1500, ky, war, 800)
        b.prop("SM_LO_Barrier", kx + s * 350, ky + 300, 0, 0, war)
        hesco_line(b, kx + s * 2200, ky, kx + s * 7000, ky, war)
    b.box(kx - 700, ky + 700, 160, 500, 500, 320, "Armour", war)
    b.text("CHECKPOINT", kx, ky + 60, 1060, -90, 130, (200, 150, 255), war)
    for i in range(6):
        b.prop("SM_LO_Sandbags", kx - 1000 + i * 400, ky - 700, 0, 0, war)
    def war_pick(g):
        loot = (("MilitaryPost", "SM_LO_GunRack") if g.random() < 0.5 else ("FlatStash", "SM_LO_Dresser")) if g.random() < 0.4 else None
        if g.random() < 0.7:
            return g.choice(("SM_LO_IsleRuin3", "SM_LO_IsleRuin4")), g.choice(("Ruin", "Concrete", "Brick")), loot
        return g.choice(("SM_LO_IsleFlat2", "SM_LO_IsleFlat3")), g.choice(("Concrete", "Plaster", "Brick")), loot
    fill(b, lots, lines, (X0 + 1200, X1, Y0, -16500), 3000, war_pick, war, rng, 0.62)
    for i in range(90):  # rubble and scorch round the ruins
        x, y = rng.uniform(X0 + 2000, X1 - 2000), rng.uniform(Y0 + 2000, -17500)
        if lots.free(x, y, 300, 300, 0):
            b.prop("SM_LO_Rubble", x, y, 0, rng.uniform(0, 360), war, scale=rng.uniform(1.4, 2.6), solid=False)
    for i in range(45):
        x, y = rng.uniform(X0 + 2000, X1 - 2000), rng.uniform(Y0 + 2000, -17500)
        if lots.free(x, y, 1400, 1400, 0):
            crater(b, x, y, rng.uniform(350, 650), war)
    for i in range(18):
        x, y = rng.uniform(X0 + 2000, X1 - 2000), rng.uniform(Y0 + 2000, -17500)
        if lots.free(x, y, 600, 300, 50):
            b.wreck(x, y, rng.uniform(0, 360), rng.random() < 0.3)
            lots.take(x, y, 600, 300)
    for i in range(10):
        x, y = rng.uniform(X0 + 3000, X1 - 3000), rng.uniform(Y0 + 3000, -18000)
        if lots.free(x, y, 3000, 400, 0):
            hesco_line(b, x - 1500, y, x + 1500, y, war)
            lots.take(x, y, 3000, 400)
    hx, hy = X1 - 5000, Y0 + 5000  # helipad in the north-east
    b.box(hx, hy, TOP + 4, 3200, 3200, 8, "Concrete", war, shape="Cylinder")
    b.box(hx, hy, TOP + 9, 2800, 2800, 2, "Paint", war, shape="Cylinder", solid=False)
    b.box(hx, hy, TOP + 10, 2500, 2500, 2, "Concrete", war, shape="Cylinder", solid=False)
    for ddx in (-500, 500):
        b.box(hx + ddx, hy, TOP + 12, 180, 1300, 2, "Paint", war, solid=False)
    b.box(hx, hy, TOP + 12, 900, 180, 2, "Paint", war, solid=False)
    # District signs at the main crossings
    for words, x, y, color in (("RESEARCH DISTRICT", 21000, -31000, (200, 150, 255)), ("ADMIN DISTRICT", 21000, -1200, (255, 215, 130)),
                               ("LOGISTICS DISTRICT", 21000, 31000, (130, 220, 255))):
        sign(b, words, x, y, 700, -90, 150, color, f)
    coast_walls(b, EAST, [(x0, NORTH_Y, BRIDGE_W), (x0, SOUTH_Y, BRIDGE_W), (x0, 0, 33000)])


def add_islands(b):
    """Raven's Gate only. Returns False when it is already there."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything):
        return False
    rng = random.Random(1205)
    del HESCO[:]
    GLASS[0] = EAL.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")
    clear_old(b)
    add_sea(b)
    add_east(b, rng)
    add_fortress(b, rng)
    add_fob(b, rng)
    add_bridges(b, None)
    b.scatter("SM_LO_FenceHesco", HESCO, None, 40000, F + "/Hesco")
    b.box(0, 0, -3200, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    log("islands: {} actors".format(len(b.actors.get_all_level_actors())))
    return True
