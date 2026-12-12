"""LAST OUT: models for gameplay objects (pivot = centre of the box they stand in for) and clothing."""
import math
import random
import unreal

from lo_materials import ROOT, log
from lo_model import Model, wanted


def kiosk(color, screen):
    """Upright terminal with a slanted screen. Pivot 50 above the ground."""
    m = Model()
    m.box(0, 0, -46, 70, 80, 8, "Concrete").box(-8, 0, -8, 44, 66, 76, color)
    m.prism([(-30, 0), (34, 0), (34, 6), (-6, 56), (-30, 56)], 0, 0, 28, 74, color)
    # The slope runs from (34, 34) up to (-6, 84)
    m.box(14.6, 0, 59.6, 46, 62, 3, "Char", pitch=-51.3).box(15.6, 0, 60.5, 38, 54, 2, screen, pitch=-51.3, bevel=0)
    m.box(36, 0, 31, 14, 66, 4, "Steel")
    for i in range(6):
        for j in range(2):
            m.box(33 + j * 6, -22 + i * 9, 34, 4, 6, 2, "White" if (i + j) % 4 else "FreightOchre", bevel=0.3)
    for i in range(6):
        m.box(14.5, 0, -32 + i * 5, 2, 44, 1.6, "Char", bevel=0)
    m.box(14.5, 22, 8, 2, 10, 16, "Steel").cyl(-24, 26, 98, 1.5, 34, "Steel", seg=8).ball(-24, 26, 116, 4, screen)
    return m


