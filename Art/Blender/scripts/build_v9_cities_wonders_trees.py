"""
Society V - v9 High-Fidelity Botanical Trees, Modular Multi-Era Cities, River Bridges & World Wonders
Runs headlessly in Blender 5.3+ to export FBX assets to Art/Exports/HighPoly/.
"""
import math
import os
import random
import bmesh
import bpy
from mathutils import Euler, Matrix, Vector, noise

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
EXPORT_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "Exports", "HighPoly"))
os.makedirs(EXPORT_DIR, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.01  # Unreal cm scale


def make_mat(name, color, rough=0.72, metal=0.0):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name=name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        if bsdf:
            bsdf.inputs["Base Color"].default_value = (*color, 1.0)
            bsdf.inputs["Roughness"].default_value = rough
            bsdf.inputs["Metallic"].default_value = metal
    return mat


def add_uv_and_smooth(obj, smooth=True):
    mesh = obj.data
    if not mesh.uv_layers:
        mesh.uv_layers.new(name="UVMap")
    uv = mesh.uv_layers.active.data
    verts = mesh.vertices
    for poly in mesh.polygons:
        poly.use_smooth = smooth
        n = poly.normal
        ax = max((abs(n.x), 0), (abs(n.y), 1), (abs(n.z), 2))[1]
        for li in poly.loop_indices:
            co = verts[mesh.loops[li].vertex_index].co
            if ax == 0:
                uv[li].uv = (co.y * 0.02, co.z * 0.02)
            elif ax == 1:
                uv[li].uv = (co.x * 0.02, co.z * 0.02)
            else:
                uv[li].uv = (co.x * 0.02, co.y * 0.02)


def export_objs(objs, filename):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    active = bpy.context.view_layer.objects.active
    add_uv_and_smooth(active, smooth=True)
    # Apply transforms
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    out_path = os.path.join(EXPORT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
    )
    polys = len(active.data.polygons)
    print(f"Exported {filename}: {polys} polys")


def make_box(name, size, loc, rot=(0, 0, 0), mat=None):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x *= size[0]
        v.co.y *= size[1]
        v.co.z *= size[2]
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(size) * 0.06, segments=1, affect="EDGES")
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    if mat:
        o.data.materials.append(mat)
    return o


def make_cyl(name, r1, r2, depth, segs, loc, rot=(0, 0, 0), mat=None):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=depth)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    if mat:
        o.data.materials.append(mat)
    return o


def make_organic_leaf_bough(bm, center, rad_xy, rad_z, seed, subdiv=2):
    """Add a sculpted, multi-frequency crinkled botanical foliage bough (NOT a smooth ball!)."""
    ret = bmesh.ops.create_icosphere(bm, subdivisions=subdiv, radius=1.0)
    verts = ret["verts"]
    off = Vector((seed * 7.13, seed * 13.7, seed * 3.91))
    for v in verts:
        p = v.co.copy()
        n1 = noise.noise(p * 1.8 + off)
        n2 = noise.noise(p * 3.7 - off * 0.6)
        # Flatten underside slightly like real tree crowns and crinkle edges like leaf clusters
        squash_z = 0.72 if p.z < 0 else 1.08
        disp = 1.0 + 0.24 * n1 + 0.14 * n2
        v.co.x = center.x + p.x * rad_xy * disp
        v.co.y = center.y + p.y * rad_xy * disp
        v.co.z = center.z + p.z * rad_z * squash_z * disp


