"""LAST OUT: prints where actors using a mesh name substring stand in a map. -LOMap=L_X -LOMesh=Sofa"""
import unreal

line = unreal.SystemLibrary.get_command_line()


def arg(name, default):
    key = "-{}=".format(name)
    return line.split(key)[1].split(" ")[0] if key in line else default


unreal.EditorLoadingAndSavingUtils.load_map("/Game/LastOut/Maps/" + arg("LOMap", "L_RavensGate_Slice"))
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
want = arg("LOMesh", "Sofa").split(",")
for actor in eas.get_all_level_actors():
    name = actor.static_mesh_component.static_mesh.get_name() if isinstance(actor, unreal.StaticMeshActor) and actor.static_mesh_component.static_mesh else actor.get_class().get_name()
    if any(w in name or w in actor.get_actor_label() for w in want):
        if True:
            p = actor.get_actor_location()
            r = actor.get_actor_rotation()
            unreal.log("LOWHERE {} {:.0f} {:.0f} {:.0f} yaw {:.0f} {}".format(name, p.x, p.y, p.z, r.yaw, actor.get_actor_label()))
