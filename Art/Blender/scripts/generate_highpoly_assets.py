"""High-poly Blender 5.3 sculpted Civ V miniature asset generator.

Generates smooth-shaded, sculpted, high-polygon FBX models matching Sid Meier's
Civilization V visual style (modernized detail, zero low-poly placeholder blocks):
- Sculpted alpine mountain ranges with erosion ridges & snow caps
- Dense organic deciduous, pine, and tropical jungle canopy clusters
- Sprawling Classical miniature cities (Acropolis temple, terracotta villas, walls & towers)
- Multi-figure historical unit squads (5-figure Warrior/Archer formations, Ox-wagon Settler caravan, Worker crew)
- Terraced golden wheat farmsteads
- Billowing painterly cumulus cloud clusters for Civ V Fog of War
"""

import math
import random
from pathlib import Path
import bpy
import bmesh
from mathutils import Euler, Matrix, Vector, noise

REPO_ROOT = Path(__file__).resolve().parent.parent.parent.parent
FBX_ROOT = REPO_ROOT / "Art" / "Blender" / "Exports" / "HighPoly"
BLEND_OUT = REPO_ROOT / "Art" / "Blender" / "source" / "SocietyV_HighPolyKit.blend"


def reset_scene() -> None:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0


def make_mat(name: str, color: tuple, roughness: float = 0.72, metallic: float = 0.0):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*color, 1.0)
        bsdf.inputs["Roughness"].default_value = roughness
        bsdf.inputs["Metallic"].default_value = metallic
    return mat


def set_smooth(obj) -> None:
    if obj.type != "MESH":
        return
    mesh = obj.data
    mesh.polygons.foreach_set("use_smooth", [True] * len(mesh.polygons))
    mesh.update()


def join_and_export_fbx(objects: list, name: str, out_path: Path):
    out_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    if len(objects) > 1:
        bpy.ops.object.join()
    joined = bpy.context.active_object
    joined.name = name

    # Box-project clean UVs so UE5 PBR materials tile crisply
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.cube_project(cube_size=1.0)
    bpy.ops.object.mode_set(mode="OBJECT")

    bpy.ops.export_scene.fbx(
        filepath=str(out_path),
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        bake_space_transform=True,
    )
    return joined


# ---------------------------------------------------------------------------
# 1. Sculpted Alpine Mountain Peaks (multi-ridge displaced rock + snow cap)
# ---------------------------------------------------------------------------
def build_alpine_mountain(name: str, seed: int, peak_height: float, out_path: Path):
    mat_rock = make_mat("MI_Mtn_Rock", (0.28, 0.26, 0.24), roughness=0.90)
    mat_snow = make_mat("MI_Mtn_Snow", (0.90, 0.93, 0.96), roughness=0.52)

    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat_rock)
    obj.data.materials.append(mat_snow)

    bm = bmesh.new()
    # High-density sculpted 3-peak jagged alpine ridge massif (authentic Civ V mountain range)
    grid_n = 44
    span = 1.15
    peaks = [
        (Vector((0.02, 0.04)), peak_height, 0.62),
        (Vector((-0.42, -0.26)), peak_height * 0.72, 0.46),
        (Vector((0.40, -0.18)), peak_height * 0.66, 0.44),
        (Vector((-0.14, 0.44)), peak_height * 0.54, 0.38),
    ]

    verts_grid = []
    for gy in range(grid_n):
        row = []
        ty = (gy / (grid_n - 1)) * 2.0 - 1.0
        y = ty * span
        for gx in range(grid_n):
            tx = (gx / (grid_n - 1)) * 2.0 - 1.0
            x = tx * span
            rad = math.sqrt(x * x + y * y)

            # Sum sharp ridge-sculpted alpine summits
            h = 0.0
            for pc, ph, pr in peaks:
                d = (Vector((x, y)) - pc).length
                if d < pr * 1.45:
                    u = max(0.0, 1.0 - d / (pr * 1.45))
                    h = max(h, ph * (u ** 1.45))

            p = Vector((x * 2.8 + seed * 3.1, y * 2.8 - seed * 1.7, seed * 0.7))
            ridge1 = 1.0 - abs(noise.noise(p))
            ridge2 = 1.0 - abs(noise.noise(p * 2.6 + Vector((5.1, -2.3, 0.4))))
            crag = noise.noise(p * 6.2)

            edge_mask = max(0.0, 1.0 - (rad / (span * 0.98)) ** 2.2)
            z = h * (0.55 + 0.48 * ridge1 + 0.24 * ridge2) + crag * 0.06 * edge_mask
            if edge_mask < 0.18:
                t_skirt = 1.0 - (edge_mask / 0.18)
                z = z * (1.0 - t_skirt) - 0.24 * t_skirt
            row.append(bm.verts.new((x, y, z)))
        verts_grid.append(row)

    bm.verts.ensure_lookup_table()
    for gy in range(grid_n - 1):
        for gx in range(grid_n - 1):
            v00 = verts_grid[gy][gx]
            v10 = verts_grid[gy][gx + 1]
            v11 = verts_grid[gy + 1][gx + 1]
            v01 = verts_grid[gy + 1][gx]
            bm.faces.new((v00, v10, v11, v01))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

    for f in bm.faces:
        cz = f.calc_center_median().z
        up_dot = f.normal.z
        snow_thresh = peak_height * 0.46 + (1.0 - up_dot) * 0.30
        f.material_index = 1 if cz > snow_thresh else 0

    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], name, out_path)


