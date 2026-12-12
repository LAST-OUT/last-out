"""LAST OUT: loot tier list. Reads the real item, loot, recipe and shop data and writes project/loot-tiers.md.

Rarity is each item's Tier in the data (0 grey ... 4 red), which also sets its card colour. The tool checks it against how
hard the item is to get, scored the same way: a loot spot scores its access level (ACCESS: 0 open shelf ... 4 gold-key room) plus a step for a low roll
(50%+ none, 20-49% +1, 8-19% +2, under 8% +3). A shop unlock scores 1 + its district (+1 for 15+ runs); cheap starting stock (60 or less) scores 0. A workbench
item scores its hardest ingredient plus the workbench level above 1, at least its unlock's 1 + district. Cracked
cargo scores the cargo plus the roll step. Items whose source is two or more tiers off their own tier are flagged.
Items that are never found (issued kit, papers) are listed apart.
Run: python -I Tools/loot_tiers.py        (no engine needed; the Unreal modules are stubbed)
"""
import ast
import configparser
import os
import re
import sys
import types

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
OUT = os.path.join(ROOT, "project", "loot-tiers.md")
RARITY = ["Common", "Uncommon", "Rare", "Epic", "Legendary"]
COLOUR = ["grey", "green", "blue", "orange", "red"]


class Stub(types.ModuleType):
    """Stands in for unreal and the model helpers: any attribute is another stub, any call returns one."""

    def __getattr__(self, name):
        return Stub(name)

    def __call__(self, *a, **k):
        return Stub("call")


def load():
    for name in ("unreal", "lo_model", "lo_gear", "lo_real", "lo_materials"):
        sys.modules[name] = Stub(name)
    sys.path.insert(0, TOOLS)
    import lo_arms
    import lo_downtown
    import lo_underworks
    import lo_loot
    import lo_loot_pools
    import lo_hubs
    import lo_shops
    import lo_safe
    import lo_newcity

    tables = {"DT_Items": [], "DT_Objectives": [], "DT_Unlocks": []}

    def table(name, struct, rows):
        tables.setdefault(name, []).extend(rows)

    def merge_rows(name, rows):
        have = {r["Name"] for r in tables.setdefault(name, [])}
        tables[name].extend(r for r in rows if r["Name"] not in have)

    # Only build_content's data functions: the file builds maps when imported.
    with open(os.path.join(TOOLS, "build_content.py"), encoding="utf-8") as f:
        tree = ast.parse(f.read())
    keep = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name in ("item", "loot", "spots", "build_tables")]
    space = {"table": table, "merge_rows": merge_rows, "add_perch_zone": lambda *a: None, "json": __import__("json"),
             "lo_arms": lo_arms, "lo_downtown": lo_downtown, "lo_underworks": lo_underworks, "lo_loot": lo_loot,
             "lo_loot_pools": lo_loot_pools, "lo_hubs": lo_hubs, "lo_shops": lo_shops, "lo_safe": lo_safe, "lo_newcity": lo_newcity, "unreal": sys.modules["unreal"]}
    exec(compile(ast.Module(body=keep, type_ignores=[]), "build_content.py", "exec"), space)
    space["build_tables"]()
    return tables


def recipes():
    out = []
    with open(os.path.join(ROOT, "Config", "DefaultGame.ini"), encoding="utf-8") as f:
        for line in f:
            if not line.startswith("+Recipes="):
                continue
            rid = re.search(r'Id="(\w+)"', line).group(1)
            output = re.search(r'OutputId="(\w+)"', line).group(1)
            inputs = re.findall(r'\(ItemId="(\w+)",MinQuantity=(\d+)\)', line.split("Extras=")[0])
            extras = re.findall(r'\(ItemId="(\w+)",MinQuantity=\d+,MaxQuantity=\d+,Chance=([\d.]+)\)', line)
            level = int(re.search(r"WorkshopLevel=(\d+)", line).group(1))
            out.append({"Id": rid, "Output": output, "Inputs": inputs, "Extras": [(i, float(c)) for i, c in extras], "Level": level})
    return out


