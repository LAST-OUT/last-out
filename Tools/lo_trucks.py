"""LAST OUT: the two big vehicles, our own models. Origin 85 above the road, +X forwards, wheels separate.

Wheels are 48 in radius, so their centres are 37 below the origin. Positions here must match WheelFront and WheelRear
in Config/DefaultGame.ini.
"""
import math
import unreal

from lo_model import Model, place, wanted

AXLE = -37.0
HAULER_WHEELS = (188.0, -178.0)
BULWARK_WHEELS = (178.0, -172.0)


def hull(m, points, width, mat, wheels, reach=56.0, depth=40.0, bevel=2.5):
    """Side outline extruded to width, with round wheel wells cut out of both sides."""
    part = Model()
    part.slots = m.slots
    part.prism(points, 0, 0, 0, width, mat)
    for x in wheels:
        for s in (-1, 1):
            cut = unreal.DynamicMesh()
            unreal.GeometryScript_Primitives.append_cylinder(cut, part.options(mat), place(x, s * (width / 2), AXLE, 0, 0, 90), reach, depth * 2, 30, 0, True,
                                                             unreal.GeometryScriptPrimitiveOriginMode.CENTER)
            unreal.GeometryScript_MeshBooleans.apply_mesh_boolean(part.mesh, place(0, 0, 0), cut, place(0, 0, 0),
                                                                  unreal.GeometryScriptBooleanOperation.SUBTRACT, unreal.GeometryScriptMeshBooleanOptions())
    unreal.GeometryScript_MeshEdits.append_mesh(m.mesh, part.mesh, place(0, 0, 0))


def arches(m, wheels, half, mat="Rubber", reach=57.0, out=9.0):
    """Flared lips over the wheels."""
    for x in wheels:
        for s in (-1, 1):
            for i in range(17):
                a = math.radians(8 + i * 164 / 16)
                m.box(x + math.cos(a) * reach, s * (half + out / 2 - 2), AXLE + math.sin(a) * reach, 6, out + 4, 12.5, mat, pitch=math.degrees(a), bevel=0.8)


def chassis(m, wheels, half, length):
    for s in (-1, 1):
        m.box(0, s * 36, -42, length, 12, 18, "Char", bevel=1.5)
    for x in wheels:
        m.cyl(x, 0, AXLE, 7, half * 2 - 30, "Char", axis="y", seg=14).ball(x, 0, AXLE, 17, "Char", steps=12)
        for s in (-1, 1):
            m.cyl(x + 14, s * 52, AXLE + 22, 5, 46, "FreightOchre", seg=12, pitch=12).cyl(x - 4, s * 60, AXLE, 15, 8, "Steel", axis="y", seg=18)
            for k in range(4):
                m.box(x, s * 46, AXLE - 12 + k * 3.2, 116 - k * 22, 8, 2.6, "Steel", bevel=0.4)
    m.cyl(0, 0, -44, 5, abs(wheels[0] - wheels[1]), "Steel", axis="x", seg=12).box(-60, -58, -44, 90, 30, 26, "Steel", bevel=3)


def lamp(m, x, y, z, r, glow="GlowLamp", s=1):
    m.cyl(x, y, z, r + 3, 7, "Char", axis="x", seg=22).cyl(x + 3 * s, y, z, r, 5, glow, axis="x", seg=22).ring(x + 5 * s, y, z, r + 0.6, 1.1, "Steel", axis="x")


def mirror(m, x, y, z, s):
    m.cyl(x, y + s * 10, z, 1.4, 24, "Char", axis="y", seg=8).box(x, y + s * 22, z + 6, 6, 4 + 12, 28, "Char", bevel=2).box(x - 3.4, y + s * 22, z + 6, 0.8, 13, 23, "Steel", bevel=0)


