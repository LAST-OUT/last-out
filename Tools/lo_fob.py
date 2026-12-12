"""LAST OUT: real buildings for FOB Bravo in place of the placeholder boxes from lo_islands.add_fob (owner, 2026-12-12).

models() (build_art.py) makes the meshes; add_fob_buildings() (build_content.py, after lo_hubs) swaps them into the
map. Only the armory, the command post behind the Duty terminal and the vehicle depot change. The barracks, tents,
trader canopy, towers and fence stay, and no station moves.

    SM_LO_FobArmory    walk-in concrete bunker: a roll-up bay door under a porch roof, buttresses, roof vents,
                       racks and crates inside. Front on +X.
    SM_LO_FobCommand   two-storey command post with windows, stairs up to the roof and a radio mast. Front on +X.
    SM_LO_FobHangar    open vehicle hangar: steel frame, siding back and sides, a sloped ribbed roof. Open on +X.

The FOB is safe ground, so none of these get loot spots (they are not in lo_isle_kit.BUILDINGS on purpose).
Bump TAG to rebuild: actors in folder F are removed first.
"""
import math

import unreal

from lo_materials import log
from lo_model import Model, wanted
import lo_islands as isl
import lo_isle_kit as kit
from lo_isle_kit import FLOOR, T, box, lamp, slab, stairs, wall, windows

TAG = "LO_FobBravo2"
F = "Islands/FOBBuildings"

# FOB Bravo compound, from lo_islands.add_fob
CX, CY = -92500, 0
KX0, KX1, KY0, KY1 = CX - 11000, CX + 11000, CY - 13000, CY + 13000
ARMORY = (KX1 - 4500, KY0 + 4500)      # front faces -X (towards the middle of the compound)
COMMAND = (CX, CY + 3000)              # front faces -Y, towards the Duty terminal at CY + 1950
DEPOT_Y = KY1 - 4500                   # three hangars, fronts facing -Y onto the concrete apron

ARMORY_W, ARMORY_D, ARMORY_H = 3000, 4000, 480
COMMAND_W, COMMAND_D, COMMAND_FLOORS = 1500, 2600, 2
HANGAR_W, HANGAR_D, HANGAR_H = 3400, 5600, 640


# ---------------------------------------------------------------- meshes

