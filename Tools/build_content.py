"""LAST OUT content builder.

Creates data tables, materials, Blueprint subclasses and the Raven's Gate slice map.
Only touches /Game/LastOut. Existing assets are kept, so replaced art is safe. Maps are built only when
missing. -LORebuildMap regenerates Raven's Gate and -LORebuildPerch regenerates Black Perch, discarding
manual edits to that map.
"""
import json
import math
import os
import random
import sys
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools"))
import lo_arms
import lo_loot
import lo_loot_pools
import lo_bay
import lo_city
import lo_downtown
import lo_underworks
import lo_station
import lo_exits
import lo_smuggler
import lo_infra
import lo_islands
import lo_isle_loot
import lo_loot_spots
import lo_hubs
import lo_isle_dress
import lo_isle_outpost
import lo_isle_rooms
import lo_isle_town
import lo_fob
import lo_sellspots
import lo_shops
import lo_exchange
import lo_gate_districts
import lo_materials
import lo_opening
import lo_outskirts
import lo_sounds

ROOT = "/Game/LastOut"
MAP = ROOT + "/Maps/L_RavensGate_Slice"
PERCH = ROOT + "/Maps/L_BlackPerch"
OUTSKIRTS = ROOT + "/Maps/L_Outskirts"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def log(text):
    unreal.log("LOBUILD " + text)


def create(name, folder, cls, factory):
    path = "{}/{}/{}".format(ROOT, folder, name)
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path), False
    asset = TOOLS.create_asset(name, "{}/{}".format(ROOT, folder), cls, factory)
    if not asset:
        raise RuntimeError("could not create " + path)
    log("created " + path)
    return asset, True


# ---------------------------------------------------------------- Data tables

def table(name, struct_name, rows):
    factory = unreal.DataTableFactory()
    factory.set_editor_property("struct", unreal.load_object(None, "/Script/LAST_OUT." + struct_name))
    asset, new = create(name, "Data", unreal.DataTable, factory)
    if new:
        if not unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(asset, json.dumps(rows)):
            raise RuntimeError("bad rows for " + name)
        EAL.save_loaded_asset(asset)
    elif "-lorebuilddata" in unreal.SystemLibrary.get_command_line().lower():
        merge_rows(name, rows)  # -LORebuildData refreshes these rows too


def item(name, text, w, h, value, color, rows=0, sell=True, tier=0):
    """A plain item. Tier (0 grey ... 4 red) is its rarity and card colour; see project/loot-tiers.md."""
    return {"Name": name, "DisplayName": text, "GridSize": {"X": w, "Y": h}, "BaseValue": value,
            "BackpackRows": rows, "bSellable": sell, "Tier": tier,
            "Color": {"R": color[0], "G": color[1], "B": color[2], "A": 1.0}, "Icon": ""}


def spots(rows):
    """Loot spots with the themed extras from lo_loot.LISTS added, then part of each moved to its shared pool."""
    return lo_loot_pools.apply(lo_loot.extend(rows, loot), loot)


def loot(item_id, low, high, chance=1.0):
    return {"ItemId": item_id, "MinQuantity": low, "MaxQuantity": high, "Chance": chance}


