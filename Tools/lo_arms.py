"""LAST OUT: weapons, armor, the items behind them and the unlock tree. All names, shapes and numbers are our own.

Weapon models: grip at the origin, barrel along +Y, up is +Z (same as the template weapons).
"""
import math

import unreal

import lo_gear
import lo_real
from lo_materials import log
from lo_model import Model, wanted


def reddot(m, y, z, w, l, h):
    """Open red-dot sight centred on (0, y, z): a thin frame you can see through, with a glowing dot at the front.
    A solid block hid the target in sights view (2026-12-11)."""
    t = 0.35
    m.box(0, y, z - h / 2 + t / 2, w, l, t, "Char", bevel=0)
    for s in (-1, 1):
        m.box(s * (w / 2 - t / 2), y, z, t, l, h, "Char", bevel=0)
    m.box(0, y + l / 2 - t / 2, z + h / 2 - t / 2, w, t, t, "Char", bevel=0)
    m.ball(0, y + l / 2 - t, z, 0.22, "GlowEmber")
    return m


def scope(m, y, z, r, l, staves=12, cross=True):
    """Open scope tube along +Y centred on (0, y, z): staves round a hollow middle, a thin cross at the far end."""
    t = max(0.3, r * 0.22)
    for i in range(staves):
        a = 2 * math.pi * i / staves
        m.box(math.cos(a) * (r - t / 2), y, z + math.sin(a) * (r - t / 2), t, l, 2 * math.pi * r / staves + 0.1, "Char", pitch=math.degrees(a), bevel=0)
    if cross:
        far = y + l / 2 - t
        m.box(0, far, z, 2 * r - 2 * t, 0.15, 0.12, "Char", bevel=0).box(0, far, z, 0.12, 0.15, 2 * r - 2 * t, "Char", bevel=0)
        m.ball(0, far - 0.1, z, 0.18, "GlowEmber")
    return m


def pistol(mark):
    m = Model()
    m.box(0, 7, 6.5, 2.6, 19, 3.4, "Steel", bevel=0.5).box(0, 6, 3.6, 2.4, 16, 2.6, "Char", bevel=0.4)
    m.box(0, -0.5, -2, 2.4, 4.6, 11, "Char", pitch=0, roll=12, bevel=0.6).box(0, 4.4, 0.4, 1.0, 5, 0.8, "Char", bevel=0)
    for i in range(5):
        m.box(0, -1.4 + i * 0.9, 6.8, 2.8, 0.35, 2.6, "Char", bevel=0)
    m.box(0, 15.6, 8.6, 0.6, 1, 0.9, "GlowEmber", bevel=0).box(0, -1.4, 8.6, 1.6, 0.9, 0.9, "Char", bevel=0)
    if mark > 1:
        reddot(m, 2, 9.6, 2.4, 4, 2.4)
    if mark > 2:
        m.cyl(0, 22, 6.6, 1.7, 13, "Char", axis="y", seg=16).box(0, 0.2, -9.5, 2.0, 3.8, 5, "FreightOchre", roll=12, bevel=0.4)
    return m


def smg(mark):
    m = Model()
    m.box(0, 10, 5.5, 4.0, 34, 6.2, "Char", bevel=0.7).cyl(0, 32, 6, 1.1, 14, "Steel", axis="y", seg=12)
    m.box(0, 0, -2.6, 2.8, 4.8, 12, "Char", roll=10, bevel=0.6).box(0, 11, -6.5, 2.4, 4.0, 20 if mark > 2 else 15, "Steel", roll=-6, bevel=0.4)
    m.box(0, 22, 1.4, 3.2, 8, 3, "FreightTeal", bevel=0.6)
    for z in (3.2, 7.2):
        m.cyl(0, -15, z, 0.6, 20, "Steel", axis="y", seg=8)
    m.box(0, -25, 4.5, 3.2, 1.8, 9, "Rubber", bevel=0.5)
    for i in range(6):
        m.box(2.05, 4 + i * 3.4, 6, 0.3, 1.6, 2.2, "Steel", bevel=0)
    if mark > 1:
        reddot(m, 8, 10.4, 2.6, 6, 3.2)
    if mark > 2:
        m.cyl(0, 43, 6, 2.0, 16, "Char", axis="y", seg=18)
    return m


def shotgun(mark):
    m = Model()
    m.box(0, 6, 5.2, 3.8, 24, 6.4, "Steel", bevel=0.8).cyl(0, 42, 7, 1.5, 54, "Char", axis="y", seg=16).cyl(0, 36, 3.8, 1.4, 42, "Steel", axis="y", seg=14)
    m.box(0, 32, 3.8, 4.4, 14, 4.4, "Wood", bevel=1.1)
    for i in range(6):
        m.box(0, 27 + i * 2.2, 3.8, 4.8, 0.7, 4.0, "Char", bevel=0.1)
    m.box(0, -14, 1.4, 3.4, 24, 8, "Wood", roll=8, bevel=1.4).box(0, -2, -1.0, 2.6, 5, 9, "Wood", roll=24, bevel=0.8).box(0, -26.5, -0.6, 3.6, 2, 10, "Rubber", roll=8, bevel=0.5)
    m.ball(0, 68, 8.9, 0.6, "GlowEmber")
    if mark > 1:
        for i in range(5):
            m.cyl(2.8, -1 + i * 3, 5, 1.0, 6, "Rust", seg=10)
    if mark > 2:
        reddot(m, 6, 10.2, 2.4, 6, 2.6).box(0, 44, 9.2, 3.0, 36, 0.8, "Char", bevel=0)
    return m


