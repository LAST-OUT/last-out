"""LAST OUT: set dressing for the Raven's Gate island exits (owner's exit layout, 2026-12-05; dressing 2026-12-06).

Runs after lo_islands and lo_hubs and only adds scenery (folder Islands/Dress, tag below). No gameplay actors.

    North Woods   a forest round the exit clearing on the west island, with rocks and a dirt track in.
    Boat Exfil    a wide deck at the tip of Command Key's west pier, pilings, bollards, cargo and a moored boat.
    Convoy Exfil  a convoy pulled up at the south-east corner: box trucks, barriers, sandbags and a gate lane.

Bump TAG to rebuild: the old Islands/Dress actors are removed first. Exit lines stay clear (CLEAR radius).
"""
import math
import random
import unreal

from lo_materials import EAL, log
import lo_islands as isl

TAG = "LO_IsleDress1"
F = "Islands/Dress"
CLEAR = 1300  # nothing solid this close to an exit line's centre
TRUCK = "/Game/VehicleVarietyPack/Meshes/SM_Truck_Box"

# Exit centres after lo_hubs snapped them onto land (checked in the 2026-12-05 shots)
NORTH_WOODS = (-68384, -31616)
BOAT = (-46923, 23585)
CONVOY = (45000, 47500)


class Blocked:
    """What already stands on the ground near a spot, so new props keep off buildings, walls and roads' furniture."""

    def __init__(self, b, centres, reach=12000):
        self.boxes = []
        for a in b.actors.get_all_level_actors():
            if not isinstance(a, unreal.StaticMeshActor) or str(a.get_folder_path()).startswith(F):
                continue
            o, e = a.get_actor_bounds(True)
            if e.x > 6000 or e.y > 6000 or o.z + e.z < 40:  # ground plates, sea and flat paint don't block
                continue
            if not any(abs(o.x - cx) < reach and abs(o.y - cy) < reach for cx, cy in centres):
                continue
            self.boxes.append((o.x - e.x, o.x + e.x, o.y - e.y, o.y + e.y))

    def free(self, x, y, r):
        return not any(x0 - r < x < x1 + r and y0 - r < y < y1 + r for x0, x1, y0, y1 in self.boxes)

    def take(self, x, y, r):
        self.boxes.append((x - r, x + r, y - r, y + r))


def remove_old(b):
    for a in list(b.actors.get_all_level_actors()):
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)


