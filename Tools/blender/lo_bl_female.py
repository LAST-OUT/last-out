"""LAST OUT: the realistic female body (owner's Character Creator 4 export) on the game's UE5 mannequin skeleton.

The CC4 export uses UE4 mannequin bone names (three spine bones). The game animates the UE5 skeleton (SK_Mannequin: five
spine bones, two neck bones, metacarpals). So this script:
  1. imports the UE5 Quinn armature (exported from the project) and the CC4 body;
  2. moves every Quinn bone onto the CC4 joints, keeping Quinn's bone roll so the game's animations bend the right way;
  3. renames and re-splits the CC4 skin weights onto Quinn's bones (spine and neck weights are shared out by height);
  4. drops the shape keys and the parts the game does not need (bra, underwear, tongue, tear lines);
  5. builds the clothes from the body itself: a shirt, trousers and boots are shells of the body pushed out a little,
     with metre-scaled UVs for tiling fabric; the body under them is removed so nothing pokes through;
  6. exports one FBX for UE (import it against SK_Mannequin).
Run: blender -b --factory-startup --python lo_bl_female.py -- <quinn.fbx> <cc_body.fbx> <out.fbx>
"""
import math
import sys
import bpy
import bmesh
from mathutils import Matrix, Vector

QUINN, CC, OUT = sys.argv[sys.argv.index("--") + 1:][:3]

# CC4 bone -> Quinn bone, for names that differ. "SPINE"/"NECK" weights are shared out by height.
RENAME = {
    "cc_base_pelvis": "pelvis",
    "spine_01": "SPINE", "spine_02": "SPINE", "spine_03": "SPINE",
    "cc_base_l_ribstwist": "SPINE", "cc_base_r_ribstwist": "SPINE", "cc_base_l_breast": "breast_l", "cc_base_r_breast": "breast_r",
    "neck_01": "NECK", "cc_base_necktwist02": "NECK",
}
for s in ("l", "r"):
    RENAME.update({
        "cc_base_{}_upperarmtwist02".format(s): "upperarm_twist_02_" + s,
        "cc_base_{}_forearmtwist01".format(s): "lowerarm_twist_02_" + s,
        "cc_base_{}_thightwist02".format(s): "thigh_twist_02_" + s,
        "cc_base_{}_calftwist02".format(s): "calf_twist_02_" + s,
        "cc_base_{}_elbowsharebone".format(s): "lowerarm_" + s,
        "cc_base_{}_kneesharebone".format(s): "calf_" + s,
        "cc_base_{}_toebasesharebone".format(s): "ball_" + s,
    })
    for toe in ("bigtoe1", "indextoe1", "midtoe1", "ringtoe1", "pinkytoe1"):
        RENAME["cc_base_{}_{}".format(s, toe)] = "ball_" + s
# CC4 bone whose position a Quinn bone takes (when the name differs).
PLACE = {"upperarm_twist_02_l": "cc_base_l_upperarmtwist02", "upperarm_twist_02_r": "cc_base_r_upperarmtwist02",
         "lowerarm_twist_02_l": "cc_base_l_forearmtwist01", "lowerarm_twist_02_r": "cc_base_r_forearmtwist01",
         "thigh_twist_02_l": "cc_base_l_thightwist02", "thigh_twist_02_r": "cc_base_r_thightwist02",
         "calf_twist_02_l": "cc_base_l_calftwist02", "calf_twist_02_r": "cc_base_r_calftwist02"}
SPINE = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head"]
CC_SPINE = ["spine_01", "spine_02", "spine_03", "neck_01", "head"]
# Which child a bone points at (its direction is turned onto the CC4 limb).
AIM = {}
for s in ("l", "r"):
    AIM.update({"clavicle_" + s: "upperarm_" + s, "upperarm_" + s: "lowerarm_" + s, "lowerarm_" + s: "hand_" + s,
                "hand_" + s: "middle_01_" + s, "thigh_" + s: "calf_" + s, "calf_" + s: "foot_" + s, "foot_" + s: "ball_" + s})
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        AIM["{}_01_{}".format(f, s)] = "{}_02_{}".format(f, s)
        AIM["{}_02_{}".format(f, s)] = "{}_03_{}".format(f, s)
        AIM["{}_metacarpal_{}".format(f, s)] = "{}_01_{}".format(f, s)
