"""
Society V - v10 Photorealistic Civ V Reference Fidelity Overhaul (Blender 5.3)
Upgrades:
  1. Ultra-fine organic canopy trees (SM_Tree_Broadleaf_A/B, SM_Tree_Conifer_A/B, SM_Tree_Jungle_A)
     built as dense micro-tufted leaf clusters for aerial satellite-like Civ V forest carpets!
  2. Civilized Ancient & Classical architecture (NO mud piles!):
     - SM_CityBldg_Ancient_Hut.fbx: Crisp limestone/sandstone courtyard houses with pitched terracotta roofs & awnings
     - SM_CityBldg_Ancient_Keep.fbx: Monumental Ancient Acropolis / Ziggurat Citadel with colonnade & stone plaza
  3. Natural In-Ground Resource Deposits (NO white spire piles!):
     - SM_Res_GoldVein.fbx: Embedded rocky hillside seam veined with gleaming natural gold ore
     - SM_Res_SilverVein.fbx: Embedded slate outcrop veined with gleaming natural silver ore
     - SM_Res_GemOutcrop.fbx: Natural mossy rock seam embedded with faceted emerald/ruby crystal veins
"""
import math
import os
import random
import bmesh
import bpy
from mathutils import Vector, noise

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
EXPORT_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "Exports", "HighPoly"))
os.makedirs(EXPORT_DIR, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.01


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
                uv[li].uv = (co.y * 0.04, co.z * 0.04)
            elif ax == 1:
                uv[li].uv = (co.x * 0.04, co.z * 0.04)
            else:
                uv[li].uv = (co.x * 0.04, co.y * 0.04)


def export_objs(objs, filename, smooth=True):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    active = bpy.context.view_layer.objects.active
    add_uv_and_smooth(active, smooth=smooth)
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
    print(f"Exported {filename}: {len(active.data.polygons)} polys")


def make_box(name, size, loc, rot=(0, 0, 0), mat=None, bevel_frac=0.05):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x *= size[0]
        v.co.y *= size[1]
        v.co.z *= size[2]
    if bevel_frac > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(size) * bevel_frac, segments=1, affect="EDGES")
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


def make_pitched_roof(name, length_x, width_y, ridge_h, loc, mat=None):
    """Authentic civilized pitched gable roof (terracotta Mediterranean / Near-Eastern tile roof)."""
    bm = bmesh.new()
    hx, hy = length_x * 0.5, width_y * 0.5
    v0 = bm.verts.new((-hx, -hy, 0))
    v1 = bm.verts.new((hx, -hy, 0))
    v2 = bm.verts.new((hx, hy, 0))
    v3 = bm.verts.new((-hx, hy, 0))
    r0 = bm.verts.new((-hx * 0.88, 0, ridge_h))
    r1 = bm.verts.new((hx * 0.88, 0, ridge_h))
    bm.faces.new((v0, v1, r1, r0))
    bm.faces.new((v2, v3, r0, r1))
    bm.faces.new((v0, r0, v3))
    bm.faces.new((v1, v2, r1))
    bm.faces.new((v3, v2, v1, v0))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    o.location = loc
    if mat:
        o.data.materials.append(mat)
    return o


# ==============================================================================
# 1. FINE-GRAINED CIV V AERIAL-SCALE FOREST TREES (20+ tiny crinkled sprigs!)
# ==============================================================================
def add_crinkled_leaf_sprig(bm, center, rxy, rz, seed):
    ret = bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1.0)
    off = Vector((seed * 7.3, seed * 11.9, seed * 5.1))
    for v in ret["verts"]:
        p = v.co.copy()
        n1 = noise.noise(p * 2.4 + off)
        n2 = noise.noise(p * 5.2 - off * 0.7)
        # Irregular angular foliage sprig profile (never smooth spheres!)
        disp = 1.0 + 0.34 * n1 + 0.22 * n2
        sz = 0.65 if p.z < 0 else 1.12
        v.co.x = center.x + p.x * rxy * disp
        v.co.y = center.y + p.y * rxy * disp
        v.co.z = center.z + p.z * rz * sz * disp


