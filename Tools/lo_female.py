"""LAST OUT: the realistic female body (owner's CC4 export, rebound in Blender by blender/lo_bl_female.py).

-LOFemaleMaterials  rebuilds only the materials and puts them on the existing SKM_LO_FemaleReal.
-LOFemaleExport  writes the UE5 Quinn mesh to Saved/LastOut/Female/quinn.fbx for the Blender step.
(default)        imports Saved/LastOut/Female/female.fbx against SK_Mannequin as SKM_LO_FemaleReal, imports the CC4
                 textures, builds the skin, hair, eye and cloth materials and puts them on the mesh's slots.
The game tints skin, hair, shirt, trousers and boots per player (ULOBodyComponent::Dress).
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_female.py [-LOFemaleExport]
"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
PROJECT = unreal.SystemLibrary.get_project_directory()
WORK = os.path.join(PROJECT, "Saved", "LastOut", "Female")
SRC = os.path.abspath(os.path.join(PROJECT, "..", "Imports", "FemaleModel", "Unreal"))
DST = "/Game/LastOut/Characters/Female"
TEX = DST + "/Textures"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
QUINN = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
FBM = os.path.join(SRC, "Female_Body.fbm")
MAPS = os.path.join(SRC, "textures", "Female_Body")
CMD = unreal.SystemLibrary.get_command_line()


def log(text):
    unreal.log("LOBUILD " + text)


def export_quinn():
    os.makedirs(WORK, exist_ok=True)
    task = unreal.AssetExportTask()
    task.object = EAL.load_asset(QUINN)
    task.filename = os.path.join(WORK, "quinn.fbx")
    task.exporter = unreal.SkeletalMeshExporterFBX()
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    opts = unreal.FbxExportOption()
    opts.set_editor_property("collision", False)
    opts.set_editor_property("level_of_detail", False)
    task.options = opts
    ok = unreal.Exporter.run_asset_export_task(task)
    log("quinn export {} -> {}".format(ok, task.filename))


# ---------------------------------------------------------------- textures
def find_file(name):
    for root, _, files in os.walk(SRC):
        for f in files:
            if os.path.splitext(f)[0].lower() == name.lower():
                return os.path.join(root, f)
    return None


def texture(name, kind="color"):
    path = TEX + "/T_LOF_" + name
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path)
    file = find_file(name)
    if not file:
        log("missing texture file " + name)
        return None
    task = unreal.AssetImportTask()
    task.filename = file
    task.destination_path = TEX
    task.destination_name = "T_LOF_" + name
    task.automated = True
    task.save = False
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = EAL.load_asset(path)
    if tex is None:
        log("import failed " + name)
        return None
    if kind == "normal":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("flip_green_channel", False)
    elif kind == "linear":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    elif kind == "mask":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
        tex.set_editor_property("srgb", False)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
    EAL.save_loaded_asset(tex)
    return tex


# ---------------------------------------------------------------- materials
def new_master(name):
    path = DST + "/" + name
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path), False
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)
    return mat, True


def node(mat, cls, x, y, **props):
    n = MEL.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        n.set_editor_property(k, v)
    return n


# Default texture per "<master>.<parameter>": a texture parameter must have one, and its sampler type follows it.
DEFAULTS = {}


def sampler_for(tex):
    comp = tex.get_editor_property("compression_settings")
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    srgb = tex.get_editor_property("srgb")
    if comp in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    if comp == unreal.TextureCompressionSettings.TC_MASKS:
        return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    if not srgb:
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR


def tex_param(mat, name, x, y, sampler=None, uv=None):
    n = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y, parameter_name=name)
    tex = DEFAULTS.get(mat.get_name() + "." + name)
    if tex is not None:
        n.set_editor_property("texture", tex)
        sampler = sampler_for(tex)
    else:
        log("no default texture for {}.{}".format(mat.get_name(), name))
    if sampler is not None:
        n.set_editor_property("sampler_type", sampler)
    if uv is not None:
        MEL.connect_material_expressions(uv, "", n, "UVs")
    return n


def scalar(mat, name, value, x, y):
    return node(mat, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=value)


def vector(mat, name, value, x, y):
    return node(mat, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name, default_value=unreal.LinearColor(*value))


def mul(mat, a, b, x, y, a_out="", b_out=""):
    m = node(mat, unreal.MaterialExpressionMultiply, x, y)
    MEL.connect_material_expressions(a, a_out, m, "A")
    MEL.connect_material_expressions(b, b_out, m, "B")
    return m


def skin_master():
    """Skin: CC4 colour x Tint (skin tone), CC4 normal plus a tiling pore normal (Detail), roughness from the ORM's
    green; subsurface profile. The pores give her skin the close-up breakup of the scanned male heads."""
    mat, new = new_master("M_LOF_Skin4")
    if not new:
        return mat
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    color = tex_param(mat, "Color", -900, -200)
    normal = tex_param(mat, "Normal", -900, 100, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = tex_param(mat, "ORM", -900, 400, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    tint = vector(mat, "Tint", (1, 1, 1, 1), -600, -100)
    base = mul(mat, color, tint, -400, -200, "RGB")
    rough = mul(mat, orm, scalar(mat, "Rough", 1.0, -600, 500), -400, 400, "G")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # base normal + pores (x, y only, scaled by DetailAmount), renormalised
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1300, 250)
    uvs = mul(mat, uv, scalar(mat, "DetailTile", 24.0, -1300, 370), -1150, 250)
    pores = tex_param(mat, "Detail", -900, 250, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uvs)
    flat = node(mat, unreal.MaterialExpressionConstant3Vector, -900, 550, constant=unreal.LinearColor(1, 1, 0, 1))
    xy = mul(mat, mul(mat, pores, scalar(mat, "DetailAmount", 0.6, -750, 400), -650, 250, "RGB"), flat, -550, 250)
    add = node(mat, unreal.MaterialExpressionAdd, -450, 100)
    MEL.connect_material_expressions(normal, "RGB", add, "A")
    MEL.connect_material_expressions(xy, "", add, "B")
    unit = node(mat, unreal.MaterialExpressionNormalize, -300, 100)
    MEL.connect_material_expressions(add, "", unit, "")
    MEL.connect_material_property(unit, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    MEL.connect_material_property(scalar(mat, "Specular", 0.45, -400, 600), "", unreal.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def card_master():
    """Hair cards and lashes: masked, two-sided; colour is the texture's shading x Tint."""
    mat, new = new_master("M_LOF_Card2")
    if not new:
        return mat
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", 0.35)
    color = tex_param(mat, "Color", -900, -200)
    opacity = tex_param(mat, "Opacity", -900, 200, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    desat = node(mat, unreal.MaterialExpressionDesaturation, -650, -200)
    MEL.connect_material_expressions(color, "RGB", desat, "")
    MEL.connect_material_expressions(scalar(mat, "Recolor", 1.0, -850, 0), "", desat, "Fraction")
    shade = mul(mat, desat, scalar(mat, "Gain", 2.2, -650, 0), -450, -200)
    base = mul(mat, shade, vector(mat, "Tint", (0.1, 0.06, 0.035, 1), -450, 0), -250, -200)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(opacity, "R", unreal.MaterialProperty.MP_OPACITY_MASK)
    MEL.connect_material_property(scalar(mat, "Roughness", 0.55, -250, 200), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def plain_master():
    """Eyes, teeth, nails: texture with its normal and a fixed roughness."""
    mat, new = new_master("M_LOF_Plain2")
    if not new:
        return mat
    color = tex_param(mat, "Color", -900, -200)
    normal = tex_param(mat, "Normal", -900, 100, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    base = mul(mat, color, vector(mat, "Tint", (1, 1, 1, 1), -650, 0), -450, -200, "RGB")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(scalar(mat, "Roughness", 0.3, -450, 200), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def cloth_master():
    """Clothes: a tiling fabric scan (UVs are in metres), greyscale with contrast, times Tint; an optional camo print."""
    mat, new = new_master("M_LOF_Cloth2")
    if not new:
        return mat
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1300, 0)
    uvs = mul(mat, uv, scalar(mat, "Tile", 2.5, -1300, 120), -1150, 0)
    color = tex_param(mat, "Color", -900, -300, None, uvs)
    normal = tex_param(mat, "Normal", -900, 50, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uvs)
    rough = tex_param(mat, "Rough", -900, 350, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, uvs)
    desat = node(mat, unreal.MaterialExpressionDesaturation, -650, -300)
    MEL.connect_material_expressions(color, "RGB", desat, "")
    MEL.connect_material_expressions(scalar(mat, "Recolor", 1.0, -850, -100), "", desat, "Fraction")
    power = node(mat, unreal.MaterialExpressionPower, -500, -300)
    MEL.connect_material_expressions(desat, "", power, "Base")
    MEL.connect_material_expressions(scalar(mat, "Contrast", 1.2, -650, -150), "", power, "Exp")
    gain = mul(mat, power, scalar(mat, "Gain", 2.0, -500, -150), -350, -300)
    # camo print: a second texture at its own scale, mixed in by CamoAmount
    camo_uv = mul(mat, uv, scalar(mat, "CamoTile", 0.8, -1300, 300), -1150, 300)
    camo = tex_param(mat, "Camo", -900, 650, None, camo_uv)
    lerp = node(mat, unreal.MaterialExpressionLinearInterpolate, -200, -100)
    MEL.connect_material_expressions(vector(mat, "Tint", (0.25, 0.27, 0.18, 1), -350, -100), "", lerp, "A")
    MEL.connect_material_expressions(camo, "RGB", lerp, "B")
    MEL.connect_material_expressions(scalar(mat, "CamoAmount", 0.0, -350, 50), "", lerp, "Alpha")
    base = mul(mat, gain, lerp, -50, -300)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rough, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def instance(name, parent, textures=None, scalars=None, vectors=None):
    path = DST + "/" + name
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    for k, v in (textures or {}).items():
        if v is not None:
            want = DEFAULTS.get(parent.get_name() + "." + k)
            if want is not None and sampler_for(v) != sampler_for(want):
                log("sampler mismatch {} {}: {} vs {}".format(name, k, sampler_for(v), sampler_for(want)))
            MEL.set_material_instance_texture_parameter_value(mi, k, v)
    for k, v in (scalars or {}).items():
        MEL.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (vectors or {}).items():
        MEL.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    return mi


def pack_texture(folder, name):
    for path in EAL.list_assets("/Game/" + folder, recursive=True, include_folder=False):
        if path.split(".")[-1] == name:
            return EAL.load_asset(path.split(".")[0])
    log("pack texture missing " + name)
    return None


PORES = "/MetaHumanCharacter/Lookdev_UHM/Skin/Textures/Scalable_Normals/T_Pores_Neutral_Normal3C"  # (the _N names are redirectors)


def pore_texture():
    """A tiling skin-pore normal, copied from Epic's MetaHuman plugin into her (git-ignored) texture folder so the game
    does not need the plugin. Needs -EnablePlugins=MetaHumanCharacter the first time; a flat normal otherwise."""
    path = TEX + "/T_LOF_Pores_N"
    # (plugin content is not in the asset registry here, so it is loaded directly, as lo_head.py does)
    if not EAL.does_asset_exist(path) and unreal.load_asset(PORES):
        tex = EAL.duplicate_asset(PORES, path)
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        EAL.save_asset(path)
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path)
    log("pore texture missing: run once with -EnablePlugins=MetaHumanCharacter")
    return unreal.load_asset("/Engine/EngineMaterials/FlatNormal")


def materials():
    skins = {part: {"Color": texture("Std_Skin_{}_Diffuse".format(part)),
                    "Normal": texture("Std_Skin_{}_Normal".format(part), "normal"),
                    "ORM": texture("Std_Skin_{}_ORM".format(part), "linear")} for part in ("Head", "Body", "Arm", "Leg")}
    plains = {k: {"Color": texture(f + "_Diffuse"), "Normal": texture(f + "_Normal", "normal")}
              for k, f in (("Std_Nails", "Std_Nails"), ("Ga_Eye", "Ga_Eye"), ("Ga_Teeth", "Ga_Teeth"))}
    lash = {"Color": texture("Std_Eyelash_Diffuse"), "Opacity": texture("Std_Eyelash_Opacity", "mask")}
    hairs = {p: {"Color": texture(p + "_Diffuse"), "Opacity": texture(p + "_Opacity", "mask")}
             for p in ("Female_Angled_Transparency", "Female_Angled_Base_Transparency")}
    # Fine knits, so the tank and shorts read as close-woven cotton like the owner's close-up, not coarse linen.
    linen = [pack_texture("Materials_Frabric", "Fabric_wool_01_" + k) for k in ("basecolor", "normal", "roughness")]
    wool = [pack_texture("Materials_Frabric", "Fabric_wool_02_" + k) for k in ("basecolor", "normal", "roughness")]
    leather = [pack_texture("MaterialsLeather", "T_Leather_Worn_01_" + k) for k in ("BC", "N", "R")]
    camo = pack_texture("CamouflagePattern", "T_Camouflage_Woodlands_Classic_Pattern_1_1K_WL") or pack_texture("CamouflagePattern", "T_Demo_Camouflage_Woodlands_Pattern_128")
    pores = pore_texture()
    for t in skins.values():
        t["Detail"] = pores
    for k, v in skins["Head"].items():
        DEFAULTS["M_LOF_Skin4." + k] = v
    for k, v in plains["Ga_Eye"].items():
        DEFAULTS["M_LOF_Plain2." + k] = v
    for k, v in lash.items():
        DEFAULTS["M_LOF_Card2." + k] = v
    for k, v in zip(("Color", "Normal", "Rough", "Camo"), linen + [camo]):
        DEFAULTS["M_LOF_Cloth2." + k] = v
    skin, card, plain, cloth = skin_master(), card_master(), plain_master(), cloth_master()
    mats = {}
    for part, t in skins.items():
        mats["Std_Skin_" + part] = instance("MI_LOF_Skin" + part, skin, t)
    for k, rough in (("Std_Nails", 0.35), ("Ga_Eye", 0.08), ("Ga_Teeth", 0.3)):
        mats[k] = instance("MI_LOF_" + k.split("_")[-1], plain, plains[k], {"Roughness": rough})
    mats["Std_Eyelash"] = instance("MI_LOF_Lash", card, lash, {"Gain": 1.0}, {"Tint": (0.02, 0.015, 0.012, 1)})
    for part, t in hairs.items():
        mats[part] = instance("MI_LOF_" + part.replace("Female_Angled_", "Hair").replace("_Transparency", ""), card, t)
    mats["Shirt"] = instance("MI_LOF_Shirt", cloth, {"Color": linen[0], "Normal": linen[1], "Rough": linen[2], "Camo": camo}, {"Tile": 16.0, "Contrast": 0.8})
    mats["Pants"] = instance("MI_LOF_Pants", cloth, {"Color": wool[0], "Normal": wool[1], "Rough": wool[2], "Camo": camo}, {"Tile": 12.0, "Contrast": 0.8})
    # the shorts' drawstring: plain grey cord (the slot only exists with the drawstring on)
    mats["Cord"] = instance("MI_LOF_Cord", cloth, {"Color": wool[0], "Normal": wool[1], "Rough": wool[2], "Camo": camo}, {"Tile": 30.0, "Contrast": 0.8},
                            {"Tint": (0.45, 0.45, 0.45, 1)})
    mats["Boots"] = instance("MI_LOF_Boots", cloth, {"Color": leather[0], "Normal": leather[1], "Rough": leather[2], "Camo": camo}, {"Tile": 5.0, "Contrast": 1.1, "Gain": 1.6},
                             {"Tint": (0.05, 0.04, 0.03, 1)})
    for old in ("M_LOF_Skin1", "M_LOF_Skin2", "M_LOF_Skin3", "M_LOF_Card1", "M_LOF_Plain1", "M_LOF_Cloth1"):
        if EAL.does_asset_exist(DST + "/" + old):
            EAL.delete_asset(DST + "/" + old)
    return mats


# ---------------------------------------------------------------- mesh
def import_mesh(mats):
    fbx = os.path.join(WORK, "female.fbx")
    if not os.path.exists(fbx):
        raise RuntimeError("run the Blender step first: " + fbx)
    path = DST + "/SKM_LO_FemaleReal"
    # Interchange cannot merge a Blender armature into SK_Mannequin; the classic FBX importer can.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("skeleton", EAL.load_asset(SKELETON))
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("create_physics_asset", False)
    data = ui.get_editor_property("skeletal_mesh_import_data")
    data.set_editor_property("import_morph_targets", False)
    data.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    data.set_editor_property("update_skeleton_reference_pose", False)
    task = unreal.AssetImportTask()
    task.filename = fbx
    task.destination_path = DST
    task.destination_name = "SKM_LO_FemaleReal"
    task.automated = True
    task.save = False
    task.replace_existing = True
    task.options = ui
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = EAL.load_asset(path)
    if not mesh:
        raise RuntimeError("skeletal import failed")
    assign(mesh, mats)


def assign(mesh, mats):
    slots = list(mesh.get_editor_property("materials"))
    for slot in slots:
        name = str(slot.get_editor_property("material_slot_name"))
        key = next((k for k in mats if name.lower().startswith(k.lower())), None)
        if key:
            slot.set_editor_property("material_interface", mats[key])
        log("slot {} -> {}".format(name, key))
    mesh.set_editor_property("materials", slots)
    pa = None
    for candidate in ("/Game/Characters/Mannequins/Rigs/PA_Mannequin", "/Game/Characters/Mannequins/Meshes/PA_Mannequin"):
        if EAL.does_asset_exist(candidate):
            pa = EAL.load_asset(candidate)
    if pa:
        mesh.set_editor_property("physics_asset", pa)
    EAL.save_loaded_asset(mesh)
    b = mesh.get_bounds()
    log("female mesh {} bounds {} physics {}".format(mesh.get_path_name(), b.box_extent, pa.get_name() if pa else None))


if "-LOFemaleExport" in CMD:
    export_quinn()
elif "-LOFemaleMaterials" in CMD:
    # Rebuild only the materials and put them back on the existing mesh (no re-import).
    assign(EAL.load_asset(DST + "/SKM_LO_FemaleReal"), materials())
else:
    import_mesh(materials())
log("female done")
