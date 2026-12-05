"""LAST OUT: the road out of Raven's Gate, and the BLUEFOR checkpoint kit models.

The east city wall (x = 10000) gets a gate at y -700..700. Past it runs a four-lane highway east over the open
ground to the state line at x = 15600, where an ALOExitLine ends the visit (Raiders extract, Settlers get the
travel map). A checkpoint gantry stands over the road at x 11400, the natural place for officers to set up.
Added once (tag LO_Exits1). All shapes are our own.
"""
import unreal

from lo_model import Model, wanted

TAG = "LO_Exits1"
F = "Exits/East"
GATE = 700          # half width of the gap in the wall
ROAD0, ROAD1 = 9400, 17000
LINE_X = 15600


def models(mats):
    if wanted("SM_LO_Roadblock"):
        m = Model()  # Police barrier, 4 m along Y, centred (pivot at the middle, ground at z -55)
        for y in (-170, 170):
            m.box(0, y, -20, 60, 14, 70, "Steel", bevel=1).box(0, y, -52, 90, 30, 6, "Char")
        for i in range(10):
            y = -180 + i * 40
            m.box(0, y, 20, 12, 40, 34, "Blue" if i % 2 else "CleanWhite", bevel=0.5)
        m.box(0, 0, 41, 14, 404, 6, "Steel", bevel=0.5)
        for y in (-160, 160):
            m.box(0, y, 50, 10, 10, 10, "GlowBlue", bevel=0).box(0, y, 46, 12, 12, 2, "Char", bevel=0)
        m.box(7.5, 0, 20, 1, 120, 14, "CleanWhite", bevel=0).box(8, -30, 20, 0.6, 44, 6, "Blue", bevel=0)
        m.save("SM_LO_Roadblock", mats, False)

    if wanted("SM_LO_SpikeStrip"):
        m = Model()  # Folding spike strip, 4 m along Y, flat on the ground (pivot at ground level)
        for i in range(16):
            y = -187.5 + i * 25
            m.box(0, y, 1.5, 26, 22, 3, "Char", bevel=0.4, yaw=12 if i % 2 else -12)
            for x in (-8, 0, 8):
                m.cyl(x, y, 6.5, 2.2, 7, "Steel", seg=4, top=0.2)  # spike: a four-sided point
        m.box(0, -196, 2, 10, 10, 4, "CarRed", bevel=0.5).box(0, 196, 2, 10, 10, 4, "CarRed", bevel=0.5)
        m.save("SM_LO_SpikeStrip", mats, False)

    if wanted("SM_LO_CashPile"):
        m = Model()  # Sale payout: banded note bricks in a loose pile, 60 x 50, ground at z -12.5
        bricks = ((-16, -12, 0, 8), (16, -12, 0, -6), (-16, 12, 0, 4), (16, 12, 0, -10), (0, 0, 1, 31), (-4, -14, 1, -20), (6, 13, 1, 14), (2, 1, 2, -3))
        for x, y, layer, yaw in bricks:
            z = -12.5 + 4 + layer * 8
            m.box(x, y, z, 28, 15, 8, "Green", bevel=0.6, yaw=yaw)
            m.box(x, y, z, 6, 15.4, 8.4, "CleanWhite", bevel=0.2, yaw=yaw)  # paper band
        m.save("SM_LO_CashPile", mats, False)


def clear_road(b):
    """Trees, rocks and rubble scattered over the open ground must not stand on the road (tag LO_Exits2)."""
    actors = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag("LO_Exits2") for a in actors):
        return False
    removed = 0
    for a in actors:
        if not isinstance(a, unreal.LOScatter):
            continue
        origin = a.get_actor_transform()
        kept = []
        for t in a.get_editor_property("items"):
            p = origin.transform_location(t.translation)
            if ROAD0 - 200 < p.x < ROAD1 + 400 and abs(p.y) < GATE + 450:
                removed += 1
            else:
                kept.append(t)
        a.set_editor_property("items", kept)
    marker = b.spawn(unreal.Note, ROAD0, 0, 50, 0, F, "RoadCleared")
    marker.set_editor_property("tags", [unreal.Name("LO_Exits2")])
    unreal.log("LOBUILD exits: %d scattered pieces taken off the road" % removed)
    return True


