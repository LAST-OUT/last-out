"""LAST OUT: Raven's Gate city on the east island, where the old walled slice stood (owner, 2026-12-12).

The owner's words: "this whole sections needs to be removed and replaced with city life like the rest. and this road
block" and "this patch ... can just be removed and add city life there and PD ect". Owner's answers: rebuild the
robberies in the new city; players leave by the coast exits and the FOB gates (the Road Out goes).

add_new_city() runs once (tag below), after every older layer:
  1. Clears the old walled block (x -7000..10000, |y| < 4500: ground, walls, Core, Belt, Reach, downtown, the
     underground rooms, the Spire, the station, the BLUEFOR base) and the Road Out (folder Exits/East). Only
     actors lying wholly inside those areas go, so the island plates, the sea and the lighting stay. Raven's Bay and
     the Harbour Exchange on the waterfront stay: the Exchange is the city's bank, its vault heist unchanged.
     Every older layer keeps its "done" tag (a marker under the map), so none of them builds itself again.
  2. Fills the hole with ground and lays a street grid over x -7000..19300, |y| < 12350 that joins the island roads.
  3. Landmarks, each findable by name:
       Police department  "DutyTerminal", "HoldingCell", 3 Bluefor PlayerStarts, cruisers
       Bank square        in front of the Harbour Exchange (the bank) with its sign
       Market             "MarketTerminal", "Outfitter", stalls
       Shop row           jeweller, pharmacy, liquor, electronics: robbable tills, cases and shelves
       Clinic             "MedicalPost"
       Gas station        a kiosk with a till
       Freight yard       "SupplyTarget_Freight" / "_Fuel" / "_Cold" (tags Test1 / Test2 / Test3), "Fence"
       Motor pool         "City_MotorPool" (get a vehicle) and a locked storeroom: "KeyDoor_Storeroom" (green
                          key) with "UW_StoreRack" behind it
       Sell spots         "SellSpot_1".."SellSpot_5" on street corners
  4. Fills the other blocks with walk-in offices, flats and houses (lo_isle_kit), people on the pavements, palms,
     lamps and parked cars, and names it all the "GateCity" zone (PvP, masks allowed: crime ground).
"""
import math
import random

import unreal

from lo_materials import log
import lo_hubs
import lo_isle_kit as kit
import lo_islands as isl

TAG = "LO_NewCity4"   # 2-3: denser blocks; 4: cameras clear of their posts
F = "City"
G = "Gameplay/City"
Z = isl.TOP

OLD = (-7000, 10000, -4530, 4530)          # the old walled block (and the hole in the island under it)
ROAD_OUT = (9300, 17600, -1400, 1400)      # the old highway east to the state line
AREA = (-7000, 19300, -12350, 12350)       # the new city, between the coast road, x = 20000 and y = +-13000
BAY = (-9400, -6950, -4650, 4650)          # Raven's Bay strip: stays

STREETS_X = (-1500, 5000, 11500)           # north-south, 1200 wide
STREETS_Y = (-6500, 6500)                  # east-west, 1300 wide; the avenue is y = 0
XS = ((-6900, -2100), (-900, 4400), (5600, 10900), (12100, 19300))
YS = ((-12350, -7150), (-5850, -650), (650, 5850), (7150, 12350))
WALLS = ("Plaster", "HotelCream", "HotelPink", "HotelMint", "Brick", "Concrete", "CleanWhite")


def zone_row(belt):
    """DT_Zones row for the city (build_content merges it): crime ground, PvP and masks."""
    return dict(belt, Name="GateCity", DisplayName="Raven's Gate")


# ---------------------------------------------------------------- clearing

KEEP_CLASSES = tuple(c for c in (getattr(unreal, n, None) for n in (
    "DirectionalLight", "SkyLight", "SkyAtmosphere", "ExponentialHeightFog", "PostProcessVolume", "VolumetricCloud",
    "NavMeshBoundsVolume", "RecastNavMesh", "WorldDataLayers", "WorldSettings", "LOScatter")) if c)
KEEP_FOLDERS = ("Lighting", "Bay", "Islands", "City", "People/Hubs")