# How hard each loot spot is to reach: 0 open shelves and tills, 1 guarded or locked, 2 armed post or green-key room,
# 3 purple-key room or the Exchange vault heist, 4 gold-key bullion room. Spots not listed count as 1.
ACCESS = {
    "FreightCage": 0, "FuelDepot": 0, "ColdStore": 0, "ShopTill": 0, "JewellerCase": 0, "PharmacyShelf": 0,
    "LiquorShelf": 0, "TechShelf": 0, "FlatStash": 0, "MarketCashbox": 0,
    "GridStore": 1, "SignalRoom": 1, "BunkerCache": 1, "ExchangeCase": 1, "ShopSafe": 1, "TechStock": 1, "OfficeServer": 1,
    "MilitaryPost": 2, "GuardOutpost": 2, "OfficeSafe": 2, "UWStoreRack": 2, "UWStoreLocker": 2, "ArmouryRack": 2, "ArmouryLocker": 2,
    "ExchangeGold": 3, "GuardVault": 3, "ExchangeCash": 3, "ExchangeBoxes": 3, "UWStrongBoxes": 3, "UWStrongSafe": 3,
    "UWGoldRack": 4, "UWGoldCash": 4, "UWFuseSafe": 4,
}
ISSUED = ("Roadblock", "SpikeStrip", "BlueforKit")


def step(chance):
    """Extra rarity for a low roll."""
    return 0 if chance >= 0.5 else 1 if chance >= 0.2 else 2 if chance >= 0.08 else 3


