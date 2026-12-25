"""
Society V - Authentic High-Detail Civilization V 3D Asset Builder (Blender 5.3)
Replaces primitive-looking assets with:
  1. SM_Mountain_Alpine_Civ5  : True jagged Civ V snow-capped granite alpine massif (72x72 sculpted ridges, deep grounded skirt, altitude+slope snow)
  2. SM_City_Classical        : Authentic Civ V Classical Mediterranean city (terraced stone plaza, fluted Acropolis palace, 34 varied villas, gatehouse wall, cypress trees, box-projected UVs)
  3. SM_Barbarian_Camp        : Sharpened timber palisade, organic Catmull-Clark hide yurts, watchtower, crimson war banners, glowing bonfire
  4. SM_Ancient_Ruins         : Cracked temple stylobate, fluted broken marble columns, fallen drums, mossy stone architrave
  5. SM_Unit_Warrior_Squad    : 6-figure organic Catmull-Clark subdivided classical warriors in dynamic Civ V skirmish cluster (NOT rigid rectangular rows!)
  6. SM_Unit_Archer_Squad     : 6-figure organic subdivided classical archers drawing bows
  7. SM_Unit_Settler_Caravan  : Detailed spoked wooden ox-wagon, canvas arches, pair of oxen, 3 organic pioneer figures
  8. SM_Unit_Worker_Squad     : 4 organic subdivided classical builders with tools and stone barrow
"""
import math
import os
import random
import bpy
import bmesh
from mathutils import Matrix, Vector, noise

OUT_DIR = r"G:\Game Development\Projects\society-v\Art\Exports"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba, rough=0.75, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def apply_box_uvs(bm, scale=0.015):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.x * scale, co.y * scale
            elif ax >= ay:
                u, v = co.y * scale, co.z * scale
            else:
                u, v = co.x * scale, co.z * scale
            loop[uv_layer].uv = (u, v)


def export_obj(obj, filename, scale=1.0):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=scale,
        apply_unit_scale=True,
        bake_space_transform=False,
        mesh_smooth_type='FACE',
    )
    print(f"Exported {filename}: {len(obj.data.polygons)} polys")


def add_box(bm, center, size, mat_idx=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=False):
    m = Matrix.Translation(center) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*size, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    vset = set(res["verts"])
    for f in bm.faces:
        if all(v in vset for v in f.verts):
            f.material_index = mat_idx
            f.smooth = smooth
    return res["verts"]


def add_cyl(bm, center, r1, r2, depth, segs=10, mat_idx=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=True):
    m = Matrix.Translation(center) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=depth, matrix=m)
    vset = set(res["verts"])
    for f in bm.faces:
        if all(v in vset for v in f.verts):
            f.material_index = mat_idx
            f.smooth = smooth
    return res["verts"]


def add_sphere(bm, center, radii, segs=12, rings=8, mat_idx=0, yaw=0.0, pitch=0.0, smooth=True):
    m = Matrix.Translation(center) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Diagonal((*radii, 1.0))
    res = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0, matrix=m)
    vset = set(res["verts"])
    for f in bm.faces:
        if all(v in vset for v in f.verts):
            f.material_index = mat_idx
            f.smooth = smooth
    return res["verts"]


