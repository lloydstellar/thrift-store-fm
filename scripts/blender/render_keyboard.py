# Renders the 49-key mini keyboard of the plugin UI: aged, yellowed keys in
# the shape of the PSS-480's keys (research/07-keys/pss480-keys.md).
#
#   blender -b --factory-startup --python scripts/blender/render_keyboard.py -- \
#       --out assets/keyboard [--preview] [--samples 128]
#
# Output: keyboard.png (all keys up), key_NN.png (key NN pressed, cropped)
# and keys.json (crop rectangle of every key in keyboard.png pixels).

import bpy
import bmesh
import json
import math
import os
import random
import sys
from mathutils import Vector

# ---------------------------------------------------------------- settings
MM = 0.001
PITCH = 19.3            # white key pitch
GAP = 0.8               # gap between white keys
WHITE_LEN = 78.0        # visible length of a white key
BLACK_LEN = 47.0
BLACK_W = 10.2
BLACK_H = 7.5           # top of black keys above the white key tops
WHITE_TOP = 3.0         # thickness of the white key's top plate (front lip)
APRON_H = 4.5           # apron below the lip
APRON_INSET = 1.4
NUM_KEYS = 49           # C1..C5
FIRST_NOTE = 36
CHIPPED_KEY = 28        # key index (0 = C1) with a broken front corner: E3
PRESS_DEG = 3.2         # key travel, rotation about the hinge at the back
SEED = 480

# black key centres within an octave, in white-key pitches from the C
BLACK_POS = {1: 0.92, 3: 2.08, 6: 3.88, 8: 5.0, 10: 6.12}
WHITE_STEPS = [0, 2, 4, 5, 7, 9, 11]


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    args = {"out": "assets/keyboard", "preview": False, "samples": 128, "only_up": False,
            "keys": None, "press_deg": PRESS_DEG, "hinge_back": 0.0}
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--out":
            args["out"] = argv[i + 1]; i += 1
        elif a == "--samples":
            args["samples"] = int(argv[i + 1]); i += 1
        elif a == "--preview":
            args["preview"] = True
        elif a == "--only-up":
            args["only_up"] = True
        elif a == "--keys":  # only these pressed keys, no strip or keys.json (for trying things)
            args["keys"] = [int(k) for k in argv[i + 1].split(",")]; i += 1
        elif a == "--press-deg":
            args["press_deg"] = float(argv[i + 1]); i += 1
        elif a == "--hinge-back":  # mm behind the back of the key
            args["hinge_back"] = float(argv[i + 1]); i += 1
        i += 1
    return args


# ---------------------------------------------------------------- layout
def key_layout():
    """Returns a list of dicts: note index, black flag, x centre (mm), and
    for white keys the notch on each side (mm cut away by black keys)."""
    keys = []
    white_index = 0
    for k in range(NUM_KEYS):
        step = k % 12
        octave = k // 12
        if step in BLACK_POS:
            x = (octave * 7 + BLACK_POS[step]) * PITCH
            keys.append({"i": k, "black": True, "x": x})
        else:
            x = (white_index + 0.5) * PITCH
            keys.append({"i": k, "black": False, "x": x, "w": white_index})
            white_index += 1
    blacks = [kk for kk in keys if kk["black"]]
    for kk in keys:
        if kk["black"]:
            continue
        left = kk["x"] - PITCH / 2 + GAP / 2
        right = kk["x"] + PITCH / 2 - GAP / 2
        cut_l = cut_r = 0.0
        for b in blacks:
            bl, br = b["x"] - BLACK_W / 2 - GAP / 2, b["x"] + BLACK_W / 2 + GAP / 2
            if bl < left < br:
                cut_l = br - left
            if bl < right < br:
                cut_r = right - bl
        kk["left"], kk["right"], kk["cut_l"], kk["cut_r"] = left, right, cut_l, cut_r
    return keys


