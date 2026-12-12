"""LAST OUT: shared loot pools, so every spot of a kind can drop the same things (owner, 2026-12-05).

A gun rack in a shop, a checkpoint, the police armoury and a bunker cache all draw from one military pool: guns, armour,
ammo and cases. Each spot type takes one or more pools, and every item is weighted by its rarity (data Tier) against how
hard the spot is to reach (ACCESS in loot_tiers.py: 0 open shelf ... 4 gold-key room). Red (tier 4) only drops at access 4.

The pools add gear, consumables and cargo on top of each spot's own list; valuables stay with lo_loot.themed().
apply() runs after lo_loot.extend() in build_content.spots(). Keys, plans and papers are never in a pool.
loot_tiers.py checks the result; report() prints each spot's value and item count before and after.
"""
from loot_tiers import ACCESS

# Pool: [(item, tier, min, max)]. Tiers are copied from the item data (lo_arms / lo_loot / build_content).
GUNS = [(g + str(m), t, 1, 1) for g in ("Latch", "Warden", "Wasp", "Hornet", "Dockhammer", "Bullhorn", "Corvid", "Rampart", "Longhand")
        for m, t in ((1, 0), (2, 1), (3, 3))] + [(g + str(m), 4, 1, 1) for g in ("Ridgeline", "Breakwater") for m in (1, 2, 3)]
POOLS = {
    "military": GUNS + [
        ("Armor0", 0, 1, 1), ("Armor1", 1, 1, 1), ("Armor2", 2, 1, 1), ("Armor3", 3, 1, 1), ("Armor4", 4, 1, 1),
        ("Helm1", 1, 1, 1), ("Helm2", 2, 1, 1), ("Helm3", 3, 1, 1), ("PlateSet", 1, 1, 2),
        ("AmmoLight", 0, 20, 45), ("AmmoHeavy", 0, 15, 35), ("AmmoShell", 0, 6, 16), ("MedKit", 0, 1, 2),
        ("FieldOptics", 2, 1, 1), ("BreachCharge", 3, 1, 1),
        ("Footlocker", 1, 1, 1), ("AmmoCrate", 2, 1, 1), ("WeaponCase", 2, 1, 1), ("ArmouryCrate", 3, 1, 1),
    ],
    "medical": [
        ("MedKit", 0, 1, 3), ("Rations", 0, 1, 3), ("FieldPack", 0, 1, 1), ("MedicalCargo", 1, 1, 1), ("RationCrate", 1, 1, 1),
    ],
    "tech": [
        ("Wire", 0, 1, 3), ("SignalModule", 1, 1, 2), ("PowerCell", 1, 1, 1), ("Decoder", 1, 1, 1), ("HackTablet", 2, 1, 1),
        ("FuseT1", 1, 1, 1), ("FuseT2", 2, 1, 1), ("FuseT3", 3, 1, 1), ("FuseRed", 4, 1, 1),
        ("ElectronicsCrate", 2, 1, 1), ("SparesCrate", 2, 1, 1),
    ],
    "supplies": [
        ("Rations", 0, 1, 2), ("MedKit", 0, 1, 1), ("CashBrick", 0, 1, 1), ("TradeGoods", 0, 1, 1), ("AmmoLight", 0, 10, 25),
        ("Latch1", 0, 1, 1), ("Warden1", 0, 1, 1), ("Armor0", 0, 1, 1),
        ("CashDuffel", 1, 1, 1), ("RationCrate", 1, 1, 1), ("LiquorCrate", 2, 1, 1),
    ],
    "scrap": [
        ("Wire", 0, 1, 3), ("PartsCrate", 0, 1, 2), ("FuelCan", 0, 1, 2), ("PowerCell", 1, 1, 1),
        ("Footlocker", 1, 1, 1), ("SparesCrate", 2, 1, 1),
    ],
    "vault": [
        ("CashBrick", 0, 1, 3), ("Jewellery", 1, 1, 2), ("GoldBar", 3, 1, 2), ("CutGems", 3, 1, 1),
        ("CashDuffel", 1, 1, 1), ("CourierCase", 3, 1, 1), ("FieldSafe", 3, 1, 1), ("BullionCrate", 4, 1, 1), ("CommandSafe", 4, 1, 1),
    ],
}