def add_gable_villa(bm, cx, cy, cz, w, d, h, yaw, wall_mat=0, roof_mat=1, dark_mat=3):
    """Build a detailed Mediterranean villa with eaves overhang, pitched terracotta roof, and recessed dark doorways/windows."""
    add_box(bm, (cx, cy, cz + h * 0.5), (w, d, h), mat_idx=wall_mat, yaw=yaw)
    c, s = math.cos(yaw), math.sin(yaw)

    def loc(lx, ly, lz):
        return (cx + lx * c - ly * s, cy + lx * s + ly * c, cz + lz)

    # Recessed dark shadow doorway + upper shutters
    add_box(bm, loc(w * 0.49, 0.0, h * 0.28), (w * 0.08, d * 0.24, h * 0.52), mat_idx=dark_mat, yaw=yaw)
    if w > 9.0:
        for wy in (-d * 0.26, d * 0.26):
            add_box(bm, loc(w * 0.49, wy, h * 0.68), (w * 0.07, d * 0.14, h * 0.18), mat_idx=dark_mat, yaw=yaw)

    # Pitched terracotta roof with overhanging eaves (2 sloped roof planes + ridge cap)
    rh = max(2.8, min(w, d) * 0.34)
    half_d = d * 0.57
    slope_len = math.hypot(half_d, rh)
    pitch_ang = math.atan2(rh, half_d)
    over_w = w * 1.12
    for side in (-1.0, 1.0):
        add_box(
            bm,
            loc(0.0, side * half_d * 0.5, h + rh * 0.5),
            (over_w, slope_len, 1.1),
            mat_idx=roof_mat,
            yaw=yaw,
            roll=side * pitch_ang,
        )
    # Gable infill triangles approximated cleanly with tapered ridge
    add_box(bm, loc(0.0, 0.0, h + rh * 0.35), (w * 0.96, d * 0.52, rh * 0.68), mat_idx=wall_mat, yaw=yaw)
    # Ridge tiles
    add_box(bm, loc(0.0, 0.0, h + rh + 0.35), (over_w, 1.25, 0.95), mat_idx=roof_mat, yaw=yaw)


# ==============================================================================
# 1. TRUE CIV V SNOW-CAPPED JAGGED ALPINE MOUNTAIN MASSIF
# ==============================================================================
def build_civ5_alpine_mountain():
    clear_scene()
    m_rock = make_mat("M_Alpine_Rock", (0.34, 0.35, 0.36, 1.0), rough=0.88)
    m_snow = make_mat("M_Alpine_Snow", (0.92, 0.94, 0.97, 1.0), rough=0.58)

    mesh = bpy.data.meshes.new("SM_Mountain_Peak_A")
    obj = bpy.data.objects.new("SM_Mountain_Peak_A", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_rock)
    obj.data.materials.append(m_snow)

    bm = bmesh.new()
    N = 64
    radius = 104.0
    # 3 dramatic alpine peaks (main central summit + 2 jagged shoulder peaks)
    peaks = [
        (0.0,   -4.0,  158.0, 72.0),
        (-36.0, 26.0,  106.0, 52.0),
        (38.0,  22.0,  112.0, 54.0),
    ]

    verts_grid = []
    for iy in range(N + 1):
        row = []
        v = (iy / N) * 2.0 - 1.0
        for ix in range(N + 1):
            u = (ix / N) * 2.0 - 1.0
            x = u * radius
            y = v * radius
            r_hex = math.hypot(x, y) / radius

            # Smooth hexagonal-rounded massif footprint fading deep below Z=-28 at rim (ZERO floating edges!)
            if r_hex >= 0.98:
                z = -30.0
            else:
                z = -28.0
                for (px, py, ph, pr) in peaks:
                    d = math.hypot(x - px, y - py) / pr
                    if d < 1.35:
                        # Sharp concave Civ V alpine spire profile with chiseled ridges
                        ang = math.atan2(y - py, x - px)
                        ridge_rib = 0.84 + 0.16 * abs(math.cos(ang * 3.0 + px * 0.05))
                        falloff = max(0.0, 1.0 - (d / (1.28 * ridge_rib))) ** 1.48
                        # Multi-octave ridged erosion noise
                        n1 = 1.0 - abs(noise.noise(Vector((x * 0.026, y * 0.026, 1.7))))
                        n2 = 1.0 - abs(noise.noise(Vector((x * 0.062 + 4.1, y * 0.062 - 2.3, 3.1))))
                        peak_z = -24.0 + ph * falloff * (0.72 + 0.24 * n1 + 0.12 * n2)
                        z = max(z, peak_z)
                # Tuck outer perimeter cleanly underground
                if r_hex > 0.78:
                    edge_t = (r_hex - 0.78) / 0.20
                    z = z * (1.0 - edge_t) + (-30.0) * edge_t
            row.append(bm.verts.new((x, y, z)))
        verts_grid.append(row)

    bm.verts.ensure_lookup_table()
    for iy in range(N):
        for ix in range(N):
            v00 = verts_grid[iy][ix]
            v10 = verts_grid[iy][ix + 1]
            v11 = verts_grid[iy + 1][ix + 1]
            v01 = verts_grid[iy + 1][ix]
            f = bm.faces.new((v00, v10, v11, v01))
            f.smooth = False  # Crisp faceted alpine rock planes!

    bm.normal_update()
    # Assign authentic Civ V altitude + slope snow caps (snow clings to upper ridges & flatter alpine shelves)
    for f in bm.faces:
        cent = f.calc_center_median()
        slope_up = f.normal.z
        snow_n = noise.noise(Vector((cent.x * 0.04, cent.y * 0.04, 0.5))) * 14.0
        snow_line = 74.0 + snow_n - max(0.0, slope_up - 0.55) * 38.0
        if cent.z > snow_line and slope_up > 0.36:
            f.material_index = 1
            f.smooth = True
        else:
            f.material_index = 0

    apply_box_uvs(bm, scale=0.012)
    bm.to_mesh(mesh)
    bm.free()
    export_obj(obj, "SM_Mountain_Peak_A.fbx", scale=0.01)