# ---------------------------------------------------------------------------
# 2. Dense Naturalistic Forests (Deciduous, Pine, Tropical Jungle)
# ---------------------------------------------------------------------------
def create_organic_canopy_blob(bm: bmesh.types.BMesh, center: Vector, radius: Vector, mat_idx: int, seed: float, subdivs: int = 2):
    ret = bmesh.ops.create_icosphere(bm, subdivisions=subdivs, radius=1.0)
    verts = ret["verts"]
    for v in verts:
        p = v.co * 1.8 + Vector((seed, seed * 1.7, seed * 0.6))
        disp = 1.0 + 0.28 * noise.noise(p) + 0.14 * noise.noise(p * 2.4)
        v.co = Vector((v.co.x * radius.x * disp, v.co.y * radius.y * disp, v.co.z * radius.z * disp)) + center
    for f in set(f for v in verts for f in v.link_faces):
        f.material_index = mat_idx


def create_tapered_trunk(bm: bmesh.types.BMesh, base: Vector, height: float, r_bot: float, r_top: float, lean: Vector, mat_idx: int, segs: int = 7, rings: int = 4):
    ring_lists = []
    for ri in range(rings + 1):
        t = ri / rings
        r = r_bot * (1.0 - t) + r_top * t
        c = base + Vector((lean.x * t * t, lean.y * t * t, height * t))
        row = []
        for si in range(segs):
            ang = (si / segs) * 2.0 * math.pi
            row.append(bm.verts.new(c + Vector((math.cos(ang) * r, math.sin(ang) * r, 0.0))))
        ring_lists.append(row)
    for ri in range(rings):
        for si in range(segs):
            sn = (si + 1) % segs
            f = bm.faces.new((ring_lists[ri][si], ring_lists[ri][sn], ring_lists[ri + 1][sn], ring_lists[ri + 1][si]))
            f.material_index = mat_idx


