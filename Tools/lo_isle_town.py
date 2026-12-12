"""LAST OUT: Bravo Town, a small shop street on the west island beside FOB Bravo (owner's TODO, 2026-12-06).

Runs after lo_hubs and only adds to the map (folder Islands/Town, tag below). The west island is the safe zone and
the town is where players shop; its only loot is a back-room safe in each shop (lo_isle_loot.add_town_safes, owner's
OK 2026-12-11). One main street runs east-west between the FOB compound and the south ring road, crossing the FOB's
north-south road at a small plaza.

    Shops       six storefronts round the plaza, one per store type, each with a sign, an awning, a counter,
                shelves behind it, and a marker where the shop station goes (UI_INVENTORY hangs its shop pages
                there): a TargetPoint tagged "ShopCounter" and "Shop_<Kind>", standing where the customer stands.
    Homes       walk-in houses, flats and shacks along the rest of the street, doors to the street.
    Street      the road, pavements, lamps, a few parked cars and planters.

Trees and grass from lo_islands that stood where the town goes are taken out of their scatters.
Bump TAG to rebuild: the old Islands/Town actors are removed first.
"""
import math
import random

import unreal

from lo_materials import EAL, log
import lo_islands as isl
import lo_isle_kit as kit
import lo_shops

TAG = "LO_IsleTown2"
F = "Islands/Town"
FOB_X = -92500                 # the FOB's north-south road (lo_islands.add_fob: cx)
STREET_Y = 19500               # main street, between the compound fence (y 13000) and the ring road (y 26000)
STREET_X0, STREET_X1 = -112500, -72500
STREET_W = 1000
TOWN = (STREET_X0 - 500, STREET_X1 + 500, 14500, 25000)

# Store type: shown name, wall paint, awning, two shelf meshes behind the counter. Kinds match UI_INVENTORY's pages.
SHOPS = [
    ("GunStore", "GUN STORE", "Brick", "SM_LO_AwningRed", ("SM_LO_GunRack", "SM_LO_GunRack")),
    ("Clinic", "CLINIC", "CleanWhite", "SM_LO_AwningTeal", ("SM_LO_ShelfMeds", "SM_LO_ShelfMeds")),
    ("Hardware", "HARDWARE", "Siding", "SM_LO_AwningRed", ("SM_LO_StorageRack", "SM_LO_PlanToolWall")),
    ("Pawn", "PAWN SHOP", "HotelCream", "SM_LO_AwningTeal", ("SM_LO_ShelfTech", "SM_LO_ShelfBottles")),
    ("Clothes", "OUTFITTERS", "HotelPink", "SM_LO_AwningRed", ("SM_LO_Locker", "SM_LO_Locker")),
    ("Food", "GENERAL STORE", "HotelMint", "SM_LO_AwningTeal", ("SM_LO_ShelfBottles", "SM_LO_Kitchen")),
]
SHOP_BUILDING = "SM_LO_IsleFlat2"
HOMES = ("SM_LO_IsleHouse2", "SM_LO_IsleHouse2", "SM_LO_IsleFlat2", "SM_LO_IsleFlat3", "SM_LO_IsleShackA", "SM_LO_IsleShackB")
HOME_PAINT = ("Plaster", "HotelCream", "HotelMint", "HotelPink", "Brick", "Wood")


def remove_old(b):
    for a in list(b.actors.get_all_level_actors()):
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)


def clear_nature(b):
    """Takes lo_islands' trees and grass out of the town rectangle."""
    removed = 0
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOScatter) and str(a.get_folder_path()).startswith(isl.F + "/FOB"):
            items = list(a.get_editor_property("items"))
            keep = [t for t in items if not isl.inside(t.translation.x, t.translation.y, TOWN[:4], 300)]
            if len(keep) != len(items):
                removed += len(items) - len(keep)
                a.set_editor_property("items", keep)
    return removed


def local(bx, by, byaw, lx, ly):
    wx, wy = isl.turn(lx, ly, byaw)
    return bx + wx, by + wy


def shop(b, kind, title, paint, awning, shelves, x, y, yaw):
    """One storefront: a walk-in building with its sign, awning, counter, shelves and the station marker."""
    f = F + "/Shops/" + kind
    a = isl.building(b, SHOP_BUILDING, x, y, yaw, f, paint)
    a.tags = list(a.tags) + [unreal.Name("Shop_" + kind)]
    w, d = kit.size(SHOP_BUILDING)
    door_y = kit.door_spot(SHOP_BUILDING)[1]
    fx = w / 2 + 6
    # Sign across the front above the windows, and an awning over the door
    sx, sy = local(x, y, yaw, fx + 4, -d * 0.1)
    b.box(sx, sy, 335, 30, d * 0.62, 120, "Char", f, yaw=yaw, solid=False)
    tx, ty = local(x, y, yaw, fx + 22, -d * 0.1)
    b.text(title, tx, ty, 335, yaw, 70, (255, 232, 170), f)
    ax, ay = local(x, y, yaw, fx + 60, door_y)
    b.prop(awning, ax, ay, 250, yaw, f, solid=False)
    # Counter across the room, facing the door; shelves on the back half of the +Y wall
    cx, cy = local(x, y, yaw, 40, 60)
    lo_shops.counter(b, kind, cx, cy, kit.FLOOR, yaw + 180, f, TAG)
    for i, mesh in enumerate(shelves):
        px, py = local(x, y, yaw, -100 + i * 260, d / 2 - kit.T - 60)
        b.prop(mesh, px, py, kit.FLOOR, yaw - 90, f)
    b.point(*local(x, y, yaw, 60, 0), kit.FLOOR + 300, (1.0, 0.85, 0.65), 2500, 900, f)
    # Station marker: where the customer stands, facing the counter
    mx, my = local(x, y, yaw, 220, 60)
    m = b.spawn(unreal.TargetPoint, mx, my, kit.FLOOR + 90, yaw + 180, f, "ShopCustomer_" + kind)
    m.tags = [unreal.Name("ShopCustomerSpot"), unreal.Name("Shop_" + kind), unreal.Name(TAG)]
    return a


