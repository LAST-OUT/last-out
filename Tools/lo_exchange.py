"""LAST OUT: the Harbour Exchange in Raven's Bay. A bank with a jeweller's hall and a vault, and the sound of the sea.

Hall: x -7610..-7020, y 3205..3845, entrance at y = 3400 from the coast road. Vault: y 3875..4295 behind the drilled door.
"""
import math
import random
import unreal

from lo_model import Model, wanted
import lo_city

TAG = "LO_Exchange1"
FLOOR = 11


def models(mats):
    if wanted("SM_LO_VaultDrill"):
        m = Model()  # Magnetic-base core drill clamped to a door. The door face is x 0, the drill sticks out on +X
        m.box(26, 0, -30, 44, 34, 16, "FreightOchre", bevel=2).box(26, 0, -39, 46, 36, 3, "Char", bevel=0.5)
        m.box(30, 0, -6, 9, 9, 34, "Steel", bevel=1).box(30, 0, 12, 14, 18, 10, "Steel", bevel=1)
        m.cyl(48, 0, 10, 15, 52, "FreightOchre", axis="x", seg=20).cyl(76, 0, 10, 12, 6, "Char", axis="x", seg=20)
        for i in range(6):
            m.box(48 - 18 + i * 7, 0, 25.5, 3, 20, 2, "Char", bevel=0)
        m.cyl(14, 0, 10, 8, 18, "Steel", axis="x", seg=16).cyl(3, 0, 10, 5, 6, "Char", axis="x", seg=12)
        m.box(52, -19, 10, 26, 6, 6, "Char", bevel=1).box(64, -22, 10, 6, 10, 10, "Rubber", bevel=1)
        m.box(70, 13, 18, 2, 8, 5, "GlowGreen", bevel=0)
        m.cyl(80, 0, -10, 1.6, 40, "Rubber", seg=8, pitch=20)
        m.save("SM_LO_VaultDrill", mats, False)
    if not wanted("SM_LO_VaultDoor"):
        return
    m = Model()  # Round steel door, outside face on +X. 170 wide, 250 high, pivot in the middle
    m.box(-4, 0, 0, 16, 168, 248, "Steel", bevel=3).cyl(10, 0, 0, 76, 18, "Steel", axis="x", seg=40).cyl(21, 0, 0, 60, 6, "Char", axis="x", seg=40)
    m.ring(22, 0, 0, 66, 4, "Steel", axis="x").ring(40, 0, 0, 27, 3, "Steel", axis="x").cyl(30, 0, 0, 7, 24, "Steel", axis="x", seg=16)
    for i in range(5):
        a = i * math.tau / 5
        m.cyl(40, math.sin(a) * 18, math.cos(a) * 18, 2.4, 36, "Steel", seg=10, roll=math.degrees(a))
        m.ball(40, math.sin(a) * 36, math.cos(a) * 36, 5, "Char")
    for i in range(16):
        a = i * math.tau / 16
        m.cyl(20, math.sin(a) * 70, math.cos(a) * 70, 3.4, 6, "Char", axis="x", seg=10)
    for z in (-80, 80):
        m.cyl(8, -80, z, 9, 40, "Char", seg=14)
        for y in (30, 60):
            m.cyl(-4, 84, z * 0.5 + y - 45, 6, 14, "Steel", axis="y", seg=12)
    m.box(22, 52, 70, 6, 30, 40, "Char").box(26, 52, 76, 2, 22, 14, "GlowGreen", bevel=0)
    m.save("SM_LO_VaultDoor", mats, False)

    rng = random.Random(5)
    m = Model()  # Jeweller's case, front on +X, pivot 50 above the floor like every supply target
    m.box(0, 0, -8, 78, 128, 84, "WarmWood", bevel=2).box(0, 0, -44, 84, 134, 12, "Char").box(0, 0, 36, 80, 130, 4, "CarBlue", bevel=0)
    for x in (-38, 38):
        for y in (-63, 63):
            m.box(x, y, 58, 2.5, 2.5, 42, "GoldMetal", bevel=0)
    for y in (-63, 63):
        m.box(0, y, 79, 78, 2.5, 2.5, "GoldMetal", bevel=0).box(0, y, 38, 78, 2.5, 2.5, "GoldMetal", bevel=0)
    for x in (-38, 38):
        m.box(x, 0, 79, 2.5, 128, 2.5, "GoldMetal", bevel=0)
    m.box(0, 0, 77, 70, 6, 2, "GlowLamp", bevel=0)
    for i in range(5):
        y = -48 + i * 24
        m.cyl(-14, y, 50, 6, 24, "Char", seg=14, top=3.5).ring(-14, y, 52, 6.4, 1, "GoldMetal").ball(-7, y, 49, 1.8, rng.choice(("CarRed", "GlowBlue", "Green")))
        m.box(16, y, 40, 16, 16, 5, "White", bevel=1).ring(16, y, 45, 3.2, 0.7, "GoldMetal", axis="y").ball(16, y, 49, 1.5, rng.choice(("GlowBlue", "CarRed", "GlowLamp")))
    m.save("SM_LO_GlassCase", mats, False)

    m = Model()  # Rack of gold bars
    for z in (-44, 2, 48):
        m.box(0, 0, z, 70, 150, 5, "Steel")
        for layer in range(2):
            for i in range(7 - layer):
                for x in (-18, 18):
                    m.prism([(-14, 0), (14, 0), (11, 9), (-11, 9)], x, -60 + i * 20 + layer * 10, z + 3 + layer * 9.5, 15, "GoldMetal")
    for x in (-34, 34):
        for y in (-74, 74):
            m.box(x, y, 18, 5, 5, 136, "Char", bevel=0.5)
    m.save("SM_LO_GoldRack", mats, False)

    m = Model()  # Pallet table of bank notes
    m.box(0, 0, -10, 76, 150, 5, "Steel").box(0, 0, -40, 70, 140, 5, "Steel")
    for x in (-34, 34):
        for y in (-70, 70):
            m.box(x, y, -28, 5, 5, 44, "Char", bevel=0.5)
    for layer in range(4):
        for i in range(8):
            for x in (-24, 0, 24):
                if layer < 3 or rng.random() < 0.45:
                    m.box(x + rng.uniform(-1, 1), -60 + i * 17 + rng.uniform(-1, 1), layer * 9 - 3, 21, 14, 8, "NoteGreen", yaw=rng.uniform(-4, 4), bevel=0.5).box(x, -60 + i * 17, layer * 9 - 3, 5, 14.6, 8.4, "White", bevel=0)
    m.save("SM_LO_CashTable", mats, False)

    m = Model()  # Wall of deposit boxes, front on +X
    m.box(-10, 0, 60, 40, 230, 220, "Steel", bevel=2)
    for i in range(8):
        for k in range(9):
            y, z = -98 + i * 28, -36 + k * 24
            if (i, k) in ((2, 4), (5, 6)):
                m.box(10, y, z, 3, 26, 22, "Char", bevel=0).box(23, y - 12, z, 24, 2, 21, "Steel", bevel=0)
            else:
                m.box(11, y, z, 3, 26, 22, "Steel", bevel=0.8).cyl(13.5, y + 7, z, 2, 2, "GoldMetal", axis="x", seg=10)
    m.save("SM_LO_DepositBoxes", mats, False)


