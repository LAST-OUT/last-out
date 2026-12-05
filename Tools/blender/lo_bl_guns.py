"""LAST OUT: Blender-made guns where no owned pack has one. Our own shapes and names.

Weapon convention (same as Tools/lo_arms.py and the template guns): grip at the origin, barrel along +Y, up +Z, cm.
Run: blender -b --factory-startup --python Tools/blender/lo_bl_guns.py -- <out folder> [SM_LO_Dockhammer1 ...]
Then import with Tools/lo_blender.py -LOOnly=SM_LO_Dockhammer1,...
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_bl  # noqa: E402
from lo_bl import Model  # noqa: E402

EXTRA = {
    "Walnut": dict(color=(0.16, 0.065, 0.025), rough=0.45, wear=0.25, bare=(0.3, 0.17, 0.08), grime=0.35, grain=70.0),
    "Polymer": dict(color=(0.025, 0.026, 0.027), rough=0.7, wear=0.15, bare=(0.12, 0.12, 0.12), grime=0.3, bump=0.3),
    "Blued": dict(color=(0.035, 0.04, 0.05), rough=0.3, metal=1.0, wear=0.25, bare=(0.5, 0.5, 0.5), grime=0.25),
    "Parkerized": dict(color=(0.07, 0.072, 0.065), rough=0.6, metal=0.7, wear=0.2, bare=(0.4, 0.4, 0.38), grime=0.4),
    "ShellRed": dict(color=(0.5, 0.04, 0.03), rough=0.5, wear=0.1, grime=0.2),
    "Coyote": dict(color=(0.36, 0.27, 0.16), rough=0.7, wear=0.25, bare=(0.15, 0.15, 0.15), grime=0.35, bump=0.3),
}


def paints():
    p = lo_bl.paints()
    for key, args in EXTRA.items():
        if key not in p:
            p[key] = lo_bl.paint("P_" + key, **args)


def shotgun(mark):
    """Pump shotgun, about 100 long. Mk1 walnut furniture, Mk2 black polymer and a side saddle of shells,
    Mk3 coyote furniture, ventilated heat shield, red-dot sight and a longer magazine tube."""
    paints()
    m = Model("SM_LO_Dockhammer{}".format(mark))
    m.collision = "box"
    wood = {1: "Walnut", 2: "Polymer", 3: "Coyote"}[mark]
    metal = "Blued" if mark == 1 else "Parkerized"
    # Receiver: a long flat-sided box with a rounded top, loading port underneath, ejection port on the right.
    m.box(0, 9, 6.6, 3.6, 22, 6.2, metal, bevel=0.6)
    m.cyl(0, 9, 9.3, 1.75, 22, metal, axis="y", seg=20, bevel=0.2)
    m.box(1.85, 12, 7.6, 0.3, 7, 2.4, "Black", bevel=0.05)          # ejection port
    m.box(0, 10, 3.4, 2.4, 9, 0.4, "Black", bevel=0.05)            # loading port
    m.box(0, 3.6, 3.2, 1.6, 4.6, 1.2, metal, bevel=0.2)            # trigger guard bottom
    m.torus(0, 3.4, 2.0, 1.9, 0.35, metal, axis="x")               # trigger guard loop
    m.box(0, 3.6, 2.6, 0.5, 0.6, 2.2, "Black", roll=-15, bevel=0.1)  # trigger
    m.cyl(0, 13.5, 4.2, 0.35, 3.8, metal, axis="x", seg=10)        # safety
    # Barrel and magazine tube.
    length = 50 if mark < 3 else 47
    m.cyl(0, 20 + length / 2, 8.6, 1.15, length, metal, axis="y", seg=24, bevel=0.1)
    m.cyl(0, 20 + length - 0.5, 8.6, 1.35, 1.4, metal, axis="y", seg=24, bevel=0.2)  # muzzle band
    m.cyl(0, 20 + length - 1.2, 10.0, 0.25, 0.9, "Brass", seg=8)                     # bead sight
    tube = 36 if mark < 3 else 44
    m.cyl(0, 20 + tube / 2, 5.6, 1.25, tube, metal, axis="y", seg=20, bevel=0.1)
    m.cyl(0, 20 + tube + 0.6, 5.6, 1.4, 1.6, metal, axis="y", seg=20, bevel=0.3)       # tube cap
    m.box(0, 20 + tube - 2, 7.1, 1.0, 2.4, 2.2, metal, bevel=0.2)                    # barrel clamp
    # Pump: grooved forend riding on the magazine tube.
    pump_y = 34
    m.cyl(0, pump_y, 5.8, 2.3, 16, wood, axis="y", seg=24, bevel=0.6)
    for i in range(7):
        m.torus(0, pump_y - 6 + i * 2.0, 5.8, 2.25, 0.32, "Black" if mark > 1 else "Walnut", axis="y")
    m.box(0, pump_y, 7.6, 1.2, 14, 1.0, "Black", bevel=0.1)        # action bar shadow
    # Pistol-grip-less sporting stock for Mk1, pistol grip for Mk2 and Mk3.
    if mark == 1:
        m.box(0, -3.0, 3.6, 3.2, 8, 5.2, wood, roll=-18, bevel=1.0)                 # wrist
        m.box(0, -15, 3.0, 3.6, 22, 6.8, wood, roll=-6, bevel=1.4)                  # comb
        m.box(0, -24, 0.4, 3.8, 6, 11.5, wood, roll=-6, bevel=1.4)                  # heel
        m.box(0, -27.6, 0.0, 4.0, 1.4, 12.4, "Rubber", roll=-6, bevel=0.5)          # butt pad
    else:
        m.box(0, -1.6, -2.4, 2.9, 4.6, 11, wood, roll=18, bevel=0.9)                # pistol grip
        for i in range(4):
            m.box(0, -1.6 - 0.2 * i, -0.2 - i * 2.6, 3.0, 4.8, 0.4, "Black", roll=18, bevel=0.05)
        m.box(0, -10, 6.0, 3.2, 18, 4.2, wood, bevel=0.9)                           # stock top
        m.box(0, -14, 2.0, 2.6, 12, 2.2, wood, roll=-22, bevel=0.6)                 # stock brace
        m.box(0, -21, 3.8, 3.6, 4, 10, wood, bevel=0.9)                             # stock rear
        m.box(0, -23.4, 3.8, 3.8, 1.2, 10.8, "Rubber", bevel=0.4)
        m.cyl(0, -19, 7.0, 0.8, 3.8, "Black", axis="x", seg=10)                     # sling loop
    if mark >= 2:
        # Side saddle: six shells on the left of the receiver.
        m.box(-2.2, 10, 6.5, 0.6, 12, 4.2, "Polymer", bevel=0.2)
        for i in range(6):
            m.cyl(-3.4, 5.2 + i * 1.95, 6.5, 0.9, 3.8, "ShellRed", seg=12, bevel=0.1)
            m.cyl(-3.4, 5.2 + i * 1.95, 4.4, 0.95, 0.6, "Brass", seg=12, bevel=0.05)
    if mark == 3:
        # Heat shield with vent slots, ghost-ring rear sight and a small red-dot on a rail.
        m.box(0, 36, 10.2, 3.0, 26, 1.2, "Black", bevel=0.4)
        for i in range(8):
            m.box(0, 25 + i * 3.1, 10.75, 1.9, 1.5, 0.3, "Parkerized", bevel=0.05)
        m.box(0, 9, 11.4, 1.6, 10, 0.8, "Parkerized", bevel=0.1)                    # rail
        for i in range(6):
            m.box(0, 5 + i * 1.6, 11.9, 1.7, 0.6, 0.4, "Parkerized", bevel=0.05)
        m.box(0, 8, 13.4, 2.2, 4.2, 3.0, "Black", bevel=0.5)                        # sight body
        m.cyl(0, 6.0, 13.6, 1.0, 0.3, "Glass", axis="y", seg=16)
        m.cyl(0, 10.0, 13.6, 1.0, 0.3, "LampRed", axis="y", seg=16)
        m.cyl(1.6, 22, 4.0, 0.5, 4.0, "Black", axis="x", seg=10)                    # flashlight mount
        m.cyl(2.8, 30, 4.4, 1.0, 9, "Black", axis="y", seg=16, bevel=0.2)           # light
        m.cyl(2.8, 34.6, 4.4, 0.85, 0.3, "Glass", axis="y", seg=16)
    return m


def pistol(mark):
    """Striker-fired pistol, about 20 long. Mk1 black, Mk2 two-tone with a red-dot, Mk3 compensator, extended
    magazine and a stippled coyote frame."""
    paints()
    m = Model("SM_LO_Latch{}".format(mark))
    m.collision = "box"
    frame = "Coyote" if mark == 3 else "Polymer"
    slide = "Parkerized" if mark == 1 else "Steel" if mark == 2 else "Blued"
    # Slide with serrations and an ejection port; barrel hood showing.
    m.box(0, 6.8, 6.9, 2.5, 18.6, 3.0, slide, bevel=0.45)
    for i in range(7):
        m.box(0, -1.4 + i * 0.75, 6.9, 2.6, 0.3, 2.6, "Black", bevel=0.05)
    m.box(1.1, 8.5, 7.6, 0.4, 4.4, 1.2, "Black", bevel=0.05)
    m.box(0, 8.6, 8.15, 1.3, 4.0, 0.5, "Brass" if mark > 1 else slide, bevel=0.1)
    m.box(0, 15.6, 8.6, 0.6, 0.8, 0.8, "LampAmber", bevel=0.05)           # front sight dot
    m.box(0, -1.6, 8.6, 1.8, 0.8, 0.9, "Black", bevel=0.05)               # rear sight
    # Frame: dust cover with a rail, trigger guard, grip with a beavertail.
    m.box(0, 7.5, 4.5, 2.3, 15, 2.2, frame, bevel=0.4)
    for i in range(3):
        m.box(0, 11 + i * 1.4, 3.3, 2.0, 0.7, 0.4, frame, bevel=0.05)
    m.torus(0, 6.0, 3.0, 2.0, 0.42, frame, axis="x")
    m.box(0, 6.0, 3.5, 0.5, 0.6, 2.2, "Black", roll=-10, bevel=0.1)       # trigger
    m.box(0, -0.4, -1.6, 2.6, 4.6, 11, frame, roll=14, bevel=0.8)         # grip
    m.box(0, -2.4, 4.8, 2.4, 2.0, 1.2, frame, roll=-20, bevel=0.4)        # beavertail
    for i in range(5):
        m.box(0, -0.6 - 0.25 * i, 1.6 - i * 1.6, 2.7, 4.2, 0.25, "Black" if mark < 3 else "Polymer", roll=14, bevel=0.03)
    m.box(0, 0.9, -7.4 if mark < 3 else -9.6, 2.2, 3.6, 1.0 if mark < 3 else 4.0, "Black", roll=14, bevel=0.3)  # mag base
    if mark >= 2:
        m.box(0, 3.2, 9.0, 2.0, 3.4, 1.8, "Black", bevel=0.35)            # optic body
        m.cyl(0, 1.8, 9.2, 0.75, 0.2, "Glass", axis="y", seg=14)
        m.cyl(0, 4.6, 9.2, 0.75, 0.2, "LampRed", axis="y", seg=14)
    if mark == 3:
        m.box(0, 17.6, 6.6, 2.6, 3.2, 3.2, "Black", bevel=0.4)            # compensator
        for i in range(2):
            m.box(0, 17.0 + i * 1.3, 8.3, 1.2, 0.6, 0.4, "DarkSteel", bevel=0.05)
    return m


def marksman(mark):
    """Bolt-action marksman rifle, about 115 long, scoped. Mk1 olive synthetic, Mk2 adds a bipod and a longer
    scope, Mk3 a chassis stock with an adjustable cheek rest and a suppressor."""
    paints()
    m = Model("SM_LO_Ridgeline{}".format(mark))
    m.collision = "box"
    stock = "Olive" if mark == 1 else "Coyote" if mark == 2 else "Polymer"
    # Receiver and bolt.
    m.cyl(0, 8, 7.0, 1.6, 20, "Blued", axis="y", seg=20, bevel=0.2)
    m.cyl(1.8, 2.5, 7.0, 0.45, 3.4, "Blued", axis="x", seg=10)
    m.ball(3.7, 2.5, 7.0, 0.85, "Blued")
    # Heavy barrel, crown, optional suppressor.
    m.cyl(0, 18 + 30, 7.0, 1.05, 60, "Blued", axis="y", seg=20, bevel=0.1)
    m.cyl(0, 77.5, 7.0, 1.25, 1.2, "Blued", axis="y", seg=20, bevel=0.2)
    if mark == 3:
        m.cyl(0, 86, 7.0, 2.0, 17, "Black", axis="y", seg=24, bevel=0.4)
    # Stock: forend, magazine well, thumbhole-free sporter grip, cheek, butt.
    m.box(0, 26, 4.8, 4.2, 34, 4.6, stock, bevel=1.0)
    m.box(0, 9, 3.2, 3.4, 10, 4.6, stock, bevel=0.8)
    m.box(0, 10, 0.6, 2.4, 5, 3.2, "Black", bevel=0.3)                    # magazine
    m.torus(0, 4.2, 2.6, 2.0, 0.4, "Blued", axis="x")
    m.box(0, 4.2, 3.2, 0.5, 0.6, 2.0, "Black", roll=-10, bevel=0.1)
    m.box(0, -1.2, -1.4, 3.0, 5, 10, stock, roll=16, bevel=1.0)           # grip
    if mark < 3:
        m.box(0, -14, 4.6, 3.8, 26, 6.2, stock, bevel=1.4)
        m.box(0, -23, 1.6, 3.8, 10, 10.5, stock, bevel=1.4)
        m.box(0, -28.4, 1.6, 4.0, 1.2, 11.2, "Rubber", bevel=0.4)
        m.box(0, -15, 8.4, 3.0, 12, 2.0, stock, bevel=0.8)                # cheek
    else:
        m.box(0, -12, 6.0, 2.4, 22, 2.4, "Parkerized", bevel=0.5)         # chassis tube
        m.box(0, -10, 2.8, 1.6, 14, 1.4, "Parkerized", roll=-20, bevel=0.3)
        m.box(0, -24, 3.2, 3.4, 4, 11, "Polymer", bevel=0.8)
        m.box(0, -26.4, 3.2, 3.6, 1.0, 11.6, "Rubber", bevel=0.3)
        m.box(0, -15, 9.4, 3.0, 10, 2.0, "Polymer", bevel=0.6)
        m.cyl(0, -15, 8.0, 0.4, 2.0, "Steel", seg=8)
    # Scope with rings and turrets.
    length = 30 if mark == 1 else 36
    m.cyl(0, 9, 12.6, 1.4, length, "Black", axis="y", seg=24, bevel=0.2)
    m.cyl(0, 9 + length / 2 - 3, 12.6, 2.3, 6, "Black", axis="y", seg=24, bevel=0.4)   # objective bell
    m.cyl(0, 9 - length / 2 + 2.5, 12.6, 1.9, 5, "Black", axis="y", seg=24, bevel=0.4)  # eyepiece
    m.cyl(0, 9 + length / 2 - 0.1, 12.6, 2.0, 0.2, "Glass", axis="y", seg=24)
    m.cyl(0, 9, 14.6, 0.9, 2.0, "Black", seg=14, bevel=0.2)
    m.cyl(1.9, 9, 12.6, 0.9, 2.0, "Black", axis="x", seg=14, bevel=0.2)
    for y in (3, 15):
        m.torus(0, y, 12.6, 1.65, 0.45, "Parkerized", axis="y")
        m.box(0, y, 10.0, 1.4, 1.4, 3.0, "Parkerized", bevel=0.2)
    if mark >= 2:
        for side in (-1, 1):
            m.cyl(side * 2.4, 40, -2.4, 0.5, 15, "Black", seg=10, roll=0, pitch=side * 22)
            m.box(side * 4.9, 40, -9.4, 1.6, 1.6, 0.8, "Rubber", bevel=0.2)
        m.box(0, 40, 2.6, 2.4, 2.4, 1.6, "Black", bevel=0.3)
    return m


ASSETS = {}
for _i in (1, 2, 3):
    ASSETS["SM_LO_Dockhammer{}".format(_i)] = (lambda i=_i: shotgun(i))
    ASSETS["SM_LO_Latch{}".format(_i)] = (lambda i=_i: pistol(i))
    ASSETS["SM_LO_Ridgeline{}".format(_i)] = (lambda i=_i: marksman(i))


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    root = args[0]
    names = args[1:] or list(ASSETS)
    for name in names:
        lo_bl.reset()
        lo_bl.PAINTS.clear()
        ASSETS[name]().save(root)


main()
