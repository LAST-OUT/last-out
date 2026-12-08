"""Street shops: one stock table per store type, built into DT_Shops (struct LOShopRow).

Each store has a header row (Name = the store id) with its sign, kicker line, icon and, for the pawn shop, the
share of value it pays for goods. Every other row is one line of stock: the item, its price for one purchase,
how many come per purchase, and how many purchases the counter holds before it restocks (0 = never runs out).

Shops sell everyday supplies at a mark-up over value, so they never undercut raiding: weapons need their unlock
first (the same node as the Black Market), and nothing above tier 1 is sold here.
"""

# Store id: (display name, kicker, icon, pawn buy rate)
STORES = {
    "GunStore": ("Gun Store", "Rounds, oil and the basics. Licensed lines only.", "Pistol", 0.0),
    "Clinic": ("Clinic", "Patch up before you head back out.", "Medkit", 0.0),
    "Hardware": ("Hardware", "Fuel, parts and tools for the yard.", "Wrench", 0.0),
    "Pawn": ("Pawn Shop", "Buys clean goods for cash. Sells what nobody came back for.", "Cash", 0.55),
    "Clothes": ("Outfitters", "Packs and soft armour off the rack.", "Hanger", 0.0),
    "Food": ("General Store", "Tins, coffee and smokes.", "Tin", 0.0),
}

# Store id: [(item id, price, quantity per purchase, stock per restock, unlock needed)]
STOCK = {
    "GunStore": [
        ("AmmoLight", 70, 30, 8, "LightRounds"),
        ("AmmoShell", 80, 12, 15, "Shells"),
        ("AmmoHeavy", 110, 30, 6, "HeavyRounds"),
        ("Latch1", 110, 1, 3, "Latch1"),
        ("Wasp1", 260, 1, 2, "Wasp1"),
        ("Dockhammer1", 300, 1, 2, "Dockhammer1"),
        ("GunOil", 150, 1, 4, ""),
        ("CleaningKit", 190, 1, 3, ""),
    ],
    "Clinic": [
        ("MedKit", 80, 1, 12, "MedKits"),
        ("Painkillers", 95, 1, 8, ""),
        ("Antibiotics", 260, 1, 3, ""),
    ],
    "Hardware": [
        ("FuelCan", 140, 1, 6, ""),
        ("BatteryPack", 80, 1, 8, ""),
        ("SparkPlugs", 55, 1, 8, ""),
        ("Wire", 110, 1, 5, ""),
        ("Multitool", 210, 1, 3, ""),
        ("FuseT1", 340, 1, 2, "Fuses1"),
    ],
    "Pawn": [
        ("Lighter", 60, 1, 4, ""),
        ("CardDeck", 35, 1, 4, ""),
        ("PocketCamera", 230, 1, 2, ""),
        ("Smartphone", 240, 1, 2, ""),
        ("Binoculars", 280, 1, 2, ""),
    ],
    "Clothes": [
        ("FieldPack", 160, 1, 4, "Packs1"),
        ("HaulPack", 600, 1, 1, "Packs2"),
        ("Armor0", 90, 1, 4, "Armor0"),
        ("Helm1", 110, 1, 4, "Helm1"),
    ],
    "Food": [
        ("Rations", 30, 1, 20, ""),
        ("CoffeeTin", 55, 1, 10, ""),
        ("CigCarton", 70, 1, 10, ""),
        ("GinBottle", 180, 1, 4, ""),
    ],
}


def rows():
    out = []
    for shop, (name, kicker, icon, rate) in STORES.items():
        out.append({"Name": shop, "Shop": shop, "ItemId": "None", "DisplayName": name, "Kicker": kicker,
                    "IconName": icon, "Price": 0, "Quantity": 0, "Stock": 0, "Unlock": "None", "BuyRate": rate})
        for item_id, price, qty, stock, unlock in STOCK[shop]:
            out.append({"Name": shop + "_" + item_id, "Shop": shop, "ItemId": item_id, "DisplayName": "", "Kicker": "",
                        "IconName": "None", "Price": price, "Quantity": qty, "Stock": stock,
                        "Unlock": unlock or "None", "BuyRate": 0.0})
    return out


def check(item_values):
    """Problems with the stock: unknown items, or a price under the item's value (a free profit at the pawn shop)."""
    problems = []
    for shop, lines in STOCK.items():
        for item_id, price, qty, _, _ in lines:
            if item_id not in item_values:
                problems.append("%s sells unknown item %s" % (shop, item_id))
            elif price < item_values[item_id] * qty:
                problems.append("%s sells %s under its value" % (shop, item_id))
    return problems


def counter(b, kind, x, y, z, yaw, folder, tag=None):
    """The shop station for a storefront: the counter mesh plus the page it opens. Use it in place of a plain
    SM_LO_ShopCounter prop. z is the floor height; keep 1.5 m of clear floor in front and no station beside it."""
    import unreal
    a = b.spawn(unreal.LOShopCounter, x, y, z + 50, yaw, folder, "ShopCounter_" + kind)
    a.set_editor_property("shop_id", kind)
    a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_ShopCounter"))
    a.set_editor_property("tags", [unreal.Name(t) for t in ("ShopCounter", "Shop_" + kind, tag) if t])
    return a
