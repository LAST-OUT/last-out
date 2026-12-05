"""LAST OUT: textures and materials. Existing assets are kept unless -LORebuildArt is given."""
import os
import unreal

import lo_textures

ROOT = "/Game/LastOut"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
REBUILD = "-lorebuildart" in unreal.SystemLibrary.get_command_line().lower()
RETUNE = "-loretune" in unreal.SystemLibrary.get_command_line().lower()  # re-applies the photo surface settings

# name: texture, tile size in cm, colour, second colour, roughness, metal, glow
SURFACES = {
    "Asphalt": ("Asphalt", 320, (0.075, 0.078, 0.088), (0.11, 0.105, 0.1), 0.88, 0, 0),
    "Concrete": ("Concrete", 340, (0.4, 0.37, 0.34), (0.32, 0.28, 0.24), 0.85, 0, 0),
    "Ruin": ("Concrete", 420, (0.23, 0.195, 0.16), (0.15, 0.12, 0.095), 0.92, 0, 0),
    "Cliff": ("Rust", 3600, (0.3, 0.2, 0.135), (0.2, 0.135, 0.095), 0.95, 0, 0),
    "Dirt": ("Ground", 380, (0.8, 0.6, 0.3), (0.24, 0.175, 0.1), 0.95, 0, 0),
    "Plaster": ("Plaster", 420, (0.68, 0.6, 0.5), (0.6, 0.52, 0.425), 0.85, 0, 0),
    "Brick": ("Brick", 260, (0.34, 0.12, 0.07), (0.34, 0.31, 0.27), 0.88, 0, 0),
    "Rust": ("Rust", 260, (0.2, 0.085, 0.042), (0.165, 0.066, 0.032), 0.85, 0.0, 0),
    "Roof": ("Corrugated", 200, (0.17, 0.15, 0.14), (0.2, 0.07, 0.03), 0.6, 0.5, 0),
    "FreightTeal": ("Metal", 220, (0.02, 0.26, 0.27), (0.15, 0.06, 0.03), 0.55, 0.2, 0),
    "FreightOchre": ("Metal", 220, (0.62, 0.27, 0.02), (0.16, 0.06, 0.03), 0.55, 0.2, 0),
    "Blue": ("Metal", 220, (0.015, 0.06, 0.24), (0.02, 0.055, 0.17), 0.5, 0.2, 0),
    "Green": ("Metal", 220, (0.05, 0.13, 0.06), (0.12, 0.06, 0.03), 0.6, 0.2, 0),
    "Armour": ("Metal", 420, (0.085, 0.095, 0.07), (0.055, 0.06, 0.045), 0.6, 0.2, 0),
    "White": ("Metal", 220, (0.55, 0.55, 0.52), (0.36, 0.28, 0.21), 0.5, 0.1, 0),
    "Steel": ("Metal", 160, (0.3, 0.31, 0.33), (0.2, 0.17, 0.15), 0.42, 0.85, 0),
    "Char": ("Rust", 220, (0.024, 0.022, 0.02), (0.031, 0.026, 0.022), 0.9, 0.0, 0),
    "Paint": ("Asphalt", 260, (0.75, 0.68, 0.5), (0.3, 0.27, 0.22), 0.8, 0, 0),
    "Wood": ("Planks", 180, (0.2, 0.115, 0.055), (0.1, 0.07, 0.05), 0.8, 0, 0),
    "Fabric": ("Fabric", 60, (0.1, 0.095, 0.06), (0.06, 0.055, 0.04), 0.95, 0, 0),
    "Sand": ("Fabric", 70, (0.25, 0.2, 0.12), (0.15, 0.12, 0.07), 0.95, 0, 0),
    "Rubber": ("Asphalt", 60, (0.015, 0.015, 0.016), (0.03, 0.028, 0.025), 0.85, 0, 0),
    "Leaf": ("Ground", 90, (0.035, 0.11, 0.03), (0.08, 0.14, 0.03), 0.9, 0, 0),
    "Grass": ("Ground", 60, (0.5, 0.4, 0.14), (0.3, 0.25, 0.1), 0.9, 0, 0),
    "Bark": ("Planks", 90, (0.06, 0.045, 0.032), (0.04, 0.03, 0.02), 0.95, 0, 0),
    "Hair": ("Plaster", 25, (0.035, 0.02, 0.012), (0.02, 0.012, 0.008), 0.6, 0, 0),
    "Glass": ("Metal", 200, (0.015, 0.02, 0.025), (0.02, 0.02, 0.02), 0.12, 0.1, 0),
    "Pavement": ("Brick", 190, (0.52, 0.38, 0.33), (0.44, 0.33, 0.29), 0.82, 0, 0),
    "WarmWood": ("Planks", 160, (0.36, 0.17, 0.065), (0.25, 0.11, 0.045), 0.55, 0, 0),
    "CarRed": ("Plaster", 900, (0.5, 0.02, 0.018), (0.48, 0.02, 0.018), 0.22, 0.15, 0),
    "CarBlue": ("Plaster", 900, (0.02, 0.12, 0.5), (0.02, 0.115, 0.48), 0.22, 0.15, 0),
    "ShopGlass": ("Plaster", 900, (0.03, 0.09, 0.11), (0.035, 0.1, 0.12), 0.08, 0.5, 0),
    "PalmLeaf": ("Planks", 60, (0.06, 0.19, 0.03), (0.16, 0.22, 0.05), 0.7, 0, 0),
    "PalmBark": ("Rust", 70, (0.17, 0.125, 0.085), (0.1, 0.07, 0.048), 0.95, 0, 0),
    "CarWhite": ("Plaster", 900, (0.62, 0.63, 0.64), (0.6, 0.61, 0.62), 0.22, 0.1, 0),
    "Beach": ("Ground", 300, (0.8, 0.6, 0.36), (0.5, 0.39, 0.25), 0.95, 0, 0),
    "HotelPink": ("Plaster", 600, (0.74, 0.4, 0.35), (0.68, 0.36, 0.31), 0.8, 0, 0),
    "HotelMint": ("Plaster", 600, (0.42, 0.66, 0.56), (0.38, 0.6, 0.5), 0.8, 0, 0),
    "HotelCream": ("Plaster", 600, (0.78, 0.67, 0.49), (0.71, 0.6, 0.43), 0.8, 0, 0),
    "Thatch": ("Planks", 50, (0.34, 0.24, 0.11), (0.24, 0.16, 0.07), 0.95, 0, 0),
    "CleanWhite": ("Plaster", 900, (0.64, 0.63, 0.6), (0.6, 0.59, 0.56), 0.5, 0, 0),
    "ClothWhite": ("Fabric", 60, (0.62, 0.6, 0.54), (0.55, 0.53, 0.47), 0.95, 0, 0),
    "ClothRed": ("Fabric", 60, (0.42, 0.025, 0.02), (0.36, 0.02, 0.017), 0.95, 0, 0),
    "ClothTeal": ("Fabric", 60, (0.02, 0.28, 0.28), (0.017, 0.24, 0.24), 0.95, 0, 0),
    "ClothOchre": ("Fabric", 60, (0.62, 0.3, 0.03), (0.54, 0.26, 0.025), 0.95, 0, 0),
    "ClothBlue": ("Fabric", 60, (0.03, 0.07, 0.2), (0.025, 0.06, 0.17), 0.95, 0, 0),
    "ClothWine": ("Fabric", 60, (0.2, 0.02, 0.02), (0.17, 0.017, 0.017), 0.95, 0, 0),
    "Marble": ("Plaster", 900, (0.6, 0.57, 0.53), (0.5, 0.46, 0.42), 0.18, 0, 0),
    "GoldMetal": ("Plaster", 900, (0.9, 0.55, 0.12), (0.85, 0.5, 0.1), 0.24, 1.0, 0),
    "Wallpaper": ("Plaster", 300, (0.8, 0.66, 0.4), (0.72, 0.58, 0.34), 0.85, 0, 0),
    "FloorBoards": ("Planks", 160, (0.5, 0.29, 0.12), (0.4, 0.22, 0.09), 0.55, 0, 0),
    "Siding": ("Corrugated", 90, (0.6, 0.62, 0.6), (0.5, 0.5, 0.46), 0.55, 0.3, 0),  # clean pale trailer siding, no rust streaks
    "Felt": ("Fabric", 40, (0.015, 0.16, 0.06), (0.012, 0.13, 0.05), 0.95, 0, 0),
    "NoteGreen": ("Fabric", 30, (0.2, 0.3, 0.17), (0.16, 0.25, 0.14), 0.9, 0, 0),
    "TailRed": ("Plaster", 900, (0.6, 0.02, 0.01), (0.55, 0.02, 0.01), 0.2, 0, 0.5),
    "GlowLamp": ("Plaster", 300, (0.9, 0.95, 1.0), (0.9, 0.95, 1.0), 0.2, 0, 1.2),
    "GlowShop": ("Plaster", 500, (1.0, 0.78, 0.5), (0.9, 0.66, 0.4), 0.4, 0, 0.12),
    "GlowWarm": ("Plaster", 300, (1.0, 0.62, 0.25), (1.0, 0.5, 0.18), 0.5, 0, 1.6),
    "GlowBlue": ("Plaster", 300, (0.1, 0.35, 1.0), (0.08, 0.3, 0.9), 0.5, 0, 3.0),
    "GlowGreen": ("Plaster", 300, (0.1, 1.0, 0.3), (0.08, 0.8, 0.25), 0.5, 0, 3.0),
    "GlowPurple": ("Plaster", 300, (0.55, 0.12, 1.0), (0.45, 0.1, 0.85), 0.5, 0, 3.0),
    "GlowGold": ("Plaster", 300, (1.0, 0.66, 0.12), (0.9, 0.55, 0.1), 0.4, 0, 2.5),
    "GlowEmber": ("Rust", 120, (1.0, 0.16, 0.03), (0.35, 0.04, 0.01), 0.5, 0, 4.0),
}