def build_broadleaf_tree(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    mat_bark = make_mat("MAT_Bark", (0.24, 0.16, 0.10), rough=0.88)
    mat_leaf = make_mat("MAT_Leaf", (0.20, 0.34, 0.14), rough=0.68)

    # 1. Organic flared trunk + 6 branching limbs
    bm_bark = bmesh.new()
    trunk_h = rng.uniform(11.5, 13.8)
    segs = 8
    rings = 6
    ring_verts = []
    for r in range(rings):
        t = r / (rings - 1)
        z = t * trunk_h
        rad = 2.6 * (1.0 - t * 0.58) + (0.9 if r == 0 else 0.0)
        lean_x = math.sin(t * 2.1 + seed) * 0.9
        lean_y = math.cos(t * 1.9 + seed) * 0.9
        rv = []
        for s in range(segs):
            a = (s / segs) * math.tau
            flare = 1.0 + (0.25 * math.sin(a * 3.0 + seed) if r == 0 else 0.0)
            rv.append(bm_bark.verts.new((lean_x + math.cos(a) * rad * flare, lean_y + math.sin(a) * rad * flare, z)))
        ring_verts.append(rv)
    for r in range(rings - 1):
        for s in range(segs):
            sn = (s + 1) % segs
            bm_bark.faces.new((ring_verts[r][s], ring_verts[r][sn], ring_verts[r + 1][sn], ring_verts[r + 1][s]))

    # Add 5 visible structural branches reaching into crown
    bough_anchors = []
    for b in range(5):
        ang = (b / 5.0) * math.tau + rng.uniform(-0.3, 0.3)
        b_len = rng.uniform(6.5, 9.5)
        b_start = Vector((0.0, 0.0, trunk_h * rng.uniform(0.62, 0.88)))
        b_end = b_start + Vector((math.cos(ang) * b_len, math.sin(ang) * b_len, rng.uniform(4.5, 7.5)))
        bough_anchors.append((b_end, rng.uniform(4.8, 6.6), rng.uniform(3.8, 5.2)))
        # Create branch limb prism
        d = (b_end - b_start).normalized()
        up = Vector((0, 0, 1))
        side = d.cross(up).normalized() if abs(d.z) < 0.95 else Vector((1, 0, 0))
        perp = d.cross(side).normalized()
        r0, r1 = 1.05, 0.42
        b0, b1 = [], []
        for s in range(5):
            a = (s / 5.0) * math.tau
            off0 = (side * math.cos(a) + perp * math.sin(a)) * r0
            off1 = (side * math.cos(a) + perp * math.sin(a)) * r1
            b0.append(bm_bark.verts.new(b_start + off0))
            b1.append(bm_bark.verts.new(b_end + off1))
        for s in range(5):
            sn = (s + 1) % 5
            bm_bark.faces.new((b0[s], b0[sn], b1[sn], b1[s]))

    me_bark = bpy.data.meshes.new("Bark")
    bm_bark.to_mesh(me_bark)
    bm_bark.free()
    o_bark = bpy.data.objects.new("Bark", me_bark)
    bpy.context.collection.objects.link(o_bark)
    o_bark.data.materials.append(mat_bark)

    # 2. High-detail multi-cluster organic botanical foliage crown (18 sculpted crinkled leaf boughs!)
    bm_leaf = bmesh.new()
    # Top crown tufts (high-res subdiv=3 crinkled leafy tufts!)
    make_organic_leaf_bough(bm_leaf, Vector((0, 0, trunk_h + 9.2)), 6.8, 5.2, seed + 1, subdiv=3)
    make_organic_leaf_bough(bm_leaf, Vector((rng.uniform(-2, 2), rng.uniform(-2, 2), trunk_h + 12.2)), 5.0, 4.0, seed + 2, subdiv=2)
    # Main limb boughs + outer ruffled sub-tufts
    for idx, (pos, rxy, rz) in enumerate(bough_anchors):
        make_organic_leaf_bough(bm_leaf, pos + Vector((0, 0, 1.5)), rxy * 1.08, rz * 1.05, seed + 10 + idx * 3, subdiv=3)
        ang = math.atan2(pos.y, pos.x) + rng.uniform(-0.45, 0.45)
        sat = pos + Vector((math.cos(ang) * 3.4, math.sin(ang) * 3.4, rng.uniform(-1.0, 2.4)))
        make_organic_leaf_bough(bm_leaf, sat, rxy * 0.72, rz * 0.70, seed + 40 + idx * 5, subdiv=2)
        sat2 = pos + Vector((math.cos(ang + 1.2) * 2.6, math.sin(ang + 1.2) * 2.6, rng.uniform(1.0, 3.5)))
        make_organic_leaf_bough(bm_leaf, sat2, rxy * 0.56, rz * 0.54, seed + 80 + idx * 7, subdiv=2)

    me_leaf = bpy.data.meshes.new("Leaf")
    bm_leaf.to_mesh(me_leaf)
    bm_leaf.free()
    o_leaf = bpy.data.objects.new("Leaf", me_leaf)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(mat_leaf)

    export_objs([o_bark, o_leaf], filename)


def build_conifer_tree(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    mat_bark = make_mat("MAT_Bark", (0.22, 0.14, 0.09), rough=0.88)
    mat_leaf = make_mat("MAT_Leaf", (0.14, 0.28, 0.14), rough=0.70)

    total_h = rng.uniform(25.0, 29.0)
    o_bark = make_cyl("Trunk", 1.85, 0.25, total_h * 0.88, 7, (0, 0, total_h * 0.44), mat=mat_bark)

    # 8 layered whorls of sculpted drooping evergreen boughs (NOT plain cones!)
    bm_leaf = bmesh.new()
    tiers = 8
    for t in range(tiers):
        frac = t / (tiers - 1)
        z = 4.5 + frac * (total_h - 6.0)
        whorl_r = (1.0 - frac * 0.78) * 9.8 + 1.4
        n_boughs = 7 if t < 4 else (5 if t < 7 else 3)
        for b in range(n_boughs):
            ang = (b / n_boughs) * math.tau + t * 0.62 + rng.uniform(-0.18, 0.18)
            tip_r = whorl_r * rng.uniform(0.86, 1.14)
            droop = -1.6 * (1.0 - frac * 0.7)
            cx = math.cos(ang) * tip_r * 0.56
            cy = math.sin(ang) * tip_r * 0.56
            cz = z + droop * 0.5
            # Elongated radial pine bough cluster (subdiv=2 sculpted conifer needles!)
            ret = bmesh.ops.create_icosphere(bm_leaf, subdivisions=2, radius=1.0)
            ca, sa = math.cos(ang), math.sin(ang)
            off = Vector((seed + t * 3.1 + b, b * 5.7, t * 2.3))
            for v in ret["verts"]:
                p = v.co.copy()
                # Stretch along radial branch direction + crinkle pine needles
                n = noise.noise(p * 2.5 + off)
                rx = p.x * (tip_r * 0.52) * (1.0 + 0.22 * n)
                ry = p.y * (whorl_r * 0.28) * (1.0 + 0.25 * n)
                rz = p.z * (1.85 - frac * 0.65) * (1.0 + 0.20 * n)
                # Droop outer tip
                rz += droop * max(0.0, p.x) * 0.55
                v.co.x = cx + rx * ca - ry * sa
                v.co.y = cy + rx * sa + ry * ca
                v.co.z = cz + rz
    # Sharp natural pine spire apex
    make_organic_leaf_bough(bm_leaf, Vector((0, 0, total_h + 0.4)), 2.2, 3.6, seed + 99, subdiv=1)

    me_leaf = bpy.data.meshes.new("PineNeedles")
    bm_leaf.to_mesh(me_leaf)
    bm_leaf.free()
    o_leaf = bpy.data.objects.new("PineNeedles", me_leaf)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(mat_leaf)

    export_objs([o_bark, o_leaf], filename)


def build_jungle_tree(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    mat_bark = make_mat("MAT_Bark", (0.24, 0.18, 0.11), rough=0.86)
    mat_leaf = make_mat("MAT_Leaf", (0.12, 0.38, 0.14), rough=0.64)

    # Tall curved rainforest emergent tree + wide layered tropical umbrella crown + flanking palm!
    bm_bark = bmesh.new()
    for stem_i, (ox, oy, h, lean, rad0) in enumerate([
        (0.0, 0.0, 20.0, 2.2, 2.2),
        (5.5, -3.5, 14.5, 3.8, 1.3),
    ]):
        rings = 7
        segs = 7
        rv_all = []
        for r in range(rings):
            t = r / (rings - 1)
            z = t * h
            rad = rad0 * (1.0 - t * 0.55) + (0.9 if r == 0 else 0.0)
            lx = ox + math.sin(t * 2.3 + stem_i * 2.0) * lean
            ly = oy + math.cos(t * 1.8 + stem_i * 2.0) * lean * 0.7
            rv = []
            for s in range(segs):
                a = (s / segs) * math.tau
                rv.append(bm_bark.verts.new((lx + math.cos(a) * rad, ly + math.sin(a) * rad, z)))
            rv_all.append(rv)
        for r in range(rings - 1):
            for s in range(segs):
                sn = (s + 1) % segs
                bm_bark.faces.new((rv_all[r][s], rv_all[r][sn], rv_all[r + 1][sn], rv_all[r + 1][s]))

    me_bark = bpy.data.meshes.new("JungleBark")
    bm_bark.to_mesh(me_bark)
    bm_bark.free()
    o_bark = bpy.data.objects.new("JungleBark", me_bark)
    bpy.context.collection.objects.link(o_bark)
    o_bark.data.materials.append(mat_bark)

    bm_leaf = bmesh.new()
    # Wide flat-topped tropical emergent canopy
    for k in range(9):
        a = (k / 9.0) * math.tau
        r = 7.5 if k < 6 else 3.5
        z = 20.5 + (2.5 if k >= 6 else rng.uniform(-1.5, 1.8))
        make_organic_leaf_bough(bm_leaf, Vector((math.cos(a) * r, math.sin(a) * r, z)), 5.8, 3.2, seed + 20 + k, subdiv=2)
    # Arching palm fronds on secondary tropical stem
    palm_top = Vector((5.5 + math.sin(2.3 + 2.0) * 3.8, -3.5 + math.cos(1.8 + 2.0) * 2.66, 14.5))
    for f in range(7):
        ang = (f / 7.0) * math.tau
        ca, sa = math.cos(ang), math.sin(ang)
        frond_len = 8.5
        prev = None
        for s in range(5):
            t = s / 4.0
            r = t * frond_len
            z = palm_top.z + math.sin(t * 2.2) * 2.2 - t * t * 3.2
            w = math.sin(t * math.pi) * 1.45 + 0.25
            vL = bm_leaf.verts.new((palm_top.x + r * ca - w * sa, palm_top.y + r * sa + w * ca, z))
            vR = bm_leaf.verts.new((palm_top.x + r * ca + w * sa, palm_top.y + r * sa - w * ca, z))
            if prev is not None:
                bm_leaf.faces.new((prev[0], prev[1], vR, vL))
            prev = (vL, vR)

    me_leaf = bpy.data.meshes.new("JungleCanopy")
    bm_leaf.to_mesh(me_leaf)
    bm_leaf.free()
    o_leaf = bpy.data.objects.new("JungleCanopy", me_leaf)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(mat_leaf)

    export_objs([o_bark, o_leaf], filename)


# ==============================================================================
# MODULAR MULTI-ERA CITY BUILDINGS + RIVER BRIDGE (Each piece conforms to terrain!)
# ==============================================================================
def build_city_ancient_hut():
    reset_scene()
    m_wall = make_mat("MAT_Stone", (0.64, 0.56, 0.44), rough=0.86)
    m_roof = make_mat("MAT_Roof", (0.56, 0.40, 0.22), rough=0.88)
    m_wood = make_mat("MAT_Wood", (0.32, 0.22, 0.13), rough=0.85)
    objs = [
        make_cyl("HutBase", 5.8, 5.4, 5.2, 10, (0, 0, 2.0), mat=m_wall),
        make_cyl("ThatchRoof", 7.4, 0.5, 5.6, 10, (0, 0, 7.0), mat=m_roof),
        make_box("PorchL", (0.8, 0.8, 4.5), (5.5, -1.6, 2.0), mat=m_wood),
        make_box("PorchR", (0.8, 0.8, 4.5), (5.5, 1.6, 2.0), mat=m_wood),
        make_box("Door", (0.8, 2.2, 3.2), (5.2, 0, 1.4), mat=m_wood),
    ]
    export_objs(objs, "SM_CityBldg_Ancient_Hut.fbx")


def build_city_ancient_keep():
    reset_scene()
    m_wall = make_mat("MAT_Stone", (0.68, 0.60, 0.48), rough=0.82)
    m_roof = make_mat("MAT_Roof", (0.64, 0.32, 0.18), rough=0.76)
    m_wood = make_mat("MAT_Wood", (0.30, 0.20, 0.12), rough=0.85)
    objs = [
        make_box("Plinth", (18.0, 16.0, 3.0), (0, 0, 0.5), mat=m_wall),
        make_box("MainHall", (13.0, 10.0, 8.0), (0, 0, 5.5), mat=m_wall),
        make_box("UpperStep", (9.0, 7.0, 4.5), (0, 0, 11.2), mat=m_wall),
        make_cyl("CentralRoof", 6.2, 0.8, 4.2, 4, (0, 0, 15.2), rot=(0, 0, math.pi / 4), mat=m_roof),
        make_box("SideWing", (6.0, 13.0, 5.5), (-6.5, 0, 4.2), mat=m_wall),
        make_box("Gate", (2.0, 3.4, 4.2), (6.4, 0, 3.8), mat=m_wood),
    ]
    export_objs(objs, "SM_CityBldg_Ancient_Keep.fbx")


def build_city_classical_villa():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.78, 0.73, 0.63), rough=0.74)
    m_roof = make_mat("MAT_Roof", (0.68, 0.28, 0.17), rough=0.72)
    objs = [
        make_box("Foundation", (10.5, 8.2, 2.2), (0, 0, 0.2), mat=m_stone),
        make_box("VillaBody", (9.6, 7.2, 6.4), (0, 0, 4.2), mat=m_stone),
        make_cyl("TerracottaRoof", 7.8, 0.4, 3.8, 4, (0, 0, 9.2), rot=(0, 0, math.pi / 4), mat=m_roof),
    ]
    for cy in (-2.4, 0.0, 2.4):
        objs.append(make_cyl(f"Col_{cy}", 0.45, 0.42, 5.6, 8, (5.2, cy, 4.0), mat=m_stone))
    export_objs(objs, "SM_CityBldg_Classical_Villa.fbx")


def build_city_classical_forum():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.82, 0.78, 0.70), rough=0.70)
    m_roof = make_mat("MAT_Roof", (0.72, 0.26, 0.16), rough=0.70)
    objs = [
        make_box("BaseStep1", (20.0, 15.0, 2.4), (0, 0, 0.4), mat=m_stone),
        make_box("BaseStep2", (18.2, 13.4, 1.4), (0, 0, 2.2), mat=m_stone),
        make_box("Cella", (13.2, 8.6, 8.5), (0, 0, 7.0), mat=m_stone),
        make_cyl("Roof", 12.2, 0.6, 4.8, 4, (0, 0, 13.4), rot=(0, 0, math.pi / 4), mat=m_roof),
    ]
    for ix in range(-3, 4):
        for iy in (-1, 1):
            objs.append(make_cyl(f"Col_{ix}_{iy}", 0.55, 0.48, 8.2, 8, (ix * 2.5, iy * 5.6, 7.0), mat=m_stone))
    export_objs(objs, "SM_CityBldg_Classical_Forum.fbx")


