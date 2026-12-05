"""LAST OUT: the menu backdrop and the playable opening. Both are local maps without a server profile.

Opening, west to east: holding yard, rotten back wall at x = 1000, a ledge path, the cable car at x = 2500.
"""
import unreal


def make_front_end(base):
    class FrontEndBuilder(base):
        def build(self):
            """A cold ridge with one warm window line, seen from a fixed camera."""
            self.sky()
            self.box(0, 0, -50, 9000, 7000, 100, "Ruin", "Ground")
            for i, (x, y, h) in enumerate(((1800, -1500, 520), (2300, -500, 700), (2100, 600, 460), (2700, 1500, 820), (3300, 300, 1100))):
                self.box(x, y, h / 2, 520, 620, h, "Char" if i % 2 else "Ruin", "Skyline")
                for level in range(140, h - 80, 190):
                    if (level + i * 70) % 3:
                        self.box(x - 263, y + ((level * 7) % 360) - 180, level, 6, 80, 90, "GlowWarm", "Skyline", solid=False)
            self.box(1500, 1150, 600, 60, 60, 1200, "Steel", "Mast")
            self.box(1500, 1150, 1190, 60, 60, 60, "GlowEmber", "Mast", shape="Sphere", solid=False)
            self.point(1500, 1150, 1230, (1.0, 0.2, 0.05), 12000, 2200, "Mast")
            self.point(900, -300, 260, (1.0, 0.65, 0.35), 9000, 2200, "Front", True)
            self.wreck(700, 650, 35, True)
            for x, y, yaw, name, scale in ((1000, -900, 20, "SM_LO_PineA", 1), (1250, -1200, 80, "SM_LO_PineB", 1.2), (900, 1500, 10, "SM_LO_PineA", 1.1), (760, -620, 40, "SM_LO_RockA", 1.3),
                                           (500, 480, 0, "SM_LO_Barrel", 1), (520, -330, 0, "SM_LO_Crate", 1), (560, -230, 25, "SM_LO_Crate", 1)):
                self.prop(name, x, y, 0, yaw, "Front", scale=scale)
            self.prop("SM_LO_Lamp", 1050, -100, 0, 180, "Front")
            self.point(940, -100, 430, (1.0, 0.72, 0.4), 9000, 1500, "Front", True)
            self.point(-160, -260, 260, (1.0, 0.8, 0.62), 5000, 900, "Front", True)  # on the player
            self.point(120, 420, 260, (0.35, 0.5, 1.0), 4000, 800, "Front")  # cold rim from behind
            self.dress(-1500, 4500, -3500, 3500, 600, 20)
            cam = self.spawn(unreal.CameraActor, -500, 100, 210, 6, "Camera", "MenuCamera", pitch=4)
            cam.set_editor_property("tags", ["MenuCamera"])
            cam.camera_component.set_editor_property("constrain_aspect_ratio", False)

    return FrontEndBuilder


def make_opening(base):
    class OpeningBuilder(base):
        def point_at(self, step, label, x, y, z, yaw, scale, mat, words="", hits=1):
            a = self.spawn(unreal.LOOpeningPoint, x, y, z, yaw, "Steps", label)
            a.set_editor_property("step", step)
            a.set_editor_property("hits", hits)
            a.set_actor_scale3d(unreal.Vector(*scale))
            a.get_editor_property("mesh").set_material(0, self.m[mat])
            a.get_editor_property("sign").set_text(words)
            return a

        def build(self):
            self.sky()
            f = "Yard"
            s = unreal.LOOpeningStep
            self.box(0, 0, -50, 2100, 1500, 100, "Concrete", f)
            for y in (-740, 740):
                self.box(0, y, 260, 2100, 30, 520, "Ruin", f)
            self.box(-1030, 0, 260, 30, 1500, 520, "Ruin", f)
            # Back wall with one rotten panel
            for y in (-440, 440):
                self.box(1000, y, 260, 40, 620, 520, "Ruin", f)
            self.box(1000, 0, 420, 40, 260, 200, "Ruin", f)
            self.point_at(s.BREAK_WALL, "Step_Wall", 1000, 0, 160, 180, (0.3, 2.5, 3.2), "Rust", hits=3)
            # Barred gate the guards are behind
            for y in range(-660, -300, 45):
                self.box(-1005, y, 160, 14, 14, 320, "Steel", f, shape="Cylinder")
            self.point(-940, -480, 220, (0.3, 0.5, 1.0), 9000, 900, f)
            self.text("HOLDING YARD 9", -1010, 250, 400, 0, 70, (200, 190, 170))

            self.point_at(s.INTAKE_TAG, "Step_Desk", -560, 520, 50, -90, (2.0, 0.9, 1.0), "Steel", "INTAKE")
            self.point_at(s.INK_MARK, "Step_Ink", -50, -560, 40, 90, (1.8, 0.8, 0.8), "Rust", "INK")
            self.point_at(s.PRY_BAR, "Step_Crate", 480, 520, 45, -90, (1.1, 0.8, 0.9), "FreightOchre", "TOOLS")
            for x, y in ((-300, 330), (250, -300), (650, -520)):
                self.box(x, y, 30, 200, 60, 14, "Char", f, yaw=x % 40)
                self.box(x, y, 15, 24, 50, 30, "Steel", f, yaw=x % 40)
            for x in (-600, 300):
                self.box(x, 700, 400, 60, 30, 30, "GlowWarm", f, solid=False)
                self.point(x, 640, 380, (1.0, 0.7, 0.4), 6000, 1200, f, True)

            # Ledge path to the cable car
            p = "Path"
            self.box(1800, 0, -50, 1600, 500, 100, "Ruin", p)
            for y in (-240, 240):
                self.box(1800, y, 40, 1560, 14, 80, "Rust", p)
            self.box(2560, 0, 60, 20, 500, 120, "Rust", p)
            for y in (-500, 500):  # ground beside the path
                self.box(1800, y, -50, 1600, 500, 100, "Ruin", p)
            self.point_at(s.CABLE_CAR, "Step_Car", 2430, 0, 130, 180, (1.5, 2.0, 1.9), "Char", "BLACK PERCH")
            self.prop("SM_LO_Gondola", 2430, 0, 12, 0, p, scale=1.3, solid=False)
            self.box(2430, 0, 420, 20, 20, 340, "Char", p)
            self.box(2900, 0, 600, 3000, 14, 14, "Char", p, pitch=8, solid=False)
            self.point(2250, 0, 330, (1.0, 0.65, 0.35), 8000, 1200, p, True)
            for x, y, yaw, name in ((-900, 640, 0, "SM_LO_Crate"), (-880, -640, 20, "SM_LO_Barrel"), (-820, -660, 70, "SM_LO_Barrel"), (850, 600, 40, "SM_LO_Rubble"), (820, -250, 0, "SM_LO_Rubble"),
                                    (900, 330, 80, "SM_LO_Rubble"), (-200, 640, 0, "SM_LO_Locker"), (700, 650, 0, "SM_LO_Pallet"), (1500, -180, 10, "SM_LO_Rubble"), (1900, 190, 50, "SM_LO_Barrier")):
                self.prop(name, x, y, 50 if name == "SM_LO_Locker" else 0, yaw if name != "SM_LO_Locker" else -90, "Yard", solid=name != "SM_LO_Rubble")
            self.box(-1012, 250, 400, 10, 700, 120, "Char", f, solid=False)
            self.dress(-1040, 2600, -750, 750, 0, 0)
            self.spawn(unreal.PlayerStart, -850, 0, 110, 0, "Start")

    return OpeningBuilder
