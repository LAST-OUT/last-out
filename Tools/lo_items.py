"""LAST OUT: small models of the loot valuables and cargo cases, only for their inventory pictures.

Each item gets SM_LOI_<ItemId>; the shot tour (-LOItemShots) photographs it into Content/Slate/LastOut/Items/<ItemId>.png.
Sizes in cm, Z up; the picture is framed to the model, so only proportions matter. Built from the same palette as
the rest of the game (clean, slightly stylised). Run from build_art.py; skips meshes that already exist.
"""
import math

from lo_model import Model, wanted


# ---- shared shapes -------------------------------------------------------------------------------------------

def bottle(m, body, label, cap, h=30, r=4.2, neck=1.4, square=False):
    if square:
        m.box(0, 0, h * 0.35, r * 2, r * 2, h * 0.7, body, bevel=1.0)
    else:
        m.cyl(0, 0, h * 0.35, r, h * 0.7, body, seg=20)
    m.cyl(0, 0, h * 0.75, r, h * 0.1, body, seg=20, top=neck)
    m.cyl(0, 0, h * 0.88, neck, h * 0.18, body, seg=12)
    m.cyl(0, 0, h * 0.99, neck * 1.15, h * 0.06, cap, seg=12)
    if square:
        m.box(r + 0.1, 0, h * 0.35, 0.3, r * 1.6, h * 0.3, label, bevel=0)
    else:
        m.cyl(0, 0, h * 0.35, r + 0.15, h * 0.3, label, seg=20)


def case(m, shell, trim, w=40, d=12, h=30, handle=True):
    """A hard case standing up, handle on top."""
    m.box(0, 0, h / 2, w, d, h, shell, bevel=2.0)
    m.box(0, 0, h / 2, w + 0.6, d * 0.2, h + 0.6, trim, bevel=0.3)
    for x in (-w * 0.3, w * 0.3):
        m.box(x, d / 2 + 0.3, h * 0.8, 3, 1, 2, trim, bevel=0.2)
    if handle:
        m.box(0, 0, h + 2.5, w * 0.35, 2.2, 1.8, "Char", bevel=0.6)
        for x in (-w * 0.16, w * 0.16):
            m.box(x, 0, h + 1.2, 1.8, 2.2, 2.6, "Char", bevel=0.4)


def gem_tray(m, gem, shell="Char"):
    """Open jeweller's case with a row of cut stones."""
    m.box(0, 0, 3, 34, 24, 6, shell, bevel=1.5)
    m.box(0, 0, 6.1, 31, 21, 0.4, "Felt", bevel=0)
    m.box(0, -13, 18, 34, 2, 24, shell, roll=12, bevel=1.0)  # lid away from the camera (it sits at +Y)
    for i in range(4):
        for j in range(2):
            x, y = -11 + i * 7.3, -4.5 + j * 9
            m.cyl(x, y, 7.4, 2.6, 2.4, gem, seg=8, top=0.4)
            m.cyl(x, y, 9.0, 2.0, 0.9, gem, seg=8)


def coins(m, mat, count=6, r=2.4):
    for i in range(count):
        m.cyl(i * 0.15, i * 0.1, 0.25 + i * 0.5, r, 0.45, mat, seg=20)


def chain(m, mat, links=22, radius=9, pendant=None):
    for i in range(links):
        a = math.radians(i * 360 / links)
        m.ring(radius * math.cos(a), radius * 1.25 * math.sin(a), 0, 1.0, 0.42, mat, axis="z" if i % 2 else "x")
    if pendant:
        m.cyl(radius + 1.5, 0, 0, 2.2, 1.4, mat, seg=6)
        m.cyl(radius + 1.5, 0, 0.8, 1.6, 1.0, pendant, seg=8, top=0.5)


def watch(m, case_mat, strap, face="CleanWhite", bezel=None):
    m.cyl(0, 0, 1, 2.2, 1.4, case_mat, seg=24)
    m.cyl(0, 0, 1.75, 1.85, 0.2, face, seg=24)
    if bezel:
        m.ring(0, 0, 1.8, 2.05, 0.28, bezel)
    m.box(0.8, 0, 1.9, 1.4, 0.18, 0.1, "Char", bevel=0).box(0, 0.6, 1.9, 0.15, 1.1, 0.1, "Char", bevel=0)
    m.box(2.5, 0, 1.15, 0.6, 0.6, 0.6, case_mat, bevel=0.1)
    for s in (-1, 1):
        m.box(0, s * 4.6, 0.6, 2.0, 5.4, 0.5, strap, bevel=0.2)


def book(m, cover, pages="CleanWhite", w=12, d=18, t=2.6, z=0.0, yaw=0.0):
    m.box(0, 0, z + t / 2, w, d, t, cover, yaw=yaw, bevel=0.3)
    m.box(0.4, 0, z + t / 2, w - 0.4, d - 0.8, t - 0.6, pages, yaw=yaw, bevel=0)


def figure(m, mat, s=1.0):
    """A little standing figure on a plinth."""
    m.box(0, 0, 1.5 * s, 9 * s, 9 * s, 3 * s, "Char" if mat != "Char" else "WarmWood", bevel=0.5)
    m.cyl(0, 0, 8 * s, 2.6 * s, 10 * s, mat, seg=14, top=1.6 * s)
    m.ball(0, 0, 15 * s, 2.0 * s, mat)
    m.cyl(0, 2.6 * s, 10 * s, 0.8 * s, 6 * s, mat, seg=8, pitch=30)
    m.cyl(0, -2.6 * s, 10 * s, 0.8 * s, 6 * s, mat, seg=8, pitch=-30)


def screen_device(m, body, w, d, t, screen="Glass", bezel=0.8):
    m.box(0, 0, t / 2, w, d, t, body, bevel=min(1.2, t * 0.4))
    m.box(0, 0, t + 0.02, w - bezel * 2, d - bezel * 2, 0.1, screen, bevel=0)


def lens(m, x, z, r, length, body="Char"):
    m.cyl(x + length / 2, 0, z, r, length, body, axis="x", seg=20)
    m.cyl(x + length + 0.1, 0, z, r * 0.8, 0.3, "Glass", axis="x", seg=20)
    m.cyl(x + length * 0.6, 0, z, r * 1.06, length * 0.2, "Rubber", axis="x", seg=20)


def crate(m, wood, w=60, d=40, h=36, slats=4, lid=None):
    for i in range(slats):
        m.box(0, 0, h * (i + 0.5) / slats, w, d, h / slats - 1.2, wood, bevel=0.6)
    for x in (-w / 2 + 2, w / 2 - 2):
        for y in (-d / 2 + 2, d / 2 - 2):
            m.box(x, y, h / 2, 4.5, 4.5, h + 0.4, wood, bevel=0.5)
    if lid:
        m.box(0, 0, h + 1, w + 1, d + 1, 2, lid, bevel=0.5)


def stencil(m, x, z, w, h, mat, face_y):
    m.box(x, face_y, z, w, 0.3, h, mat, bevel=0)


def antenna(m, x, y, z, h, mat="Char"):
    m.cyl(x, y, z + h / 2, 0.45, h, mat, seg=8)
    m.ball(x, y, z + h, 0.7, mat)


# ---- the items ----------------------------------------------------------------------------------------------

def _scrap_bag(m):
    m.ball(0, 0, 14, 16, "Sand", ry=13, rz=14)
    m.cyl(0, 0, 30, 5, 6, "Sand", seg=12, top=7)
    m.ring(0, 0, 28.5, 5.5, 0.8, "Fabric")
    m.box(9, 6, 31, 8, 6, 3, "Steel", yaw=30, bevel=0.4).cyl(-6, 8, 32, 1.4, 9, "Rust", seg=8, pitch=30)


