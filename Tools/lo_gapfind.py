"""Finds straight clear runs from the main road to the north and south city walls, for new road exits.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_gapfind.py
Prints LOBUILD lines. Read-only: nothing is saved."""
import unreal

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/LastOut/Maps/L_RavensGate_Slice")
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

boxes = []
for a in actors:
    folder = str(a.get_folder_path())
    if folder.startswith(("Ground", "Lighting", "Backdrop", "Gameplay/Zones")):
        continue
    if isinstance(a, (unreal.LOScatter,)):
        continue
    if not a.get_components_by_class(unreal.PrimitiveComponent):
        continue
    origin, extent = a.get_actor_bounds(False)
    if extent.z < 15 or extent.x > 8000 or extent.y > 8000:
        continue  # paint, decals, ground slabs
    boxes.append((origin.x - extent.x, origin.x + extent.x, origin.y - extent.y, origin.y + extent.y, folder, a.get_actor_label()))

HALF = 750
for side in (1, -1):
    results = []
    for cx in range(-6600, 9700, 100):
        hits = []
        for x0, x1, y0, y1, folder, label in boxes:
            if x1 < cx - HALF or x0 > cx + HALF:
                continue
            if side > 0 and (y1 < 480 or y0 > 4470):
                continue
            if side < 0 and (y0 > -480 or y1 < -4470):
                continue
            hits.append("%s/%s" % (folder, label))
        results.append((len(hits), cx, hits))
    results.sort()
    for n, cx, hits in results[:12]:
        unreal.log("LOBUILD side %+d x %d: %d in the way %s" % (side, cx, n, ", ".join(hits[:8])))
