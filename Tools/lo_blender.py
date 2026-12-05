"""LAST OUT: brings in models made in Blender (Tools/blender/lo_bl_props.py).

Each model lives in SourceArt/Blender/<SM_LO_Name>/ as <SM_LO_Name>.fbx plus baked textures
<Name>_C.png (colour), <Name>_N.png (normal, OpenGL style), <Name>_ORM.png (occlusion, roughness, metal).
It becomes /Game/LastOut/Meshes/<SM_LO_Name> with its own material instance of M_LO_Baked.
A model made here replaces the Geometry Script one of the same name, so the game picks it up with no code change.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_blender.py [-LOOnly=SM_LO_A,SM_LO_B]
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lo_materials import EAL, MEL, ROOT, TOOLS, create, link, log, node

SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "Blender")
ONLY = [a.split("=", 1)[1] for a in unreal.SystemLibrary.get_command_line().split() if a.lower().startswith("-loonly=")]
ONLY = set(ONLY[0].split(",")) if ONLY else None


def import_task(filename, dest, name, options=None):
    task = unreal.AssetImportTask()
    for key, value in (("filename", filename), ("destination_path", dest), ("destination_name", name),
                       ("automated", True), ("save", True), ("replace_existing", True)):
        task.set_editor_property(key, value)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    return EAL.load_asset("{}/{}".format(dest, name))


def baked_master():
    """UV mapped PBR: colour, normal and an ORM map, plus a tint and a glow mask in the colour alpha."""
    if EAL.does_asset_exist(ROOT + "/Materials/M_LO_Baked"):
        EAL.delete_asset(ROOT + "/Materials/M_LO_Baked")  # first version had a linear default on an sRGB slot and never compiled
    mat, new = create("M_LO_BakedPBR", "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not mat.get_editor_property("used_with_instanced_static_meshes"):  # yard fences are instanced
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        if not new:
            MEL.recompile_material(mat)
            EAL.save_loaded_asset(mat)
            log("instancing on M_LO_BakedPBR")
    if not new:
        return mat
    sampler = unreal.MaterialSamplerType
    color = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, -200, parameter_name="Color",
                 texture=EAL.load_asset("/Engine/EngineResources/DefaultTexture"), sampler_type=sampler.SAMPLERTYPE_COLOR)
    normal = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, 150, parameter_name="Normal",
                  texture=EAL.load_asset(ROOT + "/Textures/T_LO_Concrete_N"), sampler_type=sampler.SAMPLERTYPE_NORMAL)
    orm = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, 450, parameter_name="ORM",
               texture=EAL.load_asset(ROOT + "/Textures/T_LO_Concrete_D"), sampler_type=sampler.SAMPLERTYPE_MASKS)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -900, -450, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
    glow = node(mat, unreal.MaterialExpressionScalarParameter, -900, 750, parameter_name="Glow", default_value=0.0)
    base = node(mat, unreal.MaterialExpressionMultiply, -500, -250)
    link(color, "RGB", base, "A")
    link(tint, "", base, "B")
    emissive = node(mat, unreal.MaterialExpressionMultiply, -300, 650)
    mask = node(mat, unreal.MaterialExpressionMultiply, -500, 650)
    link(color, "A", mask, "A")
    link(glow, "", mask, "B")
    link(base, "", emissive, "A")
    link(mask, "", emissive, "B")
    p = unreal.MaterialProperty
    for src, pin, prop in ((base, "", p.MP_BASE_COLOR), (normal, "RGB", p.MP_NORMAL), (orm, "R", p.MP_AMBIENT_OCCLUSION),
                           (orm, "G", p.MP_ROUGHNESS), (orm, "B", p.MP_METALLIC), (emissive, "", p.MP_EMISSIVE_COLOR)):
        if not MEL.connect_material_property(src, pin, prop):
            raise RuntimeError("baked master output failed")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material M_LO_BakedPBR")
    return mat


def texture(path, short, end):
    name = "T_LO_{}_{}".format(short, end)
    tex = import_task(path, ROOT + "/Textures/Baked", name)
    kind = unreal.TextureCompressionSettings
    if end == "N":
        tex.set_editor_property("compression_settings", kind.TC_NORMALMAP)
        tex.set_editor_property("flip_green_channel", True)  # Blender bakes OpenGL normals
    elif end == "ORM":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", kind.TC_MASKS)
    EAL.save_loaded_asset(tex)
    return tex


def fbx_options():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_as_skeletal", False)
    sm = o.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("generate_lightmap_u_vs", True)
    sm.set_editor_property("auto_generate_collision", False)
    sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    return o


def bring_in(name, master):
    folder = os.path.join(SOURCE, name)
    short = name[len("SM_LO_"):]
    fbx = os.path.join(folder, name + ".fbx")
    mesh = import_task(fbx, ROOT + "/Meshes", name, fbx_options())
    if not mesh:
        raise RuntimeError("import failed: " + name)
    mi, _ = create("MI_LO_B_" + short, "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, master)
    for end, key in (("C", "Color"), ("N", "Normal"), ("ORM", "ORM")):
        path = os.path.join(folder, "{}_{}.png".format(short, end))
        if os.path.exists(path):
            MEL.set_material_instance_texture_parameter_value(mi, key, texture(path, short, end))
    tint = os.path.join(folder, "tint.txt")
    rgb = [float(c) for c in open(tint).read().split(",")] if os.path.exists(tint) else [1.0, 1.0, 1.0]
    MEL.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1))
    glow = os.path.join(folder, "glow.txt")
    MEL.set_material_instance_scalar_parameter_value(mi, "Glow", float(open(glow).read()) if os.path.exists(glow) else 0.0)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    for i in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(i, mi)
    shape = os.path.join(folder, "collision.txt")
    kind = open(shape).read().strip() if os.path.exists(shape) else "none"
    if kind == "complex":  # thin or reaching shapes: collide with the triangles themselves
        body = mesh.get_editor_property("body_setup")
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if kind == "box":
        # The editor subsystem is missing in a commandlet; the older static library still does the job there.
        sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.EditorStaticMeshLibrary
        sms.remove_collisions(mesh)
        sms.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
    EAL.save_loaded_asset(mesh)
    box = mesh.get_bounding_box()
    log("blender {} min=({:.0f},{:.0f},{:.0f}) max=({:.0f},{:.0f},{:.0f})".format(name, box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z))


def axis_test():
    path = os.path.join(SOURCE, "SM_LO_AxisTest.fbx")
    if not os.path.exists(path):
        return
    mesh = import_task(path, ROOT + "/Dev", "SM_LO_AxisTest", fbx_options())
    box = mesh.get_bounding_box()
    log("axis min=({:.0f},{:.0f},{:.0f}) max=({:.0f},{:.0f},{:.0f})".format(box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z))


def main():
    axis_test()
    master = baked_master()
    if not os.path.isdir(SOURCE):
        return
    for name in sorted(os.listdir(SOURCE)):
        if name.startswith("SM_LO_") and os.path.isdir(os.path.join(SOURCE, name)) and (ONLY is None or name in ONLY):
            bring_in(name, master)


main()