DROP = ("bra", "underwear_bottoms", "cc_base_eyeocclusion", "cc_base_tearline", "cc_base_tongue")
SKIN = {"head", "neck_01", "neck_02"}
OFFSET = {"Shirt": 0.01, "Pants": 0.008, "Boots": 0.013}
TANK_AND_SHORTS = True  # the look in the owner's screenshots; False gives the long sleeves and trousers
SHORTS_HEM = 0.38  # height of the shorts' hem, as a share of her height from the floor
CROP = 0.675  # the tank's hem (bottom of the ribs), as a share of her height: bare midriff below it
RIB = 3.0  # the tank's fabric repeats this much tighter across than down: a vertical rib
SHORTS_FLARE = 0.025  # loose shorts: how far (m) the legs stand off the thigh at the hem
SHORTS_BAND = (0.03, 0.003)  # waistband: depth below the top and how far it stands out (m)
DRAWSTRING = True  # two grey cords hanging from the front of the waistband
SHIRT_RELAX = 40  # smoothing passes on the shirt shell (0 = skin-tight)
PANTS_RELAX = 12  # smoothing passes on the shorts (0 = skin-tight)
GARMENT_DETAIL = True  # subdivide the garments once and give them a fabric edge (False: the plain shells)
BODY_DETAIL = True  # subdivide the bare body once, keeping its custom normals (False: the CC game mesh as exported)


def log(text):
    print("LOFEMALE " + text)


