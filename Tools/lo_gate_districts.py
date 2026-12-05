"""LAST OUT: fuller Raven's Gate. Adds districts to the existing slice map once, without regenerating it.

Spire (walk-up control tower), Underworks (three ramps, tunnels, bunker), medical post, second residential row,
generators, rail freight yard, Outer Reach positions, ambient residents and workers, and ambient sound.
"""
import math
import unreal

TAG = "LO_Districts1"
SPIRE = (6700, 3500)
FLOOR, CEILING = -600, -250
# Ramp shafts: x0, x1, y0, y1, x of the surface end
SHAFTS = [(2200, 3600, -4000, -3700, 2200), (7400, 8800, -4000, -3700, 8800), (3950, 5350, 3700, 4000, 3950)]
# Underground rooms, none overlapping
ROOMS = [(3600, 7400, -4000, -3700), (5350, 5650, -3700, -700), (4800, 6200, -700, 700), (5350, 5650, 700, 4000)]


def ramp(b, x0, y0, z0, x1, y1, z1, width, mat, folder):
    run, rise = math.hypot(x1 - x0, y1 - y0), z1 - z0
    pitch = math.atan2(rise, run)
    b.box((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2 - 10 / math.cos(pitch), math.hypot(run, rise) + 16, width, 20, mat, folder,
          yaw=math.degrees(math.atan2(y1 - y0, x1 - x0)), pitch=math.degrees(pitch))


def cut_ground(b):
    """Swaps the single ground slab for pieces that leave the three shafts open."""
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.StaticMeshActor) and a.get_actor_scale3d().x > 169 and a.get_actor_scale3d().y > 89:
            b.actors.destroy_actor(a)
            break
    else:
        raise RuntimeError("ground slab not found")
    for y0, y1 in ((-4500, -4000), (-4000, -3700), (-3700, 3700), (3700, 4000), (4000, 4500)):
        x = -7000
        for hole in sorted(s for s in SHAFTS if s[2] == y0 and s[3] == y1):
            b.box((x + hole[0]) / 2, (y0 + y1) / 2, -50, hole[0] - x, y1 - y0, 100, "Ruin", "Ground")
            x = hole[1]
        b.box((x + 10000) / 2, (y0 + y1) / 2, -50, 10000 - x, y1 - y0, 100, "Ruin", "Ground")