def hauler():
    """Ridge Hauler: a working pickup with an open cargo bed. Riders are visible, so the cab has no side glass."""
    m, paint = Model(), "FreightOchre"
    half = 94
    chassis(m, HAULER_WHEELS, half, 560)
    # Nose with a raised bonnet and grille
    hull(m, [(112, -30), (276, -30), (288, -18), (290, 22), (282, 36), (262, 44), (112, 56)], half * 2, paint, (HAULER_WHEELS[0],))
    m.prism([(0, 0), (138, 0), (146, 5), (134, 10), (0, 20)], 122, 0, 45, 118, paint)
    m.box(286, 0, 8, 12, 118, 40, "Char", bevel=3)
    for i in range(4):
        m.box(293, 0, -6 + i * 9.5, 5, 110, 4, "Steel", bevel=1)
    m.box(294, 0, 8, 5, 36, 12, paint, bevel=1.5)
    for s in (-1, 1):
        lamp(m, 287, s * 76, 12, 11)
        m.box(288, s * 76, -10, 6, 24, 7, "FreightOchre", bevel=1).box(284, s * 97, 12, 10, 4, 12, "GlowWarm", bevel=1)
        m.box(190, s * 34, 67, 60, 4, 3, "Char", bevel=0.8)
    # Bumper, winch, tow hooks
    m.box(304, 0, -28, 20, 204, 22, "Char", bevel=4).box(312, 0, -14, 12, 70, 12, "Steel", bevel=2).cyl(308, 0, -8, 8, 44, "Steel", axis="y", seg=16)
    for s in (-1, 1):
        m.ring(318, s * 62, -28, 6, 2, "CarRed", axis="y").cyl(306, s * 44, 6, 3.4, 58, "Char", seg=12)
    m.cyl(306, 0, 34, 3.4, 92, "Char", axis="y", seg=12)
    # Cab
    m.box(40, 0, -30, 160, 176, 8, "Char", bevel=1)
    for s in (-1, 1):
        m.prism([(-44, -32), (112, -32), (112, 26), (-44, 26)], 0, s * (half - 5), 0, 10, paint).box(34, s * (half + 1), 22, 150, 4, 6, "Char", bevel=1)
        m.box(34, s * (half + 1), -26, 150, 5, 9, "Char", bevel=1).box(-8, s * (half + 1.5), 10, 18, 4, 5, "Steel", bevel=1)
        m.box(34, s * (half + 0.6), -2, 126, 1.6, 2, "Char", bevel=0)
        m.box(96, s * 84, 66, 9, 9, 92, paint, pitch=24, bevel=2.5).box(-40, s * 86, 66, 11, 10, 88, paint, bevel=2.5)
        m.box(26, s * 112, -50, 170, 22, 6, "Steel", bevel=1.5)
        mirror(m, 108, s * 92, 46, s)
        m.box(0, s * 42, -14, 52, 48, 16, "Fabric", bevel=5).box(-26, s * 42, 20, 14, 48, 58, "Fabric", pitch=10, bevel=5).box(-31, s * 42, 58, 10, 26, 18, "Fabric", pitch=10, bevel=4)
    m.box(26, 0, 112, 150, 180, 9, paint, bevel=4).box(106, 0, 42, 22, 172, 30, "Char", bevel=5)
    m.prism([(0, 0), (3, 0), (-34, 66), (-37, 66)], 114, 0, 46, 158, "Glass")
    m.box(-44, 0, -2, 8, 176, 52, paint, bevel=2).box(-44, 0, 68, 4, 156, 72, "Char", bevel=0)
    for i in range(9):
        m.box(-41, -72 + i * 18, 68, 3, 2.4, 74, "Steel", bevel=0)
    m.ring(72, -42, 30, 18, 1.8, "Char", axis="x").cyl(88, -42, 24, 2, 34, "Char", seg=8, pitch=68).box(98, -42, 62, 4, 40, 8, "GlowBlue", bevel=0.5)
    # Roof rack with lamps
    for s in (-1, 1):
        m.cyl(20, s * 76, 126, 2.4, 140, "Char", axis="x", seg=10)
    for x in (-40, -10, 20, 50, 80):
        m.cyl(x, 0, 126, 2, 152, "Char", axis="y", seg=8)
    for i in range(5):
        lamp(m, 92, -56 + i * 28, 128, 7)
    m.box(-12, 24, 137, 62, 54, 18, "Fabric", yaw=6, bevel=5).box(-8, -36, 135, 54, 34, 16, "Green", yaw=-4, bevel=2)
    # Bed
    hull(m, [(-292, -30), (-52, -30), (-52, 22), (-292, 22)], half * 2, paint, (HAULER_WHEELS[1],))
    for s in (-1, 1):
        m.box(-172, s * (half - 4), 30, 244, 8, 18, paint, bevel=1.5).box(-172, s * (half - 3), 41, 248, 13, 5, "Char", bevel=1.5)
        for x in (-270, -205, -140, -75):
            m.box(x, s * (half - 2), 70, 6, 6, 56, "Steel", bevel=1)
        for z in (62, 84):
            m.box(-172, s * (half + 1), z, 236, 3, 12, "Wood", bevel=0.8)
        m.box(-293, s * 80, -2, 5, 15, 34, "TailRed", bevel=1.2).box(-293, s * 80, -14, 6, 15, 8, "White", bevel=1)
    m.box(-290, 0, 24, 7, 176, 34, paint, bevel=2).box(-295, 0, 26, 3, 96, 18, "Char", bevel=1).box(-300, 0, -30, 18, 196, 14, "Steel", bevel=3).ball(-312, 0, -20, 6, "Steel")
    for i in range(12):
        m.box(-172, -82 + i * 15, 23, 236, 8, 2, "Char", bevel=0)
    # Load: spare wheel, cans, tool box
    m.cyl(-88, -44, 34, 44, 22, "Rubber", seg=28).cyl(-88, -44, 36, 24, 24, "Steel", seg=18).box(-78, 50, 42, 40, 68, 36, "Steel", bevel=3)
    for i in range(3):
        m.box(-256, 66 - i * 18, 46, 34, 14, 44, "Green" if i else "CarRed", bevel=3).box(-256, 66 - i * 18, 70, 16, 4, 5, "Char", bevel=1)
    for s in (-1, 1):
        m.cyl(-56, s * 78, 80, 6, 130, "Steel", seg=16).cyl(-58, s * 78, 148, 7, 12, "Char", seg=16, pitch=20)
    arches(m, HAULER_WHEELS, half)
    return m


