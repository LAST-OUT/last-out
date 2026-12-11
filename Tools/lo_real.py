"""LAST OUT: models made from Unreal's own template content (copied by CopyEngineArt.ps1), fitted to our pivots.

Epic's template art, not ours: sports car, off-road car, rifle and pistol.
"""
import math
import random
import unreal

from lo_materials import EAL, MEL, REBUILD, ROOT, create, log
from lo_model import Model, place, wanted

CAR = "/Game/Vehicles/SportsCar/"
BUGGY = "/Game/Vehicles/OffroadCar/"


def paint(name, parent, key, color):
    mi, new = create("MI_LO_Real_" + name, "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if new or REBUILD:
        MEL.set_material_instance_parent(mi, EAL.load_asset(parent))
        MEL.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(color[0], color[1], color[2], 1))
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi)
    return mi


def simplify(mesh, tris):
    unreal.GeometryScript_MeshSimplification.apply_editor_simplify_to_triangle_count(mesh, tris)


class Real(Model):
    """A Model that can also take whole existing meshes, keeping their own materials, normals and UVs."""

    def __init__(self):
        super().__init__()
        self.own = {}

    def add(self, path, at, swap=None, drop=(), tris=0):
        """swap: material name -> replacement. drop: material names whose triangles are left out."""
        source = EAL.load_asset(path)
        part = unreal.DynamicMesh()
        if isinstance(source, unreal.SkeletalMesh):
            o, lod = unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()
            unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(source, part, o, lod)
            found = [m.get_editor_property("material_interface") for m in source.get_editor_property("materials")]
        else:
            o, lod = unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()
            unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(source, part, o, lod)
            found = [m.material_interface for m in source.static_materials]
        tool = unreal.GeometryScript_Materials
        for i, mat in enumerate(found):
            if mat and mat.get_name() in drop:
                tool.delete_triangles_by_material_id(part, i)
        if tris and part.get_triangle_count() > tris:
            simplify(part, tris)
        # Two passes so that new numbers never collide with old ones.
        for i in range(len(found)):
            tool.remap_material_i_ds(part, i, 1000 + i)
        for i, mat in enumerate(found):
            mat = (swap or {}).get(mat.get_name() if mat else "", mat)
            name = mat.get_name()
            if name not in self.slots:
                self.slots.append(name)
            self.own[name] = mat
            tool.remap_material_i_ds(part, 1000 + i, self.slots.index(name))
        unreal.GeometryScript_MeshEdits.append_mesh(self.mesh, part, at)
        return self

    def save_real(self, name, mats, solid, lods=()):
        table = {"P_" + s: self.own[s] if s in self.own else mats["P_" + s] for s in self.slots}
        self.save(name, table, solid, None)
        if lods:
            asset = EAL.load_asset("{}/Meshes/{}".format(ROOT, name))
            full = self.mesh.get_triangle_count()
            for i, share in enumerate(lods):  # Simpler versions for further away
                simplify(self.mesh, int(full * share))
                o = unreal.GeometryScriptCopyMeshToAssetOptions()
                o.set_editor_property("enable_recompute_tangents", True)
                lod = unreal.GeometryScriptMeshWriteLOD()
                lod.set_editor_property("lod_index", i + 1)
                unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(self.mesh, asset, o, lod)
            EAL.save_loaded_asset(asset, False)
            log("lods {} {} tris {}".format(name, asset.get_num_lods(), [asset.get_num_triangles(i) for i in range(asset.get_num_lods())]))


def scaled(x, y, z, s, yaw=0.0, roll=0.0):
    return unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=0, yaw=yaw), unreal.Vector(s, s, s))


def axle_roll():
    """The roll that turns a wheel's outer face (+Y) to +Z, which is how the vehicle code holds wheels."""
    up = unreal.MathLibrary.transform_direction(place(0, 0, 0, 0, 0, 90), unreal.Vector(0, 1, 0)).z
    return 90 if up > 0 else -90


CAR_LODS = [0.4, 0.1]


def sports(color, wheels):
    """Wheel centres: 135 / -129 along, 90 out, 26 up. Tyre radius 39, so the road is at -13. Origin goes 85 above it."""
    m = Real()
    m.add(CAR + "SM_SportsCar", place(0, 0, -72), {"MI_SportsCarBody": color})
    m.add(CAR + "SM_SportsCar_Glass", place(0, 0, -72))
    if wheels:
        for x in (135, -129):
            m.add(CAR + "SM_SportsCar_Wheel", place(x, 90, -46)).add(CAR + "SM_SportsCar_Wheel", place(x, -90, -46, yaw=180))
    return m