def add_exits(b):
    cleared = clear_road(b)
    actors = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in actors):
        return cleared
    # Cut the gate: the east wall is one long block (x 10000, 60 thick, y -4500..4500, 500 tall).
    for a in actors:
        p = a.get_actor_location()
        s = a.get_actor_scale3d()
        if isinstance(a, unreal.StaticMeshActor) and abs(p.x - 10000) < 3 and abs(p.y) < 3 and abs(s.y - 90) < 0.1 and abs(s.x - 0.6) < 0.1:
            b.actors.destroy_actor(a)
    for y0, y1 in ((-4500, -GATE), (GATE, 4500)):
        b.box(10000, (y0 + y1) / 2, 250, 60, y1 - y0, 500, "Concrete", F)
    # Gate posts with a lit header and the city name on the inside.
    for y in (-GATE - 40, GATE + 40):
        b.box(10000, y, 300, 120, 80, 600, "Concrete", F)
        b.box(9938, y, 300, 4, 82, 600, "Paint", F, solid=False)
    b.box(10000, 0, 640, 140, 2 * GATE + 160, 80, "Concrete", F)
    b.box(9928, 0, 640, 4, 2 * GATE, 20, "GlowGreen", F, solid=False)
    b.text("THE ROAD OUT", 9925, 0, 590, 180, 70, (140, 255, 170), F + "/Signs")
    b.text("STATE HIGHWAY 1", 10075, 0, 590, 0, 60, (255, 255, 255), F + "/Signs")

    # Four-lane highway: asphalt, kerbs, double yellow centre line, dashed lane lines.
    length = ROAD1 - ROAD0
    mid = (ROAD0 + ROAD1) / 2
    b.box(mid, 0, 1, length, 2 * GATE - 40, 2, "Asphalt", F)
    for side in (-1, 1):
        b.box(mid, side * (GATE - 30), 6, length, 40, 12, "Concrete", F)
        b.box(mid, side * 8, 2.2, length, 6, 0.5, "GlowGold", F, solid=False)
        for x in range(ROAD0 + 200, ROAD1, 600):
            b.box(x, side * 330, 2.2, 300, 10, 0.5, "CleanWhite", F, solid=False)
    # Guard rails outside the gate, with posts.
    for side in (-1, 1):
        b.box((10100 + ROAD1) / 2, side * (GATE - 10), 70, ROAD1 - 10100, 8, 30, "Steel", F)
        for x in range(10300, ROAD1, 500):
            b.box(x, side * (GATE - 10), 40, 12, 12, 80, "Steel", F)

    # Checkpoint gantry over the road: two legs, a lit beam, a guard hut and sandbags.
    gx = 11400
    for y in (-GATE - 60, GATE + 60):
        b.box(gx, y, 330, 60, 60, 660, "Steel", F)
    b.box(gx, 0, 640, 80, 2 * GATE + 200, 60, "Blue", F)
    b.box(gx - 42, 0, 640, 4, 2 * GATE, 14, "GlowBlue", F, solid=False)
    b.box(gx + 42, 0, 640, 4, 2 * GATE, 14, "GlowBlue", F, solid=False)
    b.text("BLUEFOR CHECKPOINT", gx - 45, 0, 590, 180, 48, (200, 225, 255), F + "/Signs")
    b.box(gx + 150, GATE + 260, 150, 260, 220, 300, "Blue", F)
    b.box(gx + 150, GATE + 260, 312, 300, 260, 24, "CarWhite", F)
    b.box(gx + 18, GATE + 260, 170, 4, 160, 90, "Glass", F, solid=False)
    for x in (gx - 250, gx + 450):
        b.prop("SM_LO_Sandbags", x, -GATE - 180, 0, 0, F)
    for x in (gx - 60, gx + 60):
        b.point(x, 0, 560, (0.55, 0.75, 1.0), 2600, 1400, F)

    # The state line: a dark band across the road, a green gantry and the exit itself.
    b.box(LINE_X, 0, 2.5, 240, 2 * GATE - 40, 1, "Char", F, solid=False)
    for y in (-GATE - 60, GATE + 60):
        b.box(LINE_X, y, 330, 50, 50, 660, "Steel", F)
    b.box(LINE_X, 0, 640, 60, 2 * GATE + 200, 50, "Green", F)
    b.box(LINE_X - 32, 0, 640, 4, 2 * GATE, 12, "GlowGreen", F, solid=False)
    b.text("STATE LINE  -  YOU ARE LEAVING RAVEN'S GATE", LINE_X - 35, 0, 595, 180, 40, (150, 255, 170), F + "/Signs")
    b.point(LINE_X - 100, 0, 560, (0.5, 1.0, 0.6), 2600, 1400, F)
    line = b.spawn(unreal.LOExitLine, LINE_X, 0, 300, 0, "Gameplay", "ExitLine_East")
    line.set_editor_property("tags", [unreal.Name(TAG)])
    # End of the road: earth bank so nobody drives off into the backdrop.
    b.box(ROAD1 + 150, 0, 100, 300, 2 * GATE + 400, 200, "Dirt", F)
    # Road signs on the way out.
    b.text("EXIT  ->", 9700, -GATE + 60, 260, 180, 40, (140, 255, 170), F + "/Signs")
    return True


