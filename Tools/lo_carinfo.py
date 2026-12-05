"""LAST OUT: print the pack car body materials' textures and the node feeding base colour (to recolour the paint)."""
import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
for path in ("Hatchback/M_Hatchback_Body", "SUV/M_SUV_Body", "Pickup/M_Pickup_Body"):
    mat = EAL.load_asset("/Game/VehicleVarietyPack/Materials/" + path)
    tex = [t.get_path_name() for t in MEL.get_used_textures(mat)]
    base = MEL.get_material_property_input_node(mat, unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.log("LOCAR {} tex={} base={}".format(path, tex, base.get_class().get_name() if base else "-"))
    if base:
        for n in MEL.get_inputs_for_material_expression(mat, base):
            unreal.log("LOCAR   in {}".format(n.get_class().get_name() if n else "-"))
