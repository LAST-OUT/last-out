"""LAST OUT: valuables, cargo and the extra loot lists that put them (and the guns) into the world.

Structure follows the owner's reference (ROB RUN round 33 in LAST_OUT_ROBRUN_REFERENCE.md); every name and number is our own.
- Valuables: small sellable loot, themed by the place they are found. Tier = card colour (0 grey ... 4 red).
- Cargo: big sealed cases. Sell sealed at the smuggler's van, or crack on the plot workshop for more (CRACK, mirrored in
  Config/DefaultGame.ini as +Recipes=(Id="Crack..."). Safes take twice as long as crates.
- LISTS: extra loot entries added to each loot spot's own table, so each place drops its own theme.
Plants and reagents are production inputs (grow farm, labs), not loot; they are not here.
"""
from lo_arms import gear_item

# Icon per category (names drawn by Tools/MakeUiArt.ps1).
ICONS = {"jewel": "Gem", "gold": "Gold", "bottle": "Bottle", "smoke": "Tin", "tech": "Radio", "screen": "Tablet", "chip": "Chip",
         "optic": "Optics", "med": "Medkit", "car": "Parts", "tool": "Wrench", "collect": "Star", "paper": "Notes", "junk": "Parts",
         "food": "Tin", "cell": "Cell", "crate": "Crate", "bag": "Bag", "safe": "Lock", "ammo": "Ammo"}