def bulwark():
    """Armoured carrier: plated hull, gun shield on the roof, riders inside."""
    m, p = Model(), "Armour"
    half = 100
    chassis(m, BULWARK_WHEELS, half, 560)
    hull(m, [(-286, -26), (-270, -38), (236, -38), (286, -14), (292, 16), (270, 40), (176, 58), (-286, 58)], half * 2, p, BULWARK_WHEELS, 58)
    m.prism([(168, 54), (104, 140), (-262, 140), (-284, 54)], 0, 0, 0, 184, p)
    m.prism([(0, 0), (128, -20), (128, -14), (0, 8)], 142, 0, 62, 120, p)
    # Windscreen: two thick panes in a steel frame
    for s in (-1, 1):
        m.prism([(0, 0), (6, 2), (-44, 69), (-50, 67)], 160, s * 42, 64, 74, "Glass")
        m.box(138, s * 83, 98, 9, 8, 88, "Char", pitch=37, bevel=1.5)
    m.box(138, 0, 98, 10, 9, 88, "Char", pitch=37, bevel=1.5).box(164, 0, 64, 10, 172, 8, "Char", bevel=1.5).box(112, 0, 132, 10, 172, 8, "Char", bevel=1.5)
    for s in (-1, 1):
        side = s * 92
        # Doors with deep frames, handles and hinges
        for x, w in ((64, 88), (-40, 88)):
            m.box(x, s * 101, 10, w, 5, 88, "Char", bevel=2).box(x, s * 103, 10, w - 7, 5, 81, p, bevel=2.5)
            m.box(x - w * 0.34, s * 107, 24, 16, 4, 5, "Steel", bevel=1.2)
            for z in (-16, 34):
                m.cyl(x + w / 2 - 1, s * 106, z, 3, 14, "Steel", seg=10)
        for x, w in ((66, 76), (-38, 76), (-134, 62), (-214, 62)):
            m.box(x, side * 1.01, 96, w + 12, 7, 46, "Char", bevel=2.5).box(x, side * 1.035, 96, w, 6, 33, "Glass", bevel=1).cyl(x, side * 1.06, 76, 5, 6, "Steel", axis="y", seg=14)
        # Bolted side plates
        m.box(-172, s * 102, 34, 190, 5, 32, p, bevel=1.5)
        for x in range(-256, -88, 24):
            for z in (23, 45):
                m.ball(x, s * 105, z, 1.9, "Steel", steps=5)
        m.box(0, s * 116, -46, 210, 24, 6, "Steel", bevel=1.5)
        for x in (-90, 0, 90):
            m.box(x, s * 108, -38, 6, 20, 12, "Char", bevel=1)
        m.cyl(-30, s * 88, 146, 2.2, 260, "Char", axis="x", seg=8)
        for x in (-150, -30, 90):
            m.cyl(x, s * 88, 142, 2, 8, "Char", seg=8)
        mirror(m, 150, s * 96, 74, s)
        lamp(m, 284, s * 74, 12, 10)
        m.box(288, s * 46, 14, 5, 18, 8, "GlowWarm", bevel=1).box(-288, s * 84, 18, 5, 14, 26, "TailRed", bevel=1.2)
        for k in range(4):
            m.cyl(172 - k * 9, s * 78, 78 - k * 1.0, 3.2, 16, "Char", seg=10, pitch=-28)
        m.box(-240, s * 108, 16, 60, 16, 40, "Green", bevel=3)
    # Ram, grille, hooks
    m.box(308, 0, -20, 24, 216, 30, "Char", bevel=5).prism([(0, 0), (22, 8), (22, 14), (0, 30)], 318, 0, -36, 190, "Steel")
    for i in range(7):
        m.box(292, -48 + i * 16, 8, 5, 8, 30, "Char", bevel=1)
    for s in (-1, 1):
        m.cyl(306, s * 52, 18, 4, 62, "Char", seg=12).ring(322, s * 84, -30, 6, 2.2, "CarRed", axis="y")
    m.cyl(306, 0, 48, 4, 108, "Char", axis="y", seg=12)
    # Vents on the bonnet, rear door with a spare wheel
    for i in range(6):
        m.box(196 + i * 9, 0, 66 - i * 1.4, 4, 76, 4, "Char", pitch=-20, bevel=0.8)
    m.box(-288, 0, 44, 6, 110, 122, "Char", bevel=2).box(-291, 0, 44, 6, 102, 114, p, bevel=2.5)
    m.cyl(-304, 0, 34, 44, 22, "Rubber", axis="x", seg=28).cyl(-306, 0, 34, 24, 24, "Steel", axis="x", seg=18).box(-303, 0, -30, 22, 206, 16, "Char", bevel=3)
    # Roof: hatch ring, gun shield, light bar, stowage, aerials
    m.cyl(-40, 0, 144, 44, 8, "Char", seg=30).cyl(-40, 0, 148, 36, 6, p, seg=30).ring(-40, 0, 149, 38, 3, "Steel")
    m.prism([(0, 0), (6, 0), (-10, 46), (-16, 46)], 22, 0, 146, 86, p)
    for s in (-1, 1):
        m.box(-14, s * 45, 168, 66, 5, 40, p, yaw=s * 10, bevel=1.5)
        m.cyl(-250, s * 66, 190, 1.1, 104, "Char", seg=6, top=0.4)
        m.box(96, s * 34, 148, 14, 56, 9, "GlowBlue" if s > 0 else "GlowEmber", bevel=2.5)
    m.box(96, 0, 143, 18, 140, 5, "Char", bevel=1.5)
    m.box(-170, -30, 152, 110, 66, 22, "Fabric", bevel=6).box(-166, 46, 150, 90, 40, 18, "Sand", yaw=3, bevel=5)
    for x in (-206, -170, -134):
        m.box(x, 4, 158, 4, 150, 14, "Char", bevel=1)
    arches(m, BULWARK_WHEELS, half, reach=58)
    return m