def build_city_medieval_house():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.58, 0.55, 0.50), rough=0.80)
    m_timber = make_mat("MAT_Wood", (0.30, 0.20, 0.13), rough=0.82)
    m_roof = make_mat("MAT_Roof", (0.38, 0.24, 0.20), rough=0.76)
    objs = [
        make_box("LowerStone", (8.8, 7.2, 4.6), (0, 0, 1.8), mat=m_stone),
        make_box("UpperJetty", (9.6, 8.0, 5.2), (0, 0, 6.6), mat=m_stone),
        make_box("BeamH", (9.9, 8.3, 0.6), (0, 0, 4.3), mat=m_timber),
        make_cyl("SteepRoof", 7.6, 0.3, 6.2, 4, (0, 0, 12.2), rot=(0, 0, math.pi / 4), mat=m_roof),
        make_box("Chimney", (1.4, 1.4, 5.5), (-2.5, 2.2, 13.0), mat=m_stone),
    ]
    export_objs(objs, "SM_CityBldg_Medieval_House.fbx")


def build_city_medieval_keep():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.55, 0.54, 0.52), rough=0.80)
    m_roof = make_mat("MAT_Roof", (0.24, 0.28, 0.36), rough=0.68)
    objs = [
        make_box("KeepBase", (15.0, 15.0, 14.0), (0, 0, 6.2), mat=m_stone),
        make_box("KeepCrown", (16.0, 16.0, 2.0), (0, 0, 14.0), mat=m_stone),
        make_cyl("CenterSpire", 5.8, 0.4, 8.5, 8, (0, 0, 19.0), mat=m_roof),
    ]
    for sx in (-7.2, 7.2):
        for sy in (-7.2, 7.2):
            objs.append(make_cyl(f"Turret_{sx}_{sy}", 2.6, 2.5, 16.5, 10, (sx, sy, 7.5), mat=m_stone))
            objs.append(make_cyl(f"Cap_{sx}_{sy}", 3.1, 0.2, 5.2, 10, (sx, sy, 18.2), mat=m_roof))
    export_objs(objs, "SM_CityBldg_Medieval_Keep.fbx")