def main():
    t = load()
    items = {r["Name"]: r for r in t["DT_Items"]}
    spots = {o["Name"]: o for o in t["DT_Objectives"]}
    unlock_by_recipe = {u["RecipeId"]: u for u in t["DT_Unlocks"] if u["RecipeId"] != "None"}
    shop = {u["ItemId"]: u for u in t["DT_Unlocks"] if u["ItemId"] != "None"}
    found = {}
    for o in t["DT_Objectives"]:
        for e in o["Loot"]:
            found.setdefault(e["ItemId"], []).append((e["Chance"], o["Name"], o["DisplayName"]))
    crafted, cracked = {}, {}
    for r in recipes():
        (cracked if r["Extras"] or r["Id"].startswith("Crack") else crafted).setdefault(r["Output"], []).append(r)
        for item_id, chance in r["Extras"]:
            cracked.setdefault(item_id, []).append(dict(r, Chance=chance))
    # Rarity = the easiest way to get it; recipes and cargo depend on other items, so settle it in a few passes.
    score = {}
    for _ in range(6):
        for iid in items:
            ways = [min(4, ACCESS.get(spot, 1) + step(c)) for c, spot, _ in found.get(iid, [])]
            u = shop.get(iid)
            if u:
                # Cheap starting stock (ammo, dressings) is common; other unlocks rise with their district.
                cheap = u["District"] == 0 and u["Price"] <= 60
                ways.append(0 if cheap else min(4, 1 + u["District"] + (1 if u["Extractions"] >= 15 else 0)))
            for r in crafted.get(iid, []):
                need = max((score.get(i, 4) for i, _ in r["Inputs"]), default=0) + r["Level"] - 1
                gate = unlock_by_recipe.get(r["Id"])
                ways.append(min(4, max(need, 1 + gate["District"] if gate else 0)))
            for r in cracked.get(iid, []):
                cargo = max((score.get(i, 4) for i, _ in r["Inputs"]), default=0)
                ways.append(min(4, cargo + (step(r["Chance"]) if "Chance" in r else 0)))
            if ways:
                score[iid] = min(ways)

    rows = []
    for iid, it in items.items():
        drops = sorted(found.get(iid, []), reverse=True)
        how = []
        if drops:
            how.append("found: " + ", ".join("{} {:.0%}".format(w, c) for c, _, w in drops[:4]) + (" +{} more".format(len(drops) - 4) if len(drops) > 4 else ""))
        for r in cracked.get(iid, []):
            if "Chance" in r:
                how.append("cracked {} {:.0%}".format(" + ".join(i for i, _ in r["Inputs"]), r["Chance"]))
            else:
                how.append("cracked from " + " + ".join(i for i, _ in r["Inputs"]))
        for r in crafted.get(iid, []):
            gate = unlock_by_recipe.get(r["Id"])
            how.append("workbench L{} from ".format(r["Level"]) + " + ".join("{} {}".format(q, i) for i, q in r["Inputs"])
                       + (" (unlock, district {})".format(gate["District"]) if gate else ""))
        u = shop.get(iid)
        if u:
            how.append("shop ${} after {} rep".format(u["Price"], u["Cost"]) + (", district {}".format(u["District"]) if u["District"] else "")
                       + (", {} runs".format(u["Extractions"]) if u["Extractions"] else ""))
        if iid in ISSUED or iid.startswith("Papers"):
            rarity = None
            how = ["comes with the vehicle" if iid.startswith("Papers") else "issued on duty, never found"]
        else:
            rarity = it.get("Tier", 0)
            if iid not in score:
                how.append("**no source found in the data**")
        rows.append((iid, it, rarity, how, score.get(iid)))

    lines = ["# Loot tier list", "",
             "Generated by `python -I Tools/loot_tiers.py` from the item, loot-table, recipe and shop data. Do not edit by",
             "hand; change the data and run it again.", "",
             "Rarity is the item's tier in the data, which is also its card colour in game. **Source** is how hard the item",
             "really is to get (the easiest of where it drops and how likely, the shop unlock, the workbench or cargo), on",
             "the same scale; **(!)** marks an item whose source is two or more tiers away from its rarity.", "",
             "| Rarity | Colour | Rule |", "|---|---|---|",
             "| Common | grey | a good roll (50%+) on an open shelf, till or depot |",
             "| Uncommon | green | a good roll somewhere guarded or locked, or a starting shop unlock |",
             "| Rare | blue | armed posts and green-key rooms, low rolls in locked spots, district-1 unlocks |",
             "| Epic | orange | purple-key rooms and the vault heist, rare rolls, district-2 unlocks |",
             "| Legendary | red | gold-key rooms, very rare rolls, district-3 endgame unlocks |", "",
             "Access levels: 0 open (shelves, tills, depots, stashes), 1 guarded or locked (back-room safes, stock cages, the",
             "bunker, Grid Store, signal and server rooms), 2 armed post, green- or blue-key room (Post 4, downtown strongroom, armoury,",
             "Underworks storeroom), 3 purple-key room or the Exchange vault heist, 4 gold-key bullion room.", ""]
    mismatch = []
    for r in range(4, -1, -1):
        group = sorted((x for x in rows if x[2] == r), key=lambda x: -x[1]["BaseValue"])
        lines += ["## {} ({}): {}".format(RARITY[r], COLOUR[r], len(group)), "",
                  "| Item | Id | Value | Grid | Source | How you get it |", "|---|---|---|---|---|---|"]
        for iid, it, rarity, how, source in group:
            off = source is not None and abs(source - rarity) >= 2
            now = "-" if source is None else RARITY[source] + (" (!)" if off else "")
            if off:
                mismatch.append((iid, RARITY[rarity], RARITY[source]))
            lines.append("| {} | `{}` | ${} | {}x{} | {} | {} |".format(it["DisplayName"], iid, it["BaseValue"], it["GridSize"]["X"],
                                                                      it["GridSize"]["Y"], now, "; ".join(how)))
        lines.append("")
    lines += ["## Not loot", "", "| Item | Id | How you get it |", "|---|---|---|"]
    for iid, it, rarity, how, _ in rows:
        if rarity is None:
            lines.append("| {} | `{}` | {} |".format(it["DisplayName"], iid, "; ".join(how)))
    lines += ["", "## Source checks ({})".format(len(mismatch)), "",
              "Items whose tier and source are two or more steps apart: move the drop, or change the tier.", ""]
    for iid, tier, source in mismatch:
        lines.append("- `{}`: tier {}, source {}".format(iid, tier, source))
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    counts = [sum(1 for x in rows if x[2] == r) for r in range(5)]
    print("items {}, spots {}; {} ; not loot {}; source checks {}".format(
        len(items), len(spots), ", ".join("{} {}".format(RARITY[r], counts[r]) for r in range(5)),
        sum(1 for x in rows if x[2] is None), len(mismatch)))
    for iid, tier, source in mismatch:
        print("  check {}: tier {}, source {}".format(iid, tier, source))
    print("wrote " + OUT)


if __name__ == "__main__":
    main()
