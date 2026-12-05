"""LAST OUT: the house planning board, remodelled after the owner's screenshot of a rolling heist whiteboard.
Our own content: our step names, our map shapes, our notes. Same frame as the old SM_LO_OpsBoard so placed boards keep
working: front +X, centred, floor at z -110, board face 160 wide (Y) and 132 tall around z 20.

  Left half:  "STEPS" circled, five numbered phases in marker with scribbled lines, arrows down between them.
  Right half: "PLANNING" underlined, a pinned island map (sea, three islands, roads, bridges), photos, sticky notes,
              crew mugshots under the map, red string between pins, a tic-tac-toe doodle.
  Frame:      aluminium edge with black corner caps, two posts on castered feet, a marker tray with pens and an eraser.
Run: blender -b --factory-startup --python Tools/blender/lo_bl_board.py -- <out folder>
"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402

EXTRA = {
    "Whiteboard": dict(color=(0.86, 0.87, 0.86), rough=0.22, wear=0.0, grime=0.12, bump=0.02),
    "Alu": dict(color=(0.62, 0.63, 0.65), rough=0.35, metal=1.0, wear=0.0, grime=0.15),
    "Marker": dict(color=(0.03, 0.035, 0.05), rough=0.4, wear=0.0, grime=0.0),
    "MarkerBlue": dict(color=(0.04, 0.08, 0.35), rough=0.4, wear=0.0, grime=0.0),
    "MarkerRed": dict(color=(0.5, 0.03, 0.03), rough=0.4, wear=0.0, grime=0.0),
    "MarkerGreen": dict(color=(0.04, 0.3, 0.06), rough=0.4, wear=0.0, grime=0.0),
    "MapSea": dict(color=(0.12, 0.42, 0.45), rough=0.6, wear=0.0, grime=0.1),
    "MapLand": dict(color=(0.75, 0.7, 0.58), rough=0.7, wear=0.0, grime=0.1),
    "MapRoad": dict(color=(0.45, 0.45, 0.45), rough=0.7, wear=0.0, grime=0.0),
    "Paper": dict(color=(0.9, 0.89, 0.85), rough=0.8, wear=0.0, grime=0.1),
    "NoteYellow": dict(color=(0.85, 0.75, 0.25), rough=0.85, wear=0.0, grime=0.05),
    "NotePink": dict(color=(0.85, 0.42, 0.45), rough=0.85, wear=0.0, grime=0.05),
    "NoteGreen": dict(color=(0.55, 0.78, 0.4), rough=0.85, wear=0.0, grime=0.05),
    "PhotoSky": dict(color=(0.35, 0.55, 0.8), rough=0.3, wear=0.0, grime=0.0),
    "PhotoSand": dict(color=(0.7, 0.55, 0.32), rough=0.3, wear=0.0, grime=0.0),
    "PhotoGrey": dict(color=(0.3, 0.3, 0.32), rough=0.3, wear=0.0, grime=0.0),
    "PhotoSkin": dict(color=(0.55, 0.36, 0.25), rough=0.4, wear=0.0, grime=0.0),
    "PhotoOrange": dict(color=(0.75, 0.3, 0.05), rough=0.4, wear=0.0, grime=0.0),
    "PinRed": dict(color=(0.6, 0.04, 0.03), rough=0.3, wear=0.0, grime=0.0),
    "Eraser": dict(color=(0.08, 0.08, 0.09), rough=0.8, wear=0.1, grime=0.1),
}

FACE = 2.0  # x of the board's writing surface


def paints():
    p = lo_bl.paints()
    for key, args in EXTRA.items():
        if key not in p:
            p[key] = lo_bl.paint("P_" + key, **args)


def line(m, y0, z0, y1, z1, mat, width=0.5, x=FACE + 0.15):
    """A flat stroke on the board from (y0, z0) to (y1, z1)."""
    dy, dz = y1 - y0, z1 - z0
    length = math.hypot(dy, dz)
    m.box(x, (y0 + y1) / 2, (z0 + z1) / 2, 0.2, length, width, mat, bevel=0, roll=-math.degrees(math.atan2(dz, dy)))


def scribble(m, y, z, length, rng, mat="Marker"):
    """Hand-written words: short dashes of slightly varied height along a line."""
    at = y
    while at < y + length:
        word = rng.uniform(2.0, 5.5)
        line(m, at, z + rng.uniform(-0.15, 0.15), min(at + word, y + length), z + rng.uniform(-0.15, 0.15), mat, width=rng.uniform(0.45, 0.65))
        at += word + rng.uniform(0.8, 1.4)


def arrow_down(m, y, z_top, z_bottom, mat="Marker"):
    line(m, y, z_top, y, z_bottom, mat)
    line(m, y, z_bottom, y - 1.4, z_bottom + 1.8, mat)
    line(m, y, z_bottom, y + 1.4, z_bottom + 1.8, mat)


def ring(m, y, z, ry, rz, mat, steps=20):
    pts = [(y + ry * math.cos(2 * math.pi * i / steps), z + rz * math.sin(2 * math.pi * i / steps)) for i in range(steps + 1)]
    for (a, b), (c, d) in zip(pts, pts[1:]):
        line(m, a, b, c, d, mat, width=0.45)


def note(m, y, z, mat, rng, size=7.0):
    roll = rng.uniform(-8, 8)
    m.box(FACE + 0.6, y, z, 0.3, size, size, mat, bevel=0, roll=roll)
    for i in range(3):
        line(m, y - size * 0.32, z + size * 0.22 - i * 1.6, y + size * rng.uniform(0.0, 0.3), z + size * 0.22 - i * 1.6, "Marker", width=0.3, x=FACE + 0.8)


def photo(m, y, z, w, h, inner, rng, x=FACE + 0.6):
    roll = rng.uniform(-7, 7)
    m.box(x, y, z, 0.3, w, h, "Paper", bevel=0, roll=roll)
    m.box(x + 0.2, y, z + h * 0.06, 0.2, w * 0.86, h * 0.74, inner[0], bevel=0, roll=roll)
    if len(inner) > 1:  # a second colour band: ground under a sky, or a body under a face
        m.box(x + 0.3, y, z - h * 0.12, 0.2, w * 0.86, h * 0.3, inner[1], bevel=0, roll=roll)
    m.ball(x + 0.8, y, z + h * 0.42, 0.7, "PinRed")


class Flip:
    """Draws mirrored left to right as seen from the front (the kit's +Y is the viewer's left), keeping text readable."""

    def __init__(self, m):
        self.m = m

    def box(self, x, y, z, sx, sy, sz, mat, yaw=0.0, pitch=0.0, roll=0.0, bevel=None):
        self.m.box(x, -y, z, sx, sy, sz, mat, yaw=-yaw, pitch=pitch, roll=-roll, bevel=bevel)
        return self

    def cyl(self, x, y, z, r, h, mat, **kw):
        self.m.cyl(x, -y, z, r, h, mat, **kw)
        return self

    def ball(self, x, y, z, r, mat):
        self.m.ball(x, -y, z, r, mat)
        return self

    def text(self, x, y, z, words, size, mat, **kw):
        self.m.text(x, -y, z, words, size, mat, **kw)
        return self


def board():
    frame = Model("SM_LO_OpsBoard")
    m = frame
    rng = random.Random(11)
    zc, width, height = 20.0, 160.0, 132.0
    top, bottom = zc + height / 2, zc - height / 2
    # Stand: two posts on T feet with casters, a cross bar
    for y in (-88, 88):
        m.box(0, y, -18, 4, 4, 184, "Alu", bevel=0.6)
        m.box(0, y, -104, 58, 5, 4, "Alu", bevel=0.8)
        for x in (-26, 26):
            m.cyl(x, y, -107.5, 2.5, 2, "Eraser", axis="y", seg=12)
        m.box(0, y, zc, 6, 7, 10, "Black", bevel=1.0)  # the pivot clamp
    m.box(0, 0, -86, 3, 176, 3, "Alu", bevel=0.5)
    # Board, frame and corner caps
    m.box(0, 0, zc, 3, width, height, "Whiteboard", bevel=0.3)
    for z in (top, bottom):
        m.box(0.4, 0, z, 4.2, width + 2, 2.2, "Alu", bevel=0.5)
    for y in (-width / 2, width / 2):
        m.box(0.4, y, zc, 4.2, 2.2, height + 2, "Alu", bevel=0.5)
    for y in (-width / 2, width / 2):
        for z in (top, bottom):
            m.box(0.6, y, z, 5, 4.4, 4.4, "Black", bevel=1.2)
    # Marker tray with pens and an eraser
    m.box(5, 0, bottom - 3, 9, 120, 1.2, "Alu", bevel=0.3)
    m.box(9, 0, bottom - 1.8, 1.2, 120, 3, "Alu", bevel=0.3)
    for y, mat in ((-30, "MarkerRed"), (-24, "Marker"), (-18, "MarkerBlue")):
        m.cyl(6, y, bottom - 1.4, 0.8, 12, mat, axis="y", seg=10)
    m.box(6, 10, bottom - 0.6, 4.5, 11, 3, "Eraser", bevel=0.6)

    # ---- Left half: the steps (drawn through Flip so the steps sit on the viewer's left)
    m = Flip(frame)
    left = -width / 2 + 8
    m.text(FACE + 0.2, -50, top - 11, "Steps", 9, "Marker", depth=0.2, facing="x")
    ring(m, -50, top - 11, 15, 6.5, "Marker")
    phases = ["SCOUT THE JOB", "GET THE KIT", "CUT THE POWER", "THE JOB", "GET OUT CLEAN"]
    for i, words in enumerate(phases):
        z = top - 27 - i * 19
        m.text(FACE + 0.2, left + 2, z, str(i + 1), 4.5, "MarkerGreen" if i == 0 else "MarkerRed" if i == 3 else "Marker", depth=0.2, facing="x")
        if i in (0, 3):
            ring(m, left + 2, z, 3.2, 3.2, "MarkerGreen" if i == 0 else "MarkerRed", steps=14)
        # the phase name in a blue bubble, then two lines of notes under it
        m.text(FACE + 0.2, -42, z + 1.5, words, 2.6, "MarkerBlue", depth=0.15, facing="x")
        ring(m, -42, z + 1.5, 14, 2.6, "MarkerBlue", steps=16)
        for k in range(2):
            scribble(m, left + 8, z - 3.4 - k * 2.6, rng.uniform(42, 58), rng)
        if i < len(phases) - 1:
            arrow_down(m, -42, z - 9.5, z - 14.5)
    line(m, -6, top - 6, -6, bottom + 8, "MarkerBlue", width=0.5)  # the divider

    # ---- Right half: the plan
    m.text(FACE + 0.2, 38, top - 10, "PLANNING", 8, "Marker", depth=0.2, facing="x")
    line(m, 16, top - 15.5, 60, top - 15, "Marker", width=0.6)
    line(m, 20, top - 17, 56, top - 16.6, "Marker", width=0.4)
    # The map: sea with three islands, roads and two bridges
    mx, mz, mw, mh = 34.0, zc + 2, 74.0, 54.0
    m.box(FACE + 0.3, mx, mz, 0.3, mw, mh, "MapSea", bevel=0)
    for y, z, r, sz in ((-14, 8, 14, 0.75), (14, 4, 13, 1.2), (0, -14, 9, 0.6)):
        m.cyl(FACE + 0.55, mx + y, mz + z, r, 0.3, "MapLand", axis="x", seg=18)
        m.cyl(FACE + 0.55, mx + y + r * 0.4, mz + z - r * 0.3, r * 0.6, 0.3, "MapLand", axis="x", seg=14)
    for y0, z0, y1, z1 in ((-24, 8, -4, 8), (-14, 18, -14, -2), (6, 4, 24, 4), (14, 14, 14, -6), (0, -10, 0, -20)):
        line(m, mx + y0, mz + z0, mx + y1, mz + z1, "MapRoad", width=0.7, x=FACE + 0.75)
    line(m, mx - 4, mz + 6, mx + 3, mz + 5, "MapRoad", width=1.0, x=FACE + 0.75)  # bridges
    line(m, mx - 3, mz - 4, mx, mz - 10, "MapRoad", width=1.0, x=FACE + 0.75)
    for y, z in ((-mw / 2 + 2, mh / 2 - 2), (mw / 2 - 2, mh / 2 - 2), (-mw / 2 + 2, -mh / 2 + 2), (mw / 2 - 2, -mh / 2 + 2)):
        m.box(FACE + 0.8, mx + y, mz + z, 0.3, 5, 2.5, "Paper", bevel=0, roll=45 if y * z > 0 else -45)  # tape
    # Photos on and around the map, pinned
    for y, z, w, h, inner in ((mx - 26, mz + 22, 13, 10, ("PhotoGrey",)), (mx + 4, mz + 14, 9, 7, ("PhotoSky", "PhotoSand")),
                              (mx + 30, mz + 28, 12, 9, ("PhotoSky", "PhotoSand")), (mx + 34, mz + 8, 11, 12, ("PhotoGrey", "PhotoGrey")),
                              (mx + 20, mz - 22, 14, 10, ("PhotoSky", "PhotoGrey")), (mx - 4, mz - 24, 10, 8, ("PhotoSand",)),
                              (mx + 30, mz - 30, 13, 11, ("PhotoSky", "PhotoSand"))):
        photo(m, y, z, w, h, inner, rng)
    # Sticky notes
    for y, z, mat in ((mx - 12, mz + 16, "NotePink"), (mx + 18, mz + 12, "NoteYellow"), (mx - 18, mz - 4, "NoteGreen"),
                      (mx + 6, mz - 6, "NotePink"), (mx + 26, mz - 10, "NoteYellow"), (mx - 28, mz - 34, "NoteYellow"),
                      (mx + 40, mz - 42, "NoteYellow"), (mx + 10, mz + 30, "NoteYellow")):
        note(m, y, z, mat, rng, size=6.0)
    # Crew mugshots under the map
    for i in range(5):
        y = -2 + i * 7.5
        photo(m, y, mz - 40 - (i % 2) * 3, 6.5, 8, ("PhotoGrey", "PhotoSkin" if i != 3 else "PhotoOrange"), rng)
        m.ball(FACE + 1.0, y, mz - 39 - (i % 2) * 3, 1.6, "PhotoSkin")
    # Red string between the pins
    for (y0, z0), (y1, z1) in (((mx - 26, mz + 26), (mx + 4, mz + 17)), ((mx + 4, mz + 17), (mx + 30, mz + 32)),
                               ((mx + 34, mz + 13), (mx + 20, mz - 18))):
        line(m, y0, z0, y1, z1, "PinRed", width=0.25, x=FACE + 1.3)
    # Doodles: tic-tac-toe and a dollar sign in a circle
    gy, gz = mx + 2, bottom + 9
    for k in (-1.7, 1.7):
        line(m, gy + k, gz - 5, gy + k, gz + 5, "Marker", width=0.35)
        line(m, gy - 5, gz + k, gy + 5, gz + k, "Marker", width=0.35)
    m.text(FACE + 0.2, mx + 26, mz + 20, "$", 5, "Marker", depth=0.15, facing="x")
    ring(m, mx + 26, mz + 20, 3.6, 3.6, "Marker", steps=14)
    return frame


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    lo_bl.reset()
    lo_bl.PAINTS.clear()
    paints()
    board().save(args[0])


main()