def objects(mats):
    if not wanted("SM_LO_CameraHead"):
        return
    kiosk("Blue", "GlowBlue").save("SM_LO_KioskBlue", mats, False)
    kiosk("FreightOchre", "GlowWarm").save("SM_LO_KioskOchre", mats, False)
    kiosk("FreightTeal", "GlowBlue").save("SM_LO_KioskTeal", mats, False)

    m = Model()
    m.box(0, 0, -46, 100, 100, 8, "Steel").box(0, 0, 47, 100, 100, 6, "Steel")
    for x in (-47, 47):
        for y in (-47, 47):
            m.box(x, y, 0, 6, 6, 100, "Steel")
    for i in range(-4, 5):
        for s in (-47, 47):
            m.cyl(i * 10, s, 0, 0.9, 92, "Steel", seg=6).cyl(s, i * 10, 0, 0.9, 92, "Steel", seg=6)
    m.box(-12, -16, -22, 56, 48, 40, "Wood").box(-14, 18, -27, 44, 30, 30, "Green").box(-10, -10, 10, 40, 40, 22, "FreightOchre", yaw=12)
    m.box(49, 0, 0, 4, 16, 18, "Char").ring(52, 0, 10, 5, 1.2, "Steel", axis="x")
    m.save("SM_LO_SupplyCage", mats, False)

    m = Model()
    m.ball(0, 0, -2, 33, "Fabric", ry=19, rz=16, steps=12)
    for x in (-16, 16):
        m.ring(x, 0, -1, 18, 1.6, "Char", axis="x")
    m.box(0, 0, 13, 44, 3, 2, "Steel")
    m.save("SM_LO_LootBag", mats, False)

    m = Model()
    m.cyl(0, 0, -44, 46, 12, "Concrete", seg=20).cyl(0, 0, 0, 14, 90, "Green", seg=16).box(0, 0, 10, 44, 44, 40, "Steel")
    for i in range(3):
        m.ring(0, 0, 40 + i * 9, 16, 3, "GlowGreen")
    m.box(23, 0, 12, 3, 30, 24, "GlowGreen", bevel=0).cyl(0, 0, 80, 3, 40, "Steel", seg=8)
    m.save("SM_LO_Beacon", mats, False)

    m = Model()
    for i in range(2):
        y, c = -25 + i * 50, "FreightTeal" if i else "Steel"
        m.box(0, y, 40, 56, 48, 180, c).box(29, y, 42, 3, 43, 170, c).box(32, y + 15, 40, 4, 3, 16, "Char")
        for k in range(5):
            m.box(31, y, 98 + k * 5, 2, 24, 2, "Char", bevel=0)
    m.box(0, 0, -48, 60, 102, 6, "Char")
    m.save("SM_LO_Locker", mats, False)

    m = Model()
    m.box(0, 0, -20, 54, 86, 60, "White").box(0, 0, 14, 62, 94, 8, "Steel").box(28, 0, -18, 3, 34, 10, "GlowGreen", bevel=0).box(28.2, 0, -18, 3, 10, 34, "GlowGreen", bevel=0)
    m.box(-6, -24, 25, 30, 20, 14, "White").box(-4, 14, 22, 26, 34, 8, "Steel").cyl(0, 36, 27, 4, 18, "GlowBlue", seg=10).cyl(-18, 30, 70, 1.5, 110, "Steel", seg=8)
    m.box(-18, 30, 122, 4, 26, 2, "Steel").ball(-18, 40, 108, 6, "Glass", rz=12)
    m.save("SM_LO_MedPost", mats, False)

    m = Model()
    m.box(-3, 0, 0, 16, 58, 78, "Steel").box(7, 0, 6, 4, 50, 60, "White").box(10, -10, 18, 2, 22, 12, "GlowEmber", bevel=0)
    for i in range(3):
        for k in range(3):
            m.box(10, 8 + i * 7, 8 + k * 7, 2, 5, 5, "Char", bevel=0)
    for y in (-18, 0, 18):
        m.cyl(-4, y, -48, 2.2, 24, "Char", seg=8)
    m.cyl(10, -16, -8, 4, 4, "GlowEmber", axis="x", seg=10)
    m.save("SM_LO_AlarmPanel", mats, False)

    m = Model()
    m.box(0, 0, 22, 70, 130, 6, "Wood").box(0, 0, 10, 4, 120, 16, "Wood")
    for x in (-28, 28):
        for y in (-56, 56):
            m.box(x, y, -14, 7, 7, 70, "Wood")
    m.box(0, -34, 32, 40, 34, 14, "Char").box(0, -34, 42, 38, 32, 2, "Green").box(4, 22, 28, 26, 30, 6, "Sand").box(6, 24, 33, 20, 12, 4, "Green")
    m.cyl(-18, 50, 40, 5, 30, "Steel", seg=10, top=4).ball(-18, 50, 60, 8, "GlowWarm")
    m.save("SM_LO_FenceTable", mats, False)

    m = Model()
    for y in (-40, 40):
        m.box(0, y, 10, 8, 8, 120, "Wood").cyl(0, y, -44, 14, 12, "Concrete", seg=10)
    for i in range(3):
        m.box(5, 0, 18 + i * 17, 4, 104, 15, "Wood", roll=(i - 1) * 0.8)
    m.box(8, 0, 36, 1.5, 70, 34, "Paint", bevel=0)
    m.save("SM_LO_PlotPost", mats, False)

    m = Model()
    m.cyl(0, 0, -186, 60, 28, "Concrete", seg=8, top=44).cyl(0, 0, 60, 7, 480, "Steel", seg=12, top=4).ball(0, 0, 304, 9, "FreightOchre")
    for i in range(7):
        m.box(math.sin(i * 1.1) * 4, 14 + i * 22, 250 - i * 2.5, 2, 24, 96 - i * 3, "Rust" if i % 3 else "Sand", yaw=math.cos(i * 1.1) * -12, bevel=0)
    m.box(0, 0, -150, 50, 50, 50, "Steel", yaw=45)
    m.save("SM_LO_Flag", mats, False)

    m = Model()
    m.box(0, 0, -22, 84, 110, 54, "Green").box(0, 0, 8, 88, 114, 8, "Green").box(44, -26, 0, 5, 12, 18, "Steel").box(44, 26, 0, 5, 12, 18, "Steel")
    for y in (-58, 58):
        m.box(0, y, -18, 34, 5, 6, "Char")
    m.box(-14, 0, 14, 70, 124, 3, "Fabric", pitch=3, yaw=8)
    m.save("SM_LO_StashBox", mats, False)

    m = Model()
    m.box(0, 0, 0, 10, 196, 256, "Steel")
    for y in (-48, 48):
        for z in (-62, 62):
            m.box(6, y, z, 4, 78, 100, "Steel").box(-6, y, z, 4, 78, 100, "Steel")
    m.box(9, -78, -6, 8, 10, 34, "Char").box(8, 0, 0, 4, 190, 12, "FreightOchre").box(-8, 0, 0, 4, 190, 12, "FreightOchre")
    m.save("SM_LO_Door", mats, False)

    m = Model()
    for x in (-34, 34):
        for y in (-76, 0, 76):
            m.box(x, y, 10, 6, 6, 136, "Steel")
    rng = random.Random(8)
    for z in (-44, 0, 48):
        m.box(0, 0, z, 76, 160, 4, "Steel")
        for i in range(4):
            h = rng.uniform(20, 34)
            m.box(rng.uniform(-6, 6), -57 + i * 38, z + 2 + h / 2, 50, 32, h, rng.choice(("Wood", "FreightOchre", "Green", "FreightTeal")), yaw=rng.uniform(-6, 6))
    m.save("SM_LO_StorageRack", mats, False)

    m = Model()
    m.box(0, 0, 38, 80, 220, 8, "Wood").box(-36, 0, 90, 4, 216, 96, "Wood").box(0, 0, -28, 70, 200, 4, "Steel")
    for x in (-32, 32):
        for y in (-100, 100):
            m.box(x, y, -6, 8, 8, 82, "Steel")
    m.box(18, -80, 52, 24, 20, 20, "Blue").box(32, -80, 56, 12, 26, 10, "Steel").cyl(0, 70, 54, 14, 24, "FreightOchre", axis="y")
    rng = random.Random(5)
    for i in range(10):
        m.box(-33, -95 + i * 21, 95 + rng.uniform(-14, 14), 3, rng.uniform(4, 9), rng.uniform(22, 44), rng.choice(("Steel", "Char", "FreightOchre")), bevel=0)
    m.box(6, 0, 48, 34, 44, 12, "Steel", yaw=12).box(-30, 0, 146, 22, 120, 6, "GlowWarm")
    m.save("SM_LO_Workbench", mats, False)

    m = Model()
    m.box(-2, 0, 0, 46, 20, 18, "White").box(24, 0, 0, 8, 22, 20, "Char").cyl(29, 0, 0, 8, 4, "Glass", axis="x").box(4, 0, 11, 62, 24, 3, "White").ball(20, 7, 7, 2, "GlowEmber")
    m.cyl(-18, 0, -14, 4, 14, "Steel", seg=10)
    m.save("SM_LO_CameraHead", mats, False)


