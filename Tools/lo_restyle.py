"""LAST OUT: keeps map placements right when a prop moves to a Blender model.

Maps paint single props by swapping their first material for MI_LO_P_<Surface> (a red drum, a teal drum). On a
Blender model that would throw away its baked textures, so the swap becomes a tinted copy of the baked material,
MI_LO_B_<Short>_<Surface>, which keeps the dents and wear and takes the surface's colour.
Run after lo_blender.py:  UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_restyle.py
build_content.py calls variant() too, so maps built later come out right.
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lo_materials import EAL, MEL, ROOT, SURFACES, create, log  # noqa: E402

MAPS = ("L_Outskirts", "L_RavensGate_Slice", "L_BlackPerch", "L_Opening")
BASE = 0.42  # brightness of the light paint the recolourable models are baked in


def variant(short, surface):
    """Tinted copy of a baked material, or None when the model has no baked material."""
    base_path = "{}/Materials/MI_LO_B_{}".format(ROOT, short)
    if surface not in SURFACES or not EAL.does_asset_exist(base_path):
        return None
    mi, new = create("MI_LO_B_{}_{}".format(short, surface), "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if new:
        MEL.set_material_instance_parent(mi, EAL.load_asset(base_path))
        c = SURFACES[surface][2]
        MEL.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(min(c[0] / BASE, 2), min(c[1] / BASE, 2), min(c[2] / BASE, 2), 1))
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi)
    return mi


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for name in MAPS:
        path = "/Game/LastOut/Maps/" + name
        if not EAL.does_asset_exist(path) or not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        changed = 0
        for actor in eas.get_all_level_actors():
            if not isinstance(actor, unreal.StaticMeshActor):
                continue
            comp = actor.static_mesh_component
            mesh = comp.static_mesh
            if not mesh or not mesh.get_name().startswith("SM_LO_"):
                continue
            own = mesh.get_material(0)
            used = comp.get_material(0)
            if not own or not used or not own.get_name().startswith("MI_LO_B_") or not used.get_name().startswith("MI_LO_P_"):
                continue
            mi = variant(mesh.get_name()[len("SM_LO_"):], used.get_name()[len("MI_LO_P_"):])
            if mi:
                comp.set_material(0, mi)
                changed += 1
        if changed:
            if not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
                raise RuntimeError("save failed " + name)
        log("restyle {} : {}".format(name, changed))


if __name__ == "__main__":
    main()
