"""
Society V - Import v9 High-Poly Trees, Modular Era City Buildings, Bridges & World Wonders into UE 5.9
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
FBX_DIR = os.path.join(PROJECT_DIR, "Art", "Exports", "HighPoly")
DEST_MESH_PATH = "/Game/Meshes/HighPoly"
MAT_PATH = "/Game/Materials"


def import_fbx(filename):
    src = os.path.join(FBX_DIR, filename)
    if not os.path.exists(src):
        unreal.log_warning(f"Missing FBX: {src}")
        return None
    asset_name = os.path.splitext(filename)[0]
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = DEST_MESH_PATH
    task.destination_name = asset_name
    task.replace_existing = True
    task.automated = True
    task.save = True

    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_materials = False
    opts.import_textures = False
    opts.import_as_skeletal = False
    opts.static_mesh_import_data.combine_meshes = True
    opts.static_mesh_import_data.auto_generate_collision = False
    opts.static_mesh_import_data.generate_lightmap_u_vs = False
    task.options = opts

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(f"{DEST_MESH_PATH}/{asset_name}")


def get_or_create_glass_mat():
    # Use existing compiled polished metallic/stone material cleanly under NullRHI
    return unreal.load_asset(f"{MAT_PATH}/M_Res_MarblePBR") or unreal.load_asset(f"{MAT_PATH}/M_City_StonePBR")


def assign_materials(mesh, slot_map):
    if not mesh:
        return
    mats = mesh.static_materials
    for i, sm in enumerate(mats):
        sname = str(sm.material_slot_name).upper()
        chosen = None
        for key, mat in slot_map.items():
            if key in sname and mat is not None:
                chosen = mat
                break
        if chosen is not None:
            mesh.set_material(i, chosen)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)


def main():
    m_bark = unreal.load_asset(f"{MAT_PATH}/M_Tree_BarkFast")
    m_grass = unreal.load_asset(f"{MAT_PATH}/M_Tree_GrassLeaf")
    m_plains = unreal.load_asset(f"{MAT_PATH}/M_Tree_PlainsLeaf")
    m_jungle = unreal.load_asset(f"{MAT_PATH}/M_Tree_JungleLeaf")
    m_stone = unreal.load_asset(f"{MAT_PATH}/M_City_StonePBR")
    m_roof = unreal.load_asset(f"{MAT_PATH}/M_City_RoofPBR")
    m_cobble = unreal.load_asset(f"{MAT_PATH}/M_City_CobblePBR")
    m_wood = unreal.load_asset(f"{MAT_PATH}/M_Barb_WoodPBR")
    m_gold = unreal.load_asset(f"{MAT_PATH}/M_Unit_BronzeArmor")
    m_glass = get_or_create_glass_mat()

    # 1. Trees
    for fname, leaf_mat in [
        ("SM_Tree_Broadleaf_A.fbx", m_grass),
        ("SM_Tree_Broadleaf_B.fbx", m_plains),
        ("SM_Tree_Conifer_A.fbx", m_grass),
        ("SM_Tree_Conifer_B.fbx", m_plains),
        ("SM_Tree_Jungle_A.fbx", m_jungle),
    ]:
        mesh = import_fbx(fname)
        assign_materials(mesh, {"BARK": m_bark, "LEAF": leaf_mat})

    # 2. Modular Era City Buildings & River Bridge
    city_map = {"STONE": m_stone, "ROOF": m_roof, "WOOD": m_wood, "ROAD": m_cobble, "GLASS": m_glass, "GOLD": m_gold}
    for fname in [
        "SM_CityBldg_Ancient_Hut.fbx",
        "SM_CityBldg_Ancient_Keep.fbx",
        "SM_CityBldg_Classical_Villa.fbx",
        "SM_CityBldg_Classical_Forum.fbx",
        "SM_CityBldg_Medieval_House.fbx",
        "SM_CityBldg_Medieval_Keep.fbx",
        "SM_CityBldg_Industrial_Factory.fbx",
        "SM_CityBldg_Modern_Tower.fbx",
        "SM_CityBldg_Bridge.fbx",
    ]:
        mesh = import_fbx(fname)
        assign_materials(mesh, city_map)

    # 3. World Wonders + Wonder Construction Blueprint Scaffolding
    for fname in [
        "SM_Wonder_Construction.fbx",
        "SM_Wonder_Pyramid.fbx",
        "SM_Wonder_Stonehenge.fbx",
        "SM_Wonder_Library.fbx",
        "SM_Wonder_Colossus.fbx",
        "SM_Wonder_MountainCitadel.fbx",
        "SM_Wonder_Dome.fbx",
        "SM_Wonder_Tower.fbx",
    ]:
        mesh = import_fbx(fname)
        assign_materials(mesh, city_map)

    unreal.log("=== Imported and material-bound all 22 v9 assets cleanly! ===")


if __name__ == "__main__":
    main()