def build_tables():
    table("DT_Items", "LOItemRow", [
        item("MedKit", "Field Dressing Kit", 1, 1, 45, (0.35, 0.08, 0.08)),
        item("Rations", "Ration Tins", 1, 1, 15, (0.2, 0.22, 0.08)),
        item("Wire", "Copper Spool", 2, 1, 60, (0.3, 0.13, 0.05)),
        item("FuelCan", "Fuel Can", 1, 2, 80, (0.3, 0.03, 0.03)),
        item("PartsCrate", "Machine Parts", 2, 2, 140, (0.12, 0.15, 0.18)),
        item("PowerCell", "Grid Power Cell", 2, 2, 320, (0.03, 0.2, 0.25), tier=1),
        item("FieldPack", "Field Pack", 2, 2, 90, (0.12, 0.12, 0.05), rows=3),
        item("BlueforKit", "BLUEFOR Issue Kit", 2, 1, 0, (0.03, 0.1, 0.35), sell=False),
    ])
    table("DT_Objectives", "LOObjectiveRow", spots([
        {"Name": "FreightCage", "DisplayName": "Freight Cage 7", "RaidSeconds": 6.0, "RestockSeconds": 180.0,
         "Loot": [loot("PartsCrate", 1, 1), loot("Wire", 1, 3), loot("FieldPack", 1, 1, 0.3), loot("Rations", 1, 4, 0.7)]},
        {"Name": "FuelDepot", "DisplayName": "Fuel Depot", "RaidSeconds": 7.0, "RestockSeconds": 180.0,
         "Loot": [loot("FuelCan", 1, 1), loot("FuelCan", 1, 1), loot("MedKit", 1, 2, 0.5)]},
        {"Name": "ColdStore", "DisplayName": "Cold Store", "RaidSeconds": 8.0, "RestockSeconds": 240.0,
         "Loot": [loot("MedKit", 1, 3), loot("Rations", 2, 5), loot("PowerCell", 1, 1, 0.25)]},
    ]))
    # Masks are allowed in the Core because the market there only buys from masked players.
    core = {"Name": "LivingCore", "DisplayName": "The Living Core", "bAllowPvP": False, "bAllowMaskUp": True,
            "bDamageProtectedSettlers": False, "bRaiderDropsSecured": True, "bBlueforDropsSecured": False,
            "bDisconnectDropsSecured": False, "ContainerLifetime": 600.0}
    belt = dict(core, Name="LogisticsBelt", DisplayName="The Logistics Belt", bAllowPvP=True, bAllowMaskUp=True)
    reach = dict(belt, Name="OuterReach", DisplayName="The Outer Reach", bDamageProtectedSettlers=True)
    perch = dict(core, Name="BlackPerch", DisplayName="Black Perch", bAllowMaskUp=False, bRaiderDropsSecured=False)
    table("DT_Zones", "LOZoneRow", [core, belt, reach, perch])
    add_perch_zone(perch)
    merge_rows("DT_Zones", [dict(reach, Name="Underworks", DisplayName="The Underworks"), dict(reach, Name="Spire", DisplayName="The Spire")])
    merge_rows("DT_Zones", [dict(perch, Name="Lowfield", DisplayName="Lowfield"), dict(belt, Name="Brickyards", DisplayName="The Brickyards"), dict(belt, Name="Ridge", DisplayName="The Ridge")])
    merge_rows("DT_Zones", lo_hubs.zones(core, belt, reach))  # island districts and hubs
    merge_rows("DT_Items", [
        item("SignalModule", "Signal Module", 2, 1, 260, (0.05, 0.12, 0.3), tier=1),
        item("FieldOptics", "Field Optics", 1, 1, 220, (0.05, 0.16, 0.08), tier=2),
        item("PlateSet", "Plate Set", 2, 2, 300, (0.1, 0.12, 0.07), tier=1),
        item("Drill", "Yard Drill", 2, 1, 350, (0.3, 0.16, 0.02), tier=2),
        item("TradeGoods", "Trade Goods", 2, 2, 260, (0.25, 0.2, 0.1)),
    ])
    merge_rows("DT_Objectives", spots([
        {"Name": "GridStore", "DisplayName": "Grid Store", "RaidSeconds": 14.0, "RestockSeconds": 420.0,
         "Loot": [loot("PowerCell", 1, 1), loot("PowerCell", 1, 1, 0.6), loot("Wire", 1, 2), loot("KeyGreen", 1, 1, 0.25)]},
        {"Name": "SignalRoom", "DisplayName": "Spire Signal Room", "RaidSeconds": 10.0, "RestockSeconds": 300.0,
         "Loot": [loot("SignalModule", 1, 1), loot("SignalModule", 1, 1, 0.35), loot("Wire", 1, 2, 0.6)]},
        {"Name": "BunkerCache", "DisplayName": "Bunker Cache", "RaidSeconds": 10.0, "RestockSeconds": 300.0,
         "Loot": [loot("MedKit", 1, 3), loot("PlateSet", 1, 1, 0.4), loot("Rations", 2, 5), loot("FieldPack", 1, 1, 0.3), loot("AmmoLight", 15, 40, 0.6), loot("Wasp2", 1, 1, 0.12), loot("Helm2", 1, 1, 0.15), loot("MedicalCargo", 1, 1, 0.35)]},
        {"Name": "MilitaryPost", "DisplayName": "Post 4", "RaidSeconds": 9.0, "RestockSeconds": 360.0,
         "Loot": [loot("FieldOptics", 1, 1), loot("PlateSet", 1, 1, 0.35), loot("MedKit", 1, 2, 0.5), loot("AmmoHeavy", 15, 40, 0.6), loot("Corvid1", 1, 1, 0.12), loot("Armor3", 1, 1, 0.08), loot("WeaponCase", 1, 1, 0.3), loot("ArmouryCrate", 1, 1, 0.08), loot("KeyPurple", 1, 1, 0.1)]},
    ]))

    # BLUEFOR checkpoint kit, issued on duty (see LORoadblock.h).
    merge_rows("DT_Items", [
        item("Roadblock", "Roadblock", 2, 1, 0, (0.05, 0.12, 0.4), sell=False),
        item("SpikeStrip", "Spike Strip", 2, 1, 0, (0.05, 0.12, 0.4), sell=False),
    ])
    merge_rows("DT_Items", [
        item("Jewellery", "Cut Stones", 1, 1, 170, (0.3, 0.05, 0.25), tier=1),
        item("CashBrick", "Bundled Notes", 1, 1, 210, (0.08, 0.2, 0.08)),
        item("GoldBar", "Exchange Gold", 2, 1, 520, (0.45, 0.28, 0.03), tier=3),
    ])
    merge_rows("DT_Objectives", spots([
        {"Name": "ExchangeCase", "DisplayName": "Exchange Jewellers", "RaidSeconds": 4.0, "RestockSeconds": 420.0,
         "Loot": [loot("Jewellery", 1, 2)]},
        {"Name": "ExchangeVault", "DisplayName": "Exchange Vault", "RaidSeconds": 45.0, "RestockSeconds": 300.0, "Loot": []},
        {"Name": "ExchangeGold", "DisplayName": "Exchange Gold Rack", "RaidSeconds": 12.0, "RestockSeconds": 900.0,
         "Loot": [loot("GoldBar", 1, 1), loot("GoldBar", 1, 1), loot("GoldBar", 1, 1, 0.4)]},
        {"Name": "ExchangeCash", "DisplayName": "Exchange Cash Table", "RaidSeconds": 9.0, "RestockSeconds": 900.0,
         "Loot": [loot("CashBrick", 1, 3), loot("CashBrick", 1, 2, 0.5)]},
        {"Name": "ExchangeBoxes", "DisplayName": "Deposit Boxes", "RaidSeconds": 10.0, "RestockSeconds": 900.0,
         "Loot": [loot("Jewellery", 1, 3), loot("CashBrick", 1, 1, 0.5), loot("SignalModule", 1, 1, 0.15), loot("KeyGold", 1, 1, 0.08), loot("FuseRed", 1, 1, 0.04)]},
    ]))
    merge_rows("DT_Objectives", spots(lo_downtown.objectives(loot)))
    merge_rows("DT_Objectives", spots(lo_underworks.objectives(loot)))
    merge_rows("DT_Objectives", spots(lo_loot.objectives(loot)))
    merge_rows("DT_Items", lo_arms.items())
    merge_rows("DT_Items", lo_loot.items())
    table("DT_Unlocks", "LOUnlockRow", lo_arms.unlocks())
    merge_rows("DT_Unlocks", lo_arms.unlocks())
    if hasattr(unreal, "LOShopRow"):  # street stores, one stock table each; needs the C++ build
        table("DT_Shops", "LOShopRow", lo_shops.rows())
    else:
        unreal.log_warning("LOShopRow not compiled yet; skipping DT_Shops")


def merge_rows(name, rows):
    """Adds rows whose names are missing. Rows that exist are kept, unless -LORebuildData is given."""
    asset = EAL.load_asset(ROOT + "/Data/" + name)
    lib = unreal.DataTableFunctionLibrary
    have = [str(n) for n in lib.get_data_table_row_names(asset)]
    again = "-lorebuilddata" in unreal.SystemLibrary.get_command_line().lower()
    new = [r for r in rows if again or r["Name"] not in have]
    if new:
        names = [r["Name"] for r in new]
        kept = [r for r in json.loads(lib.export_data_table_to_json_string(asset)) if r["Name"] not in names]
        if not lib.fill_data_table_from_json_string(asset, json.dumps(kept + new)):
            raise RuntimeError("row update failed for " + name)
        EAL.save_loaded_asset(asset)
        log("{} rows added: {}".format(name, ", ".join(r["Name"] for r in new)))


def add_perch_zone(perch):
    """One-time update for zone tables made before Black Perch existed. Keeps every other value."""
    asset = EAL.load_asset(ROOT + "/Data/DT_Zones")
    lib = unreal.DataTableFunctionLibrary
    if "BlackPerch" in [str(n) for n in lib.get_data_table_row_names(asset)]:
        return
    rows = json.loads(lib.export_data_table_to_json_string(asset))
    for row in rows:
        if row["Name"] == "LivingCore":
            row["bAllowMaskUp"] = True
    rows.append(perch)
    if not lib.fill_data_table_from_json_string(asset, json.dumps(rows)):
        raise RuntimeError("zone update failed")
    EAL.save_loaded_asset(asset)
    log("zones updated: BlackPerch added, masks allowed in LivingCore")


# ---------------------------------------------------------------- Materials

def build_materials():
    """Textured surfaces. Run build_art.py first: it makes the textures and the props."""
    return lo_materials.materials()


# ---------------------------------------------------------------- Blueprints

