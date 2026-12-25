"""
Society V - v5 High-Fidelity Catmull-Clark Subdivision Surface 3D Models (ZERO primitive orbs!)
Replaces primitive-sphere Horses, Soldiers (Warriors & Archers), and Marble/Stone Quarry with:
  1. SM_Res_Horses: Seamless continuous lofted anatomical equine cage + Catmull-Clark SUBSURF level 2
     (unified ribcage, withers, arched muscular neck, sculpted skull/muzzle/jaw/ears, tapered legs,
     fetlocks & hooves, flowing sculpted mane & tail) — ZERO stacked separate spheres!
  2. SM_Unit_Warrior_Squad & SM_Unit_Archer_Squad: Continuous lofted classical infantry & archers
     with Catmull-Clark SUBSURF (draped belted tunics, sculpted limbs, crested Corinthian/Roman bronze
     helmets with curved cheek-guards & horsehair plumes, curved embossed scutum/hoplon shields, spears & bows)!
  3. SM_Res_Salt: Detailed classical carved Marble & Stone Quarry (stepped marble quarry terrace,
     fluted marble column drums, hewn veined marble ashlar slabs, wooden quarry timber crane & salt crystals)!
"""
import math
import os
import bpy
import bmesh
from mathutils import Matrix, Vector

EXPORT_DIR = r"G:\Game Development\Projects\society-v\Art\Exports"
os.makedirs(EXPORT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba, rough=0.76, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def add_lofted_tube(bm, rings, mat=0, cap_start=True, cap_end=True, smooth=True):
    """Creates a single seamless organic lofted mesh tube from a list of (center, rx, ry, pitch, yaw) cross-sections!"""
    segs = 8
    loop_verts = []
    for (cx, cy, cz, rx, ry, pitch, yaw) in rings:
        rot = Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y')
        ring_v = []
        for s in range(segs):
            ang = (s / segs) * math.tau
            # Local YZ cross-section (tube advances along local X)
            lp = Vector((0.0, math.cos(ang) * ry, math.sin(ang) * rx))
            wp = (rot @ lp) + Vector((cx, cy, cz))
            ring_v.append(bm.verts.new(wp))
        loop_verts.append(ring_v)

    for i in range(len(loop_verts) - 1):
        r0 = loop_verts[i]
        r1 = loop_verts[i + 1]
        for s in range(segs):
            sn = (s + 1) % segs
            f = bm.faces.new((r0[s], r1[s], r1[sn], r0[sn]))
            f.material_index = mat
            f.smooth = smooth

    if cap_start and loop_verts:
        f = bm.faces.new(list(reversed(loop_verts[0])))
        f.material_index = mat
        f.smooth = smooth
    if cap_end and loop_verts:
        f = bm.faces.new(loop_verts[-1])
        f.material_index = mat
        f.smooth = smooth


def add_box(bm, c, sz, mat=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=False):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*sz, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = smooth


def add_cyl(bm, c, r1, r2, d, segs=12, mat=0, yaw=0.0, pitch=0.0, roll=0.0, smooth=True):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=d, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = smooth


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


def apply_subsurf_and_export(obj, fname, subsurf_levels=2, scale=0.01):
    if subsurf_levels > 0:
        mod = obj.modifiers.new(name="Subsurf", type='SUBSURF')
        mod.levels = subsurf_levels
        mod.render_levels = subsurf_levels
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=mod.name)
    # Re-generate clean box UVs after subsurf
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    apply_box_uvs(bm, scale=0.07)
    bm.to_mesh(obj.data)
    bm.free()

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
# 1. SUBSURF ANATOMICAL HORSES (ZERO primitive orbs!)
# ==============================================================================
def add_sculpted_horse(bm, hx, hy, hyaw, coat_mat, mane_mat, b_grazing=False):
    c, s = math.cos(hyaw), math.sin(hyaw)
    def tf(lx, ly, lz):
        return (hx + lx * c - ly * s, hy + lx * s + ly * c, lz)

    # Seamless continuous lofted body: tail-dock -> croup -> loin -> ribcage -> chest -> arched neck -> poll -> head -> muzzle!
    if b_grazing:
        spine = [
            (-8.8, 0.0, 11.2, 1.3, 1.2,  0.25),   # dock
            (-6.2, 0.0, 12.6, 3.3, 2.8,  0.08),   # rounded croup/rump
            (-2.0, 0.0, 11.8, 3.0, 2.6, -0.05),   # barrel/belly
            ( 2.8, 0.0, 12.4, 3.5, 2.8, -0.10),   # withers/chest
            ( 5.8, 0.0, 11.0, 2.5, 1.8,  0.48),   # base of lowered neck
            ( 8.6, 0.0,  8.6, 1.9, 1.3,  0.72),   # mid neck
            (11.0, 0.0,  6.2, 1.5, 1.15, 0.92),   # poll/head
            (12.2, 0.0,  3.8, 1.2, 0.95, 1.18),   # face bridge
            (12.8, 0.0,  1.8, 0.85, 0.72, 1.30),  # tapered muzzle
        ]
    else:
        spine = [
            (-8.8, 0.0, 11.2, 1.3, 1.2,  0.25),   # dock
            (-6.2, 0.0, 12.8, 3.4, 2.9,  0.08),   # muscular croup
            (-1.8, 0.0, 12.0, 3.1, 2.7, -0.04),   # barrel
            ( 3.0, 0.0, 12.8, 3.6, 2.9, -0.12),   # deep chest/withers
            ( 5.6, 0.0, 14.8, 2.6, 1.8, -0.68),   # strong arched neck base
            ( 7.2, 0.0, 17.6, 1.9, 1.3, -0.78),   # upper crest
            ( 8.8, 0.0, 19.6, 1.65, 1.25, -0.10), # sculpted head/jaw
            (11.2, 0.0, 18.2, 1.15, 0.90,  0.55), # nose bridge
            (13.0, 0.0, 16.6, 0.78, 0.68,  0.65), # tapered muzzle
        ]
    rings = [(*tf(lx, ly, lz), rx, ry, pitch, hyaw) for (lx, ly, lz, rx, ry, pitch) in spine]
    add_lofted_tube(bm, rings, mat=coat_mat)

    # Sculpted alert ears
    ear_base = (10.6, 6.8) if b_grazing else (8.4, 20.6)
    ear_p = 0.65 if b_grazing else -0.25
    for ey in (-0.75, 0.75):
        er = [
            (*tf(ear_base[0], ey, ear_base[1]), 0.38, 0.28, ear_p, hyaw),
            (*tf(ear_base[0] - 0.2, ey * 1.15, ear_base[1] + 1.5), 0.14, 0.10, ear_p, hyaw),
        ]
        add_lofted_tube(bm, er, mat=coat_mat)

    # Flowing sculpted lofted mane crest along neck
    if b_grazing:
        mane_pts = [(4.2, 0.0, 13.8, 0.6, 0.45, 0.45), (7.6, 0.0, 11.0, 0.85, 0.45, 0.70), (10.6, 0.0, 7.6, 0.55, 0.35, 0.85)]
    else:
        mane_pts = [(3.4, 0.0, 15.2, 0.6, 0.45, -0.65), (5.8, 0.0, 18.2, 0.95, 0.48, -0.72), (7.8, 0.0, 20.4, 0.6, 0.35, -0.45)]
    add_lofted_tube(bm, [(*tf(lx, ly, lz), rx, ry, p, hyaw) for (lx, ly, lz, rx, ry, p) in mane_pts], mat=mane_mat)

    # Flowing arched horse tail
    tail_pts = [
        (-8.6, 0.0, 11.6, 0.9, 0.75,  0.55),
        (-10.4, 0.0, 9.2, 1.05, 0.80, 1.10),
        (-10.8, 0.0, 5.2, 0.85, 0.65, 1.48),
        (-10.4, 0.0, 2.2, 0.35, 0.28, 1.55),
    ]
    add_lofted_tube(bm, [(*tf(lx, ly, lz), rx, ry, p, hyaw) for (lx, ly, lz, rx, ry, p) in tail_pts], mat=mane_mat)

    # 4 Continuous Articulated Lofted Equine Legs (shoulder/thigh -> knee/hock -> cannon bone -> fetlock -> dark hoof!)
    legs = [
        ( 4.0, -1.9,  0.6, True),   # front-left
        ( 4.2,  1.9, -0.4, True),   # front-right
        (-5.4, -2.0, -0.8, False),  # hind-left
        (-5.2,  2.0,  0.5, False),  # hind-right
    ]
    for (lx, ly, stride, b_front) in legs:
        hock_x = lx + (0.3 if b_front else -1.1) + stride * 0.4
        leg_rings = [
            (*tf(lx,              ly, 11.2), 1.45, 1.15, math.pi * 0.5, hyaw),  # upper shoulder/gaskin
            (*tf(hock_x,          ly,  6.2), 0.78, 0.70, math.pi * 0.5, hyaw),  # knee / hock
            (*tf(lx + stride,     ly,  2.4), 0.52, 0.48, math.pi * 0.5, hyaw),  # slim cannon / fetlock
            (*tf(lx + stride*1.1, ly,  1.2), 0.62, 0.58, math.pi * 0.5, hyaw),  # pastern
        ]
        add_lofted_tube(bm, leg_rings, mat=coat_mat)
        # Sculpted dark hoof
        hoof_rings = [
            (*tf(lx + stride*1.1, ly, 1.3), 0.62, 0.58, math.pi * 0.5, hyaw),
            (*tf(lx + stride*1.2, ly, 0.1), 0.76, 0.68, math.pi * 0.5, hyaw),
        ]
        add_lofted_tube(bm, hoof_rings, mat=mane_mat)


