"""LAST OUT: clothed copies of the installed base bodies. The originals are never changed. Heads come from lo_head.py.

Muscles are smoothed away and cloth thickness is added where the outfit material paints clothes. Bones and weights stay.
"""
import math
import unreal

from lo_materials import EAL, REBUILD, ROOT, create, log

SOURCE = "/Game/Characters/Mannequins/Meshes/"
EDIT = unreal.GeometryScript_MeshEdits
QUERY = unreal.GeometryScript_MeshQueries
LISTS = unreal.GeometryScript_List


def pick(result, cls):
    return next(v for v in result if isinstance(v, cls)) if isinstance(result, tuple) else result


def points(mesh):
    items = pick(QUERY.get_all_vertex_positions(mesh, False), unreal.GeometryScriptVectorList)
    return [(v.x, v.y, v.z) for v in LISTS.convert_vector_list_to_array(items)]


def ramp(a, b, v):
    t = min(1.0, max(0.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


def sleeve(x, z):
    """Distance along the arm of the standing body. The wrist is near 48."""
    return abs(x) * 0.6 - (z - 135) * 0.8


def thickness(x, z, hand, neck):
    """Centimetres of cloth. x is the distance from the middle line."""
    if x > 22 and z > 82:  # sleeves, ending at the cuff
        return 2.0 * (1 - ramp(hand - 1.5, hand + 0.5, sleeve(x, z)))
    if z > 97:
        return 2.1 - 0.9 * ramp(neck - 1.0, neck + 3.0, z)  # the collar
    if z > 90:  # jacket hem stands away from the trousers
        return 2.9
    if z > 22:
        return 1.4 + 1.9 * (1 - ramp(40, 78, z))
    return 1.0 if z > 4 else 1.7  # boots, then the sole


def fold(x, y, z, hand):
    """Creases where cloth bunches up: elbows, waist, knees and ankles."""
    if abs(x) > 22 and z > 82:
        a = sleeve(x, z)
        return 0.42 * math.sin(a * 2.3 + y * 0.7 + 1.5 * math.sin(z * 0.4)) * ramp(12, 20, a) * (1 - ramp(hand - 5, hand - 2, a))
    if z > 97:
        return 0.32 * math.sin(z * 1.5 + abs(x) * 0.45 + 1.4 * math.sin(y * 0.5)) * (1 - ramp(106, 120, z))
    if 23 < z < 90:
        near = max(1 - abs(z - 50) / 14.0, 1 - abs(z - 29) / 9.0, 0.18)
        return 0.5 * near * math.sin(z * 1.45 + x * 0.55 + 1.6 * math.sin(y * 0.55 + x * 0.2)) * ramp(23, 26, z) * (1 - ramp(84, 90, z))
    return 0.0


def tuned(name, master, hand, neck, top):
    mi, new = create("MI_LO_" + name.replace("SKM_LO_", "Person"), "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, master)
    for key, value in (("HandX", hand), ("NeckZ", neck), ("Tile", 21.0)):
        mel.set_material_instance_scalar_parameter_value(mi, key, value)
    mel.update_material_instance(mi)
    EAL.save_loaded_asset(mi, False)


def build(name, source, master):
    path = "{}/Characters/{}".format(ROOT, name)
    if EAL.does_asset_exist(path) and not REBUILD:
        return
    body = unreal.load_asset(SOURCE + source)
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    raw = points(mesh)
    top = max(p[2] for p in raw)
    hand, neck = max(sleeve(p[0], p[2]) for p in raw if abs(p[0]) > 24 and p[2] > 80) - 18.5, top - 28.5
    head = [p for p in raw if top - 19 < p[2] < top - 3 and abs(p[0]) < 16]
    log("{} points={} top={:.1f} hand={:.1f} head y={:.1f}..{:.1f} x={:.1f}".format(name, len(raw), top, hand, min(p[1] for p in head), max(p[1] for p in head), max(abs(p[0]) for p in head)))
    cloth = [i for i, p in enumerate(raw) if p[2] < top - 22 and p[2] > 15 and not (abs(p[0]) > 24 and p[2] > 70 and sleeve(p[0], p[2]) > hand - 3)]
    kind = unreal.GeometryScriptMeshSelectionType.VERTICES
    chosen = pick(unreal.GeometryScript_MeshSelection.convert_index_array_to_mesh_selection(mesh, cloth, kind), unreal.GeometryScriptMeshSelection)
    o = unreal.GeometryScriptIterativeMeshSmoothingOptions()
    o.set_editor_property("num_iterations", 30)
    o.set_editor_property("alpha", 0.3)
    unreal.GeometryScript_MeshDeformers.apply_iterative_smoothing_to_mesh(mesh, chosen, o)
    flat = points(mesh)
    unreal.GeometryScript_Normals.recompute_normals(mesh, unreal.GeometryScriptCalculateNormalsOptions())
    normals = LISTS.convert_vector_list_to_array(pick(unreal.GeometryScript_Normals.get_mesh_per_vertex_normals(mesh, True), unreal.GeometryScriptVectorList))
    out = []
    for p, q, n in zip(raw, flat, normals):
        t = thickness(abs(p[0]), p[2], hand, neck)
        # Never thinner than the body was.
        lost = max(0.0, (p[0] - q[0]) * n.x + (p[1] - q[1]) * n.y + (p[2] - q[2]) * n.z)
        t += min(lost, 2.0) * 0.7 + fold(p[0], p[1], p[2], hand)
        out.append(unreal.Vector(q[0] + n.x * t, q[1] + n.y * t, q[2] + n.z * t))
    EDIT.set_all_mesh_vertex_positions(mesh, pick(LISTS.convert_array_to_vector_list(out), unreal.GeometryScriptVectorList))
    # The old head goes; a collar is left for the new one to stand in.
    cut = 25.5 if top > 179 else 24.5
    gone = [i for i, p in enumerate(raw) if abs(p[0]) < 18 and (p[2] > top - cut or (p[2] > top - 29 and p[1] > 7.0))]
    EDIT.delete_vertices_from_mesh(mesh, pick(LISTS.convert_array_to_index_list(gone, unreal.GeometryScriptIndexType.VERTEX), unreal.GeometryScriptIndexList))
    split = unreal.GeometryScriptSplitNormalsOptions()
    split.set_editor_property("split_by_opening_angle", True)
    split.set_editor_property("opening_angle_deg", 70.0)
    unreal.GeometryScript_Normals.compute_split_normals(mesh, split, unreal.GeometryScriptCalculateNormalsOptions())

    asset = EAL.load_asset(path) if EAL.does_asset_exist(path) else EAL.duplicate_asset(SOURCE + source, path)
    c = unreal.GeometryScriptCopyMeshToAssetOptions()
    c.set_editor_property("enable_recompute_tangents", True)
    unreal.GeometryScript_AssetUtils.copy_mesh_to_skeletal_mesh(mesh, asset, c, unreal.GeometryScriptMeshWriteLOD())
    tuned(name, master, hand, neck, top)
    EAL.save_loaded_asset(asset, False)
    log("body " + name)


def tops():
    """Crown height and middle of the head, front to back, for both bodies."""
    result = {}
    for key, source in (("M", "SKM_Manny_Simple"), ("F", "SKM_Quinn_Simple")):
        mesh = unreal.DynamicMesh()
        unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(unreal.load_asset(SOURCE + source), mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
        pts = points(mesh)
        top = max(p[2] for p in pts)
        ring = [p[1] for p in pts if abs(top - 9 - p[2]) < 1.5 and abs(p[0]) < 16]
        result[key] = (top - 0.2, (max(ring) + min(ring)) / 2)
    return result


def build_all(master):
    build("SKM_LO_Male", "SKM_Manny_Simple", master)
    build("SKM_LO_Female", "SKM_Quinn_Simple", master)