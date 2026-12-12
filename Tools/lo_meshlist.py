"""LAST OUT: list the meshes a map uses (scatter items and static mesh actors) with counts and their first material.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_meshlist.py -LOMaps=L_RavensGate_Slice,L_Outskirts
"""
import unreal

_LINE = unreal.SystemLibrary.get_command_line()
MAPS = _LINE.split("-LOMaps=")[1].split(" ")[0].split(",") if "-LOMaps=" in _LINE else ["L_RavensGate_Slice"]


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for name in MAPS:
        if not unreal.EditorLoadingAndSavingUtils.load_map("/Game/LastOut/Maps/" + name):
            continue
        seen = {}
        for a in eas.get_all_level_actors():
            for c in a.get_components_by_class(unreal.StaticMeshComponent):
                m = c.get_editor_property("static_mesh")
                if not m:
                    continue
                n = c.get_instance_count() if isinstance(c, unreal.InstancedStaticMeshComponent) else 1
                mat = c.get_material(0)
                key = (m.get_path_name().split(".")[0], mat.get_name() if mat else "-", str(a.get_folder_path()))
                seen[key] = seen.get(key, 0) + n
        for (mesh, mat, folder), n in sorted(seen.items(), key=lambda kv: -kv[1]):
            if not mesh.startswith("/Game/LastOut/Blender") or n > 30:
                unreal.log("LOLIST {} {} n={} mat={} folder={}".format(name, mesh, n, mat, folder))


main()