# Spot -> pools it draws from. Spots not listed keep only their own list.
SPOT_POOLS = {
    # Anything with guns on the wall: shops' gun racks, posts, checkpoints, armouries, bunker caches.
    "MilitaryPost": ("military",), "ArmouryRack": ("military",), "ArmouryLocker": ("military", "medical"),
    "BunkerCache": ("military", "medical"), "UWStoreRack": ("military", "tech"), "UWStoreLocker": ("military", "medical"),
    "UWStrongSafe": ("vault", "military"), "UWGoldRack": ("vault", "military"),
    # Medicine
    "PharmacyShelf": ("medical",), "ColdStore": ("medical",),
    # Electronics and power
    "TechShelf": ("tech",), "TechStock": ("tech",), "OfficeServer": ("tech",), "SignalRoom": ("tech",), "UWFuseSafe": ("tech", "vault"),
    # Homes and shops
    "FlatStash": ("supplies",), "ShopTill": ("supplies",), "LiquorShelf": ("supplies",), "MarketCashbox": ("supplies",),
    "ShopSafe": ("supplies", "vault"), "OfficeSafe": ("supplies", "vault"),
    # Yards
    "FreightCage": ("scrap", "military"), "FuelDepot": ("scrap",), "GridStore": ("scrap", "tech"),
    # Money
    "JewellerCase": ("vault",), "ExchangeCase": ("vault",), "ExchangeBoxes": ("vault",), "ExchangeCash": ("vault",),
    "ExchangeGold": ("vault",), "UWStrongBoxes": ("vault",), "UWGoldCash": ("vault",),
    # Guards (GAME_SYSTEMS' ALOGuard rolls these rows when one goes down)
    "GuardOutpost": ("military",), "GuardVault": ("military",),
}

# Guard drop rows, added to DT_Objectives by apply(). Kit only: no gold or cash off a body.
# Access when loot_tiers.ACCESS doesn't list them: outpost guards like an armed post, vault guards like a purple room.
GUARD_ACCESS = {"GuardOutpost": 2, "GuardVault": 3}
GUARDS = {
    "GuardOutpost": ("Outpost Guard", [("AmmoLight", 15, 30, 0.6), ("AmmoHeavy", 10, 20, 0.4), ("MedKit", 1, 1, 0.35),
                                       ("PlateSet", 1, 1, 0.15), ("Corvid1", 1, 1, 0.12), ("KeyBlue", 1, 1, 0.05)]),
    "GuardVault": ("Vault Guard", [("AmmoHeavy", 15, 30, 0.6), ("AmmoLight", 15, 30, 0.4), ("MedKit", 1, 2, 0.4),
                                   ("PlateSet", 1, 1, 0.25), ("Helm2", 1, 1, 0.1), ("Corvid2", 1, 1, 0.1), ("KeyGreen", 1, 1, 0.08)]),
    # Ambient NPCs' bodies (owner, 2026-12-11: "add so NPC are killable and lootable"): "Npc" + ALOAmbientNpc::Kind.
    # Pocket loot only, well under a raid (about $80 / $75 / $55 a body) so killing passers-by never beats robbing.
    "NpcSettler": ("Settler", [("Lighter", 1, 1, 0.3), ("CardDeck", 1, 1, 0.15), ("CigCarton", 1, 1, 0.15),
                               ("Smartphone", 1, 1, 0.1), ("PasteJewels", 1, 1, 0.12), ("Painkillers", 1, 1, 0.1),
                               ("CrackedTablet", 1, 1, 0.1), ("SilverRing", 1, 1, 0.06), ("CashBrick", 1, 1, 0.06),
                               ("Wristwatch", 1, 1, 0.03)]),
    "NpcWorker": ("Worker", [("SparkPlugs", 1, 2, 0.25), ("Wire", 1, 1, 0.2), ("BatteryPack", 1, 1, 0.2), ("ScrapBrass", 1, 1, 0.2),
                             ("Lighter", 1, 1, 0.2), ("Multitool", 1, 1, 0.1), ("Smartphone", 1, 1, 0.06), ("CashBrick", 1, 1, 0.05)]),
    "NpcGuard": ("Guard", [("AmmoLight", 10, 20, 0.5), ("MedKit", 1, 1, 0.3), ("Painkillers", 1, 1, 0.2), ("Armor0", 1, 1, 0.1),
                           ("Latch1", 1, 1, 0.08), ("CashBrick", 1, 1, 0.05), ("KeyGreen", 1, 1, 0.02)]),
}


def guard_rows(loot):
    return [{"Name": n, "DisplayName": d, "RaidSeconds": 2.5, "RestockSeconds": 600.0,
             "Loot": [loot(i, lo, hi, c) for i, lo, hi, c in items]} for n, (d, items) in GUARDS.items()]