def measure():
    """Reads the base body, so clothing fits whatever mesh is installed. Feet at 0, facing +Y, left is +X."""
    body = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    found = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False)
    items = next(v for v in found if isinstance(v, unreal.GeometryScriptVectorList)) if isinstance(found, tuple) else found
    pts = [(v.x, v.y, v.z) for v in unreal.GeometryScript_List.convert_vector_list_to_array(items)]
    top = max(p[2] for p in pts)
    far = max(abs(p[0]) for p in pts)
    head = [p for p in pts if top - 19 < p[2] < top - 3 and abs(p[0]) < 16]
    torso = [p for p in pts if abs(p[2] - top * 0.72) < 5 and abs(p[0]) < 12]
    side = [p for p in pts if abs(p[2] - top * 0.62) < 4 and abs(p[0]) < 24]
    r = {"y": (max(p[1] for p in head) + min(p[1] for p in head)) / 2, "z": top - 13.0, "top": top, "rx": max(abs(p[0]) for p in head),
         "ry": (max(p[1] for p in head) - min(p[1] for p in head)) / 2, "front": max(p[1] for p in torso), "back": min(p[1] for p in torso),
         "chest": top * 0.72, "width": max(abs(p[0]) for p in side), "far": far}
    log("measure " + ", ".join("{}={:.1f}".format(k, v) for k, v in r.items()))
    for z in range(int(top) - 39, int(top) + 1, 3):
        ring = [p for p in pts if abs(p[2] - z) < 1.5 and abs(p[0]) < 25]
        if ring:
            log("  z={} x={:.1f} y={:.1f}..{:.1f}".format(z, max(abs(p[0]) for p in ring), min(p[1] for p in ring), max(p[1] for p in ring)))
    for x in range(20, int(far) + 1, 5):
        ring = [p for p in pts if abs(p[0] - x) < 2.5 and p[2] > 70]
        if ring:
            log("  arm x={} z={:.1f}..{:.1f}".format(x, min(p[2] for p in ring), max(p[2] for p in ring)))
    return r


