"""LAST OUT: Raven's Gate downtown. Replaces the solid blocks of the Living Core with buildings you can walk into.

South of the main road (fronts face the road, +Y):
  Lantern Motel and the Low Tide bar   x -6950..-5700   y  -930..-2250   2 floors, rooms upstairs
  Four shops                           x -5450..-2830   y  -930..-2000   jeweller, pharmacy, liquor, electronics
  Corvid Court apartments              x -6950..-5250   y -2500..-4350   3 floors, 4 flats a floor
  Gatehouse offices                    x -5100..-2850   y -2500..-4300   4 floors, server room and strongroom on top
North of the road (front faces the road, -Y):
  Gate Market hall                     x -6900..-5350   y   930..2750

Every robbery is an ALOSupplyTarget (rows from objectives()), every doorway can have an ALODoor.
Added once (tag LO_Downtown1); the old blocks in those lots are removed first. Gameplay actors are never touched.
Models (furniture, safes, shelves) come from models(), run by build_art.py.
"""
import math
import random
import unreal

from lo_model import Model, wanted

TAG = "LO_Downtown1"
F0 = 10       # ground floor top
FH = 360      # storey height
T = 24        # wall thickness
FOLDER = "Core/Downtown"
TARGETS = "Gameplay/Downtown"
WARM = (1.0, 0.82, 0.6)
COOL = (0.86, 0.93, 1.0)

# Lots cleared before building: (x0, x1, y0, y1)
LOTS = [(-7000, -2750, -4450, -930), (-7000, -5300, 930, 2950)]
CLEAR = ("Core/Buildings", "Core/City", "Core/Yards", "Clutter", "People", "Signs")


# ---------------------------------------------------------------- Data

def objectives(loot):
    return [
        {"Name": "ShopTill", "DisplayName": "Till", "RaidSeconds": 4.0, "RestockSeconds": 240.0,
         "Loot": [loot("CashBrick", 1, 1), loot("CashBrick", 1, 1, 0.4)]},
        {"Name": "ShopSafe", "DisplayName": "Back Room Safe", "RaidSeconds": 14.0, "RestockSeconds": 600.0,
         "Loot": [loot("CashBrick", 1, 3), loot("Jewellery", 1, 1, 0.4), loot("KeyGreen", 1, 1, 0.15), loot("KeyPurple", 1, 1, 0.06)]},
        {"Name": "JewellerCase", "DisplayName": "Jeweller's Case", "RaidSeconds": 4.0, "RestockSeconds": 360.0,
         "Loot": [loot("Jewellery", 1, 2)]},
        {"Name": "PharmacyShelf", "DisplayName": "Pharmacy Shelf", "RaidSeconds": 5.0, "RestockSeconds": 300.0,
         "Loot": [loot("MedKit", 1, 2), loot("MedicalCargo", 1, 1, 0.15)]},
        {"Name": "LiquorShelf", "DisplayName": "Liquor Shelf", "RaidSeconds": 5.0, "RestockSeconds": 300.0,
         "Loot": [loot("TradeGoods", 1, 1), loot("TradeGoods", 1, 1, 0.3)]},
        {"Name": "TechShelf", "DisplayName": "Electronics Shelf", "RaidSeconds": 6.0, "RestockSeconds": 300.0,
         "Loot": [loot("SignalModule", 1, 1, 0.6), loot("Wire", 1, 2), loot("PowerCell", 1, 1, 0.3)]},
        {"Name": "TechStock", "DisplayName": "Stock Cage", "RaidSeconds": 9.0, "RestockSeconds": 480.0,
         "Loot": [loot("SignalModule", 1, 2), loot("FieldOptics", 1, 1, 0.3), loot("PowerCell", 1, 1, 0.5)]},
        {"Name": "FlatStash", "DisplayName": "Stash", "RaidSeconds": 5.0, "RestockSeconds": 360.0,
         "Loot": [loot("CashBrick", 1, 1, 0.5), loot("Jewellery", 1, 1, 0.35), loot("MedKit", 1, 1, 0.3), loot("AmmoLight", 10, 25, 0.3),
                  loot("Rations", 1, 2, 0.5), loot("KeyGreen", 1, 1, 0.06)]},
        {"Name": "OfficeServer", "DisplayName": "Server Room", "RaidSeconds": 14.0, "RestockSeconds": 600.0,
         "Loot": [loot("SignalModule", 1, 2), loot("FieldOptics", 1, 1, 0.4), loot("KeyGold", 1, 1, 0.06)]},
        {"Name": "OfficeSafe", "DisplayName": "Strongroom Safe", "RaidSeconds": 20.0, "RestockSeconds": 900.0,
         "Loot": [loot("CashBrick", 2, 4), loot("GoldBar", 1, 1, 0.35), loot("Jewellery", 1, 2, 0.5), loot("KeyGold", 1, 1, 0.1)]},
        {"Name": "MarketCashbox", "DisplayName": "Stall Cashbox", "RaidSeconds": 4.0, "RestockSeconds": 240.0,
         "Loot": [loot("CashBrick", 1, 1, 0.8), loot("Rations", 1, 3, 0.6)]},
    ]


# ---------------------------------------------------------------- Models (front on +X, standing on z = 0 unless noted)

