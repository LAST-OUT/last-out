"""LAST OUT: Command Key as a guarded military outpost (owner's TODO, 2026-12-06).

Runs after lo_islands and lo_hubs and only adds scenery (folder Islands/Outpost, tag below). The guards themselves
come from lo_hubs (GUARDS, GAME_SYSTEMS); every patrol beat listed here stays clear, with cover set beside it.

    Gates      a sentry booth, a flag and a floodlight mast inside each gate; RESTRICTED signs outside.
    Towers     a searchlight on each of the four watchtowers.
    Beats      sandbag nests beside the ends of the road patrols, never on the line.
    Alarms     amber beacons over both gates and on the two bunker stair huts (the alarm system lights them later).

Bump TAG to rebuild: the old Islands/Outpost actors are removed first.
"""
import math
import random

from lo_materials import log
import lo_islands as isl
from lo_isle_dress import Blocked

TAG = "LO_IsleOutpost2"
F = "Islands/Outpost"

# Command Key, from lo_islands.add_fortress
X0, X1, Y0, Y1, C = isl.FORT
CX, CY = (X0 + X1) / 2, (Y0 + Y1) / 2
WX0, WX1, WY0, WY1, WC = X0 + 1800, X1 - 1800, Y0 + 1800, Y1 - 1800, C - 700
TOWERS = ((WX0 + WC / 2, WY0 + WC / 2), (WX1 - WC / 2, WY0 + WC / 2), (WX0 + WC / 2, WY1 - WC / 2), (WX1 - WC / 2, WY1 - WC / 2))
TOWER_H = 1300

# Guard posts and patrol beats from lo_hubs.GUARDS (GAME_SYSTEMS, 2026-12-06): keep BEAT_CLEAR off each line
BEATS = (
    ((-47000, 3000), (-43000, 3000)),
    ((-29500, 3000), (-33200, 3000)),
    ((-38000, -10500), (-38000, -3000)),
    ((-38000, 16000), (-38000, 10500)),
)
POSTS = ((-38450, -12300), (-37550, -12300), (-38450, 18300), (-37550, 18300))
BEAT_CLEAR = 400


def remove_old(b):
    for a in list(b.actors.get_all_level_actors()):
        if str(a.get_folder_path()).startswith(F):
            b.actors.destroy_actor(a)


def off_beats(x, y, r):
    """True when a prop of radius r at (x, y) keeps BEAT_CLEAR from every patrol line and guard post."""
    for (ax, ay), (bx, by) in BEATS:
        dx, dy = bx - ax, by - ay
        t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
        if math.hypot(x - ax - t * dx, y - ay - t * dy) < BEAT_CLEAR + r:
            return False
    return all(math.hypot(x - px, y - py) >= BEAT_CLEAR + r for px, py in POSTS)


def booth(b, x, y, yaw, f):
    """Sentry booth: a concrete box with a lit window band facing the road, a flat armoured roof."""
    b.box(x, y, 10, 360, 360, 20, "Concrete", f)
    b.box(x, y, 130, 300, 300, 220, "Concrete", f, yaw=yaw)
    r = math.radians(yaw)
    b.box(x + math.cos(r) * 152, y + math.sin(r) * 152, 170, 6, 220, 60, "ShopGlass", f, yaw=yaw, solid=False)
    b.box(x, y, 250, 380, 380, 20, "Armour", f, yaw=yaw)
    b.point(x + math.cos(r) * 100, y + math.sin(r) * 100, 210, (1.0, 0.85, 0.65), 1200, 500, f)


def mast(b, x, y, aim_x, aim_y, f):
    """Floodlight mast pointing at (aim_x, aim_y)."""
    b.box(x, y, 450, 30, 30, 900, "Steel", f, shape="Cylinder")
    yaw = math.degrees(math.atan2(aim_y - y, aim_x - x))
    r = math.radians(yaw)
    b.box(x + math.cos(r) * 50, y + math.sin(r) * 50, 900, 60, 160, 60, "White", f, yaw=yaw, solid=False)
    b.point(x + math.cos(r) * 250, y + math.sin(r) * 250, 870, (1.0, 0.92, 0.75), 3000, 2500, f)


def beacon(b, x, y, z, f):
    """Alarm beacon: an amber dome on a short stem with a faint glow."""
    b.box(x, y, z + 15, 14, 14, 30, "Steel", f, shape="Cylinder", solid=False)
    b.box(x, y, z + 45, 40, 40, 40, "GlowEmber", f, shape="Sphere", solid=False)
    light = b.point(x, y, z + 60, (1.0, 0.45, 0.15), 600, 500, f)
    light.tags = ["AlarmBeacon"]  # GAME_SYSTEMS' ALOAlarmBell strobes tagged lights red while it rings


