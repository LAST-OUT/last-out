"""LAST OUT: furniture inside every walk-in building on the Raven's Gate islands (owner's TODO, 2026-12-06).

Runs after lo_loot_spots and only adds scenery (folder Islands/Rooms, tag below): one scatter per mesh, so thousands
of pieces stay cheap. Loot spots stand along the side and back walls; furniture keeps to the middle of each floor,
ROOM_PAD from every wall, off the stairs and out of the door lane, so the spots stay clear to use.

    office      lobby sofa and planters on the ground floor (the store front keeps its shelves); desks above
    flat        TV facing a sofa and a kitchen against a wall on the ground floor; beds and a sofa above
    ruin        rubble, dead lamps and a crate; the open top storey stays empty
    shack       a bed and a crate
    barracks    a row of bunks along the front wall, each with a footlocker
    warehouse   pallet stacks down the middle aisle
    shed        nothing (too small)

Bump TAG to rebuild: the old Islands/Rooms actors are removed first.
"""
import math
import random

import unreal

from lo_materials import EAL, log
import lo_islands as isl
import lo_isle_kit as kit

TAG = "LO_IsleRooms8"   # 5-8: the new city's buildings (lo_newcity) get rooms too
F = "Islands/Rooms"
ROOT = "/Game/LastOut/Meshes/"
ROOM_PAD = 260                 # from the inside of each wall: loot spots and their use space live there
STAIR_X = 2 * kit.LANE + 60    # same stair box as lo_loot_spots
STAIR_Y1 = 200 + kit.RUN + 120
DOOR_LANE = 220                # half-width of the walk-in lane from the front door (4.4 m clear)
GAP = 110                      # between two pieces


def plan(kind, f, floors, rng):
    """Meshes for floor f, in packing order."""
    if kind == "office":
        if f == 0:
            return ["SM_LO_Sofa", "SM_LO_Planter", "SM_LO_Planter"]
        return ["SM_LO_DeskPod"] * rng.randrange(3, 6) + ["SM_LO_Planter"]
    if kind == "flat":
        if f == 0:
            return ["SM_LO_Sofa", "SM_LO_TVUnit", "SM_LO_Kitchen"]
        return ["SM_LO_Bed", "SM_LO_Sofa"] if rng.random() < 0.6 else ["SM_LO_Bed", "SM_LO_Bed"]
    if kind == "ruin":
        if f >= floors - 1:
            return []
        return ["SM_LO_Rubble", "SM_LO_LampDead", "SM_LO_Crate"]
    if kind == "shack":
        return ["SM_LO_Bed", "SM_LO_Crate"]
    return []


def free_rect(name):
    """The middle of a floor in building space: x0, x1, y0, y1 (the stairs and door lane are cut out by blocked())."""
    w, d = kit.size(name)
    return (-w / 2 + kit.T + ROOM_PAD, w / 2 - kit.T - ROOM_PAD - 120, -d / 2 + kit.T + ROOM_PAD, d / 2 - kit.T - ROOM_PAD)


def blocked(name, x, y, hx, hy):
    """True if a piece at (x, y) with half sizes hx, hy hits the stairs or the door lane."""
    w, d = kit.size(name)
    kind = kit.BUILDINGS[name][4]
    if kind in ("office", "flat", "ruin"):
        sx1 = -w / 2 + kit.T + STAIR_X + 80
        sy0, sy1 = -d / 2 + 100, -d / 2 + STAIR_Y1 + 80
        if x - hx < sx1 and y + hy > sy0 and y - hy < sy1:
            return True
    door_y = kit.door_spot(name)[1]
    return abs(y - door_y) < DOOR_LANE + hy and x + hx > -w / 2 + w * 0.35


def half(mesh, yaw):
    bb = mesh.get_bounding_box()
    hx, hy = (bb.max.x - bb.min.x) / 2, (bb.max.y - bb.min.y) / 2
    return (hx, hy) if yaw % 180 == 0 else (hy, hx)


def pack(name, items, meshes, rng):
    """Lay pieces in rows along Y across the free middle; returns (mesh name, x, y, yaw) in building space."""
    x0, x1, y0, y1 = free_rect(name)
    if x1 - x0 < 60 or y1 - y0 < 60:
        return []
    out = []
    x, y, row = x1, y0, 0.0
    for item in items:
        mesh = meshes[item]
        if not mesh:
            continue
        yaw = rng.choice((0, 180)) if item in ("SM_LO_Sofa", "SM_LO_DeskPod", "SM_LO_TVUnit") else rng.choice((0, 90, 180, 270))
        for _ in range(40):
            hx, hy = half(mesh, yaw)
            if y + 2 * hy > y1:          # next row, further back
                x, y, row = x - row - GAP, y0, 0.0
            if x - 2 * hx < x0:
                break
            cx, cy = x - hx, y + hy
            if blocked(name, cx, cy, hx, hy):
                y += 60
                continue
            out.append((item, cx, cy, yaw))
            y += 2 * hy + GAP
            row = max(row, 2 * hx)
            break
    return out


def clear_of(used, x, y, hx, hy, pad=160):
    """True if no interactable (building space) is within pad of the box at (x, y)."""
    return all(abs(ux - x) > hx + pad or abs(uy - y) > hy + pad for ux, uy in used)