def blueprint(name, parent):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    asset, new = create(name, "Blueprints", unreal.Blueprint, factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(asset)
    cls = asset.generated_class()
    return asset, cls, unreal.get_default_object(cls), new


def build_blueprints(mats):
    classes = {}
    for name, parent, mat in [
        ("BP_SupplyTarget", unreal.LOSupplyTarget, "FreightOchre"), ("BP_LootContainer", unreal.LOLootContainer, "Rust"),
        ("BP_ExtractionPoint", unreal.LOExtractionPoint, "Green"), ("BP_DutyTerminal", unreal.LODutyTerminal, "Blue"),
        ("BP_MarketTerminal", unreal.LOMarketTerminal, "Plaster"),
        ("BP_Rook", unreal.LORook, "Char"), ("BP_Locker", unreal.LOLocker, "Steel"),
        ("BP_TravelTerminal", unreal.LOTravelTerminal, "FreightTeal"), ("BP_MedicalPost", unreal.LOMedicalPost, "Plaster"),
        ("BP_AlarmPanel", unreal.LOAlarmPanel, "Steel"), ("BP_Fence", unreal.LOFence, "Char"), ("BP_Plot", unreal.LOPlot, "Steel"),
        ("BP_Territory", unreal.LOTerritory, "Rust"), ("BP_Stash", unreal.LOStash, "Char"), ("BP_Outfitter", unreal.LOOutfitter, "FreightOchre"), ("BP_MotorPool", unreal.LOMotorPool, "FreightOchre"),
    ]:
        asset, cls, cdo, new = blueprint(name, parent)
        if new:
            cdo.get_editor_property("mesh").set_material(0, mats[mat])
            EAL.save_loaded_asset(asset)
        classes[name] = cls
    for name, parent in [("BP_LOCharacter", unreal.LOCharacter), ("BP_LOPlayerController", unreal.LOPlayerController), ("BP_SecurityCamera", unreal.LOSecurityCamera)]:
        asset, cls, cdo, new = blueprint(name, parent)
        if new:
            EAL.save_loaded_asset(asset)
        classes[name] = cls
    asset, cls, cdo, new = blueprint("BP_LOGameMode", unreal.LOGameMode)
    if new:
        cdo.set_editor_property("default_pawn_class", classes["BP_LOCharacter"])
        cdo.set_editor_property("player_controller_class", classes["BP_LOPlayerController"])
        cdo.set_editor_property("container_class", classes["BP_LootContainer"])
        EAL.save_loaded_asset(asset)
    classes["BP_LOGameMode"] = cls
    return classes


# ---------------------------------------------------------------- Map

class MapBuilder:
    def __init__(self, mats, classes):
        self.m = mats
        self.c = classes
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.shapes = {n: unreal.load_asset("/Engine/BasicShapes/" + n) for n in ("Cube", "Cylinder", "Sphere")}

    def spawn(self, cls, x, y, z, yaw=0.0, folder="Gameplay", label=None, pitch=0.0, roll=0.0):
        actor = self.actors.spawn_actor_from_class(cls, unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
        if not actor:
            raise RuntimeError("spawn failed: {}".format(cls))
        actor.set_folder_path(folder)
        if label:
            actor.set_actor_label(label)
        return actor

    def box(self, x, y, z, sx, sy, sz, mat, folder, yaw=0.0, pitch=0.0, roll=0.0, shape="Cube", solid=True):
        """Centre position and full size, both in cm."""
        a = self.spawn(unreal.StaticMeshActor, x, y, z, yaw, folder, pitch=pitch, roll=roll)
        comp = a.static_mesh_component
        comp.set_static_mesh(self.shapes[shape])
        if mat == "Ruin" and sz == 100 and z == -50:
            mat = "Dirt"
            a.tags = ["Dirt"]
        comp.set_material(0, self.m[mat])
        a.set_actor_scale3d(unreal.Vector(sx / 100.0, sy / 100.0, sz / 100.0))
        if not solid:
            comp.set_collision_profile_name("NoCollision")
        return a

    def text(self, words, x, y, z, yaw, size, color, folder="Signs"):
        a = self.spawn(unreal.TextRenderActor, x, y, z, yaw, folder)
        t = a.text_render
        t.set_text(words)
        t.set_world_size(size)
        t.set_text_render_color(unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        t.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        # A board behind the letters, so the sign is never read backwards.
        wide, rad = len(words) * size * 0.56 + size * 0.5, math.radians(yaw)
        self.box(x - 5 * math.cos(rad), y - 5 * math.sin(rad), z + size * 0.42, 4, wide, size * 1.35, "Char", folder, yaw=yaw, solid=False)

    def point(self, x, y, z, color, intensity, radius, folder, shadows=False):
        a = self.spawn(unreal.PointLight, x, y, z, 0, folder)
        c = a.point_light_component
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        c.set_light_color(unreal.LinearColor(color[0], color[1], color[2], 1))
        c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        c.set_intensity(intensity / 200.0)  # callers pass relative brightness
        c.set_attenuation_radius(radius)
        c.set_cast_shadows(shadows)
        return a

    def prop(self, name, x, y, z=0.0, yaw=0.0, folder="Props", scale=1.0, pitch=0.0, roll=0.0, paint=None, world=None, solid=True):
        """A modelled prop, standing on z. paint swaps its first material, world swaps all of them for a world-fixed one."""
        a = self.spawn(unreal.StaticMeshActor, x, y, z, yaw, folder, pitch=pitch, roll=roll)
        comp = a.static_mesh_component
        import lo_fab  # an owned Fab pack may have a better one of this prop
        fab = lo_fab.pick(name, x, y)
        mesh = EAL.load_asset(fab or "{}/Meshes/{}".format(ROOT, name))
        if not mesh:
            raise RuntimeError("missing mesh {}: run build_art.py".format(name))
        comp.set_static_mesh(mesh)
        if fab:
            if paint:
                tinted = lo_fab.tinted(name, paint)
                if tinted:
                    comp.set_material(0, tinted)
        elif world:
            for i in range(len(mesh.static_materials)):
                comp.set_material(i, self.m[world])
        elif paint:
            import lo_restyle  # a Blender model keeps its baked wear and only takes the colour
            baked = mesh.get_material(0)
            tinted = lo_restyle.variant(name[len("SM_LO_"):], paint) if baked and baked.get_name().startswith("MI_LO_B_") else None
            comp.set_material(0, tinted or self.m["P_" + paint])
        a.set_actor_scale3d(unreal.Vector(*scale) if isinstance(scale, tuple) else unreal.Vector(scale, scale, scale))
        if not solid:
            comp.set_collision_profile_name("NoCollision")
        return a

    def street_light(self, x, y, lit):
        f = "Core/Lights" if lit else "Belt/Lights"
        yaw = 90 if y < 0 else -90  # the arm reaches over the road
        self.prop("SM_LO_Lamp" if lit else "SM_LO_LampDead", x, y, 0, yaw, f, roll=0 if lit else 6)
        if lit:
            self.point(x, y + (112 if y < 0 else -112), 440, (1.0, 0.72, 0.4), 9000, 1400, f, True)

    def house(self, x, y, w, d, h, yaw_sign):
        """Intact building with lit windows facing the main street."""
        f = "Core/Buildings"
        odd = int(abs(x) // 100) % 2
        self.box(x, y, h / 2, w, d, h, "Brick" if odd else "Plaster", f)
        self.box(x, y, 25, w + 10, d + 10, 50, "Concrete", f)
        self.box(x, y, h + 6, w + 40, d + 40, 14, "Concrete", f)
        for level in (300,):
            if level < h - 120:
                self.box(x, y, level, w + 8, d + 8, 14, "Concrete", f, solid=False)
        if odd:
            self.prop("SM_LO_Gable", x, y, h + 12, 90, f, scale=((d + 90) / 100.0, (w + 90) / 100.0, 2.1), world="Roof")
            self.box(x + w * 0.3, y + d * 0.2, h + 130, 70, 70, 260, "Brick", f, solid=False)
            self.box(x + w * 0.3, y + d * 0.2, h + 265, 84, 84, 14, "Concrete", f, solid=False)
        else:  # flat roof with a parapet and plant
            for s in (-1, 1):
                self.box(x, y + s * (d / 2 + 10), h + 45, w + 40, 20, 70, "Plaster", f)
                self.box(x + s * (w / 2 + 10), y, h + 45, 20, d, 70, "Plaster", f)
            self.box(x - w * 0.2, y, h + 60, 180, 120, 100, "Steel", f)
            self.box(x + w * 0.2, y - d * 0.15, h + 45, 110, 110, 70, "White", f)
        front = y + yaw_sign * (d / 2 + 2)
        for i in (-1, 0, 1):
            self.prop("SM_LO_Shopfront", x + i * (w / 3), front, 0, 90 * yaw_sign, f, scale=(1, w / 3 / 300.0, 0.94), solid=False)
            if i or odd:
                self.prop("SM_LO_AwningRed" if odd else "SM_LO_AwningTeal", x + i * (w / 3), front, 292, 90 * yaw_sign, f, scale=(0.8, 0.96, 1), solid=False)
        if h > 480:
            self.prop("SM_LO_Slats", x - w / 3, front, h - 112, 90 * yaw_sign, f, scale=(1, w / 900.0, 1), solid=False)
            for i in (0, 1):
                self.prop("SM_LO_PaneLit" if (i + odd) % 2 else "SM_LO_Pane", x + i * w / 3, front, h - 115, 90 * yaw_sign, f, solid=False)
            # Balcony over the shop, with a glass rail
            bx, bw = x + w / 6, w * 0.62
            self.box(bx, front + yaw_sign * 62, 306, bw, 124, 14, "Concrete", f, solid=False)
            self.box(bx, front + yaw_sign * 120, 356, bw - 10, 3, 78, "ShopGlass", f, solid=False)
            self.box(bx, front + yaw_sign * 120, 398, bw, 8, 6, "Char", f, solid=False)
            for s in (-1, 1):
                self.box(bx + s * (bw / 2 - 4), front + yaw_sign * 62, 398, 8, 120, 6, "Char", f, solid=False)
                self.box(bx + s * (bw / 2 - 4), front + yaw_sign * 120, 354, 7, 7, 86, "Char", f, solid=False)
                self.box(bx + s * (bw / 2 - 4), front + yaw_sign * 62, 356, 3, 112, 78, "ShopGlass", f, solid=False)
        # Corners, a cornice and cooling units, so the walls are not one flat sheet
        for sx in (-1, 1):
            for sy in (-1, 1):
                self.box(x + sx * w / 2, y + sy * d / 2, h / 2, 34, 34, h, "Concrete", f, solid=False)
            self.box(x + sx * (w / 2 + 22), y - d * 0.22, h * 0.72, 44, 92, 66, "CarWhite", f, solid=False)
            self.box(x + sx * (w / 2 + 45), y - d * 0.22, h * 0.72, 3, 52, 52, "Char", f, solid=False)
        self.box(x, y, h - 8, w + 22, d + 22, 14, "Concrete", f, solid=False)
        rng = random.Random(int(x * 7 + y))
        for side in (1, -1):
            face = y + side * (d / 2 + 1)
            for i in range(-1, 2):
                for level in (175, 435):
                    if level < h - 60 and side != yaw_sign:
                        lit = rng.random() < (0.75 if side == yaw_sign else 0.35)
                        self.prop("SM_LO_Window" if lit else "SM_LO_WindowDark", x + i * w / 3.4, face, level, 90 * side, f, solid=False)
        for side in (1, -1):
            for level in (175, 435):
                if level < h - 60:
                    self.prop("SM_LO_Window" if rng.random() < 0.5 else "SM_LO_WindowDark", x + side * (w / 2 + 1), y, level, 0 if side > 0 else 180, f, solid=False)
        self.prop("SM_LO_HouseDoor", x + w * 0.28, y - yaw_sign * (d / 2 + 5), 0, -90 * yaw_sign, f, solid=False)
        self.box(x - w / 2 + 25, y + yaw_sign * (d / 2 + 8), h / 2, 12, 12, h, "Steel", f, shape="Cylinder", solid=False)
        self.point(x, y + yaw_sign * (d / 2 + 90), 235, (1.0, 0.7, 0.4), 1600, 600, f)

    def warehouse(self, x, y, w, d, h, broken):
        """Open-fronted shed. The front faces the road at y = 0."""
        f = "Belt/Warehouses"
        back = 1 if y > 0 else -1
        wall = "Brick" if broken else "Roof"
        self.box(x, y + back * d / 2, h / 2, w, 30, h, wall, f)
        self.box(x - w / 2, y, h / 2, 30, d, h, wall, f)
        self.box(x, y + back * (d / 2 - 2), 60, w + 6, 34, 120, "Concrete", f)
        self.box(x - w / 2, y, 60, 36, d + 4, 120, "Concrete", f)
        for i in range(5):
            self.box(x - w / 2 + 30 + i * (w - 60) / 4, y + back * (d / 2 - 28), h / 2, 24, 24, h, "Steel", f, solid=False)
        if broken:
            self.box(x + w / 2, y + back * d * 0.3, h * 0.3, 30, d * 0.4, h * 0.6, wall, f)
            self.box(x - w * 0.2, y + back * d * 0.2, h * 0.72, w * 0.6, d * 0.6, 25, "Roof", f, pitch=14, roll=7)
            for dx in (-0.35, 0.05, 0.3):
                self.prop("SM_LO_Rubble", x + w * dx, y + back * (d / 2 - 130), 0, dx * 400, f, scale=1.4, solid=False)
        else:
            self.box(x + w / 2, y, h / 2, 30, d, h, wall, f)
            self.box(x + w / 2, y, 60, 36, d + 4, 120, "Concrete", f)
            self.box(x, y, h, w + 40, d + 40, 25, "Roof", f)
            for i in range(5):
                self.box(x - w / 2 + 30 + i * (w - 60) / 4, y, h - 45, 18, d - 40, 40, "Steel", f, solid=False)
            for dx in (-0.25, 0.25):
                self.box(x + w * dx, y, h - 75, 120, 22, 10, "GlowWarm", f, solid=False)
            self.point(x, y, h - 60, (0.8, 0.9, 1.0), 5000, 1300, f)
            for i in range(4):
                bx = x - w * 0.35 + i * w * 0.2
                self.prop("SM_LO_Pallet", bx, y + back * (d / 2 - 110), 0, 0, f)
                self.prop("SM_LO_Crate", bx, y + back * (d / 2 - 110), 15, i * 11, f)
                if i % 2:
                    self.prop("SM_LO_Crate", bx, y + back * (d / 2 - 112), 88, 20 + i * 17, f)

    def container(self, x, y, mat, yaw=0, level=0, pitch=0):
        self.prop("SM_LO_Container", x, y, level * 262, yaw, "Belt/Freight", paint=mat, pitch=pitch)

    def wreck(self, x, y, yaw, burning):
        f = "Belt/Wrecks"
        self.prop("SM_LO_Wreck", x, y, 0, yaw, f)
        if burning:
            self.box(x, y, 14, 190, 130, 8, "GlowEmber", f, yaw=yaw, solid=False)
            self.point(x, y, 190, (1.0, 0.3, 0.08), 6000, 900, f)

    def scatter(self, name, items, material=None, distance=6000.0, folder="Nature"):
        """items: (x, y, z, yaw, scale). One actor, no collision."""
        if not items:
            return
        a = self.spawn(unreal.LOScatter, 0, 0, 0, 0, folder, "Scatter_" + name)
        a.set_editor_property("mesh", EAL.load_asset("{}/Meshes/{}".format(ROOT, name)))
        if material:
            a.set_editor_property("material", self.m[material])
        a.set_editor_property("draw_distance", distance)
        a.set_editor_property("items", [unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(0, 0, yaw), unreal.Vector(s, s, s)) for x, y, z, yaw, s in items])
        return a

    def dress(self, x0, x1, y0, y1, grass=700, rubble=40, keep=(), seed=5):
        """Last step: grass and rubble on open dirt inside the map, forest and mountains outside it."""
        rng = random.Random(seed)
        taken = list(keep)
        for a in self.actors.get_all_level_actors():
            if isinstance(a, (unreal.StaticMeshActor, unreal.LOInteractableActor, unreal.PlayerStart)) and not a.actor_has_tag("Dirt"):
                at, half = a.get_actor_bounds(False)
                if at.z - half.z < 150 and at.z + half.z > -20 and half.x > 1:
                    taken.append((at.x - half.x - 25, at.x + half.x + 25, at.y - half.y - 25, at.y + half.y + 25))

        def spots(count, margin):
            found, tries = [], 0
            while len(found) < count and tries < count * 12:
                tries += 1
                x, y = rng.uniform(x0 + 60, x1 - 60), rng.uniform(y0 + 60, y1 - 60)
                if not any(a - margin < x < b + margin and c - margin < y < d + margin for a, b, c, d in taken):
                    found.append((x, y, 0, rng.uniform(0, 360), rng.uniform(0.7, 1.5)))
            return found

        patches = [(rng.uniform(x0, x1), rng.uniform(y0, y1)) for _ in range(40)]
        grass_at = [s for s in spots(grass * 3, 10) if min(math.hypot(s[0] - px, s[1] - py) for px, py in patches) < rng.uniform(200, 1100)][:grass]
        self.scatter("SM_LO_Grass", grass_at, None, 5000)
        self.scatter("SM_LO_Rubble", spots(rubble, 60), None, 7000)
        self.scatter("SM_LO_RockB", [(x, y, -14, yaw, s * 0.28) for x, y, z, yaw, s in spots(rubble, 40)], None, 7000)

        # Beyond the walls
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        far = 60000
        for ax, ay, sx, sy in ((cx, y1 + far / 2, far * 2 + x1 - x0, far), (cx, y0 - far / 2, far * 2 + x1 - x0, far), (x0 - far / 2, cy, far, y1 - y0), (x1 + far / 2, cy, far, y1 - y0)):
            self.box(ax, ay, -50, sx, sy, 100, "Ruin", "Backdrop")
        trees = {"SM_LO_PineA": [], "SM_LO_PineB": [], "SM_LO_DeadTree": [], "SM_LO_Oak": [], "SM_LO_OakSmall": []}
        rocks = []
        for i in range(520):
            side, off = rng.randrange(4), 200 + rng.random() ** 2 * 6500
            x = rng.uniform(x0 - off, x1 + off) if side < 2 else (x0 - off if side == 2 else x1 + off)
            y = (y0 - off if side == 0 else y1 + off) if side < 2 else rng.uniform(y0 - off, y1 + off)
            trees[rng.choice(("SM_LO_PineA", "SM_LO_PineB", "SM_LO_Oak", "SM_LO_Oak", "SM_LO_OakSmall", "SM_LO_DeadTree"))].append((x, y, -10, rng.uniform(0, 360), rng.uniform(0.8, 1.7)))
            if i % 9 == 0:
                rocks.append((x + 150, y, -30, rng.uniform(0, 360), rng.uniform(1.0, 3.5)))
        for name, items in trees.items():
            self.scatter(name, items, None, 0, "Backdrop")
        self.scatter("SM_LO_RockA", rocks, "Ruin", 0, "Backdrop")
        hills = []
        for i in range(46):
            a, r = i / 46 * math.tau + rng.uniform(-0.05, 0.05), rng.uniform(1.0, 1.5)
            hills.append((cx + math.cos(a) * (x1 - x0 + 13000) * 0.75 * r, cy + math.sin(a) * (y1 - y0 + 17000) * 0.75 * r, -900, rng.uniform(0, 360), rng.uniform(22, 48)))
        self.scatter("SM_LO_RockC", hills, "Cliff", 0, "Backdrop")

    def sky(self):
        # Sky: hard afternoon sun under a deep blue sky.
        sun = self.spawn(unreal.DirectionalLight, 0, 0, 3000, 222, "Lighting", pitch=-43)
        sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        sc.set_mobility(unreal.ComponentMobility.MOVABLE)
        sc.set_intensity(3.6)
        sc.set_light_color(unreal.LinearColor(1.0, 0.91, 0.78, 1))
        sc.set_editor_property("atmosphere_sun_light", True)
        air = self.spawn(unreal.SkyAtmosphere, 0, 0, 0, 0, "Lighting").get_component_by_class(unreal.SkyAtmosphereComponent)
        air.set_editor_property("rayleigh_scattering_scale", 0.04)
        air.set_editor_property("mie_scattering_scale", 0.002)
        clouds = self.spawn(unreal.VolumetricCloud, 0, 0, 0, 0, "Lighting").get_component_by_class(unreal.VolumetricCloudComponent)
        clouds.set_editor_property("view_sample_count_scale", 0.5)
        clouds.set_editor_property("shadow_view_sample_count_scale", 0.4)
        sky = self.spawn(unreal.SkyLight, 0, 0, 1000, 0, "Lighting")
        kc = sky.get_component_by_class(unreal.SkyLightComponent)
        kc.set_mobility(unreal.ComponentMobility.MOVABLE)
        kc.set_editor_property("real_time_capture", True)
        kc.set_intensity(1.7)  # keeps shadowed walls readable
        fog = self.spawn(unreal.ExponentialHeightFog, 0, 0, 0, 0, "Lighting")
        fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        fc.set_editor_property("fog_density", 0.006)
        fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.10, 0.16, 0.22, 1))
        pp = self.spawn(unreal.PostProcessVolume, 0, 0, 0, 0, "Lighting")
        pp.set_editor_property("unbound", True)
        look = pp.get_editor_property("settings")
        for key, value in (("bloom_intensity", 0.5), ("vignette_intensity", 0.22), ("ambient_occlusion_intensity", 0.7),
                           ("color_saturation", unreal.Vector4(1.16, 1.16, 1.16, 1.0)), ("color_contrast", unreal.Vector4(1.06, 1.06, 1.06, 1.0))):
            look.set_editor_property("override_" + key, True)
            look.set_editor_property(key, value)
        pp.set_editor_property("settings", look)

    def build(self):
        self.sky()
        # Ground and main road: Core (west) -> checkpoint -> Belt -> Outer Reach (east).
        self.box(1500, 0, -50, 17000, 9000, 100, "Ruin", "Ground")
        self.box(1500, 0, 1, 16000, 900, 4, "Asphalt", "Ground")
        for x in range(-6000, 9000, 700):
            self.box(x, 0, 4, 260, 14, 2, "Paint", "Ground", solid=False)
        for y in (-4500, 4500):
            self.box(1500, y, 250, 17000, 60, 500, "Ruin", "Ground")
        for x in (-7000, 10000):
            self.box(x, 0, 250, 60, 9000, 500, "Ruin", "Ground")

        # Zones
        for zone, x, ex in (("LivingCore", -4000, 3000), ("LogisticsBelt", 2250, 3250), ("OuterReach", 7750, 2250)):
            v = self.spawn(unreal.LOZoneVolume, x, 0, 1000, 0, "Gameplay/Zones", "Zone_" + zone)
            v.set_editor_property("zone_id", zone)
            v.get_editor_property("box").set_box_extent(unreal.Vector(ex, 4500, 3000))

        # Living Core
        for i, x in enumerate((-6200, -5000, -3700)):
            self.house(x, -2000 - (i % 2) * 150, 900, 800, 560 + (i % 2) * 120, 1)
        self.house(-6200, 2000, 900, 800, 620, -1)
        self.house(-2600, 2500, 900, 800, 460, -1)
        for x in (-6400, -5200, -4000, -2800, -1700):
            self.street_light(x, -620, True)
            self.street_light(x + 400, 620, True)
        # Market stalls around the trade service
        for x in (-4900, -4300, -3700):
            self.prop("SM_LO_Stall", x, 1750, 0, -90, "Core/Market")
            self.point(x, 1600, 210, (1.0, 0.75, 0.45), 3000, 700, "Core/Market")
        self.text("MARKET", -4300, 1530, 330, -90, 90, (255, 205, 130))
        for x in (-4480, -4120):
            self.box(x, 1542, 215, 10, 10, 430, "Steel", "Core/Market", shape="Cylinder")
        # Power station
        self.box(-2500, 3600, 220, 900, 600, 440, "Steel", "Core/Power")
        for x in (-2750, -2250):
            self.box(x, 3600, 620, 160, 160, 520, "Concrete", "Core/Power", shape="Cylinder")
        self.text("POWER", -2500, 3290, 300, -90, 80, (255, 220, 150))

        # Checkpoint wall with one gate
        for side in (-1, 1):
            self.box(-1000, side * 2480, 200, 80, 4040, 400, "Concrete", "Core/Checkpoint")
            self.box(-1000, side * 470, 260, 140, 100, 520, "Blue", "Core/Checkpoint")
            self.prop("SM_LO_Barrier", -1300, side * 300, 0, 0, "Core/Checkpoint")
            self.box(-1075, side * 470, 480, 12, 70, 40, "GlowBlue", "Core/Checkpoint", solid=False)
        self.box(-1000, 0, 550, 120, 1040, 60, "Blue", "Core/Checkpoint")
        self.text("LIVING CORE  SAFE DISTRICT", -920, 0, 520, 0, 62, (150, 200, 255))
        self.text("LOGISTICS BELT  CONTESTED", -1080, 0, 520, 180, 62, (255, 150, 70))
        self.box(-2100, -1900, 190, 700, 500, 380, "Blue", "Core/Checkpoint")
        self.text("BLUEFOR FORWARD BASE", -2100, -1630, 300, 90, 52, (150, 200, 255))
        self.point(-2000, -1300, 350, (0.5, 0.7, 1.0), 6000, 1300, "Core/Checkpoint")

        # Logistics Belt
        self.warehouse(700, 2300, 1600, 1400, 620, False)
        self.warehouse(700, -2600, 1600, 1400, 620, True)
        self.warehouse(4600, -2500, 1500, 1400, 560, True)
        for x, y, mat, yaw, level in (
            (1500, 1500, "FreightTeal", 90, 0), (1500, 1500, "Rust", 90, 1), (1450, 750, "Rust", 90, 0),
            (1350, -1500, "FreightOchre", 90, 0), (1350, -2150, "FreightTeal", 90, 0), (1350, -2150, "Rust", 90, 1),
            (4000, 1200, "FreightTeal", 15, 0), (4700, 3300, "FreightOchre", 0, 0), (4700, 3300, "Rust", 8, 1),
            (3300, -1000, "Rust", 0, 0), (200, 900, "FreightOchre", 0, 0)):
            self.container(x, y, mat, yaw, level)
        for x, y, yaw, burning in ((-200, -700, 25, False), (2700, -420, 70, True), (5200, 500, -20, True), (6300, -900, 110, False), (7200, 1300, 40, True)):
            self.wreck(x, y, yaw, burning)
        for x in (0, 2400, 4800):
            self.street_light(x, 640, False)
        for y in (-2900, -2650, -2400):
            self.prop("SM_LO_Tank", 2700, y, 0, 180, "Belt/Fuel")
        self.text("FREIGHT 7", 1690, 800, 330, 0, 70, (255, 190, 90))
        self.text("FUEL", 1490, -1500, 330, 0, 80, (255, 120, 70))
        self.text("COLD STORE", 3300, 2350, 330, 0, 60, (160, 220, 255))
        self.box(3150, 2350, 160, 260, 700, 320, "Concrete", "Belt/ColdStore")

        # Outer Reach: rubble, cover and the way out
        for i, (x, y) in enumerate(((5900, 2400), (6800, -2500), (7900, 2600), (8800, -1800), (9000, 1500))):
            self.box(x, y, 110, 500, 260, 220 + (i % 3) * 90, "Ruin", "Reach", yaw=i * 37, pitch=6 + i * 3)
            self.box(x + 260, y - 180, 60, 320, 260, 130, "Ruin", "Reach", yaw=i * 61, roll=12)
        self.box(8450, 0, 130, 560, 230, 210, "Green", "Reach/Truck")
        self.box(8450, 0, 12, 1300, 900, 4, "Asphalt", "Reach/Truck")
        self.box(8450, 0, 245, 120, 60, 20, "GlowGreen", "Reach/Truck", solid=False)
        self.text("THE ROAD OUT", 8100, 0, 420, 180, 95, (130, 255, 160))
        self.text("EXTRACTION AHEAD", 5600, -560, 230, 180, 48, (130, 255, 160))

        # Gameplay actors. Local +X of each must face open ground.
        for name, objective, x, y, tag in (("SupplyTarget_Freight", "FreightCage", 1800, 800, "Test1"),
                                           ("SupplyTarget_Fuel", "FuelDepot", 1800, -1500, "Test2"),
                                           ("SupplyTarget_Cold", "ColdStore", 3400, 2350, "Test3")):
            a = self.spawn(self.c["BP_SupplyTarget"], x, y, 50, 0, "Gameplay", name)
            a.set_editor_property("objective_id", objective)
            a.set_editor_property("tags", [tag])
        self.spawn(self.c["BP_ExtractionPoint"], 8050, 0, 50, 180, "Gameplay", "Extraction_Truck")
        self.spawn(self.c["BP_DutyTerminal"], -2100, -1560, 50, 90, "Gameplay", "DutyTerminal")
        self.spawn(self.c["BP_MarketTerminal"], -4300, 1450, 50, -90, "Gameplay", "MarketTerminal")
        for i in range(6):
            s = self.spawn(unreal.PlayerStart, -5600 + (i // 2) * 250, -120 + (i % 2) * 240, 110, 0, "Gameplay/Starts")
            s.set_editor_property("player_start_tag", "Settler")
        for i in range(3):
            s = self.spawn(unreal.PlayerStart, -2300 + i * 200, -1100, 110, 0, "Gameplay/Starts")
            s.set_editor_property("player_start_tag", "Bluefor")


class PerchBuilder(MapBuilder):
    """Black Perch: an old cable-car station on a ridge. Small, warm and closed in."""

    def lamp(self, x, y, z=330):
        self.box(x, y, z, 26, 26, 26, "GlowWarm", "Perch/Lamps", shape="Sphere", solid=False)
        self.point(x, y, z - 30, (1.0, 0.7, 0.4), 5000, 1000, "Perch/Lamps")

    def build(self):
        self.sky()
        g = "Perch/Ground"
        self.box(0, 0, -50, 5200, 4000, 100, "Ruin", g)
        self.box(0, 0, 1, 4200, 2600, 4, "Concrete", g)
        self.box(-700, 0, 4, 1500, 300, 2, "Paint", g, solid=False)
        for y in (-2000, 2000):
            self.box(0, y, 90, 5200, 50, 180, "Concrete", g)
        for x in (-2600, 2600):
            self.box(x, 0, 90, 50, 4000, 180, "Concrete", g)
        for x in range(-2500, 2600, 500):
            for y in (-2000, 2000):
                self.box(x, y, 230, 18, 18, 280, "Char", g, shape="Cylinder")

        # Station hall around the arrivals, open to the yard (+X)
        h = "Perch/Hall"
        self.box(-2250, 0, 260, 40, 2000, 520, "Brick", h)
        for y in (-1000, 1000):
            self.box(-1750, y, 260, 1040, 40, 520, "Brick", h)
        self.box(-1750, 0, 535, 1150, 2120, 30, "Rust", h)
        for y in (-700, 0, 700):
            self.lamp(-1750, y, 440)
        self.text("BLACK PERCH", -1225, 0, 575, 0, 130, (255, 190, 110))

        # Rook's counter
        r = "Perch/Rook"
        self.box(-330, 900, 52, 80, 420, 104, "Wood", r)
        self.box(-330, 900, 107, 104, 440, 7, "Steel", r)
        for i, y in enumerate((730, 860, 1010)):
            self.prop("SM_LO_StashBox" if i == 1 else "SM_LO_Crate", -520, y, 0, i * 9 - 8, r)
        self.prop("SM_LO_StorageRack", -440, 1180, 0, -90, r)
        for y in (800, 960, 1040):
            self.box(-335, y, 120, 26, 34, 20, "Green" if y == 800 else "FreightOchre", r, yaw=y % 17, solid=False)
        self.box(-420, 900, 330, 360, 560, 14, "FreightTeal", r, roll=6)
        for y in (640, 1160):
            self.box(-260, y, 160, 12, 12, 320, "Steel", r)
        self.lamp(-150, 900, 290)
        self.spawn(self.c["BP_Rook"], -150, 540, 72, 180, "Gameplay", "Rook")  # faces the arrivals hall

        # Locker row
        k = "Perch/Lockers"
        for i in range(6):
            self.prop("SM_LO_Locker", 300 + i * 110, -1250, 50, 90, k)
        self.text("PERSONAL LOCKERS", 575, -1205, 260, 90, 46, (150, 225, 240))
        self.lamp(575, -1050)
        self.spawn(self.c["BP_Locker"], 575, -1130, 50, 90, "Gameplay", "Locker")

        # Old cable-car mast and the travel board
        c = "Perch/Cable"
        self.box(2100, 0, 700, 90, 90, 1400, "Steel", c)
        self.box(2100, 0, 1330, 110, 1100, 70, "Steel", c)
        self.prop("SM_LO_Gondola", 2100, 480, 1010, 90, c, roll=3)
        self.box(2040, 0, 1420, 60, 60, 40, "GlowEmber", c, solid=False)
        self.box(1660, 0, 190, 30, 900, 300, "Wood", c)
        for y in (-455, 455):
            self.box(1660, y, 190, 44, 24, 380, "Steel", c)
        self.text("TRAVEL BOARD", 1640, 0, 290, 180, 70, (200, 160, 255))
        self.lamp(1450, -350)
        self.lamp(1450, 350)
        self.spawn(self.c["BP_TravelTerminal"], 1540, 0, 50, 180, "Gameplay", "TravelTerminal")

        # Yard clutter: one ridge rock, crates and a dead gondola
        d = "Perch/Yard"
        self.prop("SM_LO_RockA", 1500, 1500, -20, 25, d, scale=2.4)
        self.prop("SM_LO_RockC", 1820, 1640, -20, 70, d, scale=1.5)
        for x, y, z, yaw in ((1100, 1650, 0, 15), (1000, 1640, 0, 50), (1060, 1650, 73, 30)):
            self.prop("SM_LO_Crate", x, y, z, yaw, d)
        self.prop("SM_LO_Gondola", 1500, -1500, 10, -30, d, roll=11)
        for x, y in ((-900, -1180), (-820, -1200), (-860, -1120), (-560, 1230)):
            self.prop("SM_LO_Barrel", x, y, 0, x % 90, d, paint="Rust" if x % 3 else "FreightTeal")
        for x, yaw in ((-700, 90), (-200, 90)):
            self.prop("SM_LO_Bench", x, -700, 0, yaw, d)
        self.prop("SM_LO_Tires", 800, 1680, 0, 0, d)
        self.prop("SM_LO_Generator", 900, -1650, 0, 90, d)
        for x, y in ((2250, -1500), (2350, 1300), (-2400, 1650), (-2350, -1700)):
            self.prop("SM_LO_PineB", x, y, 0, x % 77, d, scale=1.2)

        self.dress(-2600, 2600, -2000, 2000, 260, 14)
        v = self.spawn(unreal.LOZoneVolume, 0, 0, 1000, 0, "Gameplay/Zones", "Zone_BlackPerch")
        v.set_editor_property("zone_id", "BlackPerch")
        v.get_editor_property("box").set_box_extent(unreal.Vector(4000, 4000, 3000))
        for i in range(8):
            s = self.spawn(unreal.PlayerStart, -1950 + (i // 4) * 250, -450 + (i % 4) * 300, 110, 0, "Gameplay/Starts")
            s.set_editor_property("player_start_tag", "Settler")


def build_sounds():
    """Imports the original loops. Existing sound assets are kept, so they can be replaced."""
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "Audio")
    result = {}
    for name, path in lo_sounds.write_all(folder).items():
        asset_path = "{}/Audio/{}".format(ROOT, name)
        if not EAL.does_asset_exist(asset_path):
            task = unreal.AssetImportTask()
            for key, value in (("filename", path), ("destination_path", ROOT + "/Audio"), ("destination_name", name),
                               ("automated", True), ("save", True), ("replace_existing", False)):
                task.set_editor_property(key, value)
            TOOLS.import_asset_tasks([task])
            wave = EAL.load_asset(asset_path)
            if not wave:
                raise RuntimeError("sound import failed: " + name)
            once = name in lo_sounds.ONCE
            wave.set_editor_property("looping", not once)
            if once:
                reach = 9000.0 if name == "S_LO_Shot" else 1400.0
                att_name = name.replace("S_LO_", "ATT_LO_")
                att = EAL.load_asset(ROOT + "/Audio/" + att_name) or TOOLS.create_asset(att_name, ROOT + "/Audio", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
                a = att.get_editor_property("attenuation")
                a.set_editor_property("falloff_distance", reach)
                a.set_editor_property("attenuation_shape_extents", unreal.Vector(reach * 0.06, 0, 0))
                a.set_editor_property("distance_algorithm", unreal.AttenuationDistanceModel.NATURAL_SOUND)
                att.set_editor_property("attenuation", a)
                EAL.save_loaded_asset(att)
                wave.set_editor_property("attenuation_settings", att)
            EAL.save_loaded_asset(wave)
            log("imported " + asset_path)
        result[name] = EAL.load_asset(asset_path)
    return result


def add_slice_districts(mats, classes, sounds):
    """Fuller Raven's Gate, added once on top of whatever the map holds."""
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP):
        raise RuntimeError("could not load " + MAP)
    if not lo_gate_districts.build(MapBuilder(mats, classes), sounds):
        log("districts already in " + MAP)
        return
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
        raise RuntimeError("map save failed")
    log("districts added to " + MAP)


def add_slice_security(mats, classes):
    """Alarm panels, cameras and the fence, added once."""
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP):
        raise RuntimeError("could not load " + MAP)
    if not lo_outskirts.add_security(MapBuilder(mats, classes)):
        return
    if not unreal.EditorLoadingAndSavingUtils.save_map(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), MAP):
        raise RuntimeError("map save failed")
    log("security added to " + MAP)


def add_city(mats, classes, path, adder):
    """Palms, parked cars, pavements, the Outfitter and the holding cell, added once."""
    if not unreal.EditorLoadingAndSavingUtils.load_map(path):
        raise RuntimeError("could not load " + path)
    if not adder(MapBuilder(mats, classes)):
        return
    if not unreal.EditorLoadingAndSavingUtils.save_map(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), path):
        raise RuntimeError("map save failed")
    log("city added to " + path)


def add_slice_travel(classes):
    """Adds the travel terminal to Raven's Gate without touching anything else in the map."""
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP):
        raise RuntimeError("could not load " + MAP)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if any(isinstance(a, unreal.LOTravelTerminal) for a in actors.get_all_level_actors()):
        return
    a = actors.spawn_actor_from_class(classes["BP_TravelTerminal"], unreal.Vector(-6500, 0, 50), unreal.Rotator(0, 0, 0))
    a.set_folder_path("Gameplay")
    a.set_actor_label("TravelTerminal")
    if not unreal.EditorLoadingAndSavingUtils.save_map(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), MAP):
        raise RuntimeError("map save failed")
    log("travel terminal added to " + MAP)


