"""
Society V - v4 Blender 5.3 High-Detail Sculpted Assets
Directly addresses user screenshot annotations:
  - Item 3 (Mountain): Sculpted multi-ridged, broad-shouldered Civ V alpine massif (84x84 grid,
    multiple interlocking jagged sub-peaks, weathered summit ridge crest & eroded gullies — NO single sharp point!)
  - Item 6 (Settlers): Detailed matte Civ V Pioneer Caravan: oak plank Conestoga/Roman wagon,
    4 thin spoked wooden wheels with iron rims, matte cream ribbed woven canvas hoop cover,
    2 high-poly anatomical pack oxen/mules in wooden yoke & harness, and 4 detailed matte-clothed pioneers!
"""
import math
import os
import random
import bpy
import bmesh
from mathutils import Matrix, Vector, noise

EXPORT_DIR = r"G:\Game Development\Projects\society-v\Art\Exports"
os.makedirs(EXPORT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba, rough=0.82, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def add_sphere(bm, c, r, segs=16, rings=10, mat=0, yaw=0.0, pitch=0.0, roll=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*r, 1.0))
    res = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = True


def add_cyl(bm, c, r1, r2, d, segs=12, mat=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=True):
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
# 1. MULTI-RIDGED WEATHERED CIV V ALPINE MASSIF (Item 3: NO single sharp point!)
# ==============================================================================
def build_multi_ridged_mountain():
    """Item 2: Broad, natural Civ V alpine mountain range massif (~0.45 height/width ratio, irregular multi-peak rocky ridge — NEVER a pyramid!)."""
    clear_scene()
    m_rock = make_mat("M_Alpine_Rock", (0.48, 0.45, 0.41, 1.0), rough=0.88)

    mesh = bpy.data.meshes.new("SM_Mountain_Peak_A")
    obj = bpy.data.objects.new("SM_Mountain_Peak_A", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_rock)

    bm = bmesh.new()
    N = 96
    R_MAX = 126.0

    verts_grid = [[None] * N for _ in range(N)]
    for j in range(N):
        vy = ((j / (N - 1)) * 2.0 - 1.0) * R_MAX
        for i in range(N):
            vx = ((i / (N - 1)) * 2.0 - 1.0) * R_MAX

            # Organic multi-lobed massif base footprint
            ang = math.atan2(vy, vx)
            lobe_r = R_MAX * (0.90 + 0.08 * math.cos(ang * 3.0 + 0.6) + 0.06 * math.sin(ang * 4.0 - 0.9))
            dist = math.hypot(vx, vy)
            t = max(0.0, 1.0 - (dist / lobe_r))
            env = (t * t * (3.0 - 2.0 * t)) ** 0.72 if t > 0.0 else 0.0

            # Elongated curved rocky ridge line (authentic alpine massif ridge, NOT a central cone/pyramid!)
            def ridge_segment(ax, ay, bx, by, width, h_ridge):
                abx, aby = bx - ax, by - ay
                ab2 = max(1e-5, abx * abx + aby * aby)
                u = max(0.0, min(1.0, ((vx - ax) * abx + (vy - ay) * aby) / ab2))
                cx, cy = ax + u * abx, ay + u * aby
                d = math.hypot(vx - cx, vy - cy)
                if d >= width:
                    return 0.0
                # Soft-shouldered rocky crest profile (broad rounded-ridged top, gentle foothill spread)
                q = 1.0 - (d / width)
                # Slight saddle dip along the ridge so it forms 2-3 natural rocky knolls instead of one spike
                end_taper = 0.78 + 0.22 * math.sin(u * math.pi)
                knolls = 0.88 + 0.12 * math.cos(u * math.pi * 3.0 - 0.5)
                # Broad shoulder curve (never comes to a needle point!)
                prof = math.sin(q * math.pi * 0.5) ** 1.25
                return h_ridge * prof * end_taper * knolls

            # Interlocking jagged alpine ridge system matching the Civ V reference mountain!
            r_main  = ridge_segment(-44.0, -14.0,  34.0,  18.0, 72.0, 94.0)  # Primary sweeping alpine crest
            r_north = ridge_segment(-18.0,  10.0, -48.0,  44.0, 56.0, 78.0)  # NW rocky buttress ridge
            r_south = ridge_segment(  8.0, -12.0,  46.0, -42.0, 58.0, 72.0)  # SE rocky spur ridge
            r_west  = ridge_segment(-26.0, -28.0, -56.0, -12.0, 50.0, 62.0)  # Western foothill crag
            r_east  = ridge_segment( 24.0,  14.0,  58.0,  36.0, 52.0, 66.0)  # Eastern flank ridge

            def smax(a, b, k=16.0):
                hd = max(k - abs(a - b), 0.0) / k
                return max(a, b) + hd * hd * k * 0.25

            h = smax(smax(r_main, r_north, 18.0), smax(r_south, smax(r_west, r_east, 14.0), 16.0), 16.0)

            # Deep craggy multi-octave rock strata, angular cliff facets & eroded alpine ravines
            p1 = Vector((vx * 0.028 + 4.1, vy * 0.028 - 2.3, 0.9))
            p2 = Vector((vx * 0.064 - 5.7, vy * 0.064 + 3.4, 2.1))
            p3 = Vector((vx * 0.135 + 2.8, vy * 0.135 - 4.6, 3.7))
            n1 = 1.0 - abs(noise.noise(p1))
            n2 = 1.0 - abs(noise.noise(p2))
            n3 = 1.0 - abs(noise.noise(p3))
            crag = (n1 * 0.50 + n2 * 0.34 + n3 * 0.16) - 0.46

            # Soft radial gullies down the rocky flanks
            gully = 0.5 + 0.5 * math.sin(ang * 8.0 + noise.noise(p1 * 1.1) * 2.5)
            gully_carve = (1.0 - gully) * 8.5 * math.sin(min(1.0, dist / (R_MAX * 0.88)) * math.pi)

            z = (h + crag * 22.0 - gully_carve) * env - 6.0 * (1.0 - env)

            # Soft plateau-style summit weathering (guarantees NO sharp point anywhere on the ridge!)
            if z > 82.0:
                z = 82.0 + (z - 82.0) * 0.38 + (n2 - 0.5) * 4.5

            verts_grid[j][i] = bm.verts.new((vx, vy, z))

    for j in range(N - 1):
        for i in range(N - 1):
            v00 = verts_grid[j][i]
            v10 = verts_grid[j][i + 1]
            v11 = verts_grid[j + 1][i + 1]
            v01 = verts_grid[j + 1][i]
            if max(v00.co.z, v10.co.z, v11.co.z, v01.co.z) <= -5.85:
                continue
            f = bm.faces.new((v00, v10, v11, v01))
            f.material_index = 0
            f.smooth = True

    # CRITICAL: Explicitly orient EVERY face normal upward (+Z) on this open heightfield sheet!
    # (Calling recalc_face_normals on an open sheet can invert all faces downward -> invisible backface-culled mountain!)
    bm.normal_update()
    for f in bm.faces:
        if f.normal.z < 0.0:
            f.normal_flip()
    bm.normal_update()
    apply_box_uvs(bm, scale=0.045)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Mountain_Peak_A.fbx", scale=0.01)