def build_deciduous_forest(out_path: Path):
    mat_bark = make_mat("MI_Tree_Bark", (0.20, 0.13, 0.08), roughness=0.92)
    mat_leaf1 = make_mat("MI_Leaf_DeepGreen", (0.09, 0.24, 0.06), roughness=0.76)
    mat_leaf2 = make_mat("MI_Leaf_SunOlive", (0.16, 0.34, 0.08), roughness=0.72)
    mat_leaf3 = make_mat("MI_Leaf_WarmGold", (0.26, 0.36, 0.10), roughness=0.74)

    mesh = bpy.data.meshes.new("SM_Forest_Deciduous")
    obj = bpy.data.objects.new("SM_Forest_Deciduous", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (mat_bark, mat_leaf1, mat_leaf2, mat_leaf3):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(404)
    # 24 fine-scale miniature deciduous trees per hex (authentic Civ V dense woodland canopy!)
    for i in range(24):
        ang = (i / 24.0) * 2.0 * math.pi + rng.uniform(-0.20, 0.20)
        dist = math.sqrt(rng.uniform(0.01, 0.96)) * 0.78
        tx, ty = math.cos(ang) * dist, math.sin(ang) * dist
        scale = rng.uniform(0.60, 1.05)
        trunk_h = 0.18 * scale
        lean = Vector((rng.uniform(-0.03, 0.03), rng.uniform(-0.03, 0.03), 0.0))
        create_tapered_trunk(bm, Vector((tx, ty, -0.06)), trunk_h + 0.06, 0.022 * scale, 0.010 * scale, lean, 0)

        leaf_mat = rng.choice([1, 1, 2, 2, 3])
        crown_base = Vector((tx + lean.x, ty + lean.y, trunk_h))
        # 5 finer overlapping foliage puffs per tree for rich miniature dappled texture
        create_organic_canopy_blob(bm, crown_base + Vector((0.0, 0.0, 0.09 * scale)), Vector((0.105, 0.105, 0.085)) * scale, leaf_mat, i * 3.1, subdivs=2)
        for b in range(4):
            ba = (b / 4.0) * 2.0 * math.pi + rng.uniform(-0.35, 0.35)
            boff = Vector((math.cos(ba) * 0.072 * scale, math.sin(ba) * 0.072 * scale, rng.uniform(0.02, 0.075) * scale))
            create_organic_canopy_blob(bm, crown_base + boff, Vector((0.082, 0.078, 0.070)) * scale, leaf_mat, i * 5.7 + b, subdivs=1)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Forest_Deciduous", out_path)


def build_pine_forest(out_path: Path):
    mat_bark = make_mat("MI_Pine_Bark", (0.18, 0.11, 0.07), roughness=0.92)
    mat_pine1 = make_mat("MI_Pine_Dark", (0.06, 0.19, 0.08), roughness=0.78)
    mat_pine2 = make_mat("MI_Pine_Spruce", (0.09, 0.24, 0.11), roughness=0.76)

    mesh = bpy.data.meshes.new("SM_Forest_Pine")
    obj = bpy.data.objects.new("SM_Forest_Pine", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (mat_bark, mat_pine1, mat_pine2):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(505)
    for i in range(16):
        ang = (i / 16.0) * 2.0 * math.pi + rng.uniform(-0.2, 0.2)
        dist = math.sqrt(rng.uniform(0.02, 0.96)) * 0.74
        tx, ty = math.cos(ang) * dist, math.sin(ang) * dist
        sc = rng.uniform(0.75, 1.25)
        create_tapered_trunk(bm, Vector((tx, ty, -0.06)), 0.18 * sc, 0.028 * sc, 0.012 * sc, Vector((0, 0, 0)), 0, segs=6, rings=2)

        pm = rng.choice([1, 2])
        # 4 organic shaggy bough tiers
        for tier in range(4):
            tz = (0.10 + tier * 0.10) * sc
            tr = (0.17 - tier * 0.036) * sc
            th = (0.14 - tier * 0.012) * sc
            ret = bmesh.ops.create_cone(
                bm,
                cap_ends=True,
                cap_tris=False,
                segments=10,
                radius1=tr,
                radius2=tr * 0.12 if tier < 3 else 0.005,
                depth=th,
                matrix=Matrix.Translation((tx, ty, tz + th * 0.5)),
            )
            for v in ret["verts"]:
                if v.co.z < tz + th * 0.35:
                    # Drooping irregular pine bough tips
                    j = 1.0 + 0.25 * noise.noise(v.co * 11.0 + Vector((i, tier, 0)))
                    dx, dy = v.co.x - tx, v.co.y - ty
                    v.co.x = tx + dx * j
                    v.co.y = ty + dy * j
                    v.co.z -= 0.025 * sc * max(0.0, j - 0.8)
            for f in set(f for v in ret["verts"] for f in v.link_faces):
                f.material_index = pm

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Forest_Pine", out_path)


def build_jungle_forest(out_path: Path):
    mat_bark = make_mat("MI_Jungle_Bark", (0.24, 0.17, 0.10), roughness=0.88)
    mat_canopy = make_mat("MI_Jungle_Canopy", (0.05, 0.27, 0.07), roughness=0.66)
    mat_palm = make_mat("MI_Jungle_Palm", (0.11, 0.38, 0.09), roughness=0.58)

    mesh = bpy.data.meshes.new("SM_Forest_Jungle")
    obj = bpy.data.objects.new("SM_Forest_Jungle", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (mat_bark, mat_canopy, mat_palm):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(606)
    # 22 dense tropical rainforest canopy trees + graceful drooping multi-segment palms
    for i in range(22):
        ang = (i / 22.0) * 2.0 * math.pi + rng.uniform(-0.22, 0.22)
        dist = math.sqrt(rng.uniform(0.01, 0.96)) * 0.78
        tx, ty = math.cos(ang) * dist, math.sin(ang) * dist
        sc = rng.uniform(0.65, 1.12)
        lean = Vector((rng.uniform(-0.07, 0.07), rng.uniform(-0.07, 0.07), 0.0))
        h = 0.22 * sc
        create_tapered_trunk(bm, Vector((tx, ty, -0.06)), h + 0.06, 0.020 * sc, 0.010 * sc, lean, 0, segs=6, rings=4)
        top = Vector((tx + lean.x, ty + lean.y, h))

        if i % 4 == 0:
            # Graceful arching palm crown with soft layered foliage
            create_organic_canopy_blob(bm, top + Vector((0, 0, 0.04 * sc)), Vector((0.06, 0.06, 0.045)) * sc, 2, i * 4.0, subdivs=1)
            for frond in range(7):
                fa = (frond / 7.0) * 2.0 * math.pi + rng.uniform(-0.18, 0.18)
                fdir = Vector((math.cos(fa), math.sin(fa), 0.0))
                # Inner arch + drooping outer tip
                p_mid = top + fdir * (0.075 * sc) + Vector((0, 0, 0.032 * sc))
                p_tip = top + fdir * (0.145 * sc) + Vector((0, 0, -0.010 * sc))
                bm_add_box(bm, p_mid, Vector((0.085, 0.034, 0.014)) * sc, fa, 2)
                bm_add_box(bm, p_tip, Vector((0.072, 0.024, 0.012)) * sc, fa, 2)
        else:
            create_organic_canopy_blob(bm, top + Vector((0, 0, 0.065 * sc)), Vector((0.125, 0.120, 0.075)) * sc, 1, i * 2.3, subdivs=2)
            for b in range(3):
                ba = (b / 3.0) * 2.0 * math.pi + i
                boff = Vector((math.cos(ba) * 0.068 * sc, math.sin(ba) * 0.068 * sc, 0.03 * sc))
                create_organic_canopy_blob(bm, top + boff, Vector((0.085, 0.082, 0.055)) * sc, 1, i * 3.7 + b, subdivs=1)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Forest_Jungle", out_path)


# ---------------------------------------------------------------------------
# 3. Sprawling Civ V Classical Miniature City
# ---------------------------------------------------------------------------
def bm_add_box(bm, center: Vector, size: Vector, rot_z: float, mat_idx: int):
    mat = Matrix.Translation(center) @ Matrix.Rotation(rot_z, 4, "Z") @ Matrix.Diagonal((size.x, size.y, size.z, 1.0))
    ret = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx


def bm_add_gable_roof(bm, center: Vector, length: float, width: float, height: float, rot_z: float, mat_idx: int):
    hx, hy = length * 0.5, width * 0.5
    local_pts = [
        Vector((-hx, -hy, 0.0)),
        Vector(( hx, -hy, 0.0)),
        Vector(( hx,  hy, 0.0)),
        Vector((-hx,  hy, 0.0)),
        Vector((-hx, 0.0, height)),
        Vector(( hx, 0.0, height)),
    ]
    rot = Matrix.Rotation(rot_z, 4, "Z")
    vs = [bm.verts.new((rot @ p) + center) for p in local_pts]
    faces = [
        (vs[0], vs[1], vs[5], vs[4]),
        (vs[2], vs[3], vs[4], vs[5]),
        (vs[0], vs[4], vs[3]),
        (vs[1], vs[2], vs[5]),
        (vs[0], vs[3], vs[2], vs[1]),
    ]
    for fverts in faces:
        f = bm.faces.new(fverts)
        f.material_index = mat_idx


def bm_add_cyl(bm, base: Vector, r1: float, r2: float, h: float, segs: int, mat_idx: int):
    mat = Matrix.Translation((base.x, base.y, base.z + h * 0.5))
    ret = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=h, matrix=mat)
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx


def build_classical_city(out_path: Path):
    mat_cobble = make_mat("MI_City_Cobble", (0.56, 0.52, 0.45), roughness=0.88)
    mat_marble = make_mat("MI_City_Marble", (0.86, 0.82, 0.74), roughness=0.58)
    mat_stucco = make_mat("MI_City_Stucco", (0.78, 0.72, 0.60), roughness=0.78)
    mat_roof = make_mat("MI_City_Terracotta", (0.64, 0.24, 0.14), roughness=0.66)
    mat_gold = make_mat("MI_City_GoldAccent", (0.86, 0.68, 0.22), roughness=0.30, metallic=0.85)

    mesh = bpy.data.meshes.new("SM_City_Classical")
    obj = bpy.data.objects.new("SM_City_Classical", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (mat_cobble, mat_marble, mat_stucco, mat_roof, mat_gold):
        obj.data.materials.append(m)

    bm = bmesh.new()

    # 1. Stepped stone city foundation terrace (extends to -0.15m so never floats on hills)
    bm_add_cyl(bm, Vector((0, 0, -0.16)), 0.78, 0.72, 0.20, 18, 0)

    # 2. Central Elevated Acropolis / Colonnaded Classical Temple
    bm_add_box(bm, Vector((0.0, 0.0, 0.06)), Vector((0.36, 0.26, 0.05)), 0.12, 1)
    bm_add_box(bm, Vector((0.0, 0.0, 0.10)), Vector((0.32, 0.22, 0.04)), 0.12, 1)
    bm_add_box(bm, Vector((0.0, 0.0, 0.19)), Vector((0.20, 0.13, 0.15)), 0.12, 1)
    # 10 fluted temple columns around peristyle
    rot_t = Matrix.Rotation(0.12, 4, "Z")
    col_coords = [
        (-0.13, -0.09), (-0.04, -0.09), (0.04, -0.09), (0.13, -0.09),
        (-0.13,  0.09), (-0.04,  0.09), (0.04,  0.09), (0.13,  0.09),
        (-0.13,  0.00), ( 0.13,  0.00),
    ]
    for cx, cy in col_coords:
        wp = rot_t @ Vector((cx, cy, 0.12))
        bm_add_cyl(bm, wp, 0.015, 0.013, 0.15, 10, 1)
    # Architrave + Classical terracotta pediment roof + golden finial
    bm_add_box(bm, Vector((0.0, 0.0, 0.28)), Vector((0.31, 0.21, 0.025)), 0.12, 1)
    bm_add_gable_roof(bm, Vector((0.0, 0.0, 0.29)), 0.33, 0.23, 0.09, 0.12, 3)
    bm_add_cyl(bm, Vector((0.0, 0.0, 0.38)), 0.014, 0.004, 0.05, 8, 4)

    # 3. 14 Surrounding Mediterranean Villas & Courtyards
    rng = random.Random(777)
    for i in range(14):
        ang = (i / 14.0) * 2.0 * math.pi + rng.uniform(-0.12, 0.12)
        dist = rng.uniform(0.32, 0.56)
        hx, hy = math.cos(ang) * dist, math.sin(ang) * dist
        w = rng.uniform(0.10, 0.16)
        d = rng.uniform(0.08, 0.13)
        h = rng.uniform(0.09, 0.16)
        rz = ang + rng.uniform(-0.35, 0.35)
        bm_add_box(bm, Vector((hx, hy, 0.04 + h * 0.5)), Vector((w, d, h)), rz, 2)
        bm_add_gable_roof(bm, Vector((hx, hy, 0.04 + h)), w * 1.08, d * 1.08, h * 0.45, rz, 3)

    # 4. Fortified Hexagonal Perimeter Walls + 6 Watchtowers with Crenellations
    wall_r = 0.68
    for i in range(6):
        a0 = (i / 6.0) * 2.0 * math.pi
        a1 = ((i + 1) / 6.0) * 2.0 * math.pi
        p0 = Vector((math.cos(a0) * wall_r, math.sin(a0) * wall_r, 0.0))
        p1 = Vector((math.cos(a1) * wall_r, math.sin(a1) * wall_r, 0.0))
        mid = (p0 + p1) * 0.5
        seg_len = (p1 - p0).length
        seg_ang = math.atan2(p1.y - p0.y, p1.x - p0.x)
        # Curtain wall
        bm_add_box(bm, Vector((mid.x, mid.y, 0.09)), Vector((seg_len, 0.045, 0.14)), seg_ang, 2)
        # Battlement merlons
        for m in range(5):
            mt = (m + 0.5) / 5.0
            mp = p0.lerp(p1, mt)
            bm_add_box(bm, Vector((mp.x, mp.y, 0.175)), Vector((0.05, 0.05, 0.03)), seg_ang, 1)
        # Corner watchtower
        bm_add_cyl(bm, Vector((p0.x, p0.y, 0.0)), 0.068, 0.062, 0.24, 12, 2)
        bm_add_cyl(bm, Vector((p0.x, p0.y, 0.24)), 0.082, 0.005, 0.09, 12, 3)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_City_Classical", out_path)


# ---------------------------------------------------------------------------
# 4. Multi-Figure Historical Unit Squads (True Civ V Miniature Formations)
# ---------------------------------------------------------------------------
def add_humanoid_soldier(bm, pos: Vector, yaw: float, scale: float, role: str):
    """Add an articulated miniature soldier figure (~350 tris) with shield/weapon."""
    rot = Matrix.Rotation(yaw, 4, "Z")

    def place(local_vec: Vector) -> Vector:
        return pos + (rot @ (local_vec * scale))

    # Material indices: 0=Skin, 1=TeamPrimary(Tunic/Shield), 2=Bronze/Steel, 3=Wood/Leather, 4=TeamAccent/Plume
    # Legs
    bm_add_cyl(bm, place(Vector((-0.025, 0.0, 0.0))), 0.018 * scale, 0.016 * scale, 0.12 * scale, 8, 3)
    bm_add_cyl(bm, place(Vector(( 0.025, 0.0, 0.0))), 0.018 * scale, 0.016 * scale, 0.12 * scale, 8, 3)
    # Torso / Tunic + Cuirass
    bm_add_cyl(bm, place(Vector((0.0, 0.0, 0.11))), 0.044 * scale, 0.052 * scale, 0.14 * scale, 10, 1)
    bm_add_cyl(bm, place(Vector((0.0, 0.0, 0.17))), 0.050 * scale, 0.046 * scale, 0.08 * scale, 10, 2 if role == "warrior" else 3)
    # Head
    ret_h = bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=8, radius=0.036 * scale, matrix=Matrix.Translation(place(Vector((0.0, 0.0, 0.29)))))
    for f in set(f for v in ret_h["verts"] for f in v.link_faces):
        f.material_index = 0

    if role == "warrior":
        # Crested bronze helmet
        bm_add_cyl(bm, place(Vector((0.0, 0.0, 0.30))), 0.041 * scale, 0.032 * scale, 0.042 * scale, 10, 2)
        bm_add_box(bm, place(Vector((0.0, 0.0, 0.355))), Vector((0.018, 0.075, 0.045)) * scale, yaw, 4)
        # Round embossed Hoplon shield held forward-left
        s_mat = Matrix.Translation(place(Vector((-0.062, 0.035, 0.18)))) @ Matrix.Rotation(yaw + 0.35, 4, "Z") @ Matrix.Rotation(math.radians(90), 4, "X")
        ret_s = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=14, radius1=0.075 * scale, radius2=0.070 * scale, depth=0.016 * scale, matrix=s_mat)
        for f in set(f for v in ret_s["verts"] for f in v.link_faces):
            f.material_index = 1
        # Raised spear in right hand
        sp_mat = Matrix.Translation(place(Vector((0.062, 0.02, 0.24)))) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(math.radians(14), 4, "X")
        ret_sp = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=8, radius1=0.008 * scale, radius2=0.006 * scale, depth=0.44 * scale, matrix=sp_mat)
        for f in set(f for v in ret_sp["verts"] for f in v.link_faces):
            f.material_index = 3
        tip_mat = Matrix.Translation(place(Vector((0.062, 0.075, 0.46)))) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(math.radians(14), 4, "X")
        ret_tip = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=6, radius1=0.015 * scale, radius2=0.001 * scale, depth=0.065 * scale, matrix=tip_mat)
        for f in set(f for v in ret_tip["verts"] for f in v.link_faces):
            f.material_index = 2

    elif role == "archer":
        # Hood / cap + back quiver + curved recurve bow
        bm_add_cyl(bm, place(Vector((0.0, 0.0, 0.30))), 0.040 * scale, 0.025 * scale, 0.035 * scale, 10, 1)
        bm_add_cyl(bm, place(Vector((0.03, -0.05, 0.14))), 0.016 * scale, 0.020 * scale, 0.13 * scale, 8, 3)
        # Recurve bow arc in front
        for bseg in range(5):
            bt = (bseg / 4.0) * 2.0 - 1.0
            bx = -0.03
            by = 0.10 - abs(bt) * 0.04
            bz = 0.21 + bt * 0.10
            bm_add_box(bm, place(Vector((bx, by, bz))), Vector((0.010, 0.014, 0.055)) * scale, yaw, 3)

    elif role == "worker" or role == "settler":
        # Broad traveler hat + backpack + staff/pick
        bm_add_cyl(bm, place(Vector((0.0, 0.0, 0.315))), 0.060 * scale, 0.030 * scale, 0.022 * scale, 10, 3)
        bm_add_box(bm, place(Vector((0.0, -0.052, 0.19))), Vector((0.065, 0.042, 0.095)) * scale, yaw, 3)
        bm_add_cyl(bm, place(Vector((0.06, 0.01, 0.02))), 0.009 * scale, 0.008 * scale, 0.34 * scale, 7, 3)
        if role == "worker":
            bm_add_box(bm, place(Vector((0.06, 0.01, 0.35))), Vector((0.09, 0.016, 0.022)) * scale, yaw, 2)


