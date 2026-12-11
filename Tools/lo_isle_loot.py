"""LAST OUT: loot spots, key doors and key rooms at the Raven's Gate island POIs (owner's key ladder, 2026-12-05).

Runs after lo_islands.add_islands and only adds to it (tag LO_IsleLoot1). Uses existing loot spot ids only; the loot
tables stay in build_content / lo_loot / lo_downtown / lo_underworks.

    Key ladder      open (gray) -> green -> purple -> gold; red items only behind gold.
    Bunker          four key doors on the rooms under Command Key: green, green, purple, gold.
    BLUEFOR tower   gold vault room on its south face: gold rack and fuse safe.
    Data Center     purple key door in front of the four server racks.
    Checkpoint      open gun rack, strong safe behind a purple key.
    Helipad (NE)    wrecked drop with a fuse safe behind a gold key.
    Police, clinic  a second spot on another floor.
    Yards           construction site, two container yards, the gas station pumps.
"""
import unreal

from lo_materials import EAL, log
import lo_islands as isl
import lo_isle_kit as kit

TAG = "LO_IsleLoot1"
F = "Gameplay/IsleLoot"
ART = "/Game/LastOut/Meshes/"
# key: (door objective, door art, glow)
KEYS = {
    "KeyGreen": ("KeyRoomGreen", "SM_LO_KeyDoorGreen", "GlowGreen"),
    "KeyPurple": ("KeyRoomPurple", "SM_LO_KeyDoorPurple", "GlowPurple"),
    "KeyGold": ("KeyRoomGold", "SM_LO_KeyDoorGold", "GlowGold"),
}


def spot(b, label, objective, art, x, y, z_floor, yaw, key="", locked_by=None):
    a = isl.target(b, label, objective, art, x, y, z_floor, yaw)
    a.set_folder_path(F)
    if key:
        a.set_editor_property("required_key", key)
    if locked_by:
        a.set_editor_property("locked_by", locked_by)
    return a


def key_door(b, label, key, x, y, z_floor, yaw):
    """A key room door; its outside faces yaw. The key stays in the lock; it relocks once the room is empty."""
    objective, art, _ = KEYS[key]
    d = b.spawn(unreal.LOKeyDoor, x, y, z_floor + 126, yaw, F, label)
    d.set_editor_property("objective_id", objective)
    d.set_editor_property("required_key", key)
    d.set_editor_property("tags", [unreal.Name(label)])
    d.set_editor_property("art_mesh", EAL.load_asset(ART + art))
    d.get_editor_property("sign").set_text("")
    d.set_editor_property("status_brightness", 0.5)
    return d


def by_label(b):
    return {a.get_actor_label(): a for a in b.actors.get_all_level_actors()}


# ---------------------------------------------------------------- POIs

def bunker_doors(b, actors):
    """Key doors in the bunker's doorways; each room's two spots open with its door."""
    X0, X1, Y0, Y1 = isl.BUNKER
    wall_y = Y0 + 700
    for label, tier, glow, loot in isl.BUNKER_ROOMS:
        spots = [actors.get("Bunker{}{}_{}".format(tier, k + 1, label.title())) for k in range(len(loot))]
        spots = [s for s in spots if s]
        if not spots:
            continue
        mx = sum(s.get_actor_location().x for s in spots) / len(spots)
        door = key_door(b, "IsleKeyDoor_Bunker" + label.title(), "Key" + tier, mx, wall_y, isl.BUNKER_FLOOR, -90)
        for s in spots:
            s.set_editor_property("locked_by", door)


