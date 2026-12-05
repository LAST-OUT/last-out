"""LAST OUT: realistic body from the QuantumCharacter Fab pack.

1. Lets the mannequin animation play on the Quantum skeleton (same bone names): adds SK_Mannequin to its compatible skeletons.
2. Copies the pack's skin and clothing materials into /Game/LastOut/Characters/Quantum and puts a colour step in front of
   Base Color, so the game can recolour shirt and trousers (Recolor 1: greyscale x Tint) or shift the skin tone
   (Recolor 0: texture x Tint). Everything else in those materials (normal, roughness, subsurface) is kept.
The pack's own assets are not changed apart from step 1. To swap the body, point ULOBodyComponent at other meshes.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_quantum.py   (add -LORedo to remake the copies)
"""
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
SRC = "/Game/QuantumCharacter/Materials/"
DST = "/Game/LastOut/Characters/Quantum/"
PARTS = {
    "M_LOQ_Shirt": "M_Shirt_RolledUp_Blue",
    "M_LOQ_Jeans": "M_Jeasn",
    "M_LOQ_Head": "M_Head",
    "M_LOQ_Arms": "M_Arms",
}
REDO = "-LORedo" in unreal.SystemLibrary.get_command_line()


def log(text):
    unreal.log("LOBUILD " + text)


def skeleton():
    target = EAL.load_asset("/Game/QuantumCharacter/Mesh/SK_Military_Character_Skeleton")
    manny = EAL.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")
    if not target or not manny:
        raise RuntimeError("skeleton missing")
    have = list(target.get_editor_property("compatible_skeletons"))
    names = [str(h.get_path_name()) if hasattr(h, "get_path_name") else str(h) for h in have]
    if not any("SK_Mannequin" in n for n in names):
        have.append(manny)
        target.set_editor_property("compatible_skeletons", have)
        EAL.save_loaded_asset(target)
    log("compatible skeletons: " + ", ".join(str(h.get_path_name()) if hasattr(h, "get_path_name") else str(h) for h in target.get_editor_property("compatible_skeletons")))


def tintable(dst, src):
    path = DST + dst
    if EAL.does_asset_exist(path):
        if not REDO:
            log("kept " + dst)
            return
        EAL.delete_asset(path)
    mat = EAL.duplicate_asset(SRC + src, path)
    if not mat:
        raise RuntimeError("copy failed " + src)
    old = MEL.get_material_property_input_node(mat, unreal.MaterialProperty.MP_BASE_COLOR)
    if not old:
        raise RuntimeError("no base colour input in " + src)
    desat = MEL.create_material_expression(mat, unreal.MaterialExpressionDesaturation, old.get_editor_property("material_expression_editor_x") + 250, old.get_editor_property("material_expression_editor_y"))
    frac = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, desat.get_editor_property("material_expression_editor_x"), desat.get_editor_property("material_expression_editor_y") + 150)
    frac.set_editor_property("parameter_name", "Recolor")
    frac.set_editor_property("default_value", 0.0)
    tint = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, desat.get_editor_property("material_expression_editor_x"), desat.get_editor_property("material_expression_editor_y") + 300)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    # Contrast keeps folds, seams and wear readable once the colour is replaced (1 = unchanged).
    contrast = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, desat.get_editor_property("material_expression_editor_x"), desat.get_editor_property("material_expression_editor_y") + 450)
    contrast.set_editor_property("parameter_name", "Contrast")
    contrast.set_editor_property("default_value", 1.0)
    power = MEL.create_material_expression(mat, unreal.MaterialExpressionPower, desat.get_editor_property("material_expression_editor_x") + 150, desat.get_editor_property("material_expression_editor_y") + 60)
    mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, desat.get_editor_property("material_expression_editor_x") + 250, desat.get_editor_property("material_expression_editor_y"))
    ok = MEL.connect_material_expressions(old, "", desat, "")
    ok = MEL.connect_material_expressions(frac, "", desat, "Fraction") and ok
    ok = MEL.connect_material_expressions(desat, "", power, "Base") and ok
    ok = MEL.connect_material_expressions(contrast, "", power, "Exp") and ok
    ok = MEL.connect_material_expressions(power, "", mul, "A") and ok
    ok = MEL.connect_material_expressions(tint, "", mul, "B") and ok
    ok = MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR) and ok
    if not ok:
        raise RuntimeError("wiring failed " + dst)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("tintable {} from {} (input {})".format(dst, src, old.get_class().get_name()))


skeleton()
for d, s in PARTS.items():
    tintable(d, s)
log("quantum done")