def make_unit_materials(obj):
    mats = [
        make_mat("MI_Unit_Skin", (0.76, 0.58, 0.44), roughness=0.72),
        make_mat("MI_Unit_TeamPrimary", (0.68, 0.18, 0.18), roughness=0.58),
        make_mat("MI_Unit_BronzeSteel", (0.72, 0.62, 0.40), roughness=0.30, metallic=0.85),
        make_mat("MI_Unit_WoodLeather", (0.34, 0.22, 0.12), roughness=0.80),
        make_mat("MI_Unit_GoldCrest", (0.92, 0.76, 0.24), roughness=0.35, metallic=0.75),
    ]
    for m in mats:
        obj.data.materials.append(m)


def build_warrior_squad(out_path: Path):
    mesh = bpy.data.meshes.new("SM_Unit_Warrior_Squad")
    obj = bpy.data.objects.new("SM_Unit_Warrior_Squad", mesh)
    bpy.context.collection.objects.link(obj)
    make_unit_materials(obj)

    bm = bmesh.new()
    # Classic Civ V 5-figure tactical wedge formation
    formation = [
        ( 0.00,  0.22, 0.00),
        (-0.22,  0.04, 0.12),
        ( 0.22,  0.05, -0.10),
        (-0.14, -0.20, 0.06),
        ( 0.16, -0.19, -0.08),
    ]
    for x, y, yaw in formation:
        add_humanoid_soldier(bm, Vector((x, y, 0.0)), yaw, 1.12, "warrior")

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Unit_Warrior_Squad", out_path)


