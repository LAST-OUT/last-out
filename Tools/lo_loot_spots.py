"""LAST OUT: shelves, counters and containers to loot in every walk-in building on the Raven's Gate islands.

Owner, 2026-12-05: players walk into a store front and loot its shelves and containers; every POI and loot room gets
the interaction prompt. Runs after lo_islands.add_islands and lo_isle_loot.add_loot and only adds to them (tag
LO_LootSpots1). Each SM_LO_Isle* building gets a few ALOSupplyTarget spots on every usable floor, along its side and
back walls, never on the front (door) wall or the stairs. Nothing new in the data: only existing open objectives
(no keys), so the loot tables and values stay in build_content / lo_downtown / lo_loot.

Skipped: any spot within SPACING of another interactable on the same floor (lo_islands and lo_isle_loot spots,
doors, terminals), and any building with a key door inside it (key rooms belong to lo_isle_loot / UI_INVENTORY).
"""
import math
import random

import unreal

from lo_materials import EAL, log
import lo_islands as isl
import lo_isle_kit as kit

TAG = "LO_LootSpots3"
OLD_TAGS = ("LO_LootSpots1", "LO_LootSpots2")
F = "Gameplay/LootSpots"
ART = "/Game/LastOut/Meshes/"
SPACING = 260       # cm between two interactables on one floor (E picks whatever the player faces most)
WALL = 60           # spot centre from the inside of the wall
STAIR_X = 2 * kit.LANE + 60   # stairs take this much from the back wall ...
STAIR_Y0 = 150                 # ... between these distances from the -Y wall
STAIR_Y1 = 200 + kit.RUN + 120

# (objective, art). Every objective here is an open spot (no key) that already has a loot table.
TILL = ("ShopTill", "SM_LO_Till")
BOTTLES = ("LiquorShelf", "SM_LO_ShelfBottles")
MEDS = ("PharmacyShelf", "SM_LO_ShelfMeds")
TECH = ("TechShelf", "SM_LO_ShelfTech")
DRESSER = ("FlatStash", "SM_LO_Dresser")
DESK = ("FlatStash", "SM_LO_DeskPod")
STASH = ("FlatStash", "SM_LO_StashBox")
CRATE = ("FuelDepot", "SM_LO_Crate")
CAGE = ("FreightCage", "SM_LO_SupplyCage")
LOCKER = ("FreightCage", "SM_LO_Locker")
RACK = ("GridStore", "SM_LO_StorageRack")
GUNS = ("MilitaryPost", "SM_LO_GunRack")

# Ground floor store fronts; a building gets one of these, or homes, by its seed.
SHOPS = {
    "liquor": [TILL, BOTTLES, BOTTLES, STASH],
    "pharmacy": [TILL, MEDS, MEDS, BOTTLES],
    "tech": [TILL, TECH, TECH, MEDS],
}


def plan(kind, floors, rng):
    """What goes on each floor: a list per floor of (objective, art)."""
    if kind == "office":
        shop = rng.choice(sorted(SHOPS))
        return [SHOPS[shop]] + [[DESK, DESK, TECH] for _ in range(floors - 1)]
    if kind == "flat":
        ground = SHOPS[rng.choice(sorted(SHOPS))] if rng.random() < 0.5 else [DRESSER, STASH]
        return [ground] + [[DRESSER, STASH] for _ in range(floors - 1)]
    if kind == "ruin":
        # The top storey is open to the sky; nothing there.
        return [[STASH, CRATE] for _ in range(max(1, floors - 1))]
    if kind == "shack":
        return [[DRESSER, CRATE]]
    if kind == "shed":
        return [[CRATE]]
    if kind == "barracks":
        return [[GUNS, LOCKER, LOCKER, DRESSER]]
    if kind == "warehouse":
        return [[RACK, CAGE, CAGE, CRATE, CRATE]]
    return []


def candidates(name):
    """Wall spots in building space (x, y, yaw facing into the room), spread round the room: +Y wall, back, -Y wall."""
    w, d = kit.size(name)
    kind = kit.BUILDINGS[name][4]
    x0, x1, y0, y1 = -w / 2 + kit.T, w / 2 - kit.T, -d / 2 + kit.T, d / 2 - kit.T
    stairs = kind not in ("shack", "shed", "barracks", "warehouse")
    back = x0 + (600 if kind == "warehouse" else 0)   # the warehouse's loading platform runs along its back wall
    out = []
    x = x1 - 200
    while x > back + 150:
        out.append((x, y1 - WALL, -90))
        x -= SPACING
    if kind != "warehouse":
        y = y1 - 200
        low = y0 + (STAIR_Y1 if stairs else 150)
        while y > low:
            out.append((x0 + WALL, y, 0))
            y -= SPACING
    x = x1 - 200
    low = x0 + (STAIR_X if stairs else 0) + 150
    while x > max(low, back + 150):
        out.append((x, y0 + WALL, 90))
        x -= SPACING
    if kind == "barracks":
        out = [c for c in out if c[2] == 0 or abs(c[0]) > 200]  # its side walls have doors in the middle
    return out


