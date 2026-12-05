"""LAST OUT: uses the owner's Fab packs in place of our own props where a pack has a better one.

SWAPS maps one of our props to pack meshes of the same size and pivot. Every map placement of that prop gets one of
them (picked from its position, so reruns agree), and a placement that was painted (a teal drum) gets a tinted copy of
the pack's material. build_content.py asks pick() as well, so maps built later use the packs too.
Pack meshes get a simple box collision when they have none.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_fab.py
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lo_materials import EAL, MEL, ROOT, SURFACES, create, log  # noqa: E402

MAPS = ("L_Outskirts", "L_RavensGate_Slice", "L_BlackPerch", "L_Opening")
# -LOFabOnly=SM_LO_Sofa,SM_LO_Bed: fit only these props (for trying one at a time).
ONLY = [n for n in (unreal.SystemLibrary.get_command_line().split("-LOFabOnly=")[1].split(" ")[0].split(",")
                    if "-LOFabOnly=" in unreal.SystemLibrary.get_command_line() else []) if n]
# our prop: (pack meshes, the pack material, its tint parameter, how bright the pack paint is)
SWAPS = {
    "SM_LO_Barrel": (["/Game/Barrels/Meshes/SM_Barrel", "/Game/Barrels/Meshes/SM_Barrel2", "/Game/Barrels/Meshes/SM_Barrel4"],
                     "/Game/Barrels/Materials/MI_Barrels", "BaseColorTint", 0.5),
}


FF = "/Game/FreeFurniturePack/Meshes/"
JF = "/Game/JapaneseFurniture_Modern/Assets/"
RC = "/Game/Scene_RoadsideConstruction/Assets/MS/3D/"
RK = "/Game/RockEnv_Pack/Meshes/Rocks/"
# Fitted swaps: our prop -> list of choices; each choice is a list of pieces (pack mesh, yaw, x, y, z in our prop's
# space, cm). The first piece is scaled (uniformly) to our prop's footprint, sits on its floor and turns by its yaw;
# the others follow it (a TV on its stand). Used only on map placements (this script), not by build_content.
FITS = {
    "SM_LO_Sofa": [[(FF + "SM_Classic_Leather_sofa_2", 90)], [(FF + "SM_Modern_Sofa_2", 0)]],
    "SM_LO_Bed": [[(FF + "SM_Modern_Bed_2", 0)]],
    "SM_LO_Dining": [[(FF + "SM_Classic_table", 0)], [(FF + "SM_Modern_Table", 90)]],
    "SM_LO_Wardrobe": [[(FF + "SM_Classic_Cupboard", 90)], [(JF + "Cupboards/SM_Cupboard_01", 90)]],
    "SM_LO_TVUnit": [[(JF + "StorageShelves/SM_TV_Stand_01_170", 90), (FF + "SM_TV", 90, 0, 0, 45)]],
    "SM_LO_Barrier": [[(RC + "Ind_Roa_Barrier_Concrete_M_01/SM_Ind_Roa_Barrier_Concrete_M_01", 90)]],
    "SM_LO_Rubble": [[(RC + "Ind_Rub_Pile_Concrete_M_01/SM_Ind_Rub_Pile_Concrete_M_01", 0)], [(RC + "Ind_Rub_Pile_Concrete_M_05/SM_Ind_Rub_Pile_Concrete_M_05", 0)]],
    "SM_LO_Pallet": [[(RC + "Ind_War_Pallet_Wood_Worn_04/SM_Ind_War_Pallet_Wood_Worn_04", 0)]],
    "SM_LO_RockA": [[(RK + "SM_Rock_6", 0)], [(RK + "SM_Rock_8", 0)], [(RK + "SM_Rock_9", 0)]],
    "SM_LO_RockC": [[(RK + "SM_Rock_1", 0)], [(RK + "SM_Rock_3", 0)], [(RK + "SM_Rock_5", 0)]],
}


DM = "/Game/dumpsters/Meshes/"
# Dressing added beside placed props (after the swaps): prop mesh -> pieces (pack mesh, x, y, z, yaw), in the prop's
# frame, world cm. `every` thins it out (every 2nd placement). Added actors are labelled <label>_Deco<n>; reruns skip.
DECOR = {
    "SM_Ind_Roa_Barrier_Concrete_M_01": (1, [(RC + "Urb_Roa_TrafficCone_Plastic_Red_03/SM_Urb_Roa_Equipment_TrafficCone_Plastic_Red_03", 165, 45, 0, 0),
                                              (RC + "Urb_Roa_TrafficCone_Plastic_Red_03/SM_Urb_Roa_Equipment_TrafficCone_Plastic_Red_03", -170, 55, 0, 30)]),
    "SM_Ind_Rub_Pile_Concrete_M_01": (1, [(RC + "Ind_Con_Wheelbarrow_Worn_01/SM_Ind_Con_Wheelbarrow_Worn_01", 60, 240, 0, 25),
                                           (RC + "Ind_Con_Bag_Cement_Closed_01/SM_Ind_Con_Bag_Cement_Closed_01", -90, 230, 0, 10)]),
    "SM_Ind_Rub_Pile_Concrete_M_05": (1, [(RC + "Urb_Roa_Barricade_Metal_Worn_02/SM_Urb_Roa_Barricade_Metal_Worn_02", 0, 260, 0, 90)]),
    "SM_LO_Container": (2, [(DM + "SM_dumpster_closed", 0, 220, 0, 90)]),
}


def decorate(actor, eas, index):
    mesh = actor.static_mesh_component.static_mesh
    every, pieces = DECOR[mesh.get_name()]
    label = actor.get_actor_label()
    if index % every or not all(EAL.does_asset_exist(p[0]) for p in pieces):
        return 0
    at = actor.get_actor_location()
    rot = actor.get_actor_rotation()
    lo, _ = box(mesh)
    floor = at.z + lo.z * actor.get_actor_scale3d().z
    if floor > 30:
        return 0  # a stacked container: nothing goes on its roof
    made = 0
    for n, (path, x, y, z, yaw) in enumerate(pieces):
        offset = unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(x, y, 0), unreal.Rotator(0, 0, rot.yaw))
        piece = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(at.x + offset.x, at.y + offset.y, floor + z), unreal.Rotator(0, 0, rot.yaw + yaw))
        piece.static_mesh_component.set_static_mesh(EAL.load_asset(path))
        piece.set_folder_path(actor.get_folder_path())
        piece.set_actor_label("{}_Deco{}".format(label, n))
        made += 1
    return made


def box(mesh):
    b = mesh.get_bounding_box()
    return b.min, b.max


def fit(actor, eas):
    """Replaces one placement with its fitted pack pieces. Returns True when done."""
    comp = actor.static_mesh_component
    ours = comp.static_mesh
    choices = FITS[ours.get_name()]
    at = actor.get_actor_location()
    choice = choices[int(abs(at.x * 0.37 + at.y * 0.61) // 50) % len(choices)]
    if not all(EAL.does_asset_exist(p[0]) for p in choice):
        return False
    lo, hi = box(ours)
    first = EAL.load_asset(choice[0][0])
    plo, phi = box(first)
    yaw = choice[0][1]
    px, py = phi.x - plo.x, phi.y - plo.y
    if yaw % 180:
        px, py = py, px
    scale = max(0.5, min(1.6, 0.5 * ((hi.x - lo.x) / max(px, 1) + (hi.y - lo.y) / max(py, 1))))
    old = actor.get_actor_transform()
    # Our prop's floor centre, in the world.
    floor = old.transform_location(unreal.Vector((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
    rot = actor.get_actor_rotation()
    folder = actor.get_folder_path()
    label = actor.get_actor_label()
    for index, piece in enumerate(choice):
        mesh = EAL.load_asset(piece[0])
        mlo, mhi = box(mesh)
        pyaw = rot.yaw + piece[1]
        prot = unreal.Rotator(rot.roll, rot.pitch, pyaw)
        s = old.scale3d * scale
        offset = unreal.Vector(*(piece[2:5] if len(piece) > 2 else (0, 0, 0)))
        # The piece's own floor centre goes to our floor centre (plus its offset, in our prop's frame).
        local = unreal.Vector((mlo.x + mhi.x) / 2 * s.x, (mlo.y + mhi.y) / 2 * s.y, mlo.z * s.z)
        world_offset = unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(offset.x * s.x, offset.y * s.y, offset.z * s.z), rot)
        loc = floor + world_offset - unreal.MathLibrary.greater_greater_vector_rotator(local, prot)
        if index == 0:
            target = actor
            target.set_actor_location_and_rotation(loc, prot, False, False)
            target.set_actor_scale3d(s)
            comp.set_static_mesh(mesh)
            comp.set_editor_property("override_materials", [])
        else:
            target = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, prot)
            target.static_mesh_component.set_static_mesh(mesh)
            target.set_actor_scale3d(s)
            target.set_folder_path(folder)
            target.set_actor_label(label + "_Fab{}".format(index))
    return True


def pick(name, x, y):
    """Pack mesh path for one placement of our prop, or None to keep ours."""
    swap = SWAPS.get(name)
    if not swap or not all(EAL.does_asset_exist(p) for p in swap[0]):
        return None
    return swap[0][int(abs(x * 0.37 + y * 0.61) // 50) % len(swap[0])]


def tinted(name, surface):
    """Tinted copy of the pack material for a painted placement."""
    meshes, parent, key, base = SWAPS[name]
    if surface not in SURFACES or not EAL.does_asset_exist(parent):
        return None
    short = parent.split("/")[-1]
    mi, new = create("MI_LO_Fab_{}_{}".format(short, surface), "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if new:
        MEL.set_material_instance_parent(mi, EAL.load_asset(parent))
        c = SURFACES[surface][2]
        MEL.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(min(c[0] / base, 2), min(c[1] / base, 2), min(c[2] / base, 2), 1))
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi)
    return mi


def collide(path):
    mesh = EAL.load_asset(path)
    lib = unreal.EditorStaticMeshLibrary
    if lib.get_simple_collision_count(mesh) <= 0:
        lib.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
        EAL.save_loaded_asset(mesh)
        log("collision on " + path)


def main():
    for name, (meshes, _, _, _) in SWAPS.items():
        for path in meshes:
            if EAL.does_asset_exist(path):
                collide(path)
    for choices in FITS.values():
        for choice in choices:
            for piece in choice:
                if EAL.does_asset_exist(piece[0]):
                    collide(piece[0])
    for _, pieces in DECOR.values():
        for piece in pieces:
            if EAL.does_asset_exist(piece[0]):
                collide(piece[0])
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for map_name in MAPS:
        path = "/Game/LastOut/Maps/" + map_name
        if not EAL.does_asset_exist(path) or not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        changed = 0
        for actor in eas.get_all_level_actors():
            if not isinstance(actor, unreal.StaticMeshActor):
                continue
            comp = actor.static_mesh_component
            mesh = comp.static_mesh
            if mesh and mesh.get_name() in FITS and (not ONLY or mesh.get_name() in ONLY):
                if fit(actor, eas):
                    changed += 1
                continue
            if not mesh or mesh.get_name() not in SWAPS:
                continue
            at = actor.get_actor_location()
            new = pick(mesh.get_name(), at.x, at.y)
            if not new:
                continue
            used = comp.get_material(0)
            used_name = used.get_name() if used else ""
            paint = None
            for prefix in ("MI_LO_P_", "MI_LO_B_{}_".format(mesh.get_name()[len("SM_LO_"):])):
                if used_name.startswith(prefix):
                    paint = used_name[len(prefix):]
            comp.set_static_mesh(EAL.load_asset(new))
            comp.set_editor_property("override_materials", [])
            if paint:
                mi = tinted(mesh.get_name(), paint)
                if mi:
                    comp.set_material(0, mi)
            changed += 1
        # Dressing beside the (swapped) props, once. Dressing left floating by an earlier run goes.
        for actor in eas.get_all_level_actors():
            if "_Deco" in actor.get_actor_label() and actor.get_actor_location().z > 30:
                eas.destroy_actor(actor)
                changed += 1
        actors = eas.get_all_level_actors()
        labels = set(a.get_actor_label() for a in actors)
        seen = {}
        for actor in actors:
            if not isinstance(actor, unreal.StaticMeshActor) or not actor.static_mesh_component.static_mesh:
                continue
            name = actor.static_mesh_component.static_mesh.get_name()
            if name not in DECOR or actor.get_actor_label() + "_Deco0" in labels or "_Deco" in actor.get_actor_label():
                continue
            seen[name] = seen.get(name, -1) + 1
            changed += decorate(actor, eas, seen[name])
        if changed and not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
            raise RuntimeError("save failed " + map_name)
        log("fab {} : {}".format(map_name, changed))


if __name__ == "__main__":
    main()
