"""LAST OUT: the Outskirts map, and the security devices added to Raven's Gate.

Outskirts, west to east along one road: Lowfield (tier 1, quiet), Brickyards (tier 2), the Ridge (tier 3).
Plot posts face the road. A building covers 1200 x 1000 behind its post, centred 900 back.
"""
import unreal

SECURITY_TAG = "LO_Security1"
# name, zone, tier, x from, x to
TIERS = [("LF", "Lowfield", 1, -9000, -3000), ("BY", "Brickyards", 2, -3000, 3000), ("RG", "Ridge", 3, 3000, 9000)]


def make_builder(base):
    class OutskirtsBuilder(base):
        def build(self):
            self.sky()
            g = "Ground"
            self.box(0, 0, -50, 18400, 9000, 100, "Ruin", g)
            self.box(0, 0, 1, 18000, 900, 4, "Asphalt", g)
            for x in range(-8800, 8900, 700):
                self.box(x, 0, 4, 260, 14, 2, "Paint", g, solid=False)
            for y in (-4500, 4500):
                self.box(0, y, 250, 18400, 60, 500, "Ruin", g)
            for x in (-9200, 9200):
                self.box(x, 0, 250, 60, 9000, 500, "Ruin", g)

            for short, zone, tier, x0, x1 in TIERS:
                v = self.spawn(unreal.LOZoneVolume, (x0 + x1) / 2, 0, 1000, 0, "Gameplay/Zones", "Zone_" + zone)
                v.set_editor_property("zone_id", zone)
                v.get_editor_property("box").set_box_extent(unreal.Vector((x1 - x0) / 2, 4500, 3000))
                number = 1
                for side in (-1, 1):
                    for i in range(3):
                        x = x0 + 1400 + i * 1700
                        p = self.spawn(self.c["BP_Plot"], x, side * 1150, 50, -90 * side, "Gameplay/Plots", "Plot_{}{}".format(short, number))
                        p.set_editor_property("plot_id", "{}{}".format(short, number))
                        p.set_editor_property("tier", tier)
                        self.box(x, side * 2050, 1, 1500, 1300, 3, "Concrete", "Plots", solid=False)
                        number += 1
                # Motor pool beside the road, bay open towards it
                mx = x0 + 500
                self.box(mx, -1250, 130, 500, 60, 260, "FreightOchre", "Motor")
                self.box(mx, -1080, 280, 560, 400, 16, "Rust", "Motor", roll=-5)
                self.spawn(self.c["BP_MotorPool"], mx, -1000, 50, 90, "Gameplay", "MotorPool_" + zone)
                self.text("MOTOR POOL", mx, -1210, 210, 90, 44, (255, 200, 120))
                for x in range(int(x0) + 300, int(x1), 1500):
                    self.street_light(x, 600, tier == 1)

            # Gates between the tiers
            for x, words, color in ((-3000, "BRICKYARDS  CONTESTED", (255, 150, 70)), (3000, "THE RIDGE  HARD GROUND", (255, 90, 60))):
                for side in (-1, 1):
                    self.box(x, side * 700, 260, 120, 120, 520, "Concrete", "Gates")
                self.box(x, 0, 540, 120, 1520, 60, "Rust", "Gates")
                self.text(words, x - 70, 0, 540, 180, 62, color)

            # Arrival yard in Lowfield
            self.box(-8700, 900, 130, 60, 900, 260, "Plaster", "Arrival")
            self.text("LOWFIELD", -8660, 900, 220, 0, 80, (200, 230, 190))
            self.spawn(self.c["BP_TravelTerminal"], -8600, 150, 50, 0, "Gameplay", "TravelTerminal")
            self.spawn(self.c["BP_Locker"], -8600, 700, 50, 0, "Gameplay", "Locker")
            self.point(-8500, 200, 380, (1.0, 0.75, 0.45), 7000, 1400, "Arrival")
            for i in range(8):
                s = self.spawn(unreal.PlayerStart, -8200 + (i // 4) * 250, -300 + (i % 4) * 200, 110, 0, "Gameplay/Starts")
                s.set_editor_property("player_start_tag", "Settler")

            # Places to hold
            for name, words, x, y, income in (("Kiln", "The Kiln", 0, 3500, 120), ("Quarry", "The Quarry", 5200, -3600, 200), ("Relay", "Relay Hill", 7600, 3600, 240)):
                t = self.spawn(self.c["BP_Territory"], x, y, 200, -90 if y > 0 else 90, "Gameplay/Territory", "Territory_" + name)
                t.set_editor_property("territory_id", name)
                t.set_editor_property("display_name", words)
                t.set_editor_property("income_per_hour", income)
                for dx, dy, yaw in ((-450, 150, 10), (450, 150, -15), (0, 450, 80)):
                    self.box(x + dx, y + (dy if y > 0 else -dy), 90, 320, 60, 180, "Ruin", "Territory", yaw=yaw)
                self.point(x, y, 420, (1.0, 0.5, 0.2), 5000, 1200, "Territory")
            for x, h in ((-250, 900), (250, 760)):
                self.box(x, 4050, h / 2, 220, 220, h, "Rust", "Territory/Kiln", shape="Cylinder")

            # Dead drop: secures hot goods without leaving
            for x, y, yaw in ((-1500, -3600, 90), (8600, -3000, 180)):
                if yaw == 90:
                    self.box(x, y - 260, 110, 420, 40, 220, "Ruin", "DeadDrop")
                else:
                    self.box(x + 260, y, 110, 40, 420, 220, "Ruin", "DeadDrop")
                self.spawn(self.c["BP_Stash"], x, y, 50, yaw, "Gameplay", "DeadDrop")

            for x, y, yaw, burning in ((1500, 520, 20, True), (4300, -560, 75, False), (6900, 500, -30, True)):
                self.wreck(x, y, yaw, burning)
            for short, zone, tier, x0, x1 in TIERS:
                for side in (-1, 1):
                    for i in range(3):
                        x = x0 + 1400 + i * 1700
                        # Back fence and clutter behind each plot, clear of the building
                        for k in range(5):
                            self.prop("SM_LO_Fence", x - 600 + k * 300, side * 2760, 0, 0, "Plots")
                        self.prop("SM_LO_Barrel", x + 690, side * 1500, 0, 0, "Plots", paint=("FreightTeal", "Rust", "Char")[tier - 1])
                        self.prop("SM_LO_Tires" if i % 2 else "SM_LO_Crate", x + 700, side * 1600, 0, i * 25, "Plots")
            for x, y, yaw, name, scale in ((-8900, -3600, 0, "SM_LO_PineA", 1), (-7600, 3700, 40, "SM_LO_PineB", 1.3), (-5200, -3900, 80, "SM_LO_PineA", 0.9), (-4000, 3800, 10, "SM_LO_PineA", 1.1),
                                           (-6500, 3300, 70, "SM_LO_RockA", 2.2), (2200, 3700, 20, "SM_LO_RockA", 2.0), (3900, 3900, 50, "SM_LO_DeadTree", 1.2), (5900, 3300, 0, "SM_LO_RockC", 2.6),
                                           (8600, 2300, 30, "SM_LO_RockA", 3.0), (4200, -3800, 0, "SM_LO_RockC", 2.2), (6400, -3300, 120, "SM_LO_RockA", 2.6), (2300, -3900, 0, "SM_LO_DeadTree", 1.1)):
                self.prop(name, x, y, -15, yaw, "Nature", scale=scale)
            for x, y, mat in ((-900, 3900, "Rust"), (1100, 3950, "FreightOchre")):
                self.container(x, y, mat)
            for x, y in ((4700, -3300), (5700, -3900), (7100, 3300), (8000, 3950)):
                self.prop("SM_LO_Sandbags", x, y, 0, x % 180, "Territory")
            self.dress(-9200, 9200, -4500, 4500, 1400, 60)

    return OutskirtsBuilder


def add_security(b):
    """Panels, cameras and the fence in Raven's Gate. Returns False when they are already there."""
    if any(a.actor_has_tag(SECURITY_TAG) for a in b.actors.get_all_level_actors()):
        return False
    for label, cls, x, y, z, yaw in (
            ("AlarmPanel_Freight", "BP_AlarmPanel", 300, 1500, 60, -90), ("AlarmPanel_Fuel", "BP_AlarmPanel", 3300, -1190, 60, -90),
            ("Camera_Freight", "BP_SecurityCamera", 1650, 1300, 420, 0), ("Camera_Fuel", "BP_SecurityCamera", 1500, -2050, 420, 0),
            ("Fence", "BP_Fence", 9000, 2850, 50, 180)):
        a = b.spawn(b.c[cls], x, y, z, yaw, "Gameplay/Security", label)
        a.set_editor_property("tags", [SECURITY_TAG])
    return True
