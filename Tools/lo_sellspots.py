"""LAST OUT: places where the Fence may set up in Raven's Gate (owner decision: sell points are random per server).

Each candidate must have clear ground for 2.6 m around it; the Fence faces the main road. Every server process picks
FenceSpots of them at start (ALOSellSpot::Shuffle). Added once (tag LO_SellSpots1).
"""
import unreal

TAG = "LO_SellSpots1"
WANT = 7
CANDIDATES = [(9000, 2850), (2000, -800), (3600, 800), (5300, -1300), (6500, 1500), (7400, -700), (4200, 2300),
              (2600, 3400), (6200, 3600), (800, -3800), (5800, -3700), (3200, -2000), (7600, 2400), (400, 700),
              (1200, 3700), (4800, 3800)]


def blockers(b):
    boxes = []
    for a in b.actors.get_all_level_actors():
        folder = str(a.get_folder_path())
        if folder.startswith(("Ground", "Lighting", "Backdrop", "Gameplay/Zones")) or isinstance(a, (unreal.LOScatter, unreal.LOSellSpot, unreal.LOFence, unreal.TextRenderActor, unreal.Note)):
            continue
        if not a.get_components_by_class(unreal.PrimitiveComponent):
            continue
        origin, extent = a.get_actor_bounds(False)
        if extent.z < 15 or extent.x > 8000 or extent.y > 8000 or origin.z - extent.z > 300:
            continue
        boxes.append((origin.x - extent.x, origin.x + extent.x, origin.y - extent.y, origin.y + extent.y, a.get_actor_label()))
    return boxes


def add_sell_spots(b):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    boxes = blockers(b)
    # The old fixed spot first, then a grid over the Belt and the Reach (off the main road), kept 18 m apart.
    grid = [(x, y) for x in range(-600, 9800, 400) for y in list(range(700, 4300, 400)) + list(range(-700, -4300, -400))]
    grid.sort(key=lambda p: (hash((p[0] * 7919) ^ p[1]) % 1000))
    chosen = []
    for x, y in CANDIDATES[:1] + grid:
        if any((x - cx) ** 2 + (y - cy) ** 2 < 1800 ** 2 for cx, cy in chosen):
            continue
        hit = [label for x0, x1, y0, y1, label in boxes if x0 < x + 220 and x1 > x - 220 and y0 < y + 220 and y1 > y - 220]
        # The customer side (towards the road) needs room to stand.
        side = -1 if y > 0 else 1
        hit += [label for x0, x1, y0, y1, label in boxes if x0 < x + 120 and x1 > x - 120 and min(y, y + side * 450) < y1 and max(y, y + side * 450) > y0]
        if hit:
            continue
        chosen.append((x, y))
        if len(chosen) >= WANT:
            break
    for i, (x, y) in enumerate(chosen):
        # +X of the Fence is the customer side: towards the main road (y = 0).
        spot = b.spawn(unreal.LOSellSpot, x, y, 50, -90 if y > 0 else 90, "Gameplay/SellSpots", "SellSpot_%d" % (i + 1))
        spot.set_editor_property("tags", [unreal.Name(TAG)])
        unreal.log("LOBUILD sellspot %d at %d,%d" % (i + 1, x, y))
    return True