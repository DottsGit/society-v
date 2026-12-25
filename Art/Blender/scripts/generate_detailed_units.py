"""
Society V - High-Detail Historical Miniature Unit Regiments (Blender 5.3)
Replaces smooth capsule pawns with anatomically proportioned multi-soldier
Civilization V regiments with distinct armor, shields, spears, bows, cloaks,
wooden settler wagons, and artisan workers.

Material Slot Convention (matched by SocietyHexMapActor & ue_polish_materials_and_units.py):
  Slot 0: MAT_ArmorBronze   (helmets, cuirasses, spear tips, shield rims)
  Slot 1: MAT_TeamCloth     (cloaks, tunics, shield face - dynamic Civ team color!)
  Slot 2: MAT_LeatherWood   (spear shafts, boots, leather belts, wagons, bows)
  Slot 3: MAT_Skin          (faces, forearms)
"""
import math
import os
import random
import bpy
import bmesh
from mathutils import Matrix, Vector

OUT_DIR = r"G:\Game Development\Projects\society-v\Art\Exports"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, color, rough=0.65, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*color, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def make_unit_materials():
    return [
        make_mat("MAT_ArmorBronze", (0.58, 0.48, 0.30), rough=0.36, metal=0.82),
        make_mat("MAT_TeamCloth",   (0.45, 0.14, 0.24), rough=0.78, metal=0.0),
        make_mat("MAT_LeatherWood", (0.26, 0.17, 0.10), rough=0.84, metal=0.0),
        make_mat("MAT_Skin",        (0.72, 0.54, 0.42), rough=0.72, metal=0.0),
    ]


def add_box(bm, center, size, mat_idx=0, yaw=0.0, pitch=0.0, roll=0.0):
    m_rot = Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    m_scale = Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    m_loc = Matrix.Translation(center)
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m_loc @ m_rot @ m_scale)
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = False


def add_cyl(bm, center, r1, r2, depth, segs=8, mat_idx=0, yaw=0.0, pitch=0.0, roll=0.0):
    m_rot = Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    m_loc = Matrix.Translation(center)
    res = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=segs,
        radius1=r1, radius2=r2, depth=depth, matrix=m_loc @ m_rot
    )
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = False


