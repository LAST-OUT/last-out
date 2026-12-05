"""LAST OUT: small modelling kit on top of Geometry Script. Sizes in cm, +X is the side people use."""
import unreal

from lo_materials import EAL, REBUILD, ROOT, log

PRIM = unreal.GeometryScript_Primitives
CENTER = unreal.GeometryScriptPrimitiveOriginMode.CENTER


def place(x, y, z, yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), unreal.Vector(1, 1, 1))


def wanted(name):
    return REBUILD or not EAL.does_asset_exist("{}/Meshes/{}".format(ROOT, name))


class Model:
    """Collects bevelled shapes. Material names become slots in the order they are first used."""

    def __init__(self):
        self.mesh = unreal.DynamicMesh()
        self.slots = []

    def options(self, mat):
        if mat not in self.slots:
            self.slots.append(mat)
        o = unreal.GeometryScriptPrimitiveOptions()
        o.set_editor_property("material_id", self.slots.index(mat))
        return o

    def box(self, x, y, z, sx, sy, sz, mat, yaw=0.0, pitch=0.0, roll=0.0, bevel=None):
        """Centre and full size."""
        bevel = min(2.0, min(sx, sy, sz) * 0.12) if bevel is None else bevel
        at = place(x, y, z, yaw, pitch, roll)
        if bevel < 0.15:
            PRIM.append_box(self.mesh, self.options(mat), at, sx, sy, sz, 0, 0, 0, CENTER)
            return self
        part = unreal.DynamicMesh()
        PRIM.append_box(part, self.options(mat), place(0, 0, 0), sx, sy, sz, 0, 0, 0, CENTER)
        b = unreal.GeometryScriptMeshBevelOptions()
        b.set_editor_property("bevel_distance", bevel)
        b.set_editor_property("set_material_id", self.slots.index(mat))
        unreal.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(part, b)
        unreal.GeometryScript_MeshEdits.append_mesh(self.mesh, part, at)
        return self

    def cyl(self, x, y, z, r, h, mat, axis="z", seg=16, top=None, yaw=0.0, pitch=0.0, roll=0.0):
        """Centre. axis is the direction of the length; top gives the far end its own radius."""
        if axis == "x":
            pitch = -90.0
        elif axis == "y":
            roll = 90.0
        at = place(x, y, z, yaw, pitch, roll)
        if top is None:
            PRIM.append_cylinder(self.mesh, self.options(mat), at, r, h, seg, 0, True, CENTER)
        else:
            PRIM.append_cone(self.mesh, self.options(mat), at, r, max(0.05, top), h, seg, 1, True, CENTER)
        return self

    def ball(self, x, y, z, rx, mat, ry=None, rz=None, steps=10):
        t = unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(), unreal.Vector(1, (ry or rx) / rx, (rz or rx) / rx))
        PRIM.append_sphere_lat_long(self.mesh, self.options(mat), t, rx, steps, steps + 6, CENTER)
        return self

    def ring(self, x, y, z, major, minor, mat, axis="z"):
        PRIM.append_torus(self.mesh, self.options(mat), place(x, y, z, 0, 90 if axis == "x" else 0, 90 if axis == "y" else 0),
                          unreal.GeometryScriptRevolveOptions(), major, minor, 24, 8, CENTER)
        return self

    def prism(self, points, x, y, z, width, mat):
        """Outline in (forward, up), extruded across Y and centred on y."""
        # Built flat in XY and stood up: local (a, b, c) becomes (a, centred c, b).
        part = unreal.DynamicMesh()
        area = sum(points[i][0] * points[(i + 1) % len(points)][1] - points[(i + 1) % len(points)][0] * points[i][1] for i in range(len(points)))
        flat = [unreal.Vector2D(a, b) for a, b in (points if area > 0 else points[::-1])]
        PRIM.append_simple_extrude_polygon(part, self.options(mat), place(0, 0, 0), flat, width, 0, True, unreal.GeometryScriptPrimitiveOriginMode.BASE)
        tip = unreal.MathLibrary.transform_direction(place(0, 0, 0, 0, 0, 90), unreal.Vector(0, 1, 0)).z
        roll = 90 if tip > 0 else -90
        across = unreal.MathLibrary.transform_direction(place(0, 0, 0, 0, 0, roll), unreal.Vector(0, 0, 1)).y
        unreal.GeometryScript_MeshEdits.append_mesh(self.mesh, part, place(x, y - across * width / 2, z, 0, 0, roll))
        return self

    def rough(self, magnitude, frequency, seed):
        layer = unreal.GeometryScriptPerlinNoiseLayerOptions()
        for key, value in (("magnitude", magnitude), ("frequency", frequency), ("random_seed", seed)):
            layer.set_editor_property(key, value)
        o = unreal.GeometryScriptPerlinNoiseOptions()
        o.set_editor_property("base_layer", layer)
        unreal.GeometryScript_MeshDeformers.apply_perlin_noise_to_mesh2(self.mesh, unreal.GeometryScriptMeshSelection(), o)
        return self

    def keep_inside(self, sx, sy, sz, z=0.0):
        cut = unreal.DynamicMesh()
        PRIM.append_box(cut, unreal.GeometryScriptPrimitiveOptions(), place(0, 0, z), sx, sy, sz, 0, 0, 0, CENTER)
        unreal.GeometryScript_MeshBooleans.apply_mesh_boolean(self.mesh, place(0, 0, 0), cut, place(0, 0, 0),
                                                              unreal.GeometryScriptBooleanOperation.INTERSECTION, unreal.GeometryScriptMeshBooleanOptions())
        return self

    def save(self, name, mats, solid=None, smooth=40.0):
        """solid: None = the exact shape blocks, False = nothing blocks, or a list of (x, y, z, sx, sy, sz) boxes."""
        path = "{}/Meshes/{}".format(ROOT, name)
        exists = EAL.does_asset_exist(path)
        if exists and not REBUILD:
            return
        if smooth is not None:  # None keeps the normals it already has
            split = unreal.GeometryScriptSplitNormalsOptions()
            split.set_editor_property("split_by_opening_angle", True)
            split.set_editor_property("opening_angle_deg", smooth)
            unreal.GeometryScript_Normals.compute_split_normals(self.mesh, split, unreal.GeometryScriptCalculateNormalsOptions())
        if exists:
            o = unreal.GeometryScriptCopyMeshToAssetOptions()
            o.set_editor_property("enable_recompute_tangents", True)
            asset = EAL.load_asset(path)
            unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(self.mesh, asset, o, unreal.GeometryScriptMeshWriteLOD())
        else:
            o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
            o.set_editor_property("enable_recompute_tangents", True)
            flag = unreal.CollisionTraceFlag
            o.set_editor_property("collision_mode", flag.CTF_USE_COMPLEX_AS_SIMPLE if solid is None else flag.CTF_USE_DEFAULT)
            result = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(self.mesh, path, o)
            asset = next((v for v in result if isinstance(v, unreal.StaticMesh)), None) if isinstance(result, tuple) else result
        if not asset:
            raise RuntimeError("no mesh " + name)
        asset.set_editor_property("static_materials", [unreal.StaticMaterial(material_interface=mats["P_" + s], material_slot_name=s) for s in self.slots])
        if solid:  # A new mesh has no simple shapes, so False needs nothing here.
            shape = Model()
            for x, y, z, sx, sy, sz in solid:
                shape.box(x, y, z, sx, sy, sz, "Steel", bevel=0)
            c = unreal.GeometryScriptCollisionFromMeshOptions()
            c.set_editor_property("method", unreal.GeometryScriptCollisionGenerationMethod.ALIGNED_BOXES)
            unreal.GeometryScript_Collision.set_static_mesh_collision_from_mesh(shape.mesh, asset, c)
        EAL.save_loaded_asset(asset, False)
        size = asset.get_bounding_box()
        log("mesh {} slots={} size={:.0f}x{:.0f}x{:.0f}".format(name, ",".join(self.slots), size.max.x - size.min.x, size.max.y - size.min.y, size.max.z - size.min.z))