def armory():
    w, d, h = ARMORY_W, ARMORY_D, ARMORY_H
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    t = 40
    bay = 300  # half width of the bay door
    box(m, x0 - 10, x1 + 10, y0 - 10, y1 + 10, -20, FLOOR, "Concrete")
    slits = windows(x0 + t, x1 - t, FLOOR, 600, 220, 300, 60)
    wall(m, "y", x1 - t / 2, y0, y1, -20, h, "Concrete", [(-bay, bay, FLOOR, FLOOR + 330, None)], t=t)
    wall(m, "y", x0 + t / 2, y0, y1, -20, h, "Concrete", windows(y0 + t, y1 - t, FLOOR, 700, 220, 300, 60), t=t)
    wall(m, "x", y0 + t / 2, x0 + t, x1 - t, -20, h, "Concrete", slits, t=t)
    wall(m, "x", y1 - t / 2, x0 + t, x1 - t, -20, h, "Concrete", slits, t=t)
    # Buttresses down the sides and at the front corners
    for y in (y0 - 30, y1 + 30):
        for k in range(5):
            x = x0 + 150 + k * (w - 300) / 4
            box(m, x - 40, x + 40, y - 30, y + 30, -20, h - 40, "Concrete")
    for y in (y0 + 160, y1 - 160):
        box(m, x1, x1 + 70, y - 70, y + 70, -20, h - 40, "Concrete")
    # Roof: a thick slab with an armoured cap
    box(m, x0 - 60, x1 + 60, y0 - 60, y1 + 60, h, h + 40, "Concrete")
    box(m, x0 - 40, x1 + 40, y0 - 40, y1 + 40, h + 40, h + 60, "Armour")
    for k in range(3):
        m.cyl(x0 + 500 + k * 600, y0 + 700, h + 60, 30, 70, "Steel", seg=12)
        box(m, x0 + 470 + k * 600, x0 + 530 + k * 600, y0 + 670, y0 + 730, h + 130, h + 140, "Steel")
    box(m, x0 + 400, x0 + 700, y1 - 900, y1 - 500, h + 60, h + 200, "White")
    box(m, x0 + 395, x0 + 705, y1 - 910, y1 - 490, h + 150, h + 160, "Char")
    # Bay door: steel frame, a blue roll-up shutter part way up, its drum, a porch roof and a lamp
    for s in (-1, 1):
        box(m, x1 - 4, x1 + 16, s * bay - (20 if s > 0 else 0), s * bay + (0 if s > 0 else 20), FLOOR, FLOOR + 350, "Char")
    box(m, x1 - 4, x1 + 16, -bay - 20, bay + 20, FLOOR + 330, FLOOR + 350, "Char")
    for k in range(9):
        z = FLOOR + 230 + k * 11
        box(m, x1 - t / 2 - 3, x1 - t / 2 + 3, -bay, bay, z, z + 9, "Blue")
    m.cyl(x1 + 30, 0, FLOOR + 370, 28, 2 * bay + 40, "Steel", axis="y", seg=14)
    box(m, x1, x1 + 340, -bay - 140, bay + 140, FLOOR + 420, FLOOR + 432, "Roof")
    for s in (-1, 1):
        box(m, x1 + 310, x1 + 330, s * (bay + 120) - 10, s * (bay + 120) + 10, FLOOR, FLOOR + 420, "Steel")
    box(m, x1 + 60, x1 + 140, -50, 50, FLOOR + 400, FLOOR + 412, "GlowWarm")
    # Inside: warm ceiling lights, rifle racks on the back wall, crates and a table
    for y in (-d / 4, d / 4):
        lamp(m, 0, y, h, 160)
    for k in range(4):
        y = y0 + 500 + k * (d - 1000) / 3
        box(m, x0 + t, x0 + t + 60, y - 300, y + 300, FLOOR, FLOOR + 190, "Steel")
        for r in range(6):
            yy = y - 250 + r * 100
            box(m, x0 + t + 60, x0 + t + 72, yy - 6, yy + 6, FLOOR + 50, FLOOR + 170, "Char")
    for k, (x, y) in enumerate(((x0 + 700, y1 - 300), (x0 + 900, y1 - 300), (x0 + 800, y1 - 300), (x1 - 600, y0 + 300), (x1 - 600, y0 + 520))):
        z = FLOOR + (80 if k == 2 else 0)
        box(m, x - 90, x + 90, y - 90, y + 90, z, z + 80, "Wood" if k % 2 else "Green")
    box(m, -150, 150, -400, 400, FLOOR + 80, FLOOR + 90, "Wood")
    for sx in (-1, 1):
        for sy in (-1, 1):
            box(m, sx * 130 - 5, sx * 130 + 5, sy * 380 - 5, sy * 380 + 5, FLOOR, FLOOR + 80, "Steel")
    return m