def build_city_industrial_factory():
    reset_scene()
    m_brick = make_mat("MAT_Roof", (0.54, 0.26, 0.20), rough=0.78)
    m_steel = make_mat("MAT_Stone", (0.34, 0.36, 0.38), rough=0.62, metal=0.25)
    objs = [
        make_box("Hall", (14.0, 9.5, 9.5), (0, 0, 4.2), mat=m_brick),
        make_box("RoofMonitor", (13.0, 4.2, 2.6), (0, 0, 10.2), mat=m_steel),
        make_cyl("Stack1", 1.4, 0.9, 19.0, 10, (-4.5, -3.5, 9.0), mat=m_brick),
        make_cyl("Stack2", 1.2, 0.8, 16.0, 10, (-1.5, -3.5, 7.5), mat=m_brick),
    ]
    export_objs(objs, "SM_CityBldg_Industrial_Factory.fbx")


def build_city_modern_tower():
    reset_scene()
    m_glass = make_mat("MAT_Glass", (0.30, 0.44, 0.56), rough=0.22, metal=0.65)
    m_conc = make_mat("MAT_Stone", (0.64, 0.66, 0.68), rough=0.58, metal=0.15)
    objs = [
        make_box("Podium", (12.0, 12.0, 6.0), (0, 0, 2.5), mat=m_conc),
        make_box("TowerMid", (9.2, 9.2, 22.0), (0, 0, 15.0), mat=m_glass),
        make_box("TowerTop", (6.6, 6.6, 10.0), (0, 0, 30.0), mat=m_glass),
        make_box("Crown", (7.0, 7.0, 1.2), (0, 0, 35.4), mat=m_conc),
        make_cyl("Spire", 0.35, 0.08, 6.0, 6, (0, 0, 38.8), mat=m_conc),
    ]
    export_objs(objs, "SM_CityBldg_Modern_Tower.fbx")