# id, name, grid w, h, value, tier, category. Several categories come in a scrap, a plain and a premium version.
VALUABLES = [
    # Common: junk, scrap and everyday goods from shelves, tills, stashes and depots.
    ("ScrapBag", "Bag of Scrap", 2, 2, 20, 0, "junk"),
    ("DeadRadio", "Dead Radio", 1, 1, 15, 0, "junk"),
    ("CrackedTablet", "Cracked Tablet", 2, 1, 30, 0, "screen"),
    ("Kettle", "Dented Kettle", 1, 1, 20, 0, "junk"),
    ("ScrapBrass", "Spent Brass", 1, 1, 35, 0, "ammo"),
    ("CigCarton", "Cigarette Carton", 1, 1, 40, 0, "smoke"),
    ("CoffeeTin", "Coffee Tin", 1, 1, 30, 0, "food"),
    ("BatteryPack", "Battery Pack", 1, 1, 45, 0, "cell"),
    ("Magazines", "Glossy Magazines", 1, 1, 25, 0, "paper"),
    ("Paperback", "Paperback Novel", 1, 1, 15, 0, "paper"),
    ("CardDeck", "Deck of Cards", 1, 1, 20, 0, "collect"),
    ("Painkillers", "Painkillers", 1, 1, 55, 0, "med"),
    ("OldCoins", "Old Coins", 1, 1, 50, 0, "gold"),
    ("PasteJewels", "Paste Jewellery", 1, 1, 60, 0, "jewel"),
    ("SparkPlugs", "Spark Plugs", 1, 1, 30, 0, "car"),
    ("Lighter", "Petrol Lighter", 1, 1, 35, 0, "smoke"),
    # Uncommon: back rooms, stock cages and better shelves.
    ("RyeBottle", "Bottle of Rye", 1, 2, 110, 1, "bottle"),
    ("GinBottle", "Bottle of Gin", 1, 2, 100, 1, "bottle"),
    ("CigarBox", "Cigar Box", 1, 1, 130, 1, "smoke"),
    ("Antibiotics", "Antibiotics", 1, 1, 150, 1, "med"),
    ("DiagKit", "Diagnostic Kit", 2, 1, 170, 1, "med"),
    ("Headset", "Comms Headset", 2, 1, 170, 1, "tech"),
    ("Smartphone", "Smartphone", 1, 1, 140, 1, "screen"),
    ("PocketCamera", "Pocket Camera", 1, 1, 130, 1, "optic"),
    ("Console", "Handheld Console", 2, 1, 160, 1, "screen"),
    ("CarStereo", "Car Stereo", 2, 1, 150, 1, "car"),
    ("SilverRing", "Silver Ring", 1, 1, 140, 1, "jewel"),
    ("SilverEarrings", "Silver Earrings", 1, 1, 130, 1, "jewel"),
    ("Perfume", "Perfume", 1, 1, 120, 1, "bottle"),
    ("Compass", "Brass Compass", 1, 1, 140, 1, "tool"),
    ("Binoculars", "Field Binoculars", 2, 1, 160, 1, "optic"),
    ("Multitool", "Pocket Multitool", 1, 1, 120, 1, "tool"),
    ("GunOil", "Gun Oil", 1, 1, 90, 1, "tool"),
    ("CleaningKit", "Gun Cleaning Kit", 2, 1, 110, 1, "tool"),
    ("TradingCards", "Trading Cards", 1, 1, 100, 1, "collect"),
    ("Comics", "Comic Collection", 1, 1, 95, 1, "collect"),
    ("CarvedFigure", "Carved Figure", 1, 1, 110, 1, "collect"),
    # Rare: safes, posts, storerooms and the better cargo.
    ("Laptop", "Field Laptop", 2, 1, 380, 2, "screen"),
    ("GraphicsCard", "Graphics Card", 2, 1, 400, 2, "chip"),
    ("ProCamera", "Pro Camera", 2, 1, 360, 2, "optic"),
    ("DashCam", "Dash Recorder", 1, 1, 260, 2, "optic"),
    ("GpsUnit", "Satellite Navigator", 1, 1, 380, 2, "tech"),
    ("Rangefinder", "Laser Rangefinder", 1, 1, 420, 2, "optic"),
    ("NightScope", "Night Monocular", 1, 1, 450, 2, "optic"),
    ("Wristwatch", "Wristwatch", 1, 1, 330, 2, "jewel"),
    ("GoldChain", "Gold Chain", 1, 1, 300, 2, "gold"),
    ("GoldEarrings", "Gold Earrings", 1, 1, 340, 2, "gold"),
    ("SurgicalKit", "Surgical Kit", 2, 1, 360, 2, "med"),
    ("VaccineCase", "Vaccine Case", 1, 1, 300, 2, "med"),
    ("AgedWhisky", "Aged Whisky", 1, 2, 320, 2, "bottle"),
    ("CollectorKnife", "Collector's Knife", 2, 1, 300, 2, "collect"),
    ("SignedCard", "Signed Trading Card", 1, 1, 320, 2, "collect"),
    ("Statuette", "Brass Statuette", 1, 2, 280, 2, "collect"),
    ("ProMultitool", "Machinist's Multitool", 1, 1, 260, 2, "tool"),
    ("FieldStove", "Field Stove", 2, 2, 240, 2, "tool"),
    # Epic: strongrooms, server rooms, deposit boxes, epic cargo.
    ("DiamondRing", "Diamond Ring", 1, 1, 900, 3, "jewel"),
    ("SapphireNecklace", "Sapphire Necklace", 1, 1, 1000, 3, "jewel"),
    ("Chronograph", "Chronograph Watch", 1, 1, 950, 3, "jewel"),
    ("CipherDrive", "Cipher Drive", 1, 1, 800, 3, "chip"),
    ("SatPhone", "Satellite Phone", 1, 1, 850, 3, "tech"),
    ("ThermalScope", "Thermal Scope", 2, 1, 1000, 3, "optic"),
    ("BallisticPC", "Ballistic Computer", 2, 1, 1100, 3, "chip"),
    ("RareCoins", "Rare Coins", 1, 1, 750, 3, "gold"),
    ("GoldIdol", "Gold Idol", 1, 2, 900, 3, "gold"),
    ("Painting", "Rolled Painting", 1, 3, 1050, 3, "collect"),
    ("Cognac", "Reserve Cognac", 1, 2, 700, 3, "bottle"),
    ("DroneController", "Drone Controller", 2, 1, 1050, 3, "screen"),
    ("Jammer", "Signal Jammer", 1, 1, 950, 3, "tech"),
    ("Microscope", "Field Microscope", 1, 2, 900, 3, "med"),
    ("VrHeadset", "VR Headset", 2, 1, 900, 3, "screen"),
    ("AmethystCase", "Amethyst in Case", 1, 1, 800, 3, "jewel"),
    ("EmeraldCase", "Emerald in Case", 1, 1, 850, 3, "jewel"),
    ("GoldRecord", "Gold Record", 2, 2, 1200, 3, "collect"),
    # Legendary: gold-key rooms and the top cargo only.
    ("BearerBonds", "Bearer Bonds", 1, 1, 2400, 4, "paper"),
    ("PlatinumBar", "Platinum Bar", 2, 1, 2600, 4, "gold"),
    ("HeirloomNecklace", "Heirloom Necklace", 1, 1, 2200, 4, "jewel"),
    ("DiamondWatch", "Diamond Watch", 1, 1, 2400, 4, "jewel"),
    ("JewelledDagger", "Jewelled Dagger", 2, 1, 2600, 4, "collect"),
    ("AncientMask", "Ancient Gold Mask", 2, 2, 3000, 4, "gold"),
    ("RubyCase", "Ruby in Case", 1, 1, 2000, 4, "jewel"),
    ("JewelledEgg", "Jewelled Egg", 1, 2, 3200, 4, "collect"),
    ("EwRig", "Portable EW Rig", 2, 2, 2800, 4, "tech"),
    ("FlawlessDiamond", "Flawless Diamond", 1, 1, 3500, 4, "jewel"),
]

