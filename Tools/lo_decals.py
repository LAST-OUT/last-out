"""LAST OUT: weathering decals over the maps. Cracks, oil stains and scorch marks on the ground; leak stains and the odd
bullet hole on walls. Uses FreeSurfaceDecals5Pack (owned Fab pack). Placed by tracing at random spots, seeded, so a
rerun gives the same result; maps that already have them (tag LO_Decals1) are left alone.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_decals.py [-LODecalsRedo]
"""
import math
import random
import unreal

TAG = "LO_Decals1"
PACK = "/Game/FreeSurfaceDecals5Pack/"
# Maps whose ground is flat at a known height: traces find nothing in the Outskirts in a commandlet, so ground decals
# go straight onto z there (walls are skipped).
FLAT = {"L_Outskirts": 1.0}
# Clean pass: the owner's screenshots have clean ground, so only a few thin cracks, no oil smears, wall stains or
# bullet holes, and the Black Perch plaza stays spotless (0 removes any that are there).
MAPS = {"L_Outskirts": 25, "L_RavensGate_Slice": 40, "L_BlackPerch": 0, "L_Opening": 8}
CLEAN = True
REDO = "-lodecalsredo" in unreal.SystemLibrary.get_command_line().lower()
EAL = unreal.EditorAssetLibrary


def log(text):
    unreal.log("LOBUILD " + text)


def find(name):
    for path in EAL.list_assets(PACK, recursive=True, include_folder=False):
        if path.split(".")[-1] == name or path.endswith("/" + name):
            return EAL.load_asset(path.split(".")[0])
    return None


def trace(world, start, end):
    hit = unreal.SystemLibrary.line_trace_single(world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                                 unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    t = hit.to_tuple()
    blocking, location, normal, actor = t[0], t[4], t[6], t[9]
    if not blocking or actor is None or isinstance(actor, (unreal.Pawn, unreal.DecalActor)) or "Plot" in actor.get_class().get_name():
        return None
    return location, normal, actor


def modelled(actor):
    """A modelled prop (container, car, crate) rather than a plain wall: wall stains look wrong on those."""
    comp = actor.get_component_by_class(unreal.StaticMeshComponent) if actor else None
    mesh = comp.static_mesh if comp else None
    return mesh is not None and mesh.get_name().startswith("SM_LO_")


def spawn(eas, mat, location, rotation, size, folder):
    d = eas.spawn_actor_from_class(unreal.DecalActor, location, rotation)
    d.set_decal_material(mat)
    d.decal.set_editor_property("decal_size", unreal.Vector(*size))
    d.decal.set_editor_property("fade_screen_size", 0.004)
    d.set_folder_path("Decals/" + folder)
    d.set_editor_property("tags", [unreal.Name(TAG)])
    return d


def bounds(actors):
    xs = sorted(a.get_actor_location().x for a in actors if isinstance(a, unreal.StaticMeshActor))
    ys = sorted(a.get_actor_location().y for a in actors if isinstance(a, unreal.StaticMeshActor))
    if len(xs) < 20:
        return None
    k = len(xs) // 20
    return xs[k], xs[-k - 1], ys[k], ys[-k - 1]


def dress(name, count, mats):
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = eas.get_all_level_actors()
    old = [a for a in actors if a.actor_has_tag(TAG)]
    if old and not REDO:
        log("decals already in " + name)
        return False
    for a in old:
        eas.destroy_actor(a)
    if count == 0:
        log("decals {}: removed {}".format(name, len(old)))
        return bool(old)
    box = bounds(actors)
    if not box:
        return False
    x0, x1, y0, y1 = box
    rng = random.Random(name)
    ground = walls = 0
    tries = 0
    while ground < count and tries < count * 12:
        tries += 1
        x, y = rng.uniform(x0, x1), rng.uniform(y0, y1)
        got = trace(world, unreal.Vector(x, y, 6000), unreal.Vector(x, y, -3000))
        if not got and name in FLAT:
            got = (unreal.Vector(x, y, FLAT[name]), unreal.Vector(0, 0, 1), None)
        if not got:
            continue
        at, n, _ = got
        if n.z < 0.92:
            continue
        roll = rng.random()
        if CLEAN or roll < 0.7:
            mat, s, f = mats["crack"], rng.uniform(80, 150), "Cracks"
        else:
            mat, s, f = mats["leak"], rng.uniform(70, 140), "Stains"
        # A decal projects along its X: point X down into the ground, spin it about the vertical
        spawn(eas, mat, at, unreal.Rotator(roll=rng.uniform(0, 360), pitch=-90, yaw=0), (40, s, s * rng.uniform(0.7, 1.0)), f)
        ground += 1
        # Look for a wall beside this spot: runs of leak stain down it, now and then a few bullet holes
        if not CLEAN and walls < count // 2:
            a = rng.uniform(0, 2 * math.pi)
            head = unreal.Vector(at.x, at.y, at.z + rng.uniform(140, 320))
            side = trace(world, head, head + unreal.Vector(math.cos(a) * 600, math.sin(a) * 600, 0))
            if side and abs(side[1].z) < 0.2 and not modelled(side[2]):
                wn = side[1]
                face = unreal.MathLibrary.make_rot_from_x(unreal.Vector(-wn.x, -wn.y, 0))
                if rng.random() < 0.8:
                    w = rng.uniform(60, 160)
                    spawn(eas, mats["leak"], side[0], face, (30, w, rng.uniform(180, 360)), "WallStains")
                else:
                    for _ in range(rng.randint(2, 5)):
                        p = side[0] + unreal.Vector(-wn.y, wn.x, 0) * rng.uniform(-60, 60) + unreal.Vector(0, 0, rng.uniform(-50, 40))
                        b = rng.uniform(10, 16)
                        spawn(eas, mats["hole"], p, face, (12, b, b), "BulletHoles")
                walls += 1
    log("decals {}: ground {} walls {}".format(name, ground, walls))
    return True


def main():
    mats = {"crack": find("MI_Decal_ConcreteCrack"), "leak": find("MI_Decal_LeakStain"), "scorch": find("MI_Decal_ScorchMark"), "hole": find("MI_Decal_BulletHole")}
    if not all(mats.values()):
        log("decal pack missing: " + ", ".join(k for k, v in mats.items() if not v))
        return
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for name, count in MAPS.items():
        path = "/Game/LastOut/Maps/" + name
        if not EAL.does_asset_exist(path) or not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        if dress(name, count, mats):
            if not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
                raise RuntimeError("save failed " + name)


main()
