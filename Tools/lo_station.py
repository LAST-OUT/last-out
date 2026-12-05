"""LAST OUT: the BLUEFOR forward post in Raven's Gate, made walk-in.

The old solid blue block at (-2100, -1900) becomes a station you enter from the street (front wall y -1650):
  Lobby       y -1670..-2130   benches, wanted board, planters
  Counter     y -2160          wood counter under a wire-mesh cage, REGISTRATION and INFORMATION windows
  Staff room  y -2190..-2630   duty officer, desks, equipment rack, badge stash lockers, unit seal
The duty terminal moves onto the counter as the REGISTRATION window. Added once (tag LO_Station1).
All shapes are our own.
"""
import math
import unreal

from lo_model import Model, wanted

TAG = "LO_Station1"
F = "Core/Station"
X0, X1 = -2450, -1750      # outer faces, same width as the old block
Y0, Y1 = -2650, -1650      # back, front
H = 400                    # wall height
T = 20                     # wall thickness
CY = -2160                 # counter line
REG_X, INFO_X = -2260, -1940
WIN = 140                  # window width
COLD = (0.82, 0.9, 1.0)


def models(mats):
    if wanted("SM_LO_DutyWindow"):
        m = Model()  # Counter section with the registration window. Lobby on +X, centred, floor at z -50
        m.box(0, 0, 5, 60, 140, 110, "WarmWood").box(4, 0, 62, 72, 146, 5, "Marble")
        m.box(31, 0, 20, 2, 140, 26, "Blue", bevel=0).box(31.5, 0, 20, 1, 140, 4, "GlowBlue", bevel=0)
        for y in (-70, 70):
            m.box(0, y, 132, 8, 6, 140, "Steel", bevel=1)
        m.box(0, 0, 204, 8, 146, 10, "Steel", bevel=1)
        m.box(-12, -36, 84, 4, 38, 28, "Char", pitch=-12).box(-9.5, -36, 84, 1, 33, 23, "GlowBlue", bevel=0, pitch=-12)
        m.box(-14, -36, 68, 10, 10, 8, "Char")
        m.cyl(22, 44, 66, 6, 3, "GoldMetal", seg=16).ball(22, 44, 70, 4.5, "GoldMetal", rz=3)
        m.box(14, 6, 65.5, 28, 36, 2, "CleanWhite", yaw=8).box(14, 6, 66.8, 20, 2, 0.6, "Char", bevel=0, yaw=8)
        m.cyl(-4, 16, 72, 1, 16, "Char", seg=6, pitch=70)
        m.save("SM_LO_DutyWindow", mats, False)

    if wanted("SM_LO_UnitSeal"):
        m = Model()  # Round unit seal for a wall, face on +X, centred
        m.cyl(0, 0, 0, 72, 6, "Blue", axis="x", seg=40)
        m.ring(3, 0, 0, 68, 3.2, "GoldMetal", axis="x").ring(3, 0, 0, 48, 1.6, "GoldMetal", axis="x")
        for k in range(5):
            a = math.radians(90 + k * 72)
            m.box(4, math.cos(a) * 17, math.sin(a) * 17, 2.4, 13, 36, "GoldMetal", bevel=0.4, roll=90 - math.degrees(a))
        m.cyl(4, 0, 0, 11, 2.4, "GoldMetal", axis="x", seg=5)
        for side in (-1, 1):  # laurel up both sides
            for i in range(9):
                a = math.radians(-70 + i * 16)
                m.ball(4, side * math.cos(a) * 57, math.sin(a) * 57, 4.2, "GoldMetal", ry=2.4, steps=6)
        m.save("SM_LO_UnitSeal", mats, False)

    if wanted("SM_LO_GunRack"):
        m = Model()  # Wall rack of service rifles behind a bar, front +X, floor pivot
        m.box(-6, 0, 105, 6, 210, 170, "Steel").box(-2, 0, 24, 14, 210, 8, "Char").box(10, 0, 30, 30, 210, 6, "Steel")
        for i in range(7):
            y = -84 + i * 28
            m.box(4, y, 46, 8, 7, 30, "Armour").box(4, y, 82, 7, 5, 44, "Char").box(6, y + 4, 92, 6, 5, 16, "Char")
            m.cyl(4, y, 138, 1.6, 52, "Char", seg=8).box(4, y, 104, 9, 6, 10, "Armour")
        m.box(9, 0, 150, 4, 214, 4, "Steel", bevel=0.5)
        for y in (-104, 104):
            m.box(6, y, 105, 10, 4, 172, "Steel", bevel=0.5)
        m.box(10, 92, 150, 4, 8, 12, "GoldMetal", bevel=0.5)
        m.save("SM_LO_GunRack", mats, [(0, 0, 100, 30, 210, 200)])

    if wanted("SM_LO_WantedBoard"):
        m = Model()  # Notice board of wanted posters, face on +X, centred
        m.box(0, 0, 0, 4, 200, 120, "Beach", bevel=0.4)
        for y in (-102, 102):
            m.box(1, y, 0, 6, 6, 128, "Wood", bevel=0.6)
        for z in (-62, 62):
            m.box(1, 0, z, 6, 208, 6, "Wood", bevel=0.6)
        for i, (y, z) in enumerate(((-70, 24), (-22, 28), (26, 22), (72, 26), (-46, -30), (4, -28), (54, -32))):
            m.box(2.6, y, z, 0.8, 36, 46, "CleanWhite", bevel=0, roll=(i % 3 - 1) * 3)
            m.box(3.2, y, z + 6, 0.4, 20, 22, "Char", bevel=0).box(3.2, y, z - 14, 0.4, 26, 2, "CarRed" if i % 2 else "Char", bevel=0)
            m.box(3.2, y, z + 19, 0.4, 24, 4, "CarRed", bevel=0).ball(3.6, y, z + 22, 1.2, "CarRed")
        m.save("SM_LO_WantedBoard", mats, False)