def build_map(mats, classes, path, builder, flag, mode=None):
    rebuild = flag in unreal.SystemLibrary.get_command_line().lower()
    if EAL.does_asset_exist(path) and not rebuild:
        log("kept " + path)
        return
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    builder(mats, classes).build()
    world.get_world_settings().set_editor_property("default_game_mode", mode or classes["BP_LOGameMode"])
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, path):
        raise RuntimeError("map save failed")
    log("saved " + path)


build_tables()
materials = build_materials()
blueprints = build_blueprints(materials)
build_map(materials, blueprints, MAP, MapBuilder, "-lorebuildmap")
add_slice_travel(blueprints)
add_slice_districts(materials, blueprints, build_sounds())
build_map(materials, blueprints, PERCH, PerchBuilder, "-lorebuildperch")
add_slice_security(materials, blueprints)
build_map(materials, blueprints, OUTSKIRTS, lo_outskirts.make_builder(MapBuilder), "-lorebuildoutskirts")
add_city(materials, blueprints, MAP, lo_city.add_gate)
add_city(materials, blueprints, OUTSKIRTS, lo_city.add_outskirts)
build_map(materials, blueprints, ROOT + "/Maps/L_FrontEnd", lo_opening.make_front_end(MapBuilder), "-lorebuildfrontend", unreal.LOFrontEndMode)
build_map(materials, blueprints, ROOT + "/Maps/L_Opening", lo_opening.make_opening(MapBuilder), "-lorebuildopening", unreal.LOOpeningMode)
add_city(materials, blueprints, MAP, lo_bay.add_bay)
for other in (OUTSKIRTS, PERCH):
    add_city(materials, blueprints, other, lo_bay.add_backdrop)
