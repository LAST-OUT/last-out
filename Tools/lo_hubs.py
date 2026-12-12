"""LAST OUT: the spawn area's systems spread over the whole Raven's Gate map (owner, 2026-12-05).

Runs after lo_loot_spots in build_content.py and only adds (tag LO_Hubs1, folder Gameplay/Hubs). Before this the old
slice was the only place with traders and terminals, and the islands had no zones at all (so PvP everywhere and no
district names). This pass adds:

    Zones       a named zone for every island district (rows from zones() below, merged into DT_Zones by build_content).
    Hubs        FOB Bravo (west island) and Civic Square (the police and clinic block on the east island) become full
                safe hubs like the Living Core: market terminal, outfitter, medical post, ATM, travel terminal, BLUEFOR
                duty terminal, and Settler and BLUEFOR starts (players now spawn at any of the three hubs).
    Fences      a sell spot in each contested district.
    People      ambient settlers, workers and guards walking each hub and district.
    Guards      armed guards (ALOGuard) at the bunker vault rooms and round the Command Key outpost (2026-12-06), and
                the data center and bunker vault marked as major targets whose alarm the whole server hears.

Every interactable is put where the ground in front of it is clear (AGENTS.md); a spot that is blocked moves to the
nearest clear one around it.
"""
import math

import unreal

from lo_materials import log
import lo_islands as isl

TAG = "LO_Hubs3"
OLD_TAGS = ("LO_Hubs1", "LO_Hubs2")
F = "Gameplay/Hubs"
FE = "Exits/Islands"
# Exits, from the owner's layout (2026-12-05): two fixed ones always open, and four random ones of which each
# server opens 1 or 2 when it starts (ALOExitLine::bRandom). Every other exit line on the map goes: the old
# slice's East line (inner city now) and its coast lines; their state-line signs become checkpoint signs.
# (tag, shown name, x, y, yaw pointing out, random, on land) -- on land: snap inside the island outline.
RUN_IN = 1800
EXITS = [
    ("WestGate", "West Gate", -124000, 28000, 180, False, isl.WEST),
    ("EastCoast", "East Coast", 58000, 10500, 0, False, isl.EAST),
    ("NorthWoods", "North Woods", -64000, -36000, -45, True, isl.WEST),
    ("HeliExfil", "Heli Exfil", 53500, -43500, -90, True, None),     # on the Research helipad
    ("BoatExfil", "Boat Exfil", -47000, 23400, 90, True, None),      # west pier tip, Command Key
    ("ConvoyExfil", "Convoy Exfil", 45000, 47500, 90, True, isl.EAST),
]
Z = isl.TOP

FOB_X, FOB_Y = -92500, 0             # FOB Bravo compound centre (lo_islands.add_fob)
FOB = (FOB_X - 11000, FOB_X + 11000, -13000, 13000)
CIVIC = (32600, 38800, -8200, 8200)  # police (35500, -6000) and clinic (35500, 6000), fronts to the west
POLICE, CLINIC = (35500, -6000), (35500, 6000)


def zones(core, belt, reach):
    """DT_Zones rows for the islands (build_content merges these)."""
    return [
        dict(core, Name="FOBBravo", DisplayName="FOB Bravo", bAllowMaskUp=False),  # inside the safe-area wall
        dict(core, Name="CivicSquare", DisplayName="Civic Square"),
        dict(belt, Name="AdminQuarter", DisplayName="The Admin Quarter"),
        dict(reach, Name="Slums", DisplayName="The Slums"),
        dict(reach, Name="ResearchPark", DisplayName="Research Park"),
        dict(belt, Name="HarbourLogistics", DisplayName="Harbour Logistics"),
        dict(reach, Name="CommandKey", DisplayName="Command Key"),
        dict(belt, Name="Wilds", DisplayName="The Wilds"),
    ]


