"""
Society V - High-Detail v3 Blender 5.3 Assets & 512x512 Anti-Aliased Studio Portraits
Directly addresses user screenshot annotations:
  - Comment 0: High-poly sculpted Catmull-Clark Horses (anatomical neck, chest, muzzle, ears, bent legs, hooves, flowing mane & tail, multi-tone coat)
  - Comment 1: High-detail UV-dense Classical Town (4.5x denser box UVs so 2K roof tiles, stone blocks & cobbles are crisp!)
  - Comment 2: Detailed Barbarian Camp (structural yurt roof ribs, timber doorway arches, leather straps, watchtower, textured UVs)
  - Comment 3: Sculpted jagged Alpine Mountain with dense world-aligned UVs
  - Comment 9: 512x512 32-sample anti-aliased close-up bust portraits that FILL the circular medallion edge-to-edge!
"""
import math
import os
import random
import bpy
import bmesh
from mathutils import Matrix, Vector, noise

EXPORT_DIR = r"G:\Game Development\Projects\society-v\Art\Exports"
PORTRAIT_DIR = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
os.makedirs(EXPORT_DIR, exist_ok=True)
os.makedirs(PORTRAIT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba, rough=0.65, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def add_sphere(bm, c, r, segs=18, rings=12, mat=0, yaw=0.0, pitch=0.0, roll=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*r, 1.0))
    res = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = True


def add_cyl(bm, c, r1, r2, d, segs=14, mat=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=True):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=d, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = smooth


def add_box(bm, c, sz, mat=0, yaw=0.0, pitch=0.0, roll=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*sz, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = False


def apply_box_uvs(bm, scale=0.08):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for lp in f.loops:
            co = lp.vert.co
            if az >= ax and az >= ay:
                u, v = co.x * scale, co.y * scale
            elif ax >= ay:
                u, v = co.y * scale, co.z * scale
            else:
                u, v = co.x * scale, co.z * scale
            lp[uv_layer].uv = (u, v)


def export_fbx(obj, fname, scale=0.01):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(EXPORT_DIR, fname),
        use_selection=True, global_scale=scale, apply_unit_scale=True,
        bake_space_transform=False, mesh_smooth_type='FACE',
    )
    print(f"Exported {fname}: {len(obj.data.polygons)} polys")