def inside_box(a, rect, pad=500, west_pad=None):
    """Wholly inside rect (+pad). west_pad: the margin on the -X side (0 at the waterfront, where the Exchange stands)."""
    at, half = a.get_actor_bounds(False)
    x0, x1, y0, y1 = rect
    return x0 - (pad if west_pad is None else west_pad) <= at.x - half.x and at.x + half.x <= x1 + pad and y0 - pad <= at.y - half.y and at.y + half.y <= y1 + pad


def clear_old(b):
    everything = list(b.actors.get_all_level_actors())
    before = {str(t) for a in everything for t in a.tags if str(t).startswith("LO_")}
    gone = 0
    for a in everything:
        folder = str(a.get_folder_path())
        if isinstance(a, KEEP_CLASSES) or folder.startswith(KEEP_FOLDERS):
            continue
        if a.get_actor_location().z < -2500:
            continue  # "done" markers of older layers sit under the map
        if folder.startswith("Exits/East") or inside_box(a, OLD, west_pad=500 if folder == "Ground" else -10) or inside_box(a, ROAD_OUT, 200):
            b.actors.destroy_actor(a)
            gone += 1
    after = {str(t) for a in b.actors.get_all_level_actors() for t in a.tags if str(t).startswith("LO_")}
    lost = sorted(before - after)
    if lost:
        m = b.box(0, 0, -3300, 10, 10, 10, "Concrete", "Backdrop/Retired", solid=False)  # outside F: survives a rebuild
        m.tags = [unreal.Name(t) for t in lost]
    # Grass, rubble and trees off the new city
    x0, x1, y0, y1 = AREA
    mowed = 0
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOScatter) and not str(a.get_folder_path()).startswith("Bay"):
            items = list(a.get_editor_property("items"))
            keep = [t for t in items if not (x0 - 200 < t.translation.x < x1 + 300 and y0 - 300 < t.translation.y < y1 + 300)]
            if len(keep) != len(items):
                mowed += len(items) - len(keep)
                a.set_editor_property("items", keep)
    return gone, lost, mowed


# ---------------------------------------------------------------- helpers

def local(bx, by, byaw, lx, ly):
    wx, wy = isl.turn(lx, ly, byaw)
    return bx + wx, by + wy


COUNT = {}


def target(b, label, objective, art, x, y, zf, yaw, tags=None, locked_by=None):
    """A robbery spot (ALOSupplyTarget). label=None numbers it City<Objective><n>."""
    if label is None:
        COUNT[objective] = COUNT.get(objective, 0) + 1
        label = "City{}{}".format(objective, COUNT[objective])
    a = b.spawn(b.c["BP_SupplyTarget"], x, y, zf + 50, yaw, G, label)
    a.set_editor_property("objective_id", objective)
    a.set_editor_property("tags", [unreal.Name(t) for t in (tags or [label])] + [unreal.Name(TAG)])
    if art:
        a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + art))
        a.get_editor_property("sign").set_text("")
        a.set_editor_property("status_brightness", 0.35)
    if locked_by:
        a.set_editor_property("locked_by", locked_by)
    return a


def station(b, cls_key, label, x, y, yaw, z=50):
    a = b.spawn(b.c[cls_key], x, y, Z + z, yaw, G, label)
    a.set_editor_property("tags", [unreal.Name(label), unreal.Name(TAG)])
    return a


def sign_band(b, x, y, z, yaw, length, glow, words, color, f, size=150):
    """A lit band and big letters on a building front (yaw = the way the front faces)."""
    dx, dy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    b.box(x + dx * 2, y + dy * 2, z, 4 if abs(dx) > 0.5 else length, length if abs(dx) > 0.5 else 4, 120, glow, f, solid=False)
    b.text(words, x + dx * 20, y + dy * 20, z + 180, yaw, size, color, f)


# ---------------------------------------------------------------- ground and streets

