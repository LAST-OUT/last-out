"""LAST OUT: Raven's Gate seafront (hotels, coast road, beach, pier, marina, open sea), city skyline and mountains.

Added once on top of the finished maps. Everything is our own layout and our own models.
West of x = -7000: pavement, hotels, coast road, promenade, beach, then the sea.
"""
import math
import random
import unreal

from lo_materials import EAL, F1, F3, MEL, ROOT, create, custom, link, log, node
from lo_model import Model, wanted
import lo_city
import lo_real

TAG = "LO_Bay1"
SHORE = -10300  # the furthest a player can wade
WATER = -95

WAVES = """
float2 p = P.xy * 0.01;
float t = T;
float2 g = 0;
float2 dirs[5] = { float2(0.94, 0.34), float2(0.8, -0.6), float2(0.99, -0.12), float2(0.45, 0.89), float2(0.2, -0.98) };
float far = saturate(1.0 - length(P - C) / 60000.0);
for (int i = 0; i < 5; ++i)
{
    float f = 0.28 * pow(1.85, i);
    g += dirs[i] * cos(dot(p, dirs[i]) * f + t * sqrt(f) * 1.6 + sin(dot(p, dirs[(i + 2) % 5]) * f * 0.37)) * 0.055;
}
return normalize(float3(-g * (0.25 + 0.75 * far), 1.0));
"""
SEA = """
float shallow = saturate((P.x - Shore + 3800.0) / 3800.0);
float3 c = lerp(float3(0.004, 0.045, 0.075), float3(0.03, 0.26, 0.27), shallow * shallow);
float swash = P.x - Shore - 560.0 + sin(P.y * 0.004 + T * 0.35) * 70.0 + sin(P.y * 0.013 - T * 0.6) * 30.0;
float foam = smoothstep(-60.0, 10.0, swash + sin(T * 0.5) * 60.0) * 0.7;
foam = max(foam, smoothstep(0.93, 1.0, sin(swash * 0.012 + T * 0.45)) * shallow * 0.2 * saturate(0.5 + 0.5 * sin(P.y * 0.006 + P.x * 0.002)));
return lerp(c, float3(0.75, 0.82, 0.82), foam);
"""


