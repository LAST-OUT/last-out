"""LAST OUT: human heads and hair.

The head shape is read from the MetaHuman template that is installed with Unreal (Epic's content, for use in Unreal projects).
Run the art build with -EnablePlugins=MetaHumanCharacter to make them. The finished meshes do not need the plugin, and without
it the saved ones are kept. Faces are varied here, and skin, brows, stubble, eyes and hair are our own.
"""
import math
import random
import unreal

from lo_body import LISTS, pick, points, ramp
from lo_materials import EAL, F1, F3, MEL, ROOT, create, custom, link, log, node, texture_input
from lo_model import Model, wanted

SOURCE = "/MetaHumanCharacter/Face/SKM_Face"
CROWN = 171.8
UVS = unreal.GeometryScript_UVs
INDEX = unreal.GeometryScriptIndexType
# jaw, cheek, nose, brow, length
FACES = {
    "M1": (0.13, 0.0, 0.4, 0.8, 0.6), "M2": (0.08, 0.05, 0.8, 0.95, 1.1), "M3": (0.18, 0.05, 0.25, 0.7, 0.2),
    "F1": (-0.035, 0.0, -0.15, 0.0, 0.0), "F2": (-0.01, 0.045, 0.05, 0.0, -0.4), "F3": (-0.055, -0.02, 0.2, 0.1, 0.4),
}

# The face outline in the head's texture layout: s is the distance from the middle line.
SCALP = """
float s = abs(UV.x - 0.5);
float rim = s < 0.11 ? lerp(0.135, 0.183, s / 0.11) : s < 0.24 ? lerp(0.183, 0.22, (s - 0.11) / 0.13) : s < 0.31 ? lerp(0.22, 0.33, (s - 0.24) / 0.07) : 0.33 + max(0.0, 0.61 - 0.33 - max(0.0, s - 0.40) * 0.7);
"""
SKIN = SCALP + """
float2 q = float2(s, UV.y);
float3 c = Skin.rgb * 0.8;
float fine = N2.r, big = N1.r;
c *= lerp(0.86, 1.12, big) * lerp(0.9, 1.08, fine);
// Warmer cheeks, nose and ears; cooler, darker eye sockets
float3 warm = float3(1.14, 0.8, 0.76);
c *= lerp(1.0, warm, 0.5 * saturate(1.0 - length((q - float2(0.2, 0.5)) / float2(0.13, 0.11))));
c *= lerp(1.0, warm, 0.5 * saturate(1.2 - length((q - float2(0.0, 0.47)) / float2(0.09, 0.07))));
c *= lerp(1.0, warm, 0.45 * step(0.3, s) * step(abs(UV.y - 0.47), 0.12));
c *= lerp(1.0, 0.8, saturate(1.0 - length((q - float2(0.125, 0.385)) / float2(0.1, 0.06))));
// Lips follow the outline in the layout
float lip = length((q - float2(0.0, 0.592)) / float2(0.084, 0.044));
float3 rose = lerp(Skin.rgb * float3(0.78, 0.46, 0.42), float3(0.3, 0.05, 0.05), 0.04 + 0.2 * Female);
c = lerp(c, rose * lerp(0.85, 1.1, fine), smoothstep(1.0, 0.84, lip) * lerp(0.4, 0.95, Female));
c *= lerp(1.0, 0.35, smoothstep(0.006, 0.0, abs(UV.y - 0.586)) * step(s, 0.084));
// Lash lines
float lid = length((q - float2(0.12, 0.381)) / float2(0.054, 0.0115));
c = lerp(c, Hair.rgb * 0.25, smoothstep(1.35, 0.95, lid) * lerp(0.65, 1.0, Female));
// Brows: a tapering arch made of slanted strokes
float along = (s - 0.045) / 0.145;
float arch = 0.318 - 0.026 * sin(saturate(along) * 2.2) + 0.02 * along * along;
float wide = lerp(0.0175, 0.0085, Female) * (1.0 - 0.7 * saturate(along));
float stroke = 0.55 + 0.45 * sin((s * 1.0 + UV.y * 0.8) * 900.0 + big * 9.0);
c = lerp(c, Hair.rgb * 0.8, step(0.0, along) * step(along, 1.0) * smoothstep(wide, wide * 0.45, abs(UV.y - arch)) * saturate(stroke + 0.35));
// Stubble along the jaw and lip
float beard = smoothstep(0.47, 0.6, UV.y - max(0.0, 0.12 - s) * 0.1) * smoothstep(0.82, 0.74, UV.y) * smoothstep(0.36, 0.31, s);
beard *= smoothstep(0.95, 1.2, lip) * (1.0 - smoothstep(0.1, 0.02, length(q - float2(0.17, 0.5))));
c = lerp(c, Hair.rgb, beard * Stubble * lerp(0.3, 0.9, fine));
// Cropped hair over the scalp, so hats and hair always sit on something
float edge = rim - UV.y + (fine - 0.5) * 0.03;
c = lerp(c, Hair.rgb * lerp(0.55, 1.25, fine), smoothstep(0.0, 0.02, edge) * (s > 0.3 && s < 0.415 && UV.y > 0.34 && UV.y < 0.6 ? 0.0 : 0.94));
return c;
"""
EYE = """
float2 d = UV - 0.5;
float r = length(d);
float a = atan2(d.y, d.x);
float3 white = float3(0.62, 0.58, 0.55) * lerp(1.0, 0.75, saturate((r - 0.2) * 3.0));
float3 iris = Eyes.rgb * (1.1 + 0.55 * sin(a * 37.0 + sin(a * 11.0) * 2.0)) * lerp(1.8, 0.7, saturate(r / 0.16));
iris = lerp(iris, iris * 0.2, smoothstep(0.13, 0.16, r));
float3 c = lerp(iris, white, smoothstep(0.155, 0.172, r));
return c * smoothstep(0.055, 0.066, r);
"""