def models(mats):
    rng = random.Random(11)

    if wanted("SM_LO_Bed"):
        m = Model()
        m.box(0, 0, 20, 206, 152, 22, "WarmWood").box(0, 0, 41, 196, 142, 20, "ClothWhite", bevel=4)
        m.box(28, 0, 54, 140, 146, 7, "ClothBlue", bevel=3).box(-78, 0, 58, 32, 112, 12, "ClothWhite", bevel=5)
        m.box(-104, 0, 62, 8, 156, 106, "WarmWood")
        for x in (-96, 96):
            for y in (-70, 70):
                m.box(x, y, 5, 8, 8, 10, "Char", bevel=0)
        m.save("SM_LO_Bed", mats, [(0, 0, 32, 206, 152, 64)])

    if wanted("SM_LO_Wardrobe"):
        m = Model()
        m.box(0, 0, 100, 60, 120, 200, "WarmWood").box(31, -30, 100, 2, 58, 192, "WarmWood").box(31, 30, 100, 2, 58, 192, "WarmWood")
        for y in (-6, 6):
            m.box(33, y, 110, 2, 2, 30, "GoldMetal", bevel=0)
        m.save("SM_LO_Wardrobe", mats, [(0, 0, 100, 60, 120, 200)])

    if wanted("SM_LO_Sofa"):
        m = Model()
        m.box(0, 0, 22, 90, 210, 40, "ClothTeal", bevel=5)
        for y in (-50, 50):
            m.box(8, y, 48, 76, 98, 14, "ClothTeal", bevel=6)
        m.box(-36, 0, 66, 20, 206, 54, "ClothTeal", bevel=6)
        for y in (-100, 100):
            m.box(0, y, 48, 90, 14, 52, "ClothTeal", bevel=6)
        m.save("SM_LO_Sofa", mats, [(0, 0, 40, 90, 214, 80)])

    if wanted("SM_LO_Dining"):
        m = Model()
        m.box(0, 0, 74, 90, 150, 5, "WarmWood")
        for x in (-38, 38):
            for y in (-66, 66):
                m.box(x, y, 36, 5, 5, 72, "WarmWood", bevel=0)
        for x, y, yaw in ((0, -100, 90), (0, 100, -90), (-30, -100, 90), (30, 100, -90)):
            m.box(x, y, 45, 42, 42, 5, "WarmWood").box(x, y + (18 if y < 0 else -18), 72, 40, 4, 50, "WarmWood")
            for dx in (-17, 17):
                for dy in (-17, 17):
                    m.box(x + dx, y + dy, 22, 3, 3, 44, "Char", bevel=0)
        m.save("SM_LO_Dining", mats, [(0, 0, 38, 90, 150, 76)])

    if wanted("SM_LO_Kitchen"):
        m = Model()  # Along Y, 300 long, plus a fridge at +Y
        m.box(0, 0, 44, 62, 300, 86, "CleanWhite").box(2, 0, 89, 66, 302, 4, "Marble")
        for i in range(5):
            m.box(32, -120 + i * 60, 44, 1, 56, 80, "CleanWhite", bevel=0).box(33, -120 + i * 60, 76, 2, 20, 2, "Steel", bevel=0)
        m.box(0, -60, 90, 40, 50, 4, "Steel").box(0, 60, 92, 50, 56, 3, "Char")
        for dx, dy in ((-10, 48), (10, 48), (-10, 72), (10, 72)):
            m.cyl(dx, dy, 94, 8, 1.5, "Steel", seg=14)
        m.box(-22, 0, 190, 30, 300, 70, "CleanWhite").box(-30, 0, 135, 2, 300, 90, "Marble")
        m.box(0, 188, 100, 66, 70, 200, "Steel").box(34, 188, 140, 1, 64, 2, "Char", bevel=0).box(35, 160, 120, 3, 3, 40, "Char", bevel=0)
        m.save("SM_LO_Kitchen", mats, [(0, 0, 45, 66, 302, 90), (0, 188, 100, 66, 70, 200)])

    if wanted("SM_LO_BarCounter"):
        m = Model()  # Along Y, 500 long; customers stand on +X
        m.box(0, 0, 54, 64, 500, 108, "WarmWood").box(8, 0, 111, 82, 508, 6, "Marble")
        m.box(36, 0, 18, 4, 496, 4, "GoldMetal", bevel=0)
        for i in range(6):
            y = -210 + i * 84
            m.box(33, y, 54, 1, 70, 96, "Char", bevel=0)
            m.cyl(78, y, 38, 4, 76, "Steel", seg=10).cyl(78, y, 78, 19, 7, "ClothWine", seg=18).cyl(78, y, 3, 17, 4, "Steel", seg=16)
        m.save("SM_LO_BarCounter", mats, [(4, 0, 57, 82, 510, 114)])

    if wanted("SM_LO_BackBar"):
        m = Model()  # Against a wall at -X, along Y, 420 long
        m.box(0, 0, 45, 50, 420, 90, "WarmWood").box(0, 0, 92, 54, 424, 4, "Marble").box(-22, 0, 190, 4, 400, 150, "ShopGlass")
        bottles = ("ShopGlass", "Green", "CarRed", "GlowWarm", "GoldMetal")
        for z in (130, 175, 220):
            m.box(-8, 0, z, 30, 410, 3, "WarmWood", bevel=0)
            y = -195.0
            while y < 195:
                h = rng.uniform(22, 32)
                m.cyl(-8, y, z + 2 + h / 2, rng.uniform(3.5, 5), h, rng.choice(bottles), seg=10, top=2)
                y += rng.uniform(9, 14)
        m.box(-8, 0, 262, 36, 424, 8, "WarmWood").box(14, 0, 254, 2, 300, 4, "GlowWarm", bevel=0)
        m.save("SM_LO_BackBar", mats, [(0, 0, 130, 54, 424, 260)])

    if wanted("SM_LO_PoolTable"):
        m = Model()
        m.box(0, 0, 70, 254, 144, 16, "WarmWood").box(0, 0, 79, 228, 118, 2, "Green", bevel=0)
        for x in (-110, 110):
            for y in (-56, 56):
                m.box(x, y, 34, 14, 14, 62, "WarmWood")
        for i, c in enumerate(("CarRed", "Blue", "GoldMetal", "White", "Char", "CarRed")):
            m.ball(-60 + i * 11 + (i % 2) * 4, -10 + (i % 3) * 9, 83, 2.8, c, steps=8)
        m.save("SM_LO_PoolTable", mats, [(0, 0, 40, 254, 144, 80)])

    if wanted("SM_LO_Gondola"):
        m = Model()  # Shop shelving, both faces, along Y, 200 long
        m.box(0, 0, 8, 70, 200, 16, "Char").box(0, 0, 92, 4, 200, 168, "CleanWhite")
        goods = ("CarRed", "Blue", "ClothOchre", "Green", "CleanWhite", "ClothTeal", "GoldMetal")
        for z in (40, 82, 124, 166):
            m.box(0, 0, z, 66, 200, 2, "CleanWhite", bevel=0)
            for side in (-1, 1):
                y = -94.0
                while y < 92:
                    w = rng.uniform(10, 22)
                    h = rng.uniform(14, 30)
                    m.box(side * 16, y + w / 2, z + 1 + h / 2, rng.uniform(18, 26), w - 1.5, h, rng.choice(goods), bevel=0.8)
                    y += w
        m.save("SM_LO_Gondola", mats, [(0, 0, 90, 70, 200, 180)])

    if wanted("SM_LO_ShopCounter"):
        m = Model()  # Along Y, 220 long; the shop floor is on +X
        m.box(0, 0, 48, 64, 220, 96, "CleanWhite").box(2, 0, 98, 72, 226, 4, "Char").box(33, 0, 30, 1, 210, 4, "GlowWarm", bevel=0)
        m.save("SM_LO_ShopCounter", mats, [(0, 0, 50, 72, 226, 100)])

    if wanted("SM_LO_DeskPod"):
        m = Model()  # Four office desks back to back, 320 x 160
        for sx in (-1, 1):
            for sy in (-1, 1):
                x, y = sx * 40, sy * 80
                m.box(x, y, 74, 78, 156, 4, "CleanWhite")
                m.box(x + sx * 36, y, 37, 4, 150, 70, "Char", bevel=0)
                m.box(x - sx * 22, y, 103, 5, 56, 34, "Char").box(x - sx * 19, y, 104, 1, 50, 28, "GlowBlue", bevel=0)
                m.box(x - sx * 22, y, 82, 12, 16, 12, "Char", bevel=0).box(x - sx * 6, y + 20, 77, 18, 42, 2, "Char", bevel=0)
                m.cyl(x + sx * 55, y, 24, 4, 44, "Char", seg=10).box(x + sx * 55, y, 48, 48, 48, 8, "Fabric").box(x + sx * 76, y, 80, 6, 44, 56, "Fabric")
            m.box(0, sx * 80, 118, 3, 156, 30, "ClothTeal", bevel=0)
        m.box(0, 0, 118, 3, 320, 30, "ClothTeal", bevel=0)
        m.save("SM_LO_DeskPod", mats, [(0, 0, 40, 170, 320, 80)])

    if wanted("SM_LO_TVUnit"):
        m = Model()
        m.box(0, 0, 24, 44, 180, 48, "WarmWood").box(-6, 0, 98, 6, 140, 80, "Char").box(-2.5, 0, 98, 1, 132, 72, "Glass", bevel=0)
        m.save("SM_LO_TVUnit", mats, [(0, 0, 60, 44, 180, 120)])

    if wanted("SM_LO_Reception"):
        m = Model()  # Curved-looking reception desk, customers on +X
        m.box(0, 0, 55, 70, 300, 110, "WarmWood").box(10, 0, 113, 90, 310, 6, "Marble").box(-15, 0, 76, 40, 290, 4, "CleanWhite")
        m.box(-20, 60, 98, 5, 50, 34, "Char").box(-17, 60, 99, 1, 44, 28, "GlowBlue", bevel=0)
        m.box(36, 0, 70, 1, 280, 6, "GoldMetal", bevel=0)
        m.save("SM_LO_Reception", mats, [(0, 0, 58, 90, 310, 116)])

    # Robbery art: pivot 50 above the floor like every supply target, front on +X.
    if wanted("SM_LO_Till"):
        m = Model()
        m.box(0, 0, -4, 60, 92, 92, "CleanWhite").box(2, 0, 44, 66, 98, 4, "Char")
        m.box(-6, 0, 58, 38, 42, 22, "Char").box(-2, 0, 60, 30, 34, 12, "Steel").box(10, 0, 50, 14, 36, 6, "Steel")
        m.box(-18, 0, 84, 4, 30, 18, "Char").box(-15.5, 0, 84, 1, 26, 14, "GlowGreen", bevel=0)
        m.save("SM_LO_Till", mats, [(0, 0, 10, 66, 98, 120)])

    if wanted("SM_LO_Safe"):
        m = Model()
        m.box(0, 0, 10, 76, 76, 120, "Steel", bevel=4).box(38, 0, 10, 4, 64, 106, "Char", bevel=1)
        m.cyl(41, 0, 26, 11, 4, "GoldMetal", axis="x", seg=24).cyl(43, 0, 26, 3, 4, "Char", axis="x", seg=12)
        m.box(42, 18, -4, 4, 6, 34, "Steel", bevel=1).box(-2, 0, -52, 80, 80, 4, "Char")
        for y in (-34, 34):
            m.cyl(38, y, 40, 3, 16, "Steel", seg=10).cyl(38, y, -20, 3, 16, "Steel", seg=10)
        m.save("SM_LO_Safe", mats, [(0, 0, 10, 80, 80, 124)])

    def shelf(name, frame, goods, sign):
        if not wanted(name):
            return
        m = Model()  # Against a wall at -X, along Y, 180 long
        m.box(-18, 0, 50, 4, 180, 200, frame).box(0, 0, -44, 40, 180, 12, frame)
        for y in (-88, 88):
            m.box(0, y, 50, 40, 4, 200, frame)
        for z in (-10, 35, 80, 125):
            m.box(0, 0, z, 40, 176, 3, frame, bevel=0)
            y = -84.0
            while y < 82:
                w = rng.uniform(7, 16)
                kind = rng.random()
                if goods == "bottles":
                    h = rng.uniform(22, 32)
                    m.cyl(4, y + w / 2, z + 1.5 + h / 2, min(w / 2 - 0.5, 4.5), h, rng.choice(("ShopGlass", "Green", "CarRed", "GoldMetal")), seg=10, top=1.8)
                elif goods == "meds":
                    h = rng.uniform(10, 22)
                    m.box(4, y + w / 2, z + 1.5 + h / 2, 22, w - 1, h, rng.choice(("CleanWhite", "CleanWhite", "Blue", "CarRed", "Green")), bevel=0.6)
                else:
                    h = rng.uniform(14, 30)
                    m.box(4, y + w / 2, z + 1.5 + h / 2, 26, w - 1, h, rng.choice(("Char", "Char", "CleanWhite", "Blue")), bevel=0.6)
                    if kind < 0.25:
                        m.box(17.5, y + w / 2, z + 1.5 + h * 0.6, 1, w - 3, h * 0.4, "GlowBlue", bevel=0)
                y += w
        m.box(2, 0, 146, 44, 180, 18, frame).box(24.5, 0, 146, 1, 120, 10, sign, bevel=0)
        m.save(name, mats, [(0, 0, 50, 44, 184, 200)])

    shelf("SM_LO_ShelfMeds", "CleanWhite", "meds", "GlowGreen")
    shelf("SM_LO_ShelfBottles", "WarmWood", "bottles", "GlowWarm")
    shelf("SM_LO_ShelfTech", "Char", "tech", "GlowBlue")

    if wanted("SM_LO_ServerRack"):
        m = Model()
        for y in (-34, 34):
            m.box(0, y, 50, 100, 64, 200, "Char", bevel=2)
            for i in range(14):
                z = -36 + i * 12
                m.box(50.5, y, z, 1, 56, 8, "Steel", bevel=0)
                for k in range(4):
                    m.box(51.5, y - 20 + k * 6, z + 1, 0.8, 2, 2, rng.choice(("GlowGreen", "GlowGreen", "GlowBlue", "TailRed")), bevel=0)
        m.save("SM_LO_ServerRack", mats, [(0, 0, 50, 100, 136, 200)])

    if wanted("SM_LO_Dresser"):
        m = Model()
        m.box(0, 0, -8, 50, 110, 84, "WarmWood")
        for z in (-36, -8, 20):
            m.box(25.5, 0, z, 1, 102, 24, "WarmWood", bevel=0.5).box(27, 0, z, 2, 20, 2, "GoldMetal", bevel=0)
        m.cyl(0, -34, 40, 8, 4, "GoldMetal", seg=14).cyl(0, -34, 54, 1.5, 26, "GoldMetal", seg=8).cyl(0, -34, 72, 14, 18, "ClothWhite", seg=16, top=9)
        m.box(0, 28, 37, 22, 30, 6, "ClothRed", bevel=1)
        m.save("SM_LO_Dresser", mats, [(0, 0, -6, 52, 112, 88)])

    # Money: centred on the actor (interactable art is placed at the middle of its box), front on +X.
    if wanted("SM_LO_LaunderDesk"):
        m = Model()  # 75 deep, 150 wide, 80 tall: a desk with three note-counting machines and bundles
        m.box(0, 0, 34, 75, 150, 6, "WarmWood").box(-30, 0, -4, 12, 140, 70, "WarmWood")
        for y in (-68, 68):
            m.box(0, y, -6, 70, 8, 74, "WarmWood")
        for i, y in enumerate((-45, 0, 45)):
            m.box(-4, y, 48, 30, 30, 22, "Char", bevel=2).box(10, y, 52, 4, 18, 8, "GlowGreen", bevel=0)
            m.box(-6, y, 60, 18, 22, 4, "Steel", bevel=1).box(-6, y, 64, 15, 18, 6, "NoteGreen", bevel=1)
        for x, y, h in ((22, -60, 10), (24, -20, 16), (20, 20, 8), (25, 58, 13)):
            m.box(x, y, 37 + h / 2, 14, 30, h, "NoteGreen", bevel=1)
        m.save("SM_LO_LaunderDesk", mats, [(0, 0, 0, 75, 150, 80)])

    if wanted("SM_LO_Atm"):
        m = Model()  # 60 deep, 80 wide, 190 tall
        m.box(0, 0, -5, 60, 80, 180, "Steel", bevel=3).box(-2, 0, 88, 64, 84, 14, "Char", bevel=2)
        m.box(31, 0, 88, 1, 70, 9, "GlowGreen", bevel=0)
        m.box(24, 0, 30, 18, 70, 60, "Char", bevel=2, pitch=-18).box(33, 0, 34, 1, 50, 34, "GlowBlue", bevel=0, pitch=-18)
        m.box(34, 0, -8, 14, 50, 18, "Char", bevel=1)
        for r in range(3):
            for c in range(3):
                m.box(42, -12 + c * 12, -4 - r * 6, 2, 9, 4, "Steel", bevel=0)
        m.box(31, 0, -40, 2, 46, 4, "Char", bevel=0).box(31, 0, -60, 2, 30, 14, "Char", bevel=0)
        m.save("SM_LO_Atm", mats, [(0, 0, 0, 64, 84, 190)])

    if wanted("SM_LO_BankCounter"):
        m = Model()  # 90 deep, 300 wide, 116 tall teller counter with a glass screen; customers on +X
        m.box(0, 0, -6, 70, 300, 104, "WarmWood").box(10, 0, 49, 90, 310, 6, "Marble").box(36, 0, 10, 1, 280, 6, "GoldMetal", bevel=0)
        for y in (-150, -50, 50, 150):
            m.box(0, y, 82, 4, 6, 60, "GoldMetal", bevel=0)
        m.box(0, 0, 110, 4, 300, 6, "GoldMetal", bevel=0).box(0, 0, 82, 2, 296, 54, "ShopGlass", bevel=0)
        for y in (-100, 0, 100):
            m.box(0, y, 56, 6, 40, 8, "Char", bevel=0)
        m.save("SM_LO_BankCounter", mats, [(0, 0, 0, 90, 310, 116)])

    if wanted("SM_LO_RouletteTable"):
        m = Model()  # 120 deep, 280 wide, 80 tall: wheel at -Y, betting layout on the felt; players on +X
        m.box(0, 0, -6, 104, 264, 68, "WarmWood").box(0, 0, 31, 120, 280, 6, "WarmWood", bevel=2)
        m.box(2, 0, 35, 108, 268, 2, "Felt", bevel=0)
        m.cyl(0, -88, 36, 46, 12, "WarmWood", seg=28).cyl(0, -88, 42, 38, 3, "Char", seg=28)
        for i in range(12):  # pocket ring
            a = i * math.pi / 6
            m.box(math.cos(a) * 30, -88 + math.sin(a) * 30, 44.5, 9, 9, 2, "ClothRed" if i % 2 else "Char", yaw=math.degrees(a), bevel=0)
        m.cyl(0, -88, 44, 18, 4, "GoldMetal", seg=20).cyl(0, -88, 48, 3, 12, "GoldMetal", seg=10)
        for r in range(3):  # numbers grid
            for c in range(12):
                m.box(-24 + r * 16, -24 + c * 14, 36.4, 14, 12, 0.8, "ClothRed" if (r + c) % 2 else "Char", bevel=0)
        m.box(-8, -38, 36.4, 46, 12, 0.8, "Felt", bevel=0).box(-8, -36, 36.6, 48, 1, 1, "ClothWhite", bevel=0)
        for c in range(3):
            m.box(30, -2 + c * 56, 36.4, 14, 52, 0.8, "ClothWhite" if c == 1 else "Felt", bevel=0)
        for x, y, h, mat in ((44, 40, 8, "ClothRed"), (44, 52, 12, "ClothBlue"), (42, 90, 6, "ClothOchre"), (-46, 110, 16, "ClothRed"), (-44, 122, 10, "ClothWhite")):
            m.cyl(x, y, 37 + h / 2, 5, h, mat, seg=12)
        m.box(-58, 0, 26, 4, 270, 4, "GoldMetal", bevel=0)
        m.save("SM_LO_RouletteTable", mats, [(0, 0, 0, 120, 280, 80)])

    if wanted("SM_LO_BlackjackTable"):
        m = Model()  # 110 deep, 210 wide, 80 tall, centred: dealer on -X, five seats' betting rings on +X
        m.box(-6, 0, -6, 84, 180, 68, "WarmWood").box(0, 0, 31, 110, 210, 6, "WarmWood", bevel=2)
        m.box(2, 0, 35, 100, 198, 2, "Felt", bevel=0)
        m.box(52, 0, 36, 10, 206, 8, "ClothWine", bevel=3)  # padded arm rest on the players' side
        for i, y in enumerate((-72, -36, 0, 36, 72)):
            m.ring(26, y, 36.4, 9, 0.7, "GoldMetal")
            if i % 2 == 0:
                m.cyl(26, y, 38.5, 4.5, 4, ("ClothRed", "ClothBlue", "ClothOchre")[i // 2], seg=12)
        m.box(2, 0, 36.3, 6, 160, 0.6, "ClothWhite", bevel=0)  # "dealer stands on 17" line
        for y, yaw in ((-20, 8), (-8, -5), (14, 4), (26, -9)):
            m.box(-10, y, 36.6, 9, 6.4, 0.4, "CleanWhite", yaw=yaw, bevel=0)
        m.box(-42, 0, 37, 16, 70, 3, "Steel", bevel=0.5)  # chip tray
        for i in range(6):
            m.cyl(-42, -28 + i * 11, 40.5, 4, 5 + (i % 3) * 2, ("ClothRed", "ClothWhite", "ClothBlue", "ClothOchre", "Char", "ClothRed")[i], seg=12)
        m.box(-38, 74, 42, 16, 11, 12, "Char", bevel=1).box(-30, 74, 42, 1, 9, 10, "CarRed", bevel=0)  # card shoe
        m.box(-56, 0, 26, 4, 200, 4, "GoldMetal", bevel=0)
        m.save("SM_LO_BlackjackTable", mats, [(0, 0, 0, 110, 210, 80)])

    if wanted("SM_LO_Closet"):
        m = Model()  # 60 deep, 120 wide, 200 tall, centred: a wardrobe with one door open, shirts on a rail; front on +X
        m.box(-26, 0, 0, 8, 120, 200, "WarmWood").box(0, 0, 96, 60, 120, 8, "WarmWood").box(0, 0, -96, 60, 120, 8, "WarmWood")
        for y in (-56, 56, 0):
            m.box(0, y, 0, 60, 8 if y else 4, 200, "WarmWood")
        m.box(31, -30, 0, 2, 56, 188, "WarmWood", bevel=0.5).box(33, -6, 6, 2, 2, 30, "GoldMetal", bevel=0)
        m.box(44, 52, 0, 26, 2, 188, "WarmWood", yaw=0, bevel=0.5)  # the open door, swung out
        m.cyl(4, 28, 70, 1.2, 50, "GoldMetal", axis="y", seg=8)
        for i, mat in enumerate(("ClothRed", "ClothBlue", "ClothWhite", "ClothOchre", "ClothTeal")):
            m.box(2, 8 + i * 9, 32, 34, 6, 70, mat, bevel=2)
        for i, mat in enumerate(("ClothWine", "ClothBlue", "Char")):
            m.box(4, -40 + i * 18, -60, 30, 14, 10, mat, bevel=2)
        m.save("SM_LO_Closet", mats, [(0, 0, 0, 60, 120, 200)])

    if wanted("SM_LO_BarterDoor"):
        m = Model()  # 30 deep, 140 wide, 240 tall: a heavy steel door in a frame, with a lit slot; front on +X
        m.box(-4, 0, 0, 22, 140, 240, "Char", bevel=1)
        m.box(4, 0, -6, 10, 104, 222, "Rust", bevel=2)
        for z in (-80, 0, 80):
            m.box(10, 0, z, 2, 100, 6, "Steel", bevel=0)
        m.box(10, 0, 40, 3, 46, 10, "Char", bevel=0).box(9, 0, 40, 1, 40, 5, "GlowWarm", bevel=0)
        m.box(11, 38, -10, 6, 6, 30, "Steel", bevel=1)
        for z in (-90, 80):
            m.box(9, -50, z, 6, 10, 24, "Steel", bevel=1)
        m.box(12, 0, 112, 8, 120, 8, "Steel", bevel=0)
        m.save("SM_LO_BarterDoor", mats, [(0, 0, 0, 30, 140, 240)])

    if wanted("SM_LO_Cashbox"):
        m = Model()
        m.box(0, 0, -10, 70, 100, 80, "Wood").box(0, 0, 32, 34, 42, 12, "Steel", bevel=1).box(0, 0, 39, 30, 38, 2, "Char", bevel=0)
        m.box(-10, 32, 34, 18, 24, 14, "NoteGreen", bevel=1)
        m.save("SM_LO_Cashbox", mats, [(0, 0, -6, 72, 102, 88)])


# ---------------------------------------------------------------- Building kit

class Kit:
    def __init__(self, b):
        self.b = b
        self.f = FOLDER
        # See-through glass from the Fab glass pack; the opaque ShopGlass stays as a fallback.
        self.glass = unreal.EditorAssetLibrary.load_asset("/Game/AdvancedGlassPack/Materials/01_Clean/M_Glass_CleanMaster")

    def box(self, x, y, z, sx, sy, sz, mat, solid=True, yaw=0.0, pitch=0.0):
        clear = mat == "ClearGlass"
        a = self.b.box(x, y, z, sx, sy, sz, "ShopGlass" if clear else mat, self.f, yaw=yaw, pitch=pitch, solid=solid)
        if clear and self.glass:
            a.static_mesh_component.set_material(0, self.glass)
        return a

    def piece(self, axis, c, p0, p1, q0, q1, mat, t=T, solid=True):
        if p1 - p0 < 0.5 or q1 - q0 < 0.5:
            return
        if axis == "x":
            self.box((p0 + p1) / 2, c, (q0 + q1) / 2, p1 - p0, t, q1 - q0, mat, solid)
        else:
            self.box(c, (p0 + p1) / 2, (q0 + q1) / 2, t, p1 - p0, q1 - q0, mat, solid)

    def wall(self, axis, c, a0, a1, z0, z1, mat, holes=(), t=T):
        """A wall along axis at c, from a0 to a1. holes: (h0, h1, hz0, hz1, kind) with kind None, 'glass' or 'door'."""
        holes = [(max(a0, h[0]), min(a1, h[1]), h[2], h[3], h[4] if len(h) > 4 else None) for h in holes]
        # Cut the wall into strips at every hole edge; in each strip, fill between the holes stacked in it
        # (windows on several floors share a strip).
        cuts = sorted(set([a0, a1] + [v for h in holes for v in (h[0], h[1])]))
        for p0, p1 in zip(cuts, cuts[1:]):
            if p1 - p0 < 0.5:
                continue
            mid = (p0 + p1) / 2
            z = z0
            for hz0, hz1 in sorted((h[2], h[3]) for h in holes if h[0] <= mid <= h[1]):
                self.piece(axis, c, p0, p1, z, hz0, mat, t)
                z = max(z, hz1)
            self.piece(axis, c, p0, p1, z, z1, mat, t)
        for h0, h1, hz0, hz1, kind in holes:
            if kind == "glass":
                self.piece(axis, c, h0, h1, hz0, hz1, "ClearGlass", 2)
                for p in (h0, h1 - 5):
                    self.piece(axis, c, p, p + 5, hz0, hz1, "Char", t + 4, False)
                self.piece(axis, c, h0, h1, hz0 - 4, hz0 + 4, "Char", t + 10, False)
                self.piece(axis, c, h0, h1, hz1 - 5, hz1, "Char", t + 4, False)
                if h1 - h0 > 260:  # a mullion in wide panes
                    mid = (h0 + h1) / 2
                    self.piece(axis, c, mid - 3, mid + 3, hz0, hz1, "Char", t + 4, False)
            elif kind == "door":
                for p in (h0, h1 - 6):
                    self.piece(axis, c, p, p + 6, hz0, hz1, "Char", t + 6, False)
                self.piece(axis, c, h0, h1, hz1 - 6, hz1, "Char", t + 6, False)

    def slab(self, z, x0, x1, y0, y1, hole=None, top="WarmWood", under="CleanWhite", th=20):
        """Floor whose walking surface is at z. hole: (x0, x1, y0, y1) left open for a stair."""
        if hole:
            hx0, hx1, hy0, hy1 = hole
            parts = [(x0, x1, y0, hy0), (x0, x1, hy1, y1), (x0, hx0, hy0, hy1), (hx1, x1, hy0, hy1)]
        else:
            parts = [(x0, x1, y0, y1)]
        for a0, a1, b0, b1 in parts:
            if a1 - a0 < 1 or b1 - b0 < 1:
                continue
            self.box((a0 + a1) / 2, (b0 + b1) / 2, z - th / 2, a1 - a0, b1 - b0, th, under)
            if top:
                self.box((a0 + a1) / 2, (b0 + b1) / 2, z + 0.6, a1 - a0, b1 - b0, 1.2, top, False)

    def stairs(self, axis, sgn, start, c, z, width=112, mat="Concrete"):
        """18 steps up one storey, from start going sgn along axis. Returns the far end."""
        n, tread = 18, 30.0
        rise = FH / n
        for k in range(n):
            a = start + sgn * (tread * k + tread / 2)
            top = z + rise * (k + 1)
            if axis == "x":
                self.box(a, c, top - 5, tread + 1, width, 10, mat)
            else:
                self.box(c, a, top - 5, width, tread + 1, 10, mat)
        length = n * tread
        mid = start + sgn * length / 2
        slope = math.degrees(math.atan2(FH, length))
        yaw = {("x", 1): 0, ("x", -1): 180, ("y", 1): 90, ("y", -1): -90}[(axis, sgn)]
        run = math.hypot(length, FH)
        for s in (-1, 1):
            off = c + s * (width / 2 + 4)
            x, y = (mid, off) if axis == "x" else (off, mid)
            self.box(x, y, z + FH / 2 - 14, run, 7, 26, "Char", False, yaw=yaw, pitch=slope)
            self.box(x, y, z + FH / 2 + 86, run, 4, 5, "Steel", False, yaw=yaw, pitch=slope)
        x, y = (mid, c) if axis == "x" else (c, mid)
        self.box(x, y, z + FH / 2 - 22, run, width, 8, mat, False, yaw=yaw, pitch=slope)
        return start + sgn * length

    def rail(self, axis, c, a0, a1, z):
        self.piece(axis, c, a0, a1, z, z + 100, "ClearGlass", 3)
        self.piece(axis, c, a0, a1, z + 98, z + 106, "Steel", 6)

    def light(self, x, y, z_floor, color=WARM, power=1700, radius=650, fixture=True):
        top = z_floor + FH - 22
        if fixture:
            self.box(x, y, top + 8, 60, 60, 6, "GlowLamp", False)
        self.b.point(x, y, top - 30, color, power, radius, self.f)

    def door(self, x, y, z, yaw, width=100, slide=False, mat="WarmWood"):
        d = self.b.spawn(unreal.LODoor, x, y, z, yaw, self.f + "/Doors", None)
        d.set_editor_property("size", unreal.Vector2D(width - 4, 216))
        d.set_editor_property("slide", slide)
        d.set_editor_property("leaf_material", self.b.m["ShopGlass" if slide else mat])
        d.set_editor_property("handle_material", self.b.m["Steel"])
        return d

    def prop(self, name, x, y, z, yaw=0.0, scale=1.0, solid=True):
        return self.b.prop(name, x, y, z, yaw, self.f, scale=scale, solid=solid)

    def target(self, label, objective, art, x, y, z_floor, yaw, key="", drill=False):
        a = self.b.spawn(self.b.c["BP_SupplyTarget"], x, y, z_floor + 50, yaw, TARGETS, label)
        a.set_editor_property("objective_id", objective)
        a.set_editor_property("tags", [unreal.Name(label)])
        a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + art))
        a.get_editor_property("sign").set_text("")
        a.set_editor_property("status_brightness", 0.35)  # indoors: a hint of amber, not a floodlight
        if key:
            a.set_editor_property("required_key", key)
        if drill:
            a.set_editor_property("needs_drill", True)
        return a

    def money(self, label, x, y, z_floor, yaw, bank=False):
        """Bank counter (open an account, withdraw) or ATM. The art is centred, so the box is lifted to half its height."""
        size = (0.9, 3.1, 1.16) if bank else (0.64, 0.84, 1.9)
        a = self.b.spawn(unreal.LOMoneyTerminal, x, y, z_floor + size[2] * 50, yaw, TARGETS, label)
        a.set_editor_property("bank", bank)
        a.set_actor_scale3d(unreal.Vector(*size))
        a.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/" + ("SM_LO_BankCounter" if bank else "SM_LO_Atm")))
        a.set_editor_property("tags", [unreal.Name(label)])
        return a

    def npc(self, kind, x, y, z, yaw, route=(), speed=30, pause=10):
        n = self.b.spawn(unreal.LOAmbientNpc, x, y, z + 4, yaw, "People", "NPC_Downtown")
        n.set_editor_property("kind", kind)
        n.set_editor_property("route", [unreal.Vector(px - x, py - y, 0) for px, py in route])
        n.set_editor_property("speed", speed)
        n.set_editor_property("pause_seconds", pause)

    def sign(self, words, x, y, z, yaw, size, color=(255, 214, 150)):
        self.b.text(words, x, y, z, yaw, size, color, self.f + "/Signs")

    def roof(self, x0, x1, y0, y1, z, mat):
        self.slab(z, x0, x1, y0, y1, top="Roof", under="CleanWhite", th=24)
        for (a0, a1, b0, b1) in ((x0, x1, y0, y0 + 20), (x0, x1, y1 - 20, y1), (x0, x0 + 20, y0, y1), (x1 - 20, x1, y0, y1)):
            self.box((a0 + a1) / 2, (b0 + b1) / 2, z + 40, a1 - a0, b1 - b0, 80, mat)
        self.box((x0 + x1) / 2, (y0 + y1) / 2, z + 84, x1 - x0 + 16, y1 - y0 + 16, 8, "Concrete", False)
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        self.box(cx - (x1 - x0) * 0.2, cy, z + 60, 180, 120, 110, "Steel", False)
        self.box(cx + (x1 - x0) * 0.22, cy + (y1 - y0) * 0.15, z + 45, 110, 110, 80, "CarWhite", False)

    def windows(self, a0, a1, z_floor, every=300, width=130, sill=90, height=150, skip=()):
        """Glass holes along a facade between a0 and a1, centred in each bay."""
        out = []
        n = max(1, int((a1 - a0) // every))
        step = (a1 - a0) / n
        for i in range(n):
            c = a0 + step * (i + 0.5)
            if any(s0 - width / 2 < c < s1 + width / 2 for s0, s1 in skip):
                continue
            out.append((c - width / 2, c + width / 2, z_floor + sill, z_floor + sill + height, "glass"))
        return out


def ground_floor_shell(k, x0, x1, y0, y1, floors, mat):
    """Outer corners and plinth, so the boxes read as one building."""
    h = F0 + floors * FH
    for x in (x0, x1):
        for y in (y0, y1):
            k.box(x, y, h / 2, 36, 36, h, "Concrete", False)
    k.box((x0 + x1) / 2, (y0 + y1) / 2, 6, x1 - x0 + 14, y1 - y0 + 14, 12, "Concrete")
    for f in range(1, floors):
        z = F0 + f * FH
        for y in (y0, y1):
            k.box((x0 + x1) / 2, y, z, x1 - x0 + 10, T + 12, 14, "Concrete", False)
        for x in (x0, x1):
            k.box(x, (y0 + y1) / 2, z, T + 12, y1 - y0 + 10, 14, "Concrete", False)


# ---------------------------------------------------------------- Buildings

def motel(k):
    """Lantern Motel: the Low Tide bar on the west, reception and stairs on the east, rooms upstairs."""
    x0, x1, y0, y1 = -6950, -5700, -2250, -930
    floors, mat = 2, "Brick"
    top = F0 + floors * FH
    stair_x, s0, s1 = -5800, -1010, -1550  # stair runs -Y at x = -5800
    hole = (stair_x - 64, stair_x + 64, s1, s0)
    ground_floor_shell(k, x0, x1, y0, y1, floors, mat)
    k.slab(F0, x0, x1, y0, y1, top="WarmWood")
    k.slab(F0 + FH, x0, x1, y0, y1, hole=hole, top="ClothWine")
    k.roof(x0, x1, y0, y1, top, mat)
    # Front (+Y): bar windows and door, reception door; upstairs room windows
    front = k.windows(x0, -6150, F0, 280, 170, 70, 190, skip=[(-6600, -6500)]) + [(-6600, -6500, F0, F0 + 230, "door")]
    front += [(-6050, -5930, F0, F0 + 230, "door"), (-5900, -5740, F0 + 80, F0 + 260, "glass")]
    front += k.windows(x0, -6090, F0 + FH, 215, 120, 90, 140)
    k.wall("x", y1, x0, x1, 0, top, mat, front)
    k.wall("x", y0, x0, x1, 0, top, mat, k.windows(x0, x1, F0, 420, 120, 120, 110) + k.windows(x0, x1, F0 + FH, 415, 120, 90, 140))
    k.wall("y", x0, y0, y1, 0, top, mat, k.windows(y0, y1, F0 + FH, 440, 120, 90, 140))
    k.wall("y", x1, y0, y1, 0, top, mat, k.windows(y0, y1, F0, 440, 120, 100, 130))
    k.door(-6550, y1, F0, -90)
    k.door(-5990, y1, F0, -90)
    # Ground: bar | reception, office behind reception
    k.wall("y", -6150, y0, y1, F0, F0 + FH, "CleanWhite", [(-1300, -1180, F0, F0 + 230, "door")], t=16)
    k.wall("x", -1600, -6150, x1, F0, F0 + FH, "CleanWhite", [(-6040, -5930, F0, F0 + 230, "door")], t=16)
    k.door(-6150, -1240, F0, 0)
    k.door(-5985, -1600, F0, -90)
    # The Low Tide bar
    k.prop("SM_LO_BarCounter", -6560, -1880, F0, 90)
    k.prop("SM_LO_BackBar", -6560, -2210, F0, 90)
    k.prop("SM_LO_PoolTable", -6420, -1300, F0, 0)
    k.prop("SM_LO_Sofa", -6880, -1350, F0, 0)
    k.prop("SM_LO_Dining", -6760, -1150, F0, 0, scale=0.85)
    k.prop("SM_LO_Dining", -6250, -1650, F0, 90, scale=0.85)
    k.box(-6900, -1800, F0 + 80, 40, 70, 160, "WarmWood")  # jukebox
    k.box(-6879, -1800, F0 + 110, 2, 54, 70, "GlowWarm", False)
    k.box(-6150 + 10, -1650, F0 + 200, 4, 160, 90, "Char", False)  # TV over the bar
    k.box(-6150 + 13, -1650, F0 + 200, 1, 150, 80, "Glass", False)
    k.npc("Worker", -6560, -2040, F0, 90, [(-6700, -2040), (-6420, -2040)], 25, 12)
    k.npc("Settler", -6420, -1760, F0, -90, [(-6560, -1760)], 20, 20)
    for x, y in ((-6800, -1200), (-6400, -1200), (-6800, -1700), (-6400, -1700), (-6600, -2050)):
        k.light(x, y, F0, (1.0, 0.68, 0.42), 1300, 600)
    # Reception
    k.prop("SM_LO_Reception", -6080, -1250, F0, 0, scale=(1, 0.8, 1))
    k.prop("SM_LO_Sofa", -5940, -1500, F0, 90, scale=0.8)
    k.npc("Worker", -6110, -1250, F0, 0, [(-6110, -1350)], 15, 18)
    k.light(-5960, -1200, F0, WARM, 1400, 550)
    # Office behind reception: the motel safe
    k.target("MotelSafe", "ShopSafe", "SM_LO_Safe", -6110, -2150, F0, 90, drill=True)
    k.prop("SM_LO_Wardrobe", -5760, -2050, F0, 180)
    k.prop("SM_LO_TVUnit", -5900, -2210, F0, 90, scale=0.6)
    k.light(-5930, -1900, F0, COOL, 1000, 500)
    # Stairs to the rooms
    k.stairs("y", -1, s0, stair_x, F0)
    up = F0 + FH
    k.rail("y", stair_x - 64, s1, s0, up)
    k.rail("x", s0, stair_x - 64, stair_x + 64, up)
    # Upstairs: corridor y -1550..-1700, rooms either side
    cor0, cor1 = -1700, -1550
    rooms_front = [(x0, -6520), (-6520, -6090)]
    rooms_back = [(x0, -6535), (-6535, -6120), (-6120, x1)]
    k.wall("x", cor1, x0, -6090, up, top, "CleanWhite", [((a + b) / 2 - 50, (a + b) / 2 + 50, up, up + 220, "door") for a, b in rooms_front], t=16)
    k.wall("y", -6090, cor1, y1, up, top, "CleanWhite", t=16)
    k.wall("x", cor0, x0, x1, up, top, "CleanWhite", [((a + b) / 2 - 50, (a + b) / 2 + 50, up, up + 220, "door") for a, b in rooms_back], t=16)
    for a, b in rooms_front[1:]:
        k.wall("y", a, cor1, y1, up, top, "CleanWhite", t=16)
    for a, b in rooms_back[1:]:
        k.wall("y", a, y0, cor0, up, top, "CleanWhite", t=16)
    rng = random.Random(3)
    for i, (a, b) in enumerate(rooms_front):
        c = (a + b) / 2
        k.door(c, cor1, up, -90)
        k.prop("SM_LO_Bed", c, -1060, up, -90)
        k.prop("SM_LO_TVUnit", c - 120, -1450, up, 90, scale=0.7)
        k.light(c, -1250, up, WARM, 900, 450)
        if i == 0:
            k.target("MotelStash1", "FlatStash", "SM_LO_Dresser", b - 50, -1300, up, 180)
    for i, (a, b) in enumerate(rooms_back):
        c = (a + b) / 2
        k.door(c, cor0, up, -90)
        k.prop("SM_LO_Bed", c, -2130, up, 90)
        k.prop("SM_LO_Wardrobe", a + 45, -1850, up, 0)
        k.light(c, -1950, up, WARM, 900, 450)
        if i != 1:
            k.target("MotelStash{}".format(i + 2), "FlatStash", "SM_LO_Dresser", b - 45, -1850, up, 180)
    for x in (-6700, -6300, -5900):
        k.light(x, -1625, up, WARM, 700, 400)
    # Signs
    k.sign("LANTERN MOTEL", -5990, y1 + 8, top + 20, 90, 80, (255, 196, 120))
    k.sign("THE LOW TIDE", -6550, y1 + 8, F0 + 262, 90, 46, (255, 150, 90))
    k.box(-6550, y1 + 6, F0 + 250, 420, 4, 10, "GlowWarm", False)
    k.prop("SM_LO_AwningRed", -6550, y1 + 2, F0 + 238, 90, scale=(0.8, 1.2, 1), solid=False)


SHOPS = [
    # x0, x1, name, wall, kind
    (-5450, -4810, "MARLOW & FINCH", "HotelMint", "jewels"),
    (-4790, -4150, "GATE PHARMACY", "CleanWhite", "meds"),
    (-4130, -3490, "CASK & COPPER", "Brick", "liquor"),
    (-3470, -2830, "VOLTLINE", "Concrete", "tech"),
]


def shop(k, x0, x1, name, mat, kind, index):
    y0, y1 = -2000, -930
    floors = 2
    top = F0 + floors * FH
    cx = (x0 + x1) / 2
    ground_floor_shell(k, x0, x1, y0, y1, floors, mat)
    k.slab(F0, x0, x1, y0, y1, top={"jewels": "Marble", "meds": "CleanWhite", "liquor": "WarmWood", "tech": "Concrete"}[kind])
    k.slab(F0 + FH, x0, x1, y0, y1, top=None)
    k.roof(x0, x1, y0, y1, top, mat)
    # Shopfront: glass either side of a sliding door; flat above is closed, with windows
    front = [(x0 + 30, cx - 85, F0 + 40, F0 + 270, "glass"), (cx - 80, cx + 80, F0, F0 + 230, "door"), (cx + 85, x1 - 30, F0 + 40, F0 + 270, "glass")]
    front += k.windows(x0, x1, F0 + FH, 320, 130, 90, 150)
    k.wall("x", y1, x0, x1, 0, top, mat, front)
    k.door(cx, y1, F0, -90, 160, slide=True)
    k.wall("x", y0, x0, x1, 0, top, mat, k.windows(x0, x1, F0 + FH, 320, 110, 90, 140))
    for x in (x0, x1):
        k.wall("y", x, y0, y1, 0, top, mat)
    # Back room behind a partition with a door
    part = -1620
    k.wall("x", part, x0, x1, F0, F0 + FH, "CleanWhite", [(x1 - 160, x1 - 60, F0, F0 + 230, "door")], t=16)
    k.door(x1 - 110, part, F0, -90)
    # Counter and till by the door, stock on the side walls, shelving down the middle
    k.prop("SM_LO_ShopCounter", x1 - 90, -1200, F0, 180)
    k.target(name.split()[0].title().replace("&", "") + "Till", "ShopTill", "SM_LO_Till", x1 - 60, -1380, F0, 180)
    art = {"jewels": None, "meds": "SM_LO_ShelfMeds", "liquor": "SM_LO_ShelfBottles", "tech": "SM_LO_ShelfTech"}[kind]
    objective = {"meds": "PharmacyShelf", "liquor": "LiquorShelf", "tech": "TechShelf"}.get(kind)
    label = "Shop{}".format(index + 1)
    if kind == "jewels":
        for i, (x, y, yaw) in enumerate(((x0 + 80, -1150, 0), (x0 + 80, -1400, 0), (cx - 20, -1300, 0))):
            k.target("{}Case{}".format(label, i + 1), "JewellerCase", "SM_LO_GlassCase", x, y, F0, yaw)
        k.box(cx, -1580, F0 + 130, 260, 4, 140, "ClothWine", False)
    else:
        k.target(label + "ShelfA", objective, art, x0 + 34, -1150, F0, 0)
        k.target(label + "ShelfB", objective, art, x0 + 34, -1400, F0, 0)
        k.prop("SM_LO_Gondola", cx - 30, -1270, F0, 0)
    # Back room: the safe (needs a drill), the electronics stock cage needs a green key
    k.target(label + "Safe", "ShopSafe", "SM_LO_Safe", x0 + 70, -1930, F0, 0, drill=True)
    if kind == "tech":
        k.target(label + "Stock", "TechStock", "SM_LO_StorageRack", cx, -1940, F0, 90, key="KeyGreen")
    else:
        k.prop("SM_LO_StorageRack", cx + 40, -1950, F0, 90, solid=True)
    k.npc("Worker", x1 - 150, -1200, F0, 0, [(x1 - 150, -1320)], 12, 16)
    k.light(cx, -1120, F0, COOL if kind in ("meds", "tech") else WARM, 700, 520)
    k.light(cx, -1440, F0, COOL if kind in ("meds", "tech") else WARM, 700, 520)
    k.light(cx, -1810, F0, WARM, 700, 400)
    # Sign and awning
    colors = {"jewels": (255, 220, 150), "meds": (120, 255, 150), "liquor": (255, 160, 90), "tech": (130, 190, 255)}
    k.sign(name, cx, y1 + 8, F0 + 292, 90, 40, colors[kind])
    k.prop("SM_LO_AwningTeal" if index % 2 else "SM_LO_AwningRed", cx, y1 + 2, F0 + 282, 90, scale=(0.8, (x1 - x0) / 330.0, 1), solid=False)
    if index % 2 == 0:
        k.prop("SM_LO_PaneLit", cx - 120, y1 + 1, F0 + FH + 100, 90, solid=False)


def apartments(k):
    """Corvid Court: entrance from the back lane, stairs in the hall, two flats front and two back on every floor."""
    x0, x1, y0, y1 = -6950, -5250, -4350, -2500
    floors, mat = 3, "HotelCream"
    top = F0 + floors * FH
    sx, s0, s1 = -6085, -2610, -3150  # stair along -Y; walkway on its west side
    hole = (sx - 64, sx + 64, s1, s0)
    hall0, hall1 = -6330, -6020
    cor0, cor1 = -3400, -3150
    ground_floor_shell(k, x0, x1, y0, y1, floors, mat)
    for f in range(floors):
        z = F0 + f * FH
        k.slab(z, x0, x1, y0, y1, hole=hole if f else None, top="WarmWood" if f else "Pavement")
    k.roof(x0, x1, y0, y1, top, mat)
    hc = (hall0 + hall1) / 2
    front, back, west, east = [(hc - 75, hc + 75, F0, F0 + 230, "door")], [], [], []
    for f in range(floors):
        z = F0 + f * FH
        skip = [(hall0, hall1)]
        front += k.windows(x0, x1, z, 300, 130, 90, 150, skip=skip if f else [(hall0 - 40, hall1 + 40)])
        back += k.windows(x0, x1, z, 300, 130, 90, 150)
        west += k.windows(y0, y1, z, 420, 130, 90, 150, skip=[(cor0, cor1)])
        east += k.windows(y0, y1, z, 420, 130, 90, 150, skip=[(cor0, cor1)])
    k.wall("x", y1, x0, x1, 0, top, mat, front)
    k.wall("x", y0, x0, x1, 0, top, mat, back)
    k.wall("y", x0, y0, y1, 0, top, mat, west)
    k.wall("y", x1, y0, y1, 0, top, mat, east)
    k.door(hc, y1, F0, -90, 140)
    k.sign("CORVID COURT", hc, y1 + 8, F0 + 270, 90, 40, (240, 230, 210))
    k.box(hc, y1 + 70, F0 + 250, 260, 140, 10, "Concrete", False)
    k.light(hc, y1 + 60, F0 - FH + 200, WARM, 900, 400, False)
    rng = random.Random(9)
    flats = [((x0, hall0), (cor1, y1), "front"), ((hall1, x1), (cor1, y1), "front"), ((x0, -6100), (y0, cor0), "back"), ((-6100, x1), (y0, cor0), "back")]
    for f in range(floors):
        z = F0 + f * FH
        z1 = z + FH - (0 if f < floors - 1 else 0)
        # Hall walls and the corridor
        k.wall("y", hall0, cor1, y1, z, z1, "CleanWhite", t=16)
        k.wall("y", hall1, cor1, y1, z, z1, "CleanWhite", t=16)
        # Flat doors sit at the living-room (east) end, clear of the bedroom partition at a + 300.
        doors_front = [(hall0 - 140, hall0 - 40, z, z + 220, "door"), (x1 - 140, x1 - 40, z, z + 220, "door"),
                       (hall0 + 8, hall1 - 8, z, z + FH)]
        k.wall("x", cor1, x0, x1, z, z1, "CleanWhite", doors_front, t=16)
        doors_back = [(-6100 - 140, -6100 - 40, z, z + 220, "door"), (x1 - 140, x1 - 40, z, z + 220, "door")]
        k.wall("x", cor0, x0, x1, z, z1, "CleanWhite", doors_back, t=16)
        k.wall("y", -6100, y0, cor0, z, z1, "CleanWhite", t=16)
        if f:
            k.rail("y", sx - 64, s1, s0 - 30, z)
        if f == floors - 1:
            k.rail("x", s0, sx - 64, sx + 64, z)
        if f < floors - 1:
            k.stairs("y", -1, s0, sx, z)
        for x in (-6650, -6100, -5550):
            k.light(x, (cor0 + cor1) / 2, z, WARM, 600, 380)
        # Flats
        for n, ((a, b), (c, d), side) in enumerate(flats):
            door_y = cor1 if side == "front" else cor0
            k.door(b - 90, door_y, z, -90)
            out = 1 if side == "front" else -1  # direction from the corridor into the flat
            far = d if side == "front" else c
            # Bedroom behind a half wall on the west side of the flat
            bed_x = a + 130
            k.wall("y", a + 300, c + (0 if side == "front" else 0), d, z, z1, "CleanWhite", [((c + d) / 2 - 60 + out * 120, (c + d) / 2 + 60 + out * 120, z, z + 220)], t=12)
            k.prop("SM_LO_Bed", bed_x, far - out * 130, z, -90 * out)
            k.prop("SM_LO_Wardrobe", a + 40, (c + d) / 2, z, 0)
            k.prop("SM_LO_Kitchen", b - 40, (c + d) / 2 - out * 40, z, 180, scale=(1, 0.8, 1))
            k.prop("SM_LO_Sofa", a + 470, far - out * 110, z, -90 * out, scale=0.9)
            k.prop("SM_LO_TVUnit", (a + 300 + b - 140) / 2, door_y + out * 30, z, 90 * out, scale=0.8)
            k.prop("SM_LO_Dining", b - 230, (c + d) / 2 + out * 60, z, 0, scale=0.85)
            if (n + f) % 2 == 0:
                k.target("Flat{}{}".format(f + 1, n + 1), "FlatStash", "SM_LO_Dresser", a + 330, far - out * 300, z, 0)
            k.light(a + 150, (c + d) / 2, z, WARM, 800, 420)
            k.light(b - 250, (c + d) / 2, z, WARM, 900, 480)


def offices(k):
    """Gatehouse: glass lobby, open-plan floors, server room and strongroom on the top floor."""
    x0, x1, y0, y1 = -5100, -2850, -4300, -2500
    floors, mat = 4, "Concrete"
    top = F0 + floors * FH
    sx, s0, s1 = -3060, -2610, -3150
    hole = (sx - 64, sx + 64, s1, s0)
    core0 = -3300  # stair hall wall; walkways either side of the stair
    ground_floor_shell(k, x0, x1, y0, y1, floors, mat)
    for f in range(floors):
        k.slab(F0 + f * FH, x0, x1, y0, y1, hole=hole if f else None, top="Marble" if f == 0 else "Fabric")
    k.roof(x0, x1, y0, y1, top, mat)
    # Curtain wall: tall glass bays on every face
    front, back, west, east = [], [], [], []
    for f in range(floors):
        z = F0 + f * FH
        if f == 0:
            front += [(x0 + 40, -4100, z + 20, z + 300, "glass"), (-4100 + 10, -3850 - 10, z, z + 240, "door"), (-3850, core0 - 20, z + 20, z + 300, "glass")]
        else:
            front += k.windows(x0, x1, z, 250, 210, 50, 250)
        back += k.windows(x0, x1, z, 250, 210, 50, 250)
        west += k.windows(y0, y1, z, 250, 210, 50, 250)
        east += k.windows(y0, y1, z, 250, 210, 50, 250, skip=[(s1, s0)])
    k.wall("x", y1, x0, x1, 0, top, mat, front)
    k.wall("x", y0, x0, x1, 0, top, mat, back)
    k.wall("y", x0, y0, y1, 0, top, mat, west)
    k.wall("y", x1, y0, y1, 0, top, mat, east)
    k.door(-3975, y1, F0, -90, 240, slide=True)
    k.sign("GATEHOUSE", -3975, y1 + 8, F0 + FH - 40, 90, 60, (230, 240, 255))
    k.box(-3975, y1 + 110, F0 + 300, 500, 220, 12, "Steel", False)
    for x in (-4200, -3750):
        k.box(x, y1 + 210, F0 + 150, 12, 12, 300, "Steel", False)
    for f in range(floors):
        z = F0 + f * FH
        z1 = z + FH
        # Stair hall: wall west of the stair, door into the floor
        k.wall("y", core0, s1 - 130, y1, z, z1, "CleanWhite", [(s1 - 120, s1 - 10, z, z + 220, "door")], t=16)
        k.wall("x", s1 - 130, core0, x1, z, z1, "CleanWhite", t=16)
        k.door(core0, s1 - 65, z, 0)
        if f:
            k.rail("y", sx - 64, s1, s0 - 30, z)
            k.rail("y", sx + 64, s1, s0 - 30, z)
        if f == floors - 1:
            k.rail("x", s0, sx - 64, sx + 64, z)
        if f < floors - 1:
            k.stairs("y", -1, s0, sx, z)
        k.light(sx, -2900, z, COOL, 600, 400)
        if f == 0:
            # Lobby: reception, waiting area, security desk; mail room at the back
            k.prop("SM_LO_Reception", -3975, -3150, z, 90)
            # Ashford Savings branch in the west of the lobby: teller counter, ATM by the doors
            k.money("BankCounter", -4900, -3200, z, 0, bank=True)
            k.npc("Worker", -5010, -3200, z, 0, [(-5010, -3100)], 10, 20)
            k.sign("ASHFORD SAVINGS", -5085, -3200, z + 250, 0, 34, (255, 225, 150))
            k.money("LobbyAtm", -4400, -2542, z, -90)
            k.npc("Worker", -3975, -3240, z, 90, [(-3850, -3240)], 15, 15)
            k.npc("Guard", -4700, -2700, z, 0, [(-4700, -3900)], 70, 8)
            k.prop("SM_LO_Sofa", -4700, -2800, z, 0)
            k.prop("SM_LO_Sofa", -4500, -2800, z, 180)
            k.prop("SM_LO_Planter", -4250, -2650, z)
            k.prop("SM_LO_Planter", -3700, -2650, z)
            k.wall("x", -3700, x0, core0, z, z1, "CleanWhite", [(-4300, -4180, z, z + 220, "door")], t=16)
            k.door(-4240, -3700, z, -90)
            k.prop("SM_LO_StorageRack", -4700, -4200, z, 90)
            k.prop("SM_LO_StorageRack", -4200, -4200, z, 90)
            k.target("OfficeMail", "FlatStash", "SM_LO_Dresser", -3600, -4240, z, 90)
            for x in (-4600, -3975, -3500):
                k.light(x, -2900, z, COOL, 1500, 600)
            k.light(-4300, -4000, z, COOL, 900, 500)
        elif f < floors - 1:
            # Open plan: desk pods, a glass meeting room
            for px in (-4750, -4250, -3750):
                for py in (-2800, -3250):
                    k.prop("SM_LO_DeskPod", px, py, z, 90)
            k.wall("x", -3700, x0, -3900, z, z1, "ClearGlass", [(-4100, -4000, z, z + 220)], t=6)
            k.wall("y", -3900, y0, -3700, z, z1, "ClearGlass", t=6)
            k.prop("SM_LO_Dining", -4500, -4000, z, 90, scale=(1.4, 1.6, 1))
            k.box(-5085, -4000, z + 160, 4, 300, 150, "CleanWhite", False)
            k.prop("SM_LO_Kitchen", -3200, -3950, z, 180, scale=(1, 0.8, 1))
            k.target("OfficeDesk{}".format(f), "FlatStash", "SM_LO_Dresser", -3400, -4240, z, 90)
            for x in (-4750, -4250, -3750):
                for y in (-2800, -3300, -4000):
                    k.light(x, y, z, COOL, 1100, 520)
        else:
            # Top floor: executive office, server room (purple key), strongroom safe (purple key and a drill)
            k.wall("x", -3500, x0, core0, z, z1, "CleanWhite", [(-4600, -4500, z, z + 220, "door"), (-3700, -3600, z, z + 220, "door")], t=16)
            k.wall("y", -4100, y0, -3500, z, z1, "Steel", t=20)
            k.door(-4550, -3500, z, -90, mat="Steel")
            k.door(-3650, -3500, z, -90)
            k.target("ServerRoom", "OfficeServer", "SM_LO_ServerRack", -4600, -4180, z, 90, key="KeyPurple")
            k.prop("SM_LO_ServerRack", -4900, -4180, z, 90)
            k.prop("SM_LO_ServerRack", -4300, -4180, z, 90)
            k.target("Strongroom", "OfficeSafe", "SM_LO_Safe", -4980, -3800, z, 0, key="KeyPurple", drill=True)
            k.prop("SM_LO_DeskPod", -3700, -3950, z, 90, scale=(0.7, 0.6, 1))
            k.prop("SM_LO_Sofa", -3300, -4200, z, 90)
            k.prop("SM_LO_DeskPod", -4500, -2900, z, 90)
            k.prop("SM_LO_DeskPod", -3800, -2900, z, 90)
            k.npc("Guard", -4300, -3350, z, 0, [(-3500, -3350)], 60, 10)
            k.light(-4600, -3900, z, (0.6, 0.8, 1.0), 380, 450)
            k.light(-3600, -3900, z, WARM, 600, 450)
            for x in (-4600, -3800):
                k.light(x, -2900, z, COOL, 1100, 520)
            k.box(-4600, -3510, z + 250, 120, 6, 30, "GlowBlue", False)


def market(k):
    """Gate Market: a tall covered hall facing the road, rows of stalls inside."""
    x0, x1, y0, y1 = -6900, -5350, 930, 2750
    h, mat = 560, "Brick"
    k.slab(F0, x0, x1, y0, y1, top="Pavement")
    ground_floor_shell(k, x0, x1, y0, y1, 1, mat)
    arches = []
    for c in (-6600, -6125, -5650):
        arches.append((c - 150, c + 150, F0, F0 + 320, None))
    for c in (-6362, -5887):
        arches.append((c - 70, c + 70, F0 + 120, F0 + 400, "glass"))
    k.wall("x", y0, x0, x1, 0, h, mat, arches)
    k.wall("x", y1, x0, x1, 0, h, mat, k.windows(x0, x1, F0, 380, 160, 200, 200))
    k.wall("y", x0, y0, y1, 0, h, mat, k.windows(y0, y1, F0, 450, 160, 200, 200))
    k.wall("y", x1, y0, y1, 0, h, mat, k.windows(y0, y1, F0, 450, 160, 200, 200))
    # Roof with long skylights
    for i, (b0, b1) in enumerate(((y0, 1350), (1550, 2150), (2350, y1))):
        k.box((x0 + x1) / 2, (b0 + b1) / 2, h + 12, x1 - x0, b1 - b0, 24, "Roof")
    for b0, b1 in ((1350, 1550), (2150, 2350)):
        k.box((x0 + x1) / 2, (b0 + b1) / 2, h + 12, x1 - x0, b1 - b0, 4, "ShopGlass")
        for i in range(8):
            k.box(x0 + 100 + i * 193, (b0 + b1) / 2, h + 14, 8, b1 - b0, 10, "Char", False)
    for i in range(7):
        k.box(x0 + 110 + i * 222, (y0 + y1) / 2, h - 30, 16, y1 - y0, 40, "Steel", False)
    k.sign("GATE MARKET", -6125, y0 - 8, F0 + 360, -90, 70, (255, 214, 150))
    rng = random.Random(4)
    # Stalls are 300 wide: two a row, between the arches, so each arch opens onto an aisle.
    for row_y, x, cashbox in ((1350, -6362, "MarketCashbox1"), (1350, -5887, None), (2150, -6362, None), (2150, -5887, "MarketCashbox6")):
        k.prop("SM_LO_Stall", x, row_y, F0, 90 if row_y < 2000 else -90)
        if cashbox:
            k.target(cashbox, "MarketCashbox", "SM_LO_Cashbox", x + 120, row_y + (140 if row_y < 2000 else -140), F0, 90 if row_y < 2000 else -90)
    for x, y in ((-6750, 2550), (-6550, 2580), (-5500, 2560)):
        k.prop("SM_LO_Crate", x, y, F0, rng.uniform(0, 90))
        k.prop("SM_LO_Pallet", x, y + 10, F0 - 2, 0)
    k.npc("Worker", -6300, 1550, F0, 0, [(-5700, 1550)], 40, 10)
    k.npc("Settler", -6600, 1950, F0, 0, [(-5550, 1950)], 70, 6)
    k.npc("Settler", -5700, 1750, F0, 180, [(-6700, 1750)], 60, 9)
    for x in (-6600, -6125, -5650):
        for y in (1350, 2150):
            k.b.point(x, y, h - 80, WARM, 2600, 900, k.f)
            k.box(x, y, h - 60, 80, 80, 8, "GlowLamp", False)


def clear(b):
    gone = 0
    for a in list(b.actors.get_all_level_actors()):
        where = str(a.get_folder_path())
        p = a.get_actor_location()
        # Kerbside planters from lo_gate_districts stood where the new entrances are (market arch, motel door).
        if where == "Core/Street" and "Planter" in a.get_actor_label() + str(getattr(a, "static_mesh_component", None) and a.static_mesh_component.static_mesh) \
                and -7000 <= p.x <= -2750 and abs(abs(p.y) - 820) < 60:
            b.actors.destroy_actor(a)
            gone += 1
            continue
        if not any(where == c or where.startswith(c + "/") for c in CLEAR):
            continue
        old_board = where == "Signs" and -7000 <= p.x <= -2750 and -1000 <= p.y <= -860  # notices on the old shopfronts
        if old_board or any(x0 <= p.x <= x1 and y0 <= p.y <= y1 for x0, x1, y0, y1 in LOTS):
            b.actors.destroy_actor(a)
            gone += 1
    unreal.log("LOBUILD downtown cleared {} actors".format(gone))


def remove_downtown(b):
    """-LORedoDowntown: take away everything this file added, so it can be built again."""
    gone = 0
    for a in list(b.actors.get_all_level_actors()):
        where = str(a.get_folder_path())
        if where == FOLDER or where.startswith(FOLDER + "/") or where == TARGETS or a.get_actor_label().startswith("NPC_Downtown") or a.actor_has_tag(TAG):
            b.actors.destroy_actor(a)
            gone += 1
    unreal.log("LOBUILD downtown removed {} actors".format(gone))


def add_perch_money(b):
    """Black Perch: an ATM beside the personal lockers. Added once (tag LO_PerchAtm)."""
    if any(a.actor_has_tag("LO_PerchAtm") for a in b.actors.get_all_level_actors()):
        return False
    k = Kit(b)
    k.f = "Perch"
    atm = k.money("PerchAtm", 960, -1150, 0, 90)
    atm.set_editor_property("tags", [unreal.Name("PerchAtm"), unreal.Name("LO_PerchAtm")])
    unreal.log("LOBUILD perch atm added")
    return True


def add_perch_casino(b):
    """Black Perch: a roulette table in the station hall, with a croupier. Added once (tag LO_PerchRoulette)."""
    actors = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag("LO_PerchRoulette2") for a in actors):
        return False
    x, y = -1930, 740
    # Version 1 put a hard-hat worker behind the table and the sign board inside the wall: take it out first.
    for a in actors:
        loc = a.get_actor_location()
        old_npc = a.get_actor_label().startswith("NPC_Downtown") and abs(loc.x - (x - 110)) < 60 and abs(loc.y - y) < 160
        if a.actor_has_tag("LO_PerchRoulette") or str(a.get_folder_path()).startswith("Perch/Casino") or old_npc:
            b.actors.destroy_actor(a)
    k = Kit(b)
    k.f = "Perch/Casino"
    size = (1.2, 2.8, 0.8)
    t = b.spawn(unreal.LORouletteTable, x, y, size[2] * 50, 0, TARGETS, "PerchRoulette")
    t.set_actor_scale3d(unreal.Vector(*size))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_RouletteTable"))
    t.set_editor_property("tags", [unreal.Name("PerchRoulette"), unreal.Name("LO_PerchRoulette"), unreal.Name("LO_PerchRoulette2")])
    k.npc("Settler", x - 110, y, 0, 0, [(x - 110, y - 90)], 10, 25)  # the croupier, in plain clothes
    b.box(x - 40, y, 2, 300, 420, 2, "ClothWine", k.f, solid=False)  # rug under the table
    b.point(x, y, 330, (1.0, 0.55, 0.3), 3500, 700, k.f)
    b.box(-2222, y, 300, 6, 440, 100, "Char", k.f, solid=False)  # board on the face of the back wall
    k.sign("ROULETTE", -2216, y, 300, 0, 60, (255, 70, 60))
    unreal.log("LOBUILD perch roulette added")
    return True


def add_perch_blackjack(b):
    """Black Perch: a blackjack table beside the roulette, dealer against the north wall. Added once (tag LO_PerchBlackjack)."""
    if any(a.actor_has_tag("LO_PerchBlackjack") for a in b.actors.get_all_level_actors()):
        return False
    k = Kit(b)
    k.f = "Perch/Casino"
    x, y = -1520, 760
    size = (1.1, 2.1, 0.8)
    t = b.spawn(unreal.LOBlackjackTable, x, y, size[2] * 50, -90, TARGETS, "PerchBlackjack")
    t.set_actor_scale3d(unreal.Vector(*size))
    t.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_BlackjackTable"))
    t.set_editor_property("tags", [unreal.Name("PerchBlackjack"), unreal.Name("LO_PerchBlackjack")])
    t.get_editor_property("sign").set_text("")
    k.npc("Settler", x, y + 95, 0, -90, [(x + 80, y + 95)], 10, 30)  # the dealer
    b.box(x, y - 30, 2, 360, 300, 2, "ClothWine", k.f, solid=False)
    b.point(x, y, 330, (1.0, 0.6, 0.35), 3200, 650, k.f)
    b.box(x, 977, 300, 420, 6, 100, "Char", k.f, solid=False)
    k.sign("BLACKJACK", x, 972, 300, -90, 56, (90, 255, 140))
    unreal.log("LOBUILD perch blackjack added")
    return True


def add_perch_barter(b):
    """Black Perch: the barter door on the outside of the station hall's south wall. Added once (tag LO_PerchBarter)."""
    if any(a.actor_has_tag("LO_PerchBarter") for a in b.actors.get_all_level_actors()):
        return False
    f = "Perch/Barter"
    x, y = -2000, -1036
    size = (0.3, 1.4, 2.4)
    d = b.spawn(unreal.LOBarterDoor, x, y, size[2] * 50, -90, TARGETS, "PerchBarter")
    d.set_actor_scale3d(unreal.Vector(*size))
    d.set_editor_property("art_mesh", unreal.EditorAssetLibrary.load_asset("/Game/LastOut/Meshes/SM_LO_BarterDoor"))
    d.set_editor_property("tags", [unreal.Name("PerchBarter"), unreal.Name("LO_PerchBarter")])
    b.box(x, y - 4, 262, 180, 60, 8, "Rust", f, solid=False)  # little awning over the slot
    b.point(x, y - 80, 250, (1.0, 0.5, 0.2), 1800, 450, f)
    for i, (px, py) in enumerate(((-2150, -1090), (-2190, -1130), (-1860, -1080))):
        b.prop("SM_LO_Crate" if i < 2 else "SM_LO_Barrel", px, py, 0, i * 23, f)
    unreal.log("LOBUILD perch barter door added")
    return True


def add_downtown(b):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        if "-loredodowntown" not in unreal.SystemLibrary.get_command_line().lower():
            return False
        remove_downtown(b)
    clear(b)
    k = Kit(b)
    motel(k)
    for i, (x0, x1, name, mat, kind) in enumerate(SHOPS):
        shop(k, x0, x1, name, mat, kind, i)
    apartments(k)
    offices(k)
    market(k)
    # Street ATM outside the jeweller, and the city's name in big letters on the shop-row roofs, facing the main street.
    k.money("StreetAtm", -5390, -886, 0, 90)
    roof_top = F0 + 2 * FH
    k.box(-4140, -1000, roof_top + 150, 2400, 14, 220, "Char", False)
    for x in (-5200, -4140, -3080):
        k.box(x, -1000, roof_top + 40, 16, 16, 100, "Steel", False)
    k.sign("ASHFORD REACH", -4140, -990, roof_top + 90, 90, 170, (255, 205, 120))
    b.box(0, 0, -3200, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    unreal.log("LOBUILD downtown built")
    return True