def command():
    """Two storeys: stairs on the back wall to the upper floor and on to the roof (radio mast, aircon)."""
    w, d, floors = COMMAND_W, COMMAND_D, COMMAND_FLOORS
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    fh = kit.FH
    top = FLOOR + floors * fh
    door_y = d * 0.25
    la, lb, ya, yb = kit.lanes(w, d)
    holes = {"front": [(door_y - 65, door_y + 65, FLOOR, FLOOR + 230, "door")], "back": [], "left": [], "right": []}
    for f in range(floors):
        z = kit.floor_z(f)
        holes["front"] += windows(y0 + T, y1 - T, z, 360, 220, 60, 230, skip=[(door_y, door_y)] if f == 0 else ())
        holes["back"] += windows(y0 + T, y1 - T, z, 360, 220, 60, 230, skip=[(ya - 60, yb + 60)])
        holes["left"] += windows(x0 + T, x1 - T, z, 360, 220, 60, 230, skip=[(la - 70, lb + 70)])
        holes["right"] += windows(x0 + T, x1 - T, z, 360, 220, 60, 230)
    parapet = top + 90
    wall(m, "y", x1 - T / 2, y0, y1, -20, parapet, "Siding", holes["front"])
    box(m, x0 - 6, x1 + 6, y0 - 6, y1 + 6, -20, FLOOR, "Concrete")
    wall(m, "y", x0 + T / 2, y0, y1, -20, parapet, "Siding", holes["back"])
    wall(m, "x", y0 + T / 2, x0 + T, x1 - T, -20, parapet, "Siding", holes["left"])
    wall(m, "x", y1 - T / 2, x0 + T, x1 - T, -20, parapet, "Siding", holes["right"])
    # Concrete band between the storeys and along the parapet
    for z in [kit.floor_z(f) - 12 for f in range(1, floors)] + [parapet - 10]:
        box(m, x0 - 8, x1 + 8, y0 - 8, y1 + 8, z, z + 24, "Concrete")
    ix0, ix1, iy0, iy1 = x0 + T, x1 - T, y0 + T, y1 - T
    for f in range(floors):
        z = kit.floor_z(f)
        lane, start, sgn = (la, ya, 1) if f % 2 == 0 else (lb, yb, -1)
        stairs(m, lane, start, sgn, z)
        upper = kit.floor_z(f + 1)
        for ly in (-d * 0.25, d * 0.25):
            lamp(m, x1 - w * 0.35, ly, upper - 24)
        slab(m, upper, ix0, ix1, iy0, iy1, (lane - kit.LANE / 2, lane + kit.LANE / 2, ya, yb), "Concrete")
    # Roof stair hut, as in lo_isle_kit.storeyed
    lane = la if (floors - 1) % 2 == 0 else lb
    hx0, hx1 = x0 + T, lb + kit.LANE / 2 + T
    if lane == la:
        hy0, hy1, door_side = ya - 40, yb + 220, [(yb + 40, yb + 180, top, top + 220, None)]
    else:
        hy0, hy1, door_side = y0, yb + 40, [(y0 + T + 20, ya - 20, top, top + 220, None)]
    wall(m, "y", hx1 - T / 2, hy0, hy1, top, top + 260, "Siding", door_side)
    wall(m, "y", hx0 + T / 2, hy0, hy1, top, top + 260, "Siding")
    if hy0 > y0:
        wall(m, "x", hy0 + T / 2, hx0 + T, hx1 - T, top, top + 260, "Siding")
    wall(m, "x", hy1 - T / 2, hx0 + T, hx1 - T, top, top + 260, "Siding")
    box(m, hx0 - 10, hx1 + 10, hy0 - 10, hy1 + 10, top + 260, top + 280, "Roof")
    # Porch roof over the door, on two posts, with a lamp
    box(m, x1, x1 + 280, door_y - 260, door_y + 260, FLOOR + 290, FLOOR + 302, "Roof")
    for s in (-1, 1):
        box(m, x1 + 250, x1 + 266, door_y + s * 240 - 8, door_y + s * 240 + 8, FLOOR, FLOOR + 290, "Steel")
    box(m, x1 + 60, x1 + 140, door_y - 40, door_y + 40, FLOOR + 282, FLOOR + 290, "GlowWarm")
    # Roof: radio mast with cross arms, a dish, an aircon unit
    mx, my = x1 - 300, y1 - 400
    m.cyl(mx, my, top, 12, 900, "Steel", seg=10)
    for k in range(3):
        z = top + 400 + k * 180
        box(m, mx - 4, mx + 4, my - 90 + k * 20, my + 90 - k * 20, z, z + 8, "Steel")
    m.ball(mx, my, top + 910, 14, "GlowEmber")
    m.cyl(x1 - 300, y0 + 500, top, 10, 120, "Steel", seg=8)
    m.ball(x1 - 300, y0 + 500, top + 160, 70, "White", ry=70, rz=30)
    box(m, x1 - 520, x1 - 260, -150, 150, top, top + 130, "White")
    box(m, x1 - 525, x1 - 255, -155, 155, top + 90, top + 100, "Char")
    return m