def rifle(mark):
    m = Model()
    m.box(0, 6, 6, 4.0, 28, 8, "FreightOchre" if mark > 2 else "Char", bevel=0.8).box(0, 30, 7, 4.2, 24, 6, "Char", bevel=0.8)
    for i in range(5):
        for x in (-2.15, 2.15):
            m.box(x, 22 + i * 4.2, 7, 0.3, 2.6, 2.2, "Steel", bevel=0)
    m.cyl(0, 50, 7.4, 1.0, 20, "Steel", axis="y", seg=12).cyl(0, 60, 7.4, 1.6, 5, "Char", axis="y", seg=12)
    m.box(0, -1, -3, 2.8, 5, 12, "Char", roll=14, bevel=0.6)
    for i in range(5):
        m.box(0, 11 + i * 0.5 * i, -2 - i * 3.2, 2.4, 6.2, 3.5, "Steel", roll=-4 * i, bevel=0.3)
    m.box(0, -18, 5, 3.2, 22, 5, "Char", bevel=0.8).box(0, -24, 2, 3.0, 10, 8, "Char", bevel=0.8).box(0, -30, 3.4, 3.4, 1.6, 12, "Rubber", bevel=0.5)
    m.box(0, 12, 11, 2.0, 40, 1.4, "Char", bevel=0)
    if mark > 1:
        scope(m, 6, 14.4, 2.4, 11).box(0, 28, 1.6, 2.4, 3, 8, "Char", bevel=0.5)
    if mark > 2:
        m.cyl(0, 70, 7.4, 2.1, 18, "Char", axis="y", seg=18)
    return m


def marksman(mark):
    m = Model()
    m.box(0, 4, 5.4, 4.2, 34, 7, "Green", bevel=1.0).box(0, 30, 5.0, 4.0, 26, 5, "Green", bevel=1.0).cyl(0, 60, 7.4, 1.3, 58, "Steel", axis="y", seg=14)
    m.cyl(0, 90, 7.4, 2.0, 9, "Char", axis="y", seg=12).box(0, -2, -2.4, 3.0, 6, 11, "Green", roll=16, bevel=0.9)
    m.box(0, -20, 4.6, 3.4, 26, 6, "Green", bevel=1.0).box(0, -28, 0.6, 3.2, 12, 7, "Green", bevel=1.0).box(0, -34.4, 2.4, 3.8, 1.8, 14, "Rubber", bevel=0.6)
    m.box(0, 12, -2, 2.6, 8, 8, "Char", bevel=0.4).cyl(3.6, 2, 6.6, 0.6, 5, "Steel", axis="x", seg=8).ball(6.4, 2, 6.6, 1.2, "Char")
    scope(m, 6, 14, 2.2, 26, cross=False)
    scope(m, 21, 14, 3.1, 8, staves=16)
    for y in (-1, 13):
        m.box(0, y, 11, 2.4, 2, 3, "Steel", bevel=0)
    if mark > 1:
        for s in (-1, 1):
            m.cyl(s * 5, 44, -4, 0.8, 20, "Char", seg=8, roll=0, pitch=s * 28)
    if mark > 2:
        m.cyl(0, 104, 7.4, 2.4, 20, "Char", axis="y", seg=18)
    return m


def lmg(mark):
    """Belt-fed light machine gun: long ribbed barrel, box magazine under the receiver, folding bipod, carry handle."""
    m = Model()
    m.box(0, 8, 6, 4.6, 36, 8.4, "Char", bevel=0.9).box(0, 36, 7, 4.4, 20, 6, "Green", bevel=0.8)
    m.cyl(0, 62, 7.6, 1.5, 44, "Steel", axis="y", seg=14).cyl(0, 86, 7.6, 2.0, 6, "Char", axis="y", seg=14)
    for i in range(7):
        m.cyl(0, 48 + i * 3.2, 7.6, 2.0, 1.0, "Char", axis="y", seg=14)
    m.box(0, 10, -4.5, 7.0, 11, 12, "Green", bevel=1.0).box(3.7, 10, -4.5, 0.4, 8, 8, "Char", bevel=0)
    m.box(0, -2, -2.6, 3.0, 5, 11, "Char", roll=14, bevel=0.6).box(0, -20, 5, 3.6, 24, 6, "Green", bevel=0.9)
    m.box(0, -28, 1.6, 3.4, 10, 9, "Green", bevel=0.9).box(0, -33.6, 3, 3.8, 1.8, 13, "Rubber", bevel=0.5)
    m.box(0, 6, 12.4, 1.4, 14, 1.2, "Char", bevel=0)
    if mark == 1:  # the rear post would stand in front of the scope
        m.box(0, 6, 15.2, 1.4, 1.4, 5, "Steel", bevel=0)
    for s in (-1, 1):
        m.cyl(s * 3.4, 70, 1, 0.6, 16, "Steel", seg=8, pitch=s * 24)
    if mark > 1:
        scope(m, 16, 14.4, 2.4, 11)
    if mark > 2:
        m.cyl(0, 92, 7.6, 2.5, 10, "Char", axis="y", seg=18).box(0, 36, 11, 4.6, 20, 1.2, "FreightOchre", bevel=0)
    return m