# ---------------------------------------------------------------- geometry
def white_key_mesh(name, kk):
    """Top plate as an extruded outline (front at y = 0, back at y = +len),
    plus a recessed apron below the front lip."""
    l, r = kk["left"], kk["right"]
    cl, cr = kk["cut_l"], kk["cut_r"]
    notch_y = WHITE_LEN - BLACK_LEN - GAP / 2
    outline = [(l, 0), (r, 0)]
    if cr > 0:
        outline += [(r, notch_y), (r - cr, notch_y), (r - cr, WHITE_LEN)]
    else:
        outline += [(r, WHITE_LEN)]
    if cl > 0:
        outline += [(l + cl, WHITE_LEN), (l + cl, notch_y), (l, notch_y)]
    else:
        outline += [(l, WHITE_LEN)]

    bm = bmesh.new()
    verts = [bm.verts.new((x * MM, y * MM, 0)) for x, y in outline]
    face = bm.faces.new(verts)
    ext = bmesh.ops.extrude_face_region(bm, geom=[face])
    top = [e for e in ext["geom"] if isinstance(e, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, verts=top, vec=(0, 0, WHITE_TOP * MM))
    # apron: a box under the front part of the key, set back a little
    a0 = (l + 0.4, APRON_INSET, -APRON_H)
    a1 = (r - 0.4, notch_y - 2, 0)
    apron = bmesh.ops.create_cube(bm, size=1)["verts"]
    cx, cy, cz = [(a0[n] + a1[n]) / 2 * MM for n in range(3)]
    sx, sy, sz = [(a1[n] - a0[n]) * MM for n in range(3)]
    for v in apron:
        v.co.x = cx + v.co.x * sx
        v.co.y = cy + v.co.y * sy
        v.co.z = cz + v.co.z * sz
    bm.normal_update()
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bev = obj.modifiers.new("bevel", "BEVEL")
    bev.width = 0.9 * MM
    bev.segments = 4
    bev.limit_method = "ANGLE"
    bev.angle_limit = math.radians(40)
    return obj


def black_key_mesh(name, kk):
    """Flat top, chamfered front face, slightly tapered sides."""
    x0, x1 = kk["x"] - BLACK_W / 2, kk["x"] + BLACK_W / 2
    y_front = WHITE_LEN - BLACK_LEN
    y_back = WHITE_LEN
    taper = 0.5
    chamfer = 4.0
    h = WHITE_TOP + BLACK_H
    base = 0.0
    pts = [
        # bottom ring
        (x0, y_front, base), (x1, y_front, base), (x1, y_back, base), (x0, y_back, base),
        # top ring (narrower, chamfer at the front)
        (x0 + taper, y_front + chamfer, h), (x1 - taper, y_front + chamfer, h),
        (x1 - taper, y_back, h), (x0 + taper, y_back, h),
    ]
    faces = [(0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x * MM, y * MM, z * MM) for x, y, z in pts], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bev = obj.modifiers.new("bevel", "BEVEL")
    bev.width = 0.7 * MM
    bev.segments = 4
    bev.limit_method = "ANGLE"
    bev.angle_limit = math.radians(30)
    return obj


def srgb(hexstr):
    """sRGB hex to linear RGBA for node defaults."""
    out = []
    for i in (0, 2, 4):
        c = int(hexstr[i:i + 2], 16) / 255
        out.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return (*out, 1.0)


def lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(4))


# tints from research/07-keys/aging.md
NEW_WHITE = srgb("F2F0EA")
IVORY = srgb("F3EEDC")
CREAM = srgb("EEE3C4")
STRONG = srgb("E2CF96")
GRIME = srgb("6B6250")
OLD_BREAK = srgb("9A9384")