def hangar():
    w, d, h = HANGAR_W, HANGAR_D, HANGAR_H
    m = Model()
    x0, x1, y0, y1 = -w / 2, w / 2, -d / 2, d / 2
    back = h + 120  # the roof slopes down to the open front
    box(m, x0, x1, y0, y1, -20, FLOOR, "Concrete")
    high = [(y0 + T, y1 - T, back - 170, back - 70, "glass")]
    wall(m, "y", x0 + T / 2, y0, y1, -20, back, "Siding", windows(y0 + T, y1 - T, back - 230, 700, 400, 0, 120))
    for y in (y0 + T / 2, y1 - T / 2):
        wall(m, "x", y, x0 + T, x1 - 200, -20, h, "Siding")
    # Steel frame: corner columns on the open front (none in the middle, where the vehicle drives), a deep beam
    for y in (y0 + 20, y1 - 20):
        box(m, x1 - 220, x1 - 180, y - 20, y + 20, FLOOR, h, "Steel")
    box(m, x1 - 230, x1 - 170, y0, y1, h - 50, h, "Steel")
    # Trusses from front beam to back wall, under a sloped ribbed roof
    slope = math.degrees(math.atan2(back - h, w))
    n = 7
    for k in range(n):
        y = y0 + 20 + k * (d - 40) / (n - 1)
        m.box(0, y, (h + back) / 2 - 30, w + 10, 16, 40, "Steel", pitch=slope, bevel=0)
    m.box(-10, 0, (h + back) / 2 + 6, w + 160, d + 80, 10, "Roof", pitch=slope, bevel=0)
    for k in range(int(d // 300) + 1):
        y = y0 - 30 + k * 300
        m.box(-10, y, (h + back) / 2 + 13, w + 160, 8, 6, "Steel", pitch=slope, bevel=0)
    box(m, x1 + 60, x1 + 90, y0 - 40, y1 + 40, h - 30, h - 10, "Steel")  # gutter
    # Bay lines on the floor and lights under the roof
    for y in (-d / 4, d / 4):
        box(m, x0 + 300, x1 - 300, y - 6, y + 6, FLOOR, FLOOR + 1, "Paint")
    for k in range(3):
        lamp(m, 0, y0 + (k + 0.5) * d / 3, h - 40, 160)
    # Tool bench and drums on the back wall
    box(m, x0 + T, x0 + T + 80, y1 - 1400, y1 - 400, FLOOR, FLOOR + 95, "Wood")
    for k in range(3):
        m.cyl(x0 + T + 70, y0 + 400 + k * 90, FLOOR, 40, 110, ("Rust", "Blue", "Green")[k], seg=14)
    return m


def models(mats):
    for name, make in (("SM_LO_FobArmory", armory), ("SM_LO_FobCommand", command), ("SM_LO_FobHangar", hangar)):
        if wanted(name):
            make().save(name, mats, None, smooth=None)


# ---------------------------------------------------------------- map

def turn(x, y, yaw):
    r = math.radians(yaw)
    return x * math.cos(r) - y * math.sin(r), x * math.sin(r) + y * math.cos(r)


def placeholders():
    """The add_fob boxes, props and signs these buildings replace: (x0, x1, y0, y1) in world space."""
    ax, ay = ARMORY
    return [
        (ax - 2900, ax + 2600, ay - 2200, ay + 2200),                   # armory bunker, door, sandbags, sign
        (COMMAND[0] - 1550, COMMAND[0] + 1550, COMMAND[1] - 1000, COMMAND[1] + 1000),  # command post, flag, sign
        (CX - 9000, CX + 9000, DEPOT_Y - 2000, DEPOT_Y + 1800),          # sheds, vehicles, sign (not the apron)
    ]


def remove_old(b):
    gone = 0
    areas = placeholders()
    for a in list(b.actors.get_all_level_actors()):
        folder = str(a.get_folder_path())
        if folder.startswith(F):
            b.actors.destroy_actor(a)
            continue
        if folder != isl.F + "/FOB":
            continue
        p = a.get_actor_location()
        if not any(x0 <= p.x <= x1 and y0 <= p.y <= y1 for x0, x1, y0, y1 in areas):
            continue
        mesh = a.static_mesh_component.static_mesh if isinstance(a, unreal.StaticMeshActor) else None
        if p.z <= isl.TOP + 4.5 and not (mesh and mesh.get_name().startswith("SM_LO_")):
            continue  # the ground, apron and road slabs stay; props standing on the ground go
        b.actors.destroy_actor(a)
        gone += 1
    return gone


def glass(a):
    comp = a.static_mesh_component
    slot = comp.get_material_index("Glass")
    if slot >= 0 and isl.GLASS[0]:
        comp.set_material(slot, isl.GLASS[0])


def door(b, name_x, name_y, yaw, folder):
    isl.door(b, name_x, name_y, FLOOR, yaw, 118, folder)


def add_fob_buildings(b):
    """After lo_hubs. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    if not isl.GLASS[0]:
        isl.GLASS[0] = unreal.EditorAssetLibrary.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")
    gone = remove_old(b)
    f = F
    # Armory, front to -X
    ax, ay = ARMORY
    glass(b.prop("SM_LO_FobArmory", ax, ay, 0, 180, f))
    front = ax - ARMORY_W / 2
    for s in (-1, 1):
        b.prop("SM_LO_Sandbags", front - 520, ay + s * 620, 0, 90, f)
    b.text("ARMORY", front - 75, ay, ARMORY_H + 90, 180, 140, (130, 200, 255), f)
    for s in (-1, 1):  # the bunker has only slit windows, so light it from inside
        b.point(ax, ay + s * ARMORY_D / 4, ARMORY_H - 80, (1.0, 0.85, 0.65), 5000, 1800, f)
    # Command post, front to -Y; its door is a quarter along, away from the Duty terminal in the middle
    mx, my = COMMAND
    a = b.prop("SM_LO_FobCommand", mx, my, 0, -90, f)
    glass(a)
    dx, dy = turn(COMMAND_W / 2 - T / 2, COMMAND_D * 0.25, -90)
    door(b, mx + dx, my + dy, -90, f)
    b.prop("SM_LO_Flag", mx - COMMAND_D / 2 - 300, my - COMMAND_W / 2 - 200, 0, 0, f)
    b.text("MISSION TERMINAL", mx, my - COMMAND_W / 2 - 14, FLOOR + 2 * kit.FH + 40, -90, 110, (130, 220, 255), f)
    # Vehicle depot: three hangars, open to -Y, a vehicle in each
    for i in range(3):
        x = CX - 6000 + i * 6000
        hy = DEPOT_Y - 1900 + HANGAR_W / 2  # front on the apron edge (lo_islands: apron at DEPOT_Y - 2600, 1400 deep)
        glass(b.prop("SM_LO_FobHangar", x, hy, 0, -90, f))
        b.prop("SM_LO_Bulwark" if i != 1 else "SM_LO_Hauler", x, hy + 100, 0, 90, f)
    b.text("VEHICLE DEPOT", CX, DEPOT_Y - 1900 - 100, HANGAR_H + 60, -90, 150, (240, 220, 170), f)
    mark = b.box(CX, CY, -3100, 10, 10, 10, "Concrete", f, solid=False)
    mark.tags = [TAG]
    log("fob buildings: armory, command post, 3 hangars; {} placeholder actors removed".format(gone))
    return True
