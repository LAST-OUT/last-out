"""LAST OUT: renders pictures of a map from given spots without opening the editor.

  UnrealEditor-Cmd <uproject> -run=pythonscript -script=.../preview_shots.py -AllowCommandletRendering "-LOShots=L_Map:x,y,z,yaw,pitch;x,y,z,yaw,pitch|L_Other:..."
Pictures go to Saved/LastOut/Preview.
"""
import os
import re
import unreal

line = unreal.SystemLibrary.get_command_line()
spec = re.search(r"-LOShots=\"?([^\s\"]+)", line).group(1)
out = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "LastOut", "Preview")
os.makedirs(out, exist_ok=True)
for part in spec.split("|"):
    name, spots = part.split(":")
    unreal.EditorLoadingAndSavingUtils.load_map("/Game/LastOut/Maps/" + name)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    target = unreal.RenderingLibrary.create_render_target2d(world, 1280, 720, unreal.TextureRenderTargetFormat.RTF_RGBA8)
    cam = actors.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, 0, 0))
    c = cam.capture_component2d
    c.set_editor_property("texture_target", target)
    c.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    c.set_editor_property("capture_every_frame", False)
    c.set_editor_property("always_persist_rendering_state", True)
    unreal.SystemLibrary.execute_console_command(world, "r.SkyLight.RealTimeReflectionCapture.TimeSlice 0")
    for i, spot in enumerate(spots.split(";")):
        x, y, z, yaw, pitch = (float(v) for v in spot.split(","))
        cam.set_actor_location_and_rotation(unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw), False, True)
        for _ in range(60):
            c.capture_scene()
        unreal.RenderingLibrary.export_render_target(world, target, out, "{}_{}.png".format(name, i))
        unreal.log("LOBUILD shot {}_{}".format(name, i))