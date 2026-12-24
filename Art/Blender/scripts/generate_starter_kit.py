"""Headless Blender 5.3 generator for Society V modernized Civ V starter assets."""

import math
from pathlib import Path
import sys
import bpy
import bmesh
from mathutils import Vector

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from common_hex import HEX_RADIUS_M, create_pointy_hex_prism, export_objects_glb, make_pbr_material, reset_scene

REPO_ROOT = SCRIPT_DIR.parent.parent.parent
MESH_ROOT = REPO_ROOT / "Content" / "Meshes"
SOURCE_BLEND = REPO_ROOT / "Art" / "Blender" / "source" / "SocietyV_StarterKit.blend"


def add_cylinder(name: str, location: tuple, radius1: float, radius2: float, depth: float, vertices: int = 12, mat=None):
    bpy.ops.mesh.primitive_cone_add(
        vertices=vertices,
        radius1=radius1,
        radius2=radius2,
        depth=depth,
        location=(location[0], location[1], location[2] + depth * 0.5),
    )
    obj = bpy.context.active_object
    obj.name = name
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_box(name: str, location: tuple, scale: tuple, mat=None):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(location[0], location[1], location[2] + scale[2] * 0.5))
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        obj.data.materials.append(mat)
    return obj


def build_terrain_assets() -> list:
    created = []
    mat_grass = make_pbr_material("M_Grassland", (0.21, 0.44, 0.15), roughness=0.82)
    mat_hill = make_pbr_material("M_Hill", (0.36, 0.42, 0.19), roughness=0.85)
    mat_rock = make_pbr_material("M_MountainRock", (0.30, 0.29, 0.28), roughness=0.90)
    mat_snow = make_pbr_material("M_MountainSnow", (0.88, 0.91, 0.94), roughness=0.60)
    mat_water = make_pbr_material("M_CoastalWater", (0.07, 0.30, 0.52), roughness=0.14)

    # 1. Flat hex
    flat = create_pointy_hex_prism("SM_Hex_Flat", HEX_RADIUS_M, 0.08, -0.30, 0.04, mat_grass)
    export_objects_glb([flat], MESH_ROOT / "Terrain" / "SM_Hex_Flat.glb")
    created.append(flat)

    # 2. Terraced Hill hex
    hill_base = create_pointy_hex_prism("SM_Hex_Hill_Base", HEX_RADIUS_M, 0.22, -0.30, 0.05, mat_hill)
    hill_cap = add_cylinder("SM_Hex_Hill_Mound", (0.0, 0.0, 0.20), 0.72, 0.36, 0.22, vertices=12, mat=mat_hill)
    export_objects_glb([hill_base, hill_cap], MESH_ROOT / "Terrain" / "SM_Hex_Hill.glb")
    created.extend([hill_base, hill_cap])

    # 3. High-poly Alpine Mountain hex (multi-ridge + snow summit)
    mtn_base = create_pointy_hex_prism("SM_Hex_Mountain_Base", HEX_RADIUS_M, 0.20, -0.30, 0.04, mat_rock)
    mtn_main = add_cylinder("SM_Hex_Mountain_Peak", (0.0, 0.0, 0.20), 0.76, 0.05, 0.95, vertices=9, mat=mat_rock)
    mtn_snow = add_cylinder("SM_Hex_Mountain_Snow", (0.0, 0.0, 0.80), 0.29, 0.03, 0.36, vertices=9, mat=mat_snow)
    mtn_side = add_cylinder("SM_Hex_Mountain_Spur", (0.34, -0.22, 0.18), 0.38, 0.04, 0.54, vertices=7, mat=mat_rock)
    export_objects_glb([mtn_base, mtn_main, mtn_snow, mtn_side], MESH_ROOT / "Terrain" / "SM_Hex_Mountain.glb")
    created.extend([mtn_base, mtn_main, mtn_snow, mtn_side])

    # 4. Water hex
    water = create_pointy_hex_prism("SM_Hex_Water", HEX_RADIUS_M, -0.08, -0.30, 0.01, mat_water)
    export_objects_glb([water], MESH_ROOT / "Terrain" / "SM_Hex_Water.glb")
    created.append(water)

    return created


def build_feature_assets() -> list:
    created = []
    mat_bark = make_pbr_material("M_Bark", (0.20, 0.13, 0.08), roughness=0.90)
    mat_pine = make_pbr_material("M_Pine", (0.09, 0.24, 0.09), roughness=0.78)

    forest_objs = []
    tree_spots = [
        (-0.34, -0.24, 1.05),
        (0.30, -0.26, 0.95),
        (0.02, 0.34, 1.15),
        (-0.36, 0.20, 0.85),
        (0.36, 0.18, 0.90),
    ]
    for idx, (tx, ty, sc) in enumerate(tree_spots):
        trunk = add_cylinder(f"Forest_Trunk_{idx}", (tx, ty, 0.0), 0.035 * sc, 0.02 * sc, 0.14 * sc, vertices=8, mat=mat_bark)
        tier1 = add_cylinder(f"Forest_Cone1_{idx}", (tx, ty, 0.10 * sc), 0.18 * sc, 0.05 * sc, 0.24 * sc, vertices=10, mat=mat_pine)
        tier2 = add_cylinder(f"Forest_Cone2_{idx}", (tx, ty, 0.26 * sc), 0.13 * sc, 0.01 * sc, 0.22 * sc, vertices=10, mat=mat_pine)
        forest_objs.extend([trunk, tier1, tier2])

    export_objects_glb(forest_objs, MESH_ROOT / "Features" / "SM_Feature_Forest.glb")
    created.extend(forest_objs)
    return created