def water_material():
    mat, new = create("M_LO_Sea", "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    pos = node(mat, unreal.MaterialExpressionWorldPosition, -900, 0)
    time = node(mat, unreal.MaterialExpressionTime, -900, 200)
    eye = node(mat, unreal.MaterialExpressionCameraPositionWS, -900, 300)
    shore = node(mat, unreal.MaterialExpressionScalarParameter, -900, 400, parameter_name="Shore", default_value=float(SHORE))
    base = custom(mat, SEA, F3, {"P": pos, "T": time, "Shore": shore}, -400, 0)
    normal = custom(mat, WAVES, F3, {"P": pos, "T": time, "C": eye}, -400, 250)
    rough = node(mat, unreal.MaterialExpressionConstant, -400, 450, r=0.09)
    mat.set_editor_property("tangent_space_normal", False)
    p = unreal.MaterialProperty
    for out, prop in ((base, p.MP_BASE_COLOR), (rough, p.MP_ROUGHNESS), (normal, p.MP_NORMAL)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("sea output failed")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material M_LO_Sea")
    return mat


# ---------------------------------------------------------------- Models

def hotel(floors, wall, accent, seed):
    """1150 wide on Y, 620 deep, front on +X. Pivot on the ground in the middle."""
    m, rng = Model(), random.Random(seed)
    w, d, ground, rise = 1150, 620, 380, 320
    h = ground + floors * rise
    m.box(0, 0, h / 2, d, w, h, wall, bevel=4).box(0, 0, 25, d + 14, w + 14, 50, "Concrete", bevel=2)
    # Glazed ground floor with columns and a canopy
    m.box(d / 2 + 2, 0, 190, 8, w - 120, 280, "GlowShop", bevel=0)
    for i in range(9):
        m.box(d / 2 + 8, -w / 2 + 60 + i * (w - 120) / 8, 190, 12, 8, 284, "Char", bevel=0)
    m.box(d / 2 + 95, 0, 356, 200, w - 40, 22, "White", bevel=4).box(d / 2 + 196, 0, 356, 6, w - 34, 30, accent, bevel=1)
    for i in range(5):
        m.cyl(d / 2 + 180, -w / 2 + 70 + i * (w - 140) / 4, 175, 11, 350, "White", seg=18)
    # Corner fins that run past the roof
    for s in (-1, 1):
        m.box(d / 2 - 10, s * (w / 2 - 12), h / 2 + 40, 90, 46, h + 80, accent, bevel=4)
    bays = 4
    bay = (w - 120) / bays
    for k in range(floors):
        z = ground + k * rise
        m.box(d / 2 + 62, 0, z + 6, 130, w - 90, 18, "White", bevel=3)
        for i in range(bays):
            y = -w / 2 + 60 + bay * (i + 0.5)
            m.box(d / 2 + 2, y, z + 140, 6, bay - 50, 232, "GlowShop" if rng.random() < 0.22 else "ShopGlass", bevel=0)
            for q in (-0.5, 0, 0.5):
                m.box(d / 2 + 5, y + q * (bay - 50), z + 140, 8, 6, 236, "White", bevel=0)
            m.box(d / 2 + 122, y, z + 62, 2.5, bay - 24, 82, "ShopGlass", bevel=0)
            m.box(d / 2 + 122, y, z + 106, 7, bay - 8, 6, "Steel", bevel=1)
            if rng.random() < 0.5:
                m.box(d / 2 + 60, y + rng.uniform(-50, 50), z + 38, 46, 44, 44, rng.choice(("WarmWood", "White", accent)), yaw=rng.uniform(0, 90), bevel=3)
            if rng.random() < 0.35:
                m.box(d / 2 + 60, y - bay * 0.3, z + 240, 110, 50, 5, accent, roll=0, pitch=8, bevel=0)
        for i in range(bays + 1):
            m.box(d / 2 + 62, -w / 2 + 60 + bay * i, z + 150, 124, 12, 290, "White", bevel=1.5)
        for i in (-2, -1, 0, 1, 2):  # back
            m.box(-d / 2 - 2, i * 210, z + 150, 6, 120, 150, "GlowWarm" if rng.random() < 0.12 else "ShopGlass", bevel=0).box(-d / 2 - 5, i * 210, z + 68, 18, 140, 8, "Concrete", bevel=0)
        for s in (-1, 1):
            for x in (-160, 60):
                m.box(x, s * (w / 2 + 2), z + 150, 110, 6, 150, "ShopGlass", bevel=0).box(x, s * (w / 2 + 5), z + 68, 130, 18, 8, "Concrete", bevel=0)
    # Roof terrace
    m.box(0, 0, h + 8, d + 46, w + 46, 22, "White", bevel=4)
    for s in (-1, 1):
        m.box(0, s * (w / 2 + 10), h + 50, d + 30, 10, 70, "White", bevel=2).box(s * (d / 2 + 10), 0, h + 50, 10, w + 30, 70, "White", bevel=2)
    m.box(-120, 160, h + 130, 240, 300, 230, wall, bevel=3).box(-120, 160, h + 250, 270, 330, 14, "White", bevel=2).box(-100, -260, h + 60, 150, 190, 90, "Steel", bevel=3)
    for i in range(5):
        m.cyl(60, -330 + i * 34, h + 66, 14, 110, "Steel", seg=14)
    return m, h, [(0, 0, h / 2, d + 10, w + 10, h)] + [(d / 2 + 180, -w / 2 + 70 + i * (w - 140) / 4, 175, 22, 22, 350) for i in range(5)]


def tower(seed, w, d, h, wall, glass):
    """Distant city block. Cheap: bands of glass between floors."""
    m, rng = Model(), random.Random(seed)
    m.box(0, 0, h / 2, w, d, h, wall, bevel=0)
    n = int(h / 70)
    for k in range(n):
        z = 60 + k * 70
        for s in (-1, 1):
            for i in range(6):
                lit = "GlowShop" if rng.random() < 0.08 else glass
                m.box(s * w / 2, (i - 2.5) * d / 6, z, 4, d / 6 - 12, 46, lit, bevel=0).box((i - 2.5) * w / 6, s * d / 2, z, w / 6 - 12, 4, 46, lit, bevel=0)
    m.box(0, 0, h + 10, w + 12, d + 12, 20, "Concrete", bevel=0).box(w * 0.1, 0, h + 45, w * 0.4, d * 0.4, 60, "Steel", bevel=0).cyl(-w * 0.2, d * 0.2, h + 120, 2, 220, "Steel", seg=6)
    return m


def loft(m, mat, nu, nv, shape):
    """A smooth skin: shape(u, v) gives the point, both 0..1. Front side is u cross v."""
    from lo_body import LISTS, pick, points
    part = unreal.DynamicMesh()
    unreal.GeometryScript_Primitives.append_rectangle_xy(part, m.options(mat), unreal.Transform(), 1, 1, nu, nv)
    moved = [unreal.Vector(*shape(min(1.0, max(0.0, x + 0.5)), min(1.0, max(0.0, y + 0.5)))) for x, y, z in points(part)]
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(part, pick(LISTS.convert_array_to_vector_list(moved), unreal.GeometryScriptVectorList))
    unreal.GeometryScript_MeshEdits.append_mesh(m.mesh, part, unreal.Transform())


def boat_hull(m, length, beam, depth, mat, rail):
    """Pointed bow at +X, waterline at 0."""
    def half(t):
        return beam / 2 * (0.88 + 0.12 * min(1.0, t / 0.4)) * (1 - max(0.0, (t - 0.4) / 0.6) ** 2.4)

    def sheer(t):
        return depth * (0.55 + 0.38 * t * t)

    def skin(side, shrink):
        def shape(t, v):
            w = (v * 2 - 1) * side
            keel = -depth * 0.4 + depth * 0.5 * max(0.0, t - 0.7) ** 2 * 11
            keel = min(keel, sheer(t) - 2)
            y = half(t) * shrink * math.copysign(abs(math.sin(w * math.pi / 2)) ** 0.6, w)
            return ((t - 0.5) * length, y, keel + (sheer(t) - keel) * abs(w) ** 2.4)
        return shape
    loft(m, mat, 26, 18, skin(-1, 1.0))
    loft(m, "White", 26, 18, skin(1, 0.95))
    for s in (-1, 1):
        def tube(t, v, s=s):
            a = -v * math.tau
            return ((t - 0.5) * length, s * half(t) + 5 * math.cos(a), sheer(t) + 4 * math.sin(a))
        loft(m, rail, 26, 8, tube)

    def deck(t, v):
        t = t * 0.94
        return ((t - 0.5) * length, half(t) * 0.94 * (v * 2 - 1), depth * 0.22 + depth * 0.5 * max(0.0, t - 0.55))
    loft(m, "WarmWood", 26, 2, deck)
    m.box(-length / 2, 0, depth * 0.13, 7, beam * 0.87, depth * 0.86, mat, bevel=1.5)


def mountain(name, seed, mats):
    """Ridged heightfield, 200 across and about 100 high."""
    if not wanted(name):
        return
    rng = random.Random(seed)
    peaks = [(rng.uniform(-38, 38), rng.uniform(-38, 38), rng.uniform(26, 50), rng.uniform(34, 62)) for _ in range(6)]
    waves = [(rng.uniform(0, math.tau), f, rng.uniform(0, 9)) for f in (0.09, 0.13, 0.21, 0.33, 0.55, 0.85)]

    def height(x, y):
        edge = max(0.0, 1 - (x * x + y * y) / 9900.0)
        z = 0.0
        for px, py, r, top in peaks:
            q = math.hypot(x - px, y - py) / r
            z = max(z, top * max(0.0, 1 - (q * 0.6) ** 2) / (1 + q * q * 1.1))
        ridge = 0.0
        for i, (a, f, o) in enumerate(waves):
            v = math.sin((x * math.cos(a) + y * math.sin(a)) * f + o + 1.3 * math.sin((y * math.cos(a) - x * math.sin(a)) * f * 0.7 + o))
            ridge += (1 - abs(v)) * 13.0 * 0.6 ** i
        return (z * 1.1 + ridge * (0.3 + z / 75.0)) * min(1.0, edge * 2.2) - 1.0

    m = Model()
    steps = 110
    unreal.GeometryScript_Primitives.append_rectangle_xy(m.mesh, m.options("Cliff"), unreal.Transform(), 200, 200, steps, steps)
    from lo_body import LISTS, pick, points
    out = [unreal.Vector(x, y, height(x, y)) for x, y, z in points(m.mesh)]
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(m.mesh, pick(LISTS.convert_array_to_vector_list(out), unreal.GeometryScriptVectorList))
    unreal.GeometryScript_Normals.recompute_normals(m.mesh, unreal.GeometryScriptCalculateNormalsOptions())
    m.save(name, mats, False, smooth=75.0)


def models(mats):
    water_material()
    for i in range(3):
        mountain("SM_LO_Mountain{}".format("ABC"[i]), 11 + i * 7, mats)
    if wanted("SM_LO_HotelA"):
        for name, floors, wall, accent, seed in (("SM_LO_HotelA", 5, "HotelPink", "FreightTeal", 1), ("SM_LO_HotelB", 7, "HotelCream", "CarBlue", 2), ("SM_LO_HotelC", 4, "HotelMint", "FreightOchre", 3)):
            m, h, solid = hotel(floors, wall, accent, seed)
            m.save(name, mats, solid)
        for name, seed, w, d, h, wall in (("SM_LO_TowerA", 4, 420, 360, 1500, "HotelCream"), ("SM_LO_TowerB", 5, 360, 360, 2300, "Concrete"), ("SM_LO_TowerC", 6, 520, 340, 1050, "HotelPink")):
            tower(seed, w, d, h, wall, "ShopGlass").save(name, mats, False)
    if wanted("SM_LO_Yacht"):
        m = Model()
        boat_hull(m, 1250, 330, 150, "CarWhite", "WarmWood")
        m.prism([(-330, 0), (250, 0), (150, 115), (-300, 115)], 0, 0, 60, 230, "CarWhite").prism([(-260, 0), (120, 0), (40, 90), (-230, 90)], 0, 0, 175, 190, "CarWhite")
        m.prism([(-300, 0), (205, 0), (165, 45), (-290, 45)], 0, 0, 100, 236, "ShopGlass").prism([(-230, 0), (84, 0), (54, 34), (-222, 34)], 0, 0, 205, 196, "ShopGlass")
        m.cyl(-160, 0, 330, 5, 140, "White", seg=10).box(-160, 0, 350, 14, 120, 6, "White").cyl(-160, 0, 410, 22, 16, "White", seg=16).box(-420, 0, 78, 150, 200, 14, "Fabric", bevel=4)
        m.save("SM_LO_Yacht", mats, [(-40, 0, 60, 1150, 300, 170), (-40, 0, 180, 480, 210, 160)])
        for name, paint in (("SM_LO_Speedboat", "CarRed"), ("SM_LO_SpeedboatB", "CarBlue")):
            m = Model()
            boat_hull(m, 560, 190, 84, paint, "White")
            m.prism([(40, 0), (44, 0), (14, 46), (10, 46)], 0, 0, 56, 136, "ShopGlass").box(20, -34, 52, 24, 40, 40, "White", bevel=4).ring(4, -34, 68, 13, 1.6, "Char", axis="x")
            for x in (-60, -150):
                for y in (-40, 40):
                    m.box(x, y, 38, 50, 50, 18, "White", bevel=5).box(x - 24, y, 62, 12, 50, 42, "White", bevel=5)
            m.box(-300, 0, 40, 46, 44, 74, "Char", bevel=8).box(-300, 0, 84, 56, 50, 24, paint, bevel=8)
            m.save(name, mats, [(-10, 0, 30, 520, 180, 80)])
        m = Model()
        boat_hull(m, 760, 210, 96, "HotelCream", "WarmWood")
        m.cyl(40, 0, 560, 7, 1000, "Steel", seg=12, top=4).cyl(-130, 0, 130, 5, 360, "Steel", axis="x", seg=10).box(-130, 0, 146, 330, 24, 22, "CarBlue", bevel=8).prism([(-60, 0), (150, 0), (120, 44), (-50, 44)], 0, 0, 56, 130, "White")
        for a, b, z0, z1 in ((40, 370, 1050, 100), (40, -370, 1050, 100)):
            n = math.hypot(b - a, z1 - z0)
            m.cyl((a + b) / 2, 0, (z0 + z1) / 2, 0.9, n, "Char", seg=5, pitch=-math.degrees(math.atan2(a - b, z0 - z1)))
        m.save("SM_LO_Sailboat", mats, [(-10, 0, 30, 700, 200, 90)])
    if wanted("SM_LO_Tiki"):
        rng = random.Random(4)
        m = Model()  # Beach bar with a thatched roof
        for x in (-170, 170):
            for y in (-210, 210):
                m.cyl(x, y, 140, 11, 280, "PalmBark", seg=12)
        m.box(120, 0, 55, 46, 400, 100, "WarmWood", bevel=2).box(124, 0, 109, 76, 430, 9, "Wood", bevel=2).box(0, -190, 55, 280, 40, 100, "WarmWood", bevel=2).box(0, 190, 55, 280, 40, 100, "WarmWood", bevel=2)
        m.box(-140, 0, 130, 30, 360, 6, "Wood").box(-140, 0, 190, 30, 360, 6, "Wood").box(-158, 0, 130, 8, 380, 250, "WarmWood", bevel=1)
        for i in range(26):
            m.cyl(-140, -165 + i * 13.2, 147 + (i % 2) * 60, 4, 28, rng.choice(("CarRed", "FreightTeal", "FreightOchre", "Green", "ShopGlass")), seg=10, top=1.8)
        m.cyl(0, 0, 330, 300, 150, "Thatch", seg=4, top=20, yaw=45)
        for i in range(560):
            side, t, up = rng.randrange(4), rng.uniform(-1, 1), rng.random()
            r = 300 * 0.707 * (1 - up * 0.92)
            x, y = ((r, t * r), (-r, t * r), (t * r, r), (t * r, -r))[side]
            lo_real.flat_leaf(m, x * 0.98, y * 0.98, 262 + up * 142, rng.uniform(52, 84), 13, (0, 180, 90, 270)[side] + rng.uniform(-16, 16), -rng.uniform(30, 52), "Thatch")
        for i in range(5):
            m.cyl(215, -165 + i * 82, 36, 3, 72, "Steel", seg=8).cyl(215, -165 + i * 82, 74, 19, 7, "CarRed" if i % 2 else "FreightTeal", seg=18).cyl(215, -165 + i * 82, 3, 17, 5, "Steel", seg=14)
        m.save("SM_LO_Tiki", mats, [(120, 0, 57, 76, 430, 114), (0, -190, 57, 280, 44, 114), (0, 190, 57, 280, 44, 114), (-158, 0, 130, 14, 380, 260)])
        for name, cloth in (("SM_LO_ParasolA", "ClothRed"), ("SM_LO_ParasolB", "ClothTeal"), ("SM_LO_ParasolC", "ClothOchre")):
            m = Model()
            m.cyl(0, 0, 115, 2.6, 230, "WarmWood", seg=10)
            for a, b in ((0, "ClothWhite"), (30, cloth)):  # two six-sided cones make the stripes
                m.cyl(0, 0, 212, 124, 44, b, seg=6, top=2, yaw=a)
            m.ball(0, 0, 234, 5, cloth)
            for s in (-1, 1):
                m.box(0, s * 78, 30, 130, 56, 6, "WarmWood", bevel=1.5).box(-6, s * 78, 36, 116, 52, 7, "ClothWhite", bevel=3).box(-84, s * 78, 52, 62, 54, 7, "ClothWhite", pitch=-42, bevel=3)
                for x in (-52, 52):
                    for y in (-22, 22):
                        m.box(x, s * 78 + y, 14, 5, 5, 28, "WarmWood", bevel=0)
            m.box(40, 78, 41, 60, 48, 3, cloth, yaw=4, bevel=1)
            m.save(name, mats, [(-10, -78, 20, 140, 56, 40), (-10, 78, 20, 140, 56, 40)])
        m = Model()  # Lifeguard tower
        for x in (-80, 80):
            for y in (-80, 80):
                m.box(x * 1.12, y * 1.12, 90, 14, 14, 190, "White", roll=-4 * (1 if y > 0 else -1), pitch=-4 * (1 if x > 0 else -1), bevel=1.5)
        m.box(20, 0, 184, 270, 230, 12, "WarmWood").box(-25, 0, 285, 150, 190, 190, "CarRed", bevel=3).box(52, 0, 296, 5, 150, 90, "ShopGlass", bevel=0).box(-10, 0, 390, 230, 250, 14, "White", pitch=5, bevel=3)
        m.box(140, 0, 226, 6, 226, 8, "White").box(140, 0, 258, 6, 226, 8, "White")
        for y in (-110, 110):
            m.box(80, y, 258, 120, 6, 8, "White").box(140, y, 226, 8, 8, 84, "White")
        for i in range(8):
            m.box(160 + i * 26, 0, 170 - i * 23, 30, 80, 7, "WarmWood", pitch=-41 * 0.2)
        m.cyl(-25, 80, 480, 3, 180, "Steel", seg=8).box(-25, 110, 545, 3, 60, 44, "CarRed", bevel=0)
        m.save("SM_LO_Lifeguard", mats, [(0, 0, 92, 200, 200, 184), (-25, 0, 285, 150, 190, 200)])
        m = Model()  # Pier section, 400 long on X, 420 wide, deck at 0
        for i in range(16):
            m.box(-187 + i * 25, 0, -5, 23, 420, 9, "WarmWood", bevel=0.8)
        for y in (-180, 0, 180):
            m.box(0, y, -20, 400, 16, 22, "Wood", bevel=1)
            m.cyl(0, y, -230, 13, 430, "PalmBark", seg=12)
        m.box(0, 0, -44, 18, 420, 24, "Wood", bevel=1.5)
        for s in (-1, 1):
            for x in (-190, -60, 70):
                m.box(x, s * 203, 52, 10, 10, 106, "White", bevel=1.5)
            for z in (38, 70, 104):
                m.box(0, s * 203, z, 400, 6, 8, "White", bevel=1)
        m.save("SM_LO_Pier", mats, [(0, 0, -8, 400, 420, 16), (0, -203, 55, 400, 12, 110), (0, 203, 55, 400, 12, 110)])
        m = Model()  # Power pole and its wires to the next one, 900 along +X
        m.cyl(0, 0, 390, 15, 800, "PalmBark", seg=12, top=10).box(0, 0, 740, 12, 220, 14, "Wood", bevel=1).box(0, 0, 670, 12, 150, 12, "Wood", bevel=1).cyl(16, 34, 600, 22, 70, "Steel", seg=14)
        for wy, wz in ((-100, 762), (0, 800), (100, 762), (-66, 690), (66, 690)):
            m.cyl(0, wy, wz - 6, 5, 14, "White", seg=8)
            for k in range(10):
                z0, z1 = (wz - 60 * (1 - (2 * t - 1) ** 2) for t in (k / 10.0, (k + 1) / 10.0))
                m.box(k * 90 + 45, wy, (z0 + z1) / 2, math.hypot(90, z1 - z0) + 1, 1.6, 1.6, "Char", pitch=math.degrees(math.atan2(z1 - z0, 90)), bevel=0)
        m.save("SM_LO_PowerPole", mats, [(0, 0, 390, 30, 30, 800)])
        m = Model()  # Billboard, face on +X
        for wy in (-220, 220):
            m.cyl(-20, wy, 330, 14, 660, "Steel", seg=12)
        m.box(0, 0, 760, 24, 900, 400, "Char", bevel=2).box(13, 0, 760, 3, 876, 376, "HotelCream", bevel=0).box(14, 0, 600, 4, 876, 60, "FreightTeal", bevel=0).box(50, 0, 545, 90, 900, 5, "Steel", bevel=0)
        for wy in (-300, 0, 300):
            m.box(70, wy, 548, 4, 4, 4, "Steel", bevel=0).box(84, wy, 560, 24, 60, 14, "Char", pitch=40).box(80, wy, 569, 12, 50, 3, "GlowWarm", pitch=40, bevel=0)
        m.save("SM_LO_Billboard", mats, [(-20, -220, 330, 30, 30, 660), (-20, 220, 330, 30, 30, 660), (0, 0, 760, 24, 900, 400)])
        m = Model()  # Petrol station: forecourt canopy, four pumps and a shop. Front on +X
        m.box(0, 0, 4, 760, 880, 8, "Concrete", bevel=0).box(0, 0, 495, 660, 880, 60, "White", bevel=4).box(0, 0, 486, 668, 888, 22, "CarRed", bevel=1)
        for x in (-170, 170):
            for wy in (-250, 250):
                m.box(x, wy, 235, 34, 34, 470, "White", bevel=3).box(x, wy, 460, 100, 60, 6, "GlowShop", bevel=0)
        for wy in (-250, 250):
            m.box(0, wy, 14, 560, 130, 22, "Pavement", bevel=3)
            for x in (-70, 70):
                m.box(x, wy, 105, 62, 92, 160, "CarRed", bevel=5).box(x, wy, 198, 70, 100, 26, "White", bevel=4)
                for s in (-1, 1):
                    m.box(x, wy + s * 47, 150, 46, 3, 34, "GlowBlue", bevel=0).box(x, wy + s * 47, 92, 48, 3, 60, "White", bevel=0)
                    m.box(x + 34, wy + s * 24, 118, 8, 10, 34, "Char").cyl(x + 42, wy + s * 24, 70, 2, 100, "Char", seg=8)
            m.cyl(130, wy, 70, 20, 90, "FreightTeal", seg=16)
        m.box(-560, 0, 170, 300, 820, 340, "White", bevel=3).box(-560, 0, 350, 330, 850, 34, "CarRed", bevel=3).box(-407, -60, 150, 6, 560, 210, "GlowShop", bevel=0)
        for i in range(7):
            m.box(-402, -340 + i * 93, 150, 8, 8, 214, "Char", bevel=0)
        m.box(-404, 300, 120, 8, 120, 240, "ShopGlass", bevel=0).box(-560, 200, 400, 110, 130, 70, "Steel")
        m.box(-380, -330, 60, 50, 120, 110, "GlowBlue", bevel=3).box(-380, -200, 45, 60, 80, 80, "FreightOchre")
        m.save("SM_LO_Petrol", mats, [(0, 0, 495, 660, 880, 60), (-560, 0, 175, 300, 820, 350)] + [(x, wy, 235, 36, 36, 470) for x in (-170, 170) for wy in (-250, 250)] + [(0, wy, 105, 210, 96, 210) for wy in (-250, 250)])
        m = Model()  # Water tower
        for x in (-210, 210):
            for wy in (-210, 210):
                m.cyl(x, wy, 500, 14, 1000, "Rust", seg=12)
        for z in (330, 660, 985):
            for s in (-1, 1):
                m.box(0, s * 210, z, 420, 12, 16, "Rust", bevel=0).box(s * 210, 0, z, 12, 420, 16, "Rust", bevel=0)
        for s in (-1, 1):
            for z in (165, 495, 825):
                for q in (-1, 1):
                    m.box(0, s * 210, z, 534, 5, 5, "Steel", pitch=q * 38, bevel=0)
        m.cyl(0, 0, 1010, 330, 16, "Steel", seg=32).cyl(0, 0, 1230, 280, 430, "FreightTeal", seg=40).cyl(0, 0, 1510, 290, 130, "Rust", seg=40, top=16).cyl(0, 0, 500, 24, 1000, "Steel", seg=14)
        for z in (1050, 1230, 1410):
            m.ring(0, 0, z, 281, 5, "Steel")
        m.ring(0, 0, 1110, 322, 3, "Steel").ring(0, 0, 1065, 322, 2, "Steel")
        for i in range(16):
            m.cyl(322 * math.cos(i * math.tau / 16), 322 * math.sin(i * math.tau / 16), 1064, 2, 92, "Steel", seg=6)
        for i in range(34):
            m.box(246, 0, 30 + i * 30, 3, 36, 3, "Steel", bevel=0)
        for wy in (-20, 20):
            m.box(246, wy, 510, 4, 4, 1010, "Steel", bevel=0)
        m.save("SM_LO_WaterTower", mats, [(x, wy, 500, 30, 30, 1000) for x in (-210, 210) for wy in (-210, 210)] + [(0, 0, 500, 48, 48, 1000)])
        m = Model()  # Seafront lamp, two globes
        m.cyl(0, 0, 12, 17, 24, "Char", seg=14, top=13).cyl(0, 0, 200, 6, 380, "Char", seg=12, top=4).box(0, 0, 382, 6, 120, 6, "Char", bevel=1.5)
        for y in (-56, 56):
            m.ball(0, y, 410, 19, "GlowWarm", steps=14).cyl(0, y, 391, 9, 6, "Char", seg=12)
        m.save("SM_LO_SeaLamp", mats, [(0, 0, 200, 30, 30, 400)])


# ---------------------------------------------------------------- Maps

def backdrop(b):
    """Real mountains in place of the stretched rocks, on any map."""
    swapped = 0
    for a in list(b.actors.get_all_level_actors()):
        if isinstance(a, unreal.LOScatter) and a.get_editor_property("mesh") and a.get_editor_property("mesh").get_name() == "SM_LO_RockC" and str(a.get_folder_path()) == "Backdrop":
            items = [t.copy() for t in a.get_editor_property("items")]
            b.actors.destroy_actor(a)
            for k in range(3):
                found = [(t.translation.x, t.translation.y, -80, t.rotation.rotator().yaw, t.scale3d.x * 1.25) for t in items[k::3]]
                b.scatter("SM_LO_Mountain" + "ABC"[k], found, "Cliff", 0, "Backdrop")
                swapped += len(found)
    log("mountains {}".format(swapped))


def blocker(b, x, y, sx, sy):
    a = b.box(x, y, 400, sx, sy, 1000, "Concrete", "Bay/Blockers")
    a.static_mesh_component.set_visibility(False)
    a.static_mesh_component.set_cast_shadow(False)
    a.static_mesh_component.set_collision_profile_name("InvisibleWall")


def add_bay(b):
    """Raven's Gate only. Returns False when it is already there."""
    everything = list(b.actors.get_all_level_actors())
    if any(a.actor_has_tag(TAG) for a in everything):
        return False
    for a in everything:
        if isinstance(a, unreal.StaticMeshActor):
            at, size = a.get_actor_location(), a.get_actor_scale3d()
            # The old west wall, the fences' backdrop ground
            if (abs(at.x + 7000) < 1 and size.y > 89 and size.x < 1) or (str(a.get_folder_path()) == "Backdrop" and max(size.x, size.y) > 300):
                b.actors.destroy_actor(a)
        elif isinstance(a, unreal.LOScatter) and str(a.get_folder_path()) == "Backdrop":
            items = a.get_editor_property("items")
            big = a.get_editor_property("mesh").get_name() == "SM_LO_RockC"
            keep = [t for t in items if t.translation.x > (-13000 if big and abs(t.translation.y) > 14000 else -9200 if abs(t.translation.y) > 4700 else -6900)]
            a.set_editor_property("items", keep)
    backdrop(b)
    g, f = "Bay/Ground", "Bay"
    far = 60000
    for y in (-4500 - far / 2, 4500 + far / 2):
        b.box((-9300 + 10000 + far) / 2, y, -50, 19300 + far, far, 100, "Ruin", "Backdrop")
    b.box(10000 + far / 2, 0, -50, far, 9000, 100, "Ruin", "Backdrop")
    b.box(-8150, 0, -50, 2300, 9000, 100, "Ruin", g).tags = [TAG]
    # Beach: down from x = -9250 to well under the sea
    run, drop = 2600.0, 330.0
    pitch = math.degrees(math.atan2(drop, run))
    b.box(-9250 - run / 2, 0, -drop / 2 - 50, math.hypot(run, drop) + 8, 60000, 100, "Beach", g, pitch=pitch)
    b.box(-9080, 0, 2, 460, 9000, 8, "Beach", g)
    sea = b.box(-9600 - 75000, 0, WATER - 5, 150000, 300000, 10, "ShopGlass", "Bay/Sea", solid=False)
    sea.static_mesh_component.set_material(0, water_material())
    sea.static_mesh_component.set_cast_shadow(False)
    # Coast road, pavements and the promenade
    b.box(-8150, 0, 2, 620, 8900, 6, "Asphalt", g)
    b.box(-7180, 0, 1.5, 1330, 900, 5, "Asphalt", g)
    for y in range(-4200, 4300, 600):
        if abs(y) > 500:
            b.box(-8150, y, 6, 14, 240, 2, "Paint", g, solid=False)
    for s in (-1, 1):
        b.box(-7730, s * 2475, 5, 220, 4050, 12, "Pavement", g)
    b.box(-8680, 0, 6, 420, 8960, 14, "Pavement", g)
    for y0, y1 in ((-4480, -3250), (-2950, -1760), (-1240, -150), (150, 1250), (1550, 2750), (3050, 4480)):
        b.box(-8885, (y0 + y1) / 2, 32, 34, y1 - y0, 52, "White", g)  # low sea wall with gaps to the beach
    # Edges
    for s in (-1, 1):
        b.box(-8150, s * 4500, 250, 2300, 60, 500, "HotelCream", "Bay/Edges")
        for i in range(5):
            b.prop("SM_LO_RockA", -9420 - i * 240, s * (4560 + (i % 2) * 60), -70 - i * 26, i * 71, "Bay/Edges", scale=2.6)
        blocker(b, -8700, s * 4480, 3400, 40)
    blocker(b, SHORE, -3000, 40, 3000 + 60)
    blocker(b, SHORE, 1620, 40, 5760)
    # Hotels, three each side of the main road
    for i, (y, name) in enumerate(((-3750, "SM_LO_HotelC"), (-2480, "SM_LO_HotelB"), (-1210, "SM_LO_HotelA"), (1210, "SM_LO_HotelB"), (2480, "SM_LO_HotelA"), (3750, "SM_LO_HotelC"))):
        b.prop(name, -7310, y, 0, 180, "Bay/Hotels")
        b.point(-7780, y, 300, (1.0, 0.76, 0.48), 5000, 1000, "Bay/Hotels")
    for y, words, color in ((-2480, "THE CORMORANT", (255, 170, 190)), (1210, "SALTGLASS HOTEL", (130, 235, 255)), (-1210, "HOTEL VESPER", (255, 210, 130))):
        b.text(words, -7860, y, 385, 180, 62, color, "Bay/Hotels")
    b.text("RAVEN'S BAY", -8590, -330, 250, 0, 80, (130, 235, 255), "Bay")
    for y in (-620, -40):
        b.box(-8600, y, 140, 14, 14, 280, "Steel", "Bay")
    # Palms, lamps, benches, planters along the front
    for i, y in enumerate(range(-4200, 4300, 420)):
        if abs(y) > 260:
            b.prop("SM_LO_PalmA" if i % 2 else "SM_LO_PalmB", -8555, y, 6, i * 67, "Bay/Front", scale=0.95 + (i % 4) * 0.07)
        if abs(y) > 600:
            b.prop("SM_LO_PalmB", -7700, y + 200, 6, i * 43, "Bay/Front", scale=0.85)
        if i % 2:
            b.prop("SM_LO_SeaLamp", -8800, y + 120, 10, 0, "Bay/Front")
            b.point(-8800, y + 120, 400, (1.0, 0.78, 0.5), 3000, 900, "Bay/Front")
        else:
            b.prop("SM_LO_Bench", -8760, y + 120, 10, 180, "Bay/Front")
    for y, yaw, name in ((-3300, 90, "SM_LO_CarB"), (-1900, 90, "SM_LO_CarA"), (900, -90, "SM_LO_CarC"), (2000, 90, "SM_LO_CarB"), (3300, -90, "SM_LO_CarA")):
        b.prop(name, -7920 if yaw > 0 else -8370, y, 88, yaw, "Bay/Front")
    for x, y in ((-8660, -2200), (-8660, 2050), (-7740, 1650), (-7740, -900)):
        b.prop("SM_LO_Cafe", x, y, 11, y % 90, "Bay/Front")
    # Beach
    rng = random.Random(17)
    for i in range(26):
        y = -4150 + i * 330
        if abs(y + 1500) > 420:
            for x in (-9330, -9640):
                if rng.random() < 0.72:
                    z = -(-9250 - x) * drop / run
                    b.prop("SM_LO_Parasol" + "ABC"[rng.randrange(3)], x + rng.uniform(-50, 50), y + rng.uniform(-40, 40), z - 4, 180 + rng.uniform(-14, 14), "Bay/Beach", solid=False)
    for y in (-3100, 500, 2900):
        b.prop("SM_LO_Tiki", -9110, y, 4, 0, "Bay/Beach")
        b.point(-9110, y, 240, (1.0, 0.7, 0.4), 3500, 800, "Bay/Beach")
    for y in (-2400, 1700):
        b.prop("SM_LO_Lifeguard", -9520, y, -36, 180, "Bay/Beach")
    for y in (-240, 240):  # volleyball
        b.box(-9450, 1150 + y, 85, 9, 9, 230, "WarmWood", "Bay/Beach")
    for k in range(5):
        b.box(-9450, 1150, 140 + k * 14, 1.5, 470, 1.5, "White", "Bay/Beach", solid=False)
    # Pier with a pavilion at its end
    for i in range(11):
        b.prop("SM_LO_Pier", -9090 - i * 400, -1500, 26, 0, "Bay/Pier")
        if i % 2:
            b.prop("SM_LO_SeaLamp", -9090 - i * 400, -1685, 26, 90, "Bay/Pier")
    ramp_from = -8880
    b.box(ramp_from + 8, -1500, 10, 60, 420, 26, "WarmWood", "Bay/Pier", pitch=-18)
    b.box(-13490, -1500, 18, 800, 1100, 16, "WarmWood", "Bay/Pier")
    for dx in (-360, 0, 360):
        for dy in (-480, 0, 480):
            b.box(-13490 + dx, -1500 + dy, -200, 30, 30, 430, "PalmBark", "Bay/Pier", shape="Cylinder")
    for x, y, sx, sy in ((-13890, -1500, 12, 1100), (-13490, -2046, 800, 12), (-13490, -954, 800, 12), (-13094, -1880, 12, 330), (-13094, -1120, 12, 330)):
        b.box(x, y, 78, sx, sy, 104, "White", "Bay/Pier")
    b.prop("SM_LO_Tiki", -13600, -1500, 26, 0, "Bay/Pier")
    b.point(-13500, -1500, 300, (1.0, 0.72, 0.42), 5000, 1000, "Bay/Pier")
    # Marina: a quay with moored boats, seen from the beach
    for i in range(8):
        b.prop("SM_LO_Pier", -10700 - i * 400, 3300, 10, 0, "Bay/Marina")
    for x, y, yaw, name in ((-11000, 3900, 90, "SM_LO_Yacht"), (-11700, 3850, 90, "SM_LO_Sailboat"), (-12300, 3950, 90, "SM_LO_Yacht"), (-10950, 2850, -90, "SM_LO_Speedboat"), (-11350, 2850, -90, "SM_LO_SpeedboatB"),
                            (-11800, 2780, -90, "SM_LO_Sailboat"), (-12500, 2820, -90, "SM_LO_Speedboat"), (-12400, -350, 35, "SM_LO_Sailboat"), (-15500, 1500, 120, "SM_LO_Yacht"), (-11300, -2300, 200, "SM_LO_SpeedboatB"),
                            (-19000, -3500, 60, "SM_LO_Yacht"), (-17500, 5200, 10, "SM_LO_Sailboat")):
        b.prop(name, x, y, WATER, yaw, "Bay/Marina")
    # City skyline behind the north and south edges
    blocks = {"SM_LO_TowerA": [], "SM_LO_TowerB": [], "SM_LO_TowerC": []}
    for i in range(86):
        s = 1 if i % 2 else -1
        x, y = rng.uniform(-9000, 3500), s * (6200 + rng.random() ** 1.4 * 7500)
        blocks[rng.choice(sorted(blocks))].append((x, y, -10, rng.choice((0, 90, 180, 270)) + rng.uniform(-4, 4), rng.uniform(0.9, 1.9)))
    for name, items in blocks.items():
        b.scatter(name, items, None, 0, "Backdrop")
    # It belongs to the safe district
    v = b.spawn(unreal.LOZoneVolume, -10500, 0, 1000, 0, "Gameplay/Zones", "Zone_Bay")
    v.set_editor_property("zone_id", "LivingCore")
    v.get_editor_property("box").set_box_extent(unreal.Vector(3500, 4500, 3000))
    for kind, x, y, route, speed, pause in (("Settler", -8700, -4000, [(-8700, 4000)], 115, 4), ("Settler", -8620, 3800, [(-8620, -3800)], 105, 5), ("Settler", -8980, -3400, [(-8980, -2700), (-9080, -2600)], 70, 9),
                                            ("Settler", -9000, 250, [(-9000, 820), (-8960, 500)], 60, 12), ("Settler", -9300, -1500, [(-12900, -1500)], 100, 6), ("Guard", -7730, -700, [(-7730, -4200)], 100, 5),
                                            ("Guard", -7730, 700, [(-7730, 4200)], 100, 5), ("Settler", -8730, 1700, [(-8730, -600), (-8600, -900)], 125, 3)):
        onto = 34 if x == -9300 else 14
        a = b.spawn(unreal.LOAmbientNpc, x, y, onto, 0, "People", "NPC_Bay")
        a.set_editor_property("kind", kind)
        a.set_editor_property("route", [unreal.Vector(px - x, py - y, 0) for px, py in route])
        a.set_editor_property("speed", speed)
        a.set_editor_property("pause_seconds", pause)
        a.set_editor_property("time_offset", abs(y) % 60)
    lo_city.mow(b, [(-9300, -7000, -4500, 4500)])
    return True


def add_backdrop(b):
    if any(a.actor_has_tag(TAG) for a in b.actors.get_all_level_actors()):
        return False
    backdrop(b)
    b.box(0, 0, -3000, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [TAG]
    return True


def mark(b, tag):
    b.box(0, 0, -3100, 10, 10, 10, "Concrete", "Backdrop", solid=False).tags = [tag]


def add_bay_finish(b):
    """Second pass on Raven's Gate: paving round the hotels and a clear view of the bay sign."""
    if any(a.actor_has_tag("LO_Bay2") for a in b.actors.get_all_level_actors()):
        return False
    for a in list(b.actors.get_all_level_actors()):
        at = a.get_actor_location()
        if isinstance(a, unreal.StaticMeshActor) and abs(at.x + 8555) < 2 and abs(at.y + 420) < 2:
            b.actors.destroy_actor(a)
        if str(a.get_folder_path()) == "Bay/Sea":
            a.static_mesh_component.set_material(0, water_material())
    for s in (-1, 1):
        b.box(-7310, s * 2475, 3, 620, 4050, 8, "Pavement", "Bay/Ground")
    mark(b, "LO_Bay2")
    return True


def add_bay_walls(b):
    """Third pass: open the pier, close its sides so nobody ends up in deep water."""
    if any(a.actor_has_tag("LO_Bay3") for a in b.actors.get_all_level_actors()):
        return False
    for a in list(b.actors.get_all_level_actors()):
        at = a.get_actor_location()
        if str(a.get_folder_path()) == "Bay/Blockers" and abs(at.x - SHORE) < 2:
            b.actors.destroy_actor(a)
    blocker(b, SHORE, -3107, 40, 2786)
    blocker(b, SHORE, 1607, 40, 5786)
    for y in (-1714, -1286):  # along the pier rails
        blocker(b, -11700, y, 2800, 12)
    for y, size in ((-1882, 336), (-1118, 336)):
        blocker(b, -13094, y, 12, size)
    for y in (-2050, -950):
        blocker(b, -13490, y, 812, 12)
    blocker(b, -13894, -1500, 12, 1112)
    mark(b, "LO_Bay3")
    return True


def add_bay_paths(b):
    """Fourth pass: no benches in front of the pier and the main way to the beach."""
    if any(a.actor_has_tag("LO_Bay4") for a in b.actors.get_all_level_actors()):
        return False
    for a in list(b.actors.get_all_level_actors()):
        at = a.get_actor_location()
        if str(a.get_folder_path()) == "Bay/Front" and abs(at.x + 8760) < 2 and (abs(at.y + 1560) < 2 or abs(at.y - 120) < 2):
            b.actors.destroy_actor(a)
            log("bench removed")
    mark(b, "LO_Bay4")
    return True


def add_country(b):
    """Second pass on the Outskirts: power line, petrol station, water tower, billboards and a far city."""
    if any(a.actor_has_tag("LO_Country1") for a in b.actors.get_all_level_actors()):
        return False
    f = "Country"
    lo_city.mow(b, [(-3480, -2520, 1000, 2450), (2650, 3350, 1350, 2050)])
    b.prop("SM_LO_Petrol", -3000, 1560, 0, -90, f)
    for dx in (-250, 250):
        b.point(-3000 + dx, 1560, 430, (1.0, 0.93, 0.8), 6000, 900, f)
    b.text("DUSTLINE FUEL", -3000, 1218, 497, -90, 52, (255, 225, 190), f)
    b.prop("SM_LO_WaterTower", 3000, 1700, 0, -90, f)
    taken = lo_city.footprint(b)
    for side in (-1, 1):
        for x in range(-8900, 8200, 900):
            if lo_city.clear(b, taken, x, side * 2960, 20):
                b.prop("SM_LO_PowerPole", x, side * 2960, 0, 0, f)
    for x, side, words, color in ((-6700, 1, "RAVEN'S BAY", (30, 110, 130)), (-2400, -1, "DUSTLINE FUEL", (170, 40, 30)), (2900, 1, "RIDGE HAULAGE", (150, 95, 20)), (2300, -1, "ROOK TRADES FAIR", (40, 70, 60))):
        if lo_city.clear(b, taken, x, side * 4330, 260):
            b.prop("SM_LO_Billboard", x, side * 4330, 0, -90 * side, f)
            b.text(words, x, side * 4300, 790, -90 * side, 92, color, f)
            b.point(x, side * 4150, 640, (1.0, 0.85, 0.65), 3000, 700, f)
    rng = random.Random(8)
    blocks = {"SM_LO_TowerA": [], "SM_LO_TowerB": [], "SM_LO_TowerC": []}
    for i in range(46):
        blocks[rng.choice(sorted(blocks))].append((rng.uniform(-24000, -15500), rng.uniform(-9000, 9000), -20, rng.choice((0, 90)) + rng.uniform(-4, 4), rng.uniform(1.0, 2.2)))
    for name, items in blocks.items():
        b.scatter(name, items, None, 0, "Backdrop")
    mark(b, "LO_Country1")
    return True