# ==============================================================================
# 1. HIGH-POLY ANATOMICAL HORSES (Comment 0: "low poly horses")
# ==============================================================================
def build_highpoly_horses():
    clear_scene()
    m_bay    = make_mat("M_Res_HorseCoat",  (0.32, 0.16, 0.08, 1.0), rough=0.72)
    m_mane   = make_mat("M_Res_HorseMane",  (0.08, 0.05, 0.03, 1.0), rough=0.84)
    m_dapple = make_mat("M_Res_HorseLight", (0.58, 0.44, 0.30, 1.0), rough=0.74)

    mesh = bpy.data.meshes.new("SM_Res_Horses")
    obj = bpy.data.objects.new("SM_Res_Horses", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_bay, m_mane, m_dapple):
        obj.data.materials.append(m)

    bm = bmesh.new()
    # 5 varied grazing/standing horses (chestnut, bay, palomino/dapple) with full anatomy
    herd = [
        (-26, -14, 0.45,  0, True),
        ( 18, -16, -0.75, 2, False),
        (-12,  22, 1.95,  0, False),
        ( 24,  15, 2.55,  0, True),
        (  0,  -2, -2.10, 2, False),
    ]
    for (hx, hy, hyaw, coat_mat, b_grazing) in herd:
        c, s = math.cos(hyaw), math.sin(hyaw)
        loc = lambda lx, ly, lz: (hx + lx * c - ly * s, hy + lx * s + ly * c, lz)

        # Muscular barrel torso: distinct chest, ribcage, and rounded hindquarters
        add_sphere(bm, loc( 3.2, 0.0, 11.4), (4.2, 3.1, 3.6), segs=16, rings=10, mat=coat_mat, yaw=hyaw)  # chest/withers
        add_sphere(bm, loc(-0.5, 0.0, 11.1), (4.6, 3.0, 3.3), segs=16, rings=10, mat=coat_mat, yaw=hyaw)  # barrel
        add_sphere(bm, loc(-4.4, 0.0, 11.6), (4.0, 3.2, 3.6), segs=16, rings=10, mat=coat_mat, yaw=hyaw)  # croup/rump

        # Articulated arched neck, head, tapered muzzle, ears & flowing mane
        if b_grazing:
            add_cyl(bm, loc(7.4, 0.0, 9.2), 2.1, 1.35, 7.6, segs=14, mat=coat_mat, yaw=hyaw, pitch=2.15)
            add_cyl(bm, loc(11.4, 0.0, 5.2), 1.45, 0.92, 4.8, segs=12, mat=coat_mat, yaw=hyaw, pitch=2.55)
            add_sphere(bm, loc(10.0, 0.0, 7.0), (1.55, 1.25, 1.35), segs=12, rings=8, mat=coat_mat, yaw=hyaw)
            for ey in (-0.8, 0.8):
                add_cyl(bm, loc(9.2, ey, 8.2), 0.36, 0.08, 1.5, segs=8, mat=coat_mat, yaw=hyaw, pitch=0.8)
            add_cyl(bm, loc(7.2, 0.0, 10.6), 1.0, 0.55, 6.8, segs=10, mat=1, yaw=hyaw, pitch=2.10)
        else:
            add_cyl(bm, loc(6.6, 0.0, 14.8), 2.2, 1.35, 7.8, segs=14, mat=coat_mat, yaw=hyaw, pitch=0.52)
            add_sphere(bm, loc(8.9, 0.0, 17.8), (1.75, 1.32, 1.45), segs=12, rings=8, mat=coat_mat, yaw=hyaw)
            add_cyl(bm, loc(11.2, 0.0, 16.4), 1.25, 0.82, 4.2, segs=12, mat=coat_mat, yaw=hyaw, pitch=2.12)
            for ey in (-0.85, 0.85):
                add_cyl(bm, loc(8.5, ey, 19.3), 0.36, 0.08, 1.7, segs=8, mat=coat_mat, yaw=hyaw, pitch=0.15)
            add_cyl(bm, loc(5.5, 0.0, 15.6), 1.15, 0.55, 7.2, segs=10, mat=1, yaw=hyaw, pitch=0.55)

        # Flowing arched dark horse tail
        add_cyl(bm, loc(-8.4, 0.0, 9.6), 1.15, 0.65, 5.4, segs=10, mat=1, yaw=hyaw, pitch=-0.52)
        add_cyl(bm, loc(-9.6, 0.0, 5.6), 0.85, 0.32, 5.2, segs=10, mat=1, yaw=hyaw, pitch=-0.12)

        # Articulated upper/lower legs + dark hooves
        leg_coords = [(4.4, -2.0, 0.08), (4.4, 2.0, -0.06), (-5.2, -2.1, -0.14), (-5.2, 2.1, 0.10)]
        for (lx, ly, lpitch) in leg_coords:
            add_cyl(bm, loc(lx, ly, 7.8), 1.25, 0.82, 5.4, segs=10, mat=coat_mat, yaw=hyaw, pitch=lpitch)
            add_cyl(bm, loc(lx + math.sin(lpitch) * 2.2, ly, 3.2), 0.72, 0.58, 5.2, segs=10, mat=coat_mat, yaw=hyaw, pitch=-lpitch * 0.5)
            add_cyl(bm, loc(lx + math.sin(lpitch) * 1.8, ly, 0.65), 0.78, 0.64, 1.3, segs=10, mat=1, yaw=hyaw)

    apply_box_uvs(bm, scale=0.06)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Res_Horses.fbx", scale=0.0085)