def scalp(u, v):
    """How far inside the hair a spot is, 0 at the hairline. Same outline as SCALP above."""
    s = abs(u - 0.5)
    if s < 0.11:
        rim = 0.135 + 0.048 * s / 0.11
    elif s < 0.24:
        rim = 0.183 + 0.037 * (s - 0.11) / 0.13
    elif s < 0.31:
        rim = 0.22 + 0.11 * (s - 0.24) / 0.07
    else:
        rim = 0.33 + max(0.0, 0.28 - max(0.0, s - 0.40) * 0.7)
    if 0.295 < s < 0.418 and 0.335 < v < 0.605:
        return -1.0
    return rim - v


def skin_material():
    mat, new = create("M_LO_Skin", "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1500, 0)
    inputs = {"UV": uv}
    for i, (key, value) in enumerate((("Skin", (0.35, 0.2, 0.12)), ("Hair", (0.03, 0.02, 0.01)))):
        inputs[key] = node(mat, unreal.MaterialExpressionVectorParameter, -1200, -400 + i * 200, parameter_name=key, default_value=unreal.LinearColor(value[0], value[1], value[2], 1))
    for i, key in enumerate(("Female", "Stubble")):
        inputs[key] = node(mat, unreal.MaterialExpressionScalarParameter, -1200, 50 + i * 120, parameter_name=key, default_value=0.0)
    tex = texture_input(mat, "Pores", "T_LO_Asphalt_D", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1500, 400)
    for i, (key, scale) in enumerate((("N1", 2.0), ("N2", 9.0))):
        inputs[key] = custom(mat, "float2 u = UV * {}; return Tex.SampleGrad(TexSampler, u, ddx(u), ddy(u)).rgb;".format(scale), F3, {"UV": uv, "Tex": tex}, -900, 300 + i * 200)
    base = custom(mat, SKIN, F3, inputs, -400, 0)
    rough = custom(mat, SCALP + "return UV.y < rim ? 0.75 : clamp(0.52 - 0.12 * saturate(1.0 - length(float2(s, UV.y - 0.45) / float2(0.1, 0.3))) + (N2.r - 0.5) * 0.25, 0.25, 0.9);",
                   F1, {"UV": uv, "N2": inputs["N2"]}, -400, 300)
    flesh = custom(mat, "return B * float3(0.9, 0.35, 0.25);", F3, {"B": base}, -100, 450)
    amount = node(mat, unreal.MaterialExpressionConstant, -100, 600, r=0.65)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_PREINTEGRATED_SKIN)
    p = unreal.MaterialProperty
    for out, prop in ((base, p.MP_BASE_COLOR), (rough, p.MP_ROUGHNESS), (flesh, p.MP_SUBSURFACE_COLOR), (amount, p.MP_OPACITY)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("skin output failed")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material M_LO_Skin")
    return mat


def eye_material():
    mat, new = create("M_LO_Eye", "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -900, 200, parameter_name="Eyes", default_value=unreal.LinearColor(0.05, 0.022, 0.01, 1))
    base = custom(mat, EYE, F3, {"UV": uv, "Eyes": tint}, -400, 0)
    rough = node(mat, unreal.MaterialExpressionConstant, -400, 300, r=0.08)
    for out, prop in ((base, unreal.MaterialProperty.MP_BASE_COLOR), (rough, unreal.MaterialProperty.MP_ROUGHNESS)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("eye output failed")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material M_LO_Eye")
    return mat


def read(lod):
    mesh = unreal.DynamicMesh()
    r = unreal.GeometryScriptMeshReadLOD()
    r.set_editor_property("lod_index", lod)
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(unreal.load_asset(SOURCE), mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), r)
    # Head and eyeballs stay. Teeth, lashes and wet layers need materials we do not use.
    for i in (1, 2, 5, 6, 7, 8, 10):
        unreal.GeometryScript_Materials.delete_triangles_by_material_id(mesh, i)
    skins = (0, 9, 11, 12, 13, 14)
    for i in skins:
        unreal.GeometryScript_Materials.remap_material_i_ds(mesh, i, 0)
    for i in (3, 4):
        unreal.GeometryScript_Materials.remap_material_i_ds(mesh, i, 1)
    return mesh


def drop(mesh, indices):
    gone = pick(LISTS.convert_array_to_index_list(indices, INDEX.VERTEX), unreal.GeometryScriptIndexList)
    unreal.GeometryScript_MeshEdits.delete_vertices_from_mesh(mesh, gone)


def shape(p, face, size, top, shift, neck):
    """From the template to a place on our body, with this face's own proportions."""
    jaw, cheek, nose, brow, length = FACES[face]
    d = CROWN - p[2]
    x, y, z = p[0], p[1] - 2.2, p[2]
    front = ramp(2.0, 8.0, y)
    low = ramp(13.0, 18.0, d) * (1 - ramp(21.5, 24.0, d))
    x *= 1 + jaw * low + cheek * ramp(10, 13, d) * (1 - ramp(14, 18, d)) * front
    y += jaw * 5 * low * front + nose * ramp(10, 14, d) * (1 - ramp(14.6, 15.8, d)) * max(0.0, 1 - abs(x) / 2.2) * front
    y += brow * ramp(7.6, 9.2, d) * (1 - ramp(9.4, 10.6, d)) * ramp(5, 7, y) * (1 - ramp(4.5, 6.5, abs(x)))
    z -= length * ramp(12, 19, d) * (1 - ramp(22, 25, d))
    x, y, z = x * size, y * size, (z - CROWN) * size + top
    if d > 20.5:  # The throat goes down inside the collar
        wide, deep = neck
        n = math.hypot(x / wide, (y + 2.4) / deep)
        if n > 1:
            t = ramp(20.5, 24.0, d) if y > 2 else ramp(21.5, 25.5, d)
            x, y = x + (x / n - x) * t, y + ((y + 2.4) / n - 2.4 - y) * t
    return x, y + shift, z


def head(name, face, mats, top, shift):
    if not wanted(name):
        return
    man = face[0] == "M"
    mesh = read(2)
    pts = points(mesh)
    out = [unreal.Vector(*shape(p, face, 1.045 if man else 0.99, top, shift, (7.2, 6.6) if man else (5.7, 5.2))) for p in pts]
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, pick(LISTS.convert_array_to_vector_list(out), unreal.GeometryScriptVectorList))
    drop(mesh, [i for i, p in enumerate(pts) if CROWN - p[2] > 30.5])
    unreal.GeometryScript_Normals.recompute_normals(mesh, unreal.GeometryScriptCalculateNormalsOptions())
    m = Model()
    m.mesh, m.slots = mesh, ["Skin", "Eye"]
    m.save(name, mats, False, smooth=80.0)


def pixie_fringe(p, d):
    """The pixie's side-swept fringe on the forehead (template cm): how far it stands off the skin, or None where
    there is none. It comes from the part (-x) and hangs lowest on the far side, down to the brow."""
    x, y = p[0], p[1]
    if y < 3.0 or abs(x) > 6.8:
        return None
    reach = 5.6 + 3.0 * ramp(-3.0, 5.0, x)  # how far down from the crown the fringe ends here
    if d > reach:
        return None
    t = ramp(reach - 3.0, reach, d)  # 0 at the root, 1 at the tip
    comb = x * 1.1 + d * 1.5  # strands run diagonally down and across
    ridge = 0.5 * math.sin(comb * 2.2) + 0.25 * math.sin(comb * 5.1 + x)
    return 1.25 + 0.2 * ridge - 0.75 * t


def grow(name, style, face, mats, top, shift):
    """Hair made from the scalp itself: lifted off the head and combed into ridges."""
    if not wanted(name):
        return
    man = face[0] == "M"
    size, neck = (1.045 if man else 0.99), ((7.2, 6.6) if man else (5.7, 5.2))
    mesh = read(0)  # the full-detail template, so hair is as dense and smooth as the realistic heads it sits on
    unreal.GeometryScript_Materials.delete_triangles_by_material_id(mesh, 1)
    pts = points(mesh)
    got = UVS.get_mesh_per_vertex_u_vs(mesh, 0)
    uvs = LISTS.convert_uv_list_to_array(next(v for v in got if isinstance(v, unreal.GeometryScriptUVList)))
    got = unreal.GeometryScript_Normals.get_mesh_per_vertex_normals(mesh, True)
    normals = LISTS.convert_vector_list_to_array(pick(got, unreal.GeometryScriptVectorList))
    out, gone = [], []
    for i, (p, uv, n) in enumerate(zip(pts, uvs, normals)):
        inside = scalp(uv.x, uv.y)
        x, y, z = shape(p, face, size, top, shift, neck)
        d = CROWN - p[2]
        fringe = pixie_fringe(p, d) if style == "pixie" else None
        if (inside < -0.012 and fringe is None) or d > (20.0 if style == "pixie" else 23.0):
            gone.append(i)
        lift = ramp(-0.012, 0.05, inside)
        a = math.atan2(p[0], p[1] - 1.0)
        over = 1 - ramp(3, 11, d)  # 1 on top of the head
        tall = -0.25
        if style == "pixie":
            # Owner's close-up: short and close at the sides and nape, fuller on top, combed from a side part.
            # The two comb directions (round the sides, across the crown) blend, so no step shows where they meet.
            w = ramp(3.5, 6.5, d)
            ridge = sum((wt * (0.5 * math.sin(c * 2.0) + 0.25 * math.sin(c * 4.7 + d)))
                        for wt, c in ((w, a * 13), (1 - w, (p[0] + 1.6) * 2.4)))
            part = math.exp(-((p[0] + 2.0) / 0.7) ** 2) * over * ramp(-2, 4, p[1])
            tall += lift * (1.35 + 1.75 * over - 0.35 * part + 0.18 * ridge) * (1 - 0.45 * ramp(11, 18, d))
            if fringe is not None:
                tall = max(tall, fringe)
        elif style == "short":
            comb = p[0] * 2.6 + p[1] * 0.7
            ridge = 0.5 * math.sin(comb * 1.9) + 0.3 * math.sin(comb * 4.3 + p[1])
            tall += lift * (0.75 + over * (1.5 + 0.9 * ramp(2, 9, p[1])) + ridge * (0.22 + 0.25 * over)) * (1 - 0.55 * ramp(12, 20, d))
        elif style == "curls":
            curl = math.sin(p[0] * 2.4) * math.sin(p[1] * 2.3 + 1.0) * math.sin(p[2] * 2.5 + 2.0)
            tall += lift * (1.5 + over * 1.6 + 0.95 * curl) * (1 - 0.5 * ramp(12, 20, d))
        else:
            comb = a * 13 if d > 5 else (p[0] + 1.6) * 2.4
            ridge = 0.5 * math.sin(comb * 2.0) + 0.25 * math.sin(comb * 4.7 + d)
            part = math.exp(-((p[0] + 2.0) / 0.55) ** 2) * over * ramp(-2, 4, p[1])
            tall += lift * (1.15 + 0.6 * over - 0.8 * part + 0.22 * ridge)
        out.append(unreal.Vector(x + n.x * tall, y + n.y * tall, z + n.z * tall))
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, pick(LISTS.convert_array_to_vector_list(out), unreal.GeometryScriptVectorList))
    drop(mesh, gone)
    unreal.GeometryScript_Normals.recompute_normals(mesh, unreal.GeometryScriptCalculateNormalsOptions())
    m = Model()
    m.mesh, m.slots = mesh, ["Hair"]
    back = shift - 2.2 + (-7.6) * size
    if style == "tail":
        m.ball(0, back - 0.8, top - 9, 2.6, "Hair", ry=2.2, rz=2.2, steps=12).ring(0, back - 2.0, top - 9.6, 1.5, 0.5, "Char", axis="y")
        for i in range(9):  # Strands falling from the tie
            b = i * 2 * math.pi / 9
            m.cyl(math.cos(b) * 1.1, back - 3.6 + math.sin(b) * 0.9, top - 17.5, 1.0, 16, "Hair", seg=7, top=0.25, pitch=math.sin(b) * 4, roll=180 + math.cos(b) * 5)
    elif style == "bob":
        rng = random.Random(5)
        for i in range(190):  # Two layers of thin locks from ear to ear, turning in at the ends
            b = math.radians(rng.uniform(78, 282))
            out, long = rng.uniform(0.93, 1.06), rng.uniform(8.5, 11.5)
            x, y = math.sin(b) * 8.9 * size * out, math.cos(b) * 9.0 * size * out
            z = top - rng.uniform(9.5, 12)
            m.cyl(x, shift - 0.6 + y, z - long / 2, 0.55, long, "Hair", seg=5, top=0.5)
            m.cyl(x * 0.955, shift - 0.6 + y * 0.955, z - long - 1.6, 0.12, 3.8, "Hair", seg=5, top=0.55, yaw=math.degrees(math.atan2(y, x)), pitch=-14)
    m.save(name, mats, False, smooth=60.0)