# (zone, x0, x1, y0, y1, priority). Higher priority wins where boxes overlap; the old slice (x -14000..18000,
# |y| < 11500) keeps its own volumes, so nothing here reaches into it.
VOLUMES = [
    ("Wilds", isl.WEST[0], isl.WEST[1], isl.WEST[2], isl.WEST[3], 1),
    ("FOBBravo",) + FOB + (5,),
    ("CommandKey", isl.FORT[0], isl.FORT[1], isl.FORT[2], isl.FORT[3], 1),
    ("ResearchPark", isl.EAST[0], isl.EAST[1], isl.EAST[2], -11600, 1),
    ("HarbourLogistics", isl.EAST[0], isl.EAST[1], 11600, isl.EAST[3], 1),
    ("Slums", 18000, isl.EAST[1], -11600, 11600, 1),
    ("AdminQuarter", 18000, 32000, -10000, 10000, 2),
    ("CivicSquare",) + CIVIC + (5,),
]


class Clear:
    """Blocking footprints at walking height, from the level's static meshes, to keep interactables' fronts open."""

    def __init__(self, b):
        self.boxes = []
        for a in b.actors.get_all_level_actors():
            if not isinstance(a, (unreal.StaticMeshActor, unreal.LOInteractableActor)):
                continue
            origin, ext = a.get_actor_bounds(False)
            if ext.z < 15 or origin.z + ext.z < Z + 40 or origin.z - ext.z > Z + 220 or max(ext.x, ext.y) > 12000:
                continue  # ground plates, roofs, and whole-island pieces
            self.boxes.append((origin.x - ext.x, origin.x + ext.x, origin.y - ext.y, origin.y + ext.y))

    def free(self, x, y, yaw, front=420, half=150):
        """True when the spot and the ground in front of it (+X of yaw) are open."""
        fx, fy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        pts = [(x + fx * d, y + fy * d) for d in range(0, front + 1, 70)]
        for x0, x1, y0, y1 in self.boxes:
            for px, py in pts:
                if x0 - half < px < x1 + half and y0 - half < py < y1 + half:
                    return False
        return True

    def near(self, x, y, yaw, front=420, inside=None, reach=2400):
        """The spot, or the nearest open one in rings around it (and inside(x, y), when given)."""
        ok = lambda px, py: (inside is None or inside(px, py)) and self.free(px, py, yaw, front)
        if ok(x, y):
            return x, y
        for r in range(200, reach + 1, 200):
            for k in range(16):
                a = 2 * math.pi * k / 16
                px, py = x + r * math.cos(a), y + r * math.sin(a)
                if ok(px, py):
                    return px, py
        return None

    def take(self, x, y, r=200):
        self.boxes.append((x - r, x + r, y - r, y + r))


def station(b, clear, cls, label, x, y, yaw, z=50, art=None, scale=None, extra=None):
    spot = clear.near(x, y, yaw)
    if not spot:
        log("hubs: no clear ground for {} near {:.0f},{:.0f}".format(label, x, y))
        return None
    a = b.spawn(cls, spot[0], spot[1], Z + z, yaw, F, label)
    a.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(label)])
    if scale:
        a.set_actor_scale3d(unreal.Vector(*scale))
    if art:
        a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + art))
    for k, v in (extra or {}).items():
        a.set_editor_property(k, v)
    clear.take(spot[0], spot[1])
    return a


def atm(b, clear, label, x, y, yaw):
    return station(b, clear, unreal.LOMoneyTerminal, label, x, y, yaw, z=95, art="SM_LO_Atm", scale=(0.64, 0.84, 1.9), extra={"bank": False})


def starts(b, clear, tag, x, y, n):
    placed = 0
    for i in range(n * 3):
        if placed >= n:
            break
        px, py = x + (i % 3) * 260, y + (i // 3) * 260
        if clear.free(px, py, 0, 0, 80):
            s = b.spawn(unreal.PlayerStart, px, py, Z + 110, 0, F + "/Starts", "Start{}_{}".format(tag, placed))
            s.set_editor_property("player_start_tag", tag)
            # HubStart: scripted tests skip these and start at the Living Core (ALOGameMode::ChoosePlayerStart).
            s.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("HubStart")])
            placed += 1
    return placed


def person(b, kind, x, y, route, speed=110.0, pause=3.0, offset=0.0):
    a = b.spawn(unreal.LOAmbientNpc, x, y, Z + 4, 0, "People/Hubs", "NPC_" + kind)
    a.set_editor_property("kind", kind)
    a.set_editor_property("route", [unreal.Vector(px - x, py - y, 0) for px, py in route])
    a.set_editor_property("speed", speed)
    a.set_editor_property("pause_seconds", pause)
    a.set_editor_property("time_offset", offset)
    a.set_editor_property("tags", [unreal.Name(TAG)])