def chip_corner(key_obj, kk, fracture_mat, inside_mat):
    """Make the key hollow (the moulded keys are shells) and break its
    front-left corner off, so the break shows the wall and the dark inside."""
    l, r = kk["left"], kk["right"]
    wall = 1.2
    notch_y = WHITE_LEN - BLACK_LEN - GAP / 2
    bpy.ops.mesh.primitive_cube_add(size=1)
    cavity = bpy.context.object
    cavity.name = "cavity"
    x0, x1 = l + 0.4 + wall, r - 0.4 - wall
    y0, y1 = APRON_INSET + wall, notch_y - 3
    z0, z1 = -APRON_H - 2, WHITE_TOP - wall
    cavity.location = ((x0 + x1) / 2 * MM, (y0 + y1) / 2 * MM, (z0 + z1) / 2 * MM)
    cavity.scale = ((x1 - x0) * MM, (y1 - y0) * MM, (z1 - z0) * MM)
    cavity.data.materials.append(inside_mat)

    # a broken-off front corner: a jagged outline (mm, from the key's front
    # left corner) cut straight through the top plate and the apron, tilted a
    # little so the break face shows from the player's side
    outline = [(x * 1.3, y * 1.25) for x, y in
               [(-2.0, -3.0), (6.4, -3.0), (6.1, -0.2), (5.4, 0.6), (5.8, 1.3), (4.7, 2.0),
                (4.0, 2.2), (3.4, 3.1), (2.3, 3.4), (1.6, 4.2), (0.7, 4.5), (-2.0, 4.9)]]
    bm = bmesh.new()
    rnd = random.Random(SEED + 3)
    ring = [bm.verts.new(((l + x + rnd.uniform(-0.15, 0.15)) * MM, (y + rnd.uniform(-0.15, 0.15)) * MM, -9 * MM))
            for x, y in outline]
    face = bm.faces.new(ring)
    ext = bmesh.ops.extrude_face_region(bm, geom=[face])
    bmesh.ops.translate(bm, verts=[e for e in ext["geom"] if isinstance(e, bmesh.types.BMVert)], vec=(0, 0, 15 * MM))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("chip_cutter")
    bm.to_mesh(mesh)
    bm.free()
    cutter = bpy.data.objects.new("chip_cutter", mesh)
    bpy.context.collection.objects.link(cutter)
    cutter.data.materials.append(fracture_mat)
    # tilt the break: rotate about the corner so the face leans back
    pivot = Vector(((l) * MM, 0, WHITE_TOP * MM))
    from mathutils import Matrix
    cutter.matrix_world = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(-14), 4, "X") @ Matrix.Translation(-pivot)

    for name, obj in (("hollow", cavity), ("chip", cutter)):
        boolean = key_obj.modifiers.new(name, "BOOLEAN")
        boolean.operation = "DIFFERENCE"
        boolean.object = obj
        boolean.solver = "EXACT"
        boolean.use_self = True
        boolean.material_mode = "TRANSFER"
        obj.hide_render = True
        obj.hide_viewport = True
        # the cutters move with the key when it is pressed
        obj.parent = key_obj
        obj.matrix_parent_inverse = key_obj.matrix_world.inverted()


# ---------------------------------------------------------------- materials
def nodes_of(mat):
    nt = mat.node_tree
    return nt.nodes, nt.links, nt.nodes["Principled BSDF"]


def math_node(n, l, op, a, b=None, clamp=False):
    m = n.new("ShaderNodeMath")
    m.operation = op
    m.use_clamp = clamp
    for idx, v in enumerate((a, b)):
        if v is None:
            continue
        if isinstance(v, (int, float)):
            m.inputs[idx].default_value = v
        else:
            l.new(v, m.inputs[idx])
    return m.outputs[0]


def map_range(n, l, value, fmin, fmax, tmin, tmax):
    m = n.new("ShaderNodeMapRange")
    m.clamp = True
    l.new(value, m.inputs["Value"])
    m.inputs["From Min"].default_value = fmin
    m.inputs["From Max"].default_value = fmax
    m.inputs["To Min"].default_value = tmin
    m.inputs["To Max"].default_value = tmax
    return m.outputs["Result"]


def mix_color(n, l, fac, a, b):
    m = n.new("ShaderNodeMix")
    m.data_type = "RGBA"
    l.new(fac, m.inputs["Factor"]) if not isinstance(fac, float) else None
    if isinstance(fac, float):
        m.inputs["Factor"].default_value = fac
    for sock, v in ((m.inputs[6], a), (m.inputs[7], b)):
        if isinstance(v, tuple):
            sock.default_value = v
        else:
            l.new(v, sock)
    return m.outputs[2]


def noise(n, l, vector, scale, detail=2.0):
    t = n.new("ShaderNodeTexNoise")
    t.inputs["Scale"].default_value = scale
    t.inputs["Detail"].default_value = detail
    if vector is not None:
        l.new(vector, t.inputs["Vector"])
    return t.outputs["Fac"]