def build_city_bridge():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.66, 0.62, 0.54), rough=0.80)
    m_road = make_mat("MAT_Road", (0.48, 0.44, 0.38), rough=0.84)
    objs = [
        make_box("Deck", (30.0, 8.4, 1.8), (0, 0, 4.2), mat=m_road),
        make_box("ParapetL", (30.0, 1.0, 1.8), (0, -3.8, 5.8), mat=m_stone),
        make_box("ParapetR", (30.0, 1.0, 1.8), (0, 3.8, 5.8), mat=m_stone),
        make_box("PierL", (3.6, 9.2, 8.0), (-11.0, 0, 1.0), mat=m_stone),
        make_box("PierC", (3.6, 9.2, 8.0), (0.0, 0, 1.0), mat=m_stone),
        make_box("PierR", (3.6, 9.2, 8.0), (11.0, 0, 1.0), mat=m_stone),
        make_box("RampL", (6.0, 8.2, 2.4), (-16.5, 0, 2.4), rot=(0, 0.35, 0), mat=m_road),
        make_box("RampR", (6.0, 8.2, 2.4), (16.5, 0, 2.4), rot=(0, -0.35, 0), mat=m_road),
    ]
    export_objs(objs, "SM_CityBldg_Bridge.fbx")


# ==============================================================================
# WORLD WONDER CONSTRUCTION BLUEPRINT + 7 ICONIC WORLD WONDER ARCHETYPES
# ==============================================================================
def build_wonder_construction():
    """Unmistakable Civ V Wonder-Under-Construction scaffolding, stone foundation & wooden crane!"""
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.72, 0.68, 0.60), rough=0.84)
    m_wood = make_mat("MAT_Wood", (0.46, 0.30, 0.16), rough=0.82)
    m_rope = make_mat("MAT_Gold", (0.78, 0.66, 0.34), rough=0.65)
    objs = [
        # Partially built stepped stone foundation
        make_box("BasePlinth", (34.0, 34.0, 4.5), (0, 0, 1.2), mat=m_stone),
        make_box("HalfWallN", (26.0, 4.0, 9.0), (0, 11.0, 6.8), mat=m_stone),
        make_box("HalfWallW", (4.0, 24.0, 7.5), (-11.0, 0, 6.0), mat=m_stone),
        make_box("StoneBlock1", (5.5, 4.5, 3.8), (6.0, -6.0, 5.2), mat=m_stone),
        make_box("StoneBlock2", (4.5, 4.5, 3.8), (11.0, -2.0, 5.2), mat=m_stone),
    ]
    # Perimeter timber scaffolding towers + planks
    for sx in (-15.0, -5.0, 5.0, 15.0):
        for sy in (-15.0, 15.0):
            objs.append(make_box(f"Post_{sx}_{sy}", (1.1, 1.1, 22.0), (sx, sy, 11.0), mat=m_wood))
    for sz in (9.0, 16.0):
        objs.append(make_box(f"WalkN_{sz}", (32.0, 2.4, 0.9), (0, 15.0, sz), mat=m_wood))
        objs.append(make_box(f"WalkS_{sz}", (32.0, 2.4, 0.9), (0, -15.0, sz), mat=m_wood))
    # Tall wooden medieval crane + angled jib boom + suspended stone block!
    objs.append(make_cyl("CraneMast", 1.4, 1.1, 30.0, 8, (4.0, 2.0, 15.0), mat=m_wood))
    objs.append(make_box("CraneBoom", (22.0, 1.3, 1.3), (11.0, 2.0, 28.0), rot=(0, -0.38, 0), mat=m_wood))
    objs.append(make_cyl("CraneCable", 0.25, 0.25, 11.0, 6, (19.0, 2.0, 25.0), mat=m_rope))
    objs.append(make_box("HoistedBlock", (4.8, 4.2, 3.6), (19.0, 2.0, 18.5), mat=m_stone))
    export_objs(objs, "SM_Wonder_Construction.fbx")