# One projection per surface, chosen by which way it faces. Gradients are taken before choosing, so edges stay clean.
UV = """
float3 a = abs(N);
float3 q = P / max(Tile, 1.0);
float3 dx = ddx(q), dy = ddy(q);
float2 uv, gx, gy;
if (a.z >= a.x && a.z >= a.y) { uv = q.xy; gx = dx.xy; gy = dy.xy; }
else if (a.x >= a.y) { uv = float2(q.y, -q.z); gx = float2(dx.y, -dx.z); gy = float2(dy.y, -dy.z); }
else { uv = float2(q.x, -q.z); gx = float2(dx.x, -dx.z); gy = float2(dy.x, -dy.z); }
"""
DETAIL = UV + """
float3 d = Tex.SampleGrad(TexSampler, uv, gx, gy).rgb;
float big = Tex.SampleGrad(TexSampler, uv * 0.137 + 0.31, gx * 0.137, gy * 0.137).r;
d.r *= lerp(0.72, 1.28, big);
return d;
"""
NORMAL = UV + """
float2 t = (Tex.SampleGrad(TexSampler, uv, gx, gy).rg * 2.0 - 1.0) * Bump;
float3 n;
if (a.z >= a.x && a.z >= a.y) n = float3(t.x, t.y, 0);
else if (a.x >= a.y) n = float3(0, t.x, -t.y);
else n = float3(t.x, 0, -t.y);
return normalize(N + n);
"""
# Clothes and faces are painted onto the standing body by position. Positions are in body space, before animation.
OUTFIT = """
float z = P.z, x = abs(P.x);
float3 c = Shirt.rgb;
float t = x * 0.6 - (z - 135.0) * 0.8;
float isHand = step(HandX, t) * step(24.0, x);
float neck = step(NeckZ, z) * step(x, 14.0);
float skin = isHand;
bool legs = x < 34.0 && isHand < 0.5;
// Jacket: seams, a zip, pockets
if (P.y > 0.0 && x < 0.45) c *= 0.35;
if (P.y > 0.0 && abs(x - 8.0) < 4.2 && z > 100.0 && z < 112.0 && (abs(x - 8.0) > 3.8 || z > 111.4 || z < 100.6)) c *= 0.45;
if (abs(x - 19.5) < 0.35 && z > 120.0) c *= 0.6;
if (z < 94.0 && legs) { c = Trousers.rgb; if (abs(z - 52.0) < 0.5) c *= 0.5; if (abs(z - 66.0) < 6.0 && abs(P.y) < 4.0 && x > 12.0) c *= 0.75; }
if (abs(z - 95.5) < 1.8 && legs) c = float3(0.02, 0.015, 0.01);
if (abs(z - 95.5) < 1.5 && x < 1.8 && P.y > 0.0) c = float3(0.35, 0.27, 0.12);
if (z < 22.0 + (D.r - 0.5) * 1.5) c = float3(0.028, 0.02, 0.014);
if (z < 22.0 && z > 10.0 && P.y > 0.0 && frac(z * 0.45) < 0.3 && abs(x - 11.0) < 3.0) c = float3(0.09, 0.07, 0.05);
if (z < 3.0) c = float3(0.008, 0.008, 0.008);
if (skin > 0.5) c = Skin.rgb;
if (neck > 0.5) c = Shirt.rgb * 0.75;
if (abs(t - HandX + 1.5) < 1.5 && x > 24.0) c = Trim.rgb * 0.45;
if (Mark > 0.5 && P.y < 0.0 && x < 12.0 && z > 112.0 && z < 136.0)
{
    float2 q = float2((-P.x + 12.0) / 24.0, 1.0 - (z - 112.0) / 24.0);
    float i = floor(Mark - 0.5);
    float ink = Marks.SampleLevel(MarksSampler, (q * 0.96 + 0.02 + float2(fmod(i, 2.0), floor(i / 2.0))) * 0.5, 0).r;
    c = lerp(c, float3(0.6, 0.55, 0.45), ink * 0.85);
}
return c * lerp(D.r * 2.0, 1.0, skin * 0.85);
"""