def build_aerial_broadleaf(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    m_bark = make_mat("MAT_Bark", (0.20, 0.14, 0.09), rough=0.90)
    m_leaf = make_mat("MAT_Leaf", (0.18, 0.28, 0.12), rough=0.78)

    o_bark = make_cyl("Trunk", 1.5, 0.6, 10.5, 6, (0, 0, 5.0), mat=m_bark)

    # 14 tight, asymmetric crinkled botanical leaf sprigs forming a realistic aerial tree crown!
    bm = bmesh.new()
    add_crinkled_leaf_sprig(bm, Vector((0, 0, 14.5)), 4.4, 3.4, seed + 1)
    add_crinkled_leaf_sprig(bm, Vector((rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), 16.5)), 3.2, 2.6, seed + 2)
    for k in range(7):
        a = (k / 7.0) * math.tau + rng.uniform(-0.25, 0.25)
        dist = rng.uniform(3.2, 5.2)
        z = rng.uniform(10.0, 14.2)
        add_crinkled_leaf_sprig(bm, Vector((math.cos(a) * dist, math.sin(a) * dist, z)), rng.uniform(2.8, 3.8), rng.uniform(2.2, 3.0), seed + 10 + k * 3)
    for k in range(5):
        a = (k / 5.0) * math.tau + 0.4 + rng.uniform(-0.3, 0.3)
        dist = rng.uniform(4.8, 6.4)
        z = rng.uniform(8.2, 11.2)
        add_crinkled_leaf_sprig(bm, Vector((math.cos(a) * dist, math.sin(a) * dist, z)), rng.uniform(2.2, 3.0), rng.uniform(1.8, 2.4), seed + 50 + k * 5)

    me = bpy.data.meshes.new("Canopy")
    bm.to_mesh(me)
    bm.free()
    o_leaf = bpy.data.objects.new("Canopy", me)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(m_leaf)
    export_objs([o_bark, o_leaf], filename, smooth=False)  # Crisp fine micro-faceted leaves catch sunlight like real needles/leaves!


def build_aerial_conifer(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    m_bark = make_mat("MAT_Bark", (0.18, 0.12, 0.08), rough=0.90)
    m_leaf = make_mat("MAT_Leaf", (0.12, 0.24, 0.11), rough=0.78)

    h = rng.uniform(19.0, 22.5)
    o_bark = make_cyl("Trunk", 1.3, 0.25, h * 0.85, 6, (0, 0, h * 0.42), mat=m_bark)

    bm = bmesh.new()
    tiers = 7
    for t in range(tiers):
        frac = t / (tiers - 1)
        z = 3.8 + frac * (h - 4.8)
        rad = (1.0 - frac * 0.78) * 6.8 + 1.1
        nb = 6 if t < 4 else 4
        for b in range(nb):
            a = (b / nb) * math.tau + t * 0.75 + rng.uniform(-0.2, 0.2)
            r = rad * rng.uniform(0.85, 1.15)
            cx, cy = math.cos(a) * r * 0.52, math.sin(a) * r * 0.52
            add_crinkled_leaf_sprig(bm, Vector((cx, cy, z)), r * 0.50, 1.65 - frac * 0.45, seed + t * 11 + b)
    add_crinkled_leaf_sprig(bm, Vector((0, 0, h + 0.5)), 1.6, 2.8, seed + 99)

    me = bpy.data.meshes.new("Needles")
    bm.to_mesh(me)
    bm.free()
    o_leaf = bpy.data.objects.new("Needles", me)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(m_leaf)
    export_objs([o_bark, o_leaf], filename, smooth=False)


def build_aerial_jungle(filename, seed):
    reset_scene()
    rng = random.Random(seed)
    m_bark = make_mat("MAT_Bark", (0.20, 0.15, 0.09), rough=0.88)
    m_leaf = make_mat("MAT_Leaf", (0.10, 0.30, 0.11), rough=0.74)

    o_bark = make_cyl("Trunk", 1.4, 0.6, 13.0, 6, (0, 0, 6.2), mat=m_bark)
    bm = bmesh.new()
    # Wide flat-crowned lush rainforest canopy carpet + radiating palm fronds
    for k in range(10):
        a = (k / 10.0) * math.tau + rng.uniform(-0.2, 0.2)
        dist = rng.uniform(2.0, 6.5)
        z = rng.uniform(11.5, 15.8)
        add_crinkled_leaf_sprig(bm, Vector((math.cos(a) * dist, math.sin(a) * dist, z)), rng.uniform(3.2, 4.6), rng.uniform(2.0, 2.8), seed + 30 + k)
    add_crinkled_leaf_sprig(bm, Vector((0, 0, 16.2)), 4.6, 2.6, seed + 5)

    me = bpy.data.meshes.new("JungleCrown")
    bm.to_mesh(me)
    bm.free()
    o_leaf = bpy.data.objects.new("JungleCrown", me)
    bpy.context.collection.objects.link(o_leaf)
    o_leaf.data.materials.append(m_leaf)
    export_objs([o_bark, o_leaf], filename, smooth=False)


# ==============================================================================
# 2. CIVILIZED ANCIENT & CLASSICAL CITY ARCHITECTURE (ZERO MUD PILES!)
# ==============================================================================
def build_civilized_ancient_house():
    """Crisp Mediterranean/Mesopotamian limestone courtyard villa with terracotta pitched roof & wooden door!"""
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.82, 0.77, 0.67), rough=0.74)
    m_roof = make_mat("MAT_Roof", (0.72, 0.31, 0.19), rough=0.72)
    m_wood = make_mat("MAT_Wood", (0.34, 0.22, 0.13), rough=0.82)
    m_road = make_mat("MAT_Road", (0.62, 0.56, 0.46), rough=0.84)

    objs = [
        # Paved stone foundation courtyard
        make_box("YardPlinth", (12.0, 10.2, 2.2), (0, 0, 0.1), mat=m_road, bevel_frac=0.04),
        # Main whitewashed limestone house
        make_box("MainHouse", (9.2, 6.4, 5.4), (-0.8, -0.8, 3.6), mat=m_stone, bevel_frac=0.04),
        make_pitched_roof("MainRoof", 10.0, 7.2, 3.2, (-0.8, -0.8, 6.2), mat=m_roof),
        # Attached side wing / terrace annex
        make_box("SideWing", (4.6, 5.2, 4.0), (3.4, 1.8, 2.9), mat=m_stone, bevel_frac=0.04),
        make_box("Parapet", (4.8, 5.4, 0.7), (3.4, 1.8, 5.1), mat=m_stone, bevel_frac=0.03),
        # Timber doorway & courtyard wall
        make_box("Door", (0.7, 1.6, 2.8), (3.8, -0.8, 2.4), mat=m_wood, bevel_frac=0.02),
        make_box("YardWall", (7.0, 0.8, 2.2), (-1.5, 4.2, 2.0), mat=m_stone, bevel_frac=0.03),
    ]
    export_objs(objs, "SM_CityBldg_Ancient_Hut.fbx", smooth=False)


