"""LAST OUT: infrastructure depot sites in the Outskirts (Armoury, Quartermaster, Field Lab).

Six sites stand behind the rows of plots. At start each world deals the three kinds onto three of them (the rest are
removed), so which houses get the buffs changes from world to world. Added once (tag LO_Infra1). Shapes are our own.
"""
import unreal

import lo_city
from lo_model import Model, wanted

TAG = "LO_Infra1"
F = "Infra"
# Site index, x, y. Behind the plot rows (plot posts at y +-1150, houses to +-2550), clear of the Kiln, the Quarry,
# Relay Hill, the dead drops and the smuggler's van.
SITES = [(1, -6750, -3400), (2, -5050, 3400), (3, -2300, -3300), (4, -1150, 3300), (5, 2700, -3400), (6, 5300, 3400)]
Z = 130  # actor centre: the interaction box is 2.6 m tall, sitting on the ground


def models(mats):
    if not wanted("SM_LO_InfraDepot"):
        return
    m = Model()  # Pivot 130 above the ground. Front (+X) faces the road; the container runs along Y.
    g = -130
    # Concrete pad and blocks
    m.box(40, 0, g + 4, 520, 860, 8, "Concrete", bevel=1)
    for y in (-230, 230):
        m.box(-20, y, g + 18, 260, 40, 20, "Concrete", bevel=1)
    # 20 ft container, olive drab, ribbed, doors on the +Y end
    m.box(-20, 0, g + 158, 244, 600, 260, "Green", bevel=3)
    for y in range(-270, 280, 30):
        m.box(103, y, g + 158, 4, 10, 240, "Green", bevel=0.5)
        m.box(-143, y, g + 158, 4, 10, 240, "Green", bevel=0.5)
    m.box(-20, 302, g + 158, 236, 6, 252, "Rust", bevel=1)
    for x in (-60, 20):
        m.box(x, 306, g + 158, 6, 6, 240, "Steel", bevel=0.5)       # lock bars
    # Stencil band across the front, where the sign sits above
    m.box(104, 0, g + 232, 3, 440, 48, "Char", bevel=0.3)
    # Sandbag wall in front, low, in two runs with a gap in the middle
    for side in (-1, 1):
        for row in range(3):
            for i in range(5):
                y = side * (110 + i * 64 + (row % 2) * 32)
                m.box(210, y, g + 18 + row * 26, 44, 60, 26, "Fabric", yaw=(i * 5) % 7, bevel=6)
    # Floodlight mast at the left corner with a sign board
    m.cyl(160, -390, g + 260, 7, 520, "Steel", seg=10)
    m.box(170, -390, g + 520, 40, 70, 26, "Steel", bevel=2)
    m.box(192, -390, g + 520, 3, 60, 18, "GlowLamp", bevel=0.5)
    # Camo net over the roof
    m.box(-20, 0, g + 296, 300, 680, 6, "Leaf", pitch=4, bevel=1)
    # Crates and a jerrycan stack by the doors
    m.box(60, 360, g + 40, 80, 80, 80, "WarmWood", yaw=8, bevel=2)
    m.box(60, 360, g + 110, 60, 60, 60, "FreightOchre", yaw=-6, bevel=2)
    m.box(-80, 360, g + 30, 40, 26, 60, "CarRed", bevel=2)
    m.save("SM_LO_InfraDepot", mats, [(-20, 0, 158 - 130, 250, 610, 270)])


