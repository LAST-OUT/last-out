"""LAST OUT: the weathered look. One master for every shared surface: a real scanned texture, then wear on top.

Wear, all procedural so it never repeats:
  grime   darker and rougher near the base of each object, in blotches, and rain streaks down walls
  dust    pale dust on faces that look up
  chips   painted surfaces chip through to the colour underneath (Second)
  vary    each object is a little lighter or darker than its neighbour
Painted surfaces (Paint = 1) take the scan's light and shade and the Color parameter's paint, so a scan of
plaster can be any colour of render. Parameter names stay Color and Second, so code that recolours works.
MI_LO_<Name> (fixed to the world) and MI_LO_P_<Name> (fixed to the object) both move onto the new masters.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_look.py
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lo_materials  # noqa: E402
import lo_textures  # noqa: E402
from lo_materials import EAL, MEL, ROOT, UV, F1, F3, SURFACES, create, custom, log, node  # noqa: E402

TM = "/Game/TwinmotionMaterials/Materials/"
ROADS = "/Game/SM_Roads_05/Materials/Roads_05/"
CONTENT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Content")


def scan(path):
    return (path + "_BC", path + "_N")


def find(base):
    """Texture asset path by name, anywhere under Content."""
    for folder, _, files in os.walk(CONTENT):
        if base + ".uasset" in files:
            rel = os.path.relpath(folder, CONTENT).replace("\\", "/")
            return "/Game/{}/{}".format(rel, base)
    return None


def tent(n):
    return (find("T_Tent_{:02d}_BaseColor".format(n)), find("T_Tent_{:02d}_Normal".format(n)))


S = {
    "Asphalt": (ROADS + "MT00036-Asphalt/T_MT00036-Asphalt_Basecolor", ROADS + "MT00036-Asphalt/T_MT00036-Asphalt_Normal"),
    "Pavement": (ROADS + "MT00051-Pavement/T_MT00035-Square_Pavement_BaseColor", ROADS + "MT00051-Pavement/T_MT00035-Square_Pavement_Normal"),
    "Concrete": scan(TM + "Concrete/Textures/T_PouredConcrete01"),
    "Ruin": scan(TM + "Concrete/Textures/T_PouredConcrete02"),
    "Smooth": scan(TM + "Concrete/Textures/T_PouredConcrete05"),
    "Brick": scan(TM + "Brick/Textures/T_BrickDirt01"),
    "Dirt": scan(TM + "Ground/Nature/Textures/T_GroundDirt01"),
    "Grass": scan(TM + "Ground/Nature/Textures/T_GrassPlain01"),
    "Sand": scan(TM + "Ground/Nature/Textures/T_GroundSand01"),
    "Rocks": scan(TM + "Ground/Nature/Textures/T_Rocks01"),
    "Leaves": scan(TM + "Ground/Nature/Textures/T_ForestDeadLeaves01"),
    "RoughAsphalt": scan(TM + "Ground/ManMade/Textures/T_Asphalt07"),
    "Planks": scan(TM + "Wood/Textures/T_WoodOldPlanks"),
    "RoughPlanks": scan(TM + "Wood/Textures/T_WoodRoughPlanks"),
    "Paneling": scan(TM + "Wood/Textures/T_Paneling01"),
    "Corten": scan(TM + "Metal/Textures/T_Corten01"),
    "Siding": scan(TM + "Metal/Textures/T_Siding01"),
    "Container": scan(TM + "Metal/Textures/T_Siding04"),
    "SteelPlate": scan(TM + "Metal/Textures/T_SteelGround01"),
    "Render": scan(TM + "Wall_coverings/Textures/T_PlasterCoating02"),
    "Wool": scan(TM + "Fabric/Textures/T_FabricWoolBase"),
}

# Surface: scan, tile cm, tint (None = the surface's own colour as paint), and wear settings.
# Defaults: paint 0, wear 0.3, grime 0.6, dust 0.4, vary 0.18, rough from lo_materials, metal from lo_materials.
VERSION = 3
MASTER, MASTER_P = "M_LO_Look{}".format(VERSION), "M_LO_LookP{}".format(VERSION)
GROUND = dict(grime=0.3, dust=0.0, vary=0.06)
LOOK = {
    "Asphalt": ("Asphalt", 420, (0.34, 0.34, 0.36), dict(GROUND, rough=0.86)),
    "Pavement": ("Pavement", 220, (0.8, 0.78, 0.75), dict(GROUND, rough=0.82)),
    "Dirt": ("Dirt", 400, (1.0, 0.95, 0.9), GROUND),
    "Grass": ("Grass", 300, (0.95, 1.0, 0.9), GROUND),
    "Beach": ("Sand", 400, (1.0, 0.97, 0.92), GROUND),
    "Cliff": ("Rocks", 1400, (0.95, 0.85, 0.75), dict(grime=0.4, dust=0.5, vary=0.1)),
    "Concrete": ("Concrete", 320, (0.62, 0.61, 0.59), dict(grime=0.7, dust=0.45)),
    "Ruin": ("Ruin", 420, (0.6, 0.56, 0.5), dict(grime=0.85, dust=0.55)),
    "Brick": ("Brick", 200, (1.0, 1.0, 1.0), dict(grime=0.7, dust=0.3)),
    "Plaster": ("Smooth", 360, None, dict(paint=1, wear=0.25, grime=0.75)),
    "HotelPink": ("Render", 420, None, dict(paint=1, wear=0.12, grime=0.5)),
    "HotelMint": ("Render", 420, None, dict(paint=1, wear=0.12, grime=0.5)),
    "HotelCream": ("Render", 420, None, dict(paint=1, wear=0.12, grime=0.5)),
    "CleanWhite": ("Render", 500, None, dict(paint=1, wear=0.05, grime=0.25, dust=0.15, vary=0.05)),
    "Rust": ("Corten", 260, (1.0, 1.0, 1.0), dict(grime=0.5, dust=0.35)),
    "Char": ("Corten", 220, (0.11, 0.1, 0.095), dict(grime=0.2, dust=0.2)),
    "Roof": ("Siding", 240, (0.75, 0.72, 0.7), dict(grime=0.5, dust=0.6, metal=0.3)),
    "FreightTeal": ("Container", 240, None, dict(paint=1, wear=0.4, grime=0.55, dust=0.5)),
    "FreightOchre": ("Container", 240, None, dict(paint=1, wear=0.4, grime=0.55, dust=0.5)),
    "Green": ("SteelPlate", 200, None, dict(paint=1, wear=0.35, grime=0.55, dust=0.55)),
    "Armour": ("SteelPlate", 300, None, dict(paint=1, wear=0.3, grime=0.5, dust=0.5)),
    "Blue": ("SteelPlate", 200, None, dict(paint=1, wear=0.3, grime=0.5)),
    "White": ("SteelPlate", 200, None, dict(paint=1, wear=0.35, grime=0.55)),
    "Steel": ("SteelPlate", 160, (0.8, 0.82, 0.85), dict(grime=0.4, dust=0.3)),
    "Paint": ("Asphalt", 260, None, dict(paint=1, wear=0.45, grime=0.3, dust=0.0, vary=0.05)),
    "Wood": ("Planks", 220, (1.0, 1.0, 1.0), dict(grime=0.6, dust=0.4)),
    "WarmWood": ("Paneling", 160, (1.05, 0.82, 0.62), dict(grime=0.2, dust=0.1, vary=0.1)),
    "Bark": ("RoughPlanks", 90, (0.45, 0.36, 0.28), dict(grime=0.4, dust=0.1)),
    "Thatch": ("Leaves", 90, (1.1, 0.9, 0.62), dict(grime=0.3, dust=0.2)),
    "Leaf": ("Grass", 90, None, dict(paint=1, wear=0.0, grime=0.2, dust=0.0, vary=0.25)),
    "Rubber": ("RoughAsphalt", 60, (0.3, 0.3, 0.3), dict(grime=0.3, dust=0.4, rough=0.85)),
    "Fabric": ("Tent1", 90, None, dict(paint=1, wear=0.0, grime=0.6, dust=0.5)),
    "Sand": ("Tent3", 70, None, dict(paint=1, wear=0.0, grime=0.6, dust=0.6)),
    "ClothWhite": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
    "ClothRed": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
    "ClothTeal": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
    "ClothOchre": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
    "ClothBlue": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
    "ClothWine": ("Wool", 60, None, dict(paint=1, wear=0.0, grime=0.25, dust=0.1)),
}

# Shared front of every pass: the scan by facing, the paint, chips, grime and dust.
PRE = UV + """
float3 c = Tex.SampleGrad(TexSampler, uv, gx, gy).rgb;
float3 far = Tex.SampleGrad(TexSampler, uv * 0.093 + 0.37, gx * 0.093, gy * 0.093).rgb;
c *= lerp(0.85, 1.15, saturate(dot(far, float3(0.3, 0.59, 0.11)) * 2.2));
float lum = dot(c, float3(0.3, 0.59, 0.11));
float3 col = lerp(c * Tint.rgb, Tint.rgb * lum * 2.2, Paint);
float3 wa = abs(WN);
float2 wuv = wa.z > 0.7 ? WP.xy : (wa.x > wa.y ? WP.yz : WP.xz);
float2 u1 = wuv / 650.0, u2 = wuv / 140.0 + 0.5, u4 = wuv / 38.0 + 0.21;
float4 g1 = G.SampleGrad(GSampler, u1, ddx(u1), ddy(u1));
float4 g2 = G.SampleGrad(GSampler, u2, ddx(u2), ddy(u2));
// Chips: small flakes, gathered where the big blotches say the paint is old
float flake = G.SampleGrad(GSampler, u4, ddx(u4), ddy(u4)).g;
float chips = Paint * smoothstep(1.0 - Wear, 1.04 - Wear, flake * 0.55 + g1.r * 0.3 + g2.g * 0.15);
float h = WP.z - (OP.z - OB.z * 0.5);
float2 u3 = float2((wa.x > wa.y ? WP.y : WP.x) / 260.0, WP.z / 2400.0);
float run = G.SampleGrad(GSampler, u3, ddx(u3), ddy(u3)).b;
float grime = saturate((1.0 - smoothstep(0.0, 120.0, h)) * 0.7 + (g1.r - 0.45) * 0.9 + run * (1.0 - wa.z) * 0.6) * Grime;
float dust = smoothstep(0.55, 0.95, WN.z) * smoothstep(0.3, 0.75, g2.r) * Dust;
"""
COLOR = PRE + """
col = lerp(col, Under.rgb * (0.55 + lum), chips);
col *= lerp(float3(1.0, 1.0, 1.0), float3(0.5, 0.45, 0.37), grime);
col = lerp(col, float3(0.36, 0.32, 0.26), dust);
float seed = frac(sin(dot(floor(OP.xyz * 0.1), float3(12.9898, 78.233, 37.719))) * 43758.5453 + R);
return col * (1.0 + (seed - 0.5) * Vary);
"""
ROUGH = PRE + """
float r = Rough + (0.45 - lum) * 0.3 * (1.0 - Paint);
r = lerp(r, 0.8, chips) + grime * 0.15 + dust * 0.35;
return clamp(r, 0.06, 1.0);
"""
METAL = PRE + "return Metal * (1.0 - dust) * (1.0 - grime * 0.5) * (1.0 - chips);"
NORMAL = UV + """
float2 t = (Tex.SampleGrad(TexSampler, uv, gx, gy).rg * 2.0 - 1.0) * Bump;
float3 n;
if (a.z >= a.x && a.z >= a.y) n = float3(t.x, t.y, 0);
else if (a.x >= a.y) n = float3(0, t.x, -t.y);
else n = float3(t.x, 0, -t.y);
return normalize(N + n);
"""


def grime_texture():
    """R: big blotches, G: fine mottling, B: vertical runs (sampled stretched along Z)."""
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "Textures")
    path = os.path.join(folder, "T_LO_Grime.png")
    if not os.path.exists(path):
        lo_textures.S = 512
        big = lo_textures.fbm(3, 5, 101)
        fine = lo_textures.fbm(16, 4, 102, 0.55)
        runs = lo_textures.noise(96, 3, 103)
        warp = lo_textures.fbm(24, 3, 104)
        runs = [lo_textures.smooth(0.55, 0.85, r * 0.8 + w * 0.3) for r, w in zip(runs, warp)]

        def norm(vals):
            lo, hi = min(vals), max(vals)
            return [(v - lo) / (hi - lo) for v in vals]
        lo_textures.write_png(path, [lo_textures.byte(norm(big)), lo_textures.byte(norm(fine)), lo_textures.byte(runs)])
        log("wrote T_LO_Grime")
    lo_materials.textures()
    return EAL.load_asset(ROOT + "/Textures/T_LO_Grime")


def master(name, local, grime):
    mat, new = create(name, "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    source = unreal.MaterialVectorCoordTransformSource
    target = unreal.MaterialVectorCoordTransform
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1800, -300)
    wn = node(mat, unreal.MaterialExpressionVertexNormalWS, -1800, -150)
    if local:
        pos = node(mat, unreal.MaterialExpressionLocalPosition, -1800, 0)
        nrm = node(mat, unreal.MaterialExpressionTransform, -1600, 100, transform_source_type=source.TRANSFORMSOURCE_WORLD, transform_type=target.TRANSFORM_LOCAL)
        lo_materials.link(wn, "", nrm, "")
    else:
        pos, nrm = wp, wn
    op = node(mat, unreal.MaterialExpressionObjectPositionWS, -1800, 200)
    ob = node(mat, unreal.MaterialExpressionObjectBounds, -1800, 300)
    rnd = node(mat, unreal.MaterialExpressionPerInstanceRandom, -1800, 400)
    p = {}
    for i, (key, value) in enumerate((("Tile", 300.0), ("Bump", 1.0), ("Roughness", 0.85), ("Metal", 0.0), ("Glow", 0.0), ("Paint", 0.0),
                                      ("Wear", 0.3), ("Grime", 0.6), ("Dust", 0.4), ("Vary", 0.18))):
        p[key] = node(mat, unreal.MaterialExpressionScalarParameter, -2100, -600 + i * 110, parameter_name=key, default_value=value)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1500, -700, parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    under = node(mat, unreal.MaterialExpressionVectorParameter, -1500, -500, parameter_name="Second", default_value=unreal.LinearColor(0.15, 0.07, 0.04, 1))
    sampler = unreal.MaterialSamplerType
    ctex = node(mat, unreal.MaterialExpressionTextureObjectParameter, -1500, 600, parameter_name="ColorMap",
                texture=EAL.load_asset(S["Concrete"][0]), sampler_type=sampler.SAMPLERTYPE_COLOR)
    ntex = node(mat, unreal.MaterialExpressionTextureObjectParameter, -1500, 850, parameter_name="NormalMap",
                texture=EAL.load_asset(S["Concrete"][1]), sampler_type=sampler.SAMPLERTYPE_NORMAL)
    gtex = node(mat, unreal.MaterialExpressionTextureObject, -1500, 1100, texture=grime, sampler_type=sampler.SAMPLERTYPE_MASKS)
    common = {"P": pos, "N": nrm, "WP": wp, "WN": wn, "OP": op, "OB": ob, "R": rnd, "Tile": p["Tile"], "Tex": ctex, "G": gtex,
              "Tint": tint, "Paint": p["Paint"], "Wear": p["Wear"], "Grime": p["Grime"], "Dust": p["Dust"]}
    color = custom(mat, COLOR, F3, dict(common, Under=under, Vary=p["Vary"]), -900, -300)
    rough = custom(mat, ROUGH, F1, dict(common, Rough=p["Roughness"]), -900, 0)
    metal = custom(mat, METAL, F1, dict(common, Metal=p["Metal"]), -900, 250)
    normal = custom(mat, NORMAL, F3, {"P": pos, "N": nrm, "Tile": p["Tile"], "Tex": ntex, "Bump": p["Bump"]}, -900, 600)
    glow = custom(mat, "return B * G;", F3, {"B": color, "G": p["Glow"]}, -500, 400)
    if local:
        back = node(mat, unreal.MaterialExpressionTransform, -600, 700, transform_source_type=source.TRANSFORMSOURCE_LOCAL, transform_type=target.TRANSFORM_WORLD)
        lo_materials.link(normal, "", back, "")
        normal = back
    mat.set_editor_property("tangent_space_normal", False)
    mp = unreal.MaterialProperty
    for out, prop in ((color, mp.MP_BASE_COLOR), (rough, mp.MP_ROUGHNESS), (metal, mp.MP_METALLIC), (glow, mp.MP_EMISSIVE_COLOR), (normal, mp.MP_NORMAL)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("look output failed in " + name)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material " + name)
    return mat


def textures_for(key):
    if key.startswith("Tent"):
        return tent(int(key[4:]))
    return S[key]


def main():
    grime = grime_texture()
    masters = {"": master(MASTER, False, grime), "P_": master(MASTER_P, True, grime)}
    done = 0
    for name, (key, tile, tint, opts) in LOOK.items():
        cpath, npath = textures_for(key)
        ctex = EAL.load_asset(cpath) if cpath and EAL.does_asset_exist(cpath) else None
        ntex = EAL.load_asset(npath) if npath and EAL.does_asset_exist(npath) else None
        if not ctex or not ntex:
            log("missing scan for {}: {} {}".format(name, cpath, npath))
            continue
        _, _, color, second, rough, metal, glow = SURFACES[name]
        paint = opts.get("paint", 0)
        if tint is None:
            tint = color
        for prefix, parent in masters.items():
            path = "{}/Materials/MI_LO_{}{}".format(ROOT, prefix, name)
            if not EAL.does_asset_exist(path):
                continue
            mi = EAL.load_asset(path)
            MEL.set_material_instance_parent(mi, parent)
            MEL.set_material_instance_texture_parameter_value(mi, "ColorMap", ctex)
            MEL.set_material_instance_texture_parameter_value(mi, "NormalMap", ntex)
            MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(tint[0], tint[1], tint[2], 1))
            MEL.set_material_instance_vector_parameter_value(mi, "Second", unreal.LinearColor(second[0], second[1], second[2], 1))
            for k, value in (("Tile", float(tile)), ("Roughness", opts.get("rough", rough)), ("Metal", opts.get("metal", metal)), ("Glow", float(glow)),
                             ("Paint", float(paint)), ("Wear", opts.get("wear", 0.3)), ("Grime", opts.get("grime", 0.6)),
                             ("Dust", opts.get("dust", 0.4)), ("Vary", opts.get("vary", 0.18)), ("Bump", 1.0)):
                MEL.set_material_instance_scalar_parameter_value(mi, k, float(value))
            MEL.update_material_instance(mi)
            EAL.save_loaded_asset(mi)
            done += 1
        log("look " + name)
    log("look instances {}".format(done))
    # Masters cannot be edited in a commandlet, so each change gets a new name and the old ones go.
    for old in ["M_LO_Look", "M_LO_LookP"] + ["M_LO_Look{}".format(i) for i in range(2, VERSION)] + ["M_LO_LookP{}".format(i) for i in range(2, VERSION)]:
        if EAL.does_asset_exist(ROOT + "/Materials/" + old):
            EAL.delete_asset(ROOT + "/Materials/" + old)
            log("removed " + old)


main()
