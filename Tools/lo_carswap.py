"""LAST OUT: swaps our blocky placed cars for the vehicle pack's cars, keeping each car's spot and putting its wheels on the ground.
-LOList only lists car-like meshes per map. Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_carswap.py
"""
import unreal

ROOT = "/Game/LastOut/Maps/"
PACK = "/Game/VehicleVarietyPack/Meshes/"
SWAP = {
    "SM_LO_CarA": PACK + "SM_Hatchback",
    "SM_LO_CarB": PACK + "SM_SUV",
    "SM_LO_CarC": PACK + "SM_Pickup",
    "SM_LO_Wreck": PACK + "SM_Hatchback",
}
LIST = "-lolist" in unreal.SystemLibrary.get_command_line().lower()


def log(text):
    unreal.log("LOBUILD " + text)


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    new = {k: unreal.EditorAssetLibrary.load_asset(v) for k, v in SWAP.items()}
    maps = sorted(a.split(".")[0] for a in unreal.EditorAssetLibrary.list_assets(ROOT, recursive=False) if a.split("/")[-1].startswith("L_"))
    for path in maps:
        if not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        counts, changed = {}, 0
        for actor in eas.get_all_level_actors():
            for comp in actor.get_components_by_class(unreal.StaticMeshComponent):
                if isinstance(comp, unreal.InstancedStaticMeshComponent):
                    continue
                mesh = comp.get_editor_property("static_mesh")
                if not mesh:
                    continue
                name = mesh.get_name()
                if any(k in name for k in ("Car", "Wreck", "Truck", "Van", "Sport")):
                    counts[name] = counts.get(name, 0) + 1
                if LIST or name not in new or not new[name]:
                    continue
                old_min = mesh.get_bounding_box().min.z
                new_min = new[name].get_bounding_box().min.z
                comp.set_editor_property("static_mesh", new[name])
                comp.set_editor_property("override_materials", [])
                scale = comp.get_world_scale().z
                loc = comp.get_world_location()
                comp.set_world_location(unreal.Vector(loc.x, loc.y, loc.z + (old_min - new_min) * scale), False, False)
                changed += 1
        log("{} cars {} swapped {}".format(path.split("/")[-1], counts, changed))
        if changed and not LIST:
            if not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
                raise RuntimeError("save failed " + path)


main()