def street(b, rng):
    f = F + "/Street"
    isl.road(b, STREET_X0, STREET_Y, STREET_X1, STREET_Y, STREET_W, f)
    for s in (-1, 1):  # pavements
        b.box((STREET_X0 + STREET_X1) / 2, STREET_Y + s * (STREET_W / 2 + 200), isl.ROAD + 4, STREET_X1 - STREET_X0, 400, 12, "Concrete", f)
    # Plaza where the FOB road crosses
    b.box(FOB_X, STREET_Y, isl.ROAD + 3, 3200, 3200, 8, "Concrete", f)
    for dx, dy in ((-1200, -1200), (1200, -1200), (-1200, 1200), (1200, 1200)):
        b.prop("SM_LO_Planter", FOB_X + dx, STREET_Y + dy, isl.ROAD + 7, 0, f)
    b.prop("SM_LO_Flag", FOB_X, STREET_Y - 1300, isl.ROAD + 7, 0, f)
    sx = STREET_X0 + 600
    while sx < STREET_X1:
        for s in (-1, 1):
            if abs(sx - FOB_X) > 1800:
                b.prop("SM_LO_Lamp", sx, STREET_Y + s * (STREET_W / 2 + 330), isl.ROAD + 10, 90 * -s, f)
        sx += 2400
    isl.sign(b, "BRAVO TOWN", FOB_X - 1900, STREET_Y - STREET_W / 2 - 700, 420, 0, 120, (240, 230, 200), f)
    for i in range(7):
        x = rng.uniform(STREET_X0 + 1500, STREET_X1 - 1500)
        if abs(x - FOB_X) < 2500:
            continue
        s = rng.choice((-1, 1))
        b.prop(rng.choice(("SM_LO_CarA", "SM_LO_CarB", "SM_LO_CarC")), x, STREET_Y + s * (STREET_W / 2 - 180), isl.ROAD, 0 if s > 0 else 180, f)


def add_town(b):
    """After lo_hubs. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    remove_old(b)
    rng = random.Random(1206)
    trimmed = clear_nature(b)
    street(b, rng)
    # Lots: both sides of the street, fronts to it. North side faces +Y (yaw 90), south side faces -Y (yaw -90).
    lots = isl.Lots()
    lots.taken = [(FOB_X - 1700, FOB_X + 1700, TOWN[2], TOWN[3])]  # the plaza and the FOB road
    shops = list(SHOPS)
    homes = 0
    for side, yaw in ((-1, 90), (1, -90)):
        # Shops first, nearest the plaza on both sides of it; homes fill out to the ends
        order = sorted(range(int(STREET_X0) + 900, int(STREET_X1) - 900, 1700), key=lambda v: abs(v - FOB_X))
        side_shops = 3
        for x in order:
            is_shop = bool(shops and side_shops and abs(x - FOB_X) < 9000)
            name = SHOP_BUILDING if is_shop else rng.choice(HOMES)
            w, d = isl.footprint(name, yaw)
            y = STREET_Y + side * (STREET_W / 2 + 420 + d / 2)
            if not lots.free(x, y, w, d, 120):
                continue
            lots.take(x, y, w, d)
            if is_shop:  # Flat2 is also a home type, so go by the flag, not the mesh
                side_shops -= 1
                shop(b, *shops.pop(0), x, y, yaw)
            else:
                isl.building(b, name, x, y, yaw, F + "/Homes", rng.choice(HOME_PAINT))
                homes += 1
    # Back gardens: a little green and the odd tree behind the homes
    trees = []
    for i in range(140):
        x, y = rng.uniform(TOWN[0], TOWN[1]), rng.choice((rng.uniform(TOWN[2], STREET_Y - 2400), rng.uniform(STREET_Y + 2400, TOWN[3])))
        if lots.free(x, y, 300, 300, 100):
            trees.append((x, y, isl.TOP, rng.uniform(0, 360), rng.uniform(0.9, 1.4)))
    b.scatter("SM_LO_OakSmall", trees, None, 0, F + "/Nature")
    b.box(0, 0, -3240, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("isle town: {} shops, {} homes, {} trees and grass moved".format(len(SHOPS) - len(shops), homes, trimmed))
    return True
