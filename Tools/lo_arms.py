"""LAST OUT: weapons, armor, the items behind them and the unlock tree. All names, shapes and numbers are our own.

Weapon models: grip at the origin, barrel along +Y, up is +Z (same as the template weapons).
"""
import math

import lo_gear
import lo_real
from lo_model import Model, wanted


def pistol(mark):
    m = Model()
    m.box(0, 7, 6.5, 2.6, 19, 3.4, "Steel", bevel=0.5).box(0, 6, 3.6, 2.4, 16, 2.6, "Char", bevel=0.4)
    m.box(0, -0.5, -2, 2.4, 4.6, 11, "Char", pitch=0, roll=12, bevel=0.6).box(0, 4.4, 0.4, 1.0, 5, 0.8, "Char", bevel=0)
    for i in range(5):
        m.box(0, -1.4 + i * 0.9, 6.8, 2.8, 0.35, 2.6, "Char", bevel=0)
    m.box(0, 15.6, 8.6, 0.6, 1, 0.9, "GlowEmber", bevel=0).box(0, -1.4, 8.6, 1.6, 0.9, 0.9, "Char", bevel=0)
    if mark > 1:
        m.box(0, 2, 9.6, 2.4, 4, 2.4, "Char", bevel=0.4).box(0, 2.1, 9.8, 1.5, 4.2, 1.5, "GlowBlue", bevel=0)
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
        m.box(0, 8, 10.4, 2.6, 6, 3.2, "Char", bevel=0.5).box(0, 8, 10.8, 1.7, 6.2, 2, "GlowBlue", bevel=0)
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
        m.box(0, 6, 9.6, 2.4, 6, 2.6, "Char", bevel=0.4).box(0, 44, 9.2, 3.0, 36, 0.8, "Char", bevel=0)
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
        m.cyl(0, 6, 14.4, 2.4, 11, "Char", axis="y", seg=18).cyl(0, 6, 14.4, 1.8, 11.4, "GlowBlue", axis="y", seg=18).box(0, 28, 1.6, 2.4, 3, 8, "Char", bevel=0.5)
    if mark > 2:
        m.cyl(0, 70, 7.4, 2.1, 18, "Char", axis="y", seg=18)
    return m


def marksman(mark):
    m = Model()
    m.box(0, 4, 5.4, 4.2, 34, 7, "Green", bevel=1.0).box(0, 30, 5.0, 4.0, 26, 5, "Green", bevel=1.0).cyl(0, 60, 7.4, 1.3, 58, "Steel", axis="y", seg=14)
    m.cyl(0, 90, 7.4, 2.0, 9, "Char", axis="y", seg=12).box(0, -2, -2.4, 3.0, 6, 11, "Green", roll=16, bevel=0.9)
    m.box(0, -20, 4.6, 3.4, 26, 6, "Green", bevel=1.0).box(0, -28, 0.6, 3.2, 12, 7, "Green", bevel=1.0).box(0, -34.4, 2.4, 3.8, 1.8, 14, "Rubber", bevel=0.6)
    m.box(0, 12, -2, 2.6, 8, 8, "Char", bevel=0.4).cyl(3.6, 2, 6.6, 0.6, 5, "Steel", axis="x", seg=8).ball(6.4, 2, 6.6, 1.2, "Char")
    m.cyl(0, 6, 14, 2.2, 26, "Char", axis="y", seg=18).cyl(0, 21, 14, 3.1, 8, "Char", axis="y", seg=18).cyl(0, 25.2, 14, 2.6, 0.5, "GlowBlue", axis="y", seg=18)
    for y in (-1, 13):
        m.box(0, y, 11, 2.4, 2, 3, "Steel", bevel=0)
    if mark > 1:
        for s in (-1, 1):
            m.cyl(s * 5, 44, -4, 0.8, 20, "Char", seg=8, roll=0, pitch=s * 28)
    if mark > 2:
        m.cyl(0, 104, 7.4, 2.4, 20, "Char", axis="y", seg=18)
    return m