def wrap(m, mat, low, high, side, thick):
    """Adds a band of cloth cut from the clothed body, so it follows the chest."""
    part = unreal.DynamicMesh()
    body = unreal.load_asset(ROOT + "/Characters/SKM_LO_Male")
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, part, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    unreal.GeometryScript_MeshRepair.weld_mesh_edges(part, unreal.GeometryScriptWeldEdgesOptions())
    o = unreal.GeometryScriptMeshPlaneCutOptions()
    o.set_editor_property("fill_holes", False)
    o.set_editor_property("fill_spans", False)
    # Each frame points at the half that goes.
    for at, way in (((0, 0, high), (0, 0, 1)), ((0, 0, low), (0, 0, -1)), ((side, 0, 0), (1, 0, 0)), ((-side, 0, 0), (-1, 0, 0))):
        frame = unreal.Transform(unreal.Vector(*at), unreal.MathLibrary.make_rot_from_z(unreal.Vector(*way)), unreal.Vector(1, 1, 1))
        unreal.GeometryScript_MeshBooleans.apply_mesh_plane_cut(part, frame, o)
    box = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(part)
    log("wrap {} z={:.0f}..{:.0f} x={:.0f}..{:.0f}".format(mat, box.min.z, box.max.z, box.min.x, box.max.x))
    s = unreal.GeometryScriptMeshOffsetOptions()
    s.set_editor_property("offset_distance", thick)
    s.set_editor_property("solve_steps", 3)
    unreal.GeometryScript_MeshModeling.apply_mesh_shell(part, s)
    m.options(mat)
    clear = next(getattr(unreal.GeometryScript_Materials, n) for n in dir(unreal.GeometryScript_Materials) if n.startswith("clear_material"))
    clear(part, m.slots.index(mat))
    unreal.GeometryScript_MeshEdits.append_mesh(m.mesh, part, unreal.Transform())


# The tattoo picked at the end of the intake cutscene, worn as a chest patch (owner, 2026-12-12; ids by GAME_SYSTEMS)
INTAKE_PATCHES = ("SM_LO_PatchRaven", "SM_LO_PatchKey", "SM_LO_PatchCompass", "SM_LO_PatchSerpent")