def revolver(mark):
    m = Model()
    m.box(0, 9, 6.6, 2.4, 16, 2.8, "Steel", bevel=0.6).cyl(0, 17, 6.6, 1.2, 14, "Steel", axis="y", seg=14)
    m.cyl(0, 3.4, 4.6, 3.0, 5, "Steel", axis="y", seg=10).box(0, 0, 2, 2.4, 7, 5, "Steel", bevel=0.5)
    m.box(0, -3.5, -3, 2.6, 4.4, 11, "WarmWood", roll=16, bevel=0.9).box(0, 1, 0.2, 0.9, 4, 0.8, "Char", bevel=0)
    m.box(0, -1.6, 8.6, 1.0, 1.6, 1.2, "Char", bevel=0).box(0, 23.4, 8.2, 0.6, 1.0, 1.0, "GlowEmber", bevel=0)
    if mark > 1:
        reddot(m, 10, 9.8, 2.0, 5, 3.2)
    if mark > 2:
        m.cyl(0, 30, 6.6, 1.8, 12, "Char", axis="y", seg=16)
    return m


def pdw(mark):
    m = Model()
    m.box(0, 4, 4.5, 4.2, 30, 9, "Char", bevel=1.6).box(0, 10, 0, 3.4, 8, 6, "Char", bevel=1.2)
    m.box(0, 16, 9.6, 3.2, 16, 1.6, "Steel", bevel=0).cyl(0, 22, 5.6, 1.0, 8, "Steel", axis="y", seg=10)
    m.box(0, 4, 10.4, 2.6, 12, 2.2, "FreightTeal", bevel=0.6).box(0, -10, 3, 4.4, 4, 10, "Rubber", bevel=0.6)
    if mark > 1:
        reddot(m, 6, 13.4, 2.4, 5, 3)
    if mark > 2:
        m.cyl(0, 32, 5.6, 2.0, 14, "Char", axis="y", seg=16)
    return m


def autoshotgun(mark):
    m = Model()
    m.box(0, 8, 5.4, 4.4, 30, 7.6, "Char", bevel=1.0).cyl(0, 36, 6.6, 1.6, 26, "Steel", axis="y", seg=14)
    m.box(0, 30, 3.4, 4.2, 14, 4.4, "Green", bevel=1.0).box(0, 12, -4, 4.0, 7, 10, "Steel", roll=-8, bevel=0.6)
    m.box(0, -1, -2.6, 3.0, 5, 11, "Char", roll=14, bevel=0.6).box(0, -18, 4.6, 3.6, 22, 6, "Green", bevel=1.0)
    m.box(0, -28, 2.4, 3.8, 2, 11, "Rubber", bevel=0.5).ball(0, 49.6, 8.4, 0.6, "GlowEmber")
    if mark > 1:
        reddot(m, 8, 10.6, 2.4, 6, 3)
    if mark > 2:
        m.box(0, 12, -9.5, 4.2, 7.4, 6, "Steel", roll=-8, bevel=0.6).cyl(0, 54, 6.6, 2.2, 10, "Char", axis="y", seg=16)
    return m


def dmr(mark):
    m = Model()
    m.box(0, 6, 5.6, 3.8, 32, 7, "WarmWood", bevel=1.0).box(0, 34, 6.2, 3.6, 22, 5, "WarmWood", bevel=1.0)
    m.cyl(0, 60, 7, 1.2, 40, "Steel", axis="y", seg=12).box(0, 10, -2, 2.8, 6, 7, "Steel", bevel=0.4)
    m.box(0, -1, -2.6, 3.0, 5, 11, "WarmWood", roll=14, bevel=0.6).box(0, -20, 4.6, 3.4, 26, 6.4, "WarmWood", bevel=1.0)
    m.box(0, -33.4, 3, 3.6, 1.8, 12, "Rubber", bevel=0.5).box(0, 8, 9.8, 1.8, 20, 1.2, "Char", bevel=0)
    scope(m, 8, 13.4, 2.0, 20, cross=False)
    scope(m, 19, 13.4, 2.6, 4, staves=16)
    if mark > 1:
        m.box(0, 10, -7, 2.8, 6, 5, "Steel", bevel=0.4)
    if mark > 2:
        m.cyl(0, 86, 7, 2.2, 16, "Char", axis="y", seg=16)
    return m


def battlerifle(mark):
    m = Model()
    m.box(0, 6, 6, 4.4, 30, 8.4, "FreightOchre", bevel=0.9).box(0, 32, 7, 4.2, 22, 6, "FreightOchre", bevel=0.9)
    m.cyl(0, 52, 7.4, 1.2, 22, "Steel", axis="y", seg=12).box(0, 10, -4, 3.0, 6, 11, "Char", roll=-6, bevel=0.5)
    m.box(0, -1, -3, 2.8, 5, 12, "Char", roll=14, bevel=0.6).box(0, -18, 5, 3.4, 22, 6, "FreightOchre", bevel=0.9)
    m.box(0, -28, 2.6, 3.6, 2, 12, "Rubber", bevel=0.5).box(0, 14, 11, 2.0, 34, 1.4, "Char", bevel=0)
    if mark > 1:
        reddot(m, 8, 13.6, 2.6, 6, 3.4).box(0, 30, 1.4, 2.4, 3, 8, "Char", bevel=0.5)
    if mark > 2:
        m.box(0, 10, -10, 3.0, 6.6, 6, "Char", roll=-6, bevel=0.5).cyl(0, 68, 7.4, 2.2, 14, "Char", axis="y", seg=16)
    return m


