"""LAST OUT: varied paint on the pack cars (the owner's screenshots show red, white and other colours, not a lot of blue).
Copies each pack body material into /Game/LastOut/Materials/Cars, recolours only the blue paint pixels (lights, chrome and
trim keep their colour), makes one instance per paint colour and gives every car in the maps a colour picked from its name.
Run: UnrealEditor-Cmd LAST_OUT.uproject -run=pythonscript -script=Tools/lo_carpaint.py [-LOPaintOnly]
"""
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUT = "/Game/LastOut/Materials/Cars/"
# car mesh -> (pack body material, body slot)
CARS = {"SM_Hatchback": ("/Game/VehicleVarietyPack/Materials/Hatchback/M_Hatchback_Body", 0),
        "SM_SUV": ("/Game/VehicleVarietyPack/Materials/SUV/M_SUV_Body", 2),
        "SM_Pickup": ("/Game/VehicleVarietyPack/Materials/Pickup/M_Pickup_Body", 0)}
PAINT = {"Red": (0.55, 0.035, 0.03), "White": (0.78, 0.78, 0.74), "Cream": (0.7, 0.58, 0.36), "Teal": (0.04, 0.3, 0.3),
         "Grey": (0.22, 0.23, 0.24), "Blue": (0.05, 0.16, 0.45), "Mustard": (0.6, 0.38, 0.04), "Black": (0.03, 0.03, 0.035)}
ORDER = ["Red", "White", "Cream", "Red", "Teal", "Grey", "White", "Blue", "Mustard", "Black"]
MAPS = ("L_RavensGate_Slice", "L_Outskirts", "L_FrontEnd", "L_BlackPerch")
CODE = ("float m = saturate((C.b - max(C.r, C.g)) * 6.0);\n"
        "float l = dot(C.rgb, float3(0.3, 0.59, 0.11));\n"
        "return lerp(C.rgb, Paint * saturate(l * Gain), m);")
LINE = unreal.SystemLibrary.get_command_line()


def log(text):
    unreal.log("LOBUILD " + text)


def body(car, src):
    path = OUT + "M_LO_" + car[3:] + "Body"
    if EAL.does_asset_exist(path) and "-LORebuildPaint" not in LINE:
        return EAL.load_asset(path)
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mat = EAL.duplicate_asset(src, path)
    tex = MEL.get_material_property_input_node(mat, unreal.MaterialProperty.MP_BASE_COLOR)
    custom = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, tex.get_editor_property("material_expression_editor_x") + 300, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    ins = []
    for n in ("C", "Paint", "Gain"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        ins.append(ci)
    custom.set_editor_property("inputs", ins)
    paint = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 300)
    paint.set_editor_property("parameter_name", "Paint")
    paint.set_editor_property("default_value", unreal.LinearColor(0.05, 0.16, 0.45, 1))
    gain = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 450)
    gain.set_editor_property("parameter_name", "Gain")
    gain.set_editor_property("default_value", 4.0)
    MEL.connect_material_expressions(tex, "RGB", custom, "C")
    MEL.connect_material_expressions(paint, "", custom, "Paint")
    MEL.connect_material_expressions(gain, "", custom, "Gain")
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.recompile_material(mat)
    EAL.save_asset(path)
    return mat


def instances(car, parent):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    out = {}
    for name, rgb in PAINT.items():
        path = OUT + "MI_LO_" + car[3:] + "_" + name
        mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else tools.create_asset(path.split("/")[-1], OUT[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, parent)
        MEL.set_material_instance_vector_parameter_value(mi, "Paint", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1))
        MEL.set_material_instance_scalar_parameter_value(mi, "Gain", 4.0 if name not in ("White", "Cream") else 2.6)
        EAL.save_asset(path)
        out[name] = mi
    return out


def main():
    paints = {}
    for car, (src, slot) in CARS.items():
        paints[car] = (instances(car, body(car, src)), slot)
    if "-LOPaintOnly" in LINE:
        return
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for name in MAPS:
        path = "/Game/LastOut/Maps/" + name
        if not EAL.does_asset_exist(path) or not unreal.EditorLoadingAndSavingUtils.load_map(path):
            continue
        count = 0
        for a in eas.get_all_level_actors():
            for c in a.get_components_by_class(unreal.StaticMeshComponent):
                m = c.get_editor_property("static_mesh")
                if not m or m.get_name() not in paints:
                    continue
                mis, slot = paints[m.get_name()]
                key = sum(ord(ch) for ch in a.get_actor_label()) + count * 3
                c.set_material(slot, mis[ORDER[key % len(ORDER)]])
                count += 1
        log("{} cars painted {}".format(name, count))
        if count and not unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path):
            raise RuntimeError("save failed " + name)


main()