def collar(name, mats, top, shift, man):
    """Stand-up collar that covers the opening of the jacket."""
    if not wanted(name):
        return
    m, wide = Model(), 1.0 if man else 0.82
    rings = ((-31.0, 14.5, 10.5, -3.4), (-28.8, 11.2, 9.2, -3.0), (-26.6, 9.0, 8.3, -2.4), (-24.4, 8.3, 7.9, -1.9), (-23.4, 8.0, 7.7, -1.7))
    for (z0, rx0, ry0, y0), (z1, rx1, ry1, y1) in zip(rings, rings[1:]):
        at = unreal.Transform(unreal.Vector(0, shift + (y0 + y1) / 2, top + (z0 + z1) / 2), unreal.Rotator(roll=0, pitch=0, yaw=0), unreal.Vector(1, (ry0 + ry1) / (rx0 + rx1), 1))
        unreal.GeometryScript_Primitives.append_cone(m.mesh, m.options("Fabric"), at, rx0 * wide, rx1 * wide, z1 - z0 + 0.05, 28, 1, True, unreal.GeometryScriptPrimitiveOriginMode.CENTER)
    m.ball(0, shift - 1.7, top - 23.5, 8.15 * wide, "Fabric", ry=7.85 * wide, rz=0.7, steps=12)
    m.save(name, mats, False, smooth=70.0)


def build(mats, tops):
    if not wanted("SM_LO_HeadM1") and not wanted("SM_LO_HairTail") and not wanted("SM_LO_HairPixie"):
        return
    if not unreal.load_asset(SOURCE):
        log("heads kept: run with -EnablePlugins=MetaHumanCharacter to rebuild them")
        return
    mats = dict(mats, P_Skin=skin_material(), P_Eye=eye_material())
    for face in FACES:
        top, shift = tops[face[0]]
        head("SM_LO_Head" + face, face, mats, top, shift)
    for key in "MF":
        collar("SM_LO_Collar" + key, mats, tops[key][0], tops[key][1], key == "M")
    for name, style, face in (("HairShort", "short", "M1"), ("HairCurlsM", "curls", "M1"), ("HairCurlsF", "curls", "F1"), ("HairTail", "tail", "F1"), ("HairBob", "bob", "F1"),
                              ("HairPixie", "pixie", "F1")):
        top, shift = tops[face[0]]
        grow("SM_LO_" + name, style, face, mats, top, shift)
