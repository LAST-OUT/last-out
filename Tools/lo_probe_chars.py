"""LAST OUT: read-only look at character packs (bones, size, materials). Changes nothing.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_probe_chars.py
"""
import unreal

EAL = unreal.EditorAssetLibrary
MESHES = (
    "/Game/LastOut/Characters/SKM_LO_Male",
    "/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter",
    "/Game/QuantumCharacter/Mesh/Modules/SKM_Arms",
    "/Game/QuantumCharacter/Mesh/Modules/SKM_Head",
    "/Game/QuantumCharacter/Mesh/Modules/SKM_Shirt_RolledUp_Blue",
    "/Game/QuantumCharacter/Mesh/Modules/SKM_Jeans",
    "/Game/QuantumCharacter/Mesh/Modules/SKM_Bulletproof_Bege",
)


def log(t):
    unreal.log("LOBUILD " + t)


for path in MESHES:
    m = EAL.load_asset(path)
    if not m:
        log("missing " + path)
        continue
    skel = m.get_editor_property("skeleton")
    b = m.get_bounds()
    log("{} skel={} box={} ext={}".format(path.split("/")[-1], skel.get_path_name() if skel else None, b.origin, b.box_extent))
    mats = m.get_editor_property("materials")
    log("  mats: " + ", ".join("{}={}".format(x.get_editor_property("material_slot_name"), x.get_editor_property("material_interface").get_path_name() if x.get_editor_property("material_interface") else None) for x in mats))
    names = []
    try:
        ref = m.get_editor_property("ref_skeleton") if False else None
    except Exception:
        ref = None
    if skel:
        try:
            n = unreal.SkeletalMeshEditorSubsystem
        except Exception:
            n = None
    pa = m.get_editor_property("physics_asset")
    log("  physics={}".format(pa.get_path_name() if pa else None))
    lod = m.get_editor_property("lod_settings")
    try:
        tri = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).get_num_verts(m, 0)
        log("  verts lod0={}".format(tri))
    except Exception as e:
        log("  verts ? {}".format(e))

# Materials: what parameters can tint the clothes and skin?
for mp in ("/Game/QuantumCharacter/Materials/M_Shirt_RolledUp_Blue", "/Game/QuantumCharacter/Materials/M_Jeasn",
           "/Game/QuantumCharacter/Materials/M_Body", "/Game/QuantumCharacter/Materials/M_Head", "/Game/QuantumCharacter/Materials/M_Arms",
           "/Game/LastOut/Materials/MI_LO_PersonMale"):
    mat = EAL.load_asset(mp)
    if not mat:
        log("missing " + mp)
        continue
    MEL = unreal.MaterialEditingLibrary
    try:
        log("{} class={} vec={} scal={} tex={}".format(mp.split("/")[-1], mat.get_class().get_name(), MEL.get_vector_parameter_names(mat), MEL.get_scalar_parameter_names(mat), MEL.get_texture_parameter_names(mat)))
    except Exception as e:
        log("{} ? {}".format(mp, e))