def flat_ground(name, used):
    """Living room: TV on the -Y side facing a sofa 2.6 m away, and a kitchen with its back to a wall.

    Both face +X in mesh space (the sofa's back and the TV's screen are on -X/+X). The kitchen is 66 deep and runs
    -151..+223 on its own Y (fridge at +Y); it tries the +Y wall, the back wall, then the -Y wall."""
    w, d = kit.size(name)
    x0, x1, y0, y1 = -w / 2 + kit.T, w / 2 - kit.T, -d / 2 + kit.T, d / 2 - kit.T
    out = []
    mx = (x0 + STAIR_X + 80 + x1 - 150) / 2
    ty, sy = y0 + 250, y0 + 510
    if not blocked(name, mx, sy, 107, 45) and clear_of(used, mx, ty, 90, 22) and clear_of(used, mx, sy, 107, 45):
        out += [("SM_LO_TVUnit", mx, ty, 90), ("SM_LO_Sofa", mx, sy, -90)]
    walls = (
        (x0 + 171, y1 - 38, -90, 187, 33),   # +Y wall, front faces -Y, fridge towards the door wall
        (x0 + 38, y1 - 243, 0, 33, 187),     # back wall, front faces +X, fridge in the +Y corner
        (x1 - 243, y0 + 38, 90, 187, 33),    # -Y wall, front faces +Y, fridge towards the stairs
    )
    for kx, ky, kyaw, hx, hy in walls:
        cx = kx + (36 if kyaw == -90 else -36 if kyaw == 90 else 0)  # centre of the footprint, not the mesh origin
        cy = ky + (36 if kyaw == 0 else 0)
        if blocked(name, cx, cy, hx, hy) or not clear_of(used, cx, cy, hx, hy):
            continue
        if any(abs(cx - ox) < hx + 160 and abs(cy - oy) < hy + 160 for _, ox, oy, _ in out):
            continue
        out.append(("SM_LO_Kitchen", kx, ky, kyaw))
        break
    return out


def barracks(name):
    """Bunks along the inside of the front wall, heads to the wall, each with a footlocker; aisles at the doors."""
    w, d = kit.size(name)
    out = []
    y = -d / 2 + kit.T + 300
    while y < d / 2 - kit.T - 300:
        if abs(y) > 420:
            out.append(("SM_LO_Bed", w / 2 - kit.T - 130, y, 180))
            out.append(("SM_LOI_Footlocker", w / 2 - kit.T - 300, y, 90))
        y += 300
    return out


def warehouse(name, rng):
    """Pallet stacks down the middle aisle, clear of the loading platform at the back and the big front door."""
    w, d = kit.size(name)
    out = []
    y = -d / 2 + 700
    while y < d / 2 - 700:
        if abs(y) > 500:
            for x in (-200, 500):
                if rng.random() < 0.8:
                    out.append(("SM_LO_Pallet", x, y, rng.choice((0, 90))))
                    out.append(("SM_LO_Crate", x, y, rng.choice((0, 90))))
        y += 450
    return out


def add_rooms(b):
    """After lo_loot_spots. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    for a in everything:
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)
    meshes = {}
    items = {}
    count, rooms = 0, 0
    spots = [a.get_actor_location() for a in everything if isinstance(a, (unreal.LOInteractableActor, unreal.LODoor))]
    for a in everything:
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        mesh = a.static_mesh_component.static_mesh
        name = mesh.get_name() if mesh else ""
        if name not in kit.BUILDINGS or any(str(t).startswith(("Shop_", "CityShop_")) for t in a.tags):
            continue  # shops are fitted out by lo_isle_town and lo_newcity
        kind, floors = kit.BUILDINGS[name][4], kit.BUILDINGS[name][2]
        p, byaw = a.get_actor_location(), a.get_actor_rotation().yaw
        rng = random.Random("rooms:{}:{:.0f}:{:.0f}".format(name, p.x, p.y))
        per_floor = []
        if kind == "barracks":
            per_floor = [barracks(name)]
        elif kind == "warehouse":
            per_floor = [warehouse(name, rng)]
        else:
            for f in range(floors):
                if kind == "flat" and f == 0:
                    used = []  # loot spots and doors on this floor, in building space
                    for u in spots:
                        if abs(u.z - p.z - kit.floor_z(0)) < 200 and abs(u.x - p.x) < 1500 and abs(u.y - p.y) < 1500:
                            used.append(isl.turn(u.x - p.x, u.y - p.y, -byaw))
                    per_floor.append(flat_ground(name, used))
                    continue
                want = plan(kind, f, floors, rng)
                for m in want:
                    if m not in meshes:
                        meshes[m] = EAL.load_asset(ROOT + m)
                per_floor.append(pack(name, want, meshes, rng))
        for f, placed in enumerate(per_floor):
            if placed:
                rooms += 1
            z = p.z + kit.floor_z(f)
            for item, lx, ly, lyaw in placed:
                mesh = meshes.setdefault(item, EAL.load_asset(ROOT + item))
                if not mesh:
                    continue
                lift = -mesh.get_bounding_box().min.z
                wx, wy = isl.turn(lx, ly, byaw)
                stack = 15 if item == "SM_LO_Crate" and kind == "warehouse" else 0
                items.setdefault(item, []).append((p.x + wx, p.y + wy, z + lift + stack, byaw + lyaw + rng.uniform(-4, 4), 1.0))
                count += 1
    solid = True
    for item, placed in sorted(items.items()):
        a = b.scatter(item, placed, None, 5000, F)
        try:  # furniture blocks players once ALOScatter has bCollide (GAME_SYSTEMS)
            a.set_editor_property("collide", True)  # bCollide; Python drops the b
        except Exception:
            solid = False
    b.box(0, 0, -3230, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("isle rooms: {} pieces in {} rooms, {} ({})".format(count, rooms, "solid" if solid else "no collision yet", ", ".join("{} {}".format(k[len('SM_LO'):].strip('_I'), len(v)) for k, v in sorted(items.items()))))
    return True
