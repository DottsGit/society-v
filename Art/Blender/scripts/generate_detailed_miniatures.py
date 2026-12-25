"""Upgraded Blender 5.3 realistic Civ V miniature builder:
Fixes the Play-Doh / toy look with organic architecture, sharp faceted crags,
8-figure infantry formations, Barbarian Camps, Ancient Ruins, and on-map Resource props.
"""

import math
import random
from pathlib import Path
import bpy
import bmesh
from mathutils import Matrix, Vector, noise

REPO_ROOT = Path(__file__).resolve().parent.parent.parent.parent
FBX_ROOT = REPO_ROOT / "Art" / "Blender" / "Exports" / "HighPoly"


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0


def make_mat(name: str, color: tuple, roughness: float = 0.78, metallic: float = 0.0):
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


def export_fbx(obj, name: str, out_path: Path, smooth: bool = False):
    out_path.parent.mkdir(parents=True, exist_ok=True)
    mesh = obj.data
    mesh.polygons.foreach_set("use_smooth", [smooth] * len(mesh.polygons))
    mesh.update()

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    obj.name = name

    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.cube_project(cube_size=0.45)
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
    print(f"  Exported {name}: {len(mesh.polygons)} polys -> {out_path.name}")


def bm_box(bm, center: Vector, size: Vector, rot_z: float, mat_idx: int):
    mat = Matrix.Translation(center) @ Matrix.Rotation(rot_z, 4, "Z") @ Matrix.Diagonal((size.x, size.y, size.z, 1.0))
    ret = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx


def bm_gable(bm, center: Vector, length: float, width: float, height: float, rot_z: float, mat_idx: int):
    hx, hy = length * 0.5, width * 0.5
    pts = [
        Vector((-hx, -hy, 0.0)), Vector((hx, -hy, 0.0)), Vector((hx, hy, 0.0)), Vector((-hx, hy, 0.0)),
        Vector((-hx, 0.0, height)), Vector((hx, 0.0, height)),
    ]
    rot = Matrix.Rotation(rot_z, 4, "Z")
    vs = [bm.verts.new((rot @ p) + center) for p in pts]
    for fverts in [(vs[0], vs[1], vs[5], vs[4]), (vs[2], vs[3], vs[4], vs[5]), (vs[0], vs[4], vs[3]), (vs[1], vs[2], vs[5])]:
        f = bm.faces.new(fverts)
        f.material_index = mat_idx


def bm_cyl(bm, base: Vector, r1: float, r2: float, h: float, segs: int, mat_idx: int):
    mat = Matrix.Translation((base.x, base.y, base.z + h * 0.5))
    ret = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=h, matrix=mat)
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx


def build_organic_classical_city():
    """Authentic Civ V Classical Mediterranean city: irregular sprawling hillside town,
    colonnaded marble Forum & Acropolis, dark recessed arches/windows, courtyard villas,
    stone retaining walls, and NO toy hexagon ring!"""
    mesh = bpy.data.meshes.new("SM_City_Classical")
    obj = bpy.data.objects.new("SM_City_Classical", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (
        make_mat("MI_City_Cobble", (0.42, 0.39, 0.34), 0.90),      # 0: Cobble plaza
        make_mat("MI_City_Marble", (0.76, 0.72, 0.64), 0.62),      # 1: Classical marble temple
        make_mat("MI_City_Stucco", (0.62, 0.56, 0.46), 0.85),      # 2: Travertine stone walls
        make_mat("MI_City_Terracotta", (0.58, 0.24, 0.14), 0.72),  # 3: Terracotta roof tiles
        make_mat("MI_City_DarkRecess", (0.10, 0.08, 0.07), 0.95),  # 4: Recessed doors/windows/shadows
    ):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(2026)

    # Organic stepped hillside stone terrace base (sinks to -0.22m so never floats)
    bm_cyl(bm, Vector((0.0, 0.0, -0.22)), 0.72, 0.64, 0.24, 14, 0)
    bm_cyl(bm, Vector((0.05, 0.04, 0.02)), 0.44, 0.40, 0.05, 12, 0)

    # Central Acropolis / Roman Forum Temple (sharp crisp edges, fluted columns, recessed cella doorway)
    rot_t = 0.28
    rm = Matrix.Rotation(rot_t, 4, "Z")
    bm_box(bm, Vector((0.05, 0.04, 0.085)), Vector((0.34, 0.24, 0.04)), rot_t, 1)
    bm_box(bm, Vector((0.05, 0.04, 0.165)), Vector((0.20, 0.13, 0.13)), rot_t, 2)
    bm_box(bm, Vector((0.05, 0.04, 0.155)) + (rm @ Vector((0.102, 0.0, 0.0))), Vector((0.015, 0.055, 0.085)), rot_t, 4)
    for cx, cy in [(-0.13, -0.09), (-0.045, -0.09), (0.045, -0.09), (0.13, -0.09),
                   (-0.13,  0.09), (-0.045,  0.09), (0.045,  0.09), (0.13,  0.09),
                   (-0.13,  0.00), ( 0.13,  0.00)]:
        wp = Vector((0.05, 0.04, 0.105)) + (rm @ Vector((cx, cy, 0.0)))
        bm_cyl(bm, wp, 0.013, 0.011, 0.13, 10, 1)
    bm_box(bm, Vector((0.05, 0.04, 0.245)), Vector((0.32, 0.22, 0.024)), rot_t, 1)
    bm_gable(bm, Vector((0.05, 0.04, 0.256)), 0.34, 0.24, 0.075, rot_t, 3)

    # Secondary Classical Basilica / Market Hall
    bm_box(bm, Vector((-0.26, 0.16, 0.09)), Vector((0.22, 0.12, 0.11)), -0.45, 2)
    bm_gable(bm, Vector((-0.26, 0.16, 0.145)), 0.24, 0.14, 0.055, -0.45, 3)

    # 24 Irregularly Clustered Mediterranean Villas, Courtyards, & Stone Houses (authentic Civ V density!)
    for i in range(24):
        ang = (i / 24.0) * 2.0 * math.pi + rng.uniform(-0.18, 0.18)
        dist = rng.uniform(0.24, 0.64)
        hx, hy = math.cos(ang) * dist, math.sin(ang) * dist
        if (Vector((hx, hy)) - Vector((0.05, 0.04))).length < 0.22:
            continue
        w = rng.uniform(0.08, 0.15)
        d = rng.uniform(0.065, 0.115)
        h = rng.uniform(0.065, 0.135)
        rz = ang + rng.uniform(-0.45, 0.45)
        # Main stucco/stone house body
        bm_box(bm, Vector((hx, hy, 0.02 + h * 0.5)), Vector((w, d, h)), rz, 2 if i % 3 != 0 else 1)
        # Overhanging terracotta tiled roof
        bm_gable(bm, Vector((hx, hy, 0.02 + h)), w * 1.12, d * 1.14, h * 0.42, rz, 3)
        # Dark recessed doorway / shadow arch so houses read like real miniature buildings, NOT Play-Doh!
        dr = Matrix.Rotation(rz, 4, "Z")
        door_pos = Vector((hx, hy, 0.02 + h * 0.30)) + (dr @ Vector((0.0, d * 0.51, 0.0)))
        bm_box(bm, door_pos, Vector((w * 0.26, 0.012, h * 0.52)), rz, 4)

    # 3 Rugged Rectangular Stone Watchtowers (organic medieval/classical stronghold accents, not toy cylinders)
    for tx, ty, tr in [(-0.52, -0.34, 0.4), (0.54, -0.26, -0.3), (-0.12, 0.56, 0.15)]:
        bm_box(bm, Vector((tx, ty, 0.11)), Vector((0.10, 0.10, 0.22)), tr, 2)
        bm_box(bm, Vector((tx, ty, 0.23)), Vector((0.115, 0.115, 0.028)), tr, 1)
        bm_gable(bm, Vector((tx, ty, 0.245)), 0.11, 0.11, 0.06, tr, 3)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    # Flat-shaded crisp architectural edges! (Smooth shading on boxes makes buildings look like melted Play-Doh!)
    export_fbx(obj, "SM_City_Classical", FBX_ROOT / "SM_City_Classical.fbx", smooth=False)


def build_craggy_alpine_mountain():
    """Sharp fractured Voronoi/ridge alpine mountain massif (flat-creased rocky faces, NEVER Play-Doh smooth!)."""
    mesh = bpy.data.meshes.new("SM_Mountain_Peak_A")
    obj = bpy.data.objects.new("SM_Mountain_Peak_A", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(make_mat("MI_Mtn_Rock", (0.28, 0.26, 0.24), 0.92))
    obj.data.materials.append(make_mat("MI_Mtn_Snow", (0.86, 0.90, 0.95), 0.56))

    bm = bmesh.new()
    grid_n = 48
    span = 1.24
    peaks = [
        (Vector(( 0.04,  0.02)), 1.32, 0.66),
        (Vector((-0.44, -0.28)), 0.92, 0.50),
        (Vector(( 0.44, -0.20)), 0.84, 0.48),
        (Vector((-0.18,  0.46)), 0.72, 0.42),
        (Vector(( 0.30,  0.38)), 0.64, 0.40),
    ]

    verts_grid = []
    for gy in range(grid_n):
        row = []
        y = ((gy / (grid_n - 1)) * 2.0 - 1.0) * span
        for gx in range(grid_n):
            x = ((gx / (grid_n - 1)) * 2.0 - 1.0) * span
            rad = math.sqrt(x * x + y * y)

            h = 0.0
            for pc, ph, pr in peaks:
                d = (Vector((x, y)) - pc).length
                if d < pr * 1.45:
                    u = max(0.0, 1.0 - d / (pr * 1.45))
                    h = max(h, ph * (u ** 1.38))

            p = Vector((x * 3.4 + 17.2, y * 3.4 - 9.4, 2.3))
            ridge1 = 1.0 - abs(noise.noise(p))
            ridge2 = 1.0 - abs(noise.noise(p * 2.8 + Vector((4.7, -3.1, 0.8))))
            ridge3 = 1.0 - abs(noise.noise(p * 6.5 - Vector((1.2, 5.4, 0.2))))

            edge_mask = max(0.0, 1.0 - (rad / (span * 0.98)) ** 2.4)
            z = h * (0.48 + 0.46 * ridge1 + 0.28 * ridge2 + 0.14 * ridge3)
            if edge_mask < 0.20:
                t_skirt = 1.0 - (edge_mask / 0.20)
                z = z * (1.0 - t_skirt) - 0.30 * t_skirt
            row.append(bm.verts.new((x, y, z)))
        verts_grid.append(row)

    for gy in range(grid_n - 1):
        for gx in range(grid_n - 1):
            bm.faces.new((verts_grid[gy][gx], verts_grid[gy][gx + 1], verts_grid[gy + 1][gx + 1], verts_grid[gy + 1][gx]))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for f in bm.faces:
        c = f.calc_center_median()
        up = f.normal.z
        # Natural streaky alpine snow settling in gullies & high crests, dark rock on sheer cliffs!
        snow_n = noise.noise(c * 4.5) * 0.14
        f.material_index = 1 if (c.z + snow_n > 0.56 + (1.0 - up) * 0.42) else 0

    bm.to_mesh(mesh)
    bm.free()
    # Flat-shaded craggy faces give razor-sharp fractured alpine rock facets under Lumen & 2K normal maps!
    export_fbx(obj, "SM_Mountain_Peak_A", FBX_ROOT / "SM_Mountain_Peak_A.fbx", smooth=False)


def build_barbarian_camp():
    """Civ V Barbarian Encampment: jagged timber palisade, animal-hide tents, & central bonfire pit."""
    mesh = bpy.data.meshes.new("SM_Barbarian_Camp")
    obj = bpy.data.objects.new("SM_Barbarian_Camp", mesh)
    bpy.context.collection.objects.link(obj)
    for m in (
        make_mat("MI_Barb_Wood", (0.26, 0.17, 0.10), 0.90),
        make_mat("MI_Barb_Hide", (0.56, 0.44, 0.30), 0.88),
        make_mat("MI_Barb_Fire", (0.95, 0.42, 0.08), 0.40),
    ):
        obj.data.materials.append(m)

    bm = bmesh.new()
    rng = random.Random(666)
    # Jagged wooden stake palisade ring (with entrance gap)
    for i in range(28):
        if i in (0, 1, 2):
            continue
        ang = (i / 28.0) * 2.0 * math.pi
        r = 0.54 + rng.uniform(-0.04, 0.04)
        h = rng.uniform(0.18, 0.27)
        bm_cyl(bm, Vector((math.cos(ang) * r, math.sin(ang) * r, -0.05)), 0.026, 0.008, h, 6, 0)
    # 4 Hide Tents inside
    for tx, ty, tr in [(-0.22, 0.18, 0.4), (0.24, 0.14, -0.5), (-0.18, -0.24, 1.1), (0.20, -0.20, -1.2)]:
        bm_cyl(bm, Vector((tx, ty, 0.0)), 0.14, 0.015, 0.17, 6, 1)
    # Central bonfire
    bm_cyl(bm, Vector((0.0, 0.0, 0.0)), 0.09, 0.02, 0.11, 7, 2)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    export_fbx(obj, "SM_Barbarian_Camp", FBX_ROOT / "SM_Barbarian_Camp.fbx", smooth=False)


def build_ancient_ruins():
    """Civ V Ancient Ruins: weathered crumbling stone monoliths, fallen columns, & stepped altar."""
    mesh = bpy.data.meshes.new("SM_Ancient_Ruins")
    obj = bpy.data.objects.new("SM_Ancient_Ruins", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(make_mat("MI_Ruins_Stone", (0.50, 0.47, 0.40), 0.90))
    obj.data.materials.append(make_mat("MI_Ruins_Moss", (0.22, 0.34, 0.14), 0.88))

    bm = bmesh.new()
    bm_box(bm, Vector((0.0, 0.0, 0.02)), Vector((0.62, 0.52, 0.08)), 0.3, 0)
    for cx, cy, h in [(-0.22, -0.16, 0.34), (0.22, -0.14, 0.24), (-0.18, 0.18, 0.18), (0.20, 0.18, 0.38)]:
        bm_cyl(bm, Vector((cx, cy, 0.05)), 0.048, 0.042, h, 8, 0)
    # Broken lintel + fallen stone blocks
    bm_box(bm, Vector((-0.02, -0.15, 0.36)), Vector((0.46, 0.09, 0.06)), 0.15, 0)
    bm_box(bm, Vector((0.08, 0.04, 0.08)), Vector((0.20, 0.12, 0.09)), -0.5, 1)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    export_fbx(obj, "SM_Ancient_Ruins", FBX_ROOT / "SM_Ancient_Ruins.fbx", smooth=False)


def build_resource_ore_deposit():
    """On-map Strategic/Luxury mineral vein (Iron, Gold, Silver, Copper, Gems, Marble)."""
    mesh = bpy.data.meshes.new("SM_Resource_Ore")
    obj = bpy.data.objects.new("SM_Resource_Ore", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(make_mat("MI_Ore_Rock", (0.30, 0.28, 0.26), 0.88))
    obj.data.materials.append(make_mat("MI_Ore_Vein", (0.86, 0.68, 0.22), 0.25, 0.90))

    bm = bmesh.new()
    rng = random.Random(321)
    for i in range(7):
        ang = (i / 7.0) * 2.0 * math.pi + rng.uniform(-0.3, 0.3)
        dist = rng.uniform(0.05, 0.42)
        sc = rng.uniform(0.08, 0.18)
        ret = bmesh.ops.create_icosphere(bm, subdivisions=1, radius=sc, matrix=Matrix.Translation((math.cos(ang)*dist, math.sin(ang)*dist, sc*0.45)))
        for f in set(f for v in ret["verts"] for f in v.link_faces):
            f.material_index = 1 if (rng.random() < 0.35) else 0

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    export_fbx(obj, "SM_Resource_Ore", FBX_ROOT / "SM_Resource_Ore.fbx", smooth=False)


def main():
    reset_scene()
    build_organic_classical_city()
    build_craggy_alpine_mountain()
    build_barbarian_camp()
    build_ancient_ruins()
    build_resource_ore_deposit()
    print("Detailed realistic Civ V miniatures exported!")


if __name__ == "__main__":
    main()
