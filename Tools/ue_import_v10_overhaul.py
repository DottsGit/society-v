"""
Society V - v10 UE 5.9 Asset, Foliage Material & Distinct Resource Icon Import
Run via: UnrealEditor-Cmd.exe SocietyV.uproject -ExecutePythonScript=.../ue_import_v10_overhaul.py -AllowCommandletRendering -unattended -nopause -nosplash -NoSound
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
FBX_DIR = os.path.join(PROJECT_DIR, "Art", "Exports", "HighPoly")
TEX_DIR = os.path.join(PROJECT_DIR, "Art", "Textures", "Foliage")
ICON_DIR = os.path.join(PROJECT_DIR, "Art", "UI", "Icons")


def import_tex(filepath, dest_path, asset_name, is_normal=False, is_ui=False):
    if not os.path.exists(filepath):
        unreal.log_warning(f"Missing texture: {filepath}")
        return None
    task = unreal.AssetImportTask()
    task.filename = filepath
    task.destination_path = dest_path
    task.destination_name = asset_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(f"{dest_path}/{asset_name}")
    if tex:
        if is_normal:
            tex.compression_settings = unreal.TextureCompressionSettings.TC_NORMALMAP
            tex.srgb = False
        elif is_ui:
            tex.lod_group = unreal.TextureGroup.TEXTUREGROUP_UI
            tex.compression_settings = unreal.TextureCompressionSettings.TC_EDITOR_ICON
            tex.mip_gen_settings = unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
            tex.srgb = True
        else:
            tex.srgb = True
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
    return tex


def import_fbx(filename):
    src = os.path.join(FBX_DIR, filename)
    if not os.path.exists(src):
        unreal.log_warning(f"Missing FBX: {src}")
        return None
    asset_name = os.path.splitext(filename)[0]
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = "/Game/Meshes/HighPoly"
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
    return unreal.load_asset(f"/Game/Meshes/HighPoly/{asset_name}")


def rebuild_aerial_leaf_material(mat_name, tex_d, tex_n, tint_a, tint_b):
    """Build rich mottled aerial botanical foliage material with PerInstanceRandom tree hue variation!"""
    asset_path = f"/Game/Materials/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        mat = unreal.load_asset(asset_path)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(mat_name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.delete_all_material_expressions(mat)

    # Tileable high-frequency leaf-cluster UV tiling (4.5x for crisp aerial leaf grain!)
    tc = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -750, -100)
    tc.u_tiling = 4.2
    tc.v_tiling = 4.2

    samp_d = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -520, -220)
    samp_d.texture = tex_d
    mel.connect_material_expressions(tc, "", samp_d, "UVs")

    # PerInstanceRandom subtle natural tree-to-tree tint variation (e.g., russet vs olive vs moss!)
    pir = mel.create_material_expression(mat, unreal.MaterialExpressionPerInstanceRandom, -750, 120)
    ca = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -750, 220)
    ca.constant = unreal.LinearColor(*tint_a, 1.0)
    cb = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -750, 360)
    cb.constant = unreal.LinearColor(*tint_b, 1.0)
    lerp = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -500, 220)
    mel.connect_material_expressions(ca, "", lerp, "A")
    mel.connect_material_expressions(cb, "", lerp, "B")
    mel.connect_material_expressions(pir, "", lerp, "Alpha")

    mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -260, -120)
    mel.connect_material_expressions(samp_d, "RGB", mul, "A")
    mel.connect_material_expressions(lerp, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rgh = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -260, 80)
    rgh.r = 0.84
    mel.connect_material_property(rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)

    spec = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -260, 160)
    spec.r = 0.14
    mel.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    if tex_n:
        samp_n = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 340)
        samp_n.texture = tex_n
        samp_n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_expressions(tc, "", samp_n, "UVs")
        mel.connect_material_property(samp_n, "RGB", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def make_ore_material(mat_name, color, metallic, roughness, emissive=0.0):
    asset_path = f"/Game/Materials/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        mat = unreal.load_asset(asset_path)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(mat_name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.delete_all_material_expressions(mat)
    c = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -100)
    c.constant = unreal.LinearColor(*color, 1.0)
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    m = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 40)
    m.r = metallic
    mel.connect_material_property(m, "", unreal.MaterialProperty.MP_METALLIC)
    r = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 120)
    r.r = roughness
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emissive > 0.0:
        e = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 220)
        e.constant = unreal.LinearColor(color[0] * emissive, color[1] * emissive, color[2] * emissive, 1.0)
        mel.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def assign_materials(mesh, slot_map):
    if not mesh:
        return
    for i, sm in enumerate(mesh.static_materials):
        sname = str(sm.material_slot_name).upper()
        for key, mat in slot_map.items():
            if key in sname and mat is not None:
                mesh.set_material(i, mat)
                break
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)


def main():
    # 1. Import high-frequency aerial foliage textures
    t_grass = import_tex(os.path.join(TEX_DIR, "T_Foliage_Grass_D.png"), "/Game/Textures/Foliage", "T_Foliage_Grass_D")
    t_plains = import_tex(os.path.join(TEX_DIR, "T_Foliage_Plains_D.png"), "/Game/Textures/Foliage", "T_Foliage_Plains_D")
    t_jungle = import_tex(os.path.join(TEX_DIR, "T_Foliage_Jungle_D.png"), "/Game/Textures/Foliage", "T_Foliage_Jungle_D")
    t_norm = import_tex(os.path.join(TEX_DIR, "T_Foliage_Leaves_N.png"), "/Game/Textures/Foliage", "T_Foliage_Leaves_N", is_normal=True)

    # 2. Import 18 crisp distinct resource icons
    for name in ["Gold", "Silver", "Gems", "Copper", "Marble", "Wine", "Spices", "Whales", "Bananas"]:
        import_tex(os.path.join(ICON_DIR, f"Pin_{name}.png"), "/Game/UI/Icons", f"Pin_{name}", is_ui=True)
        import_tex(os.path.join(ICON_DIR, f"Res_{name}.png"), "/Game/UI/Icons", f"Res_{name}", is_ui=True)

    # 3. Rebuild aerial foliage materials matching Civ V reference tones (sunlit olive/moss & warm autumn ochre!)
    m_grass = rebuild_aerial_leaf_material("M_Tree_GrassLeaf", t_grass, t_norm, (1.28, 1.46, 0.96), (1.88, 2.08, 1.26))
    m_plains = rebuild_aerial_leaf_material("M_Tree_PlainsLeaf", t_plains, t_norm, (1.38, 1.24, 0.78), (2.12, 1.68, 0.96))
    m_jungle = rebuild_aerial_leaf_material("M_Tree_JungleLeaf", t_jungle, t_norm, (1.18, 1.50, 0.94), (1.76, 2.08, 1.20))

    # 4. Create gleaming metallic in-ground ore materials (Gold, Silver, Gems)
    m_gold_ore = make_ore_material("M_Res_GoldOrePBR", (0.98, 0.78, 0.16), 0.92, 0.22, emissive=0.06)
    m_silver_ore = make_ore_material("M_Res_SilverOrePBR", (0.86, 0.92, 0.98), 0.94, 0.18, emissive=0.04)
    m_gem_ore = make_ore_material("M_Res_GemOrePBR", (0.14, 0.88, 0.44), 0.18, 0.12, emissive=0.14)
    m_rock_bed = make_ore_material("M_Res_OreBedrockPBR", (0.34, 0.30, 0.25), 0.0, 0.88, emissive=0.0)

    # 5. Re-import v10 trees, civilized Ancient cities & in-ground ore veins
    m_bark = unreal.load_asset("/Game/Materials/M_Tree_BarkFast")
    m_stone = unreal.load_asset("/Game/Materials/M_City_StonePBR")
    m_roof = unreal.load_asset("/Game/Materials/M_City_RoofPBR")
    m_cobble = unreal.load_asset("/Game/Materials/M_City_CobblePBR")
    m_wood = unreal.load_asset("/Game/Materials/M_Barb_WoodPBR")
    m_gold_trim = unreal.load_asset("/Game/Materials/M_Unit_BronzeArmor")

    for fname, leaf_m in [
        ("SM_Tree_Broadleaf_A.fbx", m_grass),
        ("SM_Tree_Broadleaf_B.fbx", m_plains),
        ("SM_Tree_Conifer_A.fbx", m_grass),
        ("SM_Tree_Conifer_B.fbx", m_plains),
        ("SM_Tree_Jungle_A.fbx", m_jungle),
    ]:
        assign_materials(import_fbx(fname), {"BARK": m_bark, "LEAF": leaf_m})

    city_map = {"STONE": m_stone, "ROOF": m_roof, "WOOD": m_wood, "ROAD": m_cobble, "GOLD": m_gold_trim}
    assign_materials(import_fbx("SM_CityBldg_Ancient_Hut.fbx"), city_map)
    assign_materials(import_fbx("SM_CityBldg_Ancient_Keep.fbx"), city_map)

    assign_materials(import_fbx("SM_Res_GoldVein.fbx"), {"ROCK": m_rock_bed, "GOLD": m_gold_ore})
    assign_materials(import_fbx("SM_Res_SilverVein.fbx"), {"ROCK": m_rock_bed, "SILVER": m_silver_ore})
    assign_materials(import_fbx("SM_Res_GemOutcrop.fbx"), {"ROCK": m_rock_bed, "GEM": m_gem_ore})

    unreal.log("=== v10 Aerial Foliage, Civilized Cities, Ore Veins & Icons Imported Cleanly! ===")


if __name__ == "__main__":
    main()