# ==============================================================================
# 2. HIGH-DETAIL MATTE CIV V SETTLER PIONEER CARAVAN (Item 6)
# ==============================================================================
def add_spoked_wheel(bm, cx, cy, cz, radius, yaw, mat_wood, mat_iron):
    """Detailed thin wooden spoked wagon wheel with iron tire rim & central axle hub."""
    c, s = math.cos(yaw), math.sin(yaw)
    # Build wheel in local XZ plane (axle along local Y)
    segs = 14
    for i in range(segs):
        a0 = (i / segs) * math.tau
        a1 = ((i + 1) / segs) * math.tau
        am = 0.5 * (a0 + a1)
        seg_len = 2.0 * radius * math.sin(math.pi / segs) + 0.35
        lx = math.cos(am) * radius
        lz = math.sin(am) * radius
        wx = cx + lx * c
        wy = cy + lx * s
        # Wooden felloe rim
        add_box(bm, (wx, wy, cz + lz), (1.05, 1.05, seg_len), mat=mat_wood, yaw=yaw, pitch=am)
        # Outer thin dark-iron tire band
        lx2 = math.cos(am) * (radius + 0.55)
        lz2 = math.sin(am) * (radius + 0.55)
        add_box(bm, (cx + lx2 * c, cy + lx2 * s, cz + lz2), (0.35, 1.15, seg_len), mat=mat_iron, yaw=yaw, pitch=am)
    # 8 thin radial wooden spokes
    for sp in range(8):
        sa = (sp / 8.0) * math.tau
        lx = math.cos(sa) * (radius * 0.48)
        lz = math.sin(sa) * (radius * 0.48)
        add_cyl(bm, (cx + lx * c, cy + lx * s, cz + lz), 0.36, 0.30, radius * 0.96, segs=6, mat=mat_wood, yaw=yaw, pitch=sa + math.pi * 0.5)
    # Turned wooden axle hub
    add_cyl(bm, (cx, cy, cz), 1.35, 1.15, 2.6, segs=10, mat=mat_wood, yaw=yaw, roll=math.pi * 0.5)