def meshes(mats):
    for name, make in (("Latch", lo_real.pistol), ("Wasp", smg), ("Dockhammer", shotgun), ("Corvid", lo_real.rifle), ("Ridgeline", marksman), ("Breakwater", lmg),
                       ("Warden", revolver), ("Hornet", pdw), ("Bullhorn", autoshotgun), ("Longhand", dmr), ("Rampart", battlerifle)):
        for mark in (1, 2, 3):
            mesh = "SM_LO_{}{}".format(name, mark)
            if wanted(mesh):
                m = make(mark)
                m.save_real(mesh, mats, False) if isinstance(m, lo_real.Real) else m.save(mesh, mats, False, 35)


# Where the eye sits when aiming down the sights, in mesh space (barrel along +Y): (y, z) with iron sights, then
# (y, z) once mark 2 adds its red dot or scope. y is a few cm behind the rear sight; z is the sight line: the top of
# the rear notch and front post, or the middle of the optic, from the model code above (rebuilt 2026-12-11).
# None means: measure it from the mesh bounds.
SIGHTS = {
    "Latch": ((-6, 12.4), (-6, 13.8)), "Wasp": ((-10, 8.6), (0, 10.4)), "Dockhammer": ((-6, 9.2), (-6, 9.2)),
    "Corvid": ((-4, 17.3), (-4, 17.3)), "Ridgeline": ((-12, 14.0), (-12, 14.0)), "Breakwater": ((2, 17.7), (12, 14.4)),
    "Warden": ((-6, 9.0), (5, 9.8)), "Hornet": ((-4, 11.5), (1, 13.4)), "Bullhorn": ((-9, 9.2), (3, 10.6)),
    "Longhand": ((-6, 13.4), (-6, 13.4)), "Rampart": ((-4, 11.7), (3, 13.6)),
}
SIGHT_MARK = {"Dockhammer3": (-2, 10.2)}  # the shotgun gets its red dot only at mark 3


def sights():
    """A "Sight" socket on every gun, X along the barrel, Z up. The character puts the camera there in sights view."""
    done = []
    for name, (iron, optic) in SIGHTS.items():
        for mark in (1, 2, 3):
            path = "/Game/LastOut/Meshes/SM_LO_{}{}".format(name, mark)
            mesh = unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
            if not mesh:
                continue
            at = SIGHT_MARK.get(name + str(mark)) or (optic if mark > 1 and optic else iron)
            if at is None:  # template gun: the sight line is near the top of the receiver, behind its middle
                bb = mesh.get_bounding_box()
                at = (bb.min.y + (bb.max.y - bb.min.y) * 0.3, bb.max.z - 1.0)
            old = mesh.find_socket("Sight")  # the socket list itself is protected from Python
            while old:
                mesh.remove_socket(old)
                old = mesh.find_socket("Sight")
            mesh.modify()
            s = unreal.StaticMeshSocket(mesh)  # outer = the mesh, or the socket is dropped on save
            s.set_editor_property("socket_name", "Sight")
            s.set_editor_property("relative_location", unreal.Vector(0, at[0], at[1]))
            s.set_editor_property("relative_rotation", unreal.Rotator(roll=0, pitch=0, yaw=90))  # X along the barrel (+Y)
            mesh.add_socket(s)
            unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
            done.append("{}{} {:.0f},{:.1f}".format(name, mark, at[0], at[1]))
    log("gun sights: {} ({})".format(len(done), "; ".join(done)))


def armor(mats, f):
    """Four vests and three helmets, cut from the same body as the older clothing."""
    y, rx, ry, top, front, back, chest = f["y"], f["rx"], f["ry"], f["top"], f["front"], f["back"], f["chest"]
    for tier, cloth, trim in ((1, "Sand", "Char"), (2, "ClothBlue", "White"), (3, "Char", "FreightOchre"), (4, "ClothWine", "Char")):
        name = "SM_LO_Armor{}".format(tier)
        if not wanted(name):
            continue
        m = Model()
        t = 1.2 + tier * 0.5
        lo_gear.wrap(m, cloth, 110 - tier * 2, 149, 16.5 + tier * 0.4, t)
        lo_gear.wrap(m, trim, 112, 115, 17.0 + tier * 0.4, t + 0.35)
        if tier > 1:
            m.box(0, front + t + 1.0, chest - 1, 21, 3, 22, cloth, bevel=1.3).box(0, back - t - 1.0, chest - 1, 23, 3, 26, cloth, bevel=1.3)
            for i in range(tier + 1):
                m.box(-5.5 * tier * 0.5 + i * 5.5, front + t + 4, chest - 18, 4.8, 3.6, 10, trim, bevel=0.7)
        if tier > 2:
            for s in (-1, 1):
                m.box(s * 17, (front + back) / 2, chest + 15, 10, 13, 5, cloth, roll=0, pitch=s * 24, bevel=1.4).box(s * 8, front + t + 3.6, chest + 8, 5, 2, 8, trim, bevel=0.5)
        if tier > 3:
            m.ring(0, (front + back) / 2 + 1, chest + 20, 10.5, 2.6, cloth).box(0, front + t + 1.4, 102, 15, 2.6, 13, cloth, bevel=1.2)
        m.save(name, mats, False)
    for tier, shell in ((1, "CarBlue"), (2, "Green"), (3, "Char")):
        name = "SM_LO_Helm{}".format(tier)
        if not wanted(name):
            continue
        m = Model()
        m.ball(0, y, top - 5, rx + 2.2 + tier * 0.4, shell, ry=ry + 2.2 + tier * 0.4, rz=9 + tier * 0.8, steps=18)
        for s in (-1, 1):
            m.box(s * (rx + 1.6), y, top - 13, 2.0 + tier * 0.4, 8, 8, "Char", bevel=0.8)
        if tier > 1:
            m.box(0, y + ry + 2.4, top - 3, 6, 3, 5, "Steel", bevel=0.5).box(0, y, top + 5.4 + tier * 0.3, 4, 12, 1.2, "Char", bevel=0.3)
        if tier > 2:
            m.ball(0, y + ry * 0.5, top - 13.5, rx + 1.6, "Glass", ry=ry * 0.86, rz=6.5, steps=14).box(0, y + ry + 2.8, top - 20, 12, 3, 5, "Char", bevel=1.0)
        m.save(name, mats, False)