def intake_patches(mats, px, py, pz):
    """Four chest patches in the PatchRecon spot: a stitched base, then the design raised on its face (+Y).
    In the patch plane x is across and z is up, so a turn in that plane is a pitch."""
    def base(color, field):
        m = Model()
        m.box(px, py, pz, 8.4, 0.5, 7.0, color, bevel=0.25).box(px, py + 0.3, pz, 7.4, 0.2, 6.0, field, bevel=0)
        for z in (pz - 3.6, pz + 3.6):
            m.box(px, py + 0.1, z, 8.6, 0.6, 0.4, "Char", bevel=0)
        return m

    def bar(m, x, z, length, width, angle, mat, lift=0.5):
        m.box(px + x, py + lift, pz + z, length, 0.2, width, mat, pitch=angle, bevel=0)
        return m

    if wanted("SM_LO_PatchRaven"):  # a raven in flight: black body and spread wings on blue
        m = base("Char", "Blue")
        m.ball(px, py + 0.5, pz - 0.3, 1.1, "Char", ry=0.3, rz=0.7)
        m.ball(px + 1.0, py + 0.55, pz + 0.4, 0.55, "Char", ry=0.3)
        bar(m, 0.9, 0.35, 0.7, 0.3, 0, "GoldMetal", 0.62)  # beak
        for s in (-1, 1):
            bar(m, s * 1.9, 0.5, 3.0, 0.9, s * -25, "Char")
            bar(m, s * 3.0, 1.2, 1.6, 0.5, s * -50, "Char")
        bar(m, -0.9, -1.3, 1.4, 0.6, 35, "Char")  # tail
        m.save("SM_LO_PatchRaven", mats, False)
    if wanted("SM_LO_PatchKey"):  # a skeleton key crossed with a knife on ochre
        m = base("Char", "FreightOchre")
        bar(m, 0, 0, 6.0, 0.45, 45, "Steel")
        m.ring(px - 2.2, py + 0.55, pz + 2.2, 0.8, 0.22, "Steel", axis="y")
        bar(m, 2.0, -1.3, 0.9, 0.35, -45, "Steel").box(px + 2.4, py + 0.5, pz - 1.6, 0.6, 0.2, 0.35, "Steel", pitch=45, bevel=0)
        bar(m, 0.9, 0.9, 3.8, 0.6, -45, "White", 0.6)   # blade
        bar(m, -1.7, -1.7, 2.0, 0.7, -45, "WarmWood", 0.6)  # handle
        m.save("SM_LO_PatchKey", mats, False)
    if wanted("SM_LO_PatchCompass"):  # a compass rose on teal
        m = base("Char", "FreightTeal")
        m.ring(px, py + 0.45, pz, 2.5, 0.2, "Sand", axis="y")
        for angle, length, mat in ((0, 5.6, "White"), (90, 5.6, "White"), (45, 3.6, "Sand"), (-45, 3.6, "Sand")):
            bar(m, 0, 0, length, 0.55, angle, mat, 0.55)
        bar(m, 0, 2.2, 0.7, 0.7, 45, "CarRed", 0.62)  # north point
        m.ball(px, py + 0.65, pz, 0.45, "Char")
        m.save("SM_LO_PatchCompass", mats, False)
    if wanted("SM_LO_PatchSerpent"):  # a coiled snake on olive
        m = base("Char", "Green")
        m.ring(px, py + 0.45, pz - 0.4, 2.3, 0.4, "GoldMetal", axis="y")
        m.ring(px, py + 0.5, pz - 0.4, 1.3, 0.35, "GoldMetal", axis="y")
        bar(m, 1.6, 2.0, 1.8, 0.55, -40, "GoldMetal")    # neck rising out of the coil
        m.ball(px + 2.4, py + 0.6, pz + 2.6, 0.6, "GoldMetal", ry=0.3, rz=0.45)
        m.box(px + 2.9, py + 0.7, pz + 2.6, 0.6, 0.15, 0.1, "CarRed", bevel=0)  # tongue
        m.save("SM_LO_PatchSerpent", mats, False)