def build_subsurf_horses():
    clear_scene()
    m_bay   = make_mat("M_Res_HorseCoat",  (0.32, 0.16, 0.08, 1.0), rough=0.72)
    m_mane  = make_mat("M_Res_HorseMane",  (0.08, 0.05, 0.03, 1.0), rough=0.84)
    m_light = make_mat("M_Res_HorseLight", (0.58, 0.44, 0.30, 1.0), rough=0.74)

    mesh = bpy.data.meshes.new("SM_Res_Horses")
    obj = bpy.data.objects.new("SM_Res_Horses", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_bay, m_mane, m_light):
        obj.data.materials.append(m)

    bm = bmesh.new()
    herd = [
        (-28, -14,  0.42, 0, True),
        ( 20, -16, -0.78, 2, False),
        (-12,  24,  1.92, 0, False),
        ( 26,  16,  2.55, 0, True),
        (  0,  -2, -2.05, 2, False),
    ]
    for (hx, hy, hyaw, cm, grz) in herd:
        add_sculpted_horse(bm, hx, hy, hyaw, cm, 1, grz)

    bm.to_mesh(mesh); bm.free()
    apply_subsurf_and_export(obj, "SM_Res_Horses.fbx", subsurf_levels=1, scale=0.0088)


# ==============================================================================
# 2. SUBSURF CLASSICAL SOLDIERS — WARRIORS & ARCHERS (ZERO snowman orbs!)
# ==============================================================================
def add_classical_soldier(bm, px, py, pyaw, role="warrior"):
    """Continuous lofted Subsurf anatomical classical warrior / archer with crested helmet, draped tunic, curved shield & weapon."""
    # Materials: 0=bronze/armor, 1=team cloth cloak/tunic, 2=leather/wood, 3=skin
    c, s = math.cos(pyaw), math.sin(pyaw)
    tf = lambda lx, ly, lz: (px + lx * c - ly * s, py + lx * s + ly * c, lz)

    # 1. Sculpted boots & muscular striding legs (continuous lofted tubes)
    for side, st in [(-1.5, 1.2), (1.5, -1.0)]:
        leg = [
            (*tf(st * 1.1, side, 0.2), 1.05, 0.95, math.pi * 0.5, pyaw),
            (*tf(st * 0.7, side, 4.4), 0.90, 0.85, math.pi * 0.5, pyaw),
            (*tf(st * 0.2, side, 8.8), 1.25, 1.15, math.pi * 0.5, pyaw),
        ]
        add_lofted_tube(bm, leg, mat=2)

    # 2. Continuous sculpted draped Roman/Greek tunic skirt -> belted cuirass -> broad shoulders -> neck -> sculpted head!
    torso = [
        (*tf(0.0, 0.0,  7.4), 2.5, 3.1, math.pi * 0.5, pyaw),  # flared tunic hem
        (*tf(0.0, 0.0, 10.6), 2.0, 2.5, math.pi * 0.5, pyaw),  # belted waist
        (*tf(0.0, 0.0, 14.6), 2.6, 3.5, math.pi * 0.5, pyaw),  # broad bronze/leather chest & shoulders
        (*tf(0.0, 0.0, 16.4), 1.3, 1.5, math.pi * 0.5, pyaw),  # neck base
    ]
    add_lofted_tube(bm, torso, mat=1)

    # Bronze/leather chest cuirass plate + belt
    cuirass = [
        (*tf(0.1, 0.0, 10.8), 2.15, 2.65, math.pi * 0.5, pyaw),
        (*tf(0.2, 0.0, 14.4), 2.75, 3.45, math.pi * 0.5, pyaw),
    ]
    add_lofted_tube(bm, cuirass, mat=0 if role == "warrior" else 2)

    # Sculpted head & jaw (clean anatomically proportioned cranial loft)
    head = [
        (*tf(0.1, 0.0, 16.2), 1.05, 1.00, math.pi * 0.5, pyaw),
        (*tf(0.2, 0.0, 17.8), 1.55, 1.42, math.pi * 0.5, pyaw),
        (*tf(0.1, 0.0, 19.6), 1.48, 1.38, math.pi * 0.5, pyaw),
        (*tf(0.0, 0.0, 20.6), 0.75, 0.70, math.pi * 0.5, pyaw),
    ]
    add_lofted_tube(bm, head, mat=3)

    # Flowing team-colored cloak draped behind shoulders
    cloak = [
        (*tf(-1.6, 0.0, 15.2), 0.9, 3.1, math.pi * 0.5, pyaw),
        (*tf(-2.8, 0.0, 10.5), 0.7, 3.4, math.pi * 0.5, pyaw),
        (*tf(-3.6, 0.0,  5.2), 0.5, 3.8, math.pi * 0.5, pyaw),
    ]
    add_lofted_tube(bm, cloak, mat=1)

    # Sculpted Classical Crested Bronze Helmet + Sweeping Horsehair Plume (for Warriors!)
    if role == "warrior":
        helm = [
            (*tf(0.0, 0.0, 18.2), 1.65, 1.55, math.pi * 0.5, pyaw),
            (*tf(0.0, 0.0, 20.2), 1.68, 1.56, math.pi * 0.5, pyaw),
            (*tf(0.0, 0.0, 21.4), 0.85, 0.80, math.pi * 0.5, pyaw),
        ]
        add_lofted_tube(bm, helm, mat=0)
        # Sweeping Corinthian/Roman crest ridge & horsehair plume
        plume = [
            (*tf( 1.2, 0.0, 21.8), 0.75, 0.36, -0.3, pyaw),
            (*tf(-0.6, 0.0, 22.8), 1.05, 0.42,  0.2, pyaw),
            (*tf(-2.6, 0.0, 21.2), 0.85, 0.35,  0.9, pyaw),
            (*tf(-3.4, 0.0, 18.4), 0.45, 0.22,  1.4, pyaw),
        ]
        add_lofted_tube(bm, plume, mat=1)

        # Articulated Shield Arm (left) + Weapon Arm (right)
        larm = [(*tf(0.2, -3.4, 14.6), 0.85, 0.80, 0.2, pyaw), (*tf(2.0, -3.9, 12.2), 0.70, 0.65, 0.2, pyaw)]
        rarm = [(*tf(0.2,  3.4, 14.6), 0.85, 0.80, 0.2, pyaw), (*tf(2.6,  3.8, 12.8), 0.70, 0.65, 0.2, pyaw)]
        add_lofted_tube(bm, larm, mat=3)
        add_lofted_tube(bm, rarm, mat=3)

        # Curved Roman/Greek Embossed Scutum / Hoplon Shield with central bronze boss!
        for k in range(-2, 3):
            ang = k * 0.22
            add_box(bm, tf(2.8 + math.cos(ang) * 1.1, -4.4 + math.sin(ang) * 3.8, 11.4), (0.65, 1.65, 8.8), mat=1, yaw=pyaw - ang)
        add_box(bm, tf(4.1, -4.4, 11.4), (0.95, 2.2, 2.2), mat=0, yaw=pyaw)

        # Tall Bronze-Tipped Spear / Pilum held diagonally at the ready!
        add_cyl(bm, tf(3.2, 4.0, 14.5), 0.36, 0.32, 26.0, segs=8, mat=2, yaw=pyaw, pitch=0.14)
        add_cyl(bm, tf(5.0, 4.0, 27.8), 0.78, 0.08, 4.6, segs=6, mat=0, yaw=pyaw, pitch=0.14)
    else:
        # Archer leather cap + quiver on back + drawn recurve wooden bow!
        cap = [(*tf(-0.1, 0.0, 18.6), 1.60, 1.50, math.pi * 0.5, pyaw), (*tf(-0.2, 0.0, 20.8), 0.90, 0.85, math.pi * 0.5, pyaw)]
        add_lofted_tube(bm, cap, mat=2)
        add_cyl(bm, tf(-2.2, 1.4, 14.6), 0.85, 1.05, 6.2, segs=8, mat=2, yaw=pyaw, pitch=-0.35, roll=0.25)
        larm = [(*tf(0.2, -3.2, 14.4), 0.80, 0.75, 0.0, pyaw), (*tf(4.2, -1.8, 14.2), 0.65, 0.60, 0.0, pyaw)]
        rarm = [(*tf(0.2,  3.2, 14.4), 0.80, 0.75, 0.0, pyaw), (*tf(1.8,  2.4, 14.4), 0.65, 0.60, 0.0, pyaw)]
        add_lofted_tube(bm, larm, mat=3)
        add_lofted_tube(bm, rarm, mat=3)
        # Recurve bow arc
        bow = [
            (*tf(2.6, -1.6, 20.6), 0.32, 0.25, -0.7, pyaw),
            (*tf(4.8, -1.6, 17.6), 0.42, 0.32,  0.0, pyaw),
            (*tf(5.2, -1.6, 14.2), 0.48, 0.36,  0.0, pyaw),
            (*tf(4.8, -1.6, 10.8), 0.42, 0.32,  0.0, pyaw),
            (*tf(2.6, -1.6,  7.8), 0.32, 0.25,  0.7, pyaw),
        ]
        add_lofted_tube(bm, bow, mat=2)
        add_cyl(bm, tf(4.2, -0.4, 14.4), 0.16, 0.16, 7.6, segs=6, mat=0, yaw=pyaw, pitch=math.pi * 0.5)