# Bravo Town back-room safes (BOSS's job from the owner's list, 2026-12-11): one per shop, valuables scaled to the
# store. Gun store and pawn shop richest, food store poorest. Cash in every one; the rest follows the shop's trade.
TOWN_SAFES = {
    "TownSafeGun": ("Gun Store Safe", 2, ("military", "vault"),
                    [("CashBrick", 1, 2, 0.6), ("CashDuffel", 1, 1, 0.3), ("AmmoCrate", 1, 1, 0.25), ("WeaponCase", 1, 1, 0.12),
                     ("Corvid1", 1, 1, 0.1), ("KeyBlue", 1, 1, 0.06)]),
    "TownSafePawn": ("Pawn Shop Safe", 2, ("vault",),
                     [("CashBrick", 1, 2, 0.6), ("Jewellery", 1, 2, 0.5), ("Wristwatch", 1, 1, 0.3), ("CashDuffel", 1, 1, 0.25),
                      ("GoldBar", 1, 1, 0.1), ("CutGems", 1, 1, 0.05)]),
    "TownSafeClinic": ("Clinic Safe", 1, ("medical", "supplies"),
                       [("CashBrick", 1, 1, 0.5), ("MedKit", 1, 3, 0.6), ("MedicalCargo", 1, 1, 0.2), ("Jewellery", 1, 1, 0.1)]),
    "TownSafeHardware": ("Hardware Safe", 1, ("tech", "scrap"),
                         [("CashBrick", 1, 1, 0.5), ("Wire", 1, 3, 0.5), ("PowerCell", 1, 1, 0.25), ("SparesCrate", 1, 1, 0.1),
                          ("Decoder", 1, 1, 0.08)]),
    "TownSafeClothes": ("Outfitters Safe", 1, ("supplies",),
                        [("CashBrick", 1, 1, 0.5), ("Perfume", 1, 2, 0.3), ("Jewellery", 1, 1, 0.25), ("TradeGoods", 1, 1, 0.2)]),
    "TownSafeFood": ("General Store Safe", 0, ("supplies",),
                     [("CashBrick", 1, 1, 0.45), ("Rations", 1, 3, 0.6), ("LiquorCrate", 1, 1, 0.06)]),
}
TOWN_SAFES_ON = True  # Bravo Town is crime ground again (safe zone = FOB compound only, owner 2026-12-11)
TOWN_ACCESS = {n: a for n, (_, a, _, _) in TOWN_SAFES.items()}
SPOT_POOLS.update({n: p for n, (_, _, p, _) in TOWN_SAFES.items()})


def town_safe_rows(loot):
    return [{"Name": n, "DisplayName": d, "RaidSeconds": 12.0, "RestockSeconds": 900.0,
             "Loot": [loot(i, lo, hi, c) for i, lo, hi, c in items]} for n, (d, _, _, items) in TOWN_SAFES.items()]

# Weight by (item tier - spot access): the same curve as lo_loot.ROLL, plus a floor for things well below the spot.
# Nothing more than one tier above the spot.
WEIGHT = {-4: 0.15, -3: 0.15, -2: 0.25, -1: 0.45, 0: 0.35, 1: 0.1}
# Value-neutral: this share of a spot's random (chance < 1) value moves from its own list into the shared pool,
# so a spot is worth about the same as before but can drop anything of its kind.
SHARE = 0.4
MAX_ITEMS = 2.0     # at most this many pool items per search on average
MAX_CHANCE = 0.45   # no single pool item is a near-certain drop
# Items a search picks from the whole list, by access (for the pick-based roll when the game supports it).
PICKS = {0: (1, 3), 1: (2, 3), 2: (2, 4), 3: (3, 4), 4: (3, 5)}
# Items build_content.build_tables() defines inline (the rest come from lo_arms and lo_loot).
BASE_VALUES = {"MedKit": 45, "Rations": 15, "Wire": 60, "FuelCan": 80, "PartsCrate": 140, "PowerCell": 320, "FieldPack": 90,
               "SignalModule": 260, "FieldOptics": 220, "PlateSet": 300, "Drill": 350, "TradeGoods": 260, "Jewellery": 170,
               "CashBrick": 210, "GoldBar": 520}
_VALUES = {}


def values():
    if not _VALUES:
        import lo_arms
        import lo_loot
        _VALUES.update(BASE_VALUES)
        _VALUES.update({r["Name"]: r["BaseValue"] for r in lo_arms.items() + lo_loot.items()})
    return _VALUES


def weights(spot):
    """The raw pool for one spot: {item: (min, max, weight)}."""
    access = ACCESS.get(spot, GUARD_ACCESS.get(spot, TOWN_ACCESS.get(spot, 1)))
    out = {}
    for pool in SPOT_POOLS.get(spot, ()):
        for item, tier, low, high in POOLS[pool]:
            if tier == 4 and access < 4:
                continue  # red stays in gold rooms
            w = WEIGHT.get(tier - access, 0.0)
            if w > 0 and (item not in out or out[item][2] < w):
                out[item] = (low, high, w)
    return out