def board_extras(mats, f):
    """Operation Board rewards worn on the body: chest patch, hip charms, neck tattoo. Fitted to the measured body
    (feet at 0, facing +Y, left is +X)."""
    names = ("SM_LO_PatchRecon", "SM_LO_CharmWire", "SM_LO_CharmKeyring", "SM_LO_CharmDice", "SM_LO_TattooLedger") + INTAKE_PATCHES
    if not any(wanted(n) for n in names):
        return
    body = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    found = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False)
    items = next(v for v in found if isinstance(v, unreal.GeometryScriptVectorList)) if isinstance(found, tuple) else found
    pts = [(v.x, v.y, v.z) for v in unreal.GeometryScript_List.convert_vector_list_to_array(items)]
    top, chest = f["top"], f["chest"]

    def front_at(x, z):
        near = [p[1] for p in pts if abs(p[0] - x) < 2.5 and abs(p[2] - z) < 2.5]
        return max(near) if near else f["front"]

    def side_at(z, y, limit=24):
        near = [p[0] for p in pts if abs(p[2] - z) < 2.0 and abs(p[1] - y) < 4.0 and 0 < p[0] < limit]
        return max(near) if near else f["width"]

    # Patch: upper left chest, standing just proud of a vest (the vest shell is under 2 cm thick)
    if wanted("SM_LO_PatchRecon"):
        px, pz = 9.0, chest + 9.0
        py = front_at(px, pz) + 2.4
        m = Model()  # olive recon patch: stitched border, crosshair, a little eye
        m.box(px, py, pz, 8.4, 0.5, 7.0, "Green", bevel=0.25).box(px, py + 0.3, pz, 7.4, 0.2, 6.0, "Leaf", bevel=0)
        m.ring(px, py + 0.45, pz, 2.2, 0.28, "Sand", axis="y")
        m.box(px, py + 0.5, pz, 0.35, 0.2, 5.4, "Sand", bevel=0).box(px, py + 0.5, pz, 5.4, 0.2, 0.35, "Sand", bevel=0)
        m.ball(px, py + 0.55, pz, 0.7, "Char")
        for z in (pz - 3.6, pz + 3.6):
            m.box(px, py + 0.1, z, 8.6, 0.6, 0.4, "Char", bevel=0)
        m.save("SM_LO_PatchRecon", mats, False)
    if any(wanted(n) for n in INTAKE_PATCHES):
        px, pz = 9.0, chest + 9.0
        intake_patches(mats, px, front_at(px, pz) + 2.4, pz)

    # Charms: clipped high on the right chest, across from the patch, hanging down the front (+Y)
    hz = chest + 8.0
    hx = -9.0
    hy = max(front_at(hx, z) for z in (hz, hz - 8, hz - 16)) + 2.6

    def charm_base():
        m = Model()
        m.box(hx, hy, hz, 3.0, 1.2, 4.0, "Steel", bevel=0.3)
        m.ring(hx, hy + 0.4, hz - 3.2, 1.2, 0.3, "Steel", axis="y")
        for i in range(3):
            m.ball(hx, hy + 0.4, hz - 5.2 - i * 1.5, 0.5, "Steel")
        return m, hy + 0.4, hz - 10.0

    if wanted("SM_LO_CharmWire"):
        m, y, z = charm_base()
        for i in range(6):  # a little copper coil with a bare end
            m.ring(hx, y, z - i * 0.9, 1.8, 0.4, "Rust")
        m.cyl(hx + 1.6, y, z - 6.5, 0.25, 4, "GoldMetal", seg=6, pitch=30).ball(hx + 2.6, y, z - 8.2, 0.45, "GlowEmber")
        m.save("SM_LO_CharmWire", mats, False)
    if wanted("SM_LO_CharmKeyring"):
        m, y, z = charm_base()
        m.ring(hx, y, z - 1.0, 2.6, 0.3, "Steel", axis="y")
        for dx, mat in ((-1.6, "GoldMetal"), (0.0, "Steel"), (1.6, "Green")):
            m.cyl(hx + dx, y, z - 4.5, 0.35, 4.0, "Steel", seg=6).box(hx + dx, y, z - 2.0, 1.6, 0.5, 1.6, mat, bevel=0.2)
            m.box(hx + dx + 0.4, y, z - 6.0, 0.8, 0.4, 0.6, "Steel", bevel=0)
        m.save("SM_LO_CharmKeyring", mats, False)
    if wanted("SM_LO_CharmDice"):
        m, y, z = charm_base()
        for k, (dx, dz) in enumerate(((-1.4, -1.8), (1.4, -3.4))):
            c = (hx + dx, y + 1.0, z + dz)
            m.box(c[0], c[1], c[2], 2.6, 2.6, 2.6, "CleanWhite", bevel=0.45)
            for ox, oz in ((0, 0), (-0.7, 0.7), (0.7, -0.7))[: 2 + k]:
                m.ball(c[0] + ox, c[1] + 1.32, c[2] + oz, 0.28, "CarRed", steps=6)
        m.save("SM_LO_CharmDice", mats, False)
    # Tattoo: a ledger of tally marks on the nape, where the over-the-shoulder camera sees it
    if wanted("SM_LO_TattooLedger"):
        nz = top - 25.0
        back = [p[1] for p in pts if abs(p[0]) < 2.5 and abs(p[2] - nz) < 2.0]
        ny = (min(back) if back else f["back"]) - 0.7
        unreal.log("LOBUILD tattoo nape y={:.1f} z={:.1f}".format(ny, nz))
        m = Model()
        for i in range(4):
            m.box(-2.0 + i * 1.3, ny, nz, 0.45, 0.25, 3.4, "Char", bevel=0)
        m.box(0.0, ny - 0.05, nz, 5.6, 0.25, 0.45, "Char", bevel=0, pitch=35)
        m.box(-0.1, ny, nz - 2.9, 6.0, 0.25, 0.3, "Char", bevel=0).box(-0.1, ny, nz + 2.9, 6.0, 0.25, 0.3, "Char", bevel=0)
        m.save("SM_LO_TattooLedger", mats, False)