# ---------------------------------------------------------------- Data

TINTS = ((0.1, 0.11, 0.12), (0.03, 0.16, 0.12), (0.03, 0.1, 0.3), (0.3, 0.11, 0.02), (0.3, 0.015, 0.05))


def gear_item(name, text, w, h, value, tier, **more):
    row = {"Name": name, "DisplayName": text, "GridSize": {"X": w, "Y": h}, "BaseValue": value, "BackpackRows": 0, "bSellable": True,
           "Color": dict(zip("RGBA", TINTS[tier] + (1.0,))), "Icon": "", "Tier": tier}
    row.update(more)
    return row


# id, name, slot, grid, ammo, pellets, then per mark: tier, value, damage, interval, magazine, range, reload, spread
# Tiers (owner, 2026-12-05): base guns common, Mk2 uncommon, Mk3 epic; the Ridgeline marksman rifle and the Breakwater LMG legendary.
GUNS = [
    ("Latch", "Latch P9", "Sidearm", (2, 1), "AmmoLight", 1, [(0, 70, 24, 0.22, 12, 7000, 1.5, 0.5), (1, 220, 26, 0.19, 15, 7500, 1.3, 0.35), (3, 700, 29, 0.17, 20, 8500, 1.2, 0.25)]),
    ("Wasp", "Wasp SMG", "Primary", (3, 1), "AmmoLight", 1, [(0, 160, 18, 0.1, 25, 6000, 2.0, 1.3), (1, 480, 19, 0.09, 30, 6500, 1.8, 0.9), (3, 1300, 21, 0.08, 40, 7500, 1.7, 0.7)]),
    ("Dockhammer", "Dockhammer", "Primary", (4, 1), "AmmoShell", 8, [(0, 190, 12, 0.9, 5, 3200, 2.8, 3.4), (1, 560, 13, 0.8, 7, 3600, 2.5, 2.8), (3, 1500, 14, 0.6, 8, 4200, 2.3, 2.4)]),
    ("Corvid", "Corvid Rifle", "Primary", (4, 2), "AmmoHeavy", 1, [(0, 650, 30, 0.13, 25, 12000, 2.4, 0.55), (1, 1600, 32, 0.12, 30, 13500, 2.1, 0.35), (3, 3600, 35, 0.11, 40, 15000, 2.0, 0.25)]),
    ("Ridgeline", "Ridgeline", "Primary", (5, 1), "AmmoHeavy", 1, [(4, 1300, 72, 0.95, 5, 22000, 2.9, 0.12), (4, 2800, 82, 0.8, 8, 25000, 2.6, 0.06), (4, 4800, 92, 0.65, 10, 30000, 2.4, 0.03)]),
    ("Breakwater", "Breakwater LMG", "Primary", (5, 2), "AmmoHeavy", 1, [(4, 2800, 27, 0.075, 100, 14000, 4.6, 0.9), (4, 4100, 29, 0.07, 120, 15000, 4.2, 0.7), (4, 5800, 31, 0.065, 150, 16000, 3.8, 0.55)]),
    # More families (round 35): revolver, PDW, auto shotgun, DMR and battle rifle. Same tier rule as above.
    ("Warden", "Warden Revolver", "Sidearm", (2, 1), "AmmoHeavy", 1, [(0, 180, 40, 0.3, 6, 9000, 2.6, 0.3), (1, 520, 42, 0.28, 6, 9500, 2.4, 0.2), (3, 1500, 45, 0.26, 8, 10500, 2.2, 0.15)]),
    ("Hornet", "Hornet PDW", "Primary", (3, 1), "AmmoLight", 1, [(0, 240, 17, 0.07, 40, 6500, 2.2, 1.2), (1, 700, 18, 0.07, 50, 7000, 2.0, 0.9), (3, 1800, 19, 0.065, 60, 7800, 1.9, 0.7)]),
    ("Bullhorn", "Bullhorn Auto Shotgun", "Primary", (4, 1), "AmmoShell", 8, [(0, 300, 11, 0.35, 6, 3000, 3.0, 3.6), (1, 800, 12, 0.32, 8, 3400, 2.8, 3.0), (3, 2000, 13, 0.3, 10, 3800, 2.6, 2.6)]),
    ("Longhand", "Longhand DMR", "Primary", (5, 1), "AmmoHeavy", 1, [(0, 600, 48, 0.25, 10, 18000, 2.6, 0.2), (1, 1500, 52, 0.24, 15, 20000, 2.4, 0.12), (3, 3400, 56, 0.22, 20, 22000, 2.2, 0.08)]),
    ("Rampart", "Rampart Battle Rifle", "Primary", (4, 2), "AmmoHeavy", 1, [(0, 720, 36, 0.12, 20, 14000, 2.5, 0.5), (1, 1800, 38, 0.115, 25, 15000, 2.3, 0.35), (3, 3800, 40, 0.11, 30, 16000, 2.2, 0.25)]),
]
# Inventory icon per family (default: the slot's icon).
GUN_ICONS = {"Dockhammer": "Shotgun", "Bullhorn": "Shotgun", "Warden": "Pistol", "Latch": "Pistol"}
MARKS = ("", " Mk2", " Mk3")
# Detailed weapon-pack models (same grip-at-origin, barrel +Y layout as ours) for the SMG and rifle lines.
_PACK = "/Game/FPS_Weapon_Bundle/Weapons/Meshes/"
PACK_GUNS = {
    "Wasp1": _PACK + "SMG11/SM_SMG11_Nostock_Y", "Wasp2": _PACK + "SMG11/SM_SMG11_Y", "Wasp3": _PACK + "KA74U/SM_KA74U_Y",
    "Corvid1": _PACK + "Ka47/SM_KA47", "Corvid2": _PACK + "AR4/SM_AR4", "Corvid3": _PACK + "KA_Val/SM_KA_Val_Y",
}
# Eye point for sights on the pack meshes, which are kept out of git and carry no Sight socket: (along the barrel, up),
# a few cm behind the rear sight at the sight line, measured from each mesh's top profile (2026-12-11).
PACK_SIGHTS = {
    "Wasp1": (-11, 12.3), "Wasp2": (-3, 12.6), "Wasp3": (8, 14.0),
    "Corvid1": (16, 13.8), "Corvid2": (-3, 17.8), "Corvid3": (24, 13.0),
}