def build(mats):
    body = CAR + "Materials/MI_SportsCarBody"
    colors = {name: paint(name, parent, key, c) for name, parent, key, c in (
        ("SportRed", body, "Paint Tint", (0.5, 0.012, 0.01)), ("SportBlue", body, "Paint Tint", (0.012, 0.09, 0.5)), ("SportOrange", body, "Paint Tint", (0.8, 0.2, 0.01)),
        ("SportWhite", body, "Paint Tint", (0.62, 0.63, 0.64)), ("SportTeal", body, "Paint Tint", (0.01, 0.2, 0.22)))}
    solid = [(8, 0, -38, 460, 220, 50), (-10, 0, 12, 230, 160, 60)]
    if wanted("SM_LO_CarA") or not EAL.does_asset_exist(ROOT + "/Meshes/SM_LO_SportWheel"):
        sports(colors["SportRed"], True).save_real("SM_LO_CarA", mats, solid, CAR_LODS)
        for name, color in (("SM_LO_CarB", "SportBlue"), ("SM_LO_CarC", "SportTeal")):
            sports(colors[color], True).save_real(name, mats, solid, CAR_LODS)
        m = sports(colors["SportWhite"], True)
        m.box(-22, 0, 51, 20, 90, 5, "Char", bevel=1.5)
        for s, glow in ((-1, "GlowEmber"), (1, "GlowBlue")):
            m.box(-22, s * 25, 57, 18, 38, 8, glow, bevel=2.5)
        m.save_real("SM_LO_CarPolice", mats, solid, CAR_LODS)
        sports(colors["SportOrange"], False).save_real("SM_LO_Kestrel", mats, [(12, 0, -28, 468, 190, 70)], CAR_LODS)
        roll = axle_roll()
        Real().add(CAR + "SM_SportsCar_Wheel", place(0, 0, 0, roll=roll)).save_real("SM_LO_SportWheel", mats, False)
        # Buggy at 85 %: with its suspension arms, without the tyres, which spin separately.
        Real().add(BUGGY + "SKM_Offroad", scaled(0, 0, -85, 0.85), drop=("MI_OffroadCar_Wheel", "M_OffroadCar_Wheel")).add(BUGGY + "SM_Offroad_Body", scaled(0, 0, -85, 0.85)).save_real("SM_LO_Runner", mats, [(8, 0, -18, 350, 180, 60)], CAR_LODS)
        Real().add(BUGGY + "SM_Offroad_Tire", scaled(0, 0, 0, 0.85, roll=roll), tris=9000).save_real("SM_LO_BuggyWheel", mats, False, CAR_LODS)
    if wanted("SM_LO_Oak"):
        for name, seed, height in (("SM_LO_Oak", 4, 760), ("SM_LO_OakSmall", 12, 470)):
            m = Model()
            broadleaf(m, random.Random(seed), height)
            m.save(name, mats, [(0, 0, 150, 40, 40, 300)], 50)
    if wanted("SM_LO_Wreck"):
        m = Real()
        burnt = {"MI_SportsCarBody": mats["P_Rust"], "M_SportsCarChasis": mats["P_Char"], "M_SportsCar_Wheel": mats["P_Char"], "MI_SportsCar_Tire": mats["P_Char"]}
        m.add(CAR + "SM_SportsCar", place(0, 0, 4, pitch=1.5, roll=3), burnt)
        for x, y, yaw in ((135, 90, 0), (-129, -90, 180), (-129, 90, 0)):
            m.add(CAR + "SM_SportsCar_Wheel", unreal.Transform(unreal.Vector(x, y, 34), unreal.Rotator(0, 0, yaw), unreal.Vector(0.9, 0.9, 0.9)), burnt)
        m.save_real("SM_LO_Wreck", mats, [(8, 0, 45, 460, 210, 70), (-10, 0, 96, 220, 150, 50)], CAR_LODS)

def pistol(mark):
    m = Real().add("/Game/Weapons/Pistol/Meshes/SM_Pistol", place(0, 0, 0))
    if mark > 1:
        from lo_arms import reddot  # lo_arms imports this module, so import at call time
        reddot(m, 3, 13.8, 2.2, 4, 3.4)  # open red dot on the slide (top 12.1), its window clear of the rear sight (12.4)
    if mark > 2:
        m.cyl(0, 26, 9.5, 1.6, 12, "Char", axis="y", seg=20)
    return m


def rifle(mark):
    m = Real().add("/Game/Weapons/Rifle/Meshes/SM_Rifle", place(0, 0, 0))
    if mark > 1:
        m.box(0, 22, -1, 2.6, 3.4, 9, "Char", bevel=0.8)
    if mark > 2:
        m.cyl(0, 58, 8, 2.1, 17, "Char", axis="y", seg=20)
    return m


