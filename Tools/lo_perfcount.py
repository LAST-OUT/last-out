"""Counts what a map asks the renderer to draw: actors, static mesh components, repeated meshes, lights.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_perfcount.py -LOMap=L_RavensGate_Slice
Prints LOBUILD lines. Read-only: nothing is saved."""
import collections
import unreal

args = unreal.SystemLibrary.get_command_line()
name = "L_RavensGate_Slice"
for part in args.split():
    if part.lower().startswith("-lomap="):
        name = part.split("=", 1)[1]
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/LastOut/Maps/" + name)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

classes = collections.Counter()
meshes = collections.Counter()
folders = collections.Counter()
components = 0
shadow_casters = 0
nanite = 0
lights = collections.Counter()
for a in actors:
    classes[a.get_class().get_name()] += 1
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        if isinstance(c, unreal.InstancedStaticMeshComponent):
            classes["(instanced component)"] += 1
            continue
        mesh = c.get_editor_property("static_mesh")
        if not mesh or not c.is_visible():
            continue
        components += 1
        meshes[mesh.get_name()] += 1
        folders[str(a.get_folder_path()).split("/")[0]] += 1
        if c.get_editor_property("cast_shadow"):
            shadow_casters += 1
    for l in a.get_components_by_class(unreal.LightComponent):
        kind = l.get_class().get_name()
        if l.get_editor_property("cast_shadows"):
            kind += " (shadows)"
        lights[kind] += 1

unreal.log("LOBUILD map %s: %d actors, %d visible static mesh components (%d cast shadows)" % (name, len(actors), components, shadow_casters))
for k, v in classes.most_common(12):
    unreal.log("LOBUILD class %s: %d" % (k, v))
for k, v in meshes.most_common(20):
    unreal.log("LOBUILD mesh %s: %d" % (k, v))
for k, v in folders.most_common(15):
    unreal.log("LOBUILD folder %s: %d" % (k, v))
for k, v in lights.most_common():
    unreal.log("LOBUILD light %s: %d" % (k, v))