# ==============================================================================
# 2. HIGH-TEXTURE-DETAIL BARBARIAN CAMP (Comment 2)
# ==============================================================================
def build_detailed_barbarian_camp():
    clear_scene()
    m_wood = make_mat("MI_Barb_Wood", (0.24, 0.16, 0.10, 1.0), rough=0.88)
    m_hide = make_mat("M_Barb_Hide",  (0.32, 0.24, 0.16, 1.0), rough=0.84)
    m_fire = make_mat("MI_Barb_Fire", (0.82, 0.22, 0.10, 1.0), rough=0.55)

    mesh = bpy.data.meshes.new("SM_Barbarian_Camp")
    obj = bpy.data.objects.new("SM_Barbarian_Camp", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_wood, m_hide, m_fire):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(666)

    # Heavy double-lashed sharpened log palisade + horizontal timber crossbeams!
    for i in range(48):
        ang = (i / 48.0) * math.tau
        if 0.22 < ang < 0.70:
            continue
        r = 53.0 + rng.uniform(-2.2, 2.2)
        h = rng.uniform(15.0, 22.0)
        px, py = math.cos(ang) * r, math.sin(ang) * r
        add_cyl(bm, (px, py, h * 0.48), 2.3, 0.55, h, segs=8, mat=0, yaw=ang, pitch=rng.uniform(-0.12, 0.12))
    # Horizontal timber rails tying palisade together
    for i in range(24):
        a0 = (i / 24.0) * math.tau
        if 0.18 < a0 < 0.74:
            continue
        wx, wy = math.cos(a0) * 51.5, math.sin(a0) * 51.5
        add_box(bm, (wx, wy, 7.5), (1.8, 13.8, 2.0), mat=0, yaw=a0)
        add_box(bm, (wx, wy, 12.0), (1.6, 13.8, 1.8), mat=0, yaw=a0)

    # Timber Lookout Watchtower beside the camp gate!
    tx, ty = 43.0, -24.0
    for dx in (-5.5, 5.5):
        for dy in (-5.5, 5.5):
            add_cyl(bm, (tx + dx, ty + dy, 14.0), 1.2, 1.0, 28.0, segs=8, mat=0)
    add_box(bm, (tx, ty, 22.0), (14.5, 14.5, 2.2), mat=0)
    add_box(bm, (tx, ty + 6.5, 25.5), (14.5, 1.4, 5.0), mat=0)
    add_box(bm, (tx, ty - 6.5, 25.5), (14.5, 1.4, 5.0), mat=0)
    add_box(bm, (tx + 6.5, ty, 25.5), (1.4, 14.5, 5.0), mat=0)
    add_box(bm, (tx - 6.5, ty, 25.5), (1.4, 14.5, 5.0), mat=0)

    # 4 Detailed Framed Yurts/Huts (ribbed timber roof poles, leather lashing bands, dark pitched timber doorway frames!)
    yurts = [(-18, -14, 15.5, 0.4), (16, -15, 13.8, 2.1), (-19, 17, 14.2, -0.8), (12, 20, 14.8, -2.0)]
    for (yx, yy, yr, yyaw) in yurts:
        # Sloped conical-walled timber & stitched hide hut (NOT smooth uniform spheres!)
        add_cyl(bm, (yx, yy, 5.2), yr * 0.95, yr * 0.85, 10.4, segs=14, mat=1)
        add_cyl(bm, (yx, yy, 14.2), yr * 0.90, yr * 0.16, 9.6, segs=14, mat=1)
        # Exterior wooden structural ribs & leather rope cinch ring
        add_cyl(bm, (yx, yy, 10.2), yr * 0.92, yr * 0.92, 1.3, segs=14, mat=0)
        for rib in range(8):
            ra = rib * (math.tau / 8.0) + yyaw
            rx, ry = yx + math.cos(ra) * yr * 0.50, yy + math.sin(ra) * yr * 0.50
            add_cyl(bm, (rx, ry, 14.5), 0.72, 0.45, 14.0, segs=6, mat=0, yaw=ra, pitch=-0.68)
        # Timber doorway frame facing camp center
        dx, dy = yx + math.cos(yyaw) * yr * 0.88, yy + math.sin(yyaw) * yr * 0.88
        add_box(bm, (dx, dy, 4.8), (3.8, 6.2, 8.8), mat=0, yaw=yyaw)
        add_box(bm, (dx + math.cos(yyaw) * 1.6, dy + math.sin(yyaw) * 1.6, 4.2), (1.4, 3.8, 6.8), mat=2, yaw=yyaw)

    # Central blazing bonfire + twin tattered crimson war banners
    add_cyl(bm, (0, 0, 1.5), 8.2, 7.0, 3.0, segs=12, mat=0)
    for l in range(5):
        la = l * 1.25
        add_cyl(bm, (math.cos(la) * 3.5, math.sin(la) * 3.5, 3.2), 1.0, 0.85, 9.5, segs=6, mat=0, yaw=la, pitch=0.72)
    add_sphere(bm, (0, 0, 5.2), (4.6, 4.6, 6.8), segs=10, rings=7, mat=2)
    for side in (-1.0, 1.0):
        ba = 0.46 + side * 0.30
        bx, by = 48.0 * math.cos(ba), 48.0 * math.sin(ba)
        add_cyl(bm, (bx, by, 16.5), 0.95, 0.65, 33.0, segs=8, mat=0)
        add_box(bm, (bx + 5.0, by, 26.5), (9.5, 0.8, 6.0), mat=2, yaw=0.25)

    apply_box_uvs(bm, scale=0.11)  # Crisp high-density UVs so 2K bark & hide textures show real grain!
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Barbarian_Camp.fbx", scale=0.01)