# Cargo: id, name, grid w, h, value, tier, category. The three older cases (MedicalCargo, WeaponCase, ArmouryCrate) stay in lo_arms.
CARGO = [
    ("RationCrate", "Ration Crate", 2, 2, 200, 1, "crate"),
    ("CashDuffel", "Sealed Cash Duffel", 2, 2, 280, 1, "bag"),
    ("Footlocker", "Locked Footlocker", 2, 2, 240, 1, "crate"),
    ("ElectronicsCrate", "Electronics Crate", 2, 2, 520, 2, "crate"),
    ("LiquorCrate", "Liquor Crate", 2, 2, 460, 2, "crate"),
    ("AmmoCrate", "Ammo Crate", 2, 2, 440, 2, "ammo"),
    ("SparesCrate", "Spare Parts Crate", 2, 2, 400, 2, "crate"),
    ("CourierCase", "Courier Case", 2, 2, 1250, 3, "crate"),
    ("FieldSafe", "Field Safe", 2, 2, 1350, 3, "safe"),
    ("BullionCrate", "Bullion Crate", 3, 2, 3200, 4, "gold"),
    ("CommandSafe", "Command Safe", 2, 2, 3600, 4, "safe"),
]
OLD_CARGO = ("MedicalCargo", "WeaponCase", "ArmouryCrate")

# Cracking: cargo -> (seconds, workshop level, (output, count), [(extra, min, max, chance)]). Cracked loot is worth more than the
# sealed case on average. Crates 20-40 min, safes 60 min.
CRACK = {
    "RationCrate": (1200, 1, ("Rations", 6), [("MedKit", 1, 2, 0.6), ("CoffeeTin", 1, 3, 0.8), ("CigCarton", 1, 2, 0.5)]),
    "CashDuffel": (1200, 1, ("CashBrick", 1), [("CashBrick", 1, 1, 0.6), ("SilverRing", 1, 1, 0.3), ("Wristwatch", 1, 1, 0.1)]),
    "Footlocker": (1200, 1, ("Magazines", 2), [("CigarBox", 1, 1, 0.5), ("SilverRing", 1, 1, 0.4), ("Latch1", 1, 1, 0.3), ("AmmoLight", 15, 30, 0.6)]),
    "ElectronicsCrate": (1800, 1, ("SignalModule", 1), [("Headset", 1, 2, 0.8), ("BatteryPack", 2, 4, 1.0), ("Laptop", 1, 1, 0.35), ("SatPhone", 1, 1, 0.08)]),
    "LiquorCrate": (1800, 1, ("RyeBottle", 2), [("AgedWhisky", 1, 1, 0.5), ("CigarBox", 1, 2, 0.6), ("EmberSpirit", 1, 1, 0.2)]),
    "AmmoCrate": (1800, 1, ("AmmoHeavy", 60), [("AmmoLight", 40, 80, 1.0), ("AmmoShell", 12, 24, 0.8), ("Dockhammer2", 1, 1, 0.12), ("Corvid2", 1, 1, 0.08)]),
    "SparesCrate": (1800, 1, ("PartsCrate", 2), [("Wire", 1, 3, 1.0), ("PowerCell", 1, 1, 0.5), ("ScrapBrass", 2, 4, 0.8)]),
    "CourierCase": (2400, 2, ("GoldChain", 1), [("Wristwatch", 1, 2, 0.8), ("DiamondRing", 1, 1, 0.45), ("CutGems", 1, 1, 0.3), ("HeirloomNecklace", 1, 1, 0.05)]),
    "FieldSafe": (3600, 2, ("CashBrick", 3), [("RareCoins", 1, 1, 0.6), ("CipherDrive", 1, 1, 0.4), ("GoldBar", 1, 1, 0.3), ("KeyPurple", 1, 1, 0.1)]),
    "BullionCrate": (3600, 2, ("GoldBar", 3), [("PlatinumBar", 1, 1, 0.5), ("GoldBar", 1, 2, 0.5), ("Ridgeline1", 1, 1, 0.05)]),
    "CommandSafe": (3600, 2, ("BearerBonds", 1), [("CipherDrive", 1, 2, 0.8), ("SatPhone", 1, 1, 0.5), ("KeyGold", 1, 1, 0.15), ("Breakwater1", 1, 1, 0.08), ("FuseRed", 1, 1, 0.05)]),
}