def ground(b, lots, lines):
    f = F + "/Ground"
    x0, x1, y0, y1 = OLD
    b.box((x0 + x1) / 2, (y0 + y1) / 2, Z - 50, x1 - x0, y1 - y0 + 60, 100, "Concrete", f)
    r = F + "/Roads"
    ax0, ax1, ay0, ay1 = AREA
    isl.road(b, ax0, 0, 18000, 0, 1300, r)                       # the avenue, into the island's y = 0 avenue
    lots.road(ax0 - 1000, 0, 18000, 0, 1300)
    lines.append(("x", 0, ax0, 18000))
    for x in STREETS_X:
        isl.road(b, x, -13000, x, 13000, 1200, r)
        lots.road(x, -13000, x, 13000, 1200)
        lines.append(("y", x, -13000, 13000))
    for y in STREETS_Y:
        isl.road(b, -8150, y, 20000, y, 1300, r)
        lots.road(-8150, y, 20000, y, 1300)
        lines.append(("x", y, -8150, 20000))
    # The island roads round it, for facing and keep-out
    for y in (-13000, 13000):
        lots.road(-8150, y, 20700, y, 1300)
        lines.append(("x", y, -8150, 20700))
    lots.road(20000, -13650, 20000, 13650, 1400)
    lines.append(("y", 20000, -13650, 13650))
    lots.road(-8150, -13650, -8150, 13650, 1100)
    lines.append(("y", -8150, -13650, 13650))
    lots.taken.append(BAY)
    # A pavement pad on every block, so the grid reads as city blocks
    for bx0, bx1 in XS:
        for by0, by1 in YS:
            b.box((bx0 + bx1) / 2, (by0 + by1) / 2, Z + 3, bx1 - bx0 + 300, by1 - by0 + 300, 6, "Pavement", F + "/Ground")


# ---------------------------------------------------------------- landmarks

def police(b, lots):
    """Police department, block A-N1, front to the avenue (+Y)."""
    f = F + "/Police"
    import lo_city
    px, py = -3600, -3000
    lots.take(-4400, -3250, 5000, 5200)
    isl.building(b, "SM_LO_IsleOffice3", px, py, 90, f, "CleanWhite", ("ArmouryLocker", "SM_LO_Locker"), random.Random(3))
    fy = py + 900
    sign_band(b, px + 450, fy, 330, 90, 800, "GlowBlue", "POLICE", (120, 180, 255), f, 170)
    b.box(px, fy + 2, 1110, 1800, 4, 40, "Blue", f, solid=False)
    station(b, "BP_DutyTerminal", "DutyTerminal", -4900, -1500, 90)
    lo_city.cell(b, -6000, -4300, 1, "HOLDING CELL")
    for i in range(3):
        s = b.spawn(unreal.PlayerStart, -6300 + i * 250, -1300, Z + 110, 90, G + "/Starts", "BlueforStart")
        s.set_editor_property("player_start_tag", "Bluefor")
        s.tags = [unreal.Name(TAG)]
    for k in range(3):
        b.prop("SM_LO_CarPolice", -3000 + k * 330, -1350, isl.ROAD, 90, f)
    for x in (-6600, -5400):
        b.prop("SM_LO_Barrier", x, -900, isl.ROAD, 0, f)
    b.prop("SM_LO_Flag", -2400, -2300, 0, 0, f)
    lo_hubs.loop(b, "Guard", -6700, -5600, -2300, -1000, 2, 95)


def bank_square(b, lots):
    """The square in front of the Harbour Exchange (the bank, on the waterfront): block A-S1, west part."""
    f = F + "/BankSquare"
    lots.take(-5600, 3250, 2800, 5200)
    b.box(-5550, 3250, Z + 7, 2700, 5000, 6, "Concrete", f)
    for dx, dy in ((-800, -1600), (-800, 1600), (700, -1600), (700, 1600)):
        b.prop("SM_LO_Planter", -5550 + dx, 3250 + dy, 0, 0, f)
    b.text("HARBOUR EXCHANGE", -6965, 3750, 640, 0, 120, (255, 225, 150), f)
    b.text("BANK", -6965, 3750, 480, 0, 170, (255, 205, 110), f)
    b.box(-6985, 3750, 560, 4, 1000, 300, "Char", f, solid=False)
    b.point(-6500, 3750, 500, (1.0, 0.85, 0.6), 5000, 1800, f)
    b.prop("SM_LO_Flag", -4400, 1300, 0, 0, f)