def loop(b, kind, x0, y0, x1, y1, n, speed=110.0):
    """n people walking a rectangle, spread out along it."""
    route = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    for i in range(n):
        person(b, kind, x0, y0, route[1:] + route[:1], speed + (i % 3) * 10, 2.0 + i % 4, i * 17.0)


def move_exits(b, clear):
    """Every older exit line off, the owner's six on. Returns how many new lines went in."""
    for a in b.actors.get_all_level_actors():
        if isinstance(a, (unreal.LOExitLine, unreal.LOExtractionPoint)):
            # The old slice's extraction truck goes too (owner: "Remove it"); its truck shape stays as scenery.
            b.actors.destroy_actor(a)
        elif isinstance(a, unreal.TextRenderActor) and str(a.text_render.get_editor_property("text")) in ("THE ROAD OUT", "EXTRACTION AHEAD") \
                and abs(a.get_actor_location().y) < 1000 and 5000 < a.get_actor_location().x < 9000:
            b.actors.destroy_actor(a)
        elif isinstance(a, unreal.TextRenderActor) and str(a.get_folder_path()).startswith("Exits/") \
                and not str(a.get_folder_path()).startswith(FE) and "STATE LINE" in str(a.text_render.get_editor_property("text")):
            a.text_render.set_text("CHECKPOINT")
    placed = 0
    for tag, name, x, y, yaw, random_exit, land in EXITS:
        r = math.radians(yaw)
        # Fixed exits: clear ground from RUN_IN cm inland up to the line, so a car can drive over it (the test
        # does). Random ones (helipad, pier tip) only need the spot itself clear.
        run = 0 if random_exit else RUN_IN
        inside = (lambda px, py, o=land: isl.in_octo(px + run * math.cos(r), py + run * math.sin(r), o, 1200)) if land else None
        spot = clear.near(x - run * math.cos(r), y - run * math.sin(r), yaw, front=run + 300, inside=inside, reach=8000)
        if not spot:
            log("hubs: no clear ground for exit {} near {:.0f},{:.0f}".format(name, x, y))
            continue
        x, y = spot[0] + run * math.cos(r), spot[1] + run * math.sin(r)
        folder = FE + "/" + tag
        ax, ay = -math.sin(r), math.cos(r)  # across the line
        b.box(x, y, Z + 2.5, 240, 1500, 1, "Char", folder, yaw=yaw, solid=False)
        for s in (-1, 1):
            b.box(x + s * 780 * ax, y + s * 780 * ay, Z + 330, 50, 50, 660, "Steel", folder)
        b.box(x, y, Z + 640, 60, 1700, 50, "Green" if not random_exit else "GlowGreen", folder, yaw=yaw)
        # The sign faces the way in, so a player walking out reads it.
        b.text("EXIT  -  " + name.upper(), x - 35 * math.cos(r), y - 35 * math.sin(r), Z + 595, yaw + 180, 80, (150, 255, 170), folder)
        b.point(x - 100 * math.cos(r), y - 100 * math.sin(r), Z + 560, (0.5, 1.0, 0.6), 2600, 1400, folder)
        art = "Exit_" + tag
        for a in b.actors.get_all_level_actors():
            if str(a.get_folder_path()) == folder:
                a.tags = list(a.tags) + [unreal.Name(TAG), unreal.Name(art)]
        line = b.spawn(unreal.LOExitLine, x, y, Z + 300, yaw, "Gameplay", "ExitLine_" + tag)
        line.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("ExitLine_" + tag)])
        line.set_editor_property("exit_name", name)
        line.set_editor_property("random", random_exit)
        line.set_editor_property("art_tag", art)
        clear.take(x, y, 900)
        log("hubs: exit {} at {:.0f},{:.0f}{}".format(name, x, y, " (random)" if random_exit else ""))
        placed += 1
    return placed


