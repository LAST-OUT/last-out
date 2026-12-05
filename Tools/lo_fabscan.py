"""LAST OUT: counts our props placed in each map and prints their sizes, and the sizes of candidate pack meshes.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_fabscan.py
"""
import collections
import unreal

MAPS = ("L_Outskirts", "L_RavensGate_Slice", "L_BlackPerch", "L_Opening")
EAL = unreal.EditorAssetLibrary
CANDIDATES = (
    "/Game/Scene_RoadsideConstruction", "/Game/RockEnv_Pack", "/Game/FreeFurniturePack", "/Game/dumpsters",
    "/Game/JapaneseFurniture_Modern", "/Game/VintageStudy", "/Game/garage_tools", "/Game/LPGenericPropsSet04", "/Game/OldWest",
)


def size(mesh):
    b = mesh.get_bounding_box()
    return "({:.0f} {:.0f} {:.0f}) z0 {:.0f} c ({:.0f} {:.0f})".format(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z, b.min.z, (b.max.x + b.min.x) / 2, (b.max.y + b.min.y) / 2)


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    total = collections.Counter()
    meshes = {}
    for map_name in MAPS:
        if not unreal.EditorLoadingAndSavingUtils.load_map("/Game/LastOut/Maps/" + map_name):
            continue
        for actor in eas.get_all_level_actors():
            if isinstance(actor, unreal.StaticMeshActor):
                mesh = actor.static_mesh_component.static_mesh
                if mesh and mesh.get_name().startswith("SM_LO_"):
                    total[(map_name, mesh.get_name())] += 1
                    meshes[mesh.get_name()] = mesh
    for (map_name, name), count in sorted(total.items()):
        unreal.log("LOSCAN place {} {} {}".format(map_name, name, count))
    for name, mesh in sorted(meshes.items()):
        unreal.log("LOSCAN ours {} {}".format(name, size(mesh)))
    for folder in CANDIDATES:
        for path in EAL.list_assets(folder, recursive=True, include_folder=False):
            short = path.split(".")[0].split("/")[-1]
            if short.upper().startswith("SM_"):
                mesh = EAL.load_asset(path.split(".")[0])
                if isinstance(mesh, unreal.StaticMesh):
                    unreal.log("LOSCAN pack {} {}".format(path.split(".")[0], size(mesh)))


main()
