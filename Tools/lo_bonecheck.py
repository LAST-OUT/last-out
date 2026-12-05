"""LAST OUT: prints reference-pose bone transforms of the female body next to Quinn's (rig check after lo_female)."""
import unreal

BONES = ("hand_r", "index_metacarpal_r", "middle_metacarpal_r", "index_01_r", "root", "pelvis", "spine_01", "spine_05", "head", "thigh_l", "calf_l", "foot_l", "ball_l", "upperarm_l", "hand_l", "index_01_l")
for path in ("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple", "/Game/LastOut/Characters/Female/SKM_LO_FemaleReal"):
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    mod = unreal.SkeletonModifier()
    mod.set_skeletal_mesh(mesh)
    for bone in BONES:
        t = mod.get_bone_transform(bone, True)
        r = t.rotation.rotator()
        unreal.log("LOBUILD {} {:12s} loc ({:7.1f} {:7.1f} {:7.1f}) rot (r {:7.1f} p {:7.1f} y {:7.1f})".format(
            path.split("/")[-1][:14], bone, t.translation.x, t.translation.y, t.translation.z, r.roll, r.pitch, r.yaw))