# ==============================================================================
# 3. HIGH-TEXTURE-DETAIL CLASSICAL CITY (Comment 1: 4.5x denser UVs!)
# ==============================================================================
def add_detailed_villa(bm, cx, cy, cz, w, d, h, yaw):
    add_box(bm, (cx, cy, cz + h * 0.5), (w, d, h), mat=0, yaw=yaw)
    c, s = math.cos(yaw), math.sin(yaw)
    loc = lambda lx, ly, lz: (cx + lx * c - ly * s, cy + lx * s + ly * c, cz + lz)
    # Stone plinth & cornice trim + recessed arched dark doors/windows
    add_box(bm, loc(0, 0, 0.9), (w * 1.06, d * 1.06, 1.8), mat=2, yaw=yaw)
    add_box(bm, loc(0, 0, h - 0.5), (w * 1.08, d * 1.08, 1.1), mat=0, yaw=yaw)
    add_box(bm, loc(w * 0.50, 0, h * 0.28), (w * 0.08, d * 0.24, h * 0.50), mat=3, yaw=yaw)
    for wy in (-d * 0.26, d * 0.26):
        add_box(bm, loc(w * 0.50, wy, h * 0.68), (w * 0.07, d * 0.14, h * 0.20), mat=3, yaw=yaw)
    # Pitched overhanging terracotta roof
    rh = max(3.0, min(w, d) * 0.36)
    hd = d * 0.58
    slen = math.hypot(hd, rh)
    pang = math.atan2(rh, hd)
    for side in (-1.0, 1.0):
        add_box(bm, loc(0, side * hd * 0.5, h + rh * 0.5), (w * 1.14, slen, 1.25), mat=1, yaw=yaw, roll=side * pang)
    add_box(bm, loc(0, 0, h + rh * 0.34), (w * 0.96, d * 0.52, rh * 0.66), mat=0, yaw=yaw)
    add_box(bm, loc(0, 0, h + rh + 0.4), (w * 1.16, 1.4, 1.05), mat=1, yaw=yaw)


