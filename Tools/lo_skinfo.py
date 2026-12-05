"""LAST OUT: lists a skeletal mesh's material slots and what they hold. -LOMesh=/Game/X/SKM_Y"""
import unreal

line = unreal.SystemLibrary.get_command_line()
path = line.split("-LOMesh=")[1].split(" ")[0] if "-LOMesh=" in line else "/Game/LastOut/Characters/Female/SKM_LO_FemaleReal"
mesh = unreal.EditorAssetLibrary.load_asset(path)
for i, m in enumerate(mesh.get_editor_property("materials")):
    mat = m.get_editor_property("material_interface")
    unreal.log("LOSK {} {} {}".format(i, m.get_editor_property("material_slot_name"), mat.get_path_name() if mat else "None"))