def north_woods(b, rng, blocked):
    """Dense pines and oaks in rings round the clearing, thinning out; a dirt track runs in from the south-west."""
    f = F + "/NorthWoods"
    ex, ey = NORTH_WOODS
    # Track towards FOB Bravo
    tx, ty = -92500, 0  # FOB Bravo compound centre (lo_hubs.FOB_X)
    yaw = math.degrees(math.atan2(ty - ey, tx - ex))
    length = 7000
    mx, my = ex + math.cos(math.radians(yaw)) * length / 2, ey + math.sin(math.radians(yaw)) * length / 2
    b.box(mx, my, isl.TOP + 1, length, 700, 4, "Dirt", f, yaw=yaw, solid=False)
    b.box(ex, ey, isl.TOP + 1.5, 2600, 2600, 4, "Dirt", f, shape="Cylinder", solid=False)

    def on_track(x, y):
        dx, dy = x - ex, y - ey
        along = dx * math.cos(math.radians(yaw)) + dy * math.sin(math.radians(yaw))
        side = -dx * math.sin(math.radians(yaw)) + dy * math.cos(math.radians(yaw))
        return 0 < along < length + 400 and abs(side) < 650

    trees = {"SM_LO_PineA": [], "SM_LO_PineB": [], "SM_LO_Oak": [], "SM_LO_OakSmall": []}
    weights = ("SM_LO_PineA", "SM_LO_PineA", "SM_LO_PineB", "SM_LO_PineB", "SM_LO_Oak", "SM_LO_OakSmall")
    placed = []
    tries = 0
    while len(placed) < 520 and tries < 20000:
        tries += 1
        r = CLEAR + 300 + rng.random() ** 1.6 * 9000  # denser near the clearing
        a = rng.uniform(0, 2 * math.pi)
        x, y = ex + math.cos(a) * r, ey + math.sin(a) * r
        if not isl.in_octo(x, y, isl.WEST, 700) or on_track(x, y) or not blocked.free(x, y, 250):
            continue
        if any((x - px) ** 2 + (y - py) ** 2 < 330 ** 2 for px, py in placed[-200:]):
            continue
        placed.append((x, y))
        trees[rng.choice(weights)].append((x, y, isl.TOP, rng.uniform(0, 360), rng.uniform(1.5, 2.6)))
    for name, items in trees.items():
        b.scatter(name, items, None, 0, f)
    # Blocking trunks for the nearest ring, so the woods are cover and not just looks
    for x, y in placed:
        if math.hypot(x - ex, y - ey) < 5000:
            b.box(x, y, 300, 60, 60, 600, "Dirt", f + "/Trunks", shape="Cylinder").static_mesh_component.set_visibility(False)
    rocks = []
    for i in range(45):
        r, a = rng.uniform(CLEAR + 200, 7000), rng.uniform(0, 2 * math.pi)
        x, y = ex + math.cos(a) * r, ey + math.sin(a) * r
        if isl.in_octo(x, y, isl.WEST, 700) and not on_track(x, y) and blocked.free(x, y, 200):
            b.prop(rng.choice(("SM_LO_RockA", "SM_LO_RockB", "SM_LO_RockC")), x, y, isl.TOP, rng.uniform(0, 360), f, scale=rng.uniform(0.8, 1.8))
    for i in range(10):
        r, a = rng.uniform(CLEAR + 400, 5000), rng.uniform(0, 2 * math.pi)
        x, y = ex + math.cos(a) * r, ey + math.sin(a) * r
        if isl.in_octo(x, y, isl.WEST, 700) and not on_track(x, y) and blocked.free(x, y, 200):
            b.prop("SM_LO_DeadTree", x, y, isl.TOP, rng.uniform(0, 360), f, scale=rng.uniform(1.0, 1.5))
    grass = []
    for i in range(900):
        r, a = rng.uniform(300, 9000), rng.uniform(0, 2 * math.pi)
        x, y = ex + math.cos(a) * r, ey + math.sin(a) * r
        if isl.in_octo(x, y, isl.WEST, 500):
            grass.append((x, y, isl.TOP, rng.uniform(0, 360), rng.uniform(1.4, 2.6)))
    b.scatter("SM_LO_Grass", grass, None, 9000, f)
    return len(placed)


def boat_exfil(b, rng):
    """A landing deck at the pier tip, wide enough for the exit pad, with a boat tied up on its east side."""
    f = F + "/BoatExfil"
    px = -47000                      # the west pier (lo_islands: x0 + 5000)
    tip = isl.FORT[3] + 200 + 5 * 400 + 200  # far end of the last pier plank
    dx0, dx1, dy0, dy1 = px - 1000, px + 1000, tip - 100, tip + 1500
    cx, cy = (dx0 + dx1) / 2, (dy0 + dy1) / 2
    top = -10                        # same walking height as the pier planks
    b.box(cx, cy, top - 10, dx1 - dx0, dy1 - dy0, 20, "WarmWood", f)
    for x in range(int(dx0) + 100, int(dx1), 300):  # plank seams
        b.box(x, cy, top + 0.5, 12, dy1 - dy0 - 40, 1, "Char", f, solid=False)
    for x in (dx0 + 60, dx1 - 60):
        for y in range(int(dy0) + 150, int(dy1), 450):
            b.box(x, y, top - 160, 70, 70, 320, "Rust", f, shape="Cylinder")  # pilings down into the sea
    for x, y in ((dx0 + 120, dy1 - 120), (dx1 - 120, dy1 - 120), (dx1 - 120, dy0 + 500), (dx0 + 120, dy0 + 500)):
        b.box(x, y, top + 35, 50, 50, 70, "Steel", f, shape="Cylinder")  # bollards
    # Low rails on the long sides; the far end stays open to the boat ramp
    for x in (dx0 + 15, dx1 - 15):
        b.box(x, cy, top + 55, 20, dy1 - dy0 - 300, 10, "Steel", f, solid=False)
        b.box(x, cy, top + 50, 30, dy1 - dy0 - 300, 100, "Steel", f).static_mesh_component.set_visibility(False)
        for y in range(int(dy0) + 200, int(dy1) - 150, 300):
            b.box(x, y, top + 28, 12, 12, 56, "Steel", f, solid=False)
    # Cargo at the sea end, clear of the exit pad at the land end
    for x, y, yaw in ((dx0 + 250, dy1 - 260, 8), (dx0 + 250, dy1 - 560, -4), (dx1 - 250, dy1 - 300, 15)):
        b.prop("SM_LO_Pallet", x, y, top, yaw, f)
        b.prop("SM_LO_Crate", x, y, top + 15, yaw, f)
    b.prop("SM_LO_Barrel", dx1 - 230, dy1 - 650, top, 0, f)
    # A patrol boat moored off the east side: hull, cabin, rails, a light on the mast
    bx, by = dx1 + 420, cy + 100
    b.box(bx, by, -80, 520, 1500, 120, "Armour", f)
    b.box(bx, by + 800, -80, 360, 220, 110, "Armour", f, yaw=0, pitch=0)
    b.box(bx, by, -15, 500, 1450, 12, "Concrete", f, solid=False)
    b.box(bx, by - 200, 80, 380, 500, 180, "White", f)
    b.box(bx, by - 200, 110, 390, 300, 50, "ShopGlass", f, solid=False)
    b.box(bx, by - 200, 300, 16, 16, 260, "Steel", f, shape="Cylinder", solid=False)
    b.box(bx, by - 200, 440, 30, 30, 30, "GlowGreen", f, shape="Sphere", solid=False)
    b.text("EXFIL", bx + 262, by + 300, 0, 0, 70, (255, 235, 170), f)
    return 1