def add_station(b):
    if "-lostationrebuild" in unreal.SystemLibrary.get_command_line().lower():
        for a in list(b.actors.get_all_level_actors()):
            if str(a.get_folder_path()).startswith(F) and not isinstance(a, unreal.LODutyTerminal) or a.actor_has_tag(TAG) \
                    or a.get_actor_label() == "NPC_DutyOfficer":
                b.actors.destroy_actor(a)
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    # Take away the old solid block, its roof and its plinth (Core/Checkpoint, centred on -2100, -1900).
    terminal = None
    for a in list(b.actors.get_all_level_actors()):
        p = a.get_actor_location()
        if isinstance(a, unreal.LODutyTerminal):
            terminal = a
        elif str(a.get_folder_path()) == "Core/Checkpoint" and isinstance(a, unreal.StaticMeshActor) and abs(p.x + 2100) < 3 and abs(p.y + 1900) < 3 \
                and a.static_mesh_component.static_mesh and a.static_mesh_component.static_mesh.get_name() == "Cube" and round(p.z) in (190, 392, 40):
            b.actors.destroy_actor(a)
        elif str(a.get_folder_path()) == "Core/Checkpoint" and abs(p.x + 2100) < 3 and abs(p.y + 1645) < 3 and abs(p.z - 235) < 3:
            b.actors.destroy_actor(a)  # white stripe across the front: split round the doorway below

    def wall_x(x, y0, y1, z0=0, z1=H, mat="Blue", solid=True):
        b.box(x, (y0 + y1) / 2, (z0 + z1) / 2, T, y1 - y0, z1 - z0, mat, F, solid=solid)

    def wall_y(y, x0, x1, z0=0, z1=H, mat="Blue", solid=True):
        b.box((x0 + x1) / 2, y, (z0 + z1) / 2, x1 - x0, T, z1 - z0, mat, F, solid=solid)

    # Shell: front with a doorway, back, sides, roof, floor
    door0, door1, door_h = -2180, -2020, 270
    wall_y(Y1 - T / 2, X0, door0)
    wall_y(Y1 - T / 2, door1, X1)
    wall_y(Y1 - T / 2, door0, door1, door_h, H)
    wall_y(Y0 + T / 2, X0, X1)
    wall_x(X0 + T / 2, Y0, Y1)
    wall_x(X1 - T / 2, Y0, Y1)
    b.box((X0 + X1) / 2, (Y0 + Y1) / 2, H + 12, X1 - X0 + 40, Y1 - Y0 + 40, 24, "CarWhite", F)
    b.box((X0 + X1) / 2, (Y0 + Y1) / 2, H - 2, X1 - X0 - 2 * T, Y1 - Y0 - 2 * T, 4, "CleanWhite", F, solid=False)
    ix0, ix1, iy0, iy1 = X0 + T, X1 - T, Y0 + T, Y1 - T
    b.box((ix0 + ix1) / 2, (CY + iy1) / 2, 2, ix1 - ix0, iy1 - CY, 4, "Marble", F)
    b.box((ix0 + ix1) / 2, (iy0 + CY) / 2, 2, ix1 - ix0, CY - iy0, 4, "Concrete", F)
    b.box(-2100, (CY + iy1) / 2 + 20, 4.5, 150, iy1 - CY - 120, 1, "ClothBlue", F, solid=False)
    # White lining with a blue band, inside every wall (the doorway is left open)
    for y, x0, x1 in ((iy1 - 2, ix0, door0), (iy1 - 2, door1, ix1), (iy0 + 2, ix0, ix1)):
        b.box((x0 + x1) / 2, y, H / 2, x1 - x0, 3, H - 8, "CleanWhite", F, solid=False)
        b.box((x0 + x1) / 2, y + (1 if y < CY else -1) * 1.5, 105, x1 - x0, 3, 14, "Blue", F, solid=False)
    for x in (ix0 + 2, ix1 - 2):
        b.box(x, (iy0 + iy1) / 2, H / 2, 3, iy1 - iy0, H - 8, "CleanWhite", F, solid=False)
        b.box(x + (1.5 if x < -2100 else -1.5), (iy0 + iy1) / 2, 105, 3, iy1 - iy0, 14, "Blue", F, solid=False)
    # Doorway: glowing frame, lamp, sandbags either side outside
    b.box(-2100, Y1 + 3, door_h + 6, door1 - door0 + 24, 6, 12, "GlowBlue", F, solid=False)
    for x in (door0 - 6, door1 + 6):
        b.box(x, Y1 + 3, door_h / 2, 12, 6, door_h, "Steel", F, solid=False)
    b.point(-2100, Y1 + 120, 300, (0.5, 0.7, 1.0), 1600, 600, F)
    for x0, x1 in ((X0 - 2, door0 - 12), (door1 + 12, X1 + 2)):
        b.box((x0 + x1) / 2, Y1 + 5, 235, x1 - x0, 8, 30, "CarWhite", F, solid=False)
    for x in (-2340, -1860):
        b.prop("SM_LO_Sandbags", x, Y1 + 95, 0, 90, F, scale=(1.0, 1.05, 1.1))

    # Counter, cage and the two windows
    reg0, reg1 = REG_X - WIN / 2, REG_X + WIN / 2
    info0, info1 = INFO_X - WIN / 2, INFO_X + WIN / 2
    for x0, x1 in ((ix0, reg0), (reg1, ix1)):
        b.box((x0 + x1) / 2, CY, 55, x1 - x0, 60, 110, "WarmWood", F)
        b.box((x0 + x1) / 2, CY + 4, 112.5, x1 - x0, 72, 5, "Marble", F)
        b.box((x0 + x1) / 2, CY + 31, 70, x1 - x0, 2, 26, "Blue", F, solid=False)
        b.box((x0 + x1) / 2, CY + 31.5, 70, x1 - x0, 1, 4, "GlowBlue", F, solid=False)
    cage_top, win_top = 330, 250
    for x0, x1 in ((ix0, reg0), (reg1, info0), (info1, ix1)):
        b.prop("SM_LO_Fence", (x0 + x1) / 2, CY - 10, 115, 0, F, scale=((x1 - x0) / 300.0, 1.0, (cage_top - 115) / 220.0))
    for x0, x1 in ((reg0, reg1), (info0, info1)):
        b.prop("SM_LO_Fence", (x0 + x1) / 2, CY - 10, win_top, 0, F, scale=((x1 - x0) / 300.0, 1.0, (cage_top - win_top) / 220.0))
    b.box((ix0 + ix1) / 2, CY - 10, (cage_top + H) / 2, ix1 - ix0, T, H - cage_top, "Blue", F)
    b.box((ix0 + ix1) / 2, CY + 1, cage_top + 3, ix1 - ix0, 2, 6, "GlowBlue", F, solid=False)
    for words, x in (("REGISTRATION", REG_X), ("INFORMATION", INFO_X)):
        b.text(words, x, CY + 2, cage_top + 16, 90, 30, (235, 240, 255), F + "/Signs")
    # Information window: frame, bell and leaflets on the counter
    for y_off in (-WIN / 2, WIN / 2):
        b.box(INFO_X + y_off, CY - 10, (115 + win_top) / 2, 6, 10, win_top - 115, "Steel", F, solid=False)
    b.box(INFO_X, CY - 10, win_top, WIN + 6, 10, 10, "Steel", F, solid=False)
    b.box(INFO_X + 30, CY + 18, 116, 40, 26, 3, "CleanWhite", F, solid=False, yaw=-6)
    b.box(INFO_X - 32, CY + 20, 120, 8, 8, 10, "GoldMetal", F, solid=False, shape="Cylinder")

    # The duty terminal becomes the registration window
    if terminal:
        terminal.set_actor_location(unreal.Vector(REG_X, CY, 50), False, False)
        terminal.set_actor_rotation(unreal.Rotator(yaw=90), False)
        terminal.set_actor_scale3d(unreal.Vector(0.6, 1.4, 1.1))
        terminal.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_DutyWindow"))
        terminal.get_editor_property("sign").set_text("")
        terminal.set_folder_path(F)

    # Duty officer behind the window
    n = b.spawn(unreal.LOAmbientNpc, REG_X, CY - 95, 4, 90, "People", "NPC_DutyOfficer")
    n.set_editor_property("kind", "Guard")
    n.set_editor_property("route", [unreal.Vector(0, 0, 0), unreal.Vector(70, -30, 0)])
    n.set_editor_property("speed", 25)
    n.set_editor_property("pause_seconds", 14)

    # Staff room: desks, equipment rack, badge stash, the seal on the back wall
    b.prop("SM_LO_DeskPod", -2010, -2430, 0, 0, F)
    b.prop("SM_LO_GunRack", ix0 + 2, -2420, 0, 0, F)
    b.text("EQUIPMENT", ix0 + 12, -2420, 262, 0, 26, (235, 240, 255), F + "/Signs")
    for y in (-2300, -2420, -2540):
        b.prop("SM_LO_Locker", ix1 - 32, y, 51, 180, F)
    b.text("BADGE STASH", ix1 - 12, -2420, 262, 180, 26, (235, 240, 255), F + "/Signs")
    b.prop("SM_LO_UnitSeal", -2100, iy0 + 5, 255, 90, F)
    b.text("RAVEN'S GATE POST", -2100, iy0 + 12, 140, 90, 22, (235, 215, 140), F + "/Signs")
    for x in (-2260, -1940):
        b.box(x, iy0 + 4, 250, 80, 3, 190, "ClothBlue", F, solid=False)
        b.box(x, iy0 + 6, 250, 10, 2, 190, "GoldMetal", F, solid=False)
    b.prop("SM_LO_Crate", -2380, -2570, 0, 12, F)

    # Lobby: benches, wanted board, planters
    b.prop("SM_LO_Bench", ix0 + 40, -1930, 0, 0, F)
    b.prop("SM_LO_WantedBoard", ix1 - 4, -1900, 170, 180, F)
    b.text("WANTED", ix1 - 14, -1900, 244, 180, 30, (255, 120, 100), F + "/Signs")
    for x in (ix0 + 45, ix1 - 45):
        b.prop("SM_LO_Planter", x, iy1 - 45, 0, 0, F)

    # Lights: cold ceiling strips over lobby and staff room
    for y in (-1900, -2420):
        b.box(-2100, y, H - 8, 300, 24, 8, "GlowLamp", F, solid=False)
        b.point(-2100, y, H - 60, COLD, 2600, 900, F)
    b.point(-2100, CY + 60, 300, COLD, 900, 500, F)

    b.box(-2100, -2400, -400, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    unreal.log("LOBUILD station added")
    return True