def build_civilized_ancient_citadel():
    """Monumental Ancient Palace / Acropolis Citadel with stepped stone terraces, colonnade & pitched temple roof!"""
    reset_scene()
    m_stone = make_mat("MAT_Stone", (0.85, 0.80, 0.71), rough=0.70)
    m_roof = make_mat("MAT_Roof", (0.74, 0.29, 0.17), rough=0.70)
    m_gold = make_mat("MAT_Gold", (0.84, 0.68, 0.26), rough=0.38, metal=0.65)
    m_road = make_mat("MAT_Road", (0.64, 0.58, 0.48), rough=0.84)

    objs = [
        # Broad stone civic plaza
        make_box("CivicPlaza", (26.0, 22.0, 2.6), (0, 0, 0.2), mat=m_road, bevel_frac=0.03),
        # Stepped limestone acropolis platform
        make_box("Platform1", (20.0, 16.0, 3.2), (0, 0, 2.8), mat=m_stone, bevel_frac=0.03),
        make_box("PalaceHall", (14.5, 10.0, 7.2), (0, 0, 7.6), mat=m_stone, bevel_frac=0.03),
        make_pitched_roof("PalaceRoof", 16.0, 11.4, 4.2, (0, 0, 11.2), mat=m_roof),
        make_box("GoldTrim", (15.2, 10.6, 0.8), (0, 0, 11.1), mat=m_gold, bevel_frac=0.02),
        # Flanking guard towers on plaza corners
        make_box("TowerNW", (4.2, 4.2, 10.5), (-9.2, 6.8, 5.6), mat=m_stone, bevel_frac=0.04),
        make_pitched_roof("RoofNW", 4.8, 4.8, 2.4, (-9.2, 6.8, 10.8), mat=m_roof),
        make_box("TowerNE", (4.2, 4.2, 10.5), (9.2, 6.8, 5.6), mat=m_stone, bevel_frac=0.04),
        make_pitched_roof("RoofNE", 4.8, 4.8, 2.4, (9.2, 6.8, 10.8), mat=m_roof),
    ]
    # Classical front colonnade columns
    for cx in (-5.0, -2.5, 0.0, 2.5, 5.0):
        objs.append(make_cyl(f"Col_{cx}", 0.55, 0.48, 6.8, 10, (cx, -6.2, 7.6), mat=m_stone))
    export_objs(objs, "SM_CityBldg_Ancient_Keep.fbx", smooth=False)