def flat_leaf(m, x, y, z, length, width, yaw, pitch, mat):
    """A thin pointed leaf blade starting at (x, y, z)."""
    a, p = math.radians(yaw), math.radians(pitch)
    c = length / 2
    at = unreal.Transform(unreal.Vector(x + math.cos(a) * math.cos(p) * c, y + math.sin(a) * math.cos(p) * c, z + math.sin(p) * c),
                          unreal.Rotator(roll=0, pitch=pitch - 90, yaw=yaw), unreal.Vector(0.14, 1, 1))
    unreal.GeometryScript_Primitives.append_cone(m.mesh, m.options(mat), at, width / 2, 0.15, length, 3, 1, False, unreal.GeometryScriptPrimitiveOriginMode.CENTER)


def shrub(m, rng, x, y, z, r, core=0.72, leaves=130, big=1.0):
    """Round bush: a dark core under small leaves."""
    m.ball(x, y, z, r * core, "Leaf", steps=8 if core > 0.6 else 5)
    for _ in range(leaves):
        a, up = rng.uniform(0, 360), math.degrees(math.asin(rng.uniform(-0.5, 1.0)))
        c = math.cos(math.radians(up)) * r * 0.62
        flat_leaf(m, x + math.cos(math.radians(a)) * c, y + math.sin(math.radians(a)) * c, z + math.sin(math.radians(up)) * r * 0.62,
                  r * rng.uniform(0.28, 0.46) * big, r * 0.3 * big, a + rng.uniform(-85, 85), up + rng.uniform(-70, 60), "Leaf")


def broadleaf(m, rng, height):
    """Round-headed tree: trunk, boughs and a crown of leafy clumps."""
    m.cyl(0, 0, height * 0.24, height * 0.03, height * 0.48, "Bark", seg=12, top=height * 0.018)
    top = height * 0.46
    for k in range(13):
        a = math.radians(k * 137.5)
        out = height * (0.06 if k > 10 else 0.24 * math.sqrt((k + 2) / 13)) * rng.uniform(0.85, 1.15)
        z = height * (0.9 if k > 10 else 0.55 + 0.24 * rng.random())
        x, y = math.cos(a) * out, math.sin(a) * out
        length = math.sqrt(out * out + (z - top) ** 2)
        m.cyl(x / 2, y / 2, (top + z) / 2, height * 0.013, length, "Bark", seg=7, top=height * 0.005, yaw=math.degrees(a), pitch=-math.degrees(math.atan2(out, z - top)))
        shrub(m, rng, x, y, z, height * rng.uniform(0.14, 0.18), 0.5, 120, 1.5)


def palm(m, rng, height):
    """Curved ringed trunk and feathered fronds."""
    lean, n = rng.uniform(0.04, 0.1), 22
    for i in range(n):
        z = height * (i + 0.5) / n
        x = lean * z * z / height
        r = 18 - 7 * (i / n) + (5 if i == 0 else 0)
        m.cyl(x, 0, z, r, height / n + 2, "PalmBark", seg=14, top=r + 1.6, pitch=-math.degrees(math.atan(2 * lean * z / height)))
    tx = lean * height
    m.ball(tx, 0, height, 19, "PalmBark", rz=24, steps=10)
    fronds = 22
    for k in range(fronds):
        yaw = k * 137.5 + rng.uniform(-6, 6)
        age = k / fronds  # old fronds hang, young ones stand up
        a, pitch = math.radians(yaw), 68 - age * 78 + rng.uniform(-5, 5)
        px, pz, steps = 8.0, height + 10 - age * 8, 13
        total = rng.uniform(270, 330)
        for s in range(steps):
            ln, r = total / steps, math.radians(pitch)
            ex, ez = px + math.cos(r) * ln, pz + math.sin(r) * ln
            m.cyl(tx + math.cos(a) * (px + ex) / 2, math.sin(a) * (px + ex) / 2, (pz + ez) / 2, 2.4 * (1 - s / steps) + 0.5, ln + 2, "PalmLeaf", seg=5, yaw=yaw, pitch=pitch - 90)
            if s > 1:
                t = s / steps
                reach = 88 * math.sin(math.pi * min(1.0, 0.18 + t * 0.78)) + 14
                for half in (0, 0.5):
                    lx, lz = px + (ex - px) * half, pz + (ez - pz) * half
                    for side in (-1, 1):
                        flat_leaf(m, tx + math.cos(a) * lx, math.sin(a) * lx, lz, reach, 9, yaw + side * (62 - t * 26), pitch * 0.45 - 20 - rng.uniform(0, 14), "PalmLeaf")
            px, pz = ex, ez
            pitch -= 5.5 + 6.5 * (s / steps) + age * 2.5