def bluefor_vault(b):
    """Gold room on the BLUEFOR tower's south face (+Y), door on its south wall."""
    f = isl.F + "/Fortress/Vault"
    cx, cy = (isl.FORT[0] + isl.FORT[1]) / 2, (isl.FORT[2] + isl.FORT[3]) / 2
    x0, x1, y0, y1, h, t = cx - 700, cx + 700, cy + 1200, cy + 2300, 380, 30
    b.box(cx, (y0 + y1) / 2, 2, x1 - x0, y1 - y0, 8, "Concrete", f)
    for x in (x0 + t / 2, x1 - t / 2):
        b.box(x, (y0 + y1) / 2, h / 2, t, y1 - y0, h, "Concrete", f)
    for a0, a1 in ((x0, cx - 90), (cx + 90, x1)):
        b.box((a0 + a1) / 2, y1 - t / 2, h / 2, a1 - a0, t, h, "Concrete", f)
    b.box(cx, y1 - t / 2, (260 + h) / 2, 180, t, h - 260, "Concrete", f)
    b.box(cx, (y0 + y1) / 2, h + 15, x1 - x0 + 60, y1 - y0 + 30, 30, "Armour", f)
    b.box(cx, y1 + 2, 280, 220, 4, 12, "GlowGold", f, solid=False)
    b.text("VAULT", cx, y1 + 6, 330, 90, 50, (255, 205, 110), f)
    b.box(cx, (y0 + y1) / 2, h - 4, 120, 120, 6, "GlowLamp", f, solid=False)
    b.point(cx, (y0 + y1) / 2, h - 40, (1.0, 0.78, 0.45), 1800, 700, f)
    door = key_door(b, "IsleKeyDoor_BlueforVault", "KeyGold", cx, y1, 0, 90)
    spot(b, "IsleGold_BlueforRack", "UWGoldRack", "SM_LO_GoldRack", x0 + 130, (y0 + y1) / 2, 0, 0, locked_by=door)
    spot(b, "IsleGold_BlueforSafe", "UWFuseSafe", "SM_LO_Safe", x1 - 130, (y0 + y1) / 2, 0, 180, locked_by=door)


def data_center(b, actors):
    """A partition across the hall in front of the server racks, with a purple key door."""
    f = isl.F + "/East/ResearchDistrict"
    dx, dy = 32000, -40000
    w, d = kit.size("SM_LO_IsleWarehouse")
    px, y0, y1, h = dx - 200, dy - d / 2 + kit.T, dy + d / 2 - kit.T, 700
    for a0, a1 in ((y0, dy - 90), (dy + 90, y1)):
        b.box(px, (a0 + a1) / 2, kit.FLOOR + h / 2, 24, a1 - a0, h, "CleanWhite", f)
    b.box(px, dy, kit.FLOOR + (260 + h) / 2, 24, 180, h - 260, "CleanWhite", f)
    b.box(px - 14, dy, kit.FLOOR + 280, 4, 220, 12, "GlowPurple", f, solid=False)
    b.text("SERVER HALL", px - 16, dy, kit.FLOOR + 330, 180, 44, (200, 150, 255), f)
    door = key_door(b, "IsleKeyDoor_DataCenter", "KeyPurple", px, dy, kit.FLOOR, 180)
    for i in range(4):
        s = actors.get("DataServer{}".format(i + 1))
        if s:
            s.set_editor_property("locked_by", door)


def checkpoint(b):
    """Guard post on the slum side of the HESCO: gun rack open, strong safe behind a purple key."""
    f = isl.F + "/East/ResearchDistrict"
    y = -15900
    spot(b, "IsleCheckpointRack", "MilitaryPost", "SM_LO_GunRack", 17000, y, 0, -90)
    spot(b, "IsleCheckpointSafe", "UWStrongSafe", "SM_LO_Safe", 15600, y, 0, -90, key="KeyPurple")
    for x in (17000, 15600):
        b.box(x, y + 120, 140, 420, 30, 280, "Armour", f)
        b.prop("SM_LO_Sandbags", x - 360, y - 120, 0, 90, f)


def helipad_drop(b):
    """A wrecked supply drop at the north-east helipad: fuse safe behind a gold key."""
    f = isl.F + "/East/ResearchDistrict"
    hx, hy = isl.EAST[1] - 1500 - 5000, isl.EAST[2] + 1500 + 5000
    x, y = hx, hy + 1500  # on the pad's south rim, inside the helipad's own lot
    b.box(x, y + 110, 120, 520, 30, 240, "Armour", f)
    b.prop("SM_LO_Crate", x - 420, y + 20, 0, 25, f)
    b.prop("SM_LO_Crate", x + 420, y - 10, 0, -15, f)
    spot(b, "IsleGold_HelipadSafe", "UWFuseSafe", "SM_LO_Safe", x, y, 0, -90, key="KeyGold")