def build_wonder_pyramid():
    reset_scene()
    m_sand = make_mat("MAT_Stone", (0.82, 0.72, 0.50), rough=0.76)
    m_gold = make_mat("MAT_Gold", (0.90, 0.74, 0.26), rough=0.35, metal=0.75)
    objs = [
        make_box("Terrace", (42.0, 42.0, 2.8), (0, 0, 0.6), mat=m_sand),
        make_cyl("GreatPyramid", 24.0, 1.8, 28.0, 4, (0, 0, 15.2), rot=(0, 0, math.pi / 4), mat=m_sand),
        make_cyl("GoldCap", 2.2, 0.1, 3.2, 4, (0, 0, 30.6), rot=(0, 0, math.pi / 4), mat=m_gold),
        make_cyl("MiniPyr", 9.0, 0.5, 10.5, 4, (16.5, -14.0, 6.2), rot=(0, 0, math.pi / 4), mat=m_sand),
    ]
    export_objs(objs, "SM_Wonder_Pyramid.fbx")


def build_wonder_stonehenge():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.58, 0.58, 0.55), rough=0.86)
    objs = [make_cyl("EarthMound", 23.0, 20.0, 2.4, 24, (0, 0, 0.4), mat=m_stone)]
    n_stones = 10
    r = 16.0
    for i in range(n_stones):
        a = (i / n_stones) * math.tau
        x, y = math.cos(a) * r, math.sin(a) * r
        objs.append(make_box(f"Pillar_{i}", (2.6, 3.8, 12.5), (x, y, 6.8), rot=(0, 0, a), mat=m_stone))
        if i % 2 == 0:
            an = ((i + 0.5) / n_stones) * math.tau
            objs.append(make_box(f"Lintel_{i}", (3.0, 11.2, 2.4), (math.cos(an) * r, math.sin(an) * r, 13.8), rot=(0, 0, an), mat=m_stone))
    objs.append(make_box("Altar", (5.0, 3.0, 2.5), (0, 0, 2.0), mat=m_stone))
    export_objs(objs, "SM_Wonder_Stonehenge.fbx")