def add_exchange_light(b):
    """Second pass: calmer light indoors, and the small sign in front of the columns."""
    if any(a.actor_has_tag("LO_Exchange2") for a in b.actors.get_all_level_actors()):
        return False
    for a in list(b.actors.get_all_level_actors()):
        at, where = a.get_actor_location(), str(a.get_folder_path())
        if where == "Bay/Exchange" and isinstance(a, unreal.PointLight):
            light = a.point_light_component
            light.set_intensity(light.get_editor_property("intensity") * (0.3 if at.x < -7640 else 0.13))
        elif where == "Gameplay/Exchange":
            a.set_editor_property("status_brightness", 0.6)
        elif where == "Bay/Exchange" and abs(at.z - 335) < 12 and at.x < -7640 and at.y > 3600 and not isinstance(a, unreal.PointLight):
            a.add_actor_world_offset(unreal.Vector(-34, 0, 0), False, False)
    b.box(0, 0, -3100, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = ["LO_Exchange2"]
    return True


def add_exchange(b, sea):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    for a in list(b.actors.get_all_level_actors()):
        at, where = a.get_actor_location(), str(a.get_folder_path())
        if (where == "Bay/Hotels" and at.y > 3700) or (where == "Bay/Front" and abs(at.x + 7700) < 3 and 3120 < at.y < 4340):
            b.actors.destroy_actor(a)
    f = "Bay/Exchange"
    x0, x1, y0, y1 = -7640, -6990, 3175, 4325
    b.box((x0 + x1) / 2, (y0 + y1) / 2, 8, x1 - x0, y1 - y0, 6, "Marble", f)
    wall = "HotelCream"

    def front(y, size, z0=0, z1=400, mat=None):
        b.box(x0 + 15, y, (z0 + z1) / 2, 30, size, z1 - z0, mat or wall, f)
    # Front: door 3300..3500, two windows in the hall, a blind wall at the vault
    front(3205, 60)
    front(3265, 70, 300)
    front(3265, 70, 0, 300)
    front(3400, 200, 290)
    front(3525, 50)
    front(3680, 260, 0, 90)
    front(3680, 260, 300)
    front(3680, 260, 90, 300, "ShopGlass")
    front(4067, 515)
    b.box(x1 - 15, (y0 + y1) / 2, 200, 30, y1 - y0, 400, wall, f)
    for y in (y0 + 15, y1 - 15):
        b.box((x0 + x1) / 2, y, 200, x1 - x0, 30, 400, wall, f)
    # Wall between hall and vault, with the doorway at x = -7130
    b.box((x0 + 30 - 7215) / 2, 3860, 200, -7215 - x0 - 30, 30, 400, "Steel", f)
    b.box((-7045 + x1 - 30) / 2, 3860, 200, x1 - 30 + 7045, 30, 400, "Steel", f)
    b.box(-7130, 3860, 331, 170, 30, 138, "Steel", f)
    # Upper storeys (closed), cornices, columns
    b.box((x0 + x1) / 2, (y0 + y1) / 2, 410, x1 - x0, y1 - y0, 20, "White", f)
    b.box((x0 + x1) / 2, (y0 + y1) / 2, 720, x1 - x0, y1 - y0, 600, wall, f)
    for z, out, h in ((415, 70, 40), (1010, 70, 40), (1050, 36, 40)):
        b.box((x0 + x1) / 2, (y0 + y1) / 2, z, x1 - x0 + out, y1 - y0 + out, h, "CarWhite", f)
    for i in range(6):
        y = y0 + 70 + i * (y1 - y0 - 140) / 5.0
        if abs(y - 3400) < 130:
            y = 3275 if y < 3400 else 3525
        b.box(x0 - 18, y, 205, 44, 44, 380, "CarWhite", f, shape="Cylinder")
        b.box(x0 - 18, y, 16, 60, 60, 24, "CarWhite", f)
        b.box(x0 - 6, y, 715, 14, 40, 550, "CarWhite", f, solid=False)
        if i < 5:
            for z in (560, 840):
                b.box(x0 - 2, y + 101, z, 8, 110, 170, "ShopGlass", f, solid=False)
                b.box(x0 - 6, y + 101, z - 94, 22, 130, 14, "CarWhite", f, solid=False)
    b.text("HARBOUR EXCHANGE", x0 - 42, 3750, 415, 180, 58, (255, 215, 140), f)
    b.text("JEWELLERS  VAULTS", x0 - 12, 3680, 335, 180, 30, (255, 225, 170), f)
    # Hall furniture: clerk's counter, lamps, rug, skirting
    b.box(-7110, 3290, 66, 60, 150, 110, "WarmWood", f)
    b.box(-7110, 3290, 124, 76, 166, 8, "Marble", f)
    b.box(-7320, 3500, 12, 420, 180, 3, "ClothRed", f, solid=False)
    for x, y in ((-7450, 3400), (-7180, 3400), (-7320, 3700), (-7450, 4085), (-7180, 4085)):
        b.box(x, y, 392, 60, 60, 12, "GlowLamp", f, solid=False)
        b.point(x, y, 350, (1.0, 0.9, 0.74) if y < 3850 else (0.8, 0.92, 1.0), 2600, 700, f)
    for x in (-7440, -7560):
        b.box(x, 3830, 220, 90, 8, 120, "GoldMetal", f, solid=False)
    b.point(x0 - 160, 3400, 330, (1.0, 0.82, 0.55), 4000, 900, f)
    for y in (3290, 3510):
        b.prop("SM_LO_Planter", x0 - 100, y + (-40 if y < 3400 else 40), 8, 0, f, scale=0.6)

    def target(label, objective, art, x, y, yaw, tag, cls=None, sign=""):
        a = b.spawn(cls or b.c["BP_SupplyTarget"], x, y, FLOOR + 50, yaw, "Gameplay/Exchange", label)
        a.set_editor_property("objective_id", objective)
        a.set_editor_property("tags", [tag])
        a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + art))
        a.get_editor_property("sign").set_text(sign)
        return a
    door = target("VaultDoor", "ExchangeVault", "SM_LO_VaultDoor", -7130, 3860, -90, "Vault", unreal.LOVaultDoor)
    door.set_actor_location(unreal.Vector(-7130, 3860, FLOOR + 126), False, False)
    for i, (x, y, yaw) in enumerate(((-7520, 3640, 0), (-7390, 3775, -90), (-7440, 3265, 90), (-7270, 3265, 90))):
        target("GlassCase{}".format(i + 1), "ExchangeCase", "SM_LO_GlassCase", x, y, yaw, "Case" if i == 0 else "Case{}".format(i + 1))
    for label, objective, art, x, y, yaw, tag in (("GoldRack", "ExchangeGold", "SM_LO_GoldRack", -7300, 4235, -90, "Gold"), ("CashTable", "ExchangeCash", "SM_LO_CashTable", -7490, 4235, -90, "Cash"),
                                                  ("DepositBoxes", "ExchangeBoxes", "SM_LO_DepositBoxes", -7590, 4040, 0, "Boxes")):
        target(label, objective, art, x, y, yaw, tag).set_editor_property("locked_by", door)
    # Security: the panel is round the side, so a careful crew can cut it first
    a = b.spawn(b.c["BP_AlarmPanel"], -7300, y0 - 14, 140, -90, "Gameplay/Security", "AlarmPanel_Exchange")
    a.set_editor_property("tags", [TAG])
    b.spawn(b.c["BP_SecurityCamera"], -7050, 3225, 340, 150, "Gameplay/Security", "Camera_Exchange")
    for kind, x, y, route, speed, pause in (("Guard", -7780, 3250, [(-7780, 3950)], 80, 6), ("Worker", -7060, 3290, [(-7060, 3340)], 30, 14)):
        n = b.spawn(unreal.LOAmbientNpc, x, y, 14, 180, "People", "NPC_Exchange")
        n.set_editor_property("kind", kind)
        n.set_editor_property("route", [unreal.Vector(px - x, py - y, 0) for px, py in route])
        n.set_editor_property("speed", speed)
        n.set_editor_property("pause_seconds", pause)
    # The sea, along the whole beach
    for y in (-3600, -1200, 1200, 3600):
        s = b.spawn(unreal.AmbientSound, -10100, y, 0, 0, "Sound", "Amb_Sea")
        c = s.get_editor_property("audio_component")
        c.set_editor_property("sound", sea)
        c.set_editor_property("volume_multiplier", 0.5)
        att = unreal.SoundAttenuationSettings()
        att.set_editor_property("attenuation_shape_extents", unreal.Vector(900, 0, 0))
        att.set_editor_property("falloff_distance", 2200)
        c.set_editor_property("override_attenuation", True)
        c.set_editor_property("attenuation_overrides", att)
    b.box(0, 0, -3100, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    return True