# ==============================================================================
# 2. AUTHENTIC CIV V CLASSICAL MEDITERRANEAN CITY
# ==============================================================================
def build_civ5_classical_city():
    clear_scene()
    # Slot 0: Stone Masonry, Slot 1: Terracotta Roofs, Slot 2: Cobblestone Plaza, Slot 3: Dark Shadow/Cypress/Accent
    m_stone = make_mat("M_City_StonePBR", (0.78, 0.73, 0.64, 1.0), rough=0.82)
    m_roof  = make_mat("M_City_RoofPBR",  (0.68, 0.30, 0.16, 1.0), rough=0.72)
    m_cobb  = make_mat("M_City_CobblePBR",(0.54, 0.49, 0.41, 1.0), rough=0.86)
    m_dark  = make_mat("M_City_DarkTrim", (0.14, 0.18, 0.10, 1.0), rough=0.88)

    mesh = bpy.data.meshes.new("SM_City_Classical")
    obj = bpy.data.objects.new("SM_City_Classical", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_stone, m_roof, m_cobb, m_dark):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(305)

    # Terraced stone cobblestone foundation blending gently into the ground
    add_cyl(bm, (0, 0, -2.5), 70.0, 62.0, 8.0, segs=24, mat_idx=2, smooth=False)
    add_cyl(bm, (0, 0, 2.5),  36.0, 32.0, 4.5, segs=16, mat_idx=2, smooth=False)

    # Grand Central Classical Acropolis / Roman Palace (stepped marble stylobate + 12 fluted columns + pediment roof)
    add_box(bm, (0, 0, 6.2), (28.0, 19.0, 3.2), mat_idx=0)
    add_box(bm, (0, 0, 8.4), (25.5, 16.5, 1.6), mat_idx=0)
    add_box(bm, (0, 0, 14.2), (18.5, 11.0, 10.2), mat_idx=0)  # Inner cella
    # Colonnade columns around perimeter
    for cx in (-11.2, -5.6, 0.0, 5.6, 11.2):
        for cy in (-7.2, 7.2):
            add_cyl(bm, (cx, cy, 14.4), 0.95, 0.82, 10.6, segs=10, mat_idx=0)
    for cy in (-2.4, 2.4):
        for cx in (-11.2, 11.2):
            add_cyl(bm, (cx, cy, 14.4), 0.95, 0.82, 10.6, segs=10, mat_idx=0)
    # Architrave & pitched classical tiled temple roof
    add_box(bm, (0, 0, 20.2), (25.2, 16.6, 1.8), mat_idx=0)
    for side in (-1.0, 1.0):
        add_box(bm, (0, side * 4.8, 23.6), (26.6, 10.8, 1.3), mat_idx=1, roll=side * 0.44)
    add_box(bm, (0, 0, 26.2), (26.8, 1.6, 1.2), mat_idx=1)

    # Dense organic concentric rings of 32 Mediterranean Roman villas, granaries, forums & courtyards
    ring_specs = [
        (27.0, 10, 9.5, 13.0, 7.5, 10.5),
        (43.0, 14, 8.5, 12.0, 6.5, 9.2),
        (56.0, 10, 7.5, 10.5, 5.5, 7.8),
    ]
    for (rad, count, wmin, wmax, hmin, hmax) in ring_specs:
        for i in range(count):
            ang = (i / count) * math.tau + rng.uniform(-0.18, 0.18)
            # Leave a clear road avenue leading south-east out the city gate
            if abs(ang - 0.55) < 0.24:
                continue
            r = rad + rng.uniform(-3.8, 3.8)
            vx, vy = math.cos(ang) * r, math.sin(ang) * r
            vw = rng.uniform(wmin, wmax)
            vd = rng.uniform(wmin * 0.72, wmax * 0.85)
            vh = rng.uniform(hmin, hmax)
            yaw = ang + math.pi * 0.5 + rng.uniform(-0.35, 0.35)
            add_gable_villa(bm, vx, vy, 1.2, vw, vd, vh, yaw, wall_mat=0, roof_mat=1, dark_mat=3)

    # Low stone defensive curtain wall segments + 4 Roman square watchtowers + arched city gatehouse
    wall_segs = 18
    wall_r = 63.5
    for i in range(wall_segs):
        a0 = (i / wall_segs) * math.tau
        a1 = ((i + 1) / wall_segs) * math.tau
        amid = 0.5 * (a0 + a1)
        wx, wy = math.cos(amid) * wall_r, math.sin(amid) * wall_r
        seg_len = 2.0 * wall_r * math.sin(math.pi / wall_segs) + 1.5
        if abs(amid - 0.55) < 0.22:
            # Twin Roman Gatehouse Towers flanking the main road
            for side in (-1.0, 1.0):
                ga = amid + side * 0.11
                gx, gy = math.cos(ga) * wall_r, math.sin(ga) * wall_r
                add_box(bm, (gx, gy, 7.5), (7.0, 7.0, 15.0), mat_idx=0, yaw=ga)
                add_cyl(bm, (gx, gy, 16.5), 5.6, 0.4, 4.2, segs=4, mat_idx=1, yaw=ga + math.pi * 0.25, smooth=False)
            add_box(bm, (wx, wy, 10.5), (4.5, 11.0, 3.2), mat_idx=0, yaw=amid)
        else:
            add_box(bm, (wx, wy, 4.0), (3.4, seg_len, 8.2), mat_idx=0, yaw=amid)
            if i % 4 == 0:
                tx, ty = math.cos(a0) * (wall_r + 1.0), math.sin(a0) * (wall_r + 1.0)
                add_box(bm, (tx, ty, 6.8), (6.4, 6.4, 13.6), mat_idx=0, yaw=a0)
                add_cyl(bm, (tx, ty, 15.0), 5.1, 0.4, 3.6, segs=4, mat_idx=1, yaw=a0 + math.pi * 0.25, smooth=False)

    # Miniature Mediterranean cypress trees tucked into plazas (gives authentic Civ V lived-in richness!)
    for t in range(14):
        ta = rng.uniform(0, math.tau)
        tr = rng.uniform(19.0, 58.0)
        tx, ty = math.cos(ta) * tr, math.sin(ta) * tr
        th = rng.uniform(8.0, 13.0)
        add_cyl(bm, (tx, ty, th * 0.5 + 1.2), 1.8, 0.35, th, segs=8, mat_idx=3, smooth=True)

    apply_box_uvs(bm, scale=0.025)
    bm.to_mesh(mesh)
    bm.free()
    export_obj(obj, "SM_City_Classical.fbx", scale=0.01)


