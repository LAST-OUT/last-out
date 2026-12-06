"""LAST OUT: key rooms in the Underworks below Ashford Reach, and the Operation Board model for houses.

Three rooms open off the east side of the north-south tunnel (x 5335..5665, floor top z -600, ceiling z -250):
  Storeroom   (green key)   y  -1500..-900
  Strongroom  (purple key)  y  -2450..-1700
  Bullion room (gold key)   y  -3600..-2650   the red fuse safe is here
Each door is an ALOKeyDoor; the room's targets have locked_by set to it. Added once (tag LO_KeyRooms1).
Two more open off the east side of the north tunnel (same x, y 700..4000), added once (tag LO_KeyRooms2):
  Armoury     (blue key)    y  1150..1850   gun rack and armoury locker
  Storeroom 2 (green key)   y  2450..3050   a second storeroom
All shapes are our own.
"""
import math
import unreal

from lo_model import Model, wanted

TAG = "LO_KeyRooms1"
TAG2 = "LO_KeyRooms2"
FLOOR = -600
CEIL = -250
WALL_X = 5665          # the tunnel's east wall
X0, X1 = 5680, 6280    # rooms run east from the wall
FOLDER = "Underworks/KeyRooms"
TARGETS = "Gameplay/KeyRooms"

ROOMS = [
    # name, key, door objective, glow material, light colour, y0, y1, sign
    ("Storeroom", "KeyGreen", "KeyRoomGreen", "GlowGreen", (0.55, 1.0, 0.6), -1500, -900, "STORE 1"),
    ("Strongroom", "KeyPurple", "KeyRoomPurple", "GlowPurple", (0.78, 0.6, 1.0), -2450, -1700, "STORE 2"),
    ("Bullion", "KeyGold", "KeyRoomGold", "GlowGold", (1.0, 0.82, 0.5), -3600, -2650, "STORE 3"),
]
NORTH_ROOMS = [
    ("Armoury", "KeyBlue", "KeyRoomBlue", "GlowBlue", (0.55, 0.75, 1.0), 1150, 1850, "ARMOURY"),
    ("Storeroom2", "KeyGreen", "KeyRoomGreen", "GlowGreen", (0.55, 1.0, 0.6), 2450, 3050, "STORE 4"),
]


def objectives(loot):
    return [
        {"Name": "KeyRoomGreen", "DisplayName": "Storeroom Door", "RaidSeconds": 3.0, "RestockSeconds": 900.0, "Loot": []},
        {"Name": "KeyRoomPurple", "DisplayName": "Strongroom Door", "RaidSeconds": 4.0, "RestockSeconds": 1200.0, "Loot": []},
        {"Name": "KeyRoomGold", "DisplayName": "Bullion Room Door", "RaidSeconds": 6.0, "RestockSeconds": 1800.0, "Loot": []},
        {"Name": "UWStoreRack", "DisplayName": "Storeroom Shelves", "RaidSeconds": 8.0, "RestockSeconds": 900.0,
         "Loot": [loot("Wire", 1, 3), loot("PowerCell", 1, 2), loot("PartsCrate", 1, 1, 0.5), loot("SignalModule", 1, 1, 0.4),
                  loot("AmmoLight", 20, 40, 0.5), loot("KeyGreen", 1, 1, 0.1)]},
        {"Name": "UWStoreLocker", "DisplayName": "Storeroom Locker", "RaidSeconds": 8.0, "RestockSeconds": 900.0,
         "Loot": [loot("MedKit", 1, 2), loot("PlateSet", 1, 1, 0.4), loot("FieldOptics", 1, 1, 0.3), loot("KeyPurple", 1, 1, 0.12)]},
        {"Name": "UWStrongBoxes", "DisplayName": "Strongroom Boxes", "RaidSeconds": 10.0, "RestockSeconds": 1200.0,
         "Loot": [loot("Jewellery", 1, 3), loot("CashBrick", 1, 2), loot("SignalModule", 1, 1, 0.3), loot("KeyGold", 1, 1, 0.15)]},
        {"Name": "UWStrongSafe", "DisplayName": "Strongroom Safe", "RaidSeconds": 18.0, "RestockSeconds": 1200.0,
         "Loot": [loot("CashBrick", 2, 4), loot("GoldBar", 1, 1, 0.5), loot("Jewellery", 1, 2, 0.5)]},
        {"Name": "UWGoldRack", "DisplayName": "Bullion Rack", "RaidSeconds": 12.0, "RestockSeconds": 1800.0,
         "Loot": [loot("GoldBar", 1, 1), loot("GoldBar", 1, 1), loot("GoldBar", 1, 1, 0.5)]},
        {"Name": "UWGoldCash", "DisplayName": "Bullion Cash Table", "RaidSeconds": 9.0, "RestockSeconds": 1800.0,
         "Loot": [loot("CashBrick", 2, 4)]},
        {"Name": "UWFuseSafe", "DisplayName": "Fuse Safe", "RaidSeconds": 20.0, "RestockSeconds": 1800.0,
         "Loot": [loot("FuseRed", 1, 1), loot("GoldBar", 1, 1, 0.4)]},
    ]