# The coast road (x = -8150, 620 wide) runs the length of Raven's Bay. Both its ends get a gate in the bay edge
# wall (y = +-4500) and carry on out of the city to a state line, so the east checkpoint is not the only way out.
COAST_X = -8150
COAST_HALF = 330      # half width of the gap in the bay edge wall
COAST_END = 10600     # road end, |y|
COAST_LINE = 8800     # state line, |y|
TAG3 = "LO_Exits3"
FC = "Exits/Coast"


def clear_coast(b):
    removed = 0
    for a in list(b.actors.get_all_level_actors()):
        if not isinstance(a, unreal.LOScatter):
            continue
        origin = a.get_actor_transform()
        kept = []
        for t in a.get_editor_property("items"):
            p = origin.transform_location(t.translation)
            if abs(p.x - COAST_X) < COAST_HALF + 500 and 4300 < abs(p.y) < COAST_END + 500:
                removed += 1
            else:
                kept.append(t)
        a.set_editor_property("items", kept)
    unreal.log("LOBUILD exits: %d scattered pieces taken off the coast roads" % removed)


def add_coast_exits(b):
    """North and south: the coast road leaves the city at both ends of the bay (tag LO_Exits3)."""
    actors = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG3) for a in actors):
        return False
    clear_coast(b)
    # Take out the bay edge walls and the invisible blockers along them; put them back with a gap for the road.
    for a in actors:
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        p, folder = a.get_actor_location(), str(a.get_folder_path())
        if folder == "Bay/Edges" and abs(p.x - COAST_X) < 3 and abs(abs(p.y) - 4500) < 3:
            b.actors.destroy_actor(a)
        elif folder == "Bay/Blockers" and abs(p.x + 8700) < 3 and abs(abs(p.y) - 4480) < 3:
            b.actors.destroy_actor(a)
    g0, g1 = COAST_X - COAST_HALF, COAST_X + COAST_HALF
    for s in (-1, 1):
        name = "NORTH" if s > 0 else "SOUTH"
        route = "COAST ROUTE 9 NORTH" if s > 0 else "COAST ROUTE 9 SOUTH"
        # Wall either side of the gap (the old wall ran x -9300..-7000), and the beach blocker up to the gap.
        for x0, x1 in ((-9300, g0 - 40), (g1 + 40, -7000)):
            b.box((x0 + x1) / 2, s * 4500, 250, x1 - x0, 60, 500, "HotelCream", FC)
        a = b.box((-10400 + g0 - 40) / 2, s * 4480, 400, g0 - 40 + 10400, 40, 1000, "Concrete", "Bay/Blockers")
        a.static_mesh_component.set_visibility(False)
        a.static_mesh_component.set_cast_shadow(False)
        a.static_mesh_component.set_collision_profile_name("InvisibleWall")
        # Gate posts, a lit header and the names.
        for x in (g0 - 40, g1 + 40):
            b.box(x, s * 4500, 300, 80, 120, 600, "HotelCream", FC)
            b.box(x, s * 4500, 604, 90, 130, 8, "White", FC)
        b.box(COAST_X, s * 4500, 640, 2 * COAST_HALF + 160, 140, 80, "HotelCream", FC)
        b.box(COAST_X, s * (4500 - 72), 640, 2 * COAST_HALF, 4, 20, "GlowGreen", FC, solid=False)
        b.text("THE ROAD OUT  " + name, COAST_X, s * (4500 - 75), 590, -90 * s, 46, (140, 255, 170), FC + "/Signs")
        b.text(route, COAST_X, s * (4500 + 75), 590, 90 * s, 46, (255, 255, 255), FC + "/Signs")

        # The road: asphalt, kerbs, centre line, dashes, guard rails, out to an earth bank.
        y0, y1 = s * 4440, s * COAST_END
        mid, length = (y0 + y1) / 2, abs(y1 - y0)
        b.box(COAST_X, mid, 1, 2 * COAST_HALF - 40, length, 2, "Asphalt", FC)
        for side in (-1, 1):
            b.box(COAST_X + side * (COAST_HALF - 30), mid, 6, 40, length, 12, "Concrete", FC)
            b.box(COAST_X + side * (COAST_HALF + 20), s * (4600 + COAST_END) / 2, 70, 8, COAST_END - 4600, 30, "Steel", FC)
            for y in range(4800, COAST_END, 500):
                b.box(COAST_X + side * (COAST_HALF + 20), s * y, 40, 12, 12, 80, "Steel", FC)
        b.box(COAST_X - 8, mid, 2.2, 6, length, 0.5, "GlowGold", FC, solid=False)
        b.box(COAST_X + 8, mid, 2.2, 6, length, 0.5, "GlowGold", FC, solid=False)
        for y in range(4700, COAST_END, 600):
            for side in (-1, 1):
                b.box(COAST_X + side * 150, s * y, 2.2, 10, 300, 0.5, "CleanWhite", FC, solid=False)

        # A checkpoint gantry part way out, with a guard hut on the land side.
        gy = s * 6200
        for x in (g0 - 60, g1 + 60):
            b.box(x, gy, 330, 50, 50, 660, "Steel", FC)
        b.box(COAST_X, gy, 640, 2 * COAST_HALF + 200, 70, 50, "Blue", FC)
        b.box(COAST_X, gy - s * 37, 640, 2 * COAST_HALF, 4, 12, "GlowBlue", FC, solid=False)
        b.text("BLUEFOR CHECKPOINT", COAST_X, gy - s * 40, 595, -90 * s, 36, (200, 225, 255), FC + "/Signs")
        b.box(g1 + 300, gy + s * 150, 150, 220, 260, 300, "Blue", FC)
        b.box(g1 + 300, gy + s * 150, 312, 260, 300, 24, "CarWhite", FC)
        b.box(g1 + 188, gy + s * 150, 170, 4, 160, 90, "Glass", FC, solid=False)
        b.prop("SM_LO_Sandbags", g0 - 220, gy - s * 300, 0, 90, FC)
        b.point(COAST_X, gy - s * 60, 560, (0.55, 0.75, 1.0), 2600, 1400, FC)

        # The state line.
        ly = s * COAST_LINE
        b.box(COAST_X, ly, 2.5, 2 * COAST_HALF - 40, 240, 1, "Char", FC, solid=False)
        for x in (g0 - 60, g1 + 60):
            b.box(x, ly, 330, 50, 50, 660, "Steel", FC)
        b.box(COAST_X, ly, 640, 2 * COAST_HALF + 200, 60, 50, "Green", FC)
        b.box(COAST_X, ly - s * 32, 640, 2 * COAST_HALF, 4, 12, "GlowGreen", FC, solid=False)
        b.text("STATE LINE", COAST_X, ly - s * 35, 595, -90 * s, 40, (150, 255, 170), FC + "/Signs")
        b.point(COAST_X, ly - s * 100, 560, (0.5, 1.0, 0.6), 2600, 1400, FC)
        line = b.spawn(unreal.LOExitLine, COAST_X, ly, 300, 90, "Gameplay", "ExitLine_" + name.title())
        line.set_editor_property("tags", [unreal.Name(TAG3)])
        b.box(COAST_X, s * (COAST_END + 150), 100, 2 * COAST_HALF + 400, 300, 200, "Dirt", FC)
    return True
