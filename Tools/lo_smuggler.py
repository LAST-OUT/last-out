"""LAST OUT: the smuggler's van in the Outskirts (buys cargo cases from residents).

A black box van parked behind the Brickyards plots, back doors open towards the road, cargo shelves inside.
Added once (tag LO_Smuggler1). All shapes are our own.
"""
import unreal

import lo_city
from lo_model import Model, wanted

TAG = "LO_Smuggler1"
F = "Smuggler"
VAN_X, VAN_Y = 950, -3450


def models(mats):
    if wanted("SM_LO_WindowFrame"):
        m = Model()  # House sash window frame, centred on the opening (200 wide, 120 tall); the glass is separate
        m.box(0, 0, 66, 224, 28, 12, "Char", bevel=1)
        m.box(0, 4, -66, 236, 40, 12, "Char", bevel=1)            # sill sticks out a little on the room side
        for x in (-106, 106):
            m.box(x, 0, 0, 12, 28, 144, "Char", bevel=1)
        for x in (-104, 104):
            m.box(x, 0, 0, 3, 8, 120, "Steel", bevel=0.3)         # sash runners
        m.save("SM_LO_WindowFrame", mats, False)
    if not wanted("SM_LO_SmugglerVan"):
        return
    m = Model()  # Box van along X, cab at +X, open back at -X. Pivot 50 above the ground (ground at z -50).
    g = -50
    # Cab
    m.box(205, 0, g + 95, 120, 206, 110, "Char", bevel=4)
    m.box(185, 0, g + 175, 80, 200, 60, "Char", bevel=4)
    m.box(226, 0, g + 178, 4, 176, 46, "ShopGlass", pitch=-18, bevel=0.5)
    m.box(268, 0, g + 70, 10, 200, 30, "Steel", bevel=1.5)                    # bumper
    for y in (-80, 80):
        m.box(266, y, g + 98, 4, 34, 14, "GlowWarm", bevel=0.5)               # headlights
    # Cargo box: floor, walls, roof, the front bulkhead; back left open
    m.box(-55, 0, g + 46, 390, 214, 8, "Steel", bevel=0.5)
    for y in (-108, 108):
        m.box(-55, y, g + 146, 390, 6, 200, "Char", bevel=1)
    m.box(-55, 0, g + 249, 394, 222, 6, "Char", bevel=1)
    m.box(138, 0, g + 146, 6, 214, 200, "Char", bevel=1)
    # Back doors swung open flat against the sides
    for y in (-114, 114):
        m.box(-205, y + (6 if y > 0 else -6), g + 146, 104, 4, 196, "Char", bevel=0.8)
        m.box(-205, y + (9 if y > 0 else -9), g + 196, 30, 2, 20, "CarRed", bevel=0.3)   # reflector
    m.box(-252, 0, g + 40, 10, 214, 14, "Steel", bevel=1)                     # rear step
    # Wheels and arches
    for x in (150, -150):
        for y in (-104, 104):
            m.cyl(x, y, g + 38, 38, 26, "Rubber", axis="y", seg=18)
            m.cyl(x, y + (6 if y > 0 else -6), g + 38, 20, 16, "Steel", axis="y", seg=12)
    # Shelves inside with cargo cases, and a warm lamp
    for y in (-80, 80):
        m.box(-55, y, g + 130, 360, 44, 4, "Steel", bevel=0.3)
        for i, (x, mat) in enumerate(((-180, "FreightOchre"), (-90, "Green"), (0, "Steel"), (80, "FreightOchre"))):
            m.box(x, y, g + 152 + (i % 2) * 2, 64, 40, 40, mat, yaw=(i * 7) % 11, bevel=1.5)
    for x, mat in ((-120, "Green"), (-20, "FreightOchre"), (60, "Steel")):
        m.box(x, 0, g + 80, 70, 60, 60, mat, yaw=x % 13, bevel=2)
    m.box(-55, 0, g + 243, 200, 20, 4, "GlowWarm", bevel=0.5)
    m.save("SM_LO_SmugglerVan", mats, [(30, 0, 75, 540, 222, 250)])


def add_smuggler(b):
    """Outskirts only. Returns False when it is already there."""
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    lo_city.mow(b, [(VAN_X - 500, VAN_X + 500, VAN_Y - 450, VAN_Y + 600)])
    van = b.spawn(unreal.LOSmugglerVan, VAN_X, VAN_Y, 50, -90, "Gameplay", "SmugglerVan")
    van.set_editor_property("tags", [unreal.Name(TAG)])
    # A gravel pull-in, a work lamp over the back doors and a couple of crates
    b.box(VAN_X, VAN_Y + 60, 1, 640, 820, 3, "Concrete", F, solid=False)
    b.box(VAN_X - 200, VAN_Y + 330, 130, 10, 10, 260, "Steel", F)
    b.box(VAN_X - 165, VAN_Y + 330, 255, 70, 12, 12, "Steel", F)
    b.point(VAN_X - 130, VAN_Y + 330, 240, (1.0, 0.7, 0.35), 3500, 700, F)
    b.prop("SM_LO_Crate", VAN_X + 220, VAN_Y + 360, 0, 20, F)
    b.prop("SM_LO_Crate", VAN_X + 260, VAN_Y + 280, 0, 65, F)
    return True