def build_city_and_unit_assets() -> list:
    created = []
    mat_stone = make_pbr_material("M_CityStone", (0.72, 0.68, 0.60), roughness=0.80)
    mat_roof = make_pbr_material("M_TerracottaRoof", (0.58, 0.22, 0.14), roughness=0.68)
    mat_gold = make_pbr_material("M_CivGold", (0.85, 0.68, 0.20), roughness=0.30, metallic=0.85)
    mat_cloth = make_pbr_material("M_WagonCanvas", (0.88, 0.84, 0.74), roughness=0.85)
    mat_wood = make_pbr_material("M_DarkWood", (0.28, 0.18, 0.10), roughness=0.80)
    mat_steel = make_pbr_material("M_BronzeSteel", (0.64, 0.56, 0.42), roughness=0.32, metallic=0.80)

    # 1. Ancient City Keep + 4 Corner Towers + Citadel
    city_objs = [
        add_box("City_Plinth", (0.0, 0.0, 0.0), (0.82, 0.82, 0.16), mat_stone),
        add_box("City_Keep", (0.0, 0.0, 0.16), (0.42, 0.42, 0.34), mat_stone),
        add_cylinder("City_Roof", (0.0, 0.0, 0.50), 0.32, 0.02, 0.22, vertices=4, mat=mat_roof),
    ]
    for idx, (cx, cy) in enumerate([(-0.34, -0.34), (0.34, -0.34), (0.34, 0.34), (-0.34, 0.34)]):
        city_objs.append(add_cylinder(f"City_Tower_{idx}", (cx, cy, 0.0), 0.10, 0.09, 0.34, vertices=10, mat=mat_stone))
        city_objs.append(add_cylinder(f"City_TowerRoof_{idx}", (cx, cy, 0.34), 0.12, 0.01, 0.12, vertices=10, mat=mat_roof))
    export_objects_glb(city_objs, MESH_ROOT / "Cities" / "SM_City_Ancient.glb")
    created.extend(city_objs)

    # 2. Settler Covered Wagon Miniature
    settler_objs = [
        add_box("Settler_Base", (0.0, 0.0, 0.0), (0.34, 0.24, 0.06), mat_wood),
        add_box("Settler_Canopy", (0.0, 0.0, 0.06), (0.28, 0.20, 0.20), mat_cloth),
        add_cylinder("Settler_Banner", (0.14, 0.0, 0.06), 0.015, 0.015, 0.36, vertices=8, mat=mat_gold),
    ]
    export_objects_glb(settler_objs, MESH_ROOT / "Units" / "SM_Unit_Settler.glb")
    created.extend(settler_objs)

    # 3. Warrior Miniature (plinth + armored body + shield + spear)
    warrior_objs = [
        add_cylinder("Warrior_Plinth", (0.0, 0.0, 0.0), 0.20, 0.18, 0.06, vertices=16, mat=mat_stone),
        add_cylinder("Warrior_Body", (0.0, 0.0, 0.06), 0.10, 0.08, 0.26, vertices=12, mat=mat_steel),
        add_cylinder("Warrior_Helm", (0.0, 0.0, 0.32), 0.08, 0.06, 0.10, vertices=12, mat=mat_gold),
        add_box("Warrior_Shield", (0.11, 0.0, 0.10), (0.04, 0.16, 0.20), mat_gold),
        add_cylinder("Warrior_Spear", (-0.11, 0.0, 0.06), 0.014, 0.010, 0.50, vertices=8, mat=mat_wood),
    ]
    export_objects_glb(warrior_objs, MESH_ROOT / "Units" / "SM_Unit_Warrior.glb")
    created.extend(warrior_objs)

    # 4. Farm Improvement Miniature (terraced golden wheat rows + granary hut)
    farm_objs = [
        add_box("Farm_Plot1", (-0.20, 0.0, 0.0), (0.36, 0.64, 0.04), mat_gold),
        add_box("Farm_Plot2", (0.22, -0.10, 0.0), (0.34, 0.44, 0.04), mat_gold),
        add_box("Farm_Barn", (0.22, 0.26, 0.0), (0.20, 0.18, 0.16), mat_wood),
        add_cylinder("Farm_Roof", (0.22, 0.26, 0.16), 0.15, 0.01, 0.12, vertices=4, mat=mat_roof),
    ]
    export_objects_glb(farm_objs, MESH_ROOT / "Improvements" / "SM_Imp_Farm.glb")
    created.extend(farm_objs)

    return created


def main() -> None:
    reset_scene()
    all_groups = [
        (build_terrain_assets(), 0.0),
        (build_feature_assets(), 2.6),
        (build_city_and_unit_assets(), 5.2),
    ]

    # Spread out groups inside the saved master .blend for easy artist inspection
    for objs, x_offset in all_groups:
        for idx, obj in enumerate(objs):
            obj.location.x += x_offset + (idx % 3) * 0.1

    SOURCE_BLEND.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE_BLEND))
    print(f"Society V Blender 5.3 starter kit exported to {MESH_ROOT} and saved to {SOURCE_BLEND}")


if __name__ == "__main__":
    main()