def _dead_radio(m):
    m.box(0, 0, 9, 26, 9, 16, "Char", bevel=1.5)
    m.cyl(-5, 4.6, 9, 5.5, 0.6, "Steel", axis="y", seg=24)
    m.box(7, 4.6, 11, 9, 0.5, 3, "Glass", bevel=0).box(7, 4.7, 5.5, 9, 0.5, 4, "Steel", bevel=0)
    m.box(0, 0, 18.5, 18, 2.4, 1.6, "Steel", bevel=0.5)
    antenna(m, 10, -2, 17, 22, "Steel")


def _cracked_tablet(m):
    screen_device(m, "Char", 24, 17, 0.9)
    for a, l in ((25, 9), (-40, 7), (70, 5)):
        m.box(1, 1, 0.95, l, 0.2, 0.06, "CleanWhite", yaw=a, bevel=0)


def _kettle(m):
    m.cyl(0, 0, 9, 9, 16, "Steel", seg=24, top=7.5)
    m.cyl(0, 0, 17.5, 7.5, 1.2, "Steel", seg=24, top=6)
    m.ball(0, 0, 18.5, 1.6, "Char")
    m.cyl(9, 0, 12, 1.6, 10, "Steel", seg=10, pitch=-50, top=0.9)
    m.ring(-9, 0, 13, 4.5, 1.0, "Char", axis="y")