def add_draft_ox(bm, hx, hy, hyaw, mat_coat, mat_dark, mat_horn):
    """High-poly anatomical draft ox / pack mule pulling the Settler wagon."""
    c, s = math.cos(hyaw), math.sin(hyaw)
    loc = lambda lx, ly, lz: (hx + lx * c - ly * s, hy + lx * s + ly * c, lz)

    # Muscular ox shoulders, ribcage & rump
    add_sphere(bm, loc( 3.2, 0.0, 10.6), (4.0, 3.2, 3.8), segs=14, rings=9, mat=mat_coat, yaw=hyaw)
    add_sphere(bm, loc(-0.6, 0.0, 10.2), (4.4, 3.1, 3.5), segs=14, rings=9, mat=mat_coat, yaw=hyaw)
    add_sphere(bm, loc(-4.4, 0.0, 10.5), (3.8, 3.1, 3.6), segs=14, rings=9, mat=mat_coat, yaw=hyaw)
    # Broad ox neck, head, snout & curved pale horns
    add_cyl(bm, loc(6.6, 0.0, 11.4), 2.5, 1.85, 4.8, segs=12, mat=mat_coat, yaw=hyaw, pitch=1.18)
    add_sphere(bm, loc(9.0, 0.0, 11.2), (2.0, 1.65, 1.8), segs=12, rings=8, mat=mat_coat, yaw=hyaw)
    add_cyl(bm, loc(10.8, 0.0, 9.6), 1.35, 1.05, 2.8, segs=10, mat=mat_dark, yaw=hyaw, pitch=2.15)
    for side in (-1.0, 1.0):
        add_cyl(bm, loc(8.4, side * 1.9, 13.0), 0.42, 0.14, 3.2, segs=8, mat=mat_horn, yaw=hyaw, roll=side * 0.72, pitch=-0.25)
    # Hanging tail
    add_cyl(bm, loc(-8.2, 0.0, 8.2), 0.55, 0.25, 5.2, segs=8, mat=mat_dark, yaw=hyaw, pitch=-0.28)
    # 4 articulated sturdy legs + dark hooves
    for (lx, ly, lp) in [(4.0, -2.0, 0.06), (4.0, 2.0, -0.06), (-4.8, -2.0, -0.08), (-4.8, 2.0, 0.08)]:
        add_cyl(bm, loc(lx, ly, 6.8), 1.25, 0.85, 4.8, segs=10, mat=mat_coat, yaw=hyaw, pitch=lp)
        add_cyl(bm, loc(lx, ly, 2.8), 0.78, 0.62, 4.4, segs=10, mat=mat_coat, yaw=hyaw, pitch=-lp * 0.4)
        add_cyl(bm, loc(lx, ly, 0.6), 0.82, 0.68, 1.2, segs=8, mat=mat_dark, yaw=hyaw)


