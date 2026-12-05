"""LAST OUT: desert backdrop to match the owner's screenshots. Grey peaks become red mesas, the pine/oak ring becomes dry scrub.
Works on the Backdrop scatter actors of each map, keeps every spot. Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_desert.py
"""
import unreal

ROOT = "/Game/LastOut/Maps/"
MESA = ["/Game/RockEnv_Pack/Meshes/Mesa_Rocks/SM_Mesa_Rock_{}".format(i) for i in (1, 3, 5, 7, 9, 11)]
SCRUB = ["/Game/Downtown_West/Assets/foliage/bush/SM_bush_a", "/Game/Downtown_West/Assets/foliage/bush/SM_bush_b"]
MAPS = ("L_RavensGate_Slice", "L_Outskirts", "L_BlackPerch", "L_Opening")
EAL = unreal.EditorAssetLibrary
_LINE = unreal.SystemLibrary.get_command_line()
CLEAN = "-LOClean" in _LINE
ROCKS = ["/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_{}".format(i) for i in (1, 9, 14, 22)]
RESHAPE =[float(v) for v in _LINE.split("-LOMesa=")[1].split(" ")[0].split(",")] if "-LOMesa=" in _LINE else None


def log(text):
    unreal.log("LOBUILD " + text)


def size(mesh):
    box = mesh.get_bounding_box()
    return max(box.max.x - box.min.x, box.max.y - box.min.y), box.min.z


def respawn(eas, old, mesh, items, distance):
    a = eas.spawn_actor_from_class(unreal.LOScatter, unreal.Vector(0, 0, 0))
    a.set_folder_path("Backdrop")
    a.set_actor_label("Scatter_" + mesh.get_name())
    a.set_editor_property("mesh", mesh)
    a.set_editor_property("draw_distance", distance)
    a.set_editor_property("items", items)


def main():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    mesas = [EAL.load_asset(p) for p in MESA]
    scrub = [EAL.load_asset(p) for p in SCRUB]
    rocks = [EAL.load_asset(p) for p in ROCKS]
    dry = EAL.load_asset("/Game/LastOut/Meshes/SM_LO_Grass")
    for name in MAPS:
        path = ROOT + name
        if not EAL.does_asset_exist(path) or not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        done = {"mesa": 0, "scrub": 0, "rock": 0}
        for a in list(eas.get_all_level_actors()):
            if not isinstance(a, unreal.LOScatter) or str(a.get_folder_path()) != "Backdrop" or not a.get_editor_property("mesh"):
                continue
            old = a.get_editor_property("mesh")
            items = [t.copy() for t in a.get_editor_property("items")]
            distance = a.get_editor_property("draw_distance")
            if old.get_name().startswith("SM_Mesa_Rock") and RESHAPE:
                # -LOMesa=xy,z: rescale the mesas already placed (footprint, height), keeping their base on the ground.
                _, low = size(old)
                fixed = []
                for t in items:
                    s = t.scale3d
                    n = unreal.Vector(s.x * RESHAPE[0], s.y * RESHAPE[0], s.z * RESHAPE[1])
                    loc = t.translation
                    fixed.append(unreal.Transform(unreal.Vector(loc.x, loc.y, -60 - low * n.z), t.rotation.rotator(), n))
                a.set_editor_property("items", fixed)
                done["mesa"] += len(items)
            elif old.get_name().startswith("SM_LO_Mountain") or old.get_name() == "SM_LO_RockC":
                width, _ = size(old)
                groups = [[] for _ in mesas]
                for i, t in enumerate(items):
                    k = i % len(mesas)
                    w, low = size(mesas[k])
                    s = t.scale3d.x * width / max(w, 1.0) * 0.9
                    loc = t.translation
                    groups[k].append(unreal.Transform(unreal.Vector(loc.x, loc.y, -60 - low * s), t.rotation.rotator(), unreal.Vector(s, s, s * 0.75)))
                eas.destroy_actor(a)
                for k, g in enumerate(groups):
                    if g:
                        respawn(eas, old, mesas[k], g, distance)
                done["mesa"] += len(items)
            elif CLEAN and old.get_name() == "SM_LO_RockA":
                # -LOClean: the pale ruin rocks read as snow in the desert; use the red desert rocks.
                width, _ = size(old)
                groups = [[] for _ in rocks]
                for i, t in enumerate(items):
                    k = i % len(rocks)
                    w, low = size(rocks[k])
                    s = t.scale3d.x * width / max(w, 1.0)
                    loc = t.translation
                    groups[k].append(unreal.Transform(unreal.Vector(loc.x, loc.y, loc.z - 20), t.rotation.rotator(), unreal.Vector(s, s, s * 0.8)))
                eas.destroy_actor(a)
                for k, g in enumerate(groups):
                    if g:
                        respawn(eas, old, rocks[k], g, distance)
                done["rock"] += len(items)
            elif CLEAN and old.get_name() in ("SM_bush_a", "SM_bush_b"):
                # -LOClean: the dark green bushes become the dry yellow scrub.
                fixed = [unreal.Transform(t.translation, t.rotation.rotator(), t.scale3d * 1.6) for t in items]
                eas.destroy_actor(a)
                respawn(eas, old, dry, fixed, distance)
                done["scrub"] += len(items)
            elif old.get_name() in ("SM_LO_PineA", "SM_LO_PineB", "SM_LO_Oak", "SM_LO_OakSmall"):
                groups = [[], []]
                for i, t in enumerate(items):
                    s = 1.4 + (i % 5) * 0.25
                    loc = t.translation
                    groups[i % 2].append(unreal.Transform(unreal.Vector(loc.x, loc.y, loc.z), t.rotation.rotator(), unreal.Vector(s, s, s)))
                eas.destroy_actor(a)
                for k, g in enumerate(groups):
                    if g:
                        respawn(eas, old, scrub[k], g, distance)
                done["scrub"] += len(items)
        log("{} {}".format(name, done))
        if any(done.values()):
            if not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
                raise RuntimeError("save failed " + name)


main()