_DW = "/Game/Downtown_West/Textures/"
_CW = "/Game/CraftedWood_Material/Textures/"
_CS = "/Game/CitySampleVehicles/Material/MaterialLayer/Textures/"
# Photo-scanned sets from the installed packs. name: colour texture, normal texture, tile cm, recolour 0..1, brightness, roughness.
# Recolour 0 keeps the photo's own colour; 1 repaints it in the surface's colour from SURFACES, keeping the photo's detail.
PBR = {
    "Asphalt": (_DW + "Asphalt/T_asphalt_damaged_albedo", _DW + "Asphalt/T_asphalt_damaged_normal", 520, 0.0, 0.72, 0.85),
    "Concrete": (_DW + "Concrete_Ground/T_concrete_a_albedo", _DW + "Concrete_Ground/T_concrete_a_normal", 320, 0.0, 1.0, 0.85),
    "Ruin": (_DW + "Concrete_Ground/T_concrete_a_albedo", _DW + "Concrete_Ground/T_concrete_a_normal", 380, 0.55, 0.85, 0.92),
    "Cliff": (_DW + "Sandstone/T_sandstone_albedo", _DW + "Sandstone/T_sandstone_normal", 900, 0.45, 0.9, 0.95),
    "Dirt": (_DW + "Ground_Landscape/T_sand_albedo", _DW + "Ground_Landscape/T_sand_normal", 420, 0.8, 1.2, 0.95),
    "Plaster": (_DW + "Building_F/Stucco/T_stucco_albedo", _DW + "Building_F/Stucco/T_stucco_normal", 260, 0.35, 1.0, 0.85),
    "Brick": (_DW + "Building_Cafe_A/Bricks_A/T_bricks_a_albedo", _DW + "Building_Cafe_A/Bricks_A/T_Bricks_a_normal", 240, 0.0, 1.0, 0.88),
    "Rust": (_CS + "T_Corrosion_Rust_01_C", _CS + "T_Corrosion_Rust_01_N", 220, 0.0, 1.0, 0.8),
    "Pavement": (_DW + "Bricks_Ground/T_brick_ground_straight_b_albedo", _DW + "Bricks_Ground/T_brick_ground_straight_b_normal", 260, 0.0, 1.0, 0.82),
    "FreightTeal": (_DW + "Metal_Painted_Trim/T_bubbling_paint_albedo", _DW + "Metal_Painted_Trim/T_bubbling_paint_normal", 240, 0.85, 1.0, 0.55),
    "FreightOchre": (_DW + "Metal_Painted_Trim/T_bubbling_paint_albedo", _DW + "Metal_Painted_Trim/T_bubbling_paint_normal", 240, 0.85, 1.0, 0.55),
    "Blue": (_DW + "Metal_Painted_Trim/T_bubbling_paint_albedo", _DW + "Metal_Painted_Trim/T_bubbling_paint_normal", 240, 0.85, 1.0, 0.5),
    "Green": (_DW + "Metal_Painted_Trim/T_bubbling_paint_albedo", _DW + "Metal_Painted_Trim/T_bubbling_paint_normal", 240, 0.85, 1.0, 0.6),
    "White": (_DW + "Metal_Painted_Trim/T_bubbling_paint_albedo", _DW + "Metal_Painted_Trim/T_bubbling_paint_normal", 240, 0.7, 1.0, 0.5),
    "Wood": (_CW + "Patchwork_Wood_Scratched/T_Patchwork_Wood_Scratched_BC", _CW + "Patchwork_Wood_Scratched/T_Patchwork_Wood_Scratched_N", 200, 0.3, 0.9, 0.8),
    "WarmWood": (_CW + "Hardwood_Matte/T_Hardwood_Matte_BC", _CW + "Hardwood_Matte/T_Hardwood_Matte_N", 160, 0.0, 1.0, 0.5),
    "Grass": (_DW + "Ground_Landscape/T_ground_tile_grass_alive_a_albedo", _DW + "Ground_Landscape/T_ground_tile_grass_alive_a_normal", 300, 0.2, 1.0, 0.9),
    "Beach": (_DW + "Ground_Landscape/T_sand_albedo", _DW + "Ground_Landscape/T_sand_normal", 300, 0.3, 1.0, 0.95),
    "Sand": (_DW + "Ground_Landscape/T_sand_albedo", _DW + "Ground_Landscape/T_sand_normal", 150, 0.5, 1.0, 0.95),
    "Wallpaper": (_DW + "Building_Cafe_A/Plaster_B/T_plaster_b_albedo", _DW + "Building_Cafe_A/Plaster_B/T_plaster_b_normal", 220, 0.85, 1.05, 0.85),
    "FloorBoards": ("/Game/InfinityAssets/Texture/Materials/Wood/T_Wood092_D", "/Game/InfinityAssets/Texture/Materials/Wood/T_Wood092_N", 200, 0.4, 1.0, 0.5),
    "HotelPink": (_DW + "Building_F/Stucco/T_stucco_albedo", _DW + "Building_F/Stucco/T_stucco_normal", 300, 0.85, 1.0, 0.8),
    "HotelMint": (_DW + "Building_F/Stucco/T_stucco_albedo", _DW + "Building_F/Stucco/T_stucco_normal", 300, 0.85, 1.0, 0.8),
    "HotelCream": (_DW + "Building_F/Stucco/T_stucco_albedo", _DW + "Building_F/Stucco/T_stucco_normal", 300, 0.85, 1.0, 0.8),
}