def board_masks(mats, f):
    """Operation Board reward masks, on the same face fit as the plain mask."""
    y, z, rx, ry = f["y"], f["z"], f["rx"], f["ry"]
    if wanted("SM_LO_MaskDriller"):
        m = Model()  # hazard-yellow welding shell, round goggles, a drill-bit nose
        m.ball(0, y + ry * 0.30, z - 1, rx + 1.0, "FreightOchre", ry=ry * 0.86, rz=10.5, steps=14)
        m.box(0, y + ry * 1.04, z + 6.5, rx * 2.0, 1.2, 1.6, "Char", bevel=0)
        for x in (-3.8, 3.8):
            m.cyl(x, y + ry * 1.05, z + 2.2, 2.7, 2.2, "Steel", axis="y", seg=16).cyl(x, y + ry * 1.12, z + 2.2, 2.0, 0.6, "GlowWarm", axis="y", seg=16)
        m.cyl(0, y + ry * 1.18, z - 3.5, 1.6, 5, "Steel", axis="y", seg=10, top=0.4)
        m.save("SM_LO_MaskDriller", mats, False)
    if wanted("SM_LO_MaskSilence"):
        m = Model()  # smooth white shell, no mouth, two black slits
        m.ball(0, y + ry * 0.30, z - 1, rx + 1.0, "CleanWhite", ry=ry * 0.88, rz=10.8, steps=16)
        for x in (-3.6, 3.6):
            m.box(x, y + ry * 1.07, z + 2.2, 3.4, 1.0, 0.9, "Char", bevel=0)
        m.save("SM_LO_MaskSilence", mats, False)
    if wanted("SM_LO_MaskLastOut"):
        m = Model()  # signature: black shell, gold brow and jaw trim, ember eyes
        m.ball(0, y + ry * 0.30, z - 1, rx + 1.0, "Char", ry=ry * 0.86, rz=10.5, steps=16)
        m.box(0, y + ry * 1.05, z + 4.8, rx * 1.8, 1.0, 1.0, "GoldMetal", bevel=0.3).box(0, y + ry * 0.98, z - 7.5, rx * 1.4, 1.0, 1.0, "GoldMetal", bevel=0.3)
        for x in (-3.6, 3.6):
            m.ball(x, y + ry * 1.06, z + 2.2, 2.3, "GlowEmber", ry=1.6, rz=1.1, steps=8)
        m.box(0, y + ry * 1.12, z - 2.5, 0.8, 1.2, 6, "GoldMetal", bevel=0)
        m.save("SM_LO_MaskLastOut", mats, False)