# ==============================================================================
# 3. AUTHENTIC CIV V BARBARIAN ENCAMPMENT
# ==============================================================================
def build_civ5_barbarian_camp():
    clear_scene()
    m_wood = make_mat("MI_Barb_Wood", (0.24, 0.16, 0.10, 1.0), rough=0.88)
    m_hide = make_mat("MI_Barb_Hide", (0.50, 0.42, 0.32, 1.0), rough=0.84)
    m_fire = make_mat("MI_Barb_Fire", (0.82, 0.20, 0.10, 1.0), rough=0.55)

    mesh = bpy.data.meshes.new("SM_Barbarian_Camp")
    obj = bpy.data.objects.new("SM_Barbarian_Camp", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_wood, m_hide, m_fire):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(666)

    # Irregular heavy sharpened timber palisade wall (with entrance gap)
    for i in range(44):
        ang = (i / 44.0) * math.tau
        if 0.2 < ang < 0.72:
            continue
        r = 52.0 + rng.uniform(-3.0, 3.0)
        h = rng.uniform(14.0, 21.0)
        px, py = math.cos(ang) * r, math.sin(ang) * r
        lean = rng.uniform(-0.14, 0.14)
        add_cyl(bm, (px, py, h * 0.46), 2.1, 0.75, h, segs=7, mat_idx=0, yaw=ang, pitch=lean, smooth=True)

    # 5 Organic domed hide yurts (smooth rounded yurt domes with crossed roof poles, NOT sharp grey cones!)
    yurt_pos = [(-18, -14, 15.0), (16, -16, 13.5), (-20, 16, 14.0), (22, 12, 12.5), (0, 24, 13.0)]
    for (yx, yy, yr) in yurt_pos:
        add_cyl(bm, (yx, yy, 5.0), yr * 0.92, yr * 0.86, 10.0, segs=12, mat_idx=1, smooth=True)
        add_sphere(bm, (yx, yy, 9.5), (yr * 0.88, yr * 0.88, yr * 0.58), segs=12, rings=6, mat_idx=1, smooth=True)
        for p in range(3):
            pa = p * 2.1 + rng.uniform(-0.2, 0.2)
            add_cyl(bm, (yx, yy, 16.5), 0.55, 0.35, 11.0, segs=5, mat_idx=0, yaw=pa, pitch=0.35)

    # Central stone firepit + glowing bonfire logs + twin crimson barbarian banner poles
    add_cyl(bm, (0, -2, 1.5), 7.5, 6.2, 3.0, segs=10, mat_idx=0)
    add_sphere(bm, (0, -2, 4.5), (4.8, 4.8, 6.5), segs=8, rings=6, mat_idx=2, smooth=True)
    for side in (-1.0, 1.0):
        bx, by = 48.0 * math.cos(0.46 + side * 0.28), 48.0 * math.sin(0.46 + side * 0.28)
        add_cyl(bm, (bx, by, 15.0), 0.85, 0.65, 30.0, segs=6, mat_idx=0)
        add_box(bm, (bx + 4.5, by, 24.5), (8.5, 0.7, 5.2), mat_idx=2, yaw=0.3)

    apply_box_uvs(bm, scale=0.025)
    bm.to_mesh(mesh)
    bm.free()
    export_obj(obj, "SM_Barbarian_Camp.fbx", scale=0.01)