# Colour from a photo set, repainted by Recolour, with a slow large-scale variation so repeats do not show.
STYLE_RECOLOR = 0.55
STYLE_CONTRAST = 0.6
STYLE_BUMP = 0.6
PBR_BASE = UV + """
float3 c = Tex.SampleGrad(TexSampler, uv, gx, gy).rgb;
float3 avg = max(Tex.SampleLevel(TexSampler, float2(0.5, 0.5), 14).rgb, 0.02);
float3 big = Tex.SampleGrad(TexSampler, uv * 0.093 + 0.37, gx * 0.093, gy * 0.093).rgb;
float lum = dot(c, float3(0.3, 0.59, 0.11)), mean = dot(avg, float3(0.3, 0.59, 0.11));
c = lerp(avg, c, Contrast);
float3 paint = Color.rgb * lerp(1.0, lum / mean, Contrast);
float3 o = lerp(c, paint, Recolor) * Bright;
o *= lerp(0.93, 1.07, saturate(dot(big, float3(0.3, 0.59, 0.11)) / mean * 0.5));
return o;
"""
PBR_ROUGH = UV + """
float3 c = Tex.SampleGrad(TexSampler, uv, gx, gy).rgb;
float3 avg = max(Tex.SampleLevel(TexSampler, float2(0.5, 0.5), 14).rgb, 0.02);
float d = dot(c - avg, float3(0.3, 0.59, 0.11)) / max(dot(avg, float3(0.3, 0.59, 0.11)), 0.02);
return clamp(R - d * 0.18, 0.05, 1.0);
"""