def build_wonder_library():
    reset_scene()
    m_marble = make_mat("MAT_Stone", (0.88, 0.85, 0.78), rough=0.58)
    m_roof = make_mat("MAT_Roof", (0.72, 0.30, 0.18), rough=0.68)
    m_gold = make_mat("MAT_Gold", (0.86, 0.70, 0.28), rough=0.35, metal=0.70)
    objs = [
        make_box("Step1", (38.0, 28.0, 2.4), (0, 0, 0.5), mat=m_marble),
        make_box("Step2", (35.0, 25.0, 1.8), (0, 0, 2.6), mat=m_marble),
        make_box("Cella", (26.0, 16.0, 13.0), (0, 0, 9.8), mat=m_marble),
        make_box("Entablature", (34.0, 24.0, 2.4), (0, 0, 17.4), mat=m_marble),
        make_cyl("PedimentRoof", 21.0, 1.2, 7.5, 4, (0, 0, 22.0), rot=(0, 0, math.pi / 4), mat=m_roof),
        make_box("GoldFrieze", (34.4, 24.4, 0.8), (0, 0, 17.4), mat=m_gold),
    ]
    for ix in range(-4, 5):
        for iy in (-1, 1):
            objs.append(make_cyl(f"Col_{ix}_{iy}", 0.9, 0.8, 13.0, 10, (ix * 3.8, iy * 10.6, 9.8), mat=m_marble))
    export_objs(objs, "SM_Wonder_Library.fbx")


def build_wonder_colossus():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.72, 0.70, 0.65), rough=0.76)
    m_bronze = make_mat("MAT_Gold", (0.64, 0.52, 0.28), rough=0.38, metal=0.82)
    objs = [
        make_cyl("HarborBase", 15.0, 13.0, 8.0, 12, (0, 0, 3.0), mat=m_stone),
        make_cyl("LegL", 2.6, 2.2, 14.0, 8, (-3.6, 0, 13.0), rot=(0, 0.14, 0), mat=m_bronze),
        make_cyl("LegR", 2.6, 2.2, 14.0, 8, (3.6, 0, 13.0), rot=(0, -0.14, 0), mat=m_bronze),
        make_box("Torso", (8.8, 5.2, 12.0), (0, 0, 24.5), mat=m_bronze),
        make_cyl("Head", 2.8, 2.6, 5.2, 10, (0, 0, 33.2), mat=m_bronze),
        make_cyl("RaisedArm", 1.5, 1.2, 13.0, 8, (5.5, 0, 33.0), rot=(0, -0.25, 0), mat=m_bronze),
        make_cyl("Torch", 2.4, 0.6, 4.5, 8, (7.2, 0, 40.5), mat=m_bronze),
    ]
    export_objs(objs, "SM_Wonder_Colossus.fbx")