def meshes(mats):
    for name, make in (("Latch", lo_real.pistol), ("Wasp", smg), ("Dockhammer", shotgun), ("Corvid", lo_real.rifle), ("Ridgeline", marksman)):
        for mark in (1, 2, 3):
            mesh = "SM_LO_{}{}".format(name, mark)
            if wanted(mesh):
                m = make(mark)
                m.save_real(mesh, mats, False) if isinstance(m, lo_real.Real) else m.save(mesh, mats, False, 35)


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
GUNS = [
    ("Latch", "Latch P9", "Sidearm", (2, 1), "AmmoLight", 1, [(1, 70, 24, 0.22, 12, 7000, 1.5, 0.5), (2, 220, 26, 0.19, 15, 7500, 1.3, 0.35), (3, 700, 29, 0.17, 20, 8500, 1.2, 0.25)]),
    ("Wasp", "Wasp SMG", "Primary", (3, 1), "AmmoLight", 1, [(1, 160, 18, 0.1, 25, 6000, 2.0, 1.3), (2, 480, 19, 0.09, 30, 6500, 1.8, 0.9), (3, 1300, 21, 0.08, 40, 7500, 1.7, 0.7)]),
    ("Dockhammer", "Dockhammer", "Primary", (4, 1), "AmmoShell", 8, [(1, 190, 12, 0.9, 5, 3200, 2.8, 3.4), (2, 560, 13, 0.8, 7, 3600, 2.5, 2.8), (3, 1500, 14, 0.6, 8, 4200, 2.3, 2.4)]),
    ("Corvid", "Corvid Rifle", "Primary", (4, 2), "AmmoHeavy", 1, [(2, 650, 30, 0.13, 25, 12000, 2.4, 0.55), (3, 1600, 32, 0.12, 30, 13500, 2.1, 0.35), (4, 3600, 35, 0.11, 40, 15000, 2.0, 0.25)]),
    ("Ridgeline", "Ridgeline", "Primary", (5, 1), "AmmoHeavy", 1, [(3, 1300, 72, 0.95, 5, 22000, 2.9, 0.12), (4, 2800, 82, 0.8, 8, 25000, 2.6, 0.06), (4, 4800, 92, 0.65, 10, 30000, 2.4, 0.03)]),
]
MARKS = ("", " Mk2", " Mk3")
# Detailed weapon-pack models (same grip-at-origin, barrel +Y layout as ours) for the SMG and rifle lines.
_PACK = "/Game/FPS_Weapon_Bundle/Weapons/Meshes/"
PACK_GUNS = {
    "Wasp1": _PACK + "SMG11/SM_SMG11_Nostock_Y", "Wasp2": _PACK + "SMG11/SM_SMG11_Y", "Wasp3": _PACK + "KA74U/SM_KA74U_Y",
    "Corvid1": _PACK + "Ka47/SM_KA47", "Corvid2": _PACK + "AR4/SM_AR4", "Corvid3": _PACK + "KA_Val/SM_KA_Val_Y",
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
        # Breaching tools: used up on a door. Each takes this many points off its defence (the door level).
        gear_item("Decoder", "Lock Decoder", 1, 1, 180, 1, Breaching=1),
        gear_item("HackTablet", "Field Hack Tablet", 2, 1, 420, 2, Breaching=2),
        gear_item("BreachCharge", "Shaped Breaching Charge", 2, 1, 950, 3, Breaching=3),
        # Keys: dropped by jobs, used up in the lock of a keyed room.
        gear_item("KeyGreen", "Storeroom Key", 1, 1, 150, 1),
        gear_item("KeyPurple", "Strongroom Key", 1, 1, 600, 3),
        gear_item("KeyGold", "Vault Key", 1, 1, 1800, 4),
        # Cargo: sell sealed, or crack it on the house workbench for more.
        gear_item("MedicalCargo", "Medical Cargo Case", 2, 2, 260, 1),
        gear_item("WeaponCase", "Weapon Parts Case", 3, 2, 620, 2),
        gear_item("ArmouryCrate", "Armoury Crate", 3, 3, 1500, 3),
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
            rows.append(gear_item(gun_id, name + MARKS[i], w, h, value, tier, Mark=i + 1, Slot=slot, WornMesh=worn, AmmoId=ammo,
                                  Damage=damage, Interval=interval, Pellets=pellets, Spread=spread, Range=reach, Magazine=magazine, ReloadSeconds=reload))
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
    add("HeavyRounds", "Heavy rounds", f, (3, 2), 700, ["Wasp1"], "AmmoHeavy", 50, 30, district=1)
    add("Corvid1", "Corvid Rifle", f, (3, 3), 1800, ["HeavyRounds"], "Corvid1", 820, district=1, runs=3)
    add("Corvid2", "Corvid Rifle Mk2", f, (3, 4), 4500, ["Corvid1"], "Corvid2", 2000, district=2)
    add("Corvid3", "Corvid Rifle Mk3", f, (3, 5), 9000, ["Corvid2"], "Corvid3", 4500, district=3, runs=15)
    add("Ridgeline1", "Ridgeline", f, (4, 4), 4000, ["Corvid1"], "Ridgeline1", 1650, district=2, runs=8)
    add("Ridgeline2", "Ridgeline Mk2", f, (4, 5), 7500, ["Ridgeline1"], "Ridgeline2", 3500, district=3)
    add("Ridgeline3", "Ridgeline Mk3", f, (4, 6), 14000, ["Ridgeline2"], "Ridgeline3", 6000, district=3, runs=25)

    p = "Protection"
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