def models(mats):
    for name, glow in (("SM_LO_KeyDoorGreen", "GlowGreen"), ("SM_LO_KeyDoorBlue", "GlowBlue"), ("SM_LO_KeyDoorPurple", "GlowPurple"),
                       ("SM_LO_KeyDoorGold", "GlowGold")):
        if not wanted(name):
            continue
        m = Model()  # Steel security door, outside face on +X. 170 wide, 250 high, pivot in the middle
        m.box(0, 0, 0, 14, 168, 248, "Steel", bevel=2)
        for z in (-62, 62):
            m.box(8, 0, z, 3, 140, 96, "Steel", bevel=1.5)
        m.box(9, 0, 0, 2, 168, 14, glow, bevel=0)
        m.box(9, 0, 116, 2, 168, 6, glow, bevel=0)
        m.box(11, 58, 14, 6, 24, 36, "Char").box(14.5, 58, 22, 1, 16, 8, glow, bevel=0)
        m.cyl(13, 58, 2, 4.5, 5, "GoldMetal", axis="x", seg=14)
        m.box(16, 66, -24, 4, 4, 46, "Steel", bevel=1)
        for z in (-20, -28):
            m.box(14, 66, z, 8, 4, 4, "Steel", bevel=1)
        for y, z in ((-74, 110), (74, 110), (-74, -110), (74, -110)):
            m.cyl(9, y, z, 3, 3, "Char", axis="x", seg=10)
        m.box(-8, 0, 0, 2, 168, 248, "Steel", bevel=0)
        m.save(name, mats, False)

    if wanted("SM_LO_OpsBoard"):
        m = Model()  # Rolling ops board: whiteboard steps on the left, cork and city map on the right. Front +X, centred, floor at z -110
        for y in (-82, 82):
            m.box(0, y, -10, 5, 5, 192, "Steel", bevel=1)
            m.box(0, y, -104, 56, 6, 6, "Steel", bevel=1)
            for x in (-24, 24):
                m.ball(x, y, -108, 3, "Char")
        m.box(0, 0, 20, 4, 160, 132, "CleanWhite", bevel=0.5)
        for z in (87, -47):
            m.box(0, 0, z, 6, 166, 4, "Steel", bevel=0.5)
        m.box(6, 0, -52, 12, 150, 3, "Steel", bevel=0.5)
        for y, mat in ((-50, "CarRed"), (-38, "Char"), (-26, "CarBlue")):
            m.box(8, y, -49, 3, 10, 2, mat, bevel=0.3)
        # Steps list, marker lines and arrows on the whiteboard half
        m.box(2.3, -42, 74, 0.4, 56, 5, "CarRed", bevel=0)
        for i in range(5):
            z = 56 - i * 20
            m.box(2.3, -56, z, 0.4, 6, 6, "Char", bevel=0).box(2.3, -34, z, 0.4, 34, 2.4, "Char", bevel=0)
        m.box(2.3, -2, 20, 0.4, 14, 2.4, "CarRed", bevel=0).box(2.3, 4, 23, 0.4, 5, 2.4, "CarRed", bevel=0, roll=40).box(2.3, 4, 17, 0.4, 5, 2.4, "CarRed", bevel=0, roll=-40)
        # Cork and map half
        m.box(2.4, 44, 20, 0.8, 70, 120, "Beach", bevel=0)
        m.box(3.0, 44, 30, 0.5, 58, 66, "Paint", bevel=0)
        for y, z in ((30, 40), (46, 22), (58, 46), (36, 12)):
            m.box(3.3, y, z, 0.3, 10, 1.4, "Asphalt", bevel=0)
        for y, z in ((22, 70), (58, 72), (68, -22), (24, -24), (46, -30)):
            m.box(3.6, y, z, 0.4, 16, 13, "CleanWhite", bevel=0).box(3.9, y, z + 1, 0.3, 12, 8, "Char", bevel=0)
            m.ball(4.4, y, z + 6, 1.4, "CarRed")
        for y0, z0, y1, z1 in ((22, 70, 44, 30), (58, 72, 44, 30), (24, -24, 44, 30), (68, -22, 44, 30)):
            dy, dz = y1 - y0, z1 - z0
            length = (dy * dy + dz * dz) ** 0.5
            m.box(4.2, (y0 + y1) / 2, (z0 + z1) / 2, 0.2, length, 0.6, "CarRed", bevel=0, roll=-math.degrees(math.atan2(dz, dy)))
        m.save("SM_LO_OpsBoard", mats, False)

    if wanted("SM_LO_HousePlan"):
        m = Model()  # Framed blueprint for the house wall: 130 wide, 95 tall, front +X, centred
        m.box(0, 0, 0, 4, 130, 95, "WarmWood", bevel=1)
        m.box(2.2, 0, 0, 0.6, 118, 83, "Blue", bevel=0)
        # The floor plan in white lines: outer walls, rooms, a door swing and a dimension line
        for y, z, w, h in ((0, 30, 90, 1.2), (0, -30, 90, 1.2), (-45, 0, 1.2, 61), (45, 0, 1.2, 61),
                           (-10, 0, 1.2, 61), (17, 2, 55, 1.2), (-28, -8, 35, 1.2)):
            m.box(2.7, y, z, 0.3, w, h, "CleanWhite", bevel=0)
        m.box(2.7, 0, -36, 0.3, 90, 0.6, "CleanWhite", bevel=0)
        for y in (-45, 45):
            m.box(2.7, y, -36, 0.3, 0.6, 4, "CleanWhite", bevel=0)
        m.box(2.7, 0, 36, 0.3, 40, 3, "CleanWhite", bevel=0)  # title strip
        # Furniture marks: little squares in the rooms
        for y, z in ((-34, 18), (-24, 18), (30, 18), (30, -18), (8, -18)):
            m.box(2.8, y, z, 0.3, 7, 7, "CleanWhite", bevel=0)
        # Push pins at the corners
        for y, z in ((-58, 40), (58, 40), (-58, -40), (58, -40)):
            m.ball(4.2, y, z, 1.6, "CarRed")
        m.save("SM_LO_HousePlan", mats, False)