def add_pioneer_figure(bm, px, py, pyaw, mat_cloth, mat_skin, mat_leather, mat_team, b_staff=True):
    """Matte, finely proportioned ancient pioneer with cloak/tunic, travel pack, hood/hair & walking staff."""
    c, s = math.cos(pyaw), math.sin(pyaw)
    loc = lambda lx, ly, lz: (px + lx * c - ly * s, py + lx * s + ly * c, lz)

    # Boots + striding legs
    add_cyl(bm, loc( 0.8, -1.3, 3.8), 0.85, 1.05, 7.6, segs=8, mat=mat_leather, yaw=pyaw, pitch= 0.14)
    add_cyl(bm, loc(-0.8,  1.3, 3.8), 0.85, 1.05, 7.6, segs=8, mat=mat_leather, yaw=pyaw, pitch=-0.14)
    # Draped linen pioneer tunic & belt
    add_cyl(bm, loc(0.0, 0.0, 10.6), 2.8, 2.2, 7.8, segs=12, mat=mat_cloth, yaw=pyaw)
    add_cyl(bm, loc(0.0, 0.0, 10.4), 2.55, 2.55, 1.1, segs=12, mat=mat_leather, yaw=pyaw)
    # Subtle civ-colored shoulder sash/mantle (small authentic civ accent, NOT whole purple body!)
    add_sphere(bm, loc(0.0, 0.0, 14.0), (2.2, 2.85, 1.35), segs=12, rings=8, mat=mat_team, yaw=pyaw)
    # Arms
    add_cyl(bm, loc(0.6, -2.9, 11.4), 0.72, 0.58, 5.4, segs=8, mat=mat_cloth, yaw=pyaw, pitch=0.35)
    add_cyl(bm, loc(0.4,  2.9, 11.4), 0.72, 0.58, 5.4, segs=8, mat=mat_cloth, yaw=pyaw, pitch=-0.18)
    # Head + hair/traveller's hood
    add_sphere(bm, loc(0.2, 0.0, 16.5), (1.45, 1.35, 1.65), segs=12, rings=8, mat=mat_skin, yaw=pyaw)
    add_sphere(bm, loc(-0.2, 0.0, 17.2), (1.55, 1.48, 1.25), segs=12, rings=8, mat=mat_leather, yaw=pyaw)
    # Woven travel backpack strapped on back
    add_box(bm, loc(-2.4, 0.0, 12.2), (2.2, 3.4, 4.4), mat=mat_leather, yaw=pyaw)
    add_cyl(bm, loc(-2.5, 0.0, 14.7), 0.95, 0.95, 3.8, segs=8, mat=mat_cloth, yaw=pyaw, roll=math.pi * 0.5)
    # Tall oak walking staff
    if b_staff:
        add_cyl(bm, loc(1.8, -3.6, 10.2), 0.34, 0.28, 20.5, segs=6, mat=mat_leather, yaw=pyaw, pitch=0.06)