def _scrap_brass(m):
    for i in range(14):
        a = i * 2.4
        m.cyl(3.5 * math.cos(a) * (i % 3), 3.5 * math.sin(a) * (i % 3), 0.7 + (i // 5) * 1.3, 0.55, 4.6, "GoldMetal", seg=10,
              pitch=90, yaw=i * 37)


def _cig_carton(m):
    m.box(0, 0, 3, 27, 10, 6, "CleanWhite", bevel=0.4)
    m.box(0, 0, 3, 27.3, 4, 6.3, "ClothRed", bevel=0)


def _coffee_tin(m):
    m.cyl(0, 0, 7, 6, 14, "FreightOchre", seg=24)
    m.cyl(0, 0, 14.3, 6.1, 0.8, "Steel", seg=24)
    m.cyl(0, 0, 7, 6.05, 5, "Char", seg=24)


def _battery_pack(m):
    m.box(0, 0, 4, 16, 9, 8, "Char", bevel=1.0)
    m.box(0, 4.6, 4, 12, 0.3, 3, "Green", bevel=0)
    for x in (-4, 4):
        m.cyl(x, 0, 8.6, 1.1, 1.4, "Steel", seg=10)


def _magazines(m):
    for i, c in enumerate(("CarBlue", "CarRed", "CleanWhite", "FreightOchre")):
        m.box(0, 0, 0.4 + i * 0.75, 21, 28, 0.7, c, yaw=i * 7 - 10, bevel=0.1)


def _paperback(m):
    book(m, "ClothOchre", w=11, d=17, t=2.4)


def _card_deck(m):
    m.box(0, 0, 4.5, 6.4, 2.0, 9, "ClothRed", bevel=0.3)
    m.box(0, 1.05, 5.5, 4, 0.1, 4, "CleanWhite", bevel=0)
    for i in range(4):
        m.box(6 + i * 0.6, 0, 0.1 + i * 0.12, 6.3, 8.8, 0.1, "CleanWhite", yaw=i * 9, bevel=0)


def _painkillers(m):
    m.cyl(0, 0, 4.5, 2.8, 9, "ClothOchre", seg=18)
    m.cyl(0, 0, 9.6, 2.9, 1.8, "CleanWhite", seg=18)
    m.cyl(0, 0, 4.5, 2.85, 4.5, "CleanWhite", seg=18)


def _old_coins(m):
    coins(m, "Steel", 5)
    m.cyl(5.5, 1, 0.25, 2.2, 0.45, "Rust", seg=20)
    m.cyl(2.5, 5, 0.25, 2.0, 0.45, "GoldMetal", seg=20)


def _paste_jewels(m):
    chain(m, "Steel", radius=8, pendant="ShopGlass")


def _spark_plugs(m):
    for i, y in enumerate((-3, 3)):
        m.cyl(0, y, 2.5, 1.0, 5, "CleanWhite", seg=12)
        m.cyl(0, y, 5.8, 1.4, 1.6, "Steel", seg=6)
        m.cyl(0, y, 7.6, 0.8, 2, "Steel", seg=12)


def _lighter(m):
    m.box(0, 0, 3, 3.8, 1.3, 6, "Steel", bevel=0.4)
    m.box(0, 0, 6.6, 3.8, 1.3, 1.2, "Steel", bevel=0.3)
    m.cyl(1, 0, 6.7, 0.6, 1.4, "Char", seg=10, axis="y")


def _rye(m):
    bottle(m, "WarmWood", "Paint", "Char", h=30, r=4.2)


def _gin(m):
    bottle(m, "ShopGlass", "CleanWhite", "ClothRed", h=29, r=4.0, square=True)


def _cigar_box(m):
    m.box(0, 0, 3, 22, 14, 6, "WarmWood", bevel=0.5)
    m.box(0, 0, 6.2, 22.4, 14.4, 0.6, "WarmWood", bevel=0.2)
    m.box(0, 7.25, 3.5, 8, 0.2, 2.5, "GoldMetal", bevel=0)
    m.cyl(4, -3, 7.6, 0.9, 13, "Wood", axis="x", seg=12)


def _antibiotics(m):
    m.box(0, 0, 3, 12, 7, 6, "CleanWhite", bevel=0.4)
    m.box(-3.5, 3.55, 3, 2.4, 0.1, 0.7, "Green", bevel=0).box(-3.5, 3.55, 3, 0.7, 0.1, 2.4, "Green", bevel=0)
    for i in range(3):
        m.cyl(8 + i * 2.4, 0, 2.5, 0.9, 5, "FreightOchre", seg=12)
        m.cyl(8 + i * 2.4, 0, 5.4, 0.95, 0.8, "CleanWhite", seg=12)


def _diag_kit(m):
    case(m, "CleanWhite", "ClothRed", w=28, d=10, h=20)


def _headset(m):
    for y in (-8, 8):
        m.cyl(0, y, 0, 4, 2.6, "Char", axis="y", seg=20)
        m.cyl(0, y * 0.86, 0, 3.2, 1.2, "Fabric", axis="y", seg=20)
    for i in range(9):
        a = math.radians(-80 + i * 20)
        m.box(0, 9.5 * math.sin(a), 3 + 9 * math.cos(a), 3, 2.2, 1.2, "Char", roll=-(-80 + i * 20), bevel=0.3)
    m.cyl(3, -9, -2, 0.4, 9, "Char", seg=8, pitch=70)


def _smartphone(m):
    screen_device(m, "Char", 7.4, 15, 0.8, bezel=0.4)
    m.cyl(-2.4, 5.6, -0.05, 0.6, 0.2, "Glass", seg=12)


def _pocket_camera(m):
    m.box(0, 0, 3.2, 3, 10, 6.4, "Steel", bevel=0.6)
    lens(m, 1.5, 3.2, 2.0, 1.8)
    m.box(-0.2, 3.4, 6.6, 1.2, 1.6, 0.4, "Char", bevel=0.1)


def _console(m):
    m.box(0, 0, 3, 26, 18, 6, "CleanWhite", bevel=1.2)
    m.box(0, 0, 6.05, 18, 14, 0.2, "Char", bevel=0)
    m.box(13.1, 4, 2.4, 0.2, 6, 1, "Char", bevel=0)
    m.ball(16, -10, 2, 3.2, "Char", ry=5, rz=1.8)


def _car_stereo(m):
    m.box(0, 0, 2.6, 6, 18, 5.2, "Char", bevel=0.4)
    m.box(3.05, 0, 3.2, 0.2, 9, 1.4, "GlowBlue", bevel=0)
    m.cyl(3.1, -6.5, 2.6, 1.3, 0.8, "Steel", axis="x", seg=16)


# Rings are modelled 6x size: at true size they sit inside the camera's near clip and come out blank.
def _silver_ring(m):
    m.ring(0, 0, 0, 6.0, 1.5, "Steel", axis="y")
    m.cyl(0, 0, 7.5, 2.7, 2.4, "ShopGlass", seg=8, top=0.9)


def _earrings(mat, gem):
    def build(m):
        for y in (-2, 2):
            m.ring(0, y, 2, 0.6, 0.12, mat, axis="y")
            m.ball(0, y, 0.4, 0.5, gem)
            m.cyl(0, y, 1.0, 0.08, 1.0, mat, seg=6)
    return build


def _perfume(m):
    m.box(0, 0, 4, 7, 4, 8, "ShopGlass", bevel=1.2)
    m.cyl(0, 0, 8.6, 0.8, 1.2, "GoldMetal", seg=12)
    m.ball(0, 0, 10, 1.6, "GoldMetal", rz=1.2)


def _compass(m):
    m.cyl(0, 0, 0.8, 3.5, 1.6, "GoldMetal", seg=28)
    m.cyl(0, 0, 1.65, 3.0, 0.1, "CleanWhite", seg=28)
    m.box(0, 0, 1.75, 0.5, 4.6, 0.08, "ClothRed", bevel=0)
    m.ring(0, 4, 0.8, 0.8, 0.22, "GoldMetal", axis="x")


def _binoculars(m):
    for y in (-3.2, 3.2):
        m.cyl(0, y, 3, 2.6, 12, "Char", axis="x", seg=18)
        m.cyl(-6.3, y, 3, 1.9, 1.4, "Rubber", axis="x", seg=18)
        m.cyl(6.2, y, 3, 2.3, 0.3, "Glass", axis="x", seg=18)
    m.box(0, 0, 3, 4, 4, 2, "Char", bevel=0.4)


def _multitool(m, body="Steel", grip="ClothRed"):
    m.box(0, 0, 0.8, 10, 2.4, 1.6, body, bevel=0.3)
    m.box(0, 0, 0.8, 9, 2.5, 1.0, grip, bevel=0.2)
    m.box(7.5, 0.3, 0.8, 6, 1.2, 0.3, body, yaw=12, bevel=0.1)
    m.box(-6, -0.4, 0.8, 4, 0.8, 0.3, body, yaw=-20, bevel=0.05)


def _gun_oil(m):
    m.cyl(0, 0, 6, 3.2, 12, "Green", seg=18)
    m.cyl(0, 0, 12.6, 3.2, 1.2, "Steel", seg=18, top=1.2)
    m.cyl(0, 0, 15, 0.4, 4, "Steel", seg=8)
    m.cyl(0, 0, 6, 3.25, 4, "FreightOchre", seg=18)


def _cleaning_kit(m):
    m.box(0, 0, 2, 22, 10, 4, "Fabric", bevel=1.4)
    m.box(0, 0, 4.1, 22, 0.8, 0.4, "Char", bevel=0)
    for i in range(3):
        m.cyl(0, -8 - i * 1.5, 0.6, 0.5, 24, "Steel" if i else "WarmWood", axis="x", seg=8)
    m.cyl(13, -9.5, 0.6, 0.9, 2.5, "Fabric", axis="x", seg=10)


def _cards(cover):
    def build(m):
        for i in range(6):
            m.box(i * 0.4, -i * 0.3, 0.15 + i * 0.32, 6.3, 8.8, 0.3, cover if i % 2 else "CleanWhite", yaw=i * 6, bevel=0.05)
        m.box(0, 0, 2.3, 6.6, 9.1, 0.4, "ShopGlass", bevel=0.1)
    return build


def _comics(m):
    for i, c in enumerate(("CarRed", "FreightOchre", "CarBlue")):
        m.box(i * 1.2, i * 0.8, 0.2 + i * 0.4, 17, 26, 0.35, c, yaw=i * 8 - 6, bevel=0.05)


def _carved(m):
    figure(m, "WarmWood", 0.9)


def _laptop(m):
    m.box(0, 0, 0.8, 32, 22, 1.6, "Steel", bevel=0.6)
    m.box(0, 2, 1.65, 28, 11, 0.1, "Char", bevel=0)
    m.box(0, -10.8, 11.5, 32, 1.0, 21, "Steel", roll=12, bevel=0.5)
    m.box(0, -10.2, 11.5, 29, 0.1, 18, "ShopGlass", roll=12, bevel=0)


def _graphics_card(m):
    m.box(0, 0, 2, 27, 11, 4, "Char", bevel=0.8)
    m.box(0, 0, 0.1, 27, 11, 0.4, "Green", bevel=0)
    for x in (-7, 7):
        m.cyl(x, 0, 4.1, 4.6, 0.4, "Steel", seg=24)
        m.cyl(x, 0, 4.4, 1.4, 0.5, "Char", seg=16)
    m.box(-14, 0, 2, 1, 12, 5, "Steel", bevel=0.2)


def _pro_camera(m):
    m.box(0, 0, 5, 7, 14, 10, "Char", bevel=1.2)
    m.box(0, -5, 6, 7.5, 4, 11, "Rubber", bevel=1.4)
    lens(m, 3.5, 5, 3.6, 9)
    m.box(-1, 2, 10.6, 4, 4, 1.6, "Char", bevel=0.5)


def _dash_cam(m):
    m.box(0, 0, 2.5, 4, 8, 5, "Char", bevel=0.8)
    lens(m, 2, 2.5, 1.4, 1.2)
    m.cyl(-2, 0, 6.5, 0.8, 4, "Char", seg=10)
    m.cyl(-2, 0, 8.6, 2.2, 0.4, "Char", seg=16)


def _gps(m):
    m.box(0, 0, 1.2, 14, 9, 2.4, "Char", bevel=0.7)
    m.box(0.5, 0, 2.45, 10, 7.6, 0.1, "GlowBlue", bevel=0)
    m.box(-6, 0, 1.2, 2.5, 9.2, 2.6, "Rubber", bevel=0.6)


def _rangefinder(m):
    m.box(0, 0, 3.5, 12, 6, 7, "Green", bevel=1.4)
    lens(m, 6, 4.2, 1.8, 2.0)
    m.cyl(-6.6, 0, 4.2, 1.5, 1.4, "Rubber", axis="x", seg=16)
    m.box(-2, 0, 7.4, 3, 1.4, 0.8, "Char", bevel=0.2)


def _scope(body, glow):
    def build(m):
        m.cyl(0, 0, 4, 2.4, 22, body, axis="x", seg=20)
        m.cyl(10, 0, 4, 3.2, 6, body, axis="x", seg=20, top=2.4)
        m.cyl(13.1, 0, 4, 2.9, 0.3, glow, axis="x", seg=20)
        m.cyl(-11, 0, 4, 2.0, 3, "Rubber", axis="x", seg=20)
        m.box(0, 0, 7.2, 6, 3, 2.4, body, bevel=0.6)
        m.box(0, 0, 1.2, 10, 2, 1.6, "Steel", bevel=0.3)
    return build


def _surgical(m):
    case(m, "Steel", "Char", w=30, d=9, h=18, handle=False)
    m.box(0, -4.6, 9, 6, 0.2, 6, "CleanWhite", bevel=0).box(0, -4.7, 9, 4, 0.1, 1.2, "ClothRed", bevel=0)
    m.box(0, -4.7, 9, 1.2, 0.1, 4, "ClothRed", bevel=0)


def _vaccine(m):
    m.box(0, 0, 3, 24, 14, 6, "CleanWhite", bevel=1.2)
    m.box(0, 0, 6.05, 21, 11, 0.2, "Felt", bevel=0)
    for i in range(5):
        m.cyl(-8 + i * 4, 0, 8, 1.0, 5, "ShopGlass", seg=12)
        m.cyl(-8 + i * 4, 0, 10.8, 1.05, 0.9, "CarBlue", seg=12)


def _whisky(m):
    bottle(m, "WarmWood", "Paint", "GoldMetal", h=28, r=4.5, square=True)
    m.box(4.6, 0, 6, 0.25, 7.2, 2.2, "GoldMetal", bevel=0)


def _knife(m):
    m.prism([(0, 0), (16, 0.2), (18, 1.6), (0, 2.6)], 0, 0, 0, 0.5, "Steel")
    m.box(-0.6, 0, 1.3, 1.2, 1.6, 4.0, "GoldMetal", bevel=0.3)
    m.box(-6.5, 0, 1.3, 11, 1.6, 2.4, "WarmWood", bevel=0.8)


def _signed_card(m):
    m.box(0, 0, 0.6, 9, 12, 1.2, "Char", bevel=0.3)
    m.box(0, 0, 1.25, 7.4, 10.4, 0.1, "CleanWhite", bevel=0)
    m.box(0, 1, 1.32, 6, 6, 0.05, "CarBlue", bevel=0)
    m.box(0.5, -3.5, 1.33, 4.5, 0.25, 0.05, "Char", yaw=15, bevel=0)


def _statuette(m):
    figure(m, "Marble", 1.2)


def _pro_multitool(m):
    _multitool(m, "Char", "Steel")


def _field_stove(m):
    m.cyl(0, 0, 4, 6, 8, "Steel", seg=22)
    m.cyl(0, 0, 8.6, 7, 1.2, "Char", seg=22)
    for i in range(3):
        a = math.radians(i * 120)
        m.box(5 * math.cos(a), 5 * math.sin(a), 9.8, 4, 1, 1.6, "Steel", yaw=i * 120, bevel=0.2)
    m.cyl(10, 0, 3, 1.2, 8, "CarRed", axis="x", seg=12)


def _diamond_ring(m):
    m.ring(0, 0, 0, 6.0, 1.45, "GoldMetal", axis="y")
    m.cyl(0, 0, 7.5, 2.1, 2.4, "GoldMetal", seg=6)
    m.cyl(0, 0, 10.5, 4.2, 4.2, "CarWhite", seg=8, top=1.5)
    m.cyl(0, 0, 13.5, 3.3, 1.8, "CarWhite", seg=8)


def _sapphire(m):
    chain(m, "GoldMetal", radius=8, pendant="CarBlue")


def _chronograph(m):
    watch(m, "GoldMetal", "WarmWood", face="Char", bezel="GoldMetal")
    for a in (0, 120, 240):
        m.cyl(0.9 * math.cos(math.radians(a)), 0.9 * math.sin(math.radians(a)), 1.82, 0.45, 0.06, "GoldMetal", seg=12)


def _cipher_drive(m):
    m.box(0, 0, 0.8, 9, 3, 1.6, "Char", bevel=0.4)
    m.box(4.8, 0, 0.8, 1.6, 1.6, 0.6, "Steel", bevel=0.1)
    m.box(-1, 0, 1.62, 5, 1.2, 0.1, "GlowBlue", bevel=0)


def _sat_phone(m):
    m.box(0, 0, 8, 6, 2.8, 16, "Char", bevel=0.9)
    m.box(0, 1.45, 11, 4.4, 0.1, 4, "Glass", bevel=0)
    for i in range(3):
        for j in range(3):
            m.box(-1.4 + j * 1.4, 1.45, 3.2 + i * 1.6, 1.0, 0.15, 1.0, "Steel", bevel=0.05)
    m.cyl(2, 0, 20, 1.2, 9, "Char", seg=12)


def _ballistic_pc(m):
    m.box(0, 0, 2, 34, 24, 4, "Green", bevel=1.8)
    m.box(0, 2, 4.05, 30, 12, 0.1, "Char", bevel=0)
    m.box(0, -12, 14, 34, 2.2, 23, "Green", roll=12, bevel=1.5)
    m.box(0, -10.8, 14, 28, 0.1, 18, "ShopGlass", roll=12, bevel=0)
    for x in (-17, 17):
        for y in (-12, 12):
            m.box(x, y, 2, 3, 3, 4.4, "Rubber", bevel=0.8)


def _rare_coins(m):
    m.box(0, 0, 1, 16, 10, 2, "Char", bevel=0.6)
    m.box(0, 0, 2.05, 15, 9, 0.1, "Felt", bevel=0)
    for i in range(3):
        for j in range(2):
            m.cyl(-5 + i * 5, -2.2 + j * 4.4, 2.3, 1.7, 0.4, "GoldMetal" if (i + j) % 2 == 0 else "Steel", seg=20)


def _gold_idol(m):
    m.box(0, 0, 1.5, 9, 9, 3, "Char", bevel=0.5)
    m.cyl(0, 0, 8, 3.4, 10, "GoldMetal", seg=14, top=2.4)
    m.ball(0, 0, 15.5, 3.0, "GoldMetal", rz=3.4)
    for s in (-1, 1):
        m.ball(0, s * 3.6, 9, 1.2, "GoldMetal", rz=3.0)
    m.ball(2.7, -1, 16, 0.5, "CarRed").ball(2.7, 1, 16, 0.5, "CarRed")


def _painting(m):
    m.box(0, 0, 18, 3, 46, 36, "GoldMetal", bevel=1.0)
    m.box(1.4, 0, 18, 0.3, 40, 30, "HotelCream", bevel=0)
    m.box(1.6, 0, 11, 0.2, 40, 14, "Grass", bevel=0)
    m.box(1.6, 0, 24, 0.2, 40, 14, "Blue", bevel=0)
    m.ball(1.7, 8, 25, 3.5, "GlowWarm", ry=3.5, rz=3.5)
    m.prism([(0, 0), (6, 9), (12, 0)], 1.7, -10, 10, 0.2, "Cliff")


def _cognac(m):
    m.ball(0, 0, 9, 8.5, "WarmWood", rz=8.5)
    m.cyl(0, 0, 18, 1.6, 4, "WarmWood", seg=14)
    m.ball(0, 0, 21.5, 2.6, "ShopGlass")
    m.cyl(0, 0, 9, 8.6, 1.5, "GoldMetal", seg=24)


def _drone_controller(m):
    m.box(0, 0, 1.8, 18, 10, 3.6, "Char", bevel=1.4)
    for x in (-6, 6):
        m.cyl(x, -1, 4.3, 0.5, 2, "Steel", seg=8)
        m.ball(x, -1, 5.4, 0.9, "Rubber")
    m.box(0, 5, 7, 12, 1, 7.5, "Char", roll=-20, bevel=0.5)
    m.box(0, 4.6, 7, 10.6, 0.1, 6, "GlowBlue", roll=-20, bevel=0)
    antenna(m, 8.5, 4, 3, 6)


def _jammer(m, glow="GlowGreen", antennas=5, body="Char"):
    m.box(0, 0, 5, 24, 14, 10, body, bevel=1.4)
    for i in range(antennas):
        antenna(m, -9 + i * 18 / max(1, antennas - 1), 4, 10, 14 + (i % 2) * 4)
    m.box(12.1, 0, 6, 0.2, 10, 1.2, glow, bevel=0)
    for i in range(4):
        m.box(-6 + i * 4, -7.1, 4, 2.6, 0.3, 6, "Steel", bevel=0)


def _microscope(m):
    m.box(0, 0, 1.2, 12, 10, 2.4, "CleanWhite", bevel=0.8)
    m.box(-4, 0, 10, 3, 4, 16, "CleanWhite", roll=0, bevel=0.6)
    m.cyl(1, 0, 15, 1.8, 11, "Char", seg=16, pitch=-30)
    m.cyl(-2, 0, 21, 1.1, 4, "Char", seg=14, pitch=-30)
    m.box(2, 0, 6, 7, 6, 0.8, "Char", bevel=0.2)
    m.cyl(4, 0, 9, 0.9, 3, "Steel", seg=12)


def _vr(m):
    m.box(0, 0, 5, 9, 18, 10, "CleanWhite", bevel=3)
    m.box(4.6, 0, 5, 0.3, 15, 6, "Char", bevel=0)
    m.ring(-9, 0, 5, 9, 1.2, "Char", axis="z")


def _gold_record(m):
    m.box(0, 0, 16, 2, 34, 34, "WarmWood", bevel=0.8)
    m.box(1.05, 0, 16, 0.1, 31, 31, "Char", bevel=0)
    m.cyl(1.3, 0, 17, 12, 0.3, "GoldMetal", axis="x", seg=40)
    m.cyl(1.5, 0, 17, 3.5, 0.2, "ClothRed", axis="x", seg=24)
    m.box(1.3, 0, 3.5, 0.2, 14, 2, "GoldMetal", bevel=0)


def _bonds(m):
    for i in range(5):
        m.box(i * 0.3, i * 0.2, 0.2 + i * 0.25, 22, 30, 0.22, "Paint", yaw=i * 2 - 4, bevel=0)
    m.box(0, 0, 0.7, 23, 3, 1.6, "ClothRed", bevel=0.2)
    m.cyl(5, 9, 1.5, 2.2, 0.4, "GoldMetal", seg=20)


def _platinum(m):
    m.prism([(-9, 0), (9, 0), (7.5, 4.5), (-7.5, 4.5)], 0, 0, 0, 7, "Steel")
    m.box(0, 0, 4.55, 8, 3, 0.1, "CleanWhite", bevel=0)


def _heirloom(m):
    chain(m, "GoldMetal", links=26, radius=9, pendant="CarRed")
    for a in (60, 120, 240, 300):
        r = math.radians(a)
        m.cyl(9 * math.cos(r), 11.25 * math.sin(r), 0.4, 0.8, 0.9, "CarWhite", seg=8, top=0.3)


def _diamond_watch(m):
    watch(m, "Steel", "Steel", face="CarBlue", bezel="CarWhite")


def _dagger(m):
    m.prism([(0, -1.4), (20, 0), (0, 1.4)], 0, 0, 1.4, 0.5, "Steel")
    m.box(-0.8, 0, 1.4, 1.6, 1.6, 7, "GoldMetal", bevel=0.4)
    m.box(-6, 0, 1.4, 9, 1.6, 2.2, "GoldMetal", bevel=0.8)
    m.ball(-11, 0, 1.4, 1.4, "GoldMetal")
    for x in (-4, -7.5):
        m.ball(x, 0.85, 1.4, 0.6, "CarRed")
    m.ball(-0.8, 0.85, 1.4, 0.7, "CarBlue")


def _mask(m):
    # Faces +Y, towards the picture camera.
    m.ball(0, 0, 0, 9, "GoldMetal", ry=7, rz=11)
    for x in (-3, 3):
        m.ball(x, 7.6, 2.5, 2.2, "Char", ry=1.6, rz=1.0)
    m.box(0, 9.4, -1.5, 1.6, 2.6, 4, "GoldMetal", bevel=0.6)
    m.box(0, 8.0, -6, 4.5, 1.0, 1.0, "Char", bevel=0.3)
    m.ball(0, 8.2, 8, 0.9, "Green")


def _egg(m):
    m.box(0, 0, 1.5, 7, 7, 3, "WarmWood", bevel=0.6)
    m.ball(0, 0, 9.5, 4.2, "GoldMetal", rz=5.6)
    m.ring(0, 0, 9.5, 4.25, 0.3, "CarWhite")
    for i in range(6):
        a = math.radians(i * 60)
        m.ball(4.0 * math.cos(a), 4.0 * math.sin(a), 11.5, 0.6, "CarRed")
        m.ball(3.6 * math.cos(a + 0.5), 3.6 * math.sin(a + 0.5), 7.0, 0.5, "Green")


def _ew_rig(m):
    _jammer(m, "GlowBlue", 3, "Armour")
    m.cyl(-3, -2, 24, 5, 0.6, "Steel", seg=24, pitch=60)
    m.cyl(-3, -2, 20, 0.5, 8, "Steel", seg=8)
    m.box(0, -7.2, 7, 14, 0.3, 4, "Char", bevel=0)


def _flawless(m):
    m.cyl(0, 0, 3, 5.5, 2.2, "CarWhite", seg=10)
    m.cyl(0, 0, 0.9, 5.5, 2.0, "CarWhite", seg=10, top=0.2, pitch=180)
    m.cyl(0, 0, 4.4, 5.5, 1.0, "CarWhite", seg=10, top=3.6)
    m.box(0, 0, -2, 14, 14, 0.6, "Felt", bevel=0.2)


# Cargo cases

def _ration_crate(m):
    crate(m, "Wood", 50, 34, 30)
    stencil(m, 0, 15, 24, 9, "ClothOchre", 17.2)


def _cash_duffel(m):
    m.cyl(0, 0, 13, 13, 46, "ClothTeal", axis="x", seg=22)
    for x in (-23.5, 23.5):
        m.cyl(x, 0, 13, 13.2, 1.2, "Rubber", axis="x", seg=22)
    m.box(0, 0, 26, 30, 1.2, 0.8, "Steel", bevel=0)
    m.box(4, 0, 27, 12, 8, 3, "NoteGreen", yaw=8, bevel=0.3)
    for x in (-9, 9):
        m.ring(x, 0, 27.5, 4, 0.8, "Rubber", axis="x")


def _footlocker(m):
    m.box(0, 0, 12, 60, 32, 24, "Green", bevel=1.5)
    m.box(0, 0, 24.5, 61, 33, 2, "Green", bevel=0.8)
    for x in (-29.5, 29.5):
        for y in (-15.5, 15.5):
            m.box(x, y, 12, 3, 3, 25, "Steel", bevel=0.5)
    m.box(0, 16.4, 20, 5, 0.8, 5, "Steel", bevel=0.3)
    stencil(m, -14, 12, 16, 5, "CleanWhite", 16.1)


def _electronics_crate(m):
    case(m, "Char", "Steel", w=48, d=30, h=26)
    stencil(m, 0, 12, 18, 6, "FreightOchre", 15.2)


def _liquor_crate(m):
    crate(m, "WarmWood", 44, 30, 22, slats=3)
    for i in range(3):
        for j in range(2):
            m.cyl(-14 + i * 14, -7 + j * 14, 25, 1.5, 10, "Green" if (i + j) % 2 else "WarmWood", seg=10)
            m.cyl(-14 + i * 14, -7 + j * 14, 30.5, 1.7, 1.2, "GoldMetal", seg=10)


def _ammo_crate(m):
    m.box(0, 0, 13, 36, 18, 26, "Green", bevel=1.2)
    m.box(0, 0, 26.5, 37, 19, 2, "Green", bevel=0.6)
    m.box(0, 0, 29, 12, 3, 2, "Char", bevel=0.5)
    m.box(18.5, 0, 22, 1.5, 8, 6, "Steel", bevel=0.3)
    stencil(m, 0, 14, 22, 6, "FreightOchre", 9.2)


def _spares_crate(m):
    crate(m, "FreightOchre", 56, 38, 34)
    m.cyl(10, 0, 37, 6, 4, "Rubber", seg=20)
    m.box(-12, 4, 36.5, 14, 4, 3, "Steel", yaw=25, bevel=0.5)


def _courier_case(m):
    case(m, "Steel", "Char", w=44, d=11, h=32)
    for x in (-12, 12):
        m.box(x, 5.8, 29, 3.2, 0.8, 2.4, "GoldMetal", bevel=0.2)


def _field_safe(m):
    m.box(0, 0, 18, 36, 34, 36, "Char", bevel=1.5)
    # Door on +Y, the side the picture camera sees.
    m.box(0, 17.6, 18, 28, 1.2, 30, "Armour", bevel=0.8)
    m.cyl(-4, 18.6, 22, 3.6, 1.4, "GoldMetal", axis="y", seg=24)
    m.box(6, 18.6, 16, 1.6, 1.4, 10, "Steel", bevel=0.4)


def _bullion_crate(m):
    crate(m, "Wood", 52, 36, 18, slats=2)
    for i in range(3):
        for j in range(2):
            m.prism([(-7, 0), (7, 0), (5.8, 3.4), (-5.8, 3.4)], -15 + i * 15, -8 + j * 16, 18, 6, "GoldMetal")


def _command_safe(m):
    m.box(0, 0, 25, 44, 42, 50, "Armour", bevel=2.0)
    m.box(0, 21.6, 25, 34, 1.4, 42, "Steel", bevel=1.0)
    m.box(6, 22.5, 32, 10, 0.4, 5, "GlowGreen", bevel=0)
    for i in range(3):
        for j in range(3):
            m.box(-10 + j * 3.6, 22.5, 18 + i * 3.6, 2.6, 0.6, 2.6, "Char", bevel=0.2)
    m.cyl(6, 22.6, 20, 3.2, 1.2, "GoldMetal", axis="y", seg=20)


# Kit: ammo, plates, medical, keys, fuses, tools and trade stock (fronts face +Y, the picture camera's side)

def _ammo_box(box, round_r, round_h, tip, case_mat="GoldMetal", rows=3, cols=4):
    """An open card box of standing rounds, with a few loose ones in front."""
    def build(m):
        step = round_r * 2.5
        w, d = cols * step + 1.6, rows * step + 1.6
        h = round_h * 0.55
        m.box(0, 0, h / 2, w, d, h, box, bevel=0.3)
        m.box(0, 0, h * 0.5, w + 0.2, d * 0.35, h * 0.4, "CleanWhite", bevel=0)
        m.box(0, -d / 2 - 0.2, h + h * 0.6, w, 0.4, h * 1.2, box, roll=-18, bevel=0.2)  # flap folded back
        for i in range(cols):
            for j in range(rows):
                x, y = -w / 2 + 0.8 + step * (i + 0.5), -d / 2 + 0.8 + step * (j + 0.5)
                m.cyl(x, y, round_h * 0.4 + 0.3, round_r, round_h * 0.8, case_mat, seg=14)
                m.cyl(x, y, round_h * 0.9 + 0.3, round_r * 0.92, round_h * 0.2, tip, seg=14, top=round_r * 0.35)
        for k, (x, a) in enumerate(((-step, 20), (step * 0.8, -35))):
            y = d / 2 + round_r * 2.4
            m.cyl(x, y, round_r, round_r, round_h * 0.8, case_mat, axis="x", seg=14, yaw=a)
        return m
    return build


def _shells(m):
    w, d = 22, 13
    m.box(0, 0, 4, w, d, 8, "ClothRed", bevel=0.4)
    m.box(0, 0, 4, w + 0.2, d * 0.3, 3, "CleanWhite", bevel=0)
    for i in range(4):
        for j in range(2):
            x, y = -7.5 + i * 5, -3 + j * 6
            m.cyl(x, y, 10, 2.2, 6, "CarRed", seg=16)
            m.cyl(x, y, 7.6, 2.3, 1.6, "GoldMetal", seg=16)
    for x, a in ((-6, 15), (6, -25)):
        m.cyl(x, d / 2 + 3.5, 2.3, 2.2, 8, "CarRed", axis="x", seg=16, yaw=a)
        m.cyl(x - 3.6 * math.cos(math.radians(a)), d / 2 + 3.5 - 3.6 * math.sin(math.radians(a)), 2.3, 2.3, 1.6, "GoldMetal",
              axis="x", seg=16, yaw=a)


def _plate_set(m):
    # Two curved armour plates, one lying, one leaning on it, with a strap.
    for k, (y, z, roll) in enumerate(((0, 1.2, 0), (5, 12, -62))):
        for i in range(5):
            x = -10 + i * 5
            m.box(x, y, z - abs(i - 2) * 0.7 * (1 if k == 0 else 0), 5.2, 30, 2.2, "Armour", yaw=0, roll=roll,
                  pitch=(i - 2) * 6, bevel=0.6)
    m.box(0, 0, 2.6, 27, 4, 0.6, "Char", bevel=0.1)
    m.box(0, 11, 12.5, 18, 0.4, 5, "ClothOchre", roll=-62, bevel=0)


def _field_dressing(m):
    m.box(0, 0, 5, 26, 14, 10, "CleanWhite", bevel=2.5)
    m.box(0, 0, 10.2, 26.4, 2, 0.6, "Char", bevel=0.2)
    m.box(0, 7.1, 5.5, 7, 0.3, 2.2, "ClothRed", bevel=0).box(0, 7.1, 5.5, 2.2, 0.3, 7, "ClothRed", bevel=0)
    m.cyl(18, 3, 3, 3, 6, "ClothWhite", seg=18)
    m.cyl(18, 3, 3, 1.2, 6.2, "Char", seg=12)


def _ration_tins(m):
    for x, y, z in ((-5, 0, 0), (5, 1, 0), (0, 0.5, 8.2)):
        m.cyl(x, y, z + 4, 4.6, 8, "Steel", seg=22)
        m.cyl(x, y, z + 4, 4.65, 5, "Green", seg=22)
        m.box(x, y + 4.6, z + 4, 4, 0.2, 2.2, "CleanWhite", bevel=0)


def _copper_spool(m):
    # Reel along X so the camera sees the copper windings, not the flange.
    m.cyl(0, 0, 11, 8.5, 16, "Rust", axis="x", seg=28)
    for i in range(7):
        m.ring(-6.6 + i * 2.2, 0, 11, 8.4, 0.75, "Rust", axis="x")
    for x in (-8.6, 8.6):
        m.cyl(x, 0, 11, 11, 1.2, "WarmWood", axis="x", seg=28)
    m.cyl(0, 0, 11, 2, 19, "Char", axis="x", seg=12)
    m.cyl(2, 9, 0.6, 0.5, 14, "Rust", axis="x", seg=8, yaw=-20)


def _jerrycan(m):
    m.box(0, 0, 17, 32, 15, 34, "CarRed", bevel=2.0)
    m.box(0, 7.6, 17, 24, 0.6, 24, "CarRed", bevel=0.8)
    m.box(0, 7.9, 17, 18, 0.3, 2, "TailRed", yaw=0, roll=0, pitch=40, bevel=0).box(0, 7.9, 17, 18, 0.3, 2, "TailRed", pitch=-40, bevel=0)
    for x in (-8, 0, 8):
        m.box(x, 0, 36, 3, 4, 4, "CarRed", bevel=0.6)
    m.box(0, 0, 38.5, 20, 4, 2, "CarRed", bevel=0.6)
    m.cyl(12, 0, 36.5, 2.6, 4, "Steel", seg=14, pitch=-25)


def _gear(m, x, y, z, r, t, mat, teeth=10, axis="y"):
    m.cyl(x, y, z, r, t, mat, axis=axis, seg=24)
    m.cyl(x, y, z, r * 0.3, t + 0.3, "Char", axis=axis, seg=12)
    for i in range(teeth):
        a = math.radians(i * 360 / teeth)
        if axis == "y":
            m.box(x + (r + 0.6) * math.cos(a), y, z + (r + 0.6) * math.sin(a), 1.6, t, 1.4, mat, pitch=-math.degrees(a), bevel=0.2)
        else:
            m.box(x + (r + 0.6) * math.cos(a), y + (r + 0.6) * math.sin(a), z, 1.6, 1.4, t, mat, yaw=math.degrees(a), bevel=0.2)


def _machine_parts(m):
    m.box(0, 0, 2, 34, 24, 4, "FreightOchre", bevel=0.6)
    _gear(m, -6, 2, 12, 7, 2.4, "Steel", teeth=12)
    _gear(m, 8, -2, 5.2, 4.5, 1.8, "GoldMetal", teeth=9, axis="z")
    for i, (x, y) in enumerate(((10, 7), (13, 4), (-12, -7))):
        m.cyl(x, y, 5.5, 0.9, 5, "Steel", seg=10, pitch=80, yaw=i * 50)
        m.cyl(x, y, 6, 1.6, 1.4, "Steel", seg=6)


def _power_cell(m):
    m.cyl(0, 0, 12, 7, 24, "Char", seg=24)
    m.cyl(0, 0, 12, 7.1, 3, "GlowBlue", seg=24)
    for z in (4, 20):
        m.cyl(0, 0, z, 7.3, 1.2, "Steel", seg=24)
    m.cyl(0, 0, 25, 3, 2.4, "Steel", seg=16)
    m.box(0, 7.2, 16, 5, 0.3, 3, "FreightOchre", bevel=0)


def _issue_kit(m):
    m.box(0, 0, 9, 34, 20, 18, "ClothBlue", bevel=4)
    m.box(0, 0, 18.4, 34.4, 3, 1, "Char", bevel=0.3)
    m.box(0, 10.2, 9, 18, 0.6, 10, "ClothBlue", bevel=1)
    m.cyl(0, 10.7, 10, 3, 0.4, "GoldMetal", axis="y", seg=6)
    for x in (-10, 10):
        m.box(x, 0, 19.5, 2.4, 2, 3, "Char", bevel=0.4)


def _signal_module(m):
    m.box(0, 0, 5, 22, 14, 10, "Green", bevel=1)
    m.box(0, 7.1, 5, 18, 0.3, 7, "Char", bevel=0)
    for i in range(4):
        m.box(-6 + i * 4, 7.3, 6.5, 2.2, 0.3, 1.2, "GlowGreen" if i == 0 else "Steel", bevel=0)
    m.cyl(6, 7.6, 3, 1.4, 1.2, "Steel", axis="y", seg=14)
    antenna(m, -8, -3, 10, 16, "Char")


def _spotting_scope(m):
    lens(m, -10, 16, 3.6, 22, "Green")
    m.cyl(-13, 0, 16, 2.4, 6, "Char", axis="x", seg=14)
    for a in (0, 120, 240):
        r = math.radians(a)
        m.cyl(5 * math.cos(r), 5 * math.sin(r), 6.5, 0.7, 15, "Char", seg=8, yaw=a, pitch=20)
    m.box(0, 0, 13.5, 4, 4, 3, "Char", bevel=0.5)


def _trade_goods(m):
    m.ball(0, 0, 10, 15, "ClothOchre", ry=11, rz=10)
    m.ring(0, 0, 10, 13.5, 0.7, "Sand", axis="x")
    m.ring(-6, 0, 10, 12, 0.7, "Sand", axis="x")
    m.cyl(0, 0, 21, 2.5, 4, "ClothOchre", seg=10, top=4)


def _stone_pouch(m):
    m.ball(-5, -3, 3.6, 4.6, "ClothWine", ry=4, rz=3.6)
    m.cyl(-5, -3, 7.4, 1.3, 2, "ClothWine", seg=10, top=2)
    for i, (x, y, r, mat) in enumerate(((2, 1, 2.4, "CarRed"), (6.5, -1.5, 2.1, "CarBlue"), (1, 5.5, 2.0, "Green"), (6, 4.5, 1.8, "ShopGlass"))):
        m.cyl(x, y, 1.4, r, 1.8, mat, seg=8, top=r * 0.35)
        m.cyl(x, y, 2.75, r * 0.8, 0.9, mat, seg=8)


def _cash_brick(m):
    # Two by two by three bundles of notes, each with a paper band.
    for x in (-7.7, 7.7):
        for y in (-3.6, 3.6):
            for k in range(3):
                m.box(x, y, 1.5 + k * 3.1, 15, 7, 3, "NoteGreen", bevel=0.2)
            m.box(x, y, 4.6, 3, 7.2, 9.4, "CleanWhite", bevel=0)


def _gold_stack(m):
    for x, y, z in ((-7.5, -4, 0), (7.5, -4, 0), (-7.5, 4, 0), (7.5, 4, 0), (0, -4, 3.4), (0, 4, 3.4)):
        m.box(x, y, z + 1.7, 14, 7, 3.4, "GoldMetal", bevel=1.0)
        m.box(x, y, z + 3.45, 11, 5, 0.1, "GoldMetal", bevel=0)


def _cut_gems(m):
    m.box(0, 0, 0.6, 24, 18, 1.2, "Felt", bevel=0.3)
    for x, y, r, mat in ((-6, -2, 4.2, "CarRed"), (5, -3, 3.6, "CarBlue"), (0, 5, 3.2, "Green"), (8, 5, 2.4, "ShopGlass")):
        m.cyl(x, y, 2.4, r, 2.4, mat, seg=8, top=r * 0.55)
        m.cyl(x, y, 0.9 + 0.3, r, 0.8, mat, seg=8, top=r * 0.6, pitch=180)


def _decoder(m):
    m.box(0, 0, 2.5, 13, 20, 5, "Char", bevel=1)
    m.box(0, 3.5, 5.05, 9, 7, 0.1, "GlowGreen", bevel=0)
    for i in range(3):
        for j in range(3):
            m.box(-3 + i * 3, -2.5 - j * 2.6, 5.2, 2.2, 1.8, 0.5, "Steel", bevel=0.2)
    for x, mat in ((-3, "CarRed"), (3, "Char")):
        m.cyl(x, 12, 2, 0.4, 8, mat, axis="y", seg=8)
        m.box(x, 16.5, 2, 1.6, 2.4, 1.2, "Steel", bevel=0.2)


def _hack_tablet(m):
    m.box(0, 0, 1.2, 26, 18, 2.4, "Rubber", bevel=1.2)
    m.box(0, 0, 2.45, 22, 14, 0.1, "Glass", bevel=0)
    m.box(-3, 2, 2.55, 12, 0.5, 0.05, "GlowGreen", bevel=0).box(-4, -1, 2.55, 10, 0.5, 0.05, "GlowGreen", bevel=0)
    for x in (-12.5, 12.5):
        for y in (-8.5, 8.5):
            m.box(x, y, 1.2, 3.2, 3.2, 2.8, "FreightOchre", bevel=0.8)
    m.cyl(10, 11, 1.2, 0.5, 6, "Char", axis="y", seg=8)


def _breach_charge(m):
    m.box(0, 0, 1.5, 30, 10, 3, "Green", bevel=0.6)
    m.prism([(-15, 0), (15, 0), (0, 5)], 0, 0, 3, 8, "Green")
    m.box(0, 5.3, 1.5, 22, 0.4, 1.4, "FreightOchre", bevel=0)
    m.box(-10, 0, 5.5, 6, 5, 4, "Char", bevel=0.6)
    m.box(-10, 2.6, 6.5, 2, 0.3, 1, "GlowEmber", bevel=0)
    m.cyl(-4, 0, 7, 0.4, 9, "CarRed", axis="x", seg=8)


def _key(tag):
    def build(m):
        m.ring(-6, 0, 0.6, 4, 1.1, "GoldMetal" if tag == "GlowGold" else "Steel")
        m.box(3, 0, 0.6, 14, 2.2, 1.2, "Steel", bevel=0.3)
        for x, h in ((5, 3), (7.5, 2), (10, 3.5)):
            m.box(x, -1.1 - h / 2, 0.6, 1.8, h, 1.2, "Steel", bevel=0.2)
        m.ring(-12, 0, 0.6, 2, 0.4, "Steel")
        m.box(-18, 0, 0.6, 7, 4.6, 0.8, tag, yaw=-15, bevel=0.6)
        m.cyl(-15.5, 0.6, 1.1, 0.7, 0.4, "Char", seg=10)
        return m
    return build


def _medical_cargo(m):
    case(m, "CleanWhite", "Steel", w=44, d=16, h=30)
    m.box(0, 8.2, 15, 12, 0.3, 4, "ClothRed", bevel=0).box(0, 8.2, 15, 4, 0.3, 12, "ClothRed", bevel=0)


def _weapon_case(m):
    m.box(0, 0, 4, 70, 26, 8, "Char", bevel=1.5)
    m.box(0, 0, 8.2, 70.4, 26.4, 0.6, "Rubber", bevel=0.2)
    for x in (-24, 0, 24):
        m.box(x, 13.4, 5, 4, 1, 3, "Steel", bevel=0.3)
    m.box(0, 13.8, 2, 16, 2, 1.6, "Char", bevel=0.4)
    stencil(m, -20, 4, 14, 3, "FreightOchre", 13.2)


def _ember_spirit(m):
    bottle(m, "TailRed", "TailRed", "GoldMetal", h=28, r=4.4, square=True)
    m.box(0, 4.55, 9.8, 6.4, 0.3, 7, "FreightOchre", bevel=0)  # label on the camera side
    m.box(0, 4.75, 9.8, 4, 0.2, 1.2, "Char", bevel=0)


def _armoury_crate(m):
    _footlocker(m)
    stencil(m, 14, 12, 12, 8, "FreightOchre", 16.1)


def _fuse(band):
    def build(m):
        m.cyl(0, 0, 0, 3.2, 16, "CleanWhite", axis="x", seg=20)
        m.cyl(0, 0, 0, 3.3, 3, band, axis="x", seg=20)
        for x in (-8.5, 8.5):
            m.cyl(x, 0, 0, 3.5, 2, "Steel", axis="x", seg=20)
            m.box(x + (2 if x > 0 else -2), 0, 0, 2.6, 0.6, 5, "Steel", bevel=0.1)
        m.box(0, 0, -3.6, 26, 9, 1, "Char", bevel=0.3)
        return m
    return build


ITEMS = {
    "AmmoLight": _ammo_box("FreightOchre", 0.9, 3.2, "GoldMetal"),
    "AmmoHeavy": _ammo_box("Green", 1.1, 6.0, "Rust", rows=2, cols=4),
    "AmmoShell": _shells, "PlateSet": _plate_set, "MedKit": _field_dressing, "Rations": _ration_tins,
    "Wire": _copper_spool, "FuelCan": _jerrycan, "PartsCrate": _machine_parts, "PowerCell": _power_cell,
    "BlueforKit": _issue_kit, "SignalModule": _signal_module, "FieldOptics": _spotting_scope, "TradeGoods": _trade_goods,
    "Jewellery": _stone_pouch, "CashBrick": _cash_brick, "GoldBar": _gold_stack, "CutGems": _cut_gems,
    "Decoder": _decoder, "HackTablet": _hack_tablet, "BreachCharge": _breach_charge,
    "KeyGreen": _key("GlowGreen"), "KeyBlue": _key("GlowBlue"), "KeyPurple": _key("GlowPurple"), "KeyGold": _key("GlowGold"),
    "MedicalCargo": _medical_cargo, "WeaponCase": _weapon_case, "ArmouryCrate": _armoury_crate,
    "EmberSpirit": _ember_spirit,
    "FuseT1": _fuse("Green"), "FuseT2": _fuse("CarBlue"), "FuseT3": _fuse("ClothOchre"), "FuseRed": _fuse("CarRed"),
    "ScrapBag": _scrap_bag, "DeadRadio": _dead_radio, "CrackedTablet": _cracked_tablet, "Kettle": _kettle,
    "ScrapBrass": _scrap_brass, "CigCarton": _cig_carton, "CoffeeTin": _coffee_tin, "BatteryPack": _battery_pack,
    "Magazines": _magazines, "Paperback": _paperback, "CardDeck": _card_deck, "Painkillers": _painkillers,
    "OldCoins": _old_coins, "PasteJewels": _paste_jewels, "SparkPlugs": _spark_plugs, "Lighter": _lighter,
    "RyeBottle": _rye, "GinBottle": _gin, "CigarBox": _cigar_box, "Antibiotics": _antibiotics, "DiagKit": _diag_kit,
    "Headset": _headset, "Smartphone": _smartphone, "PocketCamera": _pocket_camera, "Console": _console,
    "CarStereo": _car_stereo, "SilverRing": _silver_ring, "SilverEarrings": _earrings("Steel", "ShopGlass"),
    "Perfume": _perfume, "Compass": _compass, "Binoculars": _binoculars, "Multitool": _multitool, "GunOil": _gun_oil,
    "CleaningKit": _cleaning_kit, "TradingCards": _cards("CarBlue"), "Comics": _comics, "CarvedFigure": _carved,
    "Laptop": _laptop, "GraphicsCard": _graphics_card, "ProCamera": _pro_camera, "DashCam": _dash_cam, "GpsUnit": _gps,
    "Rangefinder": _rangefinder, "NightScope": _scope("Green", "GlowGreen"),
    "Wristwatch": lambda m: watch(m, "Steel", "Fabric"), "GoldChain": lambda m: chain(m, "GoldMetal"),
    "GoldEarrings": _earrings("GoldMetal", "GoldMetal"), "SurgicalKit": _surgical, "VaccineCase": _vaccine,
    "AgedWhisky": _whisky, "CollectorKnife": _knife, "SignedCard": _signed_card, "Statuette": _statuette,
    "ProMultitool": _pro_multitool, "FieldStove": _field_stove,
    "DiamondRing": _diamond_ring, "SapphireNecklace": _sapphire, "Chronograph": _chronograph,
    "CipherDrive": _cipher_drive, "SatPhone": _sat_phone, "ThermalScope": _scope("Char", "GlowEmber"),
    "BallisticPC": _ballistic_pc, "RareCoins": _rare_coins, "GoldIdol": _gold_idol, "Painting": _painting,
    "Cognac": _cognac, "DroneController": _drone_controller, "Jammer": _jammer, "Microscope": _microscope,
    "VrHeadset": _vr, "AmethystCase": lambda m: gem_tray(m, "GlowPurple"),
    "EmeraldCase": lambda m: gem_tray(m, "Green"), "GoldRecord": _gold_record,
    "BearerBonds": _bonds, "PlatinumBar": _platinum, "HeirloomNecklace": _heirloom, "DiamondWatch": _diamond_watch,
    "JewelledDagger": _dagger, "AncientMask": _mask, "RubyCase": lambda m: gem_tray(m, "CarRed", "WarmWood"),
    "JewelledEgg": _egg, "EwRig": _ew_rig, "FlawlessDiamond": _flawless,
    "RationCrate": _ration_crate, "CashDuffel": _cash_duffel, "Footlocker": _footlocker,
    "ElectronicsCrate": _electronics_crate, "LiquorCrate": _liquor_crate, "AmmoCrate": _ammo_crate,
    "SparesCrate": _spares_crate, "CourierCase": _courier_case, "FieldSafe": _field_safe,
    "BullionCrate": _bullion_crate, "CommandSafe": _command_safe,
}


def models(mats):
    for item_id, build in ITEMS.items():
        name = "SM_LOI_" + item_id
        if not wanted(name):
            continue
        m = Model()
        build(m)
        m.save(name, mats, False)