def build_archer_squad(out_path: Path):
    mesh = bpy.data.meshes.new("SM_Unit_Archer_Squad")
    obj = bpy.data.objects.new("SM_Unit_Archer_Squad", mesh)
    bpy.context.collection.objects.link(obj)
    make_unit_materials(obj)

    bm = bmesh.new()
    formation = [
        (-0.24,  0.14, 0.05),
        ( 0.00,  0.18, 0.00),
        ( 0.24,  0.12, -0.06),
        (-0.14, -0.16, 0.04),
        ( 0.15, -0.15, -0.04),
    ]
    for x, y, yaw in formation:
        add_humanoid_soldier(bm, Vector((x, y, 0.0)), yaw, 1.10, "archer")

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Unit_Archer_Squad", out_path)


def build_settler_caravan(out_path: Path):
    mesh = bpy.data.meshes.new("SM_Unit_Settler_Caravan")
    obj = bpy.data.objects.new("SM_Unit_Settler_Caravan", mesh)
    bpy.context.collection.objects.link(obj)
    make_unit_materials(obj)
    mat_canvas = make_mat("MI_Wagon_Canvas", (0.90, 0.85, 0.74), roughness=0.84)
    obj.data.materials.append(mat_canvas)  # index 5

    bm = bmesh.new()
    # Covered pioneer wagon bed + curved arched canvas hood
    bm_add_box(bm, Vector((0.0, -0.12, 0.12)), Vector((0.26, 0.42, 0.07)), 0.0, 3)
    # Curved canvas canopy (half-cylinder along Y)
    c_mat = Matrix.Translation((0.0, -0.12, 0.18)) @ Matrix.Rotation(math.radians(90), 4, "X") @ Matrix.Diagonal((1.0, 1.15, 1.0, 1.0))
    ret_c = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=14, radius1=0.14, radius2=0.14, depth=0.40, matrix=c_mat)
    for f in set(f for v in ret_c["verts"] for f in v.link_faces):
        f.material_index = 5
    # 4 wooden wagon wheels
    for wx in (-0.145, 0.145):
        for wy in (-0.26, 0.02):
            w_mat = Matrix.Translation((wx, wy, 0.085)) @ Matrix.Rotation(math.radians(90), 4, "Y")
            ret_w = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=14, radius1=0.085, radius2=0.085, depth=0.025, matrix=w_mat)
            for f in set(f for v in ret_w["verts"] for f in v.link_faces):
                f.material_index = 3
    # 2 sculpted draft oxen pulling in front
    for ox in (-0.085, 0.085):
        o_mat = Matrix.Translation((ox, 0.24, 0.13)) @ Matrix.Rotation(math.radians(90), 4, "X")
        ret_o = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=10, radius1=0.055, radius2=0.048, depth=0.18, matrix=o_mat)
        for f in set(f for v in ret_o["verts"] for f in v.link_faces):
            f.material_index = 3
        # Ox head & horns
        bm_add_box(bm, Vector((ox, 0.35, 0.16)), Vector((0.055, 0.075, 0.06)), 0.0, 3)
        bm_add_box(bm, Vector((ox, 0.37, 0.195)), Vector((0.11, 0.015, 0.016)), 0.0, 5)
    # 3 pioneering settler figures walking beside the wagon
    add_humanoid_soldier(bm, Vector((-0.26, 0.12, 0.0)), -0.1, 1.0, "settler")
    add_humanoid_soldier(bm, Vector(( 0.26, 0.02, 0.0)),  0.1, 1.0, "settler")
    add_humanoid_soldier(bm, Vector((-0.22, -0.24, 0.0)), 0.05, 0.96, "settler")

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Unit_Settler_Caravan", out_path)