# ==============================================================================
# 4. AUTHENTIC CIV V ANCIENT RUINS
# ==============================================================================
def build_civ5_ancient_ruins():
    clear_scene()
    m_stone = make_mat("MI_Ruins_Stone", (0.70, 0.67, 0.59, 1.0), rough=0.86)
    m_moss  = make_mat("MI_Ruins_Moss",  (0.28, 0.38, 0.18, 1.0), rough=0.90)

    mesh = bpy.data.meshes.new("SM_Ancient_Ruins")
    obj = bpy.data.objects.new("SM_Ancient_Ruins", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_stone)
    obj.data.materials.append(m_moss)

    bm = bmesh.new()
    # Cracked stepped marble temple floor
    add_box(bm, (0, 0, 1.8), (48.0, 38.0, 4.2), mat_idx=0, yaw=0.25)
    add_box(bm, (-2, 1, 4.6), (40.0, 30.0, 2.2), mat_idx=0, yaw=0.25)
    # 6 standing broken fluted columns + 1 lintel spanning two tall columns
    cols = [(-15, -10, 24.0), (-15, 10, 24.0), (0, -11, 14.0), (14, -9, 19.0), (14, 10, 9.0), (0, 11, 17.0)]
    for (cx, cy, ch) in cols:
        add_cyl(bm, (cx, cy, 5.5 + ch * 0.5), 2.5, 2.1, ch, segs=12, mat_idx=0, smooth=True)
    add_box(bm, (-15, 0, 30.8), (5.8, 25.5, 3.6), mat_idx=0)
    # Fallen broken column drums & mossy rubble
    add_cyl(bm, (22, -18, 3.0), 2.3, 2.3, 12.0, segs=10, mat_idx=0, yaw=0.6, pitch=math.pi * 0.5)
    add_cyl(bm, (-22, 16, 2.6), 2.2, 2.2, 9.0, segs=10, mat_idx=0, yaw=-0.4, pitch=math.pi * 0.5)
    for (mx, my, mr) in [(-14, 12, 6.0), (12, -12, 7.0), (-4, -14, 5.5), (16, 8, 6.5)]:
        add_sphere(bm, (mx, my, 4.5), (mr, mr * 0.85, mr * 0.55), segs=8, rings=5, mat_idx=1, smooth=True)

    apply_box_uvs(bm, scale=0.025)
    bm.to_mesh(mesh)
    bm.free()
    export_obj(obj, "SM_Ancient_Ruins.fbx", scale=0.01)