def build_wonder_mountain_citadel():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.76, 0.74, 0.70), rough=0.74)
    m_roof = make_mat("MAT_Roof", (0.24, 0.34, 0.50), rough=0.62)
    objs = [
        make_box("Terrace1", (32.0, 24.0, 8.0), (0, 0, 2.0), mat=m_stone),
        make_box("Terrace2", (24.0, 18.0, 9.0), (-2.0, 0, 9.5), mat=m_stone),
        make_box("PalaceHall", (18.0, 11.0, 10.0), (-2.0, 0, 18.0), mat=m_stone),
        make_cyl("MainRoof", 11.5, 0.5, 6.5, 4, (-2.0, 0, 26.0), rot=(0, 0, math.pi / 4), mat=m_roof),
        make_cyl("HighTower", 3.6, 3.2, 24.0, 10, (10.5, 5.5, 16.0), mat=m_stone),
        make_cyl("TowerSpire", 4.2, 0.2, 9.5, 10, (10.5, 5.5, 32.5), mat=m_roof),
        make_cyl("SideTower", 3.0, 2.8, 18.0, 10, (-12.0, -5.5, 13.0), mat=m_stone),
        make_cyl("SideSpire", 3.5, 0.2, 7.0, 10, (-12.0, -5.5, 25.0), mat=m_roof),
    ]
    export_objs(objs, "SM_Wonder_MountainCitadel.fbx")


def build_wonder_dome():
    reset_scene()
    m_marble = make_mat("MAT_Stone", (0.90, 0.87, 0.82), rough=0.52)
    m_gold = make_mat("MAT_Gold", (0.86, 0.70, 0.24), rough=0.32, metal=0.78)
    objs = [
        make_box("Plinth", (38.0, 38.0, 3.2), (0, 0, 0.8), mat=m_marble),
        make_box("MainBody", (26.0, 26.0, 13.0), (0, 0, 8.8), mat=m_marble),
        make_cyl("Drum", 10.5, 10.0, 5.0, 16, (0, 0, 17.5), mat=m_marble),
    ]
    # Sculpted onion/imperial dome
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=10.0)
    for v in bm.verts:
        if v.co.z < 0:
            v.co.z = 0
        else:
            v.co.z *= 1.15
    me = bpy.data.meshes.new("Dome")
    bm.to_mesh(me)
    bm.free()
    o_dome = bpy.data.objects.new("Dome", me)
    bpy.context.collection.objects.link(o_dome)
    o_dome.location = (0, 0, 19.5)
    o_dome.data.materials.append(m_gold)
    objs.append(o_dome)
    objs.append(make_cyl("Finial", 0.8, 0.1, 6.0, 8, (0, 0, 33.5), mat=m_gold))
    for sx in (-15.0, 15.0):
        for sy in (-15.0, 15.0):
            objs.append(make_cyl(f"Minaret_{sx}_{sy}", 1.8, 1.3, 24.0, 10, (sx, sy, 13.5), mat=m_marble))
            objs.append(make_cyl(f"Cap_{sx}_{sy}", 2.0, 0.15, 5.0, 10, (sx, sy, 27.8), mat=m_gold))
    export_objs(objs, "SM_Wonder_Dome.fbx")


def build_wonder_tower():
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.76, 0.72, 0.64), rough=0.66)
    m_iron = make_mat("MAT_Gold", (0.58, 0.50, 0.36), rough=0.42, metal=0.72)
    objs = [
        make_box("Base", (22.0, 22.0, 6.0), (0, 0, 2.2), mat=m_stone),
        make_cyl("Tier1", 10.0, 7.6, 14.0, 8, (0, 0, 12.0), mat=m_stone),
        make_cyl("Tier2", 7.2, 4.8, 12.0, 8, (0, 0, 25.0), mat=m_iron),
        make_cyl("Tier3", 4.4, 2.0, 10.0, 8, (0, 0, 36.0), mat=m_iron),
        make_cyl("Spire", 1.2, 0.1, 8.0, 8, (0, 0, 44.5), mat=m_iron),
    ]
    export_objs(objs, "SM_Wonder_Tower.fbx")


def main():
    build_broadleaf_tree("SM_Tree_Broadleaf_A.fbx", seed=101)
    build_broadleaf_tree("SM_Tree_Broadleaf_B.fbx", seed=202)
    build_conifer_tree("SM_Tree_Conifer_A.fbx", seed=303)
    build_conifer_tree("SM_Tree_Conifer_B.fbx", seed=404)
    build_jungle_tree("SM_Tree_Jungle_A.fbx", seed=505)

    build_city_ancient_hut()
    build_city_ancient_keep()
    build_city_classical_villa()
    build_city_classical_forum()
    build_city_medieval_house()
    build_city_medieval_keep()
    build_city_industrial_factory()
    build_city_modern_tower()
    build_city_bridge()

    build_wonder_construction()
    build_wonder_pyramid()
    build_wonder_stonehenge()
    build_wonder_library()
    build_wonder_colossus()
    build_wonder_mountain_citadel()
    build_wonder_dome()
    build_wonder_tower()
    print("=== v9 Blender Asset Build COMPLETE! ===")


if __name__ == "__main__":
    main()