add_city(materials, blueprints, MAP, lo_bay.add_bay_finish)
add_city(materials, blueprints, MAP, lo_bay.add_bay_walls)
add_city(materials, blueprints, MAP, lo_bay.add_bay_paths)
add_city(materials, blueprints, OUTSKIRTS, lo_bay.add_country)
add_city(materials, blueprints, MAP, lambda b: lo_exchange.add_exchange(b, EAL.load_asset(ROOT + "/Audio/S_LO_Sea")))
add_city(materials, blueprints, MAP, lo_exchange.add_exchange_light)
add_city(materials, blueprints, MAP, lo_downtown.add_downtown)
add_city(materials, blueprints, PERCH, lo_downtown.add_perch_money)
add_city(materials, blueprints, PERCH, lo_downtown.add_perch_casino)
add_city(materials, blueprints, PERCH, lo_downtown.add_perch_barter)
add_city(materials, blueprints, MAP, lo_underworks.add_key_rooms)
add_city(materials, blueprints, MAP, lo_underworks.add_north_rooms)
add_city(materials, blueprints, PERCH, lo_downtown.add_perch_blackjack)
add_city(materials, blueprints, MAP, lo_station.add_station)
add_city(materials, blueprints, MAP, lo_exits.add_exits)
add_city(materials, blueprints, MAP, lo_exits.add_coast_exits)
add_city(materials, blueprints, OUTSKIRTS, lo_smuggler.add_smuggler)
add_city(materials, blueprints, MAP, lo_sellspots.add_sell_spots)
add_city(materials, blueprints, OUTSKIRTS, lo_infra.add_infra)
add_city(materials, blueprints, MAP, lo_islands.add_islands)
add_city(materials, blueprints, MAP, lo_isle_loot.add_loot)
add_city(materials, blueprints, MAP, lo_loot_spots.add_spots)
add_city(materials, blueprints, MAP, lo_hubs.add_hubs)
add_city(materials, blueprints, MAP, lo_isle_dress.add_dress)  # exit scenery
add_city(materials, blueprints, MAP, lo_isle_outpost.add_outpost)  # Command Key guard posts
add_city(materials, blueprints, MAP, lo_isle_loot.add_outpost_loot)  # crates and racks behind the outpost nests
add_city(materials, blueprints, MAP, lo_isle_town.add_town)  # Bravo Town shop street
add_city(materials, blueprints, MAP, lo_fob.add_fob_buildings)  # real FOB Bravo armory, command post, hangars
add_city(materials, blueprints, MAP, lo_isle_loot.remove_town_safes)  # the shop safes are gone: safe area stays safe
add_city(materials, blueprints, MAP, lo_isle_rooms.add_rooms)  # furniture in island buildings
log("DONE")