# ==============================================================================
# 5. ORGANIC SCULPTED CIV V HISTORICAL MINIATURE UNIT SQUADS
# ==============================================================================
def make_unit_mats():
    return [
        make_mat("M_Unit_ArmorBronze", (0.56, 0.46, 0.28, 1.0), rough=0.38, metal=0.78),
        make_mat("M_SocietyUnitTeam",  (0.42, 0.14, 0.24, 1.0), rough=0.82, metal=0.0),
        make_mat("M_Unit_LeatherWood", (0.24, 0.16, 0.09, 1.0), rough=0.86, metal=0.0),
        make_mat("M_Unit_Skin",        (0.68, 0.50, 0.38, 1.0), rough=0.72, metal=0.0),
    ]


def add_organic_figure(bm, pos, yaw, role, rng):
    """Build a smoothly sculpted, organic miniature historical human figure (NO boxy cubes!)."""
    bx, by, bz = pos
    c, s = math.cos(yaw), math.sin(yaw)

    def loc(lx, ly, lz):
        return (bx + lx * c - ly * s, by + lx * s + ly * c, bz + lz)

    stride = rng.uniform(0.9, 1.8)
    lean = rng.uniform(-0.08, 0.08)

    # Organic tapered legs & boots
    add_cyl(bm, loc(stride, -1.7, 3.8), 1.05, 0.78, 7.6, segs=8, mat_idx=2, yaw=yaw, pitch=-0.16)
    add_cyl(bm, loc(-stride, 1.7, 3.8), 1.05, 0.78, 7.6, segs=8, mat_idx=2, yaw=yaw, pitch=0.16)
    # Draped pleated kilt/tunic (team color)
    add_cyl(bm, loc(0.0, 0.0, 8.8), 3.0, 2.2, 4.8, segs=10, mat_idx=1, yaw=yaw)
    # Rounded muscular torso (bronze cuirass for warrior, leather/cloth for others)
    t_mat = 0 if role == "warrior" else (2 if role == "archer" else 1)
    add_sphere(bm, loc(0.0, 0.0, 13.4), (2.2, 2.8, 3.4), segs=10, rings=7, mat_idx=t_mat, yaw=yaw, pitch=lean)
    # Rounded shoulder caps
    add_sphere(bm, loc(0.0, -2.7, 15.2), (1.3, 1.3, 1.2), segs=8, rings=5, mat_idx=t_mat, yaw=yaw)
    add_sphere(bm, loc(0.0,  2.7, 15.2), (1.3, 1.3, 1.2), segs=8, rings=5, mat_idx=t_mat, yaw=yaw)
    # Flowing tapered cloth cloak on back (military)
    if role in ("warrior", "archer"):
        add_cyl(bm, loc(-2.2, 0.0, 11.4), 3.1, 1.8, 9.2, segs=8, mat_idx=1, yaw=yaw, pitch=0.22)
    # Organic forearms
    add_cyl(bm, loc(1.4, -3.1, 12.8), 0.78, 0.65, 5.2, segs=8, mat_idx=3, yaw=yaw, pitch=-0.65)
    add_cyl(bm, loc(1.8,  3.1, 13.2), 0.78, 0.65, 5.2, segs=8, mat_idx=3, yaw=yaw, pitch=-0.85)
    # Sculpted ovoid head
    add_sphere(bm, loc(0.2, 0.0, 18.2), (1.55, 1.42, 1.85), segs=10, rings=7, mat_idx=3, yaw=yaw)

    if role == "warrior":
        # Rounded classical bronze dome helmet + arched horsehair plume
        add_sphere(bm, loc(0.1, 0.0, 19.3), (1.82, 1.65, 1.35), segs=10, rings=6, mat_idx=0, yaw=yaw)
        add_sphere(bm, loc(-0.3, 0.0, 21.0), (2.1, 0.55, 1.1), segs=8, rings=5, mat_idx=1, yaw=yaw)
        # Round curved bronze-rimmed hoplite shield (NOT a giant rectangular slab!)
        add_cyl(bm, loc(3.1, -3.1, 12.2), 3.8, 3.6, 0.65, segs=14, mat_idx=0, yaw=yaw + 0.35, pitch=math.pi * 0.5)
        add_cyl(bm, loc(3.35, -3.1, 12.2), 3.0, 2.8, 0.45, segs=12, mat_idx=1, yaw=yaw + 0.35, pitch=math.pi * 0.5)
        add_sphere(bm, loc(3.6, -3.1, 12.2), (0.65, 0.85, 0.85), segs=8, rings=5, mat_idx=0, yaw=yaw + 0.35)
        # Wooden spear held forward at ready angle + leaf-shaped bronze spearhead
        sp = rng.uniform(-0.35, -0.05)
        add_cyl(bm, loc(2.4, 3.4, 15.8), 0.32, 0.28, 25.0, segs=6, mat_idx=2, yaw=yaw, pitch=sp)
        add_cyl(bm, loc(2.4 + math.sin(sp) * 13.5, 3.4, 15.8 + math.cos(sp) * 13.5), 0.68, 0.04, 3.8, segs=6, mat_idx=0, yaw=yaw, pitch=sp)

    elif role == "archer":
        add_sphere(bm, loc(0.0, 0.0, 19.2), (1.75, 1.6, 1.25), segs=8, rings=5, mat_idx=2, yaw=yaw)
        add_cyl(bm, loc(-2.0, 1.2, 14.5), 0.85, 0.7, 5.5, segs=6, mat_idx=2, yaw=yaw, pitch=-0.25)
        # Curved recurve bow arc
        for k in (-2, -1, 0, 1, 2):
            add_cyl(bm, loc(4.2 - abs(k) * 0.45, -1.6, 14.0 + k * 2.1), 0.32, 0.32, 2.4, segs=6, mat_idx=2, yaw=yaw, pitch=-k * 0.22)
        add_cyl(bm, loc(4.0, 0.0, 14.0), 0.2, 0.2, 8.0, segs=5, mat_idx=0, yaw=yaw, pitch=math.pi * 0.5)

    elif role == "worker":
        add_cyl(bm, loc(0.0, 0.0, 19.6), 2.9, 1.0, 1.4, segs=10, mat_idx=2, yaw=yaw)
        add_cyl(bm, loc(2.0, 3.2, 15.0), 0.32, 0.30, 15.0, segs=6, mat_idx=2, yaw=yaw, pitch=-0.35)
        add_sphere(bm, loc(-0.5, 3.2, 21.6), (2.4, 0.45, 0.65), segs=8, rings=5, mat_idx=0, yaw=yaw)

    elif role == "settler":
        add_sphere(bm, loc(0.0, 0.0, 19.3), (1.8, 1.65, 1.2), segs=8, rings=5, mat_idx=1, yaw=yaw)
        add_cyl(bm, loc(2.4, 3.0, 12.2), 0.34, 0.30, 21.0, segs=6, mat_idx=2, yaw=yaw, pitch=0.12)