# ==============================================================================
# 3. NATURAL IN-GROUND ORE VEINS (GOLD, SILVER, GEMS — NOT PILES!)
# ==============================================================================
def build_inground_ore_vein(filename, ore_mat_name, ore_color, ore_metal, ore_rough, seed):
    """Low natural hillside rock outcrops embedded flush in the ground with gleaming metallic ore seams!"""
    reset_scene()
    rng = random.Random(seed)
    m_rock = make_mat("MAT_Rock", (0.34, 0.31, 0.27), rough=0.88, metal=0.0)
    m_ore = make_mat(ore_mat_name, ore_color, rough=ore_rough, metal=ore_metal)

    bm_rock = bmesh.new()
    bm_ore = bmesh.new()

    # 5 low natural rock beds flush in the earth (spread organically across the tile — NOT spiky spires!)
    patches = [
        (0.0, 0.0, 16.0, 11.0, 5.2),
        (-22.0, 14.0, 13.0, 9.5, 4.2),
        (20.0, -13.0, 14.0, 10.0, 4.5),
        (-16.0, -18.0, 11.0, 8.5, 3.6),
        (19.0, 17.0, 12.0, 9.0, 3.8),
    ]
    for idx, (px, py, rx, ry, rz) in enumerate(patches):
        # Low rough rocky bedrock outcrop embedded in ground
        ret = bmesh.ops.create_icosphere(bm_rock, subdivisions=2, radius=1.0)
        ang = rng.uniform(0, math.tau)
        ca, sa = math.cos(ang), math.sin(ang)
        off = Vector((seed + idx * 5.7, idx * 9.3, seed * 0.4))
        for v in ret["verts"]:
            p = v.co.copy()
            n = noise.noise(p * 2.1 + off)
            # Flatten bottom below ground and keep rock low & craggy
            z_mod = 0.25 if p.z < 0 else (1.0 + 0.35 * n)
            lx = p.x * rx * (1.0 + 0.28 * n)
            ly = p.y * ry * (1.0 + 0.28 * n)
            lz = p.z * rz * z_mod
            v.co.x = px + lx * ca - ly * sa
            v.co.y = py + lx * sa + ly * ca
            v.co.z = lz - 0.8

        # Gleaming metallic ore veins & embedded nuggets emerging directly from the rock face!
        for k in range(5):
            oa = ang + rng.uniform(-1.2, 1.2)
            od = rng.uniform(0.1, 0.72)
            ox = px + math.cos(oa) * rx * od
            oy = py + math.sin(oa) * ry * od
            oz = rz * rng.uniform(0.35, 0.78)
            ret_o = bmesh.ops.create_icosphere(bm_ore, subdivisions=1, radius=1.0)
            sx, sy, sz = rng.uniform(2.2, 4.4), rng.uniform(1.4, 2.8), rng.uniform(1.2, 2.4)
            for v in ret_o["verts"]:
                p = v.co.copy()
                v.co.x = ox + p.x * sx
                v.co.y = oy + p.y * sy
                v.co.z = oz + p.z * sz

    me_r = bpy.data.meshes.new("Bedrock")
    bm_rock.to_mesh(me_r)
    bm_rock.free()
    o_rock = bpy.data.objects.new("Bedrock", me_r)
    bpy.context.collection.objects.link(o_rock)
    o_rock.data.materials.append(m_rock)

    me_o = bpy.data.meshes.new("OreVein")
    bm_ore.to_mesh(me_o)
    bm_ore.free()
    o_ore = bpy.data.objects.new("OreVein", me_o)
    bpy.context.collection.objects.link(o_ore)
    o_ore.data.materials.append(m_ore)

    export_objs([o_rock, o_ore], filename, smooth=False)


def main():
    build_aerial_broadleaf("SM_Tree_Broadleaf_A.fbx", seed=101)
    build_aerial_broadleaf("SM_Tree_Broadleaf_B.fbx", seed=202)
    build_aerial_conifer("SM_Tree_Conifer_A.fbx", seed=303)
    build_aerial_conifer("SM_Tree_Conifer_B.fbx", seed=404)
    build_aerial_jungle("SM_Tree_Jungle_A.fbx", seed=505)

    build_civilized_ancient_house()
    build_civilized_ancient_citadel()

    build_inground_ore_vein("SM_Res_GoldVein.fbx", "MAT_GoldOre", (0.96, 0.76, 0.16), 0.92, 0.22, seed=701)
    build_inground_ore_vein("SM_Res_SilverVein.fbx", "MAT_SilverOre", (0.86, 0.90, 0.96), 0.92, 0.20, seed=702)
    build_inground_ore_vein("SM_Res_GemOutcrop.fbx", "MAT_GemOre", (0.14, 0.84, 0.42), 0.15, 0.14, seed=703)
    print("=== v10 Blender Asset Overhaul COMPLETE! ===")


if __name__ == "__main__":
    main()