def log(text):
    unreal.log("LOBUILD " + text)


def create(name, folder, cls, factory):
    path = "{}/{}/{}".format(ROOT, folder, name)
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path), False
    return TOOLS.create_asset(name, "{}/{}".format(ROOT, folder), cls, factory), True


def textures():
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "Textures")
    os.makedirs(folder, exist_ok=True)
    if not os.path.exists(os.path.join(folder, "T_LO_Marks.png")):
        lo_textures.write_marks(folder)
    for surface in lo_textures.NAMES:
        if not os.path.exists(os.path.join(folder, "T_LO_{}_D.png".format(surface))):
            lo_textures.write(surface, folder)
    for file in sorted(os.listdir(folder)):
        name = os.path.splitext(file)[0]
        path = "{}/Textures/{}".format(ROOT, name)
        if not file.endswith(".png") or (EAL.does_asset_exist(path) and not REBUILD):
            continue
        task = unreal.AssetImportTask()
        for key, value in (("filename", os.path.join(folder, file)), ("destination_path", ROOT + "/Textures"), ("destination_name", name),
                           ("automated", True), ("save", False), ("replace_existing", True)):
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        tex = EAL.load_asset(path)
        kind = unreal.TextureCompressionSettings
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", kind.TC_NORMALMAP if name.endswith("_N") else kind.TC_MASKS)
        EAL.save_loaded_asset(tex)
        log("texture " + name)