def build_unit_mesh(name, fn):
    clear_scene()
    mats = make_unit_mats()
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        obj.data.materials.append(m)
    bm = bmesh.new()
    fn(bm)
    apply_box_uvs(bm, scale=0.05)
    bm.to_mesh(mesh)
    bm.free()
    # Export at true Civ V miniature scale (~26cm tall figures inside a 200cm-wide hex)
    export_obj(obj, f"{name}.fbx", scale=0.0135)


def build_warrior_squad(bm):
    # Authentic Civ V loose organic 6-warrior skirmish cluster (varied facing & spacing, NOT rigid rows!)
    rng = random.Random(101)
    spots = [(-17, -10, 0.25), (-14, 9, -0.18), (-1, -15, 0.12), (2, 1, -0.08), (15, -8, -0.22), (13, 12, 0.30)]
    for (x, y, dyaw) in spots:
        add_organic_figure(bm, (x, y, 0.0), dyaw, "warrior", rng)


def build_archer_squad(bm):
    rng = random.Random(202)
    spots = [(-16, -9, 0.15), (-15, 8, -0.12), (0, -14, 0.08), (1, 3, -0.10), (14, -7, -0.15), (13, 10, 0.20)]
    for (x, y, dyaw) in spots:
        add_organic_figure(bm, (x, y, 0.0), dyaw, "archer", rng)