def spread(cands, n):
    if n >= len(cands):
        return list(cands)
    return [cands[int(round(i * (len(cands) - 1) / max(1, n - 1)))] for i in range(n)] if n > 1 else [cands[0]]


def interactables(b):
    return [a.get_actor_location() for a in b.actors.get_all_level_actors() if isinstance(a, (unreal.LOInteractableActor, unreal.LODoor))]


def has_key_door(b, x, y, yaw, name):
    w, d = kit.size(name)
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOKeyDoor):
            p = a.get_actor_location()
            lx, ly = isl.turn(p.x - x, p.y - y, -yaw)
            if abs(lx) < w / 2 + 50 and abs(ly) < d / 2 + 50:
                return True
    return False


def kit_buildings(actors, folder=None):
    """(label, actor, mesh name) for every island-kit building, or only those in folder (and its subfolders)."""
    out = []
    for a in actors:
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        if folder and not (str(a.get_folder_path()) + "/").startswith(folder + "/"):
            continue
        mesh = a.static_mesh_component.static_mesh
        name = mesh.get_name() if mesh else ""
        if name in kit.BUILDINGS:
            out.append((a.get_actor_label(), a, name))
    return out


def place(b, buildings, folder, prefix):
    """Shelves and containers along the walls of each building. Returns (spots added, buildings skipped)."""
    taken = interactables(b)
    cls = b.c["BP_SupplyTarget"]
    count, skipped = 0, 0
    meshes = {}
    for label, a, name in sorted(buildings, key=lambda t: t[0]):
        p, yaw = a.get_actor_location(), a.get_actor_rotation().yaw
        if has_key_door(b, p.x, p.y, yaw, name):
            skipped += 1
            continue
        kind, floors = kit.BUILDINGS[name][4], kit.BUILDINGS[name][2]
        rng = random.Random("{}:{:.0f}:{:.0f}".format(name, p.x, p.y))
        cands = candidates(name)
        for f, items in enumerate(plan(kind, floors, rng)):
            z = p.z + kit.floor_z(f)
            for (objective, art), (lx, ly, lyaw) in zip(items, spread(cands, len(items))):
                wx, wy = isl.turn(lx, ly, yaw)
                x, y = p.x + wx, p.y + wy
                if any(abs(t.z - (z + 50)) < 200 and math.hypot(t.x - x, t.y - y) < SPACING for t in taken):
                    continue
                count += 1
                mesh = meshes.setdefault(art, EAL.load_asset(ART + art))
                # Stand the art on the floor: target art is modelled 50 cm above its base, props on their base.
                lift = -mesh.get_bounding_box().min.z if mesh else 50
                t = b.spawn(cls, x, y, z + lift, yaw + lyaw, folder, "{}{}_{}".format(prefix, objective, count))
                t.set_editor_property("objective_id", objective)
                t.set_editor_property("tags", [unreal.Name("{}{}".format(prefix, count))])
                t.set_editor_property("art_mesh", mesh)
                t.get_editor_property("sign").set_text("")
                t.set_editor_property("nearby_only", True)  # cheap: sent to players nearby only, no status light
                taken.append(unreal.Vector(x, y, z + 50))
    return count, skipped


def add_spots(b):
    """After lo_isle_loot. Returns False when it is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    # An older version of this pass: take its spots and marker away first, then place them again.
    old = [a for a in everything if str(a.get_folder_path()) == F or any(a.actor_has_tag(t) for t in OLD_TAGS)]
    for a in old:
        b.actors.destroy_actor(a)
    if old:
        log("loot spots: removed {} from an older pass".format(len(old)))
    buildings = kit_buildings(everything)
    count, skipped = place(b, buildings, F, "Spot")
    b.box(0, 0, -3220, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    log("loot spots: {} added in {} buildings ({} with key rooms skipped)".format(count, len(buildings) - skipped, skipped))
    return True


CITY_TAG = "LO_CitySpots1"
CITY_BLOCKS = "City/Blocks"   # lo_newcity's walk-in offices, flats and houses; its shops, PD and clinic keep their own loot


def add_city_spots(b):
    """After lo_newcity: the same shelves in the new city's block buildings, which add_spots ran too early to see."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(CITY_TAG) for a in everything):
        return False
    buildings = kit_buildings(everything, CITY_BLOCKS)
    if not buildings:
        return False
    count, skipped = place(b, buildings, F + "/City", "CitySpot")
    b.box(0, 0, -3240, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [CITY_TAG]
    log("city loot spots: {} added in {} buildings ({} with key rooms skipped)".format(count, len(buildings) - skipped, skipped))
    return True