GAP_W, GAP_H = 180, 260


def _cut_wall(b, wall_y, y_lo, y_hi, rooms):
    """Replaces the tunnel's east wall box (centred on wall_y) with one that has a doorway into each room."""
    for a in list(b.actors.get_all_level_actors()):
        p = a.get_actor_location()
        if str(a.get_folder_path()) == "Underworks/Walls" and abs(p.x - WALL_X) < 3 and abs(p.y - wall_y) < 3:
            b.actors.destroy_actor(a)
    gaps = sorted(((y0 + y1) / 2 for _, _, _, _, _, y0, y1, _ in rooms))
    mid_z, full_h = -350, 500
    edges = [y_lo]
    for g in gaps:
        edges += [g - GAP_W / 2, g + GAP_W / 2]
    edges.append(y_hi)
    for i in range(0, len(edges), 2):
        y0, y1 = edges[i], edges[i + 1]
        b.box(WALL_X, (y0 + y1) / 2, mid_z, 30, y1 - y0, full_h, "Concrete", FOLDER)
    for g in gaps:
        top = FLOOR + GAP_H
        b.box(WALL_X, g, (top + mid_z + full_h / 2) / 2, 30, GAP_W, mid_z + full_h / 2 - top, "Concrete", FOLDER)


def _room(b, name, key, objective, glow, colour, y0, y1, sign):
    """Shell, lights, sign and key door of one room east of the tunnel. Returns the door."""
    cy = (y0 + y1) / 2
    f = FOLDER
    # Shell: floor, ceiling, back wall, side walls
    b.box((X0 + X1) / 2, cy, FLOOR - 15, X1 - X0 + 30, y1 - y0 + 30, 30, "Concrete", f)
    b.box((X0 + X1) / 2, cy, CEIL + 15, X1 - X0 + 30, y1 - y0 + 30, 30, "Concrete", f)
    b.box(X1 + 15, cy, (FLOOR + CEIL) / 2, 30, y1 - y0 + 60, CEIL - FLOOR + 60, "Concrete", f)
    for y in (y0 - 15, y1 + 15):
        b.box((X0 + X1) / 2, y, (FLOOR + CEIL) / 2, X1 - X0 + 30, 30, CEIL - FLOOR + 60, "Concrete", f)
    # Steel lining, a glowing stripe and a caged lamp in the key's colour
    b.box(X1 - 2, cy, FLOOR + 60, 4, y1 - y0, 120, "Steel", f, solid=False)
    b.box(X1 - 3, cy, FLOOR + 128, 3, y1 - y0, 8, glow, f, solid=False)
    b.box((X0 + X1) / 2, cy, CEIL - 6, 120, 30, 10, "GlowLamp", f, solid=False)
    b.point((X0 + X1) / 2, cy, CEIL - 40, colour, 2200, 650, f)
    # Tunnel side: frame stripe, sign and a lamp over the door
    b.box(WALL_X - 18, cy, FLOOR + GAP_H + 14, 4, GAP_W + 30, 10, glow, f, solid=False)
    b.text(sign, WALL_X - 22, cy, FLOOR + GAP_H + 52, 180, 34, (235, 235, 225), f)
    b.point(WALL_X - 120, cy, FLOOR + GAP_H + 40, colour, 900, 400, f)
    # The door: outside face to the tunnel (-X)
    door = b.spawn(unreal.LOKeyDoor, WALL_X, cy, FLOOR + 126, 180, TARGETS, "KeyDoor_" + name)
    door.set_editor_property("objective_id", objective)
    door.set_editor_property("required_key", key)
    door.set_editor_property("tags", [unreal.Name("KeyDoor_" + name)])
    door.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_KeyDoor" + key[3:]))
    door.get_editor_property("sign").set_text("")
    door.set_editor_property("status_brightness", 0.5)
    return door