# The blue key sits between green and purple: it opens armoury cages.
KEYS = [("KeyBlue", "Armoury Key", 1, 1, 380, 2, "key")]
ICONS["key"] = "Key"


def items():
    rows = [gear_item(i, n, w, h, v, t, IconName=ICONS[c]) for i, n, w, h, v, t, c in VALUABLES + KEYS]
    rows += [gear_item(i, n, w, h, v, t, IconName=ICONS[c], bCargo=True) for i, n, w, h, v, t, c in CARGO]
    return rows


def cargo_ids():
    return list(OLD_CARGO) + [c[0] for c in CARGO]


def recipe_lines():
    """The +Recipes lines for Config/DefaultGame.ini (python Tools/lo_loot.py prints them)."""
    out = []
    for cid, (seconds, level, (output, count), extras) in CRACK.items():
        ex = ",".join('(ItemId="{}",MinQuantity={},MaxQuantity={},Chance={})'.format(i, lo, hi, c) for i, lo, hi, c in extras)
        out.append('+Recipes=(Id="Crack{}",Inputs=((ItemId="{}",MinQuantity=1)),OutputId="{}",OutputQuantity={},Seconds={},WorkshopLevel={},Extras=({}))'
                   .format(cid, cid, output, count, seconds, level, ex))
    return out


def objectives(loot):
    """New loot spots: the blue-key armoury cage (door plus two spots). Placed in a map later."""
    return [
        {"Name": "KeyRoomBlue", "DisplayName": "Armoury Cage Door", "RaidSeconds": 3.5, "RestockSeconds": 1050.0, "Loot": []},
        {"Name": "ArmouryRack", "DisplayName": "Armoury Rack", "RaidSeconds": 9.0, "RestockSeconds": 1050.0,
         "Loot": [loot("AmmoHeavy", 30, 60), loot("AmmoShell", 12, 24, 0.6), loot("Latch2", 1, 1, 0.35), loot("Wasp2", 1, 1, 0.3),
                  loot("Dockhammer2", 1, 1, 0.3), loot("Corvid2", 1, 1, 0.25), loot("Rampart2", 1, 1, 0.2), loot("Longhand2", 1, 1, 0.15), loot("Corvid3", 1, 1, 0.05),
                  loot("AmmoCrate", 1, 1, 0.3)]},
        {"Name": "ArmouryLocker", "DisplayName": "Armoury Locker", "RaidSeconds": 9.0, "RestockSeconds": 1050.0,
         "Loot": [loot("PlateSet", 1, 2), loot("Armor2", 1, 1, 0.35), loot("Helm2", 1, 1, 0.35), loot("NightScope", 1, 1, 0.3),
                  loot("WeaponCase", 1, 1, 0.25), loot("KeyPurple", 1, 1, 0.1)]},
    ]