# Guards (ALOGuard): label, post name, x, y, z, yaw, beat (world points after the spot itself), vault post, loot row.
# Command Key is the walled fortress (lo_islands.FORT: centre -38000, 3000; gates at y -13200 and 19200; the cross
# roads are kept clear, the HESCO lines cross the east-west road at x -42200 and -33800). The bunker floor is z -600:
# corridor along y -540..85, the strongroom at x -43140 and the vault at x -41420, loot along y 6450.
FORT_POST, BUNKER_POST, VAULT_POST = "Command Key outpost", "Command Key bunker", "Bunker vault"
GUARDS = (
    ("Guard_GateN1", FORT_POST, -38450, -12300, 100, -90, (), False, "GuardOutpost"),
    ("Guard_GateN2", FORT_POST, -37550, -12300, 100, -90, (), False, "GuardOutpost"),
    ("Guard_GateS1", FORT_POST, -38450, 18300, 100, 90, (), False, "GuardOutpost"),
    ("Guard_GateS2", FORT_POST, -37550, 18300, 100, 90, (), False, "GuardOutpost"),
    ("Guard_RoadW", FORT_POST, -47000, 3000, 100, 0, ((-43000, 3000),), False, "GuardOutpost"),
    ("Guard_RoadE", FORT_POST, -29500, 3000, 100, 180, ((-33200, 3000),), False, "GuardOutpost"),
    ("Guard_RoadN", FORT_POST, -38000, -10500, 100, 90, ((-38000, -3000),), False, "GuardOutpost"),
    ("Guard_Helipad", FORT_POST, -38000, 16000, 100, -90, ((-38000, 10500),), False, "GuardOutpost"),
    ("Guard_BunkerHall", BUNKER_POST, -46000, -120, -500, 0, ((-41900, -120),), False, "GuardOutpost"),
    ("Guard_Strongroom", BUNKER_POST, -43140, 1300, -500, 90, ((-43140, 5600),), False, "GuardVault"),
    ("Guard_Vault1", VAULT_POST, -41420, 1300, -500, 90, ((-41420, 5600),), True, "GuardVault"),
    ("Guard_Vault2", VAULT_POST, -40900, 5800, -500, 180, (), True, "GuardVault"),
)
# Targets whose alarm every player hears: the data center racks and the bunker vault (lo_islands labels).
MAJOR_PREFIXES = ("DataServer", "BunkerGold")


def guards(b):
    n = 0
    if not hasattr(unreal, "LOGuard"):
        log("hubs: no LOGuard class in this editor build, guards skipped")
        return 0, 0
    for label, post, x, y, z, yaw, beat, vault, loot in GUARDS:
        g = b.spawn(unreal.LOGuard, x, y, z, yaw, F + "/Guards", label)
        g.set_editor_property("post", unreal.Text(post))
        c, s = math.cos(math.radians(-yaw)), math.sin(math.radians(-yaw))
        # The beat is stored relative to the guard: turn world offsets into its own frame.
        g.set_editor_property("route", [unreal.Vector((px - x) * c - (py - y) * s, (px - x) * s + (py - y) * c, 0) for px, py in beat])
        g.set_editor_property("major_post", vault)
        g.set_editor_property("loot_id", loot)
        g.set_editor_property("tags", [unreal.Name(TAG)])
        n += 1
    major = 0
    for a in b.actors.get_all_level_actors():
        if isinstance(a, unreal.LOSupplyTarget) and a.get_actor_label().startswith(MAJOR_PREFIXES) and hasattr(a, "server_alarm"):
            a.set_editor_property("server_alarm", True)
            major += 1
    return n, major