def imported(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    return [o for o in bpy.data.objects if o not in before]


bpy.ops.wm.read_factory_settings(use_empty=True)
q_objs = imported(QUINN)
q_arm = next(o for o in q_objs if o.type == "ARMATURE")
for o in q_objs:
    if o.type == "MESH":
        bpy.data.objects.remove(o)
cc_objs = imported(CC)
cc_arm = next(o for o in cc_objs if o.type == "ARMATURE" and len(o.data.bones) > 20)
for o in cc_objs:
    if o.type == "ARMATURE" and o is not cc_arm:
        bpy.data.objects.remove(o)
    elif o.type == "MESH" and o.name.split(".")[0] in DROP:
        bpy.data.objects.remove(o)
meshes = [o for o in bpy.data.objects if o.type == "MESH"]
# The CC4 file may face the other way from Quinn: turn it round so left is left.
bpy.context.view_layer.update()
q_left = (q_arm.matrix_world @ q_arm.data.bones["upperarm_l"].head_local).x
c_left = (cc_arm.matrix_world @ cc_arm.data.bones["upperarm_l"].head_local).x
q_front = (q_arm.matrix_world @ q_arm.data.bones["ball_l"].head_local - q_arm.matrix_world @ q_arm.data.bones["foot_l"].head_local).y
c_front = (cc_arm.matrix_world @ cc_arm.data.bones["ball_l"].head_local - cc_arm.matrix_world @ cc_arm.data.bones["foot_l"].head_local).y
log("left x quinn {:.3f} cc {:.3f}; toes y quinn {:.3f} cc {:.3f}".format(q_left, c_left, q_front, c_front))
if q_left * c_left < 0 or q_front * c_front < 0:
    turn = Matrix.Rotation(3.14159265, 4, "Z")
    cc_arm.matrix_world = turn @ cc_arm.matrix_world
    for m in meshes:
        if m.parent is None:
            m.matrix_world = turn @ m.matrix_world
    bpy.context.view_layer.update()
    log("turned the CC4 body round")
log("quinn bones {} cc bones {} meshes {}".format(len(q_arm.data.bones), len(cc_arm.data.bones), [m.name for m in meshes]))

# ---------------------------------------------------------------- 1. fit the skeleton
def rigid(m):
    """World matrix without the armature object's 0.01 scale: position in metres plus rotation only. (Scale left in
    here makes 'follow the parent' moves 100x too long.)"""
    loc, rot, _ = m.decompose()
    return Matrix.Translation(loc) @ rot.to_matrix().to_4x4()


cc_world = {b.name: rigid(cc_arm.matrix_world @ b.matrix_local) for b in cc_arm.data.bones}
q_world_old = {b.name: rigid(q_arm.matrix_world @ b.matrix_local) for b in q_arm.data.bones}
q_parent = {b.name: (b.parent.name if b.parent else None) for b in q_arm.data.bones}
q_local_old = {b.name: b.matrix_local.copy() for b in q_arm.data.bones}  # armature space, before fitting
order = [b.name for b in q_arm.data.bones]  # parents come first


def cc_head(name):
    src = PLACE.get(name, name)
    return cc_world[src].to_translation() if src in cc_world else None


# Spine and neck heads: Quinn's spacing laid along the CC4 spine.
def along(points, t):
    lengths = [(points[i + 1] - points[i]).length for i in range(len(points) - 1)]
    total = sum(lengths)
    d = t * total
    for i, seg in enumerate(lengths):
        if d <= seg or i == len(lengths) - 1:
            return points[i].lerp(points[i + 1], min(d / seg, 1.0) if seg else 0.0)
        d -= seg
    return points[-1]


q_sp = [q_world_old[n].to_translation() for n in SPINE]
q_len = [0.0]
for i in range(1, len(q_sp)):
    q_len.append(q_len[-1] + (q_sp[i] - q_sp[i - 1]).length)
cc_sp = [cc_world[n].to_translation() for n in CC_SPINE]
spine_heads = {n: along(cc_sp, q_len[i] / q_len[-1]) for i, n in enumerate(SPINE)}

new_world = {}
for name in order:
    old = q_world_old[name]
    parent = q_parent[name]
    if parent and parent in new_world:
        delta = new_world[parent] @ q_world_old[parent].inverted()
    else:
        delta = Matrix.Identity(4)
    follow = delta @ old
    head = spine_heads.get(name) or cc_head(name) or follow.to_translation()
    rot = follow.to_quaternion()
    new_world[name] = Matrix.Translation(head) @ rot.to_matrix().to_4x4()

# Second pass: turn each bone onto its CC4 limb (child direction), keeping Quinn's roll.
for name in order:
    child = AIM.get(name)
    if name in SPINE[:-1]:
        child = SPINE[SPINE.index(name) + 1]
    if not child or child not in new_world:
        continue
    old_dir = q_world_old[child].to_translation() - q_world_old[name].to_translation()
    new_dir = new_world[child].to_translation() - new_world[name].to_translation()
    if old_dir.length < 1e-6 or new_dir.length < 1e-6:
        continue
    swing = old_dir.normalized().rotation_difference(new_dir.normalized())
    rot = swing @ q_world_old[name].to_quaternion()
    if name.startswith("hand_"):
        # Direction alone leaves the palm free to face anywhere: turn the hand about its own axis so the knuckle line
        # (index to pinky) lies as Quinn's does, or every animation shows her palms turned out.
        s = name[-1]
        old_side = q_world_old["index_01_" + s].to_translation() - q_world_old["pinky_01_" + s].to_translation()
        new_side = new_world["index_01_" + s].to_translation() - new_world["pinky_01_" + s].to_translation()
        axis = new_dir.normalized()
        a = swing @ old_side
        a, b = a - axis * a.dot(axis), new_side - axis * new_side.dot(axis)
        if a.length > 1e-6 and b.length > 1e-6:
            roll = a.normalized().rotation_difference(b.normalized())
            log("{} palm roll {:.1f} deg".format(name, math.degrees(roll.angle)))
            rot = roll @ rot
    before = new_world[name]
    new_world[name] = Matrix.Translation(before.to_translation()) @ rot.to_matrix().to_4x4()
    # children that only followed this bone follow its turn too (metacarpals, twist bones)
    for other in order:
        if q_parent.get(other) == name and other not in AIM and other not in SPINE and cc_head(other) is None:
            new_world[other] = new_world[name] @ before.inverted() @ new_world[other]
        elif q_parent.get(other) == name and "twist" in other:
            # Twist bones placed on the CC4 limb keep their spot but must turn with the limb, or the skin they carry
            # bends differently from the bone when the rest pose is baked (straight arms, flared hands).
            turn_q = (new_world[name] @ before.inverted()).to_quaternion()
            new_world[other] = Matrix.Translation(new_world[other].to_translation()) @ (turn_q @ new_world[other].to_quaternion()).to_matrix().to_4x4()

bpy.context.view_layer.objects.active = q_arm
for o in bpy.context.selected_objects:
    o.select_set(False)
q_arm.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
inv = q_arm.matrix_world.inverted()
for name in order:
    eb = q_arm.data.edit_bones[name]
    length = eb.length
    eb.use_connect = False
    m = inv @ new_world[name]
    # keep unit scale in armature space
    loc, rot, _ = m.decompose()
    eb.matrix = Matrix.Translation(loc) @ rot.to_matrix().to_4x4()
    eb.length = length
# Breast bones (extra to SK_Mannequin; the game springs them, see LOBody.cpp): on the CC4 breast joints, below spine_05.
chest = q_arm.data.edit_bones["spine_05"]
for s in ("l", "r"):
    src = "cc_base_{}_breast".format(s)
    if src not in cc_world:
        continue
    eb = q_arm.data.edit_bones.new("breast_" + s)
    eb.parent = chest
    loc, _, _ = (inv @ cc_world[src]).decompose()
    eb.matrix = Matrix.Translation(loc) @ chest.matrix.to_quaternion().to_matrix().to_4x4()
    eb.length = chest.length * 0.4
    order.append("breast_" + s)
    q_parent["breast_" + s] = "spine_05"
bpy.ops.object.mode_set(mode="OBJECT")
log("fitted; pelvis {} head {}".format(tuple(round(v, 3) for v in new_world["pelvis"].to_translation()), tuple(round(v, 3) for v in new_world["head"].to_translation())))

# ---------------------------------------------------------------- 2. weights onto Quinn bones
q_names = set(order)
cc_parent = {b.name: (b.parent.name if b.parent else None) for b in cc_arm.data.bones}


def target(name):
    """Quinn bone (or SPINE/NECK) that a CC4 bone's weights go to."""
    seen = name
    while seen:
        if seen in RENAME:
            return RENAME[seen]
        if seen in q_names:
            return seen
        seen = cc_parent.get(seen)
    return "head"


spine_z = [(n, spine_heads[n].z) for n in SPINE[:5]]
neck_z = [(n, spine_heads[n].z) for n in ("neck_01", "neck_02")]


def share(z, chain):
    """Hat-function split of a weight among bones by height."""
    if z <= chain[0][1]:
        return {chain[0][0]: 1.0}
    if z >= chain[-1][1]:
        return {chain[-1][0]: 1.0}
    for (a, za), (b, zb) in zip(chain, chain[1:]):
        if za <= z <= zb:
            t = (z - za) / max(zb - za, 1e-6)
            return {a: 1 - t, b: t}
    return {chain[-1][0]: 1.0}


for mesh in meshes:
    bpy.context.view_layer.objects.active = mesh
    if mesh.data.shape_keys:
        mesh.shape_key_clear()
    groups = {g.index: g.name for g in mesh.vertex_groups}
    weights = []
    mw = mesh.matrix_world
    for v in mesh.data.vertices:
        acc = {}
        z = (mw @ v.co).z
        for g in v.groups:
            if g.weight <= 0:
                continue
            t = target(groups[g.group])
            parts = share(z, spine_z) if t == "SPINE" else share(z, neck_z) if t == "NECK" else {t: 1.0}
            for bone, f in parts.items():
                acc[bone] = acc.get(bone, 0.0) + g.weight * f
        weights.append(acc)
    for g in list(mesh.vertex_groups):
        mesh.vertex_groups.remove(g)
    made = {}
    for i, acc in enumerate(weights):
        top = sorted(acc.items(), key=lambda kv: -kv[1])[:8]
        total = sum(w for _, w in top) or 1.0
        for bone, w in top:
            if bone not in made:
                made[bone] = mesh.vertex_groups.new(name=bone)
            made[bone].add([i], w / total, "REPLACE")
    mod = next((m for m in mesh.modifiers if m.type == "ARMATURE"), None) or mesh.modifiers.new("Armature", "ARMATURE")
    mod.object = q_arm
    world = mesh.matrix_world.copy()
    mesh.parent = q_arm
    mesh.matrix_world = world
    log("weights {}: {} verts, {} bones".format(mesh.name, len(weights), len(made)))
bpy.data.objects.remove(cc_arm)

# ---------------------------------------------------------------- 2b. Quinn's rest pose
# The CC4 body stands with its arms higher than Quinn's A-pose. The game's hand signs and aim code are written against
# Quinn's rest, so pose every bone to Quinn's rest rotation (joints stay on the CC4 body), bake that into the meshes
# and make it the new rest.
bpy.context.view_layer.objects.active = q_arm
bpy.ops.object.mode_set(mode="POSE")
rest_arm = {b.name: b.matrix_local.copy() for b in q_arm.data.bones}
posed = {}
for name in order:
    parent = q_parent[name]
    if parent and parent in posed:
        head = (posed[parent] @ rest_arm[parent].inverted() @ rest_arm[name]).to_translation()
    else:
        head = rest_arm[name].to_translation()
    if name not in q_local_old:  # bones Quinn does not have ride along with their parent
        m = posed[parent] @ rest_arm[parent].inverted() @ rest_arm[name]
    else:
        m = Matrix.Translation(head) @ q_local_old[name].to_quaternion().to_matrix().to_4x4()
    q_arm.pose.bones[name].matrix = m
    bpy.context.view_layer.update()
    posed[name] = m
bpy.ops.object.mode_set(mode="OBJECT")
for mesh in meshes:
    bpy.context.view_layer.objects.active = mesh
    mod = next(m for m in mesh.modifiers if m.type == "ARMATURE")
    bpy.ops.object.modifier_apply(modifier=mod.name)
bpy.context.view_layer.objects.active = q_arm
bpy.ops.object.mode_set(mode="POSE")
bpy.ops.pose.select_all(action="SELECT")
bpy.ops.pose.armature_apply(selected=False)
bpy.ops.object.mode_set(mode="OBJECT")
for mesh in meshes:
    mesh.modifiers.new("Armature", "ARMATURE").object = q_arm
log("baked into Quinn's rest pose")

# ---------------------------------------------------------------- 3. clothes from the body
body = next(m for m in meshes if m.name.startswith("cc_base_body"))
zs = [(body.matrix_world @ v.co).z for v in body.data.vertices]
floor, top = min(zs), max(zs)
height = top - floor
boot_top = floor + 0.17 * height / 1.72
gi = {g.index: g.name for g in body.vertex_groups}


def kind(v, z):
    best, w = None, 0.0
    for g in v.groups:
        if g.weight > w:
            best, w = gi[g.group], g.weight
    if best is None:
        return "Skin"
    if best in SKIN or best.startswith(("hand_", "thumb_", "index_", "middle_", "ring_", "pinky_")):
        return "Skin"
    if best.startswith(("foot_", "ball_")) or (best.startswith("calf") and z < boot_top):
        return "Boots"
    if TANK_AND_SHORTS:
        # Owner's screenshots: a tank top (bare arms) and shorts that end at mid-thigh (bare knees and shins).
        if best.startswith(("upperarm", "lowerarm")):
            return "Skin"
        if best.startswith("calf") or (best.startswith("thigh") and z < floor + SHORTS_HEM * height):
            return "Skin"
    if best.startswith(("pelvis", "thigh", "calf")):
        return "Pants"
    if TANK_AND_SHORTS and z < floor + CROP * height:
        return "Skin"  # cropped top: the midriff between the tank and the shorts is bare
    return "Shirt"


vkind = [kind(v, (body.matrix_world @ v.co).z) for v in body.data.vertices]
vz = [(body.matrix_world @ v.co).z for v in body.data.vertices]
# The top hangs a few cm over the waistband, so no skin shows between the two when she bends.
pants_top = max(z for z, k in zip(vz, vkind) if k == "Pants")
skin_mats = {i for i, m in enumerate(body.data.materials) if m and ("Nails" in m.name or "Eyelash" in m.name or "Head" in m.name)}
scale = body.matrix_world.to_scale().x


def loose_shorts(bm, dup):
    """Owner's close-up: loose shorts that stand off the thigh toward the hem, a raised waistband and a grey
    drawstring at the front. Works in world metres; returns the drawstring's faces."""
    mw = dup.matrix_world
    mwi = mw.inverted()
    world = {v: mw @ v.co for v in bm.verts}
    cx = sum(p.x for p in world.values()) / max(1, len(world))
    ztop = max(p.z for p in world.values())
    zhem = min(p.z for p in world.values())
    # The crotch: lowest point of the shorts near the middle; below it the legs are apart.
    mid = [p.z for p in world.values() if abs(p.x - cx) < 0.015]
    crotch = min(mid) if mid else zhem + 0.1
    # Centre of each leg per 1 cm slice, so every leg vertex can move straight out from its own leg.
    sums = {}
    for v, p in world.items():
        if p.z < crotch + 0.04:
            key = (p.x > cx, int(p.z * 100))
            s = sums.setdefault(key, [0.0, 0.0, 0])
            s[0] += p.x
            s[1] += p.y
            s[2] += 1
    for v, p in world.items():
        if p.z >= crotch + 0.04:
            continue
        s = sums[(p.x > cx, int(p.z * 100))]
        d = Vector((p.x - s[0] / s[2], p.y - s[1] / s[2], 0.0))
        if d.length < 1e-5:
            continue
        d.normalize()
        t = min(1.0, max(0.0, (crotch + 0.04 - p.z) / max(0.01, crotch + 0.04 - zhem)))
        amt = SHORTS_FLARE * t ** 1.5
        if (d.x > 0) != (p.x > cx):
            amt *= 0.35  # the inner thigh stands off less, so the legs do not run into each other
        p = p + d * amt
        world[v] = p
        v.co = mwi @ p
    bm.normal_update()
    # The waistband: the top edge sits higher at the back than at the front, so measure it round the body (24 bearings
    # about the hips' centre) and raise the band just under it all the way round.
    band, out = SHORTS_BAND
    hips = [p for p in world.values() if p.z > crotch + 0.1]
    cy = sum(p.y for p in hips) / max(1, len(hips))

    def bearing(p):
        return int((math.atan2(p.y - cy, p.x - cx) + math.pi) / (2 * math.pi) * 24) % 24
    rim = {}
    for p in hips:
        b = bearing(p)
        rim[b] = max(rim.get(b, -9.0), p.z)
    for v, p in world.items():
        if p.z > crotch + 0.1 and p.z > rim[bearing(p)] - band:
            v.co += v.normal * (out / scale)
    if not DRAWSTRING:
        return set()
    # Two cords tied at the front centre of the waistband (front is -Y: her nose is the lowest Y on the head), hanging
    # down and slightly apart.
    front = [p for p in hips if abs(p.x - cx) < 0.03 and p.y < cy]
    ztop = max(p.z for p in front)
    yfront = min(p.y for p in front if p.z > ztop - 0.02) - out - 0.004
    dl = bm.verts.layers.deform.verify()
    pelvis = next(g.index for g in dup.vertex_groups if g.name.startswith("pelvis"))
    faces = set()
    for side in (-1, 1):
        length = 0.11 + 0.015 * (side > 0)
        tilt = Matrix.Rotation(math.radians(7 * side), 4, "Y") @ Matrix.Rotation(math.radians(-8), 4, "X")  # the lower ends swing forward (-Y) off the legs
        # centred far enough forward that the tilted top still starts at the knot, not inside the band
        at = Vector((cx + 0.008 * side, yfront - math.sin(math.radians(8)) * length * 0.5, ztop - 0.02 - length * 0.5))
        made = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=6, radius1=0.0035, radius2=0.003,
                                     depth=length, matrix=Matrix.Translation(at) @ tilt)
        verts = made["verts"]
        bmesh.ops.transform(bm, matrix=mwi, verts=verts)
        for v in verts:
            v[dl].clear()
            v[dl][pelvis] = 1.0
            faces.update(v.link_faces)
    # the knot: a short thick ring where the cords meet the band
    made = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=8, radius1=0.007, radius2=0.007,
                                 depth=0.008, matrix=Matrix.Translation(Vector((cx, yfront + 0.002, ztop - 0.02)))
                                 @ Matrix.Rotation(math.radians(90), 4, "X"))
    bmesh.ops.transform(bm, matrix=mwi, verts=made["verts"])
    for v in made["verts"]:
        v[dl].clear()
        v[dl][pelvis] = 1.0
        faces.update(v.link_faces)
    # Creased cap rims: the garment's smoothing subdivision would otherwise round the short cords into points.
    crease = bm.edges.layers.float.get("crease_edge") or bm.edges.layers.float.new("crease_edge")
    for f in faces:
        if len(f.verts) > 4:
            for e in f.edges:
                e[crease] = 1.0
    bm.normal_update()
    log("shorts: crotch {:.3f} top {:.3f} hem {:.3f}, cord faces {}".format(crotch, ztop, zhem, len(faces)))
    return faces