def items():
    rows = [
        gear_item("AmmoLight", "Light rounds", 1, 1, 1, 0, bSellable=False),
        gear_item("AmmoHeavy", "Heavy rounds", 1, 1, 2, 0, bSellable=False),
        gear_item("AmmoShell", "Shells", 1, 1, 3, 0, bSellable=False),
        gear_item("EmberSpirit", "Ember Spirit", 1, 2, 420, 2),
        gear_item("CutGems", "Cut Gemstones", 1, 1, 650, 3),
        gear_item("HaulPack", "Haul Pack", 2, 3, 320, 2, BackpackRows=5),
        gear_item("LongroadPack", "Longroad Pack", 3, 3, 1100, 3, BackpackRows=7),
        gear_item("ExpeditionPack", "Expedition Pack", 3, 4, 2600, 4, BackpackRows=9),
        # Breaching tools: used up on a door. Each takes this many points off its defence (the door level).
        gear_item("Decoder", "Lock Decoder", 1, 1, 180, 1, Breaching=1),
        gear_item("HackTablet", "Field Hack Tablet", 2, 1, 420, 2, Breaching=2),
        gear_item("BreachCharge", "Shaped Breaching Charge", 2, 1, 950, 3, Breaching=3),
        # Keys: dropped by jobs, used up in the lock of a keyed room.
        gear_item("KeyGreen", "Storeroom Key", 1, 1, 150, 1),
        gear_item("KeyPurple", "Strongroom Key", 1, 1, 600, 3),
        gear_item("KeyGold", "Vault Key", 1, 1, 1800, 4),
        # Cargo: sell sealed, or crack it on the house workbench for more. More cargo (and valuables) in lo_loot.py.
        gear_item("MedicalCargo", "Medical Cargo Case", 2, 2, 260, 1, bCargo=True),
        gear_item("WeaponCase", "Weapon Parts Case", 3, 2, 620, 2, bCargo=True),
        gear_item("ArmouryCrate", "Armoury Crate", 3, 3, 1500, 3, bCargo=True),
        # Security fuses: fitted in a house security box, each adds this much to the door defence.
        gear_item("FuseT1", "Security Fuse T1", 1, 1, 200, 1, Defence=1),
        gear_item("FuseT2", "Security Fuse T2", 1, 1, 520, 2, Defence=2),
        gear_item("FuseT3", "Security Fuse T3", 1, 2, 1250, 3, Defence=3),
        # Red fuse: gold key rooms only, never sold. One per box.
        gear_item("FuseRed", "Red Fuse", 1, 2, 3600, 4, Defence=5),
        # Vehicle papers: come with a bought vehicle. File them in a garage key box. Never sold.
        gear_item("PapersHauler", "Ridge Hauler Papers", 1, 2, 0, 1, bSellable=False),
        gear_item("PapersKestrel", "Kestrel Coupe Papers", 1, 2, 0, 2, bSellable=False),
        gear_item("PapersBulwark", "Bulwark Carrier Papers", 1, 2, 0, 3, bSellable=False),
        # House Plan crates: slotted into a house on its plan board (see LOPlan in LOBase.cpp for what each does).
        gear_item("PlanWorkbench", "Workbench Crate", 2, 2, 400, 1),
        gear_item("PlanToolWall", "Tool Wall Crate", 2, 2, 750, 2),
        gear_item("PlanAmmoCans", "Ammo Can Stack", 2, 1, 180, 1),
        gear_item("PlanWallLocker", "Wall Locker Crate", 2, 2, 450, 2),
        gear_item("PlanWeaponSafe", "Weapon Safe Crate", 2, 3, 1200, 3),
        gear_item("PlanCargoRack", "Cargo Rack Crate", 3, 2, 550, 2),
    ]
    for gid, name, slot, (w, h), ammo, pellets, marks in GUNS:
        for i, (tier, value, damage, interval, magazine, reach, reload, spread) in enumerate(marks):
            gun_id = "{}{}".format(gid, i + 1)
            worn = PACK_GUNS.get(gun_id, "SM_LO_" + gun_id)
            sight = PACK_SIGHTS.get(gun_id)
            more = {"SightOffset": {"X": 0, "Y": sight[0], "Z": sight[1]}} if sight else {}
            rows.append(gear_item(gun_id, name + MARKS[i], w, h, value, tier, Mark=i + 1, Slot=slot, WornMesh=worn, AmmoId=ammo, **more,
                                  IconName=GUN_ICONS.get(gid, "Pistol" if slot == "Sidearm" else "Rifle"),
                                  Damage=damage, Interval=interval, Pellets=pellets, Spread=spread, Range=reach, Magazine=magazine, ReloadSeconds=reload))
    # Five vests, common to legendary (round 36). The common Padded Vest wears the Canvas Rig's model for now.
    rows.append(gear_item("Armor0", "Padded Vest", 2, 2, 50, 0, Slot="Armor", WornMesh="SM_LO_Armor1", Protection=35))
    for tier, name, value, points in ((1, "Canvas Rig", 110, 60), (2, "Yard Plate", 420, 110), (3, "Wardbreaker", 1300, 170), (4, "Keepwall", 3200, 240)):
        rows.append(gear_item("Armor{}".format(tier), name, 2, 2 if tier < 3 else 3, value, tier, Slot="Armor", WornMesh="SM_LO_Armor{}".format(tier), Protection=points))
    for tier, name, value, points in ((1, "Bump Cap", 60, 30), (2, "Steel Shell", 260, 60), (3, "Ram Helm", 900, 100)):
        rows.append(gear_item("Helm{}".format(tier), name, 2, 2, value, tier, Slot="Helmet", WornMesh="SM_LO_Helm{}".format(tier), Protection=points))
    return rows