def add_hubs(b):
    """After lo_loot_spots. Returns False when it is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    if any(a.actor_has_tag(TAG) for a in everything):
        # Placed by an editor that had no guard class yet: add only the guards now.
        if hasattr(unreal, "LOGuard") and not any(isinstance(a, unreal.LOGuard) for a in everything):
            log("hubs: added {} guards, {} major targets".format(*guards(b)))
            return True
        return False
    # An older version of this pass: take it away first, then place everything again.
    old = [a for a in everything if any(a.actor_has_tag(t) for t in OLD_TAGS)
           or str(a.get_folder_path()).startswith((F, "People/Hubs", FE))]
    for a in old:
        b.actors.destroy_actor(a)
    if old:
        log("hubs: removed {} from an older pass".format(len(old)))
    for zone, x0, x1, y0, y1, pri in VOLUMES:
        v = b.spawn(unreal.LOZoneVolume, (x0 + x1) / 2, (y0 + y1) / 2, 1000, 0, F + "/Zones", "Zone_" + zone)
        v.set_editor_property("zone_id", zone)
        v.set_editor_property("priority", pri)
        v.set_editor_property("tags", [unreal.Name(TAG)])
        v.get_editor_property("box").set_box_extent(unreal.Vector((x1 - x0) / 2, (y1 - y0) / 2, 3000))
    clear = Clear(b)
    exits = move_exits(b, clear)

    # FOB Bravo: services round the open yard between the trader canopy (y -2500) and the mission terminal (y 3000)
    fx, fy = FOB_X, FOB_Y
    station(b, clear, b.c["BP_MarketTerminal"], "FOB_Market", fx - 1300, fy - 700, 90)
    station(b, clear, b.c["BP_Outfitter"], "FOB_Outfitter", fx + 1300, fy - 700, 90)
    station(b, clear, b.c["BP_DutyTerminal"], "FOB_Duty", fx, fy + 1950, -90)
    station(b, clear, b.c["BP_MedicalPost"], "FOB_Medical", fx - 2700, fy + 3000, 180)
    atm(b, clear, "FOB_Atm", fx + 2700, fy + 3000, 0)
    station(b, clear, b.c["BP_TravelTerminal"], "FOB_Travel", fx + 3200, fy - 2500, 0)
    n_fob = starts(b, clear, "Settler", fx - 400, fy - 6000, 6) + starts(b, clear, "Bluefor", fx - 400, fy + 5200, 3)
    loop(b, "Settler", fx - 3500, fy - 900, fx + 3500, fy + 1400, 5)
    loop(b, "Worker", fx - 6000, fy + 6000, fx + 6000, fy + 6400, 3, 130)
    loop(b, "Guard", FOB[0] + 600, FOB[2] + 600, FOB[1] - 600, FOB[3] - 600, 4, 120)

    # Civic Square: the plaza in front (west) of the police station and the clinic
    px, py = POLICE
    cx, cy = CLINIC
    station(b, clear, b.c["BP_DutyTerminal"], "Civic_Duty", px - 1300, py + 300, 180)
    station(b, clear, b.c["BP_MedicalPost"], "Civic_Medical", cx - 1300, cy - 300, 180)
    station(b, clear, b.c["BP_MarketTerminal"], "Civic_Market", px - 1600, -1500, 180)
    station(b, clear, b.c["BP_Outfitter"], "Civic_Outfitter", px - 1600, 1500, 180)
    atm(b, clear, "Civic_Atm", px - 1600, 0, 180)
    station(b, clear, b.c["BP_TravelTerminal"], "Civic_Travel", px - 2600, 0, 180)
    n_civ = starts(b, clear, "Settler", px - 2600, -2600, 6) + starts(b, clear, "Bluefor", px - 2200, py - 2000, 3)
    loop(b, "Settler", px - 3400, -4000, px - 1800, 4000, 6)
    loop(b, "Guard", px - 2400, py - 1200, px - 1200, py + 1200, 2, 90)

    # Fences in the contested districts, and people at work
    fences = 0
    for label, x, y, yaw in (("Fence_Admin", 25000, -9300, 90), ("Fence_Slums", 44000, 9000, -90),
                             ("Fence_Research", 20000, -20000, 90), ("Fence_Harbour", 12500, 22500, 180),
                             ("Fence_Wilds", FOB[1] + 6000, 1500, 0), ("Fence_CommandKey", isl.FORT[1] - 2500, 0, 0)):
        fences += 1 if station(b, clear, unreal.LOSellSpot, label, x, y, yaw) else 0
    loop(b, "Worker", 9000, 21500, 11500, 23500, 3)          # gas station
    loop(b, "Worker", 38500, 43500, 41500, 45500, 4, 90)     # construction site
    loop(b, "Settler", 18700, -9000, 19300, 9000, 5, 120)    # the avenue along the inner city
    loop(b, "Guard", isl.FORT[0] + 4000, -3000, isl.FORT[0] + 6000, 3000, 2, 100)

    n_guards, n_major = guards(b)
    b.box(0, 0, -3230, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    log("hubs: {} zones, starts FOB {} Civic {}, {} fences, {} exits, {} guards, {} major targets".format(
        len(VOLUMES), n_fob, n_civ, fences, exits, n_guards, n_major))
    return True