# Hand-placed extras per loot spot: (item, min, max, chance). Base guns in easy places, Mk2 behind locks, Mk3 in purple rooms,
# Ridgeline and Breakwater only in gold rooms and top cargo. Keys and cargo the same way.
LISTS = {
    "FreightCage": [("RationCrate", 1, 1, 0.25), ("SparesCrate", 1, 1, 0.12), ("Footlocker", 1, 1, 0.12)],
    "ColdStore": [("RationCrate", 1, 1, 0.15)],
    "ShopSafe": [("Latch1", 1, 1, 0.25), ("CashDuffel", 1, 1, 0.25), ("KeyBlue", 1, 1, 0.08)],
    "LiquorShelf": [("LiquorCrate", 1, 1, 0.08)],
    "TechStock": [("ElectronicsCrate", 1, 1, 0.2)],
    "FlatStash": [("Latch1", 1, 1, 0.2), ("Wasp1", 1, 1, 0.08), ("Warden1", 1, 1, 0.08), ("Armor0", 1, 1, 0.15)],
    "GridStore": [("SparesCrate", 1, 1, 0.15)],
    "SignalRoom": [("ElectronicsCrate", 1, 1, 0.15)],
    "BunkerCache": [("Dockhammer1", 1, 1, 0.25), ("Hornet1", 1, 1, 0.15), ("Bullhorn1", 1, 1, 0.1), ("AmmoCrate", 1, 1, 0.12), ("KeyBlue", 1, 1, 0.1)],
    "MilitaryPost": [("Corvid1", 1, 1, 0.2), ("Rampart1", 1, 1, 0.12), ("Longhand1", 1, 1, 0.1), ("AmmoCrate", 1, 1, 0.2), ("Corvid2", 1, 1, 0.06), ("KeyBlue", 1, 1, 0.15)],
    "ExchangeCash": [("CashDuffel", 1, 1, 0.2)],
    "ExchangeGold": [("BullionCrate", 1, 1, 0.08)],
    "OfficeServer": [("ElectronicsCrate", 1, 1, 0.15)],
    "OfficeSafe": [("Latch3", 1, 1, 0.1), ("FieldSafe", 1, 1, 0.12), ("CourierCase", 1, 1, 0.1)],
    "UWStoreRack": [("Latch2", 1, 1, 0.25), ("Wasp2", 1, 1, 0.2), ("Hornet2", 1, 1, 0.15), ("Warden2", 1, 1, 0.15), ("SparesCrate", 1, 1, 0.2)],
    "UWStoreLocker": [("Dockhammer2", 1, 1, 0.25), ("Bullhorn2", 1, 1, 0.15), ("HaulPack", 1, 1, 0.12), ("Footlocker", 1, 1, 0.2), ("KeyBlue", 1, 1, 0.1)],
    "UWStrongBoxes": [("CourierCase", 1, 1, 0.15)],
    "UWStrongSafe": [("Rampart3", 1, 1, 0.08), ("Longhand3", 1, 1, 0.08), ("Hornet3", 1, 1, 0.1), ("Wasp3", 1, 1, 0.15), ("Dockhammer3", 1, 1, 0.15), ("Corvid3", 1, 1, 0.1), ("Latch3", 1, 1, 0.15), ("FieldSafe", 1, 1, 0.2)],
    "UWGoldRack": [("Ridgeline1", 1, 1, 0.1), ("Breakwater1", 1, 1, 0.1), ("BullionCrate", 1, 1, 0.15)],
    "UWGoldCash": [("CommandSafe", 1, 1, 0.1), ("ExpeditionPack", 1, 1, 0.08)],
    "UWFuseSafe": [("Ridgeline2", 1, 1, 0.06), ("Breakwater2", 1, 1, 0.06)],
}