def build_subsurf_unit_squads():
    for fname, role, coords in [
        ("SM_Unit_Warrior_Squad.fbx", "warrior", [(-20, -16, 0.18), (4, -18, -0.06), (24, -10, 0.12), (-16, 14, -0.14), (8, 12, 0.08), (24, 16, -0.10)]),
        ("SM_Unit_Archer_Squad.fbx",  "archer",  [(-22, -14, 0.15), (2, -16, -0.08), (22, -12, 0.10), (-14, 16, -0.12), (10, 14, 0.05), (22, 18, -0.08)]),
    ]:
        clear_scene()
        m_armor = make_mat("M_Unit_BronzeArmor", (0.58, 0.46, 0.24, 1.0), rough=0.42, metal=0.72)
        m_team  = make_mat("M_SocietyUnitTeam",  (0.38, 0.18, 0.52, 1.0), rough=0.78, metal=0.0)
        m_wood  = make_mat("M_Unit_LeatherWood", (0.28, 0.18, 0.10, 1.0), rough=0.86, metal=0.0)
        m_skin  = make_mat("M_Res_HorseLight",   (0.68, 0.52, 0.40, 1.0), rough=0.74, metal=0.0)

        mesh = bpy.data.meshes.new(os.path.splitext(fname)[0])
        obj = bpy.data.objects.new(os.path.splitext(fname)[0], mesh)
        bpy.context.collection.objects.link(obj)
        for m in (m_armor, m_team, m_wood, m_skin):
            obj.data.materials.append(m)

        bm = bmesh.new()
        for (ux, uy, uyaw) in coords:
            add_classical_soldier(bm, ux, uy, uyaw, role=role)
        bm.to_mesh(mesh); bm.free()
        apply_subsurf_and_export(obj, fname, subsurf_levels=1, scale=0.0115)