def node(mat, cls, x, y, **props):
    e = MEL.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


def link(a, pin, b, name):
    if not MEL.connect_material_expressions(a, pin, b, name):
        raise RuntimeError("material link failed: {} {} -> {} {}".format(a.get_name(), pin, b.get_name(), name))


def custom(mat, code, output, inputs, x, y):
    e = node(mat, unreal.MaterialExpressionCustom, x, y, code=code, output_type=output)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    e.set_editor_property("inputs", pins)
    for name, source in inputs.items():
        link(source, "", e, name)
    return e


def texture_input(mat, name, asset, sampler, x, y):
    return node(mat, unreal.MaterialExpressionTextureObjectParameter, x, y, parameter_name=name,
                texture=EAL.load_asset(ROOT + "/Textures/" + asset), sampler_type=sampler)


F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def surface_master(name, local):
    """local: the pattern is fixed to the object, for things that move or are turned. Otherwise it is fixed to the world,
    so stretched boxes keep the right scale."""
    mat, new = create(name, "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not mat.get_editor_property("used_with_instanced_static_meshes"):
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        if not new:
            MEL.recompile_material(mat)
            EAL.save_loaded_asset(mat)
            log("instancing on " + name)
    if not new:
        return mat  # Master graphs cannot be cleared in a commandlet. To change one, give it a new name.
    vn = node(mat, unreal.MaterialExpressionVertexNormalWS, -1500, 100)
    source = unreal.MaterialVectorCoordTransformSource
    target = unreal.MaterialVectorCoordTransform
    if local:
        pos = node(mat, unreal.MaterialExpressionLocalPosition, -1500, -100)
        nrm = node(mat, unreal.MaterialExpressionTransform, -1300, 100, transform_source_type=source.TRANSFORMSOURCE_WORLD, transform_type=target.TRANSFORM_LOCAL)
        link(vn, "", nrm, "")
    else:
        pos = node(mat, unreal.MaterialExpressionWorldPosition, -1500, -100)
        nrm = vn
    s = {}
    for i, (key, value) in enumerate((("Tile", 300.0), ("Bump", 1.0), ("Roughness", 0.85), ("Metal", 0.0), ("Glow", 0.0))):
        s[key] = node(mat, unreal.MaterialExpressionScalarParameter, -1500, 300 + i * 120, parameter_name=key, default_value=value)
    color = node(mat, unreal.MaterialExpressionVectorParameter, -700, -300, parameter_name="Color", default_value=unreal.LinearColor(0.3, 0.3, 0.3, 1))
    second = node(mat, unreal.MaterialExpressionVectorParameter, -700, -100, parameter_name="Second", default_value=unreal.LinearColor(0.15, 0.12, 0.1, 1))
    tex = texture_input(mat, "Detail", "T_LO_Concrete_D", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1300, 600)
    bump = texture_input(mat, "Relief", "T_LO_Concrete_N", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, -1300, 800)
    detail = custom(mat, DETAIL, F3, {"P": pos, "N": nrm, "Tile": s["Tile"], "Tex": tex}, -900, 200)
    normal = custom(mat, NORMAL, F3, {"P": pos, "N": nrm, "Tile": s["Tile"], "Tex": bump, "Bump": s["Bump"]}, -900, 600)
    base = custom(mat, "return lerp(C.rgb, S.rgb, saturate(D.b)) * D.r * 2.0;", F3, {"C": color, "S": second, "D": detail}, -350, -200)
    rough = custom(mat, "return clamp(R + D.g - 0.5, 0.06, 1.0);", F1, {"R": s["Roughness"], "D": detail}, -350, 50)
    metal = custom(mat, "return M * (1.0 - saturate(D.b));", F1, {"M": s["Metal"], "D": detail}, -350, 200)
    glow = custom(mat, "return B * G;", F3, {"B": base, "G": s["Glow"]}, -100, 350)
    if local:
        back = node(mat, unreal.MaterialExpressionTransform, -500, 600, transform_source_type=source.TRANSFORMSOURCE_LOCAL, transform_type=target.TRANSFORM_WORLD)
        link(normal, "", back, "")
        normal = back
    mat.set_editor_property("tangent_space_normal", False)
    p = unreal.MaterialProperty
    for out, prop in ((base, p.MP_BASE_COLOR), (rough, p.MP_ROUGHNESS), (metal, p.MP_METALLIC), (glow, p.MP_EMISSIVE_COLOR), (normal, p.MP_NORMAL)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("material output failed in " + name)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material " + name)
    return mat


def pbr_master(name, local):
    """Like surface_master, but reads a photo colour set and its normal map instead of our drawn detail."""
    mat, new = create(name, "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    vn = node(mat, unreal.MaterialExpressionVertexNormalWS, -1500, 100)
    source = unreal.MaterialVectorCoordTransformSource
    target = unreal.MaterialVectorCoordTransform
    if local:
        pos = node(mat, unreal.MaterialExpressionLocalPosition, -1500, -100)
        nrm = node(mat, unreal.MaterialExpressionTransform, -1300, 100, transform_source_type=source.TRANSFORMSOURCE_WORLD, transform_type=target.TRANSFORM_LOCAL)
        link(vn, "", nrm, "")
    else:
        pos = node(mat, unreal.MaterialExpressionWorldPosition, -1500, -100)
        nrm = vn
    s = {}
    for i, (key, value) in enumerate((("Tile", 300.0), ("Bump", 1.0), ("Roughness", 0.85), ("Metal", 0.0), ("Glow", 0.0), ("Recolor", 0.0), ("Bright", 1.0), ("Contrast", 0.6))):
        s[key] = node(mat, unreal.MaterialExpressionScalarParameter, -1500, 300 + i * 120, parameter_name=key, default_value=value)
    color = node(mat, unreal.MaterialExpressionVectorParameter, -700, -300, parameter_name="Color", default_value=unreal.LinearColor(0.3, 0.3, 0.3, 1))
    sampler = unreal.MaterialSamplerType
    albedo = node(mat, unreal.MaterialExpressionTextureObjectParameter, -1300, 600, parameter_name="Albedo", sampler_type=sampler.SAMPLERTYPE_COLOR,
                  texture=EAL.load_asset(PBR["Brick"][0]))
    bump = node(mat, unreal.MaterialExpressionTextureObjectParameter, -1300, 800, parameter_name="Relief", sampler_type=sampler.SAMPLERTYPE_NORMAL,
                texture=EAL.load_asset(PBR["Brick"][1]))
    base = custom(mat, PBR_BASE, F3, {"P": pos, "N": nrm, "Tile": s["Tile"], "Tex": albedo, "Color": color, "Recolor": s["Recolor"], "Bright": s["Bright"],
                                   "Contrast": s["Contrast"]}, -500, -200)
    rough = custom(mat, PBR_ROUGH, F1, {"P": pos, "N": nrm, "Tile": s["Tile"], "Tex": albedo, "R": s["Roughness"]}, -500, 50)
    normal = custom(mat, NORMAL, F3, {"P": pos, "N": nrm, "Tile": s["Tile"], "Tex": bump, "Bump": s["Bump"]}, -900, 600)
    glow = custom(mat, "return B * G;", F3, {"B": base, "G": s["Glow"]}, -100, 350)
    if local:
        back = node(mat, unreal.MaterialExpressionTransform, -500, 600, transform_source_type=source.TRANSFORMSOURCE_LOCAL, transform_type=target.TRANSFORM_WORLD)
        link(normal, "", back, "")
        normal = back
    mat.set_editor_property("tangent_space_normal", False)
    p = unreal.MaterialProperty
    for out, prop in ((base, p.MP_BASE_COLOR), (rough, p.MP_ROUGHNESS), (s["Metal"], p.MP_METALLIC), (glow, p.MP_EMISSIVE_COLOR), (normal, p.MP_NORMAL)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("material output failed in " + name)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material " + name)
    return mat


def outfit_master():
    mat, new = create("M_LO_Person3", "Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not new:
        return mat
    mat.set_editor_property("used_with_skeletal_mesh", True)
    sides = []
    for i, cls in enumerate((unreal.MaterialExpressionPreSkinnedPosition, unreal.MaterialExpressionPreSkinnedNormal)):
        raw = node(mat, cls, -1500, i * 150)
        keep = node(mat, unreal.MaterialExpressionVertexInterpolator, -1250, i * 150)
        link(raw, "", keep, "")
        sides.append(keep)
    tile = node(mat, unreal.MaterialExpressionScalarParameter, -1500, 350, parameter_name="Tile", default_value=45.0)
    inputs = {"P": sides[0]}
    for i, key in enumerate(("Skin", "Shirt", "Trousers", "Trim")):
        inputs[key] = node(mat, unreal.MaterialExpressionVectorParameter, -900, -500 + i * 180, parameter_name=key, default_value=unreal.LinearColor(0.2, 0.15, 0.1, 1))
    for i, (key, value) in enumerate((("HandX", 46.4), ("NeckZ", 152.0))):
        inputs[key] = node(mat, unreal.MaterialExpressionScalarParameter, -1800, i * 120, parameter_name=key, default_value=value)
    inputs["Mark"] = node(mat, unreal.MaterialExpressionScalarParameter, -1500, 450, parameter_name="Mark", default_value=0.0)
    inputs["Marks"] = texture_input(mat, "Marks", "T_LO_Marks", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1300, 800)
    tex = texture_input(mat, "Detail", "T_LO_Fabric_D", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1300, 600)
    inputs["D"] = custom(mat, DETAIL, F3, {"P": sides[0], "N": sides[1], "Tile": tile, "Tex": tex}, -900, 300)
    base = custom(mat, OUTFIT, F3, inputs, -450, 0)
    rough = custom(mat, "return abs(P.x) > 24.0 && abs(P.x) * 0.6 - (P.z - 135.0) * 0.8 > HandX ? 0.5 : P.z < 22.0 ? 0.55 : 0.92;", F1, {"P": sides[0], "HandX": inputs["HandX"]}, -450, 250)
    for out, prop in ((base, unreal.MaterialProperty.MP_BASE_COLOR), (rough, unreal.MaterialProperty.MP_ROUGHNESS)):
        if not MEL.connect_material_property(out, "", prop):
            raise RuntimeError("outfit output failed")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    log("material M_LO_Person3")
    return mat


def materials():
    """Returns the world-fixed set by name, and the object-fixed set under P_<name>."""
    result = {}
    for prefix, drawn, photo in (("", surface_master("M_LO_World", False), pbr_master("M_LO_WorldPBR", False)),
                                 ("P_", surface_master("M_LO_Prop", True), pbr_master("M_LO_PropPBR", True))):
        for name, (tex, tile, color, second, rough, metal, glow) in SURFACES.items():
            mi, new = create("MI_LO_" + prefix + name, "Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            if name in PBR:
                albedo, relief, tile, recolor, bright, rough = PBR[name]
                if new or REBUILD or RETUNE or mi.get_editor_property("parent") != photo:
                    MEL.set_material_instance_parent(mi, photo)
                    MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(color[0], color[1], color[2], 1))
                    # Clean, readable game look: the photo gives shape, the palette gives colour, contrast and bump stay soft.
                    recolor = max(recolor, STYLE_RECOLOR)
                    for key, value in (("Tile", tile), ("Roughness", rough), ("Metal", 0.0), ("Glow", glow), ("Bump", STYLE_BUMP),
                                       ("Recolor", recolor), ("Bright", bright), ("Contrast", STYLE_CONTRAST)):
                        MEL.set_material_instance_scalar_parameter_value(mi, key, value)
                    for key, path in (("Albedo", albedo), ("Relief", relief)):
                        MEL.set_material_instance_texture_parameter_value(mi, key, EAL.load_asset(path))
                    MEL.update_material_instance(mi)
                    EAL.save_loaded_asset(mi)
                    log("photo surface " + prefix + name)
                result[prefix + name] = mi
                continue
            master = drawn
            if new or REBUILD or RETUNE or mi.get_editor_property("parent") != master:
                MEL.set_material_instance_parent(mi, master)
                for key, value in (("Color", color), ("Second", second)):
                    MEL.set_material_instance_vector_parameter_value(mi, key, unreal.LinearColor(value[0], value[1], value[2], 1))
                for key, value in (("Tile", tile), ("Roughness", rough), ("Metal", metal), ("Glow", glow), ("Bump", 0.08 if rough < 0.3 and glow == 0 else 1.0)):
                    MEL.set_material_instance_scalar_parameter_value(mi, key, value)
                for key, end in (("Detail", "D"), ("Relief", "N")):
                    MEL.set_material_instance_texture_parameter_value(mi, key, EAL.load_asset("{}/Textures/T_LO_{}_{}".format(ROOT, tex, end)))
                MEL.update_material_instance(mi)
                EAL.save_loaded_asset(mi)
            result[prefix + name] = mi
    return result