def second_floor_spot(b, actors, prefix, label, objective, art, key=""):
    """Police and clinic: one more spot at the back of another floor of the same Office3."""
    first = next((a for n, a in actors.items() if n.startswith(prefix)), None)
    if not first:
        return
    name = "SM_LO_IsleOffice3"
    floors = kit.BUILDINGS[name][2]
    lx, ly, lyaw = kit.loot_spot(name, 0)
    yaw = 180  # both face west
    loc = first.get_actor_location()
    wx, wy = isl.turn(lx, ly, yaw)
    bx, by = loc.x - wx, loc.y - wy  # the building's pivot
    f = int(round((loc.z - 50 - kit.FLOOR) / kit.FH))
    f2 = (f + 1) % floors
    sx, sy = isl.turn(-lx, ly, yaw)
    spot(b, label, objective, art, bx + sx, by + sy, kit.floor_z(f2), yaw + lyaw, key=key)


def yards(b):
    """Construction site, the two container yards and the gas station pumps."""
    spot(b, "IsleSiteStore", "GridStore", "SM_LO_StorageRack", 39000, 43900, 0, 0)
    spot(b, "IsleSiteCage", "FreightCage", "SM_LO_SupplyCage", 41200, 45100, 0, 180)
    spot(b, "IsleYardCage", "FreightCage", "SM_LO_SupplyCage", 37000 + 1600, 27500, 0, 0)
    spot(b, "IsleYardFuel", "FuelDepot", "SM_LO_StorageRack", 47000 + 1600, 37000, 0, 0)
    spot(b, "IsleGasFuel", "FuelDepot", "SM_LO_StorageRack", 10000 - 1400, 22500 + 700, 0, 0)


OUTPOST_TAG = "LO_IsleOutpostLoot1"
OUTPOST_SPOTS = (("BunkerCache", "SM_LO_Crate"), ("MilitaryPost", "SM_LO_GunRack"))
OUTPOST_MAX = 6