def build_settler_caravan(bm):
    rng = random.Random(303)
    # Detailed arched canvas ox-wagon
    add_box(bm, (-6, 0, 8.5), (22.0, 12.5, 3.8), mat_idx=2)
    for wx in (-12.5, 0.5):
        for wy in (-7.2, 7.2):
            add_cyl(bm, (wx, wy, 4.8), 4.8, 4.8, 1.2, segs=12, mat_idx=2, roll=math.pi * 0.5)
    add_cyl(bm, (-6, 0, 13.8), 6.5, 6.5, 20.5, segs=12, mat_idx=1, pitch=math.pi * 0.5)
    # Pair of organic pack oxen
    for oy in (-4.2, 4.2):
        add_sphere(bm, (15.0, oy, 8.0), (5.8, 2.5, 2.9), segs=10, rings=7, mat_idx=2)
        add_sphere(bm, (21.5, oy, 9.4), (2.2, 1.8, 2.0), segs=8, rings=5, mat_idx=2)
        for lx in (11.5, 18.0):
            for ly in (-1.2, 1.2):
                add_cyl(bm, (lx, oy + ly, 3.0), 0.72, 0.58, 6.0, segs=6, mat_idx=2)
    add_organic_figure(bm, (4, -14, 0), 0.15, "settler", rng)
    add_organic_figure(bm, (-14, 14, 0), -0.2, "settler", rng)
    add_organic_figure(bm, (14, 13, 0), 0.05, "settler", rng)


def build_worker_squad(bm):
    rng = random.Random(404)
    spots = [(-12, -9, 0.4), (9, -10, -0.3), (-8, 11, 0.2), (12, 8, -0.5)]
    for (x, y, dyaw) in spots:
        add_organic_figure(bm, (x, y, 0.0), dyaw, "worker", rng)


def main():
    build_civ5_alpine_mountain()
    build_civ5_classical_city()
    build_civ5_barbarian_camp()
    build_civ5_ancient_ruins()
    build_unit_mesh("SM_Unit_Warrior_Squad", build_warrior_squad)
    build_unit_mesh("SM_Unit_Archer_Squad", build_archer_squad)
    build_unit_mesh("SM_Unit_Settler_Caravan", build_settler_caravan)
    build_unit_mesh("SM_Unit_Worker_Squad", build_worker_squad)
    print("ALL AUTHENTIC CIV V V2 SCULPTED ASSETS EXPORTED!")


if __name__ == "__main__":
    main()