def underworks(b):
    f = "Underworks"
    step = 50
    cells = set()
    for x0, x1, y0, y1 in ROOMS + [s[:4] for s in SHAFTS]:
        cells.update((x, y) for x in range(x0 // step, x1 // step) for y in range(y0 // step, y1 // step))

    def walls(along_x):
        """Walls on every open/closed cell border, merged into long boxes."""
        edges = {}
        for x, y in cells:
            for side in (-1, 1):
                if ((x, y + side) if along_x else (x + side, y)) not in cells:
                    edges.setdefault(((y if along_x else x), side), []).append(x if along_x else y)
        for (line, side), spots in edges.items():
            spots.sort()
            start = last = spots[0]
            for s in spots[1:] + [None]:
                if s is not None and s == last + 1:
                    last = s
                    continue
                mid, size = (start + last + 1) / 2 * step, (last + 1 - start) * step
                at = (line + (1 if side > 0 else 0)) * step + side * 15
                if along_x:
                    b.box(mid, at, -350, size + 60, 30, 500, "Concrete", f + "/Walls")
                else:
                    b.box(at, mid, -350, 30, size, 500, "Concrete", f + "/Walls")
                start = last = s

    walls(True)
    walls(False)
    for x0, x1, y0, y1 in ROOMS:
        b.box((x0 + x1) / 2, (y0 + y1) / 2, FLOOR - 15, x1 - x0, y1 - y0, 30, "Asphalt", f + "/Floors")
        b.box((x0 + x1) / 2, (y0 + y1) / 2, CEILING + 15, x1 - x0, y1 - y0, 30, "Ruin", f + "/Ceilings")
    for x0, x1, y0, y1, top in SHAFTS:
        bottom = x1 if top == x0 else x0
        y = (y0 + y1) / 2
        ramp(b, top, y, 0, bottom, y, FLOOR, y1 - y0, "Concrete", f + "/Ramps")
        # Rails on three sides of the opening, and a sign facing people who approach it
        for side in (y0 - 20, y1 + 20):
            b.box((x0 + x1) / 2, side, 50, x1 - x0, 24, 100, "FreightOchre", f + "/Ramps")
        b.box(bottom + (20 if bottom == x1 else -20), y, 50, 24, y1 - y0 + 64, 100, "FreightOchre", f + "/Ramps")
        face = 180 if top == x0 else 0
        b.box(top, y0 - 20, 170, 16, 16, 340, "Steel", f + "/Ramps")
        b.box(top, y1 + 20, 170, 16, 16, 340, "Steel", f + "/Ramps")
        b.box(top, y, 350, 30, y1 - y0 + 80, 70, "Char", f + "/Ramps")
        b.text("UNDERWORKS", top + (-18 if face == 180 else 18), y, 332, face, 42, (120, 255, 190))

    # Cold green working lights, with two red ones near the bunker
    def lamp(x, y, red=False):
        b.box(x, y, CEILING - 8, 60, 20, 12, "GlowEmber" if red else "GlowGreen", f + "/Lights", solid=False)
        b.point(x, y, CEILING - 40, (1.0, 0.2, 0.1) if red else (0.45, 1.0, 0.7), 4200, 1100, f + "/Lights", True)
    for x in (3900, 4800, 6300, 7100):
        lamp(x, -3850)
    for y in (-3850, -2900, -2000, -1150, 1150, 1950, 2800, 3800):
        lamp(5500, y)
    for x, y in ((5000, -450), (6000, 450)):
        lamp(x, y, True)
    lamp(5500, 0)
    # Pipes and bunker furniture
    b.box(5500, -3722, -300, 3700, 26, 26, "Rust", f + "/Pipes", solid=False)
    for y0, y1 in ((-3700, -700), (700, 4000)):
        b.box(5372, (y0 + y1) / 2, -300, 26, y1 - y0, 26, "Rust", f + "/Pipes", solid=False)
        b.box(5372, (y0 + y1) / 2, -335, 16, y1 - y0, 16, "Steel", f + "/Pipes", solid=False)
    for x, y in ((5000, 500), (5000, -550), (6050, -500), (6050, 300)):
        b.box(x, y, -540, 180, 120, 120, "Steel", f + "/Bunker", yaw=x % 23)
    for x in (5200, 5800):
        for y in (-420, 420):
            b.box(x, y, -425, 60, 60, 350, "Concrete", f + "/Bunker")
    b.target("SupplyTarget_Bunker", "BunkerCache", 4920, 0, FLOOR + 50, 0, "Bunker")
    b.zone("Underworks", 5500, 0, -410, 3400, 4300, 290)


def spire(b):
    f = "Spire"
    cx, cy = SPIRE
    b.box(cx, cy, 580, 500, 500, 1160, "Concrete", f)
    for i in range(1, 4):
        b.box(cx, cy, i * 290, 520, 520, 16, "GlowBlue", f, solid=False)
    # One turn of ramps around the core: 300 up per side
    r, edge = 700, 570
    corners = [(-r, -r), (r, -r), (r, r), (-r, r), (-r, -r)]
    for i in range(4):
        (ax, ay), (bx, by) = corners[i], corners[i + 1]
        dx, dy = (bx - ax) / (2 * r), (by - ay) / (2 * r)
        ramp(b, cx + ax + dx * (r - edge), cy + ay + dy * (r - edge), i * 300, cx + bx - dx * (r - edge), cy + by - dy * (r - edge), (i + 1) * 300, 240, "Steel", f + "/Ramps")
        if i < 3:
            b.box(cx + bx, cy + by, (i + 1) * 300 - 15, 260, 260, 30, "Steel", f + "/Ramps")
            b.box(cx + bx * 1.16, cy + by * 1.16, (i + 1) * 150, 40, 40, (i + 1) * 300, "Char", f + "/Ramps")
    b.box(cx - 570, cy - r, 1185, 520, 260, 30, "Steel", f + "/Ramps")
    # Working upper level
    u = f + "/Upper"
    b.box(cx, cy, 1180, 1140, 1140, 40, "Steel", u)
    b.box(cx + 140, cy - 560, 1250, 860, 20, 100, "Blue", u)
    b.box(cx, cy + 560, 1250, 1140, 20, 100, "Blue", u)
    for sx in (-560, 560):
        b.box(cx + sx, cy, 1250, 20, 1100, 100, "Blue", u)
        for sy in (-540, 540):
            b.box(cx + (sx if sx > 0 else -540), cy + sy, 1390, 30, 30, 380, "Steel", u)
    b.box(cx, cy, 1590, 1240, 1240, 30, "Char", u)
    b.box(cx + 440, cy - 60, 1255, 90, 620, 110, "Steel", u)
    b.box(cx + 440, cy - 60, 1330, 20, 600, 60, "GlowBlue", u, solid=False)
    b.point(cx, cy, 1540, (0.65, 0.82, 1.0), 8000, 1500, u, True)
    # Mast and dishes
    b.box(cx, cy, 2250, 60, 60, 1300, "Steel", f + "/Mast")
    for z, yaw in ((1800, 20), (2150, 140), (2500, 260)):
        b.box(cx, cy, z, 420, 24, 24, "Steel", f + "/Mast", yaw=yaw)
        b.box(cx + 230 * math.cos(math.radians(yaw)), cy + 230 * math.sin(math.radians(yaw)), z, 10, 10, 10, "Steel", f + "/Mast", yaw=yaw)
        b.prop("SM_LO_Dish", cx + 230 * math.cos(math.radians(yaw)), cy + 230 * math.sin(math.radians(yaw)), z, yaw, f + "/Mast", solid=False)
    b.box(cx, cy, 2930, 60, 60, 60, "GlowEmber", f + "/Mast", shape="Sphere", solid=False)
    b.point(cx, cy, 2990, (1.0, 0.15, 0.05), 14000, 2500, f + "/Mast")
    b.text("THE SPIRE", cx - 252, cy, 400, 180, 90, (150, 200, 255))
    b.text("SPIRE  UP", 5840, 2800, 170, 180, 46, (150, 200, 255))
    b.target("SupplyTarget_Signal", "SignalRoom", cx, cy + 350, 1250, -90, "Signal")
    b.zone("Spire", cx, cy, 1900, 840, 840, 800)


def living_core(b):
    for x in (-6000, -4700, -3400):
        b.house(x, -3500, 900, 800, 560, 1)
    for x in (-5500, -4200):
        b.box(x, -2950, 55, 60, 500, 110, "Rust", "Core/Yards")
        b.point(x, -2750, 300, (1.0, 0.72, 0.4), 4500, 1100, "Core/Yards")
    # Medical post
    f = "Core/Medical"
    b.box(-4500, 3400, 210, 1100, 800, 420, "Plaster", f)
    b.box(-4500, 3400, 432, 1160, 860, 24, "FreightTeal", f)
    b.box(-4500, 2985, 110, 180, 30, 220, "Steel", f, solid=False)
    for x in (-4860, -4140):
        b.box(x, 2994, 220, 160, 12, 120, "GlowWarm", f, solid=False)
    b.box(-4500, 2990, 330, 34, 12, 110, "GlowGreen", f, solid=False)
    b.box(-4500, 2990, 330, 110, 12, 34, "GlowGreen", f, solid=False)
    b.point(-4500, 2800, 330, (0.75, 1.0, 0.9), 6000, 1100, f)
    b.text("MEDICAL POST", -4500, 2980, 410, -90, 46, (190, 255, 225))
    b.spawn(b.c["BP_MedicalPost"], -4300, 2850, 50, -90, "Gameplay", "MedicalPost")
    # Generators and the protected grid store: some of the best supplies sit here, under BLUEFOR's nose
    g = "Core/Power"
    for i, x in enumerate((-3250, -3250, -1750)):
        y = 3500 + (i % 2) * 420
        b.prop("SM_LO_Generator", x, y, 0, 180, g)
    b.box(-2960, 3200, 100, 20, 600, 200, "Steel", g)
    b.box(-2040, 3275, 100, 20, 450, 200, "Steel", g)  # the gap south of it is the way in
    b.target("SupplyTarget_Grid", "GridStore", -2300, 3190, 50, -90, "Grid")
    b.text("GRID STORE  GUARDED", -2300, 3285, 200, -90, 32, (150, 200, 255))
    # Street life: planters, benches, notice board
    for x in (-6100, -5000, -3900, -2800):
        for y in (-820, 820):
            b.prop("SM_LO_Planter", x, y, 0, 90, "Core/Street")
    for x in (-5700, -3300):
        b.prop("SM_LO_Bench", x, -900, 0, 90, "Core/Street")
    b.box(-4850, -860, 150, 260, 14, 160, "Char", "Core/Street")
    b.text("WORKERS WANTED", -4850, -850, 165, 90, 26, (255, 215, 150))


def freight_and_reach(b):
    f = "Belt/Rail"
    for y in (3300, 3400):
        b.box(1700, y, 8, 5200, 10, 12, "Steel", f, solid=False)
    for x in range(-800, 4300, 160):
        b.box(x, 3350, 3, 40, 210, 6, "Rust", f, solid=False)
    for x, mat in ((500, "FreightTeal"), (1650, None), (2800, "FreightOchre")):
        b.box(x, 3350, 70, 820, 230, 40, "Char", f)
        for dx in (-290, 290):
            b.box(x + dx, 3350, 30, 110, 190, 50, "Steel", f)
        if mat:
            b.prop("SM_LO_Container", x, 3350, 90, 0, f, paint=mat)
    b.box(4280, 3350, 60, 60, 260, 120, "FreightOchre", f)
    b.text("RAIL FREIGHT", 1100, 3220, 130, -90, 60, (255, 190, 90))
    # Truck bay and fuel racks
    for x in (2000, 2600):
        b.box(x, -3150, 120, 480, 220, 200, "Steel", "Belt/Trucks", yaw=4)
        b.box(x + 320, -3130, 85, 150, 210, 150, "Blue" if x == 2000 else "Char", "Belt/Trucks", yaw=4)

    def sandbags(x, y, yaw, folder="Reach/Positions"):
        a = math.radians(yaw)
        for i in (-0.5, 0.5):
            b.prop("SM_LO_Sandbags", x - math.sin(a) * i * 215, y + math.cos(a) * i * 215, 0, yaw + i * 8, folder, scale=(1.3, 0.85, 1.25))
    for x, y, yaw in ((6900, -900, 0), (7700, -1500, 80), (6200, 1400, 30), (8300, 900, -20), (7300, 2200, 60)):
        sandbags(x, y, yaw)
    # Abandoned army post with rare military loot
    b.box(7950, -1050, 130, 40, 700, 260, "Ruin", "Reach/Post")
    b.box(7650, -1400, 90, 560, 40, 180, "Ruin", "Reach/Post", roll=5)
    b.box(7700, -1150, 275, 620, 560, 16, "Green", "Reach/Post", roll=12)
    b.text("POST 4", 7920, -790, 190, 180, 40, (255, 120, 80))
    b.target("SupplyTarget_Post", "MilitaryPost", 7650, -1050, 50, 90, "Post")
    b.point(7650, -900, 230, (1.0, 0.35, 0.15), 2500, 800, "Reach/Post")
    # Collapsed flats and the Raider staging camp on the far edge
    for x, y, h, yaw in ((5900, -3000, 480, 8), (6500, -1700, 360, -12), (8700, 2300, 520, 20)):
        b.box(x, y, h / 2, 40, 800, h, "Ruin", "Reach/Flats", yaw=yaw, pitch=4)
        b.box(x + 260, y, h * 0.35, 560, 700, 24, "Concrete", "Reach/Flats", yaw=yaw, pitch=24)
    for x, y, yaw in ((9300, 3300, 15), (9350, 2700, -10), (8850, 3650, 60)):
        b.box(x, y, 75, 260, 220, 150, "Char", "Reach/Staging", yaw=yaw, roll=0)
        b.box(x, y, 160, 290, 250, 14, "Rust", "Reach/Staging", yaw=yaw, roll=14)
    b.box(9050, 3100, 25, 70, 70, 50, "GlowEmber", "Reach/Staging", shape="Sphere", solid=False)
    b.point(9050, 3100, 120, (1.0, 0.4, 0.12), 5000, 900, "Reach/Staging")
    b.text("STAGING", 9050, 3500, 260, 180, 60, (255, 110, 70))


def people(b):
    def person(kind, x, y, route, speed=110.0, pause=2.5, offset=0.0):
        a = b.spawn(unreal.LOAmbientNpc, x, y, 4, 0, "People", "NPC_" + kind)
        a.set_editor_property("kind", {"worker": "Worker", "guard": "Guard"}.get(kind, "Settler"))
        a.set_editor_property("route", [unreal.Vector(px - x, py - y, 0) for px, py in route])
        a.set_editor_property("speed", speed)
        a.set_editor_property("pause_seconds", pause)
        a.set_editor_property("time_offset", offset)

    person("settler", -6300, -560, [(-1800, -560), (-1800, -700), (-6300, -700)], 120)
    person("settler2", -1800, 540, [(-6200, 540), (-6200, 700), (-1800, 700)], 105, 3, 20)
    person("settler", -5100, 1150, [(-4450, 1300), (-3700, 1250), (-3500, 950), (-4900, 900)], 85, 5, 7)
    person("settler2", -3600, 1200, [(-4700, 1250), (-5200, 1000), (-4000, 900)], 80, 6, 33)
    person("settler", -5600, -2625, [(-4350, -2625), (-4350, -1200), (-5600, -1200)], 100, 4, 11)
    person("settler2", -3000, -2650, [(-3000, -1300), (-4300, -1200), (-4300, -2700)], 95, 3, 45)
    person("worker", -3000, 3050, [(-3500, 3050), (-3500, 4150), (-3000, 4150)], 110, 6, 3)
    person("worker", -1500, 3100, [(-1500, 4100), (-1950, 4100), (-1500, 3900)], 100, 7, 15)
    person("worker", -2400, 900, [(-2400, 1900), (-1900, 1950), (-1900, 3000), (-1900, 1200)], 130, 3, 27)
    person("worker", -5300, 2700, [(-3700, 2700), (-3500, 1950), (-5300, 2000)], 115, 4, 52)
    person("guard", -1350, -900, [(-1350, -3600), (-1250, -3600), (-1250, -900)], 100, 5, 0)
    person("guard", -1350, 900, [(-1350, 3700), (-1250, 3700), (-1250, 900)], 100, 5, 30)


def sound(b, sounds):
    def place(name, x, y, z, inner, falloff, volume):
        a = b.spawn(unreal.AmbientSound, x, y, z, 0, "Sound", "Amb_" + name)
        c = a.get_editor_property("audio_component")
        c.set_editor_property("sound", sounds[name])
        c.set_editor_property("volume_multiplier", volume)
        s = unreal.SoundAttenuationSettings()
        s.set_editor_property("attenuation_shape_extents", unreal.Vector(inner, 0, 0))
        s.set_editor_property("falloff_distance", falloff)
        c.set_editor_property("override_attenuation", True)
        c.set_editor_property("attenuation_overrides", s)
    place("S_LO_Generator", -3250, 3700, 100, 250, 1700, 0.5)
    place("S_LO_Generator", -1750, 3500, 100, 250, 1400, 0.4)
    place("S_LO_Wind", 7300, 0, 400, 2600, 2600, 0.45)
    place("S_LO_Wind", 2500, 0, 400, 1500, 2500, 0.22)
    place("S_LO_Wind", SPIRE[0], SPIRE[1], 1700, 500, 900, 0.6)
    place("S_LO_Spire", SPIRE[0], SPIRE[1], 1300, 350, 700, 0.55)
    # Kept tight so the tunnels are not heard on the surface
    for x, y in ((3900, -3850), (5500, -3850), (7100, -3850), (5500, -2300), (5500, 0), (5500, 1700), (5500, 3400)):
        place("S_LO_Underworks", x, y, -560, 150, 750, 0.5)
    for x, y in ((2700, -420), (5200, 500), (7200, 1300), (9050, 3100)):
        place("S_LO_Fire", x, y, 90, 120, 900, 0.5)


def clutter(b):
    """Cover and life between the landmarks. Everything stays off the marked walking routes."""
    for x, y, yaw, paint in ((-600, 1500, 20, "FreightTeal"), (-560, 1580, 0, "Rust"), (2950, -2350, 0, "FreightOchre"), (2960, -2430, 40, "FreightOchre"), (2900, -2900, 10, "Rust"),
                             (3700, 2850, 0, "FreightTeal"), (-3150, -2300, 0, "FreightTeal"), (-1500, -1850, 0, "Blue")):
        b.prop("SM_LO_Barrel", x, y, 0, yaw, "Clutter", paint=paint)
    for x, y, z, yaw in ((-620, 2100, 0, 10), (-520, 2100, 0, -8), (-570, 2105, 73, 25), (3650, 2700, 0, 5), (-5200, 1900, 0, 14), (-3300, 1900, 0, 70), (-1500, -2050, 0, 0)):
        b.prop("SM_LO_Crate", x, y, z, yaw, "Clutter")
    for x, y, yaw in ((-700, -1500, 30), (3000, 620, 75), (4300, -700, 15), (5050, -1250, 100)):
        b.prop("SM_LO_Barrier", x, y, 0, yaw, "Clutter")
    for x, y in ((4100, 700), (-400, 2550), (6000, 900)):
        b.prop("SM_LO_Tires", x, y, 0, x % 60, "Clutter")


def build(b, sounds):
    """b is a MapBuilder with the slice map loaded. Returns False when the map already has the districts."""
    existing = b.actors.get_all_level_actors()
    if any(a.actor_has_tag(TAG) for a in existing):
        return False

    def target(label, objective, x, y, z, yaw, tag):
        a = b.spawn(b.c["BP_SupplyTarget"], x, y, z, yaw, "Gameplay", label)
        a.set_editor_property("objective_id", objective)
        a.set_editor_property("tags", [tag])

    def zone(zone_id, x, y, z, ex, ey, ez):
        v = b.spawn(unreal.LOZoneVolume, x, y, z, 0, "Gameplay/Zones", "Zone_" + zone_id)
        v.set_editor_property("zone_id", zone_id)
        v.set_editor_property("priority", 10)
        v.set_editor_property("tags", [TAG])
        v.get_editor_property("box").set_box_extent(unreal.Vector(ex, ey, ez))

    b.target, b.zone = target, zone
    cut_ground(b)
    underworks(b)
    spire(b)
    living_core(b)
    freight_and_reach(b)
    people(b)
    sound(b, sounds)
    clutter(b)
    b.dress(-7000, 10000, -4500, 4500, 1300, 90, [(s[0] - 40, s[1] + 40, s[2] - 60, s[3] + 60) for s in SHAFTS])
    return True