def add_outpost_loot(b):
    """After lo_isle_outpost: a crate or gun rack behind each Command Key sandbag nest, on the side away from the
    guards' patrol road, so raiding it means getting past them (owner's TODO, 2026-12-06). Bump OUTPOST_TAG to redo."""
    import math
    import lo_isle_outpost as op
    from lo_isle_dress import Blocked
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(OUTPOST_TAG) for a in everything) or not any(a.actor_has_tag(op.TAG) for a in everything):
        return False
    for a in everything:
        if str(a.get_folder_path()) == F and a.get_actor_label().startswith("IsleOutpost"):
            b.actors.destroy_actor(a)
    nests = sorted((a for a in everything if str(a.get_folder_path()) == op.F + "/Nests"), key=lambda a: a.get_actor_label())
    blocked = Blocked(b, ((op.CX, op.CY),), reach=17000)
    placed = 0
    for n in nests:
        if placed >= OUTPOST_MAX:
            break
        p = n.get_actor_location()
        # nearest point on any patrol beat; the spot goes further out along that line, its front facing away
        best = None
        for (ax, ay), (bx, by) in op.BEATS:
            dx, dy = bx - ax, by - ay
            t = max(0.0, min(1.0, ((p.x - ax) * dx + (p.y - ay) * dy) / (dx * dx + dy * dy)))
            qx, qy = ax + t * dx, ay + t * dy
            d = math.hypot(p.x - qx, p.y - qy)
            if best is None or d < best[0]:
                best = (d, qx, qy)
        d, qx, qy = best
        ux, uy = (p.x - qx) / max(d, 1.0), (p.y - qy) / max(d, 1.0)
        for off in (320, 450, 600):
            x, y = p.x + ux * off, p.y + uy * off
            fx, fy = x + ux * 180, y + uy * 180  # clear ground in front of it
            if (blocked.free(x, y, 90) and blocked.free(fx, fy, 60) and op.off_beats(x, y, 90)
                    and isl.in_octo(x, y, (op.WX0, op.WX1, op.WY0, op.WY1, op.WC), 400)):
                objective, art = OUTPOST_SPOTS[placed % len(OUTPOST_SPOTS)]
                spot(b, "IsleOutpost{}_{}".format(placed + 1, objective), objective, art, x, y, 0, math.degrees(math.atan2(uy, ux)))
                blocked.take(x, y, 90)
                placed += 1
                break
    b.box(0, 0, -3230, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [OUTPOST_TAG]
    log("isle outpost loot: {} spots by {} nests".format(placed, len(nests)))
    return True


TOWN_TAG = "LO_IsleTownSafes1"
TOWN_SAFES = {"GunStore": "TownSafeGun", "Pawn": "TownSafePawn", "Clinic": "TownSafeClinic",
              "Hardware": "TownSafeHardware", "Clothes": "TownSafeClothes", "Food": "TownSafeFood"}
# In the shop building's frame (front on +X, lo_isle_kit): against the back wall, past the stair lanes (x -466..-226,
# y -476..64) and short of the shelves on the +Y wall; 540 from the counter at (40, 60), front clear towards the door.
TOWN_SAFE_AT = (-400, 380)


def add_town_safes(b):
    """After lo_isle_town: a back-room safe in each Bravo Town shop, its loot scaled to the store (lo_loot_pools
    TOWN_SAFES). Raiding one rings that shop's own alarm (ALOSupplyTarget). Bump TOWN_TAG to redo."""
    import math
    import lo_isle_town as town
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TOWN_TAG) for a in everything) or not any(a.actor_has_tag(town.TAG) for a in everything):
        return False
    for a in everything:
        if str(a.get_folder_path()) == F and a.get_actor_label().startswith("IsleTownSafe"):
            b.actors.destroy_actor(a)
    placed = 0
    for kind, objective in TOWN_SAFES.items():
        shells = [a for a in everything if isinstance(a, unreal.StaticMeshActor) and a.actor_has_tag("Shop_" + kind)
                  and str(a.get_folder_path()) == town.F + "/Shops/" + kind]
        if not shells:
            log("isle town safes: no {} building".format(kind))
            continue
        shell = max(shells, key=lambda a: a.get_actor_bounds(True)[1].x + a.get_actor_bounds(True)[1].y)
        p, yaw = shell.get_actor_location(), shell.get_actor_rotation().yaw
        wx, wy = isl.turn(TOWN_SAFE_AT[0], TOWN_SAFE_AT[1], yaw)
        spot(b, "IsleTownSafe_" + kind, objective, "SM_LO_Safe", p.x + wx, p.y + wy, kit.FLOOR, yaw)
        placed += 1
    b.box(0, 0, -3250, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TOWN_TAG]
    log("isle town safes: {} placed".format(placed))
    return True


def add_loot(b):
    """After lo_islands. Returns False when it is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    actors = by_label(b)
    bunker_doors(b, actors)
    bluefor_vault(b)
    data_center(b, actors)
    checkpoint(b)
    helipad_drop(b)
    second_floor_spot(b, actors, "IsleArmouryLocker", "IslePoliceRack", "ArmouryRack", "SM_LO_GunRack", key="KeyGreen")
    second_floor_spot(b, actors, "IslePharmacyShelf", "IsleClinicCold", "ColdStore", "SM_LO_ShelfMeds")
    yards(b)
    b.box(0, 0, -3210, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    log("isle loot: {} spots, {} key doors".format(
        sum(1 for a in b.actors.get_all_level_actors() if str(a.get_folder_path()) == F and not isinstance(a, unreal.LOKeyDoor)),
        sum(1 for a in b.actors.get_all_level_actors() if isinstance(a, unreal.LOKeyDoor) and str(a.get_folder_path()) == F)))
    return True
