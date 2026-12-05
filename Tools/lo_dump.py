"""LAST OUT: read-only. Lists actors in a box of a map: label, folder, class, location, scale, mesh.

Flags: -LOMap=L_RavensGate_Slice -LOBox=xmin,xmax,ymin,ymax
"""
import unreal

cmd = unreal.SystemLibrary.get_command_line()


def flag(name, default):
    for part in cmd.split():
        if part.startswith("-" + name + "="):
            return part.split("=", 1)[1]
    return default


MAP = flag("LOMap", "L_RavensGate_Slice")
X0, X1, Y0, Y1 = [float(v) for v in flag("LOBox", "-7100,-900,-4600,4600").split(",")]
unreal.EditorLoadingAndSavingUtils.load_map("/Game/LastOut/Maps/" + MAP)
sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rows = []
for a in sub.get_all_level_actors():
    p = a.get_actor_location()
    if not (X0 <= p.x <= X1 and Y0 <= p.y <= Y1):
        continue
    s = a.get_actor_scale3d()
    mesh = ""
    if isinstance(a, unreal.StaticMeshActor):
        m = a.static_mesh_component.static_mesh
        mesh = m.get_name() if m else ""
    rows.append((str(a.get_folder_path()), a.get_actor_label(), a.get_class().get_name(), p, s, mesh, a.get_actor_rotation().yaw))
rows.sort(key=lambda r: (r[0], r[3].x, r[3].y))
for f, label, cls, p, s, mesh, yaw in rows:
    unreal.log("LODUMP {}|{}|{}|{:.0f},{:.0f},{:.0f}|{:.2f},{:.2f},{:.2f}|{}|{:.0f}".format(f, label, cls, p.x, p.y, p.z, s.x, s.y, s.z, mesh, yaw))
unreal.log("LODUMP count {}".format(len(rows)))