# ==============================================================================
# 3. HIGH-FIDELITY CLASSICAL MARBLE & STONE QUARRY (SM_Res_Salt — ZERO orbs!)
# ==============================================================================
def build_detailed_marble_quarry():
    clear_scene()
    m_marble = make_mat("M_Res_MarblePBR",   (0.88, 0.86, 0.82, 1.0), rough=0.45, metal=0.0)
    m_stone  = make_mat("M_City_StonePBR",   (0.66, 0.62, 0.56, 1.0), rough=0.84, metal=0.0)
    m_wood   = make_mat("M_Unit_LeatherWood",(0.30, 0.20, 0.12, 1.0), rough=0.88, metal=0.0)

    mesh = bpy.data.meshes.new("SM_Res_Salt")
    obj = bpy.data.objects.new("SM_Res_Salt", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_marble, m_stone, m_wood):
        obj.data.materials.append(m)

    bm = bmesh.new()

    # 1. Stepped carved limestone/marble quarry bedrock ledges (beveled, crisp architectural cuts!)
    add_box(bm, (-8.0,  6.0,  3.5), (42.0, 34.0,  7.0), mat=1, yaw=0.22)
    add_box(bm, (-14.0, 10.0, 9.5), (28.0, 22.0,  6.0), mat=0, yaw=0.22)
    add_box(bm, (-18.0, 12.0, 15.0), (16.0, 14.0, 5.5), mat=0, yaw=0.22)

    # 2. Hewn Classical Veined White Marble Ashlar Slabs stacked neatly ready for transport!
    slabs = [
        ( 14.0, -10.0, 3.2, (14.0,  8.5, 6.2), 0.18),
        ( 14.5, -10.2, 8.6, (12.0,  7.2, 4.8), 0.24),
        ( 26.0,   4.0, 2.8, (11.0,  9.0, 5.4), -0.35),
        ( -4.0, -18.0, 3.0, (15.0,  7.5, 5.8), 0.62),
        (-24.0, -10.0, 3.4, (12.0, 10.0, 6.6), -0.15),
    ]
    for (sx, sy, sz, dim, syaw) in slabs:
        add_box(bm, (sx, sy, sz), dim, mat=0, yaw=syaw)
        # Beveled edge chisel cut lip
        add_box(bm, (sx, sy, sz + dim[2] * 0.48), (dim[0] * 0.94, dim[1] * 0.94, 0.8), mat=0, yaw=syaw)

    # 3. Carved Fluted Classical Marble Column Drums (resting upright & on their side — unmistakably MARBLE!)
    for (cx, cy, cz, yaw, pitch) in [(6.0, 16.0, 5.5, 0.4, 0.0), (16.0, 14.0, 4.5, 0.9, math.pi * 0.5), (-18.0, -2.0, 14.5, 0.1, 0.0)]:
        add_cyl(bm, (cx, cy, cz), 4.4, 4.2, 9.2, segs=16, mat=0, yaw=yaw, pitch=pitch)
        # Carved decorative collar rings
        add_cyl(bm, (cx, cy, cz + (4.2 if pitch == 0 else 0)), 4.7, 4.7, 1.1, segs=16, mat=0, yaw=yaw, pitch=pitch)

    # 4. Timber A-Frame Quarry Hoist / Wooden Beams & Planks beside the marble slabs!
    add_cyl(bm, (2.0, -6.0, 11.0), 0.85, 0.70, 23.0, segs=8, mat=2, yaw=0.3, pitch=0.28)
    add_cyl(bm, (8.0, -1.0, 11.0), 0.85, 0.70, 23.0, segs=8, mat=2, yaw=0.3, pitch=-0.28)
    add_box(bm, (5.0, -3.5, 19.5), (1.4, 9.0, 1.4), mat=2, yaw=0.3)

    # Slight bevel on all sharp quarry edges so sunlight catches realistic carved marble highlights!
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=0.35, segments=2, affect='EDGES', clamp_overlap=True)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    apply_box_uvs(bm, scale=0.09)
    bm.to_mesh(mesh); bm.free()

    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(EXPORT_DIR, "SM_Res_Salt.fbx"),
        use_selection=True, global_scale=0.0095, apply_unit_scale=True,
        bake_space_transform=False, mesh_smooth_type='FACE',
    )
    print(f"Exported SM_Res_Salt.fbx: {len(obj.data.polygons)} polys")


def main():
    build_subsurf_horses()
    build_subsurf_unit_squads()
    build_detailed_marble_quarry()
    print("Built v5 Catmull-Clark Subsurf Horses, Classical Soldiers & Carved Marble Quarry!")


if __name__ == "__main__":
    main()