def _target(b, label, objective, art, x, y, yaw, door, drill=False):
    a = b.spawn(b.c["BP_SupplyTarget"], x, y, FLOOR + 50, yaw, TARGETS, label)
    a.set_editor_property("objective_id", objective)
    a.set_editor_property("tags", [unreal.Name(label)])
    a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + art))
    a.get_editor_property("sign").set_text("")
    a.set_editor_property("status_brightness", 0.35)
    a.set_editor_property("locked_by", door)
    if drill:
        a.set_editor_property("needs_drill", True)
    return a


def add_key_rooms(b):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    # The tunnel's east wall is one long box: replace it with one that has a doorway into each room.
    _cut_wall(b, -2200, -3700, -700, ROOMS)
    lockers = []
    for name, key, objective, glow, colour, y0, y1, sign in ROOMS:
        lockers.append((name, _room(b, name, key, objective, glow, colour, y0, y1, sign), (y0 + y1) / 2, y0, y1))

    def target(label, objective, art, x, y, yaw, door, drill=False):
        return _target(b, label, objective, art, x, y, yaw, door, drill)

    rooms = {name: (door, cy, y0, y1) for name, door, cy, y0, y1 in lockers}
    door, cy, y0, y1 = rooms["Storeroom"]
    target("UW_StoreRack", "UWStoreRack", "SM_LO_StorageRack", X1 - 70, cy - 150, 180, door)
    target("UW_StoreLocker", "UWStoreLocker", "SM_LO_StorageRack", X1 - 70, cy + 150, 180, door)
    b.prop("SM_LO_Crate", X0 + 120, y0 + 70, FLOOR, 10, FOLDER)
    door, cy, y0, y1 = rooms["Strongroom"]
    target("UW_StrongBoxes", "UWStrongBoxes", "SM_LO_DepositBoxes", X1 - 60, cy, 180, door)
    target("UW_StrongSafe", "UWStrongSafe", "SM_LO_Safe", (X0 + X1) / 2, y0 + 70, 90, door, drill=True)
    door, cy, y0, y1 = rooms["Bullion"]
    target("UW_GoldRack1", "UWGoldRack", "SM_LO_GoldRack", X1 - 70, cy - 220, 180, door)
    target("UW_GoldRack2", "UWGoldRack", "SM_LO_GoldRack", X1 - 70, cy + 60, 180, door)
    target("UW_GoldCash", "UWGoldCash", "SM_LO_CashTable", (X0 + X1) / 2 - 40, y1 - 90, -90, door)
    target("UW_FuseSafe", "UWFuseSafe", "SM_LO_Safe", (X0 + X1) / 2 - 40, y0 + 70, 90, door, drill=True)

    b.box(0, 0, -3100, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    return True


def add_north_rooms(b):
    """The blue-key armoury and a second green-key storeroom, east of the north tunnel. Added once (TAG2)."""
    if any(a.actor_has_tag(TAG2) for a in b.actors.get_all_level_actors()):
        return False
    _cut_wall(b, 2350, 700, 4000, NORTH_ROOMS)
    rooms = {}
    for name, key, objective, glow, colour, y0, y1, sign in NORTH_ROOMS:
        rooms[name] = (_room(b, name, key, objective, glow, colour, y0, y1, sign), (y0 + y1) / 2, y0, y1)
    door, cy, y0, y1 = rooms["Armoury"]
    _target(b, "UW_ArmouryRack", "ArmouryRack", "SM_LO_GunRack", X1 - 60, cy - 120, 180, door)
    _target(b, "UW_ArmouryLocker", "ArmouryLocker", "SM_LO_Locker", (X0 + X1) / 2 + 60, y1 - 60, -90, door)
    b.prop("SM_LO_SupplyCage", X0 + 130, y0 + 90, FLOOR, 0, FOLDER)
    b.prop("SM_LO_PlanAmmoCans", X1 - 80, cy + 220, FLOOR, 180, FOLDER)
    door, cy, y0, y1 = rooms["Storeroom2"]
    _target(b, "UW_StoreRack2", "UWStoreRack", "SM_LO_StorageRack", X1 - 70, cy - 150, 180, door)
    _target(b, "UW_StoreLocker2", "UWStoreLocker", "SM_LO_StorageRack", X1 - 70, cy + 150, 180, door)
    b.prop("SM_LO_Crate", X0 + 120, y1 - 70, FLOOR, -10, FOLDER)
    b.box(0, 0, -3110, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG2]
    return True
