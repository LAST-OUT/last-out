"""LAST OUT: prints bounds (and sockets) of static meshes. -LOMeshes=/Game/A/SM_X,/Game/B/SM_Y"""
import unreal

line = unreal.SystemLibrary.get_command_line()
paths = line.split("-LOMeshes=")[1].split(" ")[0].split(",") if "-LOMeshes=" in line else []
for path in paths:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(mesh, unreal.StaticMesh):
        unreal.log("LOINFO {} missing".format(path))
        continue
    b = mesh.get_bounding_box()
    sockets = ""
    for name in ("Muzzle", "MuzzleFlash", "Grip", "Ammo", "Mag"):
        s = mesh.find_socket(name)
        if s:
            sockets += " {}@({:.0f} {:.0f} {:.0f})".format(name, s.relative_location.x, s.relative_location.y, s.relative_location.z)
    unreal.log("LOINFO {} min=({:.1f} {:.1f} {:.1f}) max=({:.1f} {:.1f} {:.1f}) {}".format(path.split("/")[-1], b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z, sockets))