def wheel():
    """Off-road tyre, axle on Z, outer face on +Z."""
    m = Model()
    m.cyl(0, 0, 0, 45, 25, "Rubber", seg=40).ring(0, 0, 9, 37, 8.5, "Rubber").ring(0, 0, -9, 37, 8.5, "Rubber")
    for i in range(28):
        a = math.radians(i * 360 / 28)
        for z, turn in ((8, 14), (-8, -14)):
            b = a + (0 if z > 0 else math.pi / 28)
            m.box(45.6 * math.cos(b), 45.6 * math.sin(b), z, 5.5, 6.6, 15, "Rubber", yaw=math.degrees(b), roll=turn, bevel=0.7)
    m.cyl(0, 0, 2, 25.5, 30, "Char", seg=34).cyl(0, 0, 9, 22.5, 18, "Steel", seg=34, top=20).ring(0, 0, 17.5, 24.5, 1.8, "Steel")
    for i in range(8):
        a = math.radians(i * 45)
        m.cyl(15.5 * math.cos(a), 15.5 * math.sin(a), 17.6, 3.6, 2.5, "Char", seg=14)
        a += math.radians(22.5)
        m.cyl(10 * math.cos(a), 10 * math.sin(a), 19, 1.4, 3, "Char", seg=6)
    m.cyl(0, 0, 20, 6, 6, "Char", seg=16, top=4.5)
    return m


def build(mats):
    if wanted("SM_LO_BigWheel"):
        hauler().save("SM_LO_Hauler", mats, [(0, 0, -16, 590, 196, 70)])
        bulwark().save("SM_LO_Bulwark", mats, [(0, 0, 8, 596, 204, 92), (-70, 0, 98, 380, 180, 80)])
        wheel().save("SM_LO_BigWheel", mats, False)