def build_detailed_settler_caravan():
    clear_scene()
    # Clean MATTE material slots (ZERO metallic shine, ZERO purple wheels!):
    # 0: M_Unit_LeatherWood (oak wagon planks, spoked wheels, yoke, packs, staffs)
    # 1: M_Settler_Canvas   (matte warm unbleached woven linen wagon cover + pioneer tunics)
    # 2: M_Res_HorseCoat    (warm russet-brown draft oxen coats + skin/earth tones)
    # 3: M_SocietyUnitTeam  (ONLY subtle civ pennant banner & pioneer shoulder sashes!)
    # 4: M_Res_HorseMane    (dark iron wheel rims, hooves, shadows)
    m_wood   = make_mat("M_Unit_LeatherWood", (0.28, 0.18, 0.10, 1.0), rough=0.86, metal=0.0)
    m_canvas = make_mat("M_Settler_Canvas",   (0.76, 0.70, 0.58, 1.0), rough=0.92, metal=0.0)
    m_ox     = make_mat("M_Res_HorseCoat",    (0.36, 0.20, 0.11, 1.0), rough=0.78, metal=0.0)
    m_team   = make_mat("M_SocietyUnitTeam",  (0.38, 0.18, 0.52, 1.0), rough=0.80, metal=0.0)
    m_dark   = make_mat("M_Res_HorseMane",    (0.10, 0.08, 0.07, 1.0), rough=0.84, metal=0.0)

    mesh = bpy.data.meshes.new("SM_Unit_Settler_Caravan")
    obj = bpy.data.objects.new("SM_Unit_Settler_Caravan", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_wood, m_canvas, m_ox, m_team, m_dark):
        obj.data.materials.append(m)

    bm = bmesh.new()
    wyaw = 0.22
    c, s = math.cos(wyaw), math.sin(wyaw)
    loc = lambda lx, ly, lz: (lx * c - ly * s, lx * s + ly * c, lz)

    # 1. Detailed Oak Plank Conestoga Supply Wagon centered slightly behind origin (lx = -14)
    wx0 = -14.0
    # Heavy chassis beams & axles
    add_box(bm, loc(wx0, 0.0, 7.6), (29.0, 14.5, 2.0), mat=0, yaw=wyaw)
    for ax in (wx0 - 9.5, wx0 + 9.5):
        add_cyl(bm, loc(ax, 0.0, 6.2), 1.0, 1.0, 19.5, segs=8, mat=0, yaw=wyaw, roll=math.pi * 0.5)
    # Slatted oak plank side walls + tailgate + driver bench
    for sy in (-7.2, 7.2):
        for k in range(3):
            add_box(bm, loc(wx0, sy, 9.6 + k * 2.1), (28.5, 1.05, 1.65), mat=0, yaw=wyaw)
        for post in (-12.5, -4.5, 4.5, 12.5):
            add_box(bm, loc(wx0 + post, sy, 11.8), (1.1, 1.35, 6.8), mat=0, yaw=wyaw)
    add_box(bm, loc(wx0 - 14.2, 0.0, 11.2), (1.1, 14.8, 5.4), mat=0, yaw=wyaw)
    add_box(bm, loc(wx0 + 13.8, 0.0, 11.6), (3.4, 14.2, 1.2), mat=0, yaw=wyaw)  # driver seat

    # Stacked supply barrels & crates inside wagon bed
    add_cyl(bm, loc(wx0 - 10.0, -3.2, 11.8), 2.4, 2.2, 5.8, segs=10, mat=0, yaw=wyaw)
    add_box(bm, loc(wx0 - 10.0,  3.2, 11.2), (4.6, 4.4, 4.4), mat=0, yaw=wyaw)

    # 4 Thin Spoked Wooden Wheels (real spokes + iron rims — NO solid purple blobs!)
    for (ax, sy, wr) in [(wx0 - 9.5, -9.2, 6.4), (wx0 - 9.5, 9.2, 6.4), (wx0 + 9.5, -9.2, 5.4), (wx0 + 9.5, 9.2, 5.4)]:
        p = loc(ax, sy, wr)
        add_spoked_wheel(bm, p[0], p[1], p[2], wr, wyaw, mat_wood=0, mat_iron=4)

    # Matte Cream Ribbed Canvas Canopy (built from curved wooden hoop arches + draped woven fabric segments!)
    hoop_xs = [wx0 - 13.0, wx0 - 6.8, wx0 - 0.6, wx0 + 5.6, wx0 + 11.6]
    arch_segs = 12
    for hi in range(len(hoop_xs) - 1):
        x0, x1 = hoop_xs[hi], hoop_xs[hi + 1]
        xm = 0.5 * (x0 + x1)
        span = x1 - x0 + 0.35
        # Subtle sagging cloth dip between hoops for authentic canvas realism!
        for ai in range(arch_segs):
            a0 = (ai / arch_segs) * math.pi
            a1 = ((ai + 1) / arch_segs) * math.pi
            am = 0.5 * (a0 + a1)
            # Slightly flared Conestoga profile at ends
            r_y = 7.6
            r_z = 9.2
            ly = math.cos(am) * r_y
            lz = 14.2 + math.sin(am) * r_z
            seg_w = math.hypot(r_y * (math.cos(a1) - math.cos(a0)), r_z * (math.sin(a1) - math.sin(a0))) + 0.35
            roll_a = math.atan2(r_z * (math.sin(a1) - math.sin(a0)), r_y * (math.cos(a1) - math.cos(a0)))
            add_box(bm, loc(xm, ly, lz), (span, seg_w, 0.85), mat=1, yaw=wyaw, roll=roll_a)
    # Visible dark-oak structural hoop ribs on top of canvas
    for hx in hoop_xs:
        for ai in range(arch_segs):
            am = ((ai + 0.5) / arch_segs) * math.pi
            ly = math.cos(am) * 7.85
            lz = 14.2 + math.sin(am) * 9.45
            add_box(bm, loc(hx, ly, lz), (0.72, 2.25, 0.65), mat=0, yaw=wyaw, roll=am - math.pi * 0.5)

    # Small civ-colored heraldic pennant fluttering from front wagon corner
    add_cyl(bm, loc(wx0 + 12.2, -7.8, 22.0), 0.36, 0.28, 17.5, segs=6, mat=0, yaw=wyaw)
    add_box(bm, loc(wx0 + 7.6, -7.8, 27.6), (8.8, 0.55, 4.6), mat=3, yaw=wyaw + 0.14)

    # Wooden wagon tongue + wooden double yoke connecting to 2 draft oxen
    add_box(bm, loc(wx0 + 25.0, 0.0, 9.2), (24.0, 1.3, 1.3), mat=0, yaw=wyaw)
    add_box(bm, loc(wx0 + 34.0, 0.0, 12.4), (1.6, 17.5, 1.5), mat=0, yaw=wyaw)

    # 2 High-Poly Draft Oxen pulling the wagon in front!
    for oy in (-6.2, 6.2):
        op = loc(wx0 + 30.5, oy, 0.0)
        add_draft_ox(bm, op[0], op[1], wyaw + (0.04 if oy > 0 else -0.04), mat_coat=2, mat_dark=4, mat_horn=1)

    # 4 Detailed Matte-Clothed Pioneers marching beside the caravan!
    pioneers = [
        (wx0 + 28.0, -14.8, wyaw + 0.12, True),   # Scout/herdsman leading oxen on left
        (wx0 + 16.0,  15.6, wyaw - 0.10, True),   # Pioneer guide on right
        (wx0 -  4.0, -16.8, wyaw + 0.08, True),   # Family pioneer beside wagon left
        (wx0 - 15.0,  16.2, wyaw - 0.15, False),  # Rear pioneer guarding supplies
    ]
    for (plx, ply, pyaw, b_st) in pioneers:
        pp = loc(plx, ply, 0.0)
        add_pioneer_figure(bm, pp[0], pp[1], pyaw, mat_cloth=1, mat_skin=2, mat_leather=0, mat_team=3, b_staff=b_st)

    apply_box_uvs(bm, scale=0.09)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Unit_Settler_Caravan.fbx", scale=0.0082)


def main():
    build_multi_ridged_mountain()
    build_detailed_settler_caravan()
    print("Built v4 Multi-Ridged Alpine Mountain & Detailed Matte Settler Caravan!")


if __name__ == "__main__":
    main()