def gates(b, blocked):
    """Booth, flag and floodlight just inside each gate, a sign outside, a beacon on the lintel."""
    placed = 0
    for gy, s in ((WY0, -1), (WY1, 1)):  # s points out of the yard
        inner = gy - s * 900
        for side in (-1, 1):
            bx = CX + side * 1900
            if blocked.free(bx, inner, 200) and off_beats(bx, inner, 200):
                booth(b, bx, inner, 0 if side < 0 else 180, F + "/Gates")
                blocked.take(bx, inner, 200)
                placed += 1
        fx, fy = CX + 2700, inner
        if blocked.free(fx, fy, 60) and off_beats(fx, fy, 60):
            b.prop("SM_LO_Flag", fx, fy, 0, 90, F + "/Gates")
            blocked.take(fx, fy, 60)
        mx, my = CX - 2700, gy - s * 1500
        if blocked.free(mx, my, 60) and off_beats(mx, my, 60):
            mast(b, mx, my, CX, gy, F + "/Gates")
            blocked.take(mx, my, 60)
        for side in (-1, 1):
            beacon(b, CX + side * 800, gy, 1210, F + "/Gates")
        isl.sign(b, "RESTRICTED AREA", CX + 2200, gy + s * 900, 260, 90, 60, (255, 210, 120), F + "/Gates")
        isl.sign(b, "BLUEFOR ONLY", CX - 2200, gy + s * 900, 260, 90, 60, (255, 210, 120), F + "/Gates")
    return placed


def towers(b):
    """A searchlight on each watchtower roof rail, aimed into the yard."""
    for tx, ty in TOWERS:
        yaw = math.degrees(math.atan2(CY - ty, CX - tx))
        r = math.radians(yaw)
        hx, hy = tx + math.cos(r) * 150, ty + math.sin(r) * 150
        b.box(hx, hy, TOWER_H + 150, 20, 20, 60, "Steel", F + "/Towers", shape="Cylinder", solid=False)
        b.box(hx, hy, TOWER_H + 200, 70, 70, 60, "Steel", F + "/Towers", yaw=yaw, solid=False)
        b.box(hx + math.cos(r) * 37, hy + math.sin(r) * 37, TOWER_H + 200, 4, 60, 50, "GlowLamp", F + "/Towers", yaw=yaw, solid=False)
        b.point(hx + math.cos(r) * 300, hy + math.sin(r) * 300, TOWER_H + 150, (1.0, 0.95, 0.85), 5000, 3500, F + "/Towers")


def nests(b, blocked, rng):
    """Sandbag nests beside both ends of every road patrol, on whichever side is free."""
    placed = 0
    for (ax, ay), (bx, by) in BEATS:
        length = math.hypot(bx - ax, by - ay)
        ux, uy = (bx - ax) / length, (by - ay) / length
        for ex, ey in ((ax, ay), (bx, by)):
            for side in (1, -1):
                nx, ny = ex - uy * side * 700, ey + ux * side * 700
                if blocked.free(nx, ny, 160) and off_beats(nx, ny, 160) and isl.in_octo(nx, ny, (WX0, WX1, WY0, WY1, WC), 600):
                    yaw = math.degrees(math.atan2(uy, ux)) + rng.uniform(-6, 6)
                    b.prop("SM_LO_Sandbags", nx, ny, 0, yaw, F + "/Nests")
                    blocked.take(nx, ny, 160)
                    placed += 1
                    break
    return placed


def bunker_beacons(b):
    """Beacons on the roofs of the two stair huts over the bunker, where the vault alarm would show first."""
    bx0, bx1, by0, _ = isl.BUNKER
    w, run = 60, 900
    hy = ((by0 + w / 2) + (by0 + w + 240 + 20)) / 2 + 10
    for x in ((bx0 + w + 150) + run / 2, (bx1 - w - 150) - run / 2):
        beacon(b, x, hy, isl.TOP + 274, F + "/Bunker")


def add_outpost(b):
    """After lo_islands and lo_hubs. Returns False when this version is already there or the islands are missing."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything) or not any(a.actor_has_tag(isl.TAG) for a in everything):
        return False
    remove_old(b)
    rng = random.Random(1206)
    blocked = Blocked(b, ((CX, CY),), reach=17000)
    booths = gates(b, blocked)
    towers(b)
    bags = nests(b, blocked, rng)
    bunker_beacons(b)
    b.box(0, 0, -3240, 10, 10, 10, "Concrete", F, solid=False).tags = [TAG]
    log("isle outpost: {} sentry booths, {} sandbag nests, 4 searchlights, 6 alarm beacons".format(booths, bags))
    return True