def build_worker_squad(out_path: Path):
    mesh = bpy.data.meshes.new("SM_Unit_Worker_Squad")
    obj = bpy.data.objects.new("SM_Unit_Worker_Squad", mesh)
    bpy.context.collection.objects.link(obj)
    make_unit_materials(obj)

    bm = bmesh.new()
    add_humanoid_soldier(bm, Vector((-0.18, 0.12, 0.0)), -0.2, 1.05, "worker")
    add_humanoid_soldier(bm, Vector(( 0.18, 0.08, 0.0)),  0.25, 1.05, "worker")
    add_humanoid_soldier(bm, Vector(( 0.00, -0.18, 0.0)), 0.0, 1.02, "worker")
    # Supply crates & timber logs
    bm_add_box(bm, Vector((0.0, 0.02, 0.05)), Vector((0.12, 0.10, 0.09)), 0.3, 3)
    bm_add_box(bm, Vector((0.09, -0.04, 0.04)), Vector((0.08, 0.08, 0.07)), -0.2, 3)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Unit_Worker_Squad", out_path)


# ---------------------------------------------------------------------------
# 5. Farm Improvement & Billowing Cumulus Cloud Fog Cluster
# ---------------------------------------------------------------------------
def build_farm_fields(out_path: Path):
    mat_wheat = make_mat("MI_Farm_Wheat", (0.76, 0.60, 0.22), roughness=0.84)
    mat_soil = make_mat("MI_Farm_Soil", (0.34, 0.24, 0.14), roughness=0.92)
    mat_stone = make_mat("MI_Farm_Stone", (0.64, 0.60, 0.54), roughness=0.85)
    mat_roof = make_mat("MI_Farm_Thatch", (0.60, 0.44, 0.20), roughness=0.86)

    mesh = bpy.data.meshes.new("SM_Imp_Farm_Fields")
    obj = bpy.data.objects.new("SM_Imp_Farm_Fields", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (mat_wheat, mat_soil, mat_stone, mat_roof):
        obj.data.materials.append(m)

    bm = bmesh.new()
    # Sculpted plowed crop rows across the hex
    for row in range(-4, 5):
        ry = row * 0.11
        bm_add_box(bm, Vector((-0.12, ry, 0.015)), Vector((0.68, 0.06, 0.035)), 0.15, 0 if row % 2 == 0 else 1)
    # Stone farmhouse + pitched roof + haystacks
    bm_add_box(bm, Vector((0.32, 0.22, 0.07)), Vector((0.20, 0.16, 0.14)), -0.25, 2)
    bm_add_gable_roof(bm, Vector((0.32, 0.22, 0.14)), 0.23, 0.19, 0.09, -0.25, 3)
    bm_add_cyl(bm, Vector((0.36, -0.18, 0.0)), 0.075, 0.02, 0.11, 10, 0)
    bm_add_cyl(bm, Vector((0.22, -0.28, 0.0)), 0.065, 0.02, 0.09, 10, 0)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Imp_Farm_Fields", out_path)


def build_cloud_blanket(out_path: Path):
    mat_cloud = make_mat("MI_Cloud_Fog", (0.95, 0.93, 0.88), roughness=0.95)
    mesh = bpy.data.meshes.new("SM_Cloud_Blanket")
    obj = bpy.data.objects.new("SM_Cloud_Blanket", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat_cloud)

    bm = bmesh.new()
    # Smooth high-subdivision pillowy Civ V cumulus cloud bank (zero faceted edges!)
    puffs = [
        (Vector(( 0.00,  0.00, 0.10)), Vector((0.86, 0.84, 0.28))),
        (Vector((-0.48,  0.34, 0.04)), Vector((0.64, 0.60, 0.22))),
        (Vector(( 0.48,  0.30, 0.06)), Vector((0.66, 0.58, 0.24))),
        (Vector((-0.42, -0.40, 0.03)), Vector((0.62, 0.64, 0.21))),
        (Vector(( 0.44, -0.36, 0.05)), Vector((0.66, 0.60, 0.23))),
        (Vector(( 0.06,  0.14, 0.22)), Vector((0.52, 0.48, 0.19))),
    ]
    for idx, (c, r) in enumerate(puffs):
        create_organic_canopy_blob(bm, c, r, 0, seed=idx * 4.3 + 1.1, subdivs=3)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    set_smooth(obj)
    return join_and_export_fbx([obj], "SM_Cloud_Blanket", out_path)


def main() -> None:
    reset_scene()
    assets = [
        build_alpine_mountain("SM_Mountain_Peak_A", seed=11, peak_height=1.18, out_path=FBX_ROOT / "SM_Mountain_Peak_A.fbx"),
        build_alpine_mountain("SM_Mountain_Peak_B", seed=29, peak_height=0.96, out_path=FBX_ROOT / "SM_Mountain_Peak_B.fbx"),
        build_deciduous_forest(FBX_ROOT / "SM_Forest_Deciduous.fbx"),
        build_pine_forest(FBX_ROOT / "SM_Forest_Pine.fbx"),
        build_jungle_forest(FBX_ROOT / "SM_Forest_Jungle.fbx"),
        build_classical_city(FBX_ROOT / "SM_City_Classical.fbx"),
        build_warrior_squad(FBX_ROOT / "SM_Unit_Warrior_Squad.fbx"),
        build_archer_squad(FBX_ROOT / "SM_Unit_Archer_Squad.fbx"),
        build_settler_caravan(FBX_ROOT / "SM_Unit_Settler_Caravan.fbx"),
        build_worker_squad(FBX_ROOT / "SM_Unit_Worker_Squad.fbx"),
        build_farm_fields(FBX_ROOT / "SM_Imp_Farm_Fields.fbx"),
        build_cloud_blanket(FBX_ROOT / "SM_Cloud_Blanket.fbx"),
    ]

    # Lay out showcase gallery inside saved .blend
    for idx, obj in enumerate(assets):
        obj.location = ((idx % 4) * 2.8, (idx // 4) * 2.8, 0.0)
        poly_count = len(obj.data.polygons)
        print(f"  Exported {obj.name}: {poly_count} polys")

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"Saved high-poly showcase blend: {BLEND_OUT}")


if __name__ == "__main__":
    main()