def add_soldier(bm, base_pos, yaw=0.0, role="warrior", rng=None):
    """Build a finely proportioned 22cm-tall historical miniature soldier (Civ V scale!)."""
    if rng is None:
        rng = random.Random(1)
    bx, by, bz = base_pos
    c, s = math.cos(yaw), math.sin(yaw)

    def local(lx, ly, lz):
        return (bx + lx * c - ly * s, by + lx * s + ly * c, bz + lz)

    stride = rng.uniform(-0.8, 0.8)

    # Legs & leather greaves/sandals
    add_cyl(bm, local(stride, -2.0, 3.6), 1.05, 0.90, 7.2, segs=7, mat_idx=2, yaw=yaw)
    add_cyl(bm, local(-stride, 2.0, 3.6), 1.05, 0.90, 7.2, segs=7, mat_idx=2, yaw=yaw)
    # Feet
    add_box(bm, local(stride + 0.8, -2.0, 0.7), (2.6, 1.5, 1.4), mat_idx=2, yaw=yaw)
    add_box(bm, local(-stride + 0.8, 2.0, 0.7), (2.6, 1.5, 1.4), mat_idx=2, yaw=yaw)

    # Pleated Tunic / Pteruges skirt (Team Cloth)
    add_cyl(bm, local(0.0, 0.0, 8.6), 3.1, 2.5, 4.4, segs=8, mat_idx=1, yaw=yaw)
    # Belt (Leather)
    add_cyl(bm, local(0.0, 0.0, 10.6), 2.65, 2.65, 1.0, segs=8, mat_idx=2, yaw=yaw)

    # Torso: Bronze/Iron Cuirass for military, cloth tunic for worker/settler
    torso_mat = 0 if role in ("warrior", "archer") else 1
    add_box(bm, local(0.0, 0.0, 13.6), (3.6, 5.4, 5.6), mat_idx=torso_mat, yaw=yaw)

    # Shoulder pauldrons & flowing back cloak (Team Cloth!)
    if role in ("warrior", "archer"):
        add_box(bm, local(0.0, -3.1, 15.6), (2.6, 1.7, 1.6), mat_idx=0, yaw=yaw)
        add_box(bm, local(0.0,  3.1, 15.6), (2.6, 1.7, 1.6), mat_idx=0, yaw=yaw)
        # Draped military cloak flowing slightly backward
        add_box(bm, local(-2.4, 0.0, 11.2), (1.1, 4.8, 9.5), mat_idx=1, yaw=yaw, pitch=0.14)
    else:
        # Pack / satchel on civilian back
        add_box(bm, local(-2.4, 0.0, 13.2), (2.2, 3.6, 4.0), mat_idx=2, yaw=yaw)

    # Arms (Skin forearms + upper sleeves)
    add_cyl(bm, local(1.2, -3.5, 13.0), 0.9, 0.8, 4.8, segs=6, mat_idx=3, yaw=yaw, pitch=-0.55)
    add_cyl(bm, local(1.6,  3.5, 13.2), 0.9, 0.8, 4.8, segs=6, mat_idx=3, yaw=yaw, pitch=-0.75)

    # Head (Skin)
    add_cyl(bm, local(0.2, 0.0, 18.2), 1.65, 1.55, 3.2, segs=8, mat_idx=3, yaw=yaw)

    if role == "warrior":
        # Sculpted Classical/Roman Galea Helmet + Horsehair Crest
        add_cyl(bm, local(0.1, 0.0, 19.6), 1.95, 1.35, 2.2, segs=8, mat_idx=0, yaw=yaw)
        add_box(bm, local(-0.2, 0.0, 21.4), (3.4, 0.85, 1.7), mat_idx=1, yaw=yaw)  # Team-colored crest!
        # Curved Scutum / Hoplite Shield on left arm (Team face + bronze rim & boss)
        add_box(bm, local(3.0, -3.6, 11.6), (0.8, 5.2, 8.6), mat_idx=1, yaw=yaw + 0.25)
        add_box(bm, local(3.3, -3.6, 11.6), (0.9, 5.5, 0.7), mat_idx=0, yaw=yaw + 0.25)  # top/mid trim
        add_cyl(bm, local(3.5, -3.6, 11.6), 1.1, 0.5, 0.9, segs=8, mat_idx=0, yaw=yaw + 0.25, pitch=math.pi / 2)
        # Long Oak Spear + Steel Leaf Blade in right hand
        spear_pitch = rng.uniform(-0.18, 0.12)
        add_cyl(bm, local(2.6, 3.8, 16.5), 0.38, 0.35, 26.0, segs=6, mat_idx=2, yaw=yaw, pitch=spear_pitch)
        add_cyl(bm, local(2.6 + math.sin(spear_pitch) * 14.2, 3.8, 16.5 + math.cos(spear_pitch) * 14.2),
                0.78, 0.06, 4.2, segs=6, mat_idx=0, yaw=yaw, pitch=spear_pitch)

    elif role == "archer":
        # Light bronze cap / hood
        add_cyl(bm, local(0.0, 0.0, 19.6), 1.85, 1.2, 1.9, segs=8, mat_idx=2, yaw=yaw)
        # Quiver of arrows on back
        add_cyl(bm, local(-2.2, 1.2, 14.5), 0.9, 0.75, 5.8, segs=6, mat_idx=2, yaw=yaw, pitch=-0.25)
        # Recurve Bow in front hand
        add_box(bm, local(4.2, -2.0, 14.2), (0.6, 0.7, 9.6), mat_idx=2, yaw=yaw, roll=0.12)
        add_box(bm, local(3.4, -2.0, 18.8), (2.2, 0.6, 0.7), mat_idx=2, yaw=yaw)
        add_box(bm, local(3.4, -2.0, 9.6),  (2.2, 0.6, 0.7), mat_idx=2, yaw=yaw)
        # Drawn arrow
        add_cyl(bm, local(4.0, 0.2, 14.2), 0.22, 0.22, 8.2, segs=5, mat_idx=0, yaw=yaw, pitch=math.pi / 2)

    elif role == "worker":
        # Wide woven straw/cloth hat
        add_cyl(bm, local(0.0, 0.0, 19.8), 3.1, 1.1, 1.4, segs=8, mat_idx=2, yaw=yaw)
        # Pickaxe / shovel tool over shoulder
        add_cyl(bm, local(2.0, 3.6, 15.0), 0.35, 0.35, 16.0, segs=6, mat_idx=2, yaw=yaw, pitch=-0.35)
        add_box(bm, local(-0.6, 3.6, 22.0), (5.2, 0.8, 1.2), mat_idx=0, yaw=yaw)

    elif role == "settler":
        # Hood / travel cap + walking staff
        add_cyl(bm, local(0.0, 0.0, 19.6), 1.9, 1.3, 1.8, segs=8, mat_idx=1, yaw=yaw)
        add_cyl(bm, local(2.5, 3.4, 12.5), 0.38, 0.35, 22.0, segs=6, mat_idx=2, yaw=yaw, pitch=0.1)