def clothing(mats, f):
    board_masks(mats, f)
    board_extras(mats, f)
    if not wanted("SM_LO_Pack"):
        return
    y, z, rx, ry, top = f["y"], f["z"], f["rx"], f["ry"], f["top"]
    front, back, chest, width = f["front"], f["back"], f["chest"], f["width"]
    # Mask: hard shell, two ember eyes, a filter
    m = Model()
    m.ball(0, y + ry * 0.30, z - 1, rx + 1.0, "Char", ry=ry * 0.86, rz=10.5, steps=14)
    for x in (-3.6, 3.6):
        m.ball(x, y + ry * 1.06, z + 2.2, 2.5, "GlowEmber", ry=1.8, rz=1.2, steps=8)
    m.cyl(0, y + ry * 1.16, z - 5, 3.2, 4, "Steel", axis="y", seg=14).box(0, y + ry * 1.14, z + 2, 1.2, 2, 7, "Rust", bevel=0)
    m.save("SM_LO_Mask", mats, False)
    m = Model()
    m.ball(0, y, top - 6.5, rx + 1.3, "Fabric", ry=ry + 1.3, rz=8.5, steps=14).ball(0, y, top - 9, rx + 1.9, "Sand", ry=ry + 1.9, rz=3, steps=12)
    m.save("SM_LO_Beanie", mats, False)
    m = Model()
    m.ball(0, y, top - 5, rx + 1.0, "Blue", ry=ry + 1.0, rz=7, steps=14).ball(0, y + ry + 3, top - 6.6, rx * 0.85, "Char", ry=7, rz=0.9, steps=10)
    m.box(0, y + ry + 0.9, top - 2.5, 4, 1, 3, "Steel", bevel=0)
    m.save("SM_LO_Cap", mats, False)
    m = Model()
    m.ball(0, y, top - 5, rx + 2.6, "Char", ry=ry + 2.6, rz=10, steps=16).box(0, y + ry + 2, top - 3, 5, 3, 5, "Steel", bevel=0.4)
    for x in (-1, 1):
        m.box(x * (rx + 1.6), y, top - 13, 2.4, 8, 9, "Char", bevel=0.6)
    m.ball(0, y + ry * 0.55, top - 12.5, rx + 1.1, "Glass", ry=ry * 0.75, rz=3.4, steps=12)
    m.save("SM_LO_Helmet", mats, False)
    m = Model()
    m.ball(0, y, top - 4, rx + 2.4, "FreightOchre", ry=ry + 2.4, rz=8, steps=16).ball(0, y + 1.5, top - 5.5, rx + 4, "FreightOchre", ry=ry + 4.5, rz=1.0, steps=12)
    m.box(0, y, top + 3.4, 3, ry * 1.7, 1.6, "FreightOchre", bevel=0)
    m.save("SM_LO_HardHat", mats, False)
    for name, heavy, cloth in (("SM_LO_Vest", 0, "FreightOchre"), ("SM_LO_VestHeavy", 1, "Fabric")):
        m = Model()
        t = 1.3 + heavy * 1.0
        wrap(m, cloth, 105, 149, 17.0, t)
        wrap(m, "White" if not heavy else "Char", 115, 119, 17.2, t + 0.35)
        wrap(m, "White" if not heavy else "Char", 127, 131, 17.2, t + 0.35)
        if heavy:
            wrap(m, "Char", 103, 109, 18.0, t + 0.6)
            for i in range(4):
                m.box(-13.5 + i * 9, front + t + 2.4, chest - 15, 7.5, 4, 12, "Sand", bevel=0.8)
            m.box(9, front + t + 2.4, chest + 5, 5, 3, 9, "Char", bevel=0.5).cyl(9, front + t + 2.4, chest + 13, 0.6, 10, "Char", seg=6)
            m.box(0, back - t - 1.5, chest - 2, 26, 3, 30, "Sand", bevel=1.0)
        m.save(name, mats, False)
    m = Model()
    m.box(0, back - 8, chest - 10, 30, 15, 40, "Fabric", bevel=3.5).box(0, back - 17, chest - 17, 22, 6, 20, "Fabric", bevel=2).cyl(0, back - 8, chest + 14, 6.5, 32, "Sand", axis="x", seg=14)
    for x in (-1, 1):
        m.box(x * 9.5, (front + back) / 2, chest + 13, 4, front - back + 3, 2, "Char", bevel=0.4).box(x * 9.5, front + 0.6, chest - 1, 4, 1.6, 28, "Char", bevel=0.4)
        m.box(x * 8, back - 16.5, chest + 2, 2.4, 1.5, 22, "Char", bevel=0.2)
    m.save("SM_LO_Pack", mats, False)