# Valuables by theme: each loot spot rolls from its themes. Items at the spot's own access tier (or one below) are the usual
# finds, one tier up is a lucky roll, two up is a jackpot. ACCESS matches Tools/loot_tiers.py: 0 open shelf ... 4 gold room.
THEMES = {
    "liquor": ("CigCarton", "Lighter", "RyeBottle", "GinBottle", "CigarBox", "AgedWhisky", "Cognac"),
    "tech": ("BatteryPack", "DeadRadio", "CrackedTablet", "Headset", "Smartphone", "Console", "Laptop", "GraphicsCard", "GpsUnit",
             "SatPhone", "CipherDrive", "DroneController", "VrHeadset", "EwRig"),
    "med": ("Painkillers", "Antibiotics", "DiagKit", "SurgicalKit", "VaccineCase", "Microscope"),
    "jewel": ("PasteJewels", "OldCoins", "SilverRing", "SilverEarrings", "Perfume", "Wristwatch", "GoldChain", "GoldEarrings",
              "DiamondRing", "SapphireNecklace", "Chronograph", "AmethystCase", "EmeraldCase", "RubyCase", "DiamondWatch",
              "HeirloomNecklace", "FlawlessDiamond"),
    "home": ("Magazines", "Paperback", "CardDeck", "Kettle", "CoffeeTin", "Comics", "TradingCards", "CarvedFigure", "PocketCamera",
             "SignedCard", "Statuette", "Painting", "GoldRecord", "JewelledEgg"),
    "scrap": ("ScrapBag", "SparkPlugs", "ScrapBrass", "CarStereo", "DashCam"),
    "military": ("Compass", "Binoculars", "Multitool", "GunOil", "CleaningKit", "Rangefinder", "NightScope", "ProMultitool", "FieldStove",
                 "ProCamera", "CollectorKnife", "ThermalScope", "BallisticPC", "Jammer", "JewelledDagger"),
    "vault": ("RareCoins", "GoldIdol", "BearerBonds", "PlatinumBar", "AncientMask"),
}
# spot: (access, themes)
SPOT_THEMES = {
    "FreightCage": (0, ("scrap", "military")), "FuelDepot": (0, ("scrap",)), "ColdStore": (0, ("med",)),
    "ShopTill": (0, ("liquor", "home")), "JewellerCase": (0, ("jewel",)), "PharmacyShelf": (0, ("med",)),
    "LiquorShelf": (0, ("liquor",)), "TechShelf": (0, ("tech",)), "FlatStash": (0, ("home", "jewel")), "MarketCashbox": (0, ("home",)),
    "GridStore": (1, ("tech", "scrap")), "SignalRoom": (1, ("tech",)), "BunkerCache": (1, ("military", "med")),
    "ExchangeCase": (1, ("jewel",)), "ShopSafe": (1, ("liquor", "jewel")), "TechStock": (1, ("tech",)), "OfficeServer": (1, ("tech",)),
    "MilitaryPost": (2, ("military",)), "OfficeSafe": (2, ("jewel", "home")), "UWStoreRack": (2, ("tech", "military")),
    "UWStoreLocker": (2, ("med", "military")),
    "ExchangeGold": (3, ("vault",)), "ExchangeCash": (3, ("vault",)), "ExchangeBoxes": (3, ("jewel", "vault", "home")),
    "UWStrongBoxes": (3, ("jewel", "home")), "UWStrongSafe": (3, ("vault", "military")),
    "UWGoldRack": (4, ("vault",)), "UWGoldCash": (4, ("vault", "jewel")), "UWFuseSafe": (4, ("jewel", "tech")),
    "ArmouryLocker": (2, ("military",)),
}
ROLL = {-1: 0.45, 0: 0.35, 1: 0.1, 2: 0.03}   # chance by (item tier - spot access)
PER_SPOT = 2.0                                  # extra valuables a full search gives on average


def themed(spot):
    """The valuable entries for one loot spot: (item, min, max, chance)."""
    if spot not in SPOT_THEMES:
        return []
    access, names = SPOT_THEMES[spot]
    tier = {v[0]: v[5] for v in VALUABLES}
    picks = []
    for theme in names:
        for item_id in THEMES[theme]:
            step = tier[item_id] - access
            if step in ROLL and item_id not in [p[0] for p in picks]:
                picks.append((item_id, ROLL[step]))
    # Scale so a spot gives about PER_SPOT valuables in all, whatever the size of its themes; keep the rare rolls rare.
    scale = min(1.0, PER_SPOT / max(0.01, sum(c for _, c in picks)))
    return [(i, 1, 2 if tier[i] == 0 else 1, round(max(0.01, c * scale), 3)) for i, c in picks]


def extend(rows, loot):
    """Adds LISTS to the loot spots in rows (each a DT_Objectives row) and returns rows."""
    for row in rows:
        for item_id, low, high, chance in LISTS.get(row["Name"], []) + themed(row["Name"]):
            row["Loot"].append(loot(item_id, low, high, chance))
    return rows


if __name__ == "__main__":
    print("\n".join(recipe_lines()))