def add_covered_wagon(bm, center, yaw=0.0):
    bx, by, bz = center
    c, s = math.cos(yaw), math.sin(yaw)

    def local(lx, ly, lz):
        return (bx + lx * c - ly * s, by + lx * s + ly * c, bz + lz)

    # Wooden wagon bed
    add_box(bm, local(0.0, 0.0, 9.0), (24.0, 13.5, 4.2), mat_idx=2, yaw=yaw)
    # 4 Spoked wooden wheels with iron rims
    for wx in (-7.5, 7.5):
        for wy in (-7.6, 7.6):
            add_cyl(bm, local(wx, wy, 5.2), 5.2, 5.2, 1.4, segs=12, mat_idx=2, yaw=yaw, roll=math.pi / 2)
            add_cyl(bm, local(wx, wy, 5.2), 1.4, 1.4, 2.0, segs=8, mat_idx=0, yaw=yaw, roll=math.pi / 2)
    # Arched canvas canopy (Team Cloth + wooden ribs)
    add_cyl(bm, local(0.0, 0.0, 14.5), 7.0, 7.0, 22.0, segs=10, mat_idx=1, yaw=yaw, pitch=math.pi / 2)
    # Wooden yoke shaft
    add_box(bm, local(17.5, 0.0, 7.5), (12.0, 1.2, 1.0), mat_idx=2, yaw=yaw)
    # Two pack oxen pulling the wagon
    for oy in (-4.4, 4.4):
        add_box(bm, local(22.0, oy, 8.2), (10.5, 4.2, 5.2), mat_idx=2, yaw=yaw)
        add_box(bm, local(28.2, oy, 9.6), (3.4, 3.0, 3.2), mat_idx=2, yaw=yaw)
        for lx in (18.5, 25.2):
            for ly in (-1.3, 1.3):
                add_cyl(bm, local(lx, oy + ly, 3.0), 0.75, 0.65, 6.0, segs=6, mat_idx=2, yaw=yaw)


def export_unit(filename, build_fn):
    clear_scene()
    mats = make_unit_materials()
    mesh = bpy.data.meshes.new(filename)
    obj = bpy.data.objects.new(filename, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        obj.data.materials.append(m)

    bm = bmesh.new()
    build_fn(bm)
    bm.to_mesh(mesh)
    bm.free()

    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=0.016,
        apply_unit_scale=True,
        bake_space_transform=False,
        mesh_smooth_type='FACE',
    )
    print(f"Exported {out_path} ({len(mesh.polygons)} polys)")


def build_warrior_squad(bm):
    # Authentic Civ V 8-soldier staggered phalanx/legion formation!
    rng = random.Random(42)
    coords = [
        (-18, -12), (-18, 0), (-18, 12),
        (-2,  -15), (-2, -4), (-2,  8),
        (14,  -10), (14,  6),
    ]
    for (x, y) in coords:
        jx = x + rng.uniform(-2.0, 2.0)
        jy = y + rng.uniform(-2.0, 2.0)
        add_soldier(bm, (jx, jy, 0.0), yaw=rng.uniform(-0.18, 0.18), role="warrior", rng=rng)


def build_archer_squad(bm):
    rng = random.Random(77)
    coords = [
        (-16, -11), (-16, 2), (-16, 13),
        (0,   -13), (0,  -1), (0,  11),
        (15,  -7),  (15,  7),
    ]
    for (x, y) in coords:
        add_soldier(bm, (x + rng.uniform(-1.8, 1.8), y + rng.uniform(-1.8, 1.8), 0.0),
                    yaw=rng.uniform(-0.15, 0.15), role="archer", rng=rng)


def build_settler_caravan(bm):
    rng = random.Random(99)
    add_covered_wagon(bm, (-6.0, 0.0, 0.0), yaw=0.12)
    add_soldier(bm, (8.0, -14.0, 0.0), yaw=0.2, role="settler", rng=rng)
    add_soldier(bm, (-14.0, 14.0, 0.0), yaw=-0.1, role="settler", rng=rng)
    add_soldier(bm, (16.0, 12.0, 0.0), yaw=0.05, role="settler", rng=rng)


def build_worker_squad(bm):
    rng = random.Random(123)
    coords = [(-12, -10), (10, -8), (-8, 11), (12, 9)]
    for (x, y) in coords:
        add_soldier(bm, (x, y, 0.0), yaw=rng.uniform(-0.5, 0.5), role="worker", rng=rng)


def main():
    export_unit("SM_Unit_Warrior_Squad.fbx", build_warrior_squad)
    export_unit("SM_Unit_Archer_Squad.fbx", build_archer_squad)
    export_unit("SM_Unit_Settler_Caravan.fbx", build_settler_caravan)
    export_unit("SM_Unit_Worker_Squad.fbx", build_worker_squad)
    print("ALL HISTORICAL MINIATURE UNIT SQUADS EXPORTED!")


if __name__ == "__main__":
    main()