def worth(entries):
    """Expected value of [(item, min, max, chance)]."""
    v = values()
    return sum(c * (lo + hi) / 2 * v.get(i, 0) for i, lo, hi, c in entries)


def entries(spot, random_value):
    """Pool entries [(item, min, max, chance)] worth about SHARE * random_value, at most MAX_ITEMS a search."""
    raw = weights(spot)
    unit = worth([(i, lo, hi, w) for i, (lo, hi, w) in raw.items()])
    if not raw or unit <= 0 or random_value <= 0:
        return []
    k = SHARE * random_value / unit
    k = min(k, MAX_ITEMS / sum(w for _, _, w in raw.values()))
    return [(i, lo, hi, round(min(MAX_CHANCE, w * k), 4)) for i, (lo, hi, w) in raw.items() if w * k >= 0.002]


# loot_tiers.step() bands: a chance is never lowered out of its band, so no item's rarity check moves.
BANDS = (0.5, 0.2, 0.08, 0.0)


def band_floor(chance):
    return next(b for b in BANDS if chance >= b)


def apply(rows, loot):
    """Moves up to SHARE of each pooled spot's random value into its shared pool. Guaranteed (chance 1) entries stay;
    other chances drop by SHARE but never below the bottom of their band. The pool gets exactly the value freed."""
    names = {r["Name"] for r in rows}
    rows += [r for r in guard_rows(loot) + (town_safe_rows(loot) if TOWN_SAFES_ON else []) if r["Name"] not in names]
    for row in rows:
        if row["Name"] not in SPOT_POOLS:
            continue
        rand = [e for e in row["Loot"] if e["Chance"] < 1.0]
        tup = lambda e, c: (e["ItemId"], e["MinQuantity"], e["MaxQuantity"], c)
        before = worth([tup(e, e["Chance"]) for e in rand])
        lowered = [max(e["Chance"] * (1 - SHARE), band_floor(e["Chance"])) for e in rand]
        freed = before - worth([tup(e, c) for e, c in zip(rand, lowered)])
        have = {e["ItemId"] for e in row["Loot"]}
        pool = [p for p in entries(row["Name"], freed / SHARE if freed > 0 else 0) if p[0] not in have]
        if not pool:
            continue
        added = worth(pool)
        # MAX_ITEMS or skipped items may leave the pool below what was freed: lower the old chances only that much.
        t = min(1.0, added / freed) if freed > 0 else 0
        for e, c in zip(rand, lowered):
            e["Chance"] = max(c, round(e["Chance"] - t * (e["Chance"] - c), 4))
        row["Loot"] += [loot(i, lo, hi, c) for i, lo, hi, c in pool]
        if runtime_fields():
            row.update(anti_farm(row))
    return rows


# Anti-farming (GAME_SYSTEMS' FLOObjectiveRow fields, 2026-12-05): a search picks a few items from the whole list,
# restocks take a random time, a restock may come back picked clean, and repeat searches by one player give less.
PICKED_OVER = 0.25
REPEAT_SECONDS = 1800.0


def anti_farm(row):
    """Pick-mode fields for one row: about as many picks as the row's random items gave on average, so value holds."""
    n = sum(e["Chance"] for e in row["Loot"] if e["Chance"] < 1.0)
    mid = max(1, int(round(n)))
    return {"MinPicks": max(1, mid - 1), "MaxPicks": mid + 1, "bRandomRestock": True,
            "PickedOverChance": PICKED_OVER, "RepeatSeconds": REPEAT_SECONDS}


def runtime_fields():
    """True once the game's objective row has the pick fields (writing unknown fields would break the table)."""
    try:
        import unreal
        return "min_picks" in dir(unreal.LOObjectiveRow)
    except Exception:
        return False


def report(rows_before, rows_after):
    """Per spot: value and item count a search gives, before and after the pools."""
    def stats(row):
        es = [(e["ItemId"], e["MinQuantity"], e["MaxQuantity"], min(1.0, e["Chance"])) for e in row["Loot"]]
        return worth(es), sum(c for *_, c in es), len(es)
    lines = []
    for a, b in zip(rows_before, rows_after):
        if a["Name"] in SPOT_POOLS:
            (va, na, la), (vb, nb, lb) = stats(a), stats(b)
            lines.append("{:<14} value ${:>6.0f} -> ${:>6.0f}   items {:.2f} -> {:.2f}   entries {} -> {}".format(a["Name"], va, vb, na, nb, la, lb))
    return lines
