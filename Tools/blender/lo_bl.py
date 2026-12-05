"""LAST OUT Blender kit: model in game units, paint with procedural wear, bake, preview, export.

Coordinates are given the game's way: centimetres, +X is the side people use, +Y is the game's right, Z up.
Blender itself is metres with +Y flipped; the kit does the conversion so scripts read like the Geometry Script ones.
Every model is baked onto one UV set: <Short>_C.png (colour, glow mask in alpha), <Short>_N.png, <Short>_ORM.png.
"""
import math
import os

import bpy
import bmesh
from mathutils import Euler, Vector, noise

TEX = 1024


def v(x, y, z):
    return Vector((x / 100.0, -y / 100.0, z / 100.0))


def rot(yaw=0.0, pitch=0.0, roll=0.0):
    # Game yaw turns +X toward +Y; with Y flipped that is a negative turn about Blender Z.
    return Euler((math.radians(roll), math.radians(pitch), -math.radians(yaw)), "XYZ")


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    return scene


# ---------------------------------------------------------------- paints

def _n(tree, kind, x=0, y=0, **inputs):
    node = tree.nodes.new(kind)
    node.location = (x, y)
    for key, value in inputs.items():
        node.inputs[key].default_value = value
    return node


def paint(name, color, rough=0.6, metal=0.0, wear=0.35, bare=(0.55, 0.55, 0.53), grime=0.4, bump=0.25, scale=6.0, glow=0.0, stripes=None,
          weave=0.0, grain=0.0):
    """A worn paint: colour broken up by grime, bare metal on the edges, fine bump.
    glow > 0 marks it as a light (alpha of the colour map, scaled in the game by the Glow value).
    stripes = (color, width_cm, axis) paints hazard bands along an object axis."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    t = mat.node_tree
    t.nodes.clear()
    out = _n(t, "ShaderNodeOutputMaterial", 1400, 0)
    bsdf = _n(t, "ShaderNodeBsdfPrincipled", 1100, 0)
    t.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    coord = _n(t, "ShaderNodeTexCoord", -900, 0)
    # Grime: large soft noise darkens and roughens
    gn = _n(t, "ShaderNodeTexNoise", -650, 300, Scale=scale * 0.35, Detail=6.0, Roughness=0.6)
    t.links.new(coord.outputs["Object"], gn.inputs["Vector"])
    gr = _n(t, "ShaderNodeMapRange", -420, 300, **{"From Min": 0.35, "From Max": 0.75, "To Min": 0.0, "To Max": grime})
    t.links.new(gn.outputs["Fac"], gr.inputs["Value"])
    # Edges: the bevel normal leans away from the face normal on corners
    bev = _n(t, "ShaderNodeBevel", -650, -100)
    bev.samples = 8
    bev.inputs["Radius"].default_value = 0.006
    geo = _n(t, "ShaderNodeNewGeometry", -650, -300)
    dot = _n(t, "ShaderNodeVectorMath", -420, -150)
    dot.operation = "DOT_PRODUCT"
    t.links.new(bev.outputs["Normal"], dot.inputs[0])
    t.links.new(geo.outputs["Normal"], dot.inputs[1])
    en = _n(t, "ShaderNodeTexNoise", -650, -500, Scale=scale * 4.0, Detail=4.0)
    t.links.new(coord.outputs["Object"], en.inputs["Vector"])
    edge = _n(t, "ShaderNodeMath", -200, -150)
    edge.operation = "SUBTRACT"
    edge.inputs[0].default_value = 1.0
    t.links.new(dot.outputs["Value"], edge.inputs[1])
    edge2 = _n(t, "ShaderNodeMath", -20, -150)
    edge2.operation = "MULTIPLY"
    edge2.inputs[1].default_value = 18.0 * wear
    t.links.new(edge.outputs["Value"], edge2.inputs[0])
    chip = _n(t, "ShaderNodeMath", 160, -150)
    chip.operation = "MULTIPLY"
    t.links.new(edge2.outputs["Value"], chip.inputs[0])
    t.links.new(en.outputs["Fac"], chip.inputs[1])
    wmask = _n(t, "ShaderNodeMapRange", 340, -150, **{"From Min": 0.45, "From Max": 0.6})
    t.links.new(chip.outputs["Value"], wmask.inputs["Value"])
    # Colour
    base = _n(t, "ShaderNodeRGB", -420, 600)
    base.outputs[0].default_value = (*color, 1.0)
    col = base.outputs[0]
    if stripes:
        sc, width, axis = stripes
        sep = _n(t, "ShaderNodeSeparateXYZ", -420, 800)
        t.links.new(coord.outputs["Object"], sep.inputs[0])
        add = _n(t, "ShaderNodeMath", -250, 800)
        add.operation = "ADD"
        t.links.new(sep.outputs["X"], add.inputs[0])
        t.links.new(sep.outputs[axis.upper()], add.inputs[1])
        wave = _n(t, "ShaderNodeMath", -100, 800)
        wave.operation = "PINGPONG"
        wave.inputs[1].default_value = width / 100.0
        t.links.new(add.outputs[0], wave.inputs[0])
        step = _n(t, "ShaderNodeMath", 50, 800)
        step.operation = "GREATER_THAN"
        step.inputs[1].default_value = width / 200.0
        t.links.new(wave.outputs[0], step.inputs[0])
        two = _n(t, "ShaderNodeRGB", 50, 950)
        two.outputs[0].default_value = (*sc, 1.0)
        mixs = _n(t, "ShaderNodeMix", 220, 700)
        mixs.data_type = "RGBA"
        t.links.new(step.outputs[0], mixs.inputs["Factor"])
        t.links.new(col, mixs.inputs[6])
        t.links.new(two.outputs[0], mixs.inputs[7])
        col = mixs.outputs[2]
    dirt = _n(t, "ShaderNodeMix", 420, 500)
    dirt.data_type = "RGBA"
    dirt.blend_type = "MULTIPLY"
    dirt.inputs[7].default_value = (0.35, 0.3, 0.24, 1.0)
    t.links.new(gr.outputs["Result"], dirt.inputs["Factor"])
    t.links.new(col, dirt.inputs[6])
    bare_rgb = _n(t, "ShaderNodeRGB", 420, 300)
    bare_rgb.outputs[0].default_value = (*bare, 1.0)
    final = _n(t, "ShaderNodeMix", 650, 400)
    final.data_type = "RGBA"
    t.links.new(wmask.outputs["Result"], final.inputs["Factor"])
    t.links.new(dirt.outputs[2], final.inputs[6])
    t.links.new(bare_rgb.outputs[0], final.inputs[7])
    t.links.new(final.outputs[2], bsdf.inputs["Base Color"])
    # Roughness and metal
    r = _n(t, "ShaderNodeMapRange", 650, 100, **{"To Min": rough, "To Max": min(1.0, rough + 0.25)})
    t.links.new(gr.outputs["Result"], r.inputs["Value"])
    rmix = _n(t, "ShaderNodeMix", 850, 100, **{"B": 0.35})
    rmix.data_type = "FLOAT"
    rmix.inputs[3].default_value = 0.35
    t.links.new(wmask.outputs["Result"], rmix.inputs["Factor"])
    t.links.new(r.outputs["Result"], rmix.inputs[2])
    t.links.new(rmix.outputs[0], bsdf.inputs["Roughness"])
    mmix = _n(t, "ShaderNodeMix", 850, -80)
    mmix.data_type = "FLOAT"
    mmix.inputs[2].default_value = metal
    mmix.inputs[3].default_value = 1.0
    t.links.new(wmask.outputs["Result"], mmix.inputs["Factor"])
    t.links.new(mmix.outputs[0], bsdf.inputs["Metallic"])
    # Fine bump, plus a cloth weave or a wood grain when asked
    bn = _n(t, "ShaderNodeTexNoise", 600, -400, Scale=scale * 30.0, Detail=3.0)
    t.links.new(coord.outputs["Object"], bn.inputs["Vector"])
    bp = _n(t, "ShaderNodeBump", 850, -350, Strength=bump, Distance=0.002)
    height = bn.outputs["Fac"]
    if weave or grain:
        waves = []
        for i, axis in enumerate(("X", "Y") if weave else ("Z",)):
            w = _n(t, "ShaderNodeTexWave", 300, -700 - i * 200, Scale=weave or grain, Distortion=0.6 if weave else 7.0, Detail=2.0 if weave else 4.0)
            w.wave_type = "BANDS"
            w.bands_direction = axis
            t.links.new(coord.outputs["Object"], w.inputs["Vector"])
            waves.append(w.outputs["Fac"])
        pattern = waves[0]
        if len(waves) == 2:
            mul = _n(t, "ShaderNodeMath", 480, -750)
            mul.operation = "MULTIPLY"
            t.links.new(waves[0], mul.inputs[0])
            t.links.new(waves[1], mul.inputs[1])
            pattern = mul.outputs[0]
        add = _n(t, "ShaderNodeMath", 650, -600)
        add.operation = "MULTIPLY_ADD"
        add.inputs[1].default_value = 0.35
        t.links.new(height, add.inputs[0])
        t.links.new(pattern, add.inputs[2])
        height = add.outputs[0]
        # The pattern shades the colour too: threads and grain lines read darker
        shade = _n(t, "ShaderNodeMapRange", 650, 650, **{"To Min": 0.72 if grain else 0.82, "To Max": 1.0})
        t.links.new(pattern, shade.inputs["Value"])
        tone = _n(t, "ShaderNodeMix", 820, 520)
        tone.data_type = "RGBA"
        tone.blend_type = "MULTIPLY"
        tone.inputs["Factor"].default_value = 1.0
        t.links.new(final.outputs[2], tone.inputs[6])
        t.links.new(shade.outputs["Result"], tone.inputs[7])
        t.links.new(tone.outputs[2], bsdf.inputs["Base Color"])
    t.links.new(height, bp.inputs["Height"])
    t.links.new(bp.outputs["Normal"], bsdf.inputs["Normal"])
    if glow > 0:
        bsdf.inputs["Emission Color"].default_value = (*color, 1.0)
        bsdf.inputs["Emission Strength"].default_value = glow
    mat["lo_color"] = final.outputs[2].node.name
    mat["lo_glow"] = 1.0 if glow > 0 else 0.0
    return mat


PAINTS = {}


def paints():
    """The house palette. Shared by every model so the world reads as one set."""
    if PAINTS:
        return PAINTS
    for key, args in {
        "Olive": dict(color=(0.11, 0.13, 0.06), rough=0.55, wear=0.45),
        "OliveDark": dict(color=(0.05, 0.06, 0.03), rough=0.6, wear=0.35),
        "Sand": dict(color=(0.42, 0.33, 0.2), rough=0.7, wear=0.3),
        "Steel": dict(color=(0.32, 0.33, 0.34), rough=0.38, metal=1.0, wear=0.15, grime=0.3),
        "DarkSteel": dict(color=(0.07, 0.075, 0.08), rough=0.45, metal=0.8, wear=0.3),
        "Black": dict(color=(0.02, 0.02, 0.022), rough=0.6, wear=0.2),
        "Yellow": dict(color=(0.8, 0.5, 0.04), rough=0.5, wear=0.5),
        "Hazard": dict(color=(0.8, 0.5, 0.04), rough=0.5, wear=0.5, stripes=((0.02, 0.02, 0.02), 6.0, "z")),
        "Red": dict(color=(0.45, 0.03, 0.02), rough=0.45, wear=0.3),
        "Blue": dict(color=(0.03, 0.09, 0.3), rough=0.45, wear=0.3),
        "Green": dict(color=(0.05, 0.3, 0.06), rough=0.45, wear=0.3),
        "Purple": dict(color=(0.22, 0.05, 0.32), rough=0.45, wear=0.3),
        "Brass": dict(color=(0.75, 0.52, 0.2), rough=0.3, metal=1.0, wear=0.1, grime=0.5),
        "Rubber": dict(color=(0.015, 0.015, 0.015), rough=0.85, wear=0.0, bump=0.4),
        "Glass": dict(color=(0.05, 0.07, 0.08), rough=0.08, wear=0.0, grime=0.25, bump=0.02),
        "Paper": dict(color=(0.62, 0.58, 0.48), rough=0.9, wear=0.0, grime=0.5),
        "LampGreen": dict(color=(0.1, 1.0, 0.25), rough=0.3, wear=0.0, grime=0.0, glow=4.0),
        "LampRed": dict(color=(1.0, 0.08, 0.04), rough=0.3, wear=0.0, grime=0.0, glow=4.0),
        "LampAmber": dict(color=(1.0, 0.55, 0.1), rough=0.3, wear=0.0, grime=0.0, glow=4.0),
        "Concrete": dict(color=(0.36, 0.34, 0.31), rough=0.9, wear=0.0, grime=0.6, bump=0.5),
        # Field kit: cloth, earth, timber, rough concrete
        "Burlap": dict(color=(0.27, 0.215, 0.135), rough=0.95, wear=0.0, grime=0.75, bump=0.5, weave=110.0),
        "BurlapOlive": dict(color=(0.12, 0.12, 0.065), rough=0.95, wear=0.0, grime=0.5, bump=0.5, weave=110.0),
        "Liner": dict(color=(0.4, 0.36, 0.28), rough=0.92, wear=0.0, grime=0.65, bump=0.4, weave=150.0),
        "Earth": dict(color=(0.17, 0.13, 0.085), rough=0.98, wear=0.0, grime=0.6, bump=0.9, scale=3.0),
        "Wire": dict(color=(0.28, 0.28, 0.27), rough=0.55, metal=0.8, wear=0.1, grime=0.55),
        "RawConcrete": dict(color=(0.4, 0.385, 0.36), rough=0.92, wear=0.0, grime=0.7, bump=0.7, scale=10.0),
        "Planks": dict(color=(0.24, 0.165, 0.1), rough=0.85, wear=0.0, grime=0.5, bump=0.35, grain=40.0),
        "OliveWood": dict(color=(0.105, 0.115, 0.055), rough=0.7, wear=0.55, bare=(0.3, 0.22, 0.13), grime=0.45, grain=40.0),
        "Rope": dict(color=(0.33, 0.27, 0.17), rough=0.95, wear=0.0, grime=0.4, bump=0.6, weave=60.0),
        "RustSteel": dict(color=(0.2, 0.09, 0.04), rough=0.85, metal=0.3, wear=0.2, bare=(0.35, 0.33, 0.3), grime=0.5, bump=0.5),
        "Tyre": dict(color=(0.022, 0.021, 0.02), rough=0.88, wear=0.0, grime=0.45, bump=0.5),
        "ContainerBase": dict(color=(0.42, 0.42, 0.4), rough=0.55, wear=0.45, bare=(0.45, 0.2, 0.09), grime=0.6),
        "White": dict(color=(0.7, 0.7, 0.66), rough=0.6, wear=0.3),
        "DrumBase": dict(color=(0.42, 0.42, 0.4), rough=0.6, wear=0.6, bare=(0.5, 0.24, 0.12), grime=0.5),
        "OliveDrum": dict(color=(0.1, 0.11, 0.05), rough=0.6, wear=0.6, bare=(0.22, 0.1, 0.05), grime=0.5),
    }.items():
        PAINTS[key] = paint("P_" + key, **args)
    return PAINTS


# ---------------------------------------------------------------- shapes

class Model:
    """Collects bevelled parts. Each part is its own object until save() joins them."""

    def __init__(self, name, tex=TEX):
        self.name = name
        self.tex = tex
        self.tint = None  # (r, g, b): the game multiplies the baked colour by it; bake light paint to recolour freely
        self.collision = "none"  # "box": the game gets a simple box to stand on and bump into
        self.parts = []
        paints()

    def _finish(self, obj, mat, bevel, at, yaw, pitch, roll, scale=None):
        obj.location = v(*at)
        obj.rotation_euler = rot(yaw, pitch, roll)
        if scale:
            obj.scale = scale
        obj.data.materials.append(PAINTS[mat])
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        obj.select_set(False)
        if bevel and bevel > 0:
            mod = obj.modifiers.new("Bevel", "BEVEL")
            mod.width = bevel / 100.0
            mod.segments = 2
            mod.limit_method = "ANGLE"
            mod.harden_normals = False
        self.parts.append(obj)
        return self

    def box(self, x, y, z, sx, sy, sz, mat, yaw=0.0, pitch=0.0, roll=0.0, bevel=None):
        """Centre and full size, in cm."""
        bevel = min(1.2, min(sx, sy, sz) * 0.12) if bevel is None else bevel
        bpy.ops.mesh.primitive_cube_add(size=1.0)
        return self._finish(bpy.context.active_object, mat, bevel, (x, y, z), yaw, pitch, roll, (sx / 100.0, sy / 100.0, sz / 100.0))

    def cyl(self, x, y, z, r, h, mat, axis="z", seg=24, bevel=0.3, yaw=0.0, pitch=0.0, roll=0.0):
        bpy.ops.mesh.primitive_cylinder_add(vertices=seg, radius=r / 100.0, depth=h / 100.0)
        if axis == "x":
            pitch += 90.0
        elif axis == "y":
            roll += 90.0
        return self._finish(bpy.context.active_object, mat, bevel, (x, y, z), yaw, pitch, roll)

    def ball(self, x, y, z, r, mat):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=8, radius=r / 100.0)
        bpy.ops.object.shade_smooth()
        return self._finish(bpy.context.active_object, mat, 0, (x, y, z), 0, 0, 0)

    def torus(self, x, y, z, r, thick, mat, axis="z"):
        bpy.ops.mesh.primitive_torus_add(major_radius=r / 100.0, minor_radius=thick / 100.0, major_segments=20, minor_segments=8)
        bpy.ops.object.shade_smooth()
        pitch, roll = (90.0, 0.0) if axis == "x" else (0.0, 90.0) if axis == "y" else (0.0, 0.0)
        return self._finish(bpy.context.active_object, mat, 0, (x, y, z), 0, pitch, roll)

    def text(self, x, y, z, words, size, mat, depth=0.3, facing="x"):
        """Raised stencil letters on a face. facing: the game axis the letters look out along."""
        curve = bpy.data.curves.new("T", "FONT")
        curve.body = words
        curve.size = size / 100.0
        curve.extrude = depth / 200.0
        curve.align_x = "CENTER"
        curve.align_y = "CENTER"
        obj = bpy.data.objects.new("T", curve)
        bpy.context.collection.objects.link(obj)
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.convert(target="MESH")
        obj.select_set(False)
        obj = bpy.context.active_object
        # Letters lie in the XY plane reading along +X. Stand them up to face the given axis.
        if facing == "x":
            obj.rotation_euler = Euler((math.radians(90), 0, math.radians(90)), "XYZ")
        elif facing == "-x":
            obj.rotation_euler = Euler((math.radians(90), 0, math.radians(-90)), "XYZ")
        elif facing == "z":
            obj.rotation_euler = Euler((0, 0, math.radians(90)), "XYZ")
        obj.location = v(x, y, z)
        obj.data.materials.append(PAINTS[mat])
        self.parts.append(obj)
        return self

    # ------------------------------------------------------------ soft and organic shapes

    def _add(self, bm, mat, at, yaw, pitch, roll, smooth=True, subsurf=0):
        me = bpy.data.meshes.new("P")
        bm.to_mesh(me)
        bm.free()
        if smooth:
            for poly in me.polygons:
                poly.use_smooth = True
        obj = bpy.data.objects.new("P", me)
        bpy.context.collection.objects.link(obj)
        if subsurf:
            mod = obj.modifiers.new("Soft", "SUBSURF")
            mod.levels = mod.render_levels = subsurf
        return self._finish(obj, mat, 0, at, yaw, pitch, roll)

    def grid_box(self, x, y, z, sx, sy, sz, mat, cuts=8, warp=None, yaw=0.0, pitch=0.0, roll=0.0, smooth=True, subsurf=0):
        """A finely divided box. warp(u, p) gets u in -0.5..0.5 (Blender axes) and p in cm, returns the new p in cm."""
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=cuts, use_grid_fill=True)
        for vert in bm.verts:
            u = Vector(vert.co)
            p = Vector((u.x * sx, u.y * sy, u.z * sz))
            vert.co = (warp(u, p) if warp else p) / 100.0
        return self._add(bm, mat, (x, y, z), yaw, pitch, roll, smooth, subsurf)

    def bag(self, x, y, z, length, width, height, mat, yaw=0.0, pitch=0.0, roll=0.0, seed=0):
        """A filled sandbag: long along Y, flat underneath, tied ends pinched, lumpy fill and creases."""
        off = Vector((seed * 7.13, seed * 3.31, seed * 5.77))

        def warp(u, p):
            n = u * 2.0
            ends = abs(n.y) ** 3
            q = Vector((n.x * (1 - 0.32 * n.z ** 2) * (1 - 0.22 * ends),
                        n.y * (1 - 0.06 * n.x ** 2 - 0.08 * n.z ** 2),
                        n.z * (1 - 0.28 * n.x ** 2) * (1 - 0.5 * ends)))
            if q.z < -0.72:  # sits flat on whatever is below
                q.z = -0.72 + (q.z + 0.72) * 0.15
            out = Vector((q.x * width / 2, q.y * length / 2, q.z * height / 2))
            d = n.normalized()
            lump = noise.noise(n * 1.6 + off) * 0.09 + noise.noise(n * 5.5 + off) * 0.025
            return out + d * lump * height * 0.5
        return self.grid_box(x, y, z + height * 0.36, 100, 100, 100, mat, cuts=9, warp=warp, yaw=yaw, pitch=pitch, roll=roll, subsurf=1)

    def lathe(self, x, y, z, profile, mat, seg=32, dent=0.0, seed=0, tread=None, yaw=0.0, pitch=0.0, roll=0.0, smooth=True, caps=True):
        """A turned shape around Z: profile is [(radius, height)] in cm from the bottom up. dent pushes in random
        dents (cm); tread=(count, depth, from_radius) cuts a tyre tread into the outer band."""
        bm = bmesh.new()
        off = Vector((seed * 1.7, seed * 2.9, seed * 0.3))
        rings = []
        for r, h in profile:
            ring = []
            for i in range(seg):
                a = 2 * math.pi * i / seg
                rr = r
                if dent and r > 0.5:
                    pos = Vector((math.cos(a) * r, math.sin(a) * r, h)) / 40.0
                    rr -= max(0.0, noise.noise(pos + off) - 0.15) * dent * 2.0
                if tread and r >= tread[2]:
                    band = 0.5 + 0.5 * math.sin(a * tread[0] + (h * 0.35 if (i // 2) % 2 else -h * 0.35))
                    rr -= tread[1] * (1 if band > 0.55 else 0)
                ring.append(bm.verts.new((math.cos(a) * rr / 100.0, -math.sin(a) * rr / 100.0, h / 100.0)))
            rings.append(ring)
        for lo, hi in zip(rings, rings[1:]):
            for i in range(seg):
                bm.faces.new((lo[i], lo[(i + 1) % seg], hi[(i + 1) % seg], hi[i]))
        for ring, flip in ((rings[0], True), (rings[-1], False)) if caps else ():
            if profile[0 if flip else -1][0] > 0.5:
                face = bm.faces.new(list(reversed(ring)) if flip else ring)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        return self._add(bm, mat, (x, y, z), yaw, pitch, roll, smooth)

    def extrude(self, x, y, z, profile, length, mat, slices=24, rough=0.0, seed=0, yaw=0.0):
        """A profile [(x, z)] in cm swept along Y for length cm, capped. rough chips it: random dents of up to rough cm."""
        bm = bmesh.new()
        off = Vector((seed * 3.1, seed * 1.3, seed * 2.2))
        rings = []
        for s in range(slices + 1):
            yy = -length / 2 + length * s / slices
            ring = []
            for px, pz in profile:
                p = Vector((px, -yy, pz))
                if rough:
                    edge = 1.0 if s in (0, slices) else 0.5
                    p += Vector((noise.noise(p / 9.0 + off), 0, noise.noise(p / 7.0 + off + Vector((5, 5, 5))))) * rough * edge
                ring.append(bm.verts.new(p / 100.0))
            rings.append(ring)
        n = len(profile)
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        return self._add(bm, mat, (x, y, z), yaw, 0, 0, smooth=False)

    def corrugated(self, x, y, z, length, height, mat, pitch=27.0, depth=3.6, thick=0.6, yaw=0.0, dent=0.0, seed=0):
        """Corrugated steel sheet: spans game Y (length) and Z (height) centred on x, y, z; the ribs stand out toward +X
        (turn it with yaw). dent bows the sheet in and out a little, like a knocked-about container side."""
        prof = []
        n = max(1, int(round(length / pitch)))
        step = length / n
        for i in range(n):
            y0 = -length / 2 + i * step
            for f, d in ((0.0, 0.0), (0.16, depth), (0.5, depth), (0.66, 0.0)):
                prof.append((y0 + f * step, d))
        prof.append((length / 2, 0.0))
        rows = 6
        off = Vector((seed * 2.3, seed * 1.1, 0))
        bm = bmesh.new()
        grid = []
        for side, shift in ((0, 0.0), (1, -thick)):
            layer = []
            for r in range(rows + 1):
                zz = -height / 2 + height * r / rows
                row = []
                for py, px in prof:
                    bow = noise.noise(Vector((py / 140.0, zz / 140.0, 0)) + off) * dent if dent else 0.0
                    row.append(bm.verts.new(Vector((px + shift + bow, -py, zz)) / 100.0))
                layer.append(row)
            grid.append(layer)
        front, back = grid
        m = len(prof)
        for r in range(rows):
            for i in range(m - 1):
                bm.faces.new((front[r][i], front[r][i + 1], front[r + 1][i + 1], front[r + 1][i]))
                bm.faces.new((back[r][i + 1], back[r][i], back[r + 1][i], back[r + 1][i + 1]))
        for r in (0, rows):  # bottom and top edges
            for i in range(m - 1):
                bm.faces.new((front[r][i], back[r][i], back[r][i + 1], front[r][i + 1]))
        for i in (0, m - 1):  # the two ends
            for r in range(rows):
                bm.faces.new((front[r][i], front[r + 1][i], back[r + 1][i], back[r][i]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        return self._add(bm, mat, (x, y, z), yaw, 0, 0, smooth=False)

    # ------------------------------------------------------------ output

    def _join(self):
        bpy.ops.object.select_all(action="DESELECT")
        for obj in self.parts:
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            for mod in list(obj.modifiers):
                bpy.ops.object.modifier_apply(modifier=mod.name)
        bpy.ops.object.select_all(action="DESELECT")
        for obj in self.parts:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = self.parts[0]
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        bpy.ops.object.join()
        obj = bpy.context.active_object
        obj.name = self.name
        # Sharp edges stay sharp, curved parts smooth
        bpy.ops.object.shade_auto_smooth(angle=math.radians(35))
        return obj

    def _unwrap(self, obj):
        # One fresh UV set only: the primitives bring their own, which would otherwise export as channel 0.
        while obj.data.uv_layers:
            obj.data.uv_layers.remove(obj.data.uv_layers[0])
        obj.data.uv_layers.new(name="UVMap")
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, scale_to_bounds=False)
        bpy.ops.uv.pack_islands(margin=0.004, rotate=True)
        bpy.ops.object.mode_set(mode="OBJECT")

    def _bake(self, obj, folder, short):
        scene = bpy.context.scene
        scene.render.bake.margin = 6
        scene.cycles.samples = 24
        images = {k: bpy.data.images.new("{}_{}".format(short, k), self.tex, self.tex, alpha=(k == "C")) for k in ("C", "N", "R", "M", "AO", "G")}
        for key in ("N", "R", "M", "AO"):
            images[key].colorspace_settings.name = "Non-Color"
        mats = [slot.material for slot in obj.material_slots]
        targets = {}
        for mat in mats:
            t = mat.node_tree
            img = t.nodes.new("ShaderNodeTexImage")
            img.location = (1400, 400)
            t.nodes.active = img
            targets[mat.name] = img
        bsdfs = {m.name: next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED") for m in mats}
        outs = {m.name: next(n for n in m.node_tree.nodes if n.type == "OUTPUT_MATERIAL") for m in mats}

        def socket_source(mat, name):
            inp = bsdfs[mat.name].inputs[name]
            return inp.links[0].from_socket if inp.links else None

        def bake_value(key, input_name):
            for mat in mats:
                t = mat.node_tree
                targets[mat.name].image = images[key]
                emit = t.nodes.new("ShaderNodeEmission")
                emit.name = "LO_BAKE"
                src = socket_source(mat, input_name)
                if src is not None:
                    t.links.new(src, emit.inputs["Color"])
                else:
                    val = bsdfs[mat.name].inputs[input_name].default_value
                    emit.inputs["Color"].default_value = tuple(val)[:3] + (1.0,) if hasattr(val, "__len__") else (val, val, val, 1.0)
                t.links.new(emit.outputs[0], outs[mat.name].inputs["Surface"])
            bpy.ops.object.bake(type="EMIT")
            for mat in mats:
                t = mat.node_tree
                t.nodes.remove(t.nodes["LO_BAKE"])
                t.links.new(bsdfs[mat.name].outputs["BSDF"], outs[mat.name].inputs["Surface"])

        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bake_value("C", "Base Color")
        bake_value("R", "Roughness")
        bake_value("M", "Metallic")
        # Glow mask: 1 where a paint is a lamp
        for mat in mats:
            t = mat.node_tree
            targets[mat.name].image = images["G"]
            emit = t.nodes.new("ShaderNodeEmission")
            emit.name = "LO_BAKE"
            g = float(mat.get("lo_glow", 0.0))
            emit.inputs["Color"].default_value = (g, g, g, 1.0)
            t.links.new(emit.outputs[0], outs[mat.name].inputs["Surface"])
        bpy.ops.object.bake(type="EMIT")
        for mat in mats:
            t = mat.node_tree
            t.nodes.remove(t.nodes["LO_BAKE"])
            t.links.new(bsdfs[mat.name].outputs["BSDF"], outs[mat.name].inputs["Surface"])
        for mat in mats:
            targets[mat.name].image = images["N"]
        bpy.ops.object.bake(type="NORMAL", normal_space="TANGENT")
        for mat in mats:
            targets[mat.name].image = images["AO"]
        scene.cycles.samples = 64
        bpy.ops.object.bake(type="AO")

        def pixels(img):
            return list(img.pixels[:])

        c, g = pixels(images["C"]), pixels(images["G"])
        for i in range(3, len(c), 4):
            c[i] = g[i - 3]
        images["C"].pixels[:] = c
        ao, r, m = pixels(images["AO"]), pixels(images["R"]), pixels(images["M"])
        orm = bpy.data.images.new(short + "_ORM", self.tex, self.tex)
        orm.colorspace_settings.name = "Non-Color"
        packed = [0.0] * len(ao)
        for i in range(0, len(ao), 4):
            packed[i], packed[i + 1], packed[i + 2], packed[i + 3] = ao[i], r[i], m[i], 1.0
        orm.pixels[:] = packed
        for img, end in ((images["C"], "C"), (images["N"], "N"), (orm, "ORM")):
            img.filepath_raw = os.path.join(folder, "{}_{}.png".format(short, end))
            img.file_format = "PNG"
            img.save()
        return images, orm

    def _preview(self, obj, folder, short):
        scene = bpy.context.scene
        scene.render.resolution_x = 900
        scene.render.resolution_y = 900
        scene.cycles.samples = 64
        scene.render.film_transparent = False
        world = bpy.data.worlds.new("W")
        scene.world = world
        world.use_nodes = True
        world.node_tree.nodes["Background"].inputs[0].default_value = (0.16, 0.16, 0.15, 1)
        world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
        size = max(obj.dimensions)
        centre = sum((obj.matrix_world @ Vector(c) for c in obj.bound_box), Vector()) / 8.0
        cam_data = bpy.data.cameras.new("C")
        cam_data.lens = 50
        cam = bpy.data.objects.new("C", cam_data)
        bpy.context.collection.objects.link(cam)
        # Look from the front (+X, game side) and a little to the side and above
        cam.location = centre + Vector((size * 2.2, -size * 1.1, size * 0.9))
        cam.rotation_euler = (centre - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.camera = cam
        for name, offset, energy in (("Key", (2.0, -1.5, 2.5), 300.0), ("Fill", (-1.0, 2.0, 1.0), 70.0), ("Rim", (-2.5, -0.5, 2.0), 180.0)):
            light = bpy.data.lights.new(name, "AREA")
            light.energy = energy * size * size
            light.size = size
            lo = bpy.data.objects.new(name, light)
            bpy.context.collection.objects.link(lo)
            lo.location = centre + Vector(offset) * size
            lo.rotation_euler = (centre - lo.location).to_track_quat("-Z", "Y").to_euler()
        bpy.ops.mesh.primitive_plane_add(size=size * 8, location=(centre.x, centre.y, obj.matrix_world.translation.z + min((obj.matrix_world @ Vector(c)).z for c in obj.bound_box) - centre.z + centre.z))
        floor = bpy.context.active_object
        floor.data.materials.append(PAINTS["Concrete"])
        scene.render.filepath = os.path.join(folder, short + "_preview.png")
        bpy.ops.render.render(write_still=True)

    def save(self, root):
        short = self.name[len("SM_LO_"):]
        folder = os.path.join(root, self.name)
        os.makedirs(folder, exist_ok=True)
        obj = self._join()
        self._unwrap(obj)
        self._bake(obj, folder, short)
        glow = any(float(s.material.get("lo_glow", 0.0)) > 0 for s in obj.material_slots)
        with open(os.path.join(folder, "glow.txt"), "w") as f:
            f.write("6.0" if glow else "0.0")
        with open(os.path.join(folder, "collision.txt"), "w") as f:
            f.write(self.collision)
        if self.tint:
            with open(os.path.join(folder, "tint.txt"), "w") as f:
                f.write(",".join(str(c) for c in self.tint))
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=os.path.join(folder, self.name + ".fbx"), use_selection=True, apply_scale_options="FBX_SCALE_UNITS",
                                 axis_forward="X", axis_up="Z", mesh_smooth_type="FACE", use_tspace=True, bake_space_transform=True,
                                 use_mesh_modifiers=True, add_leaf_bones=False)
        self._preview(obj, folder, short)
        print("LOBLEND saved", self.name, "tris", sum(len(p.vertices) - 2 for p in obj.data.polygons))
        return obj