def specks(n, l, position, scale, threshold, sparsity_scale, sparsity):
    """Small random dots: Voronoi cells below a distance, kept only where a
    coarse noise is high."""
    v = n.new("ShaderNodeTexVoronoi")
    v.inputs["Scale"].default_value = scale
    v.inputs["Randomness"].default_value = 1.0
    l.new(position, v.inputs["Vector"])
    dots = map_range(n, l, v.outputs["Distance"], threshold, threshold * 0.6, 0.0, 1.0)
    keep = map_range(n, l, noise(n, l, position, sparsity_scale, 1.0), sparsity, sparsity + 0.05, 0.0, 1.0)
    return math_node(n, l, "MULTIPLY", dots, keep)


def make_materials():
    mats = {}

    # ---- aged white ABS
    m = bpy.data.materials.new("aged_white")
    m.use_nodes = True
    n, l, p = nodes_of(m)
    geo = n.new("ShaderNodeNewGeometry")
    # object coordinates: the keys are modelled in place (origin at the world
    # origin), so these match the world at rest and move with a pressed key
    pos = n.new("ShaderNodeTexCoord").outputs["Object"]
    info = n.new("ShaderNodeObjectInfo")             # Color = this key's yellowed tint
    wear_attr = n.new("ShaderNodeAttribute")          # 0..1, most played keys around middle C
    wear_attr.attribute_type = "OBJECT"
    wear_attr.attribute_name = "wear"
    sep_n = n.new("ShaderNodeSeparateXYZ"); l.new(geo.outputs["Normal"], sep_n.inputs[0])
    sep_p = n.new("ShaderNodeSeparateXYZ"); l.new(pos, sep_p.inputs[0])

    # exposure: the top faces the light, the sides much less
    exposure = map_range(n, l, sep_n.outputs["Z"], 0.25, 0.95, 0.3, 1.0)
    # shielded: below the top plate (beside neighbours), and under the panel edge
    height = map_range(n, l, sep_p.outputs["Z"], 0.0006, 0.0027, 0.25, 1.0)
    back = map_range(n, l, sep_p.outputs["Y"], (WHITE_LEN - 9) * MM, (WHITE_LEN - 3) * MM, 1.0, 0.3)
    cloud = map_range(n, l, noise(n, l, pos, 140.0, 2.0), 0.35, 0.65, 0.9, 1.08)
    mask = math_node(n, l, "MULTIPLY", math_node(n, l, "MULTIPLY", exposure, height),
                     math_node(n, l, "MULTIPLY", back, cloud), clamp=True)
    base = mix_color(n, l, mask, NEW_WHITE, info.outputs["Color"])

    # grime in the gaps and along the lower edges
    ao = n.new("ShaderNodeAmbientOcclusion")
    ao.only_local = True
    ao.samples = 16
    ao.inputs["Distance"].default_value = 0.0016
    dirt = map_range(n, l, ao.outputs["AO"], 0.85, 0.3, 0.0, 0.9)
    dirt = math_node(n, l, "MULTIPLY", dirt, map_range(n, l, noise(n, l, pos, 380.0, 3.0), 0.3, 0.7, 0.4, 1.0))
    base = mix_color(n, l, dirt, base, GRIME)
    # dust and dirt specks, more on the front half
    dots = specks(n, l, pos, 1100.0, 0.09, 90.0, 0.52)
    base = mix_color(n, l, math_node(n, l, "MULTIPLY", dots, 0.8), base, srgb("5A4E3A"))
    l.new(base, p.inputs["Base Color"])

    # play wear: fine scratches and a dull haze on the front two thirds
    front = map_range(n, l, sep_p.outputs["Y"], 0.0, WHITE_LEN * 0.66 * MM, 1.0, 0.25)
    wear = math_node(n, l, "MULTIPLY", wear_attr.outputs["Fac"], front)
    rough = math_node(n, l, "ADD", 0.22, math_node(n, l, "MULTIPLY", wear, 0.12))
    rough = math_node(n, l, "ADD", rough, math_node(n, l, "MULTIPLY", dirt, 0.4), clamp=True)
    l.new(rough, p.inputs["Roughness"])
    mapping = n.new("ShaderNodeMapping")
    mapping.inputs["Scale"].default_value = (1.0, 0.04, 1.0)
    l.new(pos, mapping.inputs["Vector"])
    scratch = noise(n, l, mapping.outputs["Vector"], 2600.0, 3.0)
    bump = n.new("ShaderNodeBump")
    bump.inputs["Distance"].default_value = 0.00002
    l.new(math_node(n, l, "MULTIPLY", wear, 0.5), bump.inputs["Strength"])
    l.new(scratch, bump.inputs["Height"])
    l.new(bump.outputs["Normal"], p.inputs["Normal"])

    p.inputs["Subsurface Weight"].default_value = 0.1
    p.inputs["Subsurface Radius"].default_value = (1.0, 0.8, 0.5)
    p.inputs["Subsurface Scale"].default_value = 0.0008
    mats["white"] = m

    # ---- glossy black keys: smudges, a little haze where they are played, dust
    m = bpy.data.materials.new("black_key")
    m.use_nodes = True
    n, l, p = nodes_of(m)
    geo = n.new("ShaderNodeNewGeometry")
    pos = n.new("ShaderNodeTexCoord").outputs["Object"]
    wear_attr = n.new("ShaderNodeAttribute")
    wear_attr.attribute_type = "OBJECT"
    wear_attr.attribute_name = "wear"
    smudge = map_range(n, l, noise(n, l, pos, 110.0, 4.0), 0.52, 0.72, 0.0, 0.14)
    rough = math_node(n, l, "ADD", 0.09, smudge)
    rough = math_node(n, l, "ADD", rough, math_node(n, l, "MULTIPLY", wear_attr.outputs["Fac"], 0.08))
    l.new(rough, p.inputs["Roughness"])
    dust = specks(n, l, pos, 1500.0, 0.07, 70.0, 0.6)
    base = mix_color(n, l, math_node(n, l, "MULTIPLY", dust, 0.7), srgb("0B0A08"), srgb("8A8478"))
    l.new(base, p.inputs["Base Color"])
    mats["black"] = m

    # ---- old break surface: greyish, matte, dirty
    m = bpy.data.materials.new("fracture")
    m.use_nodes = True
    n, l, p = nodes_of(m)
    geo = n.new("ShaderNodeNewGeometry")
    pos = n.new("ShaderNodeTexCoord").outputs["Object"]
    grain = map_range(n, l, noise(n, l, pos, 900.0, 4.0), 0.3, 0.7, 0.0, 1.0)
    l.new(mix_color(n, l, grain, OLD_BREAK, srgb("B8B09C")), p.inputs["Base Color"])
    p.inputs["Roughness"].default_value = 0.78
    mats["fracture"] = m

    # ---- inside of a hollow key: never cleaned, in shadow
    m = bpy.data.materials.new("inside")
    m.use_nodes = True
    n, l, p = nodes_of(m)
    p.inputs["Base Color"].default_value = srgb("2B261D")
    p.inputs["Roughness"].default_value = 0.85
    mats["inside"] = m

    # ---- case: matte black-grey plastic
    m = bpy.data.materials.new("case")
    m.use_nodes = True
    n, l, p = nodes_of(m)
    p.inputs["Base Color"].default_value = (0.006, 0.0065, 0.008, 1)
    p.inputs["Roughness"].default_value = 0.7
    mats["case"] = m
    return mats