def unlocks():
    rows = []

    def add(name, text, branch, cell, cost, requires=(), item=None, price=0, quantity=1, district=0, runs=0, vehicle="None", recipe="None"):
        rows.append({"Name": name, "DisplayName": text, "Branch": branch, "Requires": list(requires), "District": district, "Extractions": runs, "Cost": cost,
                     "ItemId": item or "None", "Quantity": quantity, "Price": price, "VehicleId": vehicle, "RecipeId": recipe, "Cell": {"X": cell[0], "Y": cell[1]}})

    f = "Firearms"
    add("LightRounds", "Light rounds", f, (1, 0), 50, item="AmmoLight", price=20, quantity=30)
    add("Latch1", "Latch P9", f, (0, 1), 150, ["LightRounds"], "Latch1", 90)
    add("Latch2", "Latch P9 Mk2", f, (0, 2), 600, ["Latch1"], "Latch2", 280)
    add("Latch3", "Latch P9 Mk3", f, (0, 3), 2200, ["Latch2"], "Latch3", 850, district=2)
    add("Wasp1", "Wasp SMG", f, (1, 1), 400, ["LightRounds"], "Wasp1", 210)
    add("Wasp2", "Wasp SMG Mk2", f, (1, 2), 1300, ["Wasp1"], "Wasp2", 600, district=1)
    add("Wasp3", "Wasp SMG Mk3", f, (1, 3), 4500, ["Wasp2"], "Wasp3", 1600, district=2)
    add("Shells", "Shells", f, (2, 1), 120, ["LightRounds"], "AmmoShell", 30, 12)
    add("Dockhammer1", "Dockhammer", f, (2, 2), 500, ["Shells"], "Dockhammer1", 250)
    add("Dockhammer2", "Dockhammer Mk2", f, (2, 3), 1500, ["Dockhammer1"], "Dockhammer2", 700, district=1)
    add("Dockhammer3", "Dockhammer Mk3", f, (2, 4), 4800, ["Dockhammer2"], "Dockhammer3", 1900, district=2)
    add("HeavyRounds", "Heavy rounds", f, (3, 2), 700, ["Wasp1"], "AmmoHeavy", 50, 30)
    add("Corvid1", "Corvid Rifle", f, (3, 3), 1800, ["HeavyRounds"], "Corvid1", 820)
    add("Corvid2", "Corvid Rifle Mk2", f, (3, 4), 4500, ["Corvid1"], "Corvid2", 2000, district=1)
    add("Corvid3", "Corvid Rifle Mk3", f, (3, 5), 9000, ["Corvid2"], "Corvid3", 4500, district=3, runs=15)
    add("Ridgeline1", "Ridgeline", f, (4, 4), 4000, ["Corvid1"], "Ridgeline1", 1650, district=2, runs=8)
    add("Ridgeline2", "Ridgeline Mk2", f, (4, 5), 7500, ["Ridgeline1"], "Ridgeline2", 3500, district=3)
    add("Ridgeline3", "Ridgeline Mk3", f, (4, 6), 14000, ["Ridgeline2"], "Ridgeline3", 6000, district=3, runs=25)
    add("Breakwater1", "Breakwater LMG", f, (5, 4), 5000, ["Corvid2"], "Breakwater1", 3600, district=2, runs=10)
    add("Breakwater2", "Breakwater LMG Mk2", f, (5, 5), 8500, ["Breakwater1"], "Breakwater2", 5200, district=3)
    add("Breakwater3", "Breakwater LMG Mk3", f, (5, 6), 15000, ["Breakwater2"], "Breakwater3", 7600, district=3, runs=25)
    # Round 35 families: Mk1 opens next to its parent line, Mk2 in district 1, Mk3 in district 2.
    for col, (gid, text, parent, prices) in enumerate((("Warden", "Warden Revolver", "Latch1", (260, 740, 2100)),
                                                       ("Hornet", "Hornet PDW", "Wasp1", (340, 980, 2500)),
                                                       ("Bullhorn", "Bullhorn Auto Shotgun", "Dockhammer1", (420, 1150, 2800)),
                                                       ("Rampart", "Rampart Battle Rifle", "Corvid1", (1000, 2500, 5300)),
                                                       ("Longhand", "Longhand DMR", "Corvid1", (850, 2100, 4800)))):
        prev = parent
        for mark in (1, 2, 3):
            uid = "{}{}".format(gid, mark)
            add(uid, text + MARKS[mark - 1], f, (6 + col, mark), prices[mark - 1] * 2, [prev], uid, prices[mark - 1],
                district=mark - 1, runs=6 if mark == 3 else 0)
            prev = uid

    p = "Protection"
    add("Armor0", "Padded Vest", p, (3, 0), 80, item="Armor0", price=70)
    add("Armor1", "Canvas Rig", p, (0, 0), 200, item="Armor1", price=140)
    add("Armor2", "Yard Plate", p, (0, 1), 1100, ["Armor1"], "Armor2", 520, district=1)
    add("Armor3", "Wardbreaker", p, (0, 2), 4000, ["Armor2"], "Armor3", 1600, district=2, runs=6)
    add("Armor4", "Keepwall", p, (0, 3), 10000, ["Armor3"], "Armor4", 4000, district=3, runs=15)
    add("Helm1", "Bump Cap", p, (1, 1), 120, ["Armor1"], "Helm1", 80)
    add("Helm2", "Steel Shell", p, (1, 2), 900, ["Helm1"], "Helm2", 330, district=1)
    add("Helm3", "Ram Helm", p, (1, 3), 3500, ["Helm2"], "Helm3", 1150, district=2)
    add("Plates", "Plate Set", p, (2, 1), 600, ["Armor1"], "PlateSet", 380)

    k = "Kit"
    add("MedKits", "Field Dressing Kit", k, (0, 0), 80, item="MedKit", price=60)
    add("Packs1", "Field Pack", k, (1, 0), 150, item="FieldPack", price=130)
    add("Packs2", "Haul Pack", k, (1, 1), 900, ["Packs1"], "HaulPack", 420, district=1)
    add("Packs3", "Longroad Pack", k, (1, 2), 3800, ["Packs2"], "LongroadPack", 1400, district=2, runs=6)
    add("Packs4", "Expedition Pack", k, (1, 3), 9000, ["Packs3"], "ExpeditionPack", 3400, district=3, runs=15)
    add("Decoders", "Lock Decoder", k, (2, 0), 500, item="Decoder", price=260)
    add("Drills", "Yard Drill", k, (2, 1), 1600, ["Decoders"], "Drill", 480, district=1)
    add("HackTablets", "Field Hack Tablet", k, (3, 0), 1800, ["Decoders"], "HackTablet", 620, district=1)
    add("BreachCharges", "Shaped Breaching Charge", k, (3, 1), 5200, ["HackTablets"], "BreachCharge", 1500, district=2, runs=6)
    add("Fuses1", "Security Fuse T1", k, (4, 0), 400, item="FuseT1", price=240)
    add("Fuses2", "Security Fuse T2", k, (4, 1), 1500, ["Fuses1"], "FuseT2", 640, district=1)
    add("Fuses3", "Security Fuse T3", k, (4, 2), 4600, ["Fuses2"], "FuseT3", 1500, district=2, runs=6)

    w = "Wheels"
    add("Kestrel", "Kestrel Coupe", w, (0, 0), 900, vehicle="Kestrel", district=1)
    add("Bulwark", "Bulwark Carrier", w, (0, 1), 5000, ["Kestrel"], vehicle="Bulwark", district=2, runs=8)

    s = "Workshop"
    add("MakeLight", "Press light rounds", s, (0, 0), 400, ["LightRounds"], recipe="MakeLight", district=1)
    add("MakeHeavy", "Press heavy rounds", s, (0, 1), 1400, ["MakeLight", "HeavyRounds"], recipe="MakeHeavy", district=2)
    add("EmberSpirit", "Ember Spirit", s, (1, 0), 1200, recipe="EmberSpirit", district=1)
    add("CutGems", "Cut Gemstones", s, (1, 1), 4200, ["EmberSpirit"], recipe="CutGems", district=2, runs=8)

    h = "Home"
    add("PlanAmmoCans", "Ammo Can Stack", h, (0, 0), 250, item="PlanAmmoCans", price=300)
    add("PlanWallLocker", "Wall Locker", h, (0, 1), 1200, ["PlanAmmoCans"], "PlanWallLocker", 800, district=1)
    add("PlanWeaponSafe", "Weapon Safe", h, (0, 2), 4800, ["PlanWallLocker"], "PlanWeaponSafe", 2200, district=2, runs=6)
    add("PlanCargoRack", "Cargo Rack", h, (1, 1), 1500, ["PlanAmmoCans"], "PlanCargoRack", 1000, district=1)
    add("PlanWorkbench", "Workbench", h, (2, 0), 700, item="PlanWorkbench", price=650)
    add("PlanToolWall", "Tool Wall", h, (2, 1), 2400, ["PlanWorkbench"], "PlanToolWall", 1400, district=1)
    return rows