def market(b, lots):
    """Market, block B-S1: canopy and stalls, the market terminal and the Outfitter on the avenue side."""
    f = F + "/Market"
    import lo_city
    lots.take(1750, 3250, 5300, 5200)
    tx, ty = 1750, 2900
    b.box(tx, ty, 420, 4200, 2600, 30, "ClothTeal", f, solid=False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(tx + sx * 2000, ty + sy * 1200, 210, 30, 30, 420, "Steel", f)
    for i in range(4):
        b.prop("SM_LO_Stall", tx - 1500 + i * 1000, ty, 0, -90, f)
        b.point(tx - 1500 + i * 1000, ty - 200, 300, (1.0, 0.75, 0.45), 2500, 700, f)
    b.text("MARKET", tx, ty - 1350, 470, -90, 140, (255, 210, 130), f)
    station(b, "BP_MarketTerminal", "MarketTerminal", 400, 1250, -90)
    lo_city.outfitter(b, 3300, 1250, -90)
    # Plain Settler starts on the market square (test servers skip the safe-zone starts; real players arrive at the FOB)
    for i in range(6):
        s = b.spawn(unreal.PlayerStart, -300 + i * 800, 2000, Z + 110, -90, G + "/Starts", "CityStart")
        s.set_editor_property("player_start_tag", "Settler")
        s.tags = [unreal.Name(TAG)]
    for x, y in ((-500, 5300), (4000, 5300), (-500, 1100)):
        b.prop("SM_LO_Cafe", x, y, 0, x % 90, f)


def storefront(b, kind, title, paint, awning, x, y, yaw, robs):
    """A walk-in shop (lo_isle_kit flat, ground floor open) with a sign, an awning, a light and its robbery spots.
    robs: [(objective, art, lx, ly, local yaw)] in building space (front +X)."""
    f = F + "/Shops/" + kind
    name = "SM_LO_IsleFlat2"
    a = isl.building(b, name, x, y, yaw, f, paint)
    a.tags = list(a.tags) + [unreal.Name("CityShop_" + kind)]
    w, d = kit.size(name)
    door_y = kit.door_spot(name)[1]
    sx, sy = local(x, y, yaw, w / 2 + 10, -d * 0.1)
    b.box(sx, sy, 335, 30, d * 0.62, 120, "Char", f, yaw=yaw, solid=False)
    tx, ty = local(x, y, yaw, w / 2 + 28, -d * 0.1)
    b.text(title, tx, ty, 335, yaw, 70, (255, 232, 170), f)
    ax, ay = local(x, y, yaw, w / 2 + 66, door_y)
    b.prop(awning, ax, ay, 250, yaw, f, solid=False)
    b.point(*local(x, y, yaw, 0, 0), kit.FLOOR + 300, (1.0, 0.85, 0.65), 2500, 900, f)
    for objective, art, lx, ly, lyaw in robs:
        px, py = local(x, y, yaw, lx, ly)
        target(b, None, objective, art, px, py, kit.FLOOR, yaw + lyaw)
    return a


def shops(b, lots):
    """Shop row on the avenue (block B-N1) and an electronics store by the gas station: every one is robbable."""
    till = ("ShopTill", "SM_LO_Till", 100, -350, 0)   # clear of the stairs (back-left, lo_isle_kit.lanes)
    lx, ly, lyaw = kit.loot_spot("SM_LO_IsleFlat2", 0)
    row = (("Jeweller", "JEWELLER", "HotelCream", "SM_LO_AwningRed", [till, ("JewellerCase", "SM_LO_GlassCase", lx, ly, lyaw)]),
           ("Pharmacy", "PHARMACY", "CleanWhite", "SM_LO_AwningTeal", [till, ("PharmacyShelf", "SM_LO_ShelfMeds", lx, ly, lyaw)]),
           ("Liquor", "LIQUOR", "Brick", "SM_LO_AwningRed", [till, ("LiquorShelf", "SM_LO_ShelfBottles", lx, ly, lyaw)]))
    for i, (kind, title, paint, awning, robs) in enumerate(row):
        x, y = -100 + i * 1650, -1800
        lots.take(x, y, 1500, 1100)
        storefront(b, kind, title, paint, awning, x, y, 90, robs)
    # Offices behind the shops: a safe and a server room
    lots.take(1600, -4400, 2200, 2200)
    isl.building(b, "SM_LO_IsleOffice5", 1600, -4400, 90, F + "/Shops/Offices", "HotelMint")
    ox, oy = local(1600, -4400, 90, *kit.loot_spot("SM_LO_IsleOffice5", 2)[:2])
    target(b, None, "OfficeSafe", "SM_LO_Safe", ox, oy, kit.floor_z(2), 0)
    ox, oy = local(1600, -4400, 90, *kit.loot_spot("SM_LO_IsleOffice5", 4)[:2])
    target(b, None, "OfficeServer", "SM_LO_ShelfTech", ox, oy, kit.floor_z(4), 0)
    x, y = 9900, -1800
    lots.take(x, y, 1500, 1100)
    storefront(b, "Electronics", "ELECTRONICS", "Concrete", "SM_LO_AwningTeal", x, y, 90,
               [till, ("TechShelf", "SM_LO_ShelfTech", lx, ly, lyaw)])


def gas_station(b, lots):
    """Gas station on the avenue, block C-N1: canopy, pumps and a kiosk with a till."""
    f = F + "/Gas"
    gx, gy = 7000, -2300
    lots.take(gx + 400, gy - 300, 4200, 3600)
    b.box(gx, gy, 3 + Z, 3400, 2600, 6, "Asphalt", f)
    b.box(gx, gy, 470, 3200, 2200, 40, "CarWhite", f)
    b.box(gx, gy, 440, 3220, 2220, 20, "CarRed", f, solid=False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(gx + sx * 1300, gy + sy * 800, 230, 40, 40, 460, "Steel", f)
    for sx in (-1, 1):
        b.box(gx + sx * 600, gy, 80, 120, 70, 160, "CarRed", f)
        b.box(gx + sx * 600, gy, 170, 90, 50, 30, "GlowWarm", f, solid=False)
    b.point(gx, gy, 420, (1.0, 0.95, 0.85), 6000, 1800, f)
    b.text("GAS", gx, gy + 1120, 470, 90, 120, (255, 90, 70), f)
    kx, ky = gx + 2300, gy - 1100
    isl.building(b, "SM_LO_IsleShackB", kx, ky, 90, f, "HotelMint")
    px, py = local(kx, ky, 90, -120, -250)
    target(b, None, "ShopTill", "SM_LO_Till", px, py, kit.FLOOR, 90)
    b.prop("SM_LO_CarA", gx - 600, gy + 400, isl.ROAD, 0, f)


def clinic(b, lots):
    """Clinic, block C-S1, front to the avenue (-Y), with the medical post outside."""
    f = F + "/Clinic"
    cx, cy = 8250, 3000
    lots.take(cx - 400, cy - 300, 4000, 3800)
    isl.building(b, "SM_LO_IsleOffice3", cx, cy, -90, f, "CleanWhite", ("PharmacyShelf", "SM_LO_ShelfMeds"), random.Random(5))
    fy = cy - 900
    sign_band(b, cx - 450, fy, 330, -90, 800, "GlowGreen", "CLINIC", (140, 255, 160), f, 170)
    station(b, "BP_MedicalPost", "MedicalPost", 6500, 1400, -90)
    b.prop("SM_LO_CarA", 9800, 1300, isl.ROAD, 0, f)


def freight_yard(b, lots):
    """Industrial block D-N1: warehouse, containers, the three test targets, the fence."""
    f = F + "/Yard"
    lots.take(15700, -3250, 7400, 5300)
    b.box(15700, -3250, Z + 8, 7100, 5100, 4, "Concrete", f)
    isl.building(b, "SM_LO_IsleWarehouse", 17300, -3250, 180, f, "Siding")
    for name, objective, y, tag in (("SupplyTarget_Freight", "FreightCage", -1700, "Test1"),
                                    ("SupplyTarget_Fuel", "FuelDepot", -3400, "Test2"),
                                    ("SupplyTarget_Cold", "ColdStore", -5100, "Test3")):
        a = b.spawn(b.c["BP_SupplyTarget"], 12600, y, Z + 50, 0, G, name)
        a.set_editor_property("objective_id", objective)
        a.set_editor_property("tags", [unreal.Name(tag), unreal.Name(TAG)])
    for y in (-3700, -3400, -3100):
        b.prop("SM_LO_Tank", 12250, y, 0, 180, f)
    b.box(12250, -5100, 160, 260, 700, 320, "Concrete", f)
    b.text("FREIGHT 7", 12300, -1700, 330, 0, 60, (255, 190, 90), f)
    b.text("FUEL", 12450, -3400, 380, 0, 70, (255, 120, 70), f)
    b.text("COLD STORE", 12400, -5100, 380, 0, 50, (160, 220, 255), f)
    for i, (x, y, mat, level) in enumerate(((14300, -5000, "FreightTeal", 0), (14300, -5000, "Rust", 1), (14300, -4100, "FreightOchre", 0),
                                            (14900, -2900, "Rust", 0), (14900, -2900, "FreightTeal", 1))):
        b.container(x, y, mat, 90, level)
    station(b, "BP_Fence", "Fence", 13500, -1100, 90)
    # Security on the freight cage and the fuel depot (the Sneak test finds the nearest of each to Test1)
    for label, cls, x, y, z, yaw in (("AlarmPanel_Freight", "BP_AlarmPanel", 13300, -2300, 60, 90),
                                     ("Camera_Freight", "BP_SecurityCamera", 12300, -1250, 320, -45),
                                     ("AlarmPanel_Fuel", "BP_AlarmPanel", 13300, -4000, 60, 90),
                                     ("Camera_Fuel", "BP_SecurityCamera", 12300, -2950, 320, -45)):
        if z > 100:  # a post behind the camera (not through it: the camera looks from its head)
            b.box(x - 60, y + 60, z / 2, 24, 24, z, "Steel", f)
        station(b, cls, label, x, y, yaw, z)
    lo_hubs.loop(b, "Worker", 13100, -5500, 15200, -1300, 3, 120)


def motor_pool(b, lots):
    """Block D-S1: a parking lot with the motor pool terminal, and a locked storeroom (green key)."""
    import lo_underworks as uw
    f = F + "/MotorPool"
    lots.take(15700, 3250, 7400, 5300)
    b.box(15700, 3250, Z + 8, 7100, 5100, 4, "Asphalt", f)
    for i in range(5):
        b.box(13900 + i * 800, 2100, Z + 11, 20, 700, 1, "White", f, solid=False)
    station(b, "BP_MotorPool", "City_MotorPool", 12700, 3300, 0)
    b.text("MOTOR POOL", 12450, 3300, 330, 0, 80, (240, 220, 170), f)
    for i, name in enumerate(("SM_LO_CarB", "SM_LO_CarC", "SM_LO_CarA")):
        b.prop(name, 14300 + i * 1600, 1700, isl.ROAD, 90, f)
    # Storeroom: concrete room, door in the west wall facing the lot, a rack behind it
    sx, sy, w, d, h = 18000, 4700, 700, 900, 320
    f2 = F + "/Storeroom"
    b.box(sx, sy, Z + 5, w, d, 10, "Concrete", f2)
    b.box(sx + w / 2, sy, h / 2, 24, d, h, "Concrete", f2)
    for s in (-1, 1):
        b.box(sx, sy + s * d / 2, h / 2, w, 24, h, "Concrete", f2)
        b.box(sx - w / 2, sy + s * (uw.GAP_W / 2 + (d / 2 - uw.GAP_W / 2) / 2), h / 2, 24, d / 2 - uw.GAP_W / 2, h, "Concrete", f2)
    b.box(sx - w / 2, sy, (uw.GAP_H + h) / 2, 24, uw.GAP_W, h - uw.GAP_H, "Concrete", f2)
    b.box(sx, sy, h + 10, w + 40, d + 40, 20, "Roof", f2)
    b.box(sx - w / 2 - 14, sy, uw.GAP_H + 14, 4, uw.GAP_W + 30, 10, "GlowGreen", f2, solid=False)
    b.text("STORE 1", sx - w / 2 - 18, sy, uw.GAP_H + 52, 180, 34, (235, 235, 225), f2)
    b.point(sx, sy, h - 40, (0.55, 1.0, 0.6), 2200, 650, f2)
    door = b.spawn(unreal.LOKeyDoor, sx - w / 2, sy, kit.FLOOR + 126, 180, G, "KeyDoor_Storeroom")
    door.set_editor_property("objective_id", "KeyRoomGreen")
    door.set_editor_property("required_key", "KeyGreen")
    door.set_editor_property("tags", [unreal.Name("KeyDoor_Storeroom"), unreal.Name(TAG)])
    door.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_KeyDoorGreen"))
    door.get_editor_property("sign").set_text("")
    door.set_editor_property("status_brightness", 0.5)
    target(b, "UW_StoreRack", "UWStoreRack", "SM_LO_StorageRack", sx + 150, sy, kit.FLOOR, 180, locked_by=door)
    lots.take(sx, sy, w + 400, d + 400)


def sell_spots(b, lots):
    """Five fence spots on street corners, fronts to the street."""
    for i, (x, y, yaw) in enumerate(((-2400, -9600, 0), (4100, 9600, 0), (10600, -9600, 0), (-2400, 9600, 0), (16000, 7450, -90))):
        b.spawn(unreal.LOSellSpot, x, y, Z + 50, yaw, G + "/SellSpots", "SellSpot_%d" % (i + 1)).tags = [unreal.Name(TAG)]
        lots.take(x, y, 500, 500)


# ---------------------------------------------------------------- filler and life

def filler(b, lots, lines, rng):
    def choose(g):
        r = g.random()
        if r < 0.2:
            loot = ("ShopSafe", "SM_LO_Safe") if g.random() < 0.5 else ("TechShelf", "SM_LO_ShelfTech")
            return g.choice(("SM_LO_IsleOffice3", "SM_LO_IsleOffice5")), g.choice(WALLS), loot if g.random() < 0.5 else None
        if r < 0.75:
            return g.choice(("SM_LO_IsleFlat3", "SM_LO_IsleFlat4", "SM_LO_IsleFlat2")), g.choice(WALLS), ("FlatStash", "SM_LO_Dresser") if g.random() < 0.45 else None
        return "SM_LO_IsleHouse2", g.choice(WALLS), ("FlatStash", "SM_LO_Dresser") if g.random() < 0.4 else None

    def small(g):
        name = g.choice(("SM_LO_IsleHouse2", "SM_LO_IsleHouse2", "SM_LO_IsleShackA", "SM_LO_IsleShackB", "SM_LO_IsleFlat2"))
        return name, g.choice(WALLS), ("FlatStash", "SM_LO_Dresser") if g.random() < 0.3 else None

    before = len(lots.taken)
    for bx0, bx1 in XS:
        for by0, by1 in YS:
            isl.fill(b, lots, lines, (bx0, bx1, by0, by1), 1750, choose, F + "/Blocks", rng, 0.95)
    for bx0, bx1 in XS:   # second pass: houses and shops in the gaps the big ones left
        for by0, by1 in YS:
            isl.fill(b, lots, lines, (bx0, bx1, by0, by1), 1250, small, F + "/Blocks", rng, 0.9)
    return len(lots.taken) - before


def street_life(b, rng, stations):
    f = F + "/Street"

    def open_spot(x, y, r=700):
        return all(math.hypot(x - sx, y - sy) > r for sx, sy in stations)

    # Palms along the avenue, lamps along the cross streets
    for x in range(-6400, 18000, 1600):
        for s in (-1, 1):
            if min(abs(x - sx) for sx in STREETS_X) > 900 and open_spot(x, s * 820):
                b.prop("SM_LO_PalmA" if (x // 1600 + s) % 3 else "SM_LO_PalmB", x, s * 820, 0, x % 360, f, scale=0.95 + (x // 1600 % 4) * 0.08)
    for y0 in STREETS_Y:
        for x in range(-7400, 19500, 2400):
            for s in (-1, 1):
                if min(abs(x - sx) for sx in STREETS_X) > 900 and open_spot(x, y0 + s * 820):
                    b.prop("SM_LO_Lamp", x, y0 + s * 820, isl.ROAD + 10, -90 * s, f)
    for x0 in STREETS_X:
        for y in range(-12000, 12500, 2400):
            for s in (-1, 1):
                if min(abs(y - sy) for sy in STREETS_Y + (0,)) > 900 and open_spot(x0 + s * 770, y):
                    b.prop("SM_LO_Lamp", x0 + s * 770, y, isl.ROAD + 10, 180 if s > 0 else 0, f)
    # Parked cars on the cross streets
    for i in range(16):
        y0 = rng.choice(STREETS_Y)
        x = rng.uniform(-6500, 18500)
        if min(abs(x - sx) for sx in STREETS_X) < 1200:
            continue
        s = rng.choice((-1, 1))
        b.prop(rng.choice(("SM_LO_CarA", "SM_LO_CarB", "SM_LO_CarC")), x, y0 + s * 440, isl.ROAD, 0 if s > 0 else 180, f)
    # People on the pavements
    lo_hubs.loop(b, "Settler", -6400, -900, 17500, 900, 10)
    lo_hubs.loop(b, "Settler", -800, -6000, 4300, 6000, 4)
    lo_hubs.loop(b, "Settler", 5700, -7100, 10800, 7100, 4)
    lo_hubs.loop(b, "Settler", -6800, 7200, 4300, 12200, 3)
    lo_hubs.loop(b, "Settler", 5700, -12200, 19200, -7200, 3)


def zone(b):
    x0, x1, y0, y1 = AREA
    v = b.spawn(unreal.LOZoneVolume, (x0 + x1) / 2, (y0 + y1) / 2, 1000, 0, G + "/Zones", "Zone_GateCity")
    v.set_editor_property("zone_id", "GateCity")
    v.set_editor_property("priority", 2)
    v.get_editor_property("box").set_box_extent(unreal.Vector((x1 - x0) / 2, (y1 - y0) / 2, 3000))


def add_new_city(b):
    """After every older layer. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    for a in everything:
        if str(a.get_folder_path()) == F + "/Retired":   # first version kept the old layers' tags here
            a.set_folder_path("Backdrop/Retired")
        elif str(a.get_folder_path()).startswith((F + "/", G)) or str(a.get_folder_path()) == F:
            b.actors.destroy_actor(a)
    if not isl.GLASS[0]:
        isl.GLASS[0] = unreal.EditorAssetLibrary.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")
    # Keep the island's loot labels unique: carry on its numbering
    isl.COUNT.clear()
    for a in b.actors.get_all_level_actors():
        label = a.get_actor_label()
        if label.startswith("Isle") and isinstance(a, unreal.LOInteractableActor):
            head = label.rstrip("0123456789")
            n = label[len(head):]
            if n:
                key = head[4:]
                isl.COUNT[key] = max(isl.COUNT.get(key, 0), int(n))
    gone, lost, mowed = clear_old(b)
    npcs = {a.get_name() for a in b.actors.get_all_level_actors() if isinstance(a, unreal.LOAmbientNpc)}
    rng = random.Random(41)
    lots = isl.Lots()
    lots.taken = []
    lines = []
    ground(b, lots, lines)
    police(b, lots)
    bank_square(b, lots)
    market(b, lots)
    shops(b, lots)
    gas_station(b, lots)
    clinic(b, lots)
    freight_yard(b, lots)
    motor_pool(b, lots)
    sell_spots(b, lots)
    built = filler(b, lots, lines, rng)
    stations = [(-4900, -1500), (400, 1250), (3300, 1250), (6500, 1400), (13500, -1100), (12700, 3300)]
    street_life(b, rng, stations)
    for a in b.actors.get_all_level_actors():   # the walkers lo_hubs placed for the city, into the city's folder
        if isinstance(a, unreal.LOAmbientNpc) and a.get_name() not in npcs:
            a.set_folder_path(F + "/People")
    zone(b)
    b.box(1500, 0, -3150, 10, 10, 10, "Concrete", F, solid=False).tags = [unreal.Name(TAG)]
    log("new city: {} old actors cleared ({} tags kept on a marker), {} tufts mowed, {} filler buildings".format(gone, len(lost), mowed, built))
    return True