def shell(name):
    dup = body.copy()
    dup.data = body.data.copy()
    dup.name = "LO_" + name
    bpy.context.collection.objects.link(dup)
    bm = bmesh.new()
    bm.from_mesh(dup.data)
    bm.verts.ensure_lookup_table()
    keep = []
    for f in bm.faces:
        ks = [vkind[v.index] for v in f.verts]
        if f.material_index in skin_mats:
            continue
        # faces on a seam go to the garment so cuffs and waistbands overlap the next piece
        if name in ks or (name == "Shirt" and not TANK_AND_SHORTS and all(k == "Pants" and vz[v.index] > pants_top - 0.06 for k, v in zip(ks, f.verts))):
            keep.append(f)
    drop = [f for f in bm.faces if f not in set(keep)]
    bmesh.ops.delete(bm, geom=drop, context="FACES")
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context="VERTS")
    if name == "Shirt":
        # The CC body is split along UV seams (the nipples are islands): weld it so the top is one surface, then close
        # any small holes left (collar, cuffs and hem are big).
        bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.0005 / scale)
        bmesh.ops.holes_fill(bm, edges=bm.edges[:], sides=24)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    if TANK_AND_SHORTS and name in ("Shirt", "Pants"):
        # Openings follow the skin-weight borders, which zig-zag: even them out along the edge so armholes and hems
        # read as cut fabric. Only verts on the opening move, and only along it.
        edge = [v for v in bm.verts if v.is_boundary]
        for _ in range(12):
            target = {}
            for v in edge:
                ring = [e.other_vert(v) for e in v.link_edges if e.is_boundary]
                if len(ring) == 2:
                    target[v] = (ring[0].co + ring[1].co) * 0.5
            for v, p in target.items():
                v.co = v.co.lerp(p, 0.5)
    bm.normal_update()
    off = OFFSET[name] / scale
    for v in bm.verts:
        v.co += v.normal * off
    if name == "Shirt":
        # A real top hangs over the body instead of following every curve: relax it (cuffs and collar stay put) so
        # it reads as fabric, then push it back out by what relaxing took in. The body under it is removed anyway.
        mw3 = dup.matrix_world
        rot3 = mw3.to_3x3().normalized()
        # Chest: the front of the torso from under the bust to below the collar. There the top spans like a membrane
        # (no cleavage, no nipples), keeping only part of the bust's volume.
        chest = [v for v in bm.verts if not v.is_boundary
                 and floor + 0.60 * height < (mw3 @ v.co).z < floor + 0.80 * height and (rot3 @ v.normal).y > -0.35]  # the body faces +Y here
        orig = {v: v.co.copy() for v in chest}
        for _ in range(SHIRT_RELAX * 4):
            bmesh.ops.smooth_vert(bm, verts=chest, factor=0.6, use_axis_x=True, use_axis_y=True, use_axis_z=True)
        bm.normal_update()
        # Give back part of the volume, as a blurred field so small detail (nipples) does not come back with it.
        give = {v: max(0.0, (orig[v] - v.co).dot(v.normal)) for v in chest}
        raw = dict(give)  # a little of the unblurred shape comes back too: a soft outline under the fabric
        for _ in range(30):
            give = {v: 0.5 * d + 0.5 * sum(give.get(e.other_vert(v), d) for e in v.link_edges) / max(1, len(v.link_edges))
                    for v, d in give.items()}
        for v in chest:
            v.co += v.normal * (give[v] * 0.45 + raw[v] * 0.22)
        inner = [v for v in bm.verts if not v.is_boundary]
        for _ in range(SHIRT_RELAX // 2):
            bmesh.ops.smooth_vert(bm, verts=inner, factor=0.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
        bm.normal_update()
        for v in inner:  # what plain relaxing took in elsewhere goes back out, so the top does not sink into the body
            v.co += v.normal * (OFFSET[name] * 0.4 / scale)
        for v in bm.verts:  # where it hangs over the waistband it sits clear of the trousers
            z = (mw3 @ v.co).z
            if z < pants_top + 0.03:
                v.co += v.normal * (0.009 * min(1.0, (pants_top + 0.03 - z) / 0.03) / scale)
    if TANK_AND_SHORTS and name in ("Shirt", "Pants"):
        # Straight hems: the weight border zig-zags, so cut the shorts' legs and the top's lower edge by a level plane.
        mwh = dup.matrix_world
        hem = floor + SHORTS_HEM * height if name == "Pants" else floor + CROP * height
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], dist=0.0001 / scale,
                               plane_co=mwh.inverted() @ Vector((0.0, 0.0, hem)),
                               plane_no=(mwh.inverted().to_3x3() @ Vector((0.0, 0.0, 1.0))).normalized(), clear_inner=True)
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
    if name == "Pants" and PANTS_RELAX:
        # Like the top: shorts hang over the body instead of tracing it (no crotch or buttock crease); after the hem
        # cut, so the hem is the fixed edge, then go back out.
        inner = [v for v in bm.verts if not v.is_boundary]
        for _ in range(PANTS_RELAX):
            bmesh.ops.smooth_vert(bm, verts=inner, factor=0.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
        bm.normal_update()
        for v in inner:
            v.co += v.normal * (OFFSET[name] * 0.9 / scale)  # enough that the thigh skin at the hem stays under
    cord = set()
    if name == "Pants" and TANK_AND_SHORTS:
        cord = loose_shorts(bm, dup)
    # metre-scaled box projection for tiling fabric
    uv = bm.loops.layers.uv.verify()
    mw = dup.matrix_world
    rib = RIB if TANK_AND_SHORTS and name == "Shirt" else 1.0
    for f in bm.faces:
        n = (mw.to_3x3() @ f.normal)
        ax = max(range(3), key=lambda i: abs(n[i]))
        for loop in f.loops:
            p = mw @ loop.vert.co
            loop[uv].uv = (p.y * rib, p.z) if ax == 0 else (p.x * rib, p.z) if ax == 1 else (p.x, p.y)
    for f in bm.faces:
        f.material_index = 1 if f in cord else 0
    bm.to_mesh(dup.data)
    bm.free()
    # The CC body carries custom normals (its anatomy is partly in them); the garment shades from its own shape.
    bpy.context.view_layer.objects.active = dup
    for o in bpy.context.selected_objects:
        o.select_set(False)
    dup.select_set(True)
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
    for poly in dup.data.polygons:
        poly.use_smooth = True
    if GARMENT_DETAIL:
        # The body is a game mesh (about half the male's density): the garments get one smoothing subdivision (weights
        # and UVs are carried over) and a thin fabric edge, so hems, armholes and folds read round and clean.
        sub = dup.modifiers.new("Sub", "SUBSURF")
        sub.levels = sub.render_levels = 1
        sub.uv_smooth = "PRESERVE_BOUNDARIES"
        bpy.ops.object.modifier_move_to_index(modifier=sub.name, index=0)
        bpy.ops.object.modifier_apply(modifier=sub.name)
        sol = dup.modifiers.new("Thick", "SOLIDIFY")
        sol.thickness = 0.004 / scale
        sol.offset = -1.0
        sol.use_rim = True
        sol.thickness_clamp = 1.0  # even offset threw a boot vertex a metre out at a degenerate corner
        bpy.ops.object.modifier_move_to_index(modifier=sol.name, index=0)
        bpy.ops.object.modifier_apply(modifier=sol.name)
    dup.select_set(False)
    keep = [p.material_index for p in dup.data.polygons]  # materials.clear() resets every face to slot 0
    dup.data.materials.clear()
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    dup.data.materials.append(mat)
    if name == "Pants" and TANK_AND_SHORTS and DRAWSTRING:
        dup.data.materials.append(bpy.data.materials.get("Cord") or bpy.data.materials.new("Cord"))
        for p, i in zip(dup.data.polygons, keep):
            p.material_index = i
    log("shell {}: {} faces".format(name, len(dup.data.polygons)))
    return dup


pieces = [shell(n) for n in ("Shirt", "Pants", "Boots")]
# Remove the body under the clothes (keep a border row so no gap shows at cuffs).
bm = bmesh.new()
bm.from_mesh(body.data)
hidden = [f for f in bm.faces if f.material_index not in skin_mats and all(vkind[v.index] != "Skin" for v in f.verts)
          and not any(vkind[e.other_vert(v).index] == "Skin" for v in f.verts for e in v.link_edges)]
bmesh.ops.delete(bm, geom=hidden, context="FACES")
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
bm.to_mesh(body.data)
bm.free()
log("body left {} faces".format(len(body.data.polygons)))
# drop material slots the body no longer uses
used = {p.material_index for p in body.data.polygons}
bpy.context.view_layer.objects.active = body
for i in reversed(range(len(body.data.materials))):
    if i not in used:
        body.active_material_index = i
        bpy.ops.object.material_slot_remove()

if BODY_DETAIL:
    # One smoothing subdivision for the bare skin too (arms, legs, face silhouette), keeping the CC normals.
    for o in bpy.context.selected_objects:
        o.select_set(False)
    body.select_set(True)
    bpy.context.view_layer.objects.active = body
    sub = body.modifiers.new("Sub", "SUBSURF")
    sub.levels = sub.render_levels = 1
    sub.uv_smooth = "PRESERVE_BOUNDARIES"
    if hasattr(sub, "use_custom_normals"):
        sub.use_custom_normals = True
    bpy.ops.object.modifier_move_to_index(modifier=sub.name, index=0)
    bpy.ops.object.modifier_apply(modifier=sub.name)
    body.select_set(False)
    log("body subdivided: {} verts".format(len(body.data.vertices)))

# ---------------------------------------------------------------- 4. export
# The importer made Quinn's "root" bone the armature object: keep that name so UE reads it back as the root bone.
q_arm.name = "root"
for o in bpy.data.objects:
    o.select_set(o.type in ("MESH", "ARMATURE"))
bpy.context.view_layer.objects.active = q_arm
bpy.ops.export_scene.fbx(filepath=OUT, use_selection=True, add_leaf_bones=False, bake_anim=False,
                         mesh_smooth_type="FACE", armature_nodetype="NULL", use_armature_deform_only=False)
log("exported " + OUT)
