"""LAST OUT: prints compression, sRGB and size of textures. -LOTex=/Game/A/T_X,/Game/B/T_Y"""
import unreal

line = unreal.SystemLibrary.get_command_line()
for path in (line.split("-LOTex=")[1].split(" ")[0].split(",") if "-LOTex=" in line else []):
    t = unreal.EditorAssetLibrary.load_asset(path)
    if not t:
        unreal.log("LOTEX {} missing".format(path))
        continue
    unreal.log("LOTEX {} {} srgb={} {}x{}".format(path.split("/")[-1], t.get_editor_property("compression_settings"), t.get_editor_property("srgb"),
                                                 t.blueprint_get_size_x(), t.blueprint_get_size_y()))