def house_props(mats):
    """House Plan furniture, placed in the room when its crate is slotted. Pivot on the floor, front +X, no collision."""
    if wanted("SM_LO_PlanWorkbench"):
        m = Model()  # 150 wide (Y), 70 deep, 90 tall
        m.box(0, 0, 86, 70, 150, 6, "WarmWood", bevel=1)
        for x in (-30, 30):
            for y in (-68, 68):
                m.box(x, y, 42, 6, 6, 80, "Steel", bevel=1)
        m.box(0, 0, 18, 64, 140, 3, "WarmWood", bevel=0.5)          # lower shelf
        m.box(26, 52, 96, 16, 22, 12, "Steel", bevel=1)            # vise
        m.cyl(38, 52, 96, 2, 20, "Steel", axis="y", seg=8)
        m.box(-10, -20, 91, 30, 8, 4, "CarRed", bevel=1)            # a toolbox and parts
        m.box(-12, -48, 95, 26, 30, 14, "CarRed", bevel=1)
        m.box(6, 10, 90, 10, 10, 3, "Steel", bevel=0.5)
        m.save("SM_LO_PlanWorkbench", mats, False)
    if wanted("SM_LO_PlanToolWall"):
        m = Model()  # Pegboard on the wall behind the pivot (the pivot stands 36 out from the wall, like the other furniture)
        m.box(-36, 0, 150, 4, 140, 100, "WarmWood", bevel=0.5)
        for i in range(8):
            m.box(-33.5, -60 + i * 17, 150, 0.4, 1.5, 96, "Char", bevel=0)
        m.box(-30, -45, 160, 3, 6, 50, "Steel", bevel=0.5)            # wrench, hammer, saw, coil, clamps
        m.box(-30, -45, 186, 3, 14, 6, "Steel", bevel=0.5)
        m.box(-30, -20, 150, 3, 4, 40, "WarmWood", bevel=0.5).box(4, -20, 172, 4, 16, 8, "Steel", bevel=0.5)
        m.box(-30, 15, 165, 2, 40, 18, "Steel", bevel=0.3).box(4, 38, 165, 4, 8, 14, "CarRed", bevel=1)
        m.cyl(-29, 52, 130, 9, 4, "CarRed", axis="x", seg=14)
        for y in (-55, -35, 30, 50):
            m.box(-30, y, 115, 3, 6, 12, "CarBlue", bevel=0.5)
        m.save("SM_LO_PlanToolWall", mats, False)
    if wanted("SM_LO_PlanAmmoCans"):
        m = Model()  # Three olive ammo cans stacked, 30 wide each
        for i, (y, z, yaw) in enumerate(((-17, 10, 0), (17, 10, 4), (0, 30, -3))):
            m.box(0, y, z, 24, 30, 19, "Green", yaw=yaw, bevel=1.5)
            m.box(0, y, z + 10.5, 10, 12, 2, "Steel", yaw=yaw, bevel=0.5)
            m.box(12.5, y, z + 2, 0.5, 18, 5, "FreightOchre", yaw=yaw, bevel=0)
        m.save("SM_LO_PlanAmmoCans", mats, False)
    if wanted("SM_LO_PlanWallLocker"):
        m = Model()  # Grey steel locker, two doors, 60 wide, 45 deep, 190 tall
        m.box(0, 0, 95, 45, 60, 190, "Steel", bevel=1.5)
        m.box(23, 0, 95, 1, 1.5, 180, "Char", bevel=0)
        for y in (-15, 15):
            for z in (150, 155, 160, 165):
                m.box(23, y, z, 0.6, 18, 1.5, "Char", bevel=0)
            m.box(24, y + (-10 if y > 0 else 10), 100, 2, 2, 14, "Char", bevel=0.4)
        m.save("SM_LO_PlanWallLocker", mats, False)
    if wanted("SM_LO_PlanWeaponSafe"):
        m = Model()  # Heavy dark safe, 70 wide, 60 deep, 150 tall, gold handle and dial
        m.box(0, 0, 75, 60, 70, 150, "Char", bevel=3)
        m.box(30.5, 0, 75, 1, 60, 138, "Steel", bevel=1)
        m.cyl(32, 12, 95, 7, 3, "GoldMetal", axis="x", seg=18)
        for a in (0, 120, 240):
            m.box(34, -12, 75, 2, 2, 18, "GoldMetal", roll=a, bevel=0.3)
        for z in (20, 130):
            m.box(32, -30, z, 3, 4, 14, "Steel", bevel=0.5)
        m.save("SM_LO_PlanWeaponSafe", mats, False)
    if wanted("SM_LO_PlanCargoRack"):
        m = Model()  # Steel shelving, 150 wide, 60 deep, 180 tall, with cargo crates
        for x in (-27, 27):
            for y in (-72, 72):
                m.box(x, y, 90, 5, 5, 180, "Steel", bevel=0.5)
        for z in (20, 95, 170):
            m.box(0, 0, z, 60, 150, 4, "Steel", bevel=0.5)
        m.box(0, -36, 47, 50, 62, 50, "FreightOchre", yaw=3, bevel=2)
        m.box(0, 36, 44, 50, 56, 44, "Green", yaw=-2, bevel=2)
        m.box(0, -20, 120, 46, 80, 46, "WarmWood", yaw=-4, bevel=2)
        m.box(0, 50, 112, 40, 36, 30, "CarRed", bevel=1.5)
        m.save("SM_LO_PlanCargoRack", mats, False)
    # Yard fences, one piece each, running along Y, pivot on the ground (the plot repeats and stretches them).
    if wanted("SM_LO_FenceHesco"):
        m = Model()  # 100 long, 60 deep: a mesh basket of earth with sandbags on top
        m.box(0, 0, 32, 58, 98, 64, "Dirt", bevel=2)
        for y in (-48, 0, 48):
            m.box(0, y, 32, 60, 3, 66, "Steel", bevel=0.3)
        for x in (-29, 29):
            for z in (2, 22, 42, 62):
                m.box(x, 0, z, 2, 100, 2, "Steel", bevel=0.2)
        for y, yaw in ((-26, 4), (24, -3)):
            m.box(0, y, 72, 44, 46, 14, "Fabric", yaw=yaw, bevel=5)
        m.save("SM_LO_FenceHesco", mats, False)
    if wanted("SM_LO_FenceBarb"):
        m = Model()  # 200 long: posts, chain link to 95, a coil of barbed wire on top
        for y in (-98, 98):
            m.cyl(0, y, 65, 3.5, 130, "Steel", seg=8)
        for z in (4, 50, 94):
            m.cyl(0, 0, z, 1.5, 196, "Steel", axis="y", seg=6)
        for i in range(25):
            y = -96 + i * 8
            m.box(0, y, 49, 0.6, 0.6, 90, "Steel", roll=12, bevel=0)
            m.box(0, y, 49, 0.6, 0.6, 90, "Steel", roll=-12, bevel=0)
        for i in range(20):
            y = -95 + i * 10
            for r in (35, -35):
                m.box(0, y, 112, 0.8, 0.8, 30, "Steel", roll=r, bevel=0)
            m.box(0, y, 112, 0.8, 0.8, 26, "Steel", pitch=50, bevel=0)
            m.box(0, y + 5, 124, 0.8, 3, 0.8, "Steel", bevel=0)
        m.save("SM_LO_FenceBarb", mats, False)
    if wanted("SM_LO_FenceWall"):
        m = Model()  # 200 long, 30 thick, 3 m of concrete with a capping and wire on top
        m.box(0, 0, 150, 30, 198, 300, "Concrete", bevel=2)
        m.box(0, 0, 302, 36, 200, 6, "Concrete", bevel=1)
        for side in (-1, 1):
            m.box(side * 15.2, 0, 150, 0.6, 2, 296, "Char", bevel=0)
            m.box(side * 15.2, 0, 40, 0.6, 198, 3, "Char", bevel=0)
        for i in range(20):
            for r in (35, -35):
                m.box(0, -95 + i * 10, 318, 0.8, 0.8, 26, "Steel", roll=r, bevel=0)
            m.box(0, -95 + i * 10, 318, 0.8, 0.8, 22, "Steel", pitch=50, bevel=0)
        for y in (-70, 70):
            m.box(0, y, 316, 4, 4, 30, "Steel", bevel=0.5)
        m.save("SM_LO_FenceWall", mats, False)


def add_infra(b):
    """Outskirts only. Returns False when the sites are already there."""
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    for index, x, y in SITES:
        lo_city.mow(b, [(x - 500, x + 500, y - 600, y + 600)])
        yaw = -90 if y > 0 else 90   # +X towards the road
        site = b.spawn(unreal.LOInfraSite, x, y, Z, yaw, "Gameplay/Infra", "InfraSite_{}".format(index))
        site.set_editor_property("site_index", index)
        site.set_editor_property("tags", [unreal.Name(TAG)])
        # A worn gravel yard so an empty site still reads as a cleared lot
        b.box(x, y, 1, 1000, 1100, 3, "Dirt", F, solid=False)
    return True