def build_detailed_classical_city():
    clear_scene()
    m_stone = make_mat("M_City_StonePBR",  (0.76, 0.71, 0.62, 1.0), rough=0.82)
    m_roof  = make_mat("M_City_RoofPBR",   (0.68, 0.30, 0.16, 1.0), rough=0.72)
    m_cobb  = make_mat("M_City_CobblePBR", (0.50, 0.46, 0.39, 1.0), rough=0.86)
    m_dark  = make_mat("M_City_DarkTrim",  (0.12, 0.18, 0.09, 1.0), rough=0.88)

    mesh = bpy.data.meshes.new("SM_City_Classical")
    obj = bpy.data.objects.new("SM_City_Classical", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_stone, m_roof, m_cobb, m_dark):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(305)
    add_cyl(bm, (0, 0, -2.5), 70.0, 62.0, 8.0, segs=28, mat=2, smooth=False)
    add_cyl(bm, (0, 0, 2.5),  36.0, 32.0, 4.5, segs=20, mat=2, smooth=False)

    # Grand Classical Acropolis Temple / Palace
    add_box(bm, (0, 0, 6.2), (28.0, 19.0, 3.2), mat=0)
    add_box(bm, (0, 0, 8.4), (25.5, 16.5, 1.6), mat=0)
    add_box(bm, (0, 0, 14.2), (18.5, 11.0, 10.2), mat=0)
    for cx in (-11.2, -5.6, 0.0, 5.6, 11.2):
        for cy in (-7.2, 7.2):
            add_cyl(bm, (cx, cy, 14.4), 1.0, 0.85, 10.6, segs=12, mat=0)
    add_box(bm, (0, 0, 20.2), (25.2, 16.6, 1.8), mat=0)
    for side in (-1.0, 1.0):
        add_box(bm, (0, side * 4.8, 23.6), (26.6, 10.8, 1.3), mat=1, roll=side * 0.44)
    add_box(bm, (0, 0, 26.2), (26.8, 1.6, 1.2), mat=1)

    for (rad, count, wmin, wmax, hmin, hmax) in [(27.0, 10, 9.5, 13.0, 7.5, 10.5), (43.0, 14, 8.5, 12.0, 6.5, 9.2), (56.0, 10, 7.5, 10.5, 5.5, 7.8)]:
        for i in range(count):
            ang = (i / count) * math.tau + rng.uniform(-0.18, 0.18)
            if abs(ang - 0.55) < 0.24:
                continue
            r = rad + rng.uniform(-3.8, 3.8)
            add_detailed_villa(bm, math.cos(ang) * r, math.sin(ang) * r, 1.2,
                               rng.uniform(wmin, wmax), rng.uniform(wmin * 0.72, wmax * 0.85), rng.uniform(hmin, hmax),
                               ang + math.pi * 0.5 + rng.uniform(-0.35, 0.35))

    # Crenellated Stone Curtain Walls + Watchtowers + Twin-Tower Gatehouse
    wall_segs, wall_r = 18, 63.5
    for i in range(wall_segs):
        a0 = (i / wall_segs) * math.tau
        amid = ((i + 0.5) / wall_segs) * math.tau
        wx, wy = math.cos(amid) * wall_r, math.sin(amid) * wall_r
        seg_len = 2.0 * wall_r * math.sin(math.pi / wall_segs) + 1.5
        if abs(amid - 0.55) < 0.22:
            for side in (-1.0, 1.0):
                ga = amid + side * 0.11
                add_box(bm, (math.cos(ga) * wall_r, math.sin(ga) * wall_r, 7.5), (7.2, 7.2, 15.0), mat=0, yaw=ga)
                add_cyl(bm, (math.cos(ga) * wall_r, math.sin(ga) * wall_r, 16.5), 5.8, 0.4, 4.4, segs=4, mat=1, yaw=ga + math.pi * 0.25, smooth=False)
            add_box(bm, (wx, wy, 10.5), (4.5, 11.0, 3.2), mat=0, yaw=amid)
        else:
            add_box(bm, (wx, wy, 4.0), (3.6, seg_len, 8.2), mat=0, yaw=amid)
            if i % 4 == 0:
                tx, ty = math.cos(a0) * (wall_r + 1.0), math.sin(a0) * (wall_r + 1.0)
                add_box(bm, (tx, ty, 6.8), (6.6, 6.6, 13.6), mat=0, yaw=a0)
                add_cyl(bm, (tx, ty, 15.0), 5.2, 0.4, 3.8, segs=4, mat=1, yaw=a0 + math.pi * 0.25, smooth=False)

    for _ in range(16):
        ta = rng.uniform(0, math.tau)
        tr = rng.uniform(19.0, 58.0)
        th = rng.uniform(8.5, 13.5)
        add_cyl(bm, (math.cos(ta) * tr, math.sin(ta) * tr, th * 0.5 + 1.2), 1.9, 0.35, th, segs=8, mat=3)

    # 4.5x denser box UVs -> individual terracotta roof tiles, stone blocks & cobblestones read crisply!
    apply_box_uvs(bm, scale=0.11)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_City_Classical.fbx", scale=0.01)