def convoy_exfil(b, rng, blocked):
    """Three box trucks and an escort pulled up behind a barrier lane that runs out to the exit."""
    f = F + "/ConvoyExfil"
    ex, ey = CONVOY
    truck = EAL.load_asset(TRUCK)
    placed = 0
    # Lane: barriers either side of the exit, running inland (-Y)
    for s in (-1, 1):
        for k in range(5):
            x, y = ex + s * 900, ey - 1800 + k * 450
            if blocked.free(x, y, 60):
                b.prop("SM_LO_Barrier", x, y, 0, 90, f)
    # Trucks nose to tail west of the lane, and one east of it
    for x, y, yaw in ((ex - 2600, ey - 600, 0), (ex - 4600, ey - 600, 0), (ex - 6600, ey - 600, 0), (ex + 2800, ey - 700, 180)):
        if not blocked.free(x, y, 500):
            continue
        blocked.take(x, y, 500)
        if truck:
            a = b.spawn(unreal.StaticMeshActor, x, y, 0, yaw, f, "ConvoyTruck")
            a.static_mesh_component.set_static_mesh(truck)
        else:
            b.box(x, y, 160, 900, 260, 320, "Green", f, yaw=yaw)
        placed += 1
    for x, y in ((ex - 1500, ey - 2400), (ex + 1500, ey - 2400)):
        if blocked.free(x, y, 200):
            b.prop("SM_LO_Sandbags", x, y, 0, 0, f)
    for x, y, yaw in ((ex - 1600, ey + 300, 90), (ex + 1700, ey + 400, 90)):
        if blocked.free(x, y, 200):
            b.prop("SM_LO_Roadblock", x, y, 0, yaw, f)
    for x, y in ((ex - 3600, ey + 700), (ex + 3600, ey + 500)):
        if blocked.free(x, y, 700):
            b.container(x, y, rng.choice(("FreightTeal", "FreightOchre", "Rust")), yaw=0)
    # Floodlight mast over the lane
    b.box(ex - 1100, ey - 2000, 450, 30, 30, 900, "Steel", f, shape="Cylinder")
    b.box(ex - 1050, ey - 2000, 900, 160, 60, 60, "White", f, solid=False)
    b.point(ex - 900, ey - 2000, 880, (1.0, 0.92, 0.75), 3000, 2500, f)
    return placed


def add_dress(b):
    """After lo_islands and lo_hubs. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    remove_old(b)
    rng = random.Random(1206)
    blocked = Blocked(b, (NORTH_WOODS, BOAT, CONVOY))
    trees = north_woods(b, rng, blocked)
    boat_exfil(b, rng)
    trucks = convoy_exfil(b, rng, blocked)
    b.box(0, 0, -3220, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("isle dress: {} trees at North Woods, boat deck, {} convoy trucks".format(trees, trucks))
    return True