def key_tints(rnd):
    """Yellowed tint per white key: between ivory and cream, the C1-B1 comb a
    little lighter (moulded separately), one replacement-white key and one
    clearly yellower key, as seen on real keyboards."""
    tints = {}
    for k in range(NUM_KEYS):
        t = rnd.uniform(0.35, 0.7)
        if k < 12:
            t -= 0.2
        if k == 43:      # G4: whiter, like a replacement key
            tints[k] = lerp(NEW_WHITE, IVORY, 0.25)
            continue
        if k == 17:      # F2: yellower batch
            tints[k] = lerp(CREAM, STRONG, 0.45)
            continue
        tints[k] = lerp(IVORY, CREAM, max(0.0, t) + 0.35)
    return tints


# ---------------------------------------------------------------- scene
def build_scene(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    mats = make_materials()
    rnd = random.Random(SEED)
    keys = key_layout()
    tints = key_tints(rnd)
    objs = {}
    for kk in keys:
        name = f"key_{kk['i']:02d}"
        if kk["black"]:
            o = black_key_mesh(name, kk)
            o.data.materials.append(mats["black"])
        else:
            o = white_key_mesh(name, kk)
            o.data.materials.append(mats["white"])
            o.color = tints[kk["i"]]
            if kk["i"] == CHIPPED_KEY:
                o.data.materials.append(mats["fracture"])
                o.data.materials.append(mats["inside"])
                chip_corner(o, kk, mats["fracture"], mats["inside"])
        # the most played keys sit around middle C (C3 = index 24)
        o["wear"] = math.exp(-((kk["i"] - 24) / 9.0) ** 2)
        # keys never sit perfectly level after 40 years
        o["rest_z"] = rnd.uniform(-0.12, 0.12) * MM
        o["rest_tilt"] = math.radians(rnd.uniform(-0.12, 0.12))
        o["hinge_y"] = WHITE_LEN * MM
        objs[kk["i"]] = (o, kk)
        press(o, False)

    width = 29 * PITCH
    # case: front rail below the keys and the panel edge behind them
    def box(name, x0, y0, z0, x1, y1, z1, mat):
        bpy.ops.mesh.primitive_cube_add(size=1)
        b = bpy.context.object
        b.name = name
        b.location = ((x0 + x1) / 2 * MM, (y0 + y1) / 2 * MM, (z0 + z1) / 2 * MM)
        b.scale = ((x1 - x0) * MM, (y1 - y0) * MM, (z1 - z0) * MM)
        b.data.materials.append(mat)
        return b
    box("front_rail", -40, -16, -14, width + 40, -1.2, -1.0, mats["case"])
    box("key_bed", -40, -2, -20, width + 40, WHITE_LEN + 6, -6.5, mats["case"])
    box("panel_edge", -40, WHITE_LEN - 3, 0, width + 40, WHITE_LEN + 40, 13.5, mats["case"])
    box("end_left", -40, -16, -14, -1.0, WHITE_LEN + 40, 9, mats["case"])
    box("end_right", width + 1.0, -16, -14, width + 40, WHITE_LEN + 40, 9, mats["case"])

    # lights: a soft box above and in front of the player (glossy tops reflect
    # it away from the camera, so black keys stay black), a thin strip behind
    # that only catches edges, and a weak fill
    def area(loc, tilt_deg, size, size_y, energy):
        bpy.ops.object.light_add(type="AREA", location=loc)
        lamp = bpy.context.object
        lamp.data.shape = "RECTANGLE"
        lamp.data.size, lamp.data.size_y = size, size_y
        lamp.data.energy = energy
        lamp.rotation_euler = (math.radians(tilt_deg), 0, 0)
        return lamp
    area((width / 2 * MM, -0.30, 0.40), 40, 0.9, 0.4, 7.5)
    area((width / 2 * MM, 0.12, 0.46), -14, 0.9, 0.05, 2.0)
    area((width / 2 * MM, -0.45, 0.05), 84, 1.2, 0.3, 0.6)
    world = bpy.data.worlds.new("world")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.02, 0.02, 0.025, 1)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.25

    # orthographic camera, looking down at the keys from the player's side
    tilt = math.radians(38)
    cam_data = bpy.data.cameras.new("cam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = (width + 8) * MM
    cam = bpy.data.objects.new("cam", cam_data)
    sc.collection.objects.link(cam)
    target = Vector((width / 2 * MM, WHITE_LEN / 2 * MM, 0))
    dist = 0.6
    cam.location = target + Vector((0, -math.sin(tilt) * dist, math.cos(tilt) * dist))
    cam.rotation_euler = (tilt, 0, 0)
    sc.camera = cam

    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 16 if args["preview"] else args["samples"]
    sc.cycles.use_denoising = True
    sc.render.resolution_x = 960 if args["preview"] else 1920
    sc.render.resolution_y = int(sc.render.resolution_x * 0.17)
    sc.render.film_transparent = False
    # Standard keeps the measured albedos; AgX washes the cream out of the keys
    sc.view_settings.view_transform = "Standard"
    sc.view_settings.look = "None"
    sc.view_settings.exposure = -0.95
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGB"
    return objs, cam


# how a key moves when pressed; main() fills it in from the arguments
PRESS = {"deg": PRESS_DEG, "hinge_back": 0.0}


def press(obj, pressed):
    """Rotate a key about a hinge line behind it (z = 0). The rest pose adds
    the small height and tilt differences of an old keyboard, about the back
    of the key. A positive rotation about X takes the front edge down."""
    from mathutils import Matrix
    back = Vector((0, obj["hinge_y"], 0))
    rest = Matrix.Translation(back) @ Matrix.Rotation(-obj["rest_tilt"], 4, "X") @ Matrix.Translation(-back)
    m = rest
    if pressed:
        hinge = Vector((0, obj["hinge_y"] + PRESS["hinge_back"] * MM, 0))
        m = Matrix.Translation(hinge) @ Matrix.Rotation(math.radians(PRESS["deg"]), 4, "X") @ Matrix.Translation(-hinge) @ rest
    obj.matrix_world = Matrix.Translation((0, 0, obj["rest_z"])) @ m


def key_rect(obj, cam, sc):
    """Crop rectangle of a key in render pixels (x, y from top-left, w, h)."""
    from bpy_extras.object_utils import world_to_camera_view
    deps = bpy.context.evaluated_depsgraph_get()
    ev = obj.evaluated_get(deps)
    pts = [ev.matrix_world @ Vector(c) for c in ev.bound_box]
    xs, ys = [], []
    for p in pts:
        co = world_to_camera_view(sc, cam, p)
        xs.append(co.x)
        ys.append(co.y)
    rx, ry = sc.render.resolution_x, sc.render.resolution_y
    pad = 6
    x0 = max(0, int(min(xs) * rx) - pad)
    x1 = min(rx, int(max(xs) * rx) + pad)
    y0 = max(0, int((1 - max(ys)) * ry) - pad)
    y1 = min(ry, int((1 - min(ys)) * ry) + pad)
    return x0, y0, x1 - x0, y1 - y0


def render(path):
    sc = bpy.context.scene
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main():
    args = parse_args()
    out = os.path.abspath(args["out"])
    os.makedirs(out, exist_ok=True)
    objs, cam = build_scene(args)
    sc = bpy.context.scene
    PRESS["deg"], PRESS["hinge_back"] = args["press_deg"], args["hinge_back"]
    if args["keys"] is None:
        render(os.path.join(out, "keyboard.png"))
    if args["preview"] or args["only_up"]:
        return
    rects = {}
    for i, (o, kk) in objs.items():
        if args["keys"] is not None and i not in args["keys"]:
            continue
        # crop around the key both up and pressed: the front edge moves when
        # the key goes down
        x, y, w, h = key_rect(o, cam, sc)
        press(o, True)
        bpy.context.view_layer.update()
        px, py, pw, ph = key_rect(o, cam, sc)
        press(o, False)
        bpy.context.view_layer.update()
        x1, y1 = max(x + w, px + pw), max(y + h, py + ph)
        x, y = min(x, px), min(y, py)
        w, h = x1 - x, y1 - y
        sc.render.use_border = True
        sc.render.use_crop_to_border = True
        rx, ry = sc.render.resolution_x, sc.render.resolution_y
        sc.render.border_min_x, sc.render.border_max_x = x / rx, (x + w) / rx
        sc.render.border_min_y, sc.render.border_max_y = 1 - (y + h) / ry, 1 - y / ry
        press(o, True)
        render(os.path.join(out, f"key_{i:02d}.png"))
        press(o, False)
        rects[i] = {"x": x, "y": y, "w": w, "h": h, "black": kk["black"], "note": FIRST_NOTE + i}
    sc.render.use_border = False
    if args["keys"] is not None:
        print("rects", json.dumps(rects))
        return
    with open(os.path.join(out, "keys.json"), "w") as f:
        json.dump({"width": sc.render.resolution_x, "height": sc.render.resolution_y, "keys": rects}, f, indent=1)


main()