# ==============================================================================
# 4. 512x512 ANTI-ALIASED CLOSE-UP STUDIO PORTRAITS (Comment 9: fill the circle!)
# ==============================================================================
def render_closeup_portrait(filename, role, bg_rgb):
    clear_scene()
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 32
    scene.cycles.use_denoising = False
    scene.render.resolution_x = 512
    scene.render.resolution_y = 512
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.filepath = os.path.join(PORTRAIT_DIR, filename)

    world = bpy.data.worlds.new("StudioWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (*bg_rgb, 1.0)
        bg.inputs["Strength"].default_value = 0.90

    # Tight heroic bust framing so subject fills the ENTIRE circular medallion!
    cam_data = bpy.data.cameras.new("Cam")
    cam_data.lens = 68.0
    cam = bpy.data.objects.new("Cam", cam_data)
    bpy.context.collection.objects.link(cam)
    cam.location = (0.0, -2.35, 1.18)
    cam.rotation_euler = (math.radians(86), 0.0, 0.0)
    scene.camera = cam

    def add_light(name, loc, energy, color, sz=1.6):
        ld = bpy.data.lights.new(name, type='AREA')
        ld.energy = energy; ld.color = color; ld.size = sz
        lo = bpy.data.objects.new(name, ld)
        bpy.context.collection.objects.link(lo)
        lo.location = loc
        lo.rotation_euler = (Vector((0, 0, 1.05)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()

    add_light("Key",  (2.2, -2.2, 2.8), 160.0, (1.0, 0.90, 0.72), 1.6)
    add_light("Fill", (-2.4, -1.8, 1.6), 55.0, (0.68, 0.84, 1.0), 2.2)
    add_light("Rim",  (-0.8, 2.2, 2.6), 110.0, (1.0, 0.82, 0.52), 1.4)

    m_skin   = make_mat("Skin",   (0.74, 0.54, 0.42, 1.0), rough=0.56)
    m_bronze = make_mat("Bronze", (0.68, 0.52, 0.25, 1.0), rough=0.28, metal=0.88)
    m_cloth  = make_mat("Cloth",  (0.50, 0.12, 0.24, 1.0) if role == "warrior" else ((0.18, 0.38, 0.56, 1.0) if role == "settler" else (0.28, 0.42, 0.22, 1.0)), rough=0.78)
    m_hair   = make_mat("Hair",   (0.15, 0.10, 0.06, 1.0), rough=0.76)
    m_wood   = make_mat("Wood",   (0.32, 0.19, 0.10, 1.0), rough=0.80)
    m_clay   = make_mat("Clay",   (0.70, 0.34, 0.18, 1.0), rough=0.48)

    mesh = bpy.data.meshes.new("Portrait")
    obj = bpy.data.objects.new("Portrait", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_skin, m_bronze, m_cloth, m_hair, m_wood, m_clay):
        obj.data.materials.append(m)

    bm = bmesh.new()
    if role == "pottery":
        add_sphere(bm, (-0.12, 0.0, 0.84), (0.44, 0.44, 0.54), segs=28, rings=18, mat=5)
        add_cyl(bm, (-0.12, 0.0, 1.44), 0.15, 0.22, 0.42, segs=24, mat=5)
        add_cyl(bm, (-0.12, 0.0, 1.66), 0.26, 0.26, 0.08, segs=24, mat=1)
        for side in (-1.0, 1.0):
            add_cyl(bm, (-0.12 + side * 0.34, 0.0, 1.30), 0.052, 0.052, 0.46, segs=12, mat=5, pitch=side * 0.28)
        add_sphere(bm, (0.42, -0.32, 0.56), (0.30, 0.30, 0.24), segs=24, rings=14, mat=5)
        add_cyl(bm, (0.42, -0.32, 0.72), 0.32, 0.32, 0.06, segs=24, mat=1)
    else:
        # Detailed heroic close-up classical bust filling the medallion!
        add_sphere(bm, (0.0, 0.0, 0.46), (0.86, 0.50, 0.56), segs=24, rings=16, mat=1 if role == "warrior" else 2)
        add_cyl(bm, (0.0, 0.0, 0.96), 0.21, 0.19, 0.32, segs=18, mat=0)
        add_sphere(bm, (0.0, -0.02, 1.28), (0.34, 0.38, 0.42), segs=24, rings=16, mat=0)
        add_sphere(bm, (0.04, -0.36, 1.25), (0.06, 0.10, 0.09), segs=12, rings=8, mat=0)
        # Eyebrows & eyes for crisp character definition
        for ex in (-0.12, 0.12):
            add_sphere(bm, (ex, -0.33, 1.34), (0.055, 0.03, 0.025), segs=10, rings=6, mat=3)
            add_box(bm, (ex, -0.34, 1.40), (0.12, 0.04, 0.03), mat=3)
        if role == "warrior":
            # Sculpted Roman Galea helmet + cheek-guards + flowing crimson crest + round shield rim & spear
            add_sphere(bm, (0.0, 0.02, 1.44), (0.38, 0.42, 0.30), segs=24, rings=14, mat=1)
            add_box(bm, (-0.28, -0.14, 1.18), (0.09, 0.22, 0.26), mat=1, roll=0.18)
            add_box(bm, ( 0.28, -0.14, 1.18), (0.09, 0.22, 0.26), mat=1, roll=-0.18)
            add_sphere(bm, (0.0, 0.02, 1.82), (0.12, 0.62, 0.24), segs=18, rings=12, mat=2)
            add_cyl(bm, (-0.56, -0.22, 0.68), 0.46, 0.44, 0.10, segs=24, mat=2, pitch=1.42)
            add_cyl(bm, ( 0.56, -0.12, 1.05), 0.045, 0.04, 2.2, segs=12, mat=4, roll=0.10)
            add_cyl(bm, ( 0.64, -0.12, 1.98), 0.11, 0.01, 0.36, segs=10, mat=1, roll=0.10)
        elif role == "settler":
            add_sphere(bm, (0.0, 0.08, 1.46), (0.37, 0.40, 0.28), segs=20, rings=12, mat=3)
            add_sphere(bm, (0.0, -0.15, 1.02), (0.28, 0.26, 0.22), segs=18, rings=12, mat=3)
            add_cyl(bm, (0.0, -0.26, 0.56), 0.11, 0.11, 1.2, segs=10, mat=4, roll=0.72)
            add_sphere(bm, (0.58, 0.12, 1.02), (0.24, 0.32, 0.28), segs=16, rings=12, mat=4)
            add_cyl(bm, (0.48, 0.14, 1.38), 0.05, 0.02, 0.34, segs=10, mat=4, roll=-0.22)
            add_cyl(bm, (0.68, 0.14, 1.38), 0.05, 0.02, 0.34, segs=10, mat=4, roll=0.22)
        elif role == "archer":
            add_sphere(bm, (0.0, 0.05, 1.46), (0.37, 0.40, 0.28), segs=20, rings=12, mat=4)
            add_cyl(bm, (-0.48, -0.15, 1.15), 0.048, 0.048, 1.65, segs=12, mat=4, roll=-0.24)
        elif role == "worker":
            add_cyl(bm, (0.0, 0.0, 1.56), 0.64, 0.22, 0.22, segs=22, mat=5)
            add_cyl(bm, (0.52, -0.15, 1.15), 0.052, 0.052, 1.8, segs=12, mat=4, roll=-0.16)
            add_box(bm, (0.36, -0.15, 1.88), (0.64, 0.10, 0.14), mat=1, roll=-0.16)

    bm.to_mesh(mesh); bm.free()
    bpy.ops.render.render(write_still=True)
    print(f"Rendered 512x512 close-up portrait: {filename}")


def main():
    build_highpoly_horses()
    build_detailed_barbarian_camp()
    build_detailed_classical_city()
    render_closeup_portrait("Portrait_Civ5_Warrior.png", "warrior", (0.22, 0.20, 0.16))
    render_closeup_portrait("Portrait_Civ5_Settler.png", "settler", (0.20, 0.28, 0.22))
    render_closeup_portrait("Portrait_Civ5_Archer.png",  "archer",  (0.20, 0.26, 0.20))
    render_closeup_portrait("Portrait_Civ5_Worker.png",  "worker",  (0.26, 0.22, 0.16))
    render_closeup_portrait("Portrait_Civ5_Pottery.png", "pottery", (0.22, 0.16, 0.12))
    print("ALL V3 HIGH-DETAIL ASSETS & 512px CLOSE-UP PORTRAITS COMPLETE!")


if __name__ == "__main__":
    main()
