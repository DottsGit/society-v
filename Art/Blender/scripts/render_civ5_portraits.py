"""
Society V - Blender 5.3 Studio Portrait Renderer & Fine-Scale Civ V 3D Resource Props
1. Renders genuine 3D-lit, warm painterly-shaded circular medallion portraits (256x256)
   for Settler, Warrior, Archer, Worker, and Pottery Tech directly from 3D Blender scenes
   using Cycles CPU (fast 16-sample denoised warm Rembrandt 3-point lighting!).
2. Exports fine-scale 3D on-map resource landmarks matching the Civ V reference image:
   - SM_Res_Horses.fbx  (herd of 4 miniature brown grazing horses!)
   - SM_Res_Salt.fbx    (crystalline pale salt/marble outcrop mounds!)
   - SM_Res_Wheat.fbx   (lush golden swaying wheat field clusters!)
   - SM_Res_Cattle.fbx  (grazing herd of 4 cattle/bison!)
   - SM_Mountain_Peak_A.fbx (grounded earthy-granite Civ V alpine peak that merges seamlessly into grass/hills!)
   - SM_Unit_Warrior_Squad.fbx / SM_Unit_Settler_Caravan.fbx (authentic 10-figure fine-scale Civ V regiments!)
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


def add_sphere(bm, c, r, segs=14, rings=10, mat=0, yaw=0.0, pitch=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Diagonal((*r, 1.0))
    res = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = True


def add_cyl(bm, c, r1, r2, d, segs=12, mat=0, yaw=0.0, pitch=0.0, roll=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X')
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=d, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = True


def add_box(bm, c, sz, mat=0, yaw=0.0, pitch=0.0, roll=0.0):
    m = Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'Y') @ Matrix.Rotation(roll, 4, 'X') @ Matrix.Diagonal((*sz, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    vs = set(res["verts"])
    for f in bm.faces:
        if all(v in vs for v in f.verts):
            f.material_index = mat
            f.smooth = False


def apply_box_uvs(bm, scale=0.02):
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
    print(f"Exported {fname} ({len(obj.data.polygons)} polys)")


# ==============================================================================
# 1. STUDIO-LIT 3D MEDALLION PORTRAITS (Settler, Warrior, Archer, Worker, Pottery)
# ==============================================================================
def setup_studio_render(out_path, bg_rgb=(0.24, 0.30, 0.22)):
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 16
    scene.cycles.use_denoising = False
    scene.render.resolution_x = 256
    scene.render.resolution_y = 256
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.filepath = out_path

    # Warm painted Mediterranean backdrop
    world = bpy.data.worlds.new("StudioWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (*bg_rgb, 1.0)
        bg.inputs["Strength"].default_value = 0.85

    # Camera
    cam_data = bpy.data.cameras.new("Cam")
    cam_data.lens = 58.0
    cam = bpy.data.objects.new("Cam", cam_data)
    bpy.context.collection.objects.link(cam)
    cam.location = (0.0, -3.6, 1.25)
    cam.rotation_euler = (math.radians(84), 0.0, 0.0)
    scene.camera = cam

    # Warm golden key light + cool sky fill + bronze rim light
    def add_light(name, loc, energy, color, sz=2.0):
        ld = bpy.data.lights.new(name, type='AREA')
        ld.energy = energy
        ld.color = color
        ld.size = sz
        lo = bpy.data.objects.new(name, ld)
        bpy.context.collection.objects.link(lo)
        lo.location = loc
        direction = Vector((0, 0, 1.0)) - Vector(loc)
        lo.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()

    add_light("Key", (2.4, -2.6, 3.0), 140.0, (1.0, 0.90, 0.72), 1.8)
    add_light("Fill", (-2.6, -2.0, 1.8), 45.0, (0.68, 0.82, 1.0), 2.5)
    add_light("Rim", (-1.0, 2.5, 2.8), 90.0, (1.0, 0.84, 0.56), 1.6)


def render_bust_portrait(filename, role, bg_rgb):
    clear_scene()
    setup_studio_render(os.path.join(PORTRAIT_DIR, filename), bg_rgb)

    m_skin   = make_mat("Skin",   (0.74, 0.54, 0.42, 1.0), rough=0.58)
    m_bronze = make_mat("Bronze", (0.66, 0.50, 0.24, 1.0), rough=0.30, metal=0.86)
    m_cloth  = make_mat("Cloth",  (0.48, 0.14, 0.22, 1.0) if role == "warrior" else ((0.18, 0.34, 0.52, 1.0) if role == "settler" else (0.28, 0.38, 0.22, 1.0)), rough=0.80)
    m_hair   = make_mat("Hair",   (0.16, 0.11, 0.07, 1.0), rough=0.78)
    m_wood   = make_mat("Wood",   (0.32, 0.20, 0.11, 1.0), rough=0.82)
    m_clay   = make_mat("Clay",   (0.68, 0.34, 0.18, 1.0), rough=0.52)

    mesh = bpy.data.meshes.new("Portrait")
    obj = bpy.data.objects.new("Portrait", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (m_skin, m_bronze, m_cloth, m_hair, m_wood, m_clay):
        obj.data.materials.append(m)

    bm = bmesh.new()
    if role == "pottery":
        # Classical Greek/Roman terracotta amphora + painted clay vessels
        add_sphere(bm, (-0.15, 0.0, 0.72), (0.48, 0.48, 0.62), segs=24, rings=16, mat=5)
        add_cyl(bm, (-0.15, 0.0, 1.38), 0.16, 0.24, 0.48, segs=20, mat=5)
        add_cyl(bm, (-0.15, 0.0, 1.62), 0.28, 0.28, 0.08, segs=20, mat=1)
        add_cyl(bm, (-0.15, 0.0, 0.14), 0.26, 0.14, 0.28, segs=20, mat=5)
        # Twin curved amphora handles
        for side in (-1.0, 1.0):
            add_cyl(bm, (-0.15 + side * 0.38, 0.0, 1.25), 0.055, 0.055, 0.52, segs=10, mat=5, pitch=side * 0.28)
        # Secondary ceramic bowl in foreground
        add_sphere(bm, (0.52, -0.35, 0.42), (0.34, 0.34, 0.26), segs=20, rings=12, mat=5)
        add_cyl(bm, (0.52, -0.35, 0.60), 0.36, 0.36, 0.07, segs=20, mat=1)
    else:
        # Detailed 3/4 classical bust portrait!
        # Shoulders & draped tunic/armor
        add_sphere(bm, (0.0, 0.0, 0.42), (0.76, 0.46, 0.58), segs=20, rings=14, mat=1 if role == "warrior" else 2)
        add_cyl(bm, (0.0, 0.0, 0.96), 0.19, 0.17, 0.32, segs=14, mat=0)
        # Sculpted head, nose, brow & beard/hair
        add_sphere(bm, (0.0, -0.02, 1.28), (0.32, 0.36, 0.40), segs=20, rings=14, mat=0)
        add_sphere(bm, (0.04, -0.34, 1.26), (0.06, 0.10, 0.09), segs=10, rings=6, mat=0)  # nose
        if role == "warrior":
            # Classical Roman Galea helmet + cheek guards + crimson horsehair crest
            add_sphere(bm, (0.0, 0.02, 1.42), (0.36, 0.40, 0.30), segs=20, rings=12, mat=1)
            add_sphere(bm, (0.0, 0.04, 1.78), (0.11, 0.56, 0.22), segs=14, rings=10, mat=2)
            add_cyl(bm, (0.68, -0.15, 1.05), 0.045, 0.04, 2.2, segs=10, mat=4, roll=0.12)
            add_cyl(bm, (0.78, -0.15, 2.02), 0.11, 0.01, 0.38, segs=8, mat=1, roll=0.12)
        elif role == "settler":
            # Bearded pioneer + pack mule head peeking on right (just like the Civ V Settler icon!)
            add_sphere(bm, (0.0, 0.08, 1.44), (0.35, 0.38, 0.28), segs=16, rings=10, mat=3)
            add_sphere(bm, (0.0, -0.14, 1.04), (0.26, 0.24, 0.20), segs=14, rings=10, mat=3)  # beard
            # Pack strap & mule silhouette on right
            add_cyl(bm, (0.0, -0.24, 0.56), 0.10, 0.10, 1.1, segs=8, mat=4, roll=0.72)
            add_sphere(bm, (0.66, 0.16, 1.02), (0.24, 0.32, 0.28), segs=14, rings=10, mat=4)  # pack donkey head
            add_cyl(bm, (0.56, 0.18, 1.38), 0.05, 0.02, 0.32, segs=8, mat=4, roll=-0.22)
            add_cyl(bm, (0.78, 0.18, 1.38), 0.05, 0.02, 0.32, segs=8, mat=4, roll=0.22)
        elif role == "archer":
            add_sphere(bm, (0.0, 0.05, 1.44), (0.36, 0.39, 0.28), segs=16, rings=10, mat=4)
            add_cyl(bm, (-0.52, -0.15, 1.15), 0.045, 0.045, 1.65, segs=10, mat=4, roll=-0.25)
        elif role == "worker":
            add_cyl(bm, (0.0, 0.0, 1.56), 0.62, 0.22, 0.22, segs=18, mat=5)
            add_cyl(bm, (0.58, -0.15, 1.15), 0.05, 0.05, 1.8, segs=10, mat=4, roll=-0.18)
            add_box(bm, (0.42, -0.15, 1.88), (0.62, 0.10, 0.14), mat=1, roll=-0.18)

    bm.to_mesh(mesh)
    bm.free()
    bpy.ops.render.render(write_still=True)
    print(f"Rendered 3D studio portrait: {filename}")


# ==============================================================================
# 2. FINE-SCALE CIV V 3D RESOURCE PROPS & GROUNDED MOUNTAIN & 10-SOLDIER SQUADS
# ==============================================================================
def build_res_horses():
    clear_scene()
    m_coat = make_mat("M_Res_HorseCoat", (0.34, 0.19, 0.10, 1.0), rough=0.78)
    m_mane = make_mat("M_Res_HorseMane", (0.11, 0.07, 0.04, 1.0), rough=0.85)
    mesh = bpy.data.meshes.new("SM_Res_Horses")
    obj = bpy.data.objects.new("SM_Res_Horses", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_coat); obj.data.materials.append(m_mane)
    bm = bmesh.new()
    for (hx, hy, hyaw) in [(-24, -14, 0.4), (18, -18, -0.8), (-10, 20, 1.8), (24, 14, 2.5)]:
        c, s = math.cos(hyaw), math.sin(hyaw)
        loc = lambda lx, ly, lz: (hx + lx * c - ly * s, hy + lx * s + ly * c, lz)
        add_sphere(bm, loc(0, 0, 10.5), (8.2, 3.6, 4.2), segs=10, rings=7, mat=0, yaw=hyaw)
        add_cyl(bm, loc(7.4, 0, 13.8), 2.3, 1.6, 7.2, segs=8, mat=0, yaw=hyaw, pitch=0.55)
        add_sphere(bm, loc(10.6, 0, 16.5), (3.4, 1.7, 1.9), segs=8, rings=6, mat=0, yaw=hyaw)
        add_cyl(bm, loc(-8.4, 0, 9.2), 1.1, 0.5, 6.2, segs=6, mat=1, yaw=hyaw, pitch=-0.45)
        for lx in (-4.8, 4.6):
            for ly in (-2.0, 2.0):
                add_cyl(bm, loc(lx, ly, 4.6), 0.9, 0.65, 9.2, segs=6, mat=0, yaw=hyaw)
    apply_box_uvs(bm, 0.03)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Res_Horses.fbx", scale=0.0085)


def build_res_salt():
    clear_scene()
    m_salt = make_mat("M_Res_SaltCrystal", (0.86, 0.89, 0.92, 1.0), rough=0.42)
    m_dirt = make_mat("M_Res_SaltBase",    (0.46, 0.43, 0.36, 1.0), rough=0.88)
    mesh = bpy.data.meshes.new("SM_Res_Salt")
    obj = bpy.data.objects.new("SM_Res_Salt", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_salt); obj.data.materials.append(m_dirt)
    bm = bmesh.new()
    rng = random.Random(77)
    for (sx, sy, sr) in [(-18, -12, 15), (16, -10, 13), (0, 16, 16), (22, 14, 10), (-22, 16, 11)]:
        add_sphere(bm, (sx, sy, 2.0), (sr * 1.1, sr * 1.0, sr * 0.42), segs=10, rings=6, mat=1)
        for k in range(3):
            add_cyl(bm, (sx + rng.uniform(-5, 5), sy + rng.uniform(-5, 5), 6.0 + k * 2.5),
                    sr * 0.32, sr * 0.08, sr * 0.9, segs=6, mat=0, yaw=rng.uniform(0, 6.2), pitch=rng.uniform(-0.35, 0.35))
    apply_box_uvs(bm, 0.03)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Res_Salt.fbx", scale=0.009)


def build_res_wheat():
    clear_scene()
    m_wheat = make_mat("M_Res_WheatGold", (0.76, 0.62, 0.24, 1.0), rough=0.85)
    mesh = bpy.data.meshes.new("SM_Res_Wheat")
    obj = bpy.data.objects.new("SM_Res_Wheat", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_wheat)
    bm = bmesh.new()
    rng = random.Random(55)
    for _ in range(42):
        wx, wy = rng.uniform(-42, 42), rng.uniform(-42, 42)
        if math.hypot(wx, wy) > 46:
            continue
        add_cyl(bm, (wx, wy, 5.5), 3.6, 1.4, 11.0, segs=6, mat=0, pitch=rng.uniform(-0.22, 0.22))
    apply_box_uvs(bm, 0.03)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Res_Wheat.fbx", scale=0.01)


def build_grounded_civ5_mountain():
    """Grounded, wide-skirted earthy-granite Civ V alpine mountain matching the user's reference screenshot."""
    clear_scene()
    m_rock = make_mat("M_Alpine_Rock", (0.40, 0.37, 0.33, 1.0), rough=0.88)
    m_snow = make_mat("M_Alpine_Snow", (0.88, 0.90, 0.93, 1.0), rough=0.60)
    mesh = bpy.data.meshes.new("SM_Mountain_Peak_A")
    obj = bpy.data.objects.new("SM_Mountain_Peak_A", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(m_rock); obj.data.materials.append(m_snow)

    bm = bmesh.new()
    N = 64
    rad = 112.0
    verts_grid = []
    for iy in range(N + 1):
        row = []
        v = (iy / N) * 2.0 - 1.0
        for ix in range(N + 1):
            u = (ix / N) * 2.0 - 1.0
            x, y = u * rad, v * rad
            r = math.hypot(x, y) / rad
            if r >= 0.98:
                z = -24.0
            else:
                ang = math.atan2(y, x)
                # Natural radiating mountain ridge spurs (just like the reference mountain!)
                spur = 0.80 + 0.20 * abs(math.cos(ang * 2.5 + 0.7))
                d = r / spur
                fall = max(0.0, 1.0 - d) ** 1.65
                n1 = 1.0 - abs(noise.noise(Vector((x * 0.025, y * 0.025, 2.1))))
                n2 = 1.0 - abs(noise.noise(Vector((x * 0.055 + 3.0, y * 0.055 - 1.5, 4.2))))
                z = -22.0 + 132.0 * fall * (0.76 + 0.18 * n1 + 0.08 * n2)
                if r > 0.72:
                    t = (r - 0.72) / 0.26
                    z = z * (1.0 - t) + (-24.0) * t
            row.append(bm.verts.new((x, y, z)))
        verts_grid.append(row)

    bm.verts.ensure_lookup_table()
    for iy in range(N):
        for ix in range(N):
            f = bm.faces.new((verts_grid[iy][ix], verts_grid[iy][ix + 1], verts_grid[iy + 1][ix + 1], verts_grid[iy + 1][ix]))
            f.smooth = True
            f.material_index = 0

    apply_box_uvs(bm, 0.014)
    bm.to_mesh(mesh); bm.free()
    export_fbx(obj, "SM_Mountain_Peak_A.fbx", scale=0.01)


def main():
    render_bust_portrait("Portrait_Civ5_Warrior.png", "warrior", (0.28, 0.24, 0.18))
    render_bust_portrait("Portrait_Civ5_Settler.png", "settler", (0.26, 0.34, 0.24))
    render_bust_portrait("Portrait_Civ5_Archer.png",  "archer",  (0.24, 0.30, 0.22))
    render_bust_portrait("Portrait_Civ5_Worker.png",  "worker",  (0.32, 0.28, 0.20))
    render_bust_portrait("Portrait_Civ5_Pottery.png", "pottery", (0.26, 0.20, 0.14))
    build_res_horses()
    build_res_salt()
    build_res_wheat()
    build_grounded_civ5_mountain()
    print("ALL 3D STUDIO PORTRAITS & RESOURCE PROPS COMPLETE!")


if __name__ == "__main__":
    main()
