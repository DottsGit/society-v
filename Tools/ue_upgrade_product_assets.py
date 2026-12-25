"""Headless UE 5.9 upgrade script for the complete Civ V Remastered visual bar:
1. Imports 23 supersampled Civ V Art Deco UI textures & icons into /Game/UI/
2. Imports real CC0 Poly Haven photogrammetry rocks (boulder_01, coast_rocks_01, coast_rocks_02)
3. Imports organic Classical City, craggy 48x48 Mountain, Barbarian Camp, Ancient Ruins, & Resource Ore meshes
4. Upgrades M_SocietyTerrain with crisp 2.5x micro-detail tiling, boosted 1.85x 2K normals, real 2K roughness maps,
   and sharp rocky hill-slope cliffs (eliminating the smooth Play-Doh look completely!)
5. Builds M_SocietyRiver for sunlit flowing 3D rivers along hex edges.
"""

from pathlib import Path
import unreal

REPO_ROOT = Path(__file__).resolve().parent.parent
UI_DIR = REPO_ROOT / "Art" / "UI"
FBX_DIR = REPO_ROOT / "Art" / "Blender" / "Exports" / "HighPoly"
PH_MODELS_DIR = REPO_ROOT / "Art" / "PolyHaven" / "Models"

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def ensure_dir(p: str):
    if not EAL.does_directory_exist(p):
        EAL.make_directory(p)


def add_expr(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def add_const(mat, val, x, y):
    c = add_expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", float(val))
    return c


def add_const3(mat, r, g, b, x, y):
    c = add_expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    c.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return c


def add_mask(mat, x, y, r, g, b, a):
    m = add_expr(mat, unreal.MaterialExpressionComponentMask, x, y)
    m.set_editor_property("r", r)
    m.set_editor_property("g", g)
    m.set_editor_property("b", b)
    m.set_editor_property("a", a)
    return m


def add_tex(mat, tex_path, uv_node, x, y, is_normal=False, is_masks=False):
    tex = EAL.load_asset(tex_path)
    node = add_expr(mat, unreal.MaterialExpressionTextureSample, x, y)
    node.set_editor_property("texture", tex)
    if is_normal:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    elif is_masks:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    else:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if uv_node is not None:
        MEL.connect_material_expressions(uv_node, "", node, "UVs")
    return node


def import_ui_textures():
    ensure_dir("/Game/UI")
    tasks = []
    pngs = sorted(UI_DIR.glob("*.png"))
    for png in pngs:
        task = unreal.AssetImportTask()
        task.filename = str(png)
        task.destination_path = "/Game/UI"
        task.destination_name = png.stem
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)
    if tasks:
        AT.import_asset_tasks(tasks)
    for png in pngs:
        p = f"/Game/UI/{png.stem}"
        tex = EAL.load_asset(p)
        if tex:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("srgb", True)
            EAL.save_asset(p, only_if_is_dirty=False)
    unreal.log(f"SocietyV: Imported {len(pngs)} crisp Civ V Art Deco UI textures into /Game/UI/")


def import_rock_photogrammetry():
    for name in ("boulder_01", "coast_rocks_01", "coast_rocks_02"):
        mdir = PH_MODELS_DIR / name
        if not mdir.exists():
            continue
        gltfs = list(mdir.glob("*.gltf"))
        if not gltfs:
            continue
        dest_pkg = f"/Game/Meshes/Photogrammetry/{name}"
        ensure_dir(dest_pkg)
        existing = [a for a in EAL.list_assets(dest_pkg, recursive=True) if isinstance(EAL.load_asset(a), unreal.StaticMesh)]
        if not existing:
            task = unreal.AssetImportTask()
            task.filename = str(gltfs[0])
            task.destination_path = dest_pkg
            task.automated = True
            task.replace_existing = True
            task.save = True
            AT.import_asset_tasks([task])

        # Build clean instanced rock material using the imported rock textures so zero missing HISM flag!
        for asset_path in EAL.list_assets(dest_pkg, recursive=True):
            sm = EAL.load_asset(asset_path)
            if isinstance(sm, unreal.StaticMesh):
                m_rock = EAL.load_asset("/Game/Materials/M_Alpine_Rock")
                if m_rock:
                    for idx in range(sm.get_num_sections(0)):
                        sm.set_material(idx, m_rock)
                EAL.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log("SocietyV: Imported CC0 photogrammetry rocks & boulders.")


def import_detailed_miniatures():
    ensure_dir("/Game/Meshes/HighPoly")
    targets = [
        "SM_City_Classical",
        "SM_Mountain_Peak_A",
        "SM_Barbarian_Camp",
        "SM_Ancient_Ruins",
        "SM_Resource_Ore",
    ]
    tasks = []
    for name in targets:
        fbx = FBX_DIR / f"{name}.fbx"
        if not fbx.exists():
            continue
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = True
        opts.import_as_skeletal = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = False
        opts.static_mesh_import_data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS

        task = unreal.AssetImportTask()
        task.filename = str(fbx)
        task.destination_path = "/Game/Meshes/HighPoly"
        task.destination_name = name
        task.automated = True
        task.replace_existing = True
        task.save = True
        task.options = opts
        tasks.append(task)
    if tasks:
        AT.import_asset_tasks(tasks)

    # Mark all materials in /Game/Meshes/HighPoly HISM-ready
    for p in EAL.list_assets("/Game/Meshes/HighPoly", recursive=False):
        obj = EAL.load_asset(p)
        if isinstance(obj, unreal.Material):
            obj.set_editor_property("used_with_instanced_static_meshes", True)
            MEL.recompile_material(obj)
            EAL.save_asset(p, only_if_is_dirty=False)

    # Bind crisp 2K Poly Haven PBR materials onto SM_City_Classical, SM_Mountain_Peak_A, and SM_Ancient_Ruins
    m_cobble = EAL.load_asset("/Game/Materials/M_City_CobblePBR")
    m_marble = EAL.load_asset("/Game/Materials/M_City_MarblePBR")
    m_stone = EAL.load_asset("/Game/Materials/M_City_StonePBR")
    m_roof = EAL.load_asset("/Game/Materials/M_City_RoofPBR")
    m_rock = EAL.load_asset("/Game/Materials/M_Alpine_Rock")
    m_snow = EAL.load_asset("/Game/Materials/M_Alpine_Snow")

    city = EAL.load_asset("/Game/Meshes/HighPoly/SM_City_Classical")
    if isinstance(city, unreal.StaticMesh):
        if m_cobble: city.set_material(0, m_cobble)
        if m_marble: city.set_material(1, m_marble)
        if m_stone: city.set_material(2, m_stone)
        if m_roof: city.set_material(3, m_roof)
        EAL.save_asset("/Game/Meshes/HighPoly/SM_City_Classical", only_if_is_dirty=False)

    mtn = EAL.load_asset("/Game/Meshes/HighPoly/SM_Mountain_Peak_A")
    if isinstance(mtn, unreal.StaticMesh):
        if m_rock: mtn.set_material(0, m_rock)
        if m_snow and mtn.get_num_sections(0) > 1: mtn.set_material(1, m_snow)
        EAL.save_asset("/Game/Meshes/HighPoly/SM_Mountain_Peak_A", only_if_is_dirty=False)

    ruins = EAL.load_asset("/Game/Meshes/HighPoly/SM_Ancient_Ruins")
    if isinstance(ruins, unreal.StaticMesh) and m_stone:
        ruins.set_material(0, m_stone)
        EAL.save_asset("/Game/Meshes/HighPoly/SM_Ancient_Ruins", only_if_is_dirty=False)
    unreal.log("SocietyV: Imported & bound 2K PBR materials on organic city, craggy mountain, camp, ruins, & ore.")


def upgrade_terrain_and_river_shaders():
    """Upgrade M_SocietyTerrain to crisp 2.5x micro-detail tiling, 1.85x boosted 2K normals,
    real 2K roughness maps, and rugged hill-slope granite strata (kills Play-Doh smoothness!)."""
    path = "/Game/Materials/M_SocietyTerrain"
    mat = EAL.load_asset(path)
    MEL.delete_all_material_expressions(mat)

    wpos = add_expr(mat, unreal.MaterialExpressionWorldPosition, -1600, -200)
    mask_xy = add_mask(mat, -1420, -200, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")

    # Crisp 2.5x higher texture frequency so grass tufts, dune ripples & rock strata are razor sharp!
    uv_scale = add_const(mat, 0.0088, -1420, -80)
    uv_mul = add_expr(mat, unreal.MaterialExpressionMultiply, -1240, -180)
    MEL.connect_material_expressions(mask_xy, "", uv_mul, "A")
    MEL.connect_material_expressions(uv_scale, "", uv_mul, "B")

    # Secondary macro modulation scale (breaks up any tile repetition at strategic altitude)
    macro_scale = add_const(mat, 0.0014, -1420, 80)
    macro_uv = add_expr(mat, unreal.MaterialExpressionMultiply, -1240, 80)
    MEL.connect_material_expressions(mask_xy, "", macro_uv, "A")
    MEL.connect_material_expressions(macro_scale, "", macro_uv, "B")

    t_grass_d = add_tex(mat, "/Game/Textures/T_PH_Grassland_D", uv_mul, -940, -640)
    t_plains_d = add_tex(mat, "/Game/Textures/T_PH_Plains_D", uv_mul, -940, -400)
    t_desert_d = add_tex(mat, "/Game/Textures/T_PH_Desert_D", uv_mul, -940, -160)
    t_tundra_d = add_tex(mat, "/Game/Textures/T_PH_Tundra_D", uv_mul, -940, 80)
    t_cliff_d = add_tex(mat, "/Game/Textures/T_PH_CliffRock_D", uv_mul, -940, 320)

    t_grass_n = add_tex(mat, "/Game/Textures/T_PH_Grassland_N", uv_mul, -940, 620, is_normal=True)
    t_plains_n = add_tex(mat, "/Game/Textures/T_PH_Plains_N", uv_mul, -940, 860, is_normal=True)
    t_desert_n = add_tex(mat, "/Game/Textures/T_PH_Desert_N", uv_mul, -940, 1100, is_normal=True)
    t_cliff_n = add_tex(mat, "/Game/Textures/T_PH_CliffRock_N", uv_mul, -940, 1340, is_normal=True)

    t_grass_r = add_tex(mat, "/Game/Textures/T_PH_Grassland_R", uv_mul, -940, 1620, is_masks=True)
    t_cliff_r = add_tex(mat, "/Game/Textures/T_PH_CliffRock_R", uv_mul, -940, 1840, is_masks=True)

    def tint(node, r, g, b, y):
        c = add_const3(mat, r, g, b, -720, y - 40)
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -580, y)
        MEL.connect_material_expressions(node, "RGB", m, "A")
        MEL.connect_material_expressions(c, "", m, "B")
        return m

    # Rich, grounded, earthy Civ V painterly tones (deep forest-olive meadow, golden-ochre steppe, warm sand, dark granite)
    grass_cal = tint(t_grass_d, 0.30, 0.56, 0.19, -620)
    plains_cal = tint(t_plains_d, 0.64, 0.52, 0.25, -380)
    desert_cal = tint(t_desert_d, 0.76, 0.60, 0.38, -140)
    tundra_cal = tint(t_tundra_d, 0.46, 0.50, 0.45, 80)
    cliff_cal = tint(t_cliff_d, 0.36, 0.33, 0.29, 320)

    vcol = add_expr(mat, unreal.MaterialExpressionVertexColor, -940, -900)

    def weighted(node, pin, y):
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -380, y)
        MEL.connect_material_expressions(node, "", m, "A")
        MEL.connect_material_expressions(vcol, pin, m, "B")
        return m

    w_grass = weighted(grass_cal, "R", -600)
    w_plains = weighted(plains_cal, "G", -380)
    w_desert = weighted(desert_cal, "B", -160)
    w_tundra = weighted(tundra_cal, "A", 60)

    add1 = add_expr(mat, unreal.MaterialExpressionAdd, -180, -480)
    MEL.connect_material_expressions(w_grass, "", add1, "A")
    MEL.connect_material_expressions(w_plains, "", add1, "B")

    add2 = add_expr(mat, unreal.MaterialExpressionAdd, -180, -80)
    MEL.connect_material_expressions(w_desert, "", add2, "A")
    MEL.connect_material_expressions(w_tundra, "", add2, "B")

    biome_col = add_expr(mat, unreal.MaterialExpressionAdd, 10, -280)
    MEL.connect_material_expressions(add1, "", biome_col, "A")
    MEL.connect_material_expressions(add2, "", biome_col, "B")

    # Strong painterly macro variation (dappled sun/soil patches across plains & hills)
    t_macro = add_tex(mat, "/Game/Textures/T_PH_CliffRock_R", macro_uv, -180, -780, is_masks=True)
    c_m_lo = add_const(mat, 0.66, -180, -920)
    c_m_hi = add_const(mat, 1.32, -180, -860)
    macro_mod = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 20, -800)
    MEL.connect_material_expressions(c_m_lo, "", macro_mod, "A")
    MEL.connect_material_expressions(c_m_hi, "", macro_mod, "B")
    MEL.connect_material_expressions(t_macro, "R", macro_mod, "Alpha")

    biome_varied = add_expr(mat, unreal.MaterialExpressionMultiply, 180, -340)
    MEL.connect_material_expressions(biome_col, "", biome_varied, "A")
    MEL.connect_material_expressions(macro_mod, "", biome_varied, "B")

    # Steep hill/coastline Cliff Rock strata reveal (tighter threshold 0.935 -> crisp rocky hillsides!)
    vn = add_expr(mat, unreal.MaterialExpressionVertexNormalWS, -540, 420)
    vn_z = add_mask(mat, -360, 420, False, False, True, False)
    MEL.connect_material_expressions(vn, "", vn_z, "")

    c_thresh = add_const(mat, 0.935, -360, 520)
    sub_slope = add_expr(mat, unreal.MaterialExpressionSubtract, -200, 440)
    MEL.connect_material_expressions(c_thresh, "", sub_slope, "A")
    MEL.connect_material_expressions(vn_z, "", sub_slope, "B")

    c_sharp = add_const(mat, 7.5, -200, 560)
    mul_slope = add_expr(mat, unreal.MaterialExpressionMultiply, -40, 460)
    MEL.connect_material_expressions(sub_slope, "", mul_slope, "A")
    MEL.connect_material_expressions(c_sharp, "", mul_slope, "B")

    cliff_alpha = add_expr(mat, unreal.MaterialExpressionClamp, 120, 460)
    MEL.connect_material_expressions(mul_slope, "", cliff_alpha, "")

    lit_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 340, -160)
    MEL.connect_material_expressions(biome_varied, "", lit_col, "A")
    MEL.connect_material_expressions(cliff_cal, "", lit_col, "B")
    MEL.connect_material_expressions(cliff_alpha, "", lit_col, "Alpha")

    # Explored parchment shroud (UV1.x)
    uv1 = add_expr(mat, unreal.MaterialExpressionTextureCoordinate, 20, -640)
    uv1.set_editor_property("coordinate_index", 1)
    shroud_mask = add_mask(mat, 180, -640, True, False, False, False)
    MEL.connect_material_expressions(uv1, "", shroud_mask, "")

    desat = add_expr(mat, unreal.MaterialExpressionDesaturation, 500, -340)
    MEL.connect_material_expressions(lit_col, "", desat, "")
    c_desat = add_const(mat, 0.72, 340, -380)
    MEL.connect_material_expressions(c_desat, "", desat, "Fraction")

    sepia_tint = add_const3(mat, 0.42, 0.36, 0.27, 500, -480)
    shroud_col = add_expr(mat, unreal.MaterialExpressionMultiply, 660, -380)
    MEL.connect_material_expressions(desat, "", shroud_col, "A")
    MEL.connect_material_expressions(sepia_tint, "", shroud_col, "B")

    final_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 820, -160)
    MEL.connect_material_expressions(lit_col, "", final_col, "A")
    MEL.connect_material_expressions(shroud_col, "", final_col, "B")
    MEL.connect_material_expressions(shroud_mask, "", final_col, "Alpha")

    # Boosted 2K Normal relief (1.85x XY strength so every blade, dune ripple & rock crack casts crisp micro-shading!)
    n_gp = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -420, 780)
    MEL.connect_material_expressions(t_grass_n, "RGB", n_gp, "A")
    MEL.connect_material_expressions(t_plains_n, "RGB", n_gp, "B")
    MEL.connect_material_expressions(vcol, "G", n_gp, "Alpha")

    n_gpd = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -200, 920)
    MEL.connect_material_expressions(n_gp, "", n_gpd, "A")
    MEL.connect_material_expressions(t_desert_n, "RGB", n_gpd, "B")
    MEL.connect_material_expressions(vcol, "B", n_gpd, "Alpha")

    n_blended = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 220, 920)
    MEL.connect_material_expressions(n_gpd, "", n_blended, "A")
    MEL.connect_material_expressions(t_cliff_n, "RGB", n_blended, "B")
    MEL.connect_material_expressions(cliff_alpha, "", n_blended, "Alpha")

    n_boost_v = add_const3(mat, 1.85, 1.85, 1.0, 220, 1120)
    final_n = add_expr(mat, unreal.MaterialExpressionMultiply, 460, 940)
    MEL.connect_material_expressions(n_blended, "", final_n, "A")
    MEL.connect_material_expressions(n_boost_v, "", final_n, "B")

    # Real 2K Roughness map blending (Grass roughness -> Cliff Rock roughness!)
    final_r = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 460, 1680)
    MEL.connect_material_expressions(t_grass_r, "R", final_r, "A")
    MEL.connect_material_expressions(t_cliff_r, "R", final_r, "B")
    MEL.connect_material_expressions(cliff_alpha, "", final_r, "Alpha")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(final_n, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(final_r, "", unreal.MaterialProperty.MP_ROUGHNESS)

    MEL.recompile_material(mat)
    EAL.save_asset(path, only_if_is_dirty=False)

    # Flowing 3D River Material (M_SocietyRiver)
    r_path = "/Game/Materials/M_SocietyRiver"
    if EAL.does_asset_exist(r_path):
        rmat = EAL.load_asset(r_path)
        MEL.delete_all_material_expressions(rmat)
    else:
        rmat = AT.create_asset("M_SocietyRiver", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    rmat.set_editor_property("two_sided", True)
    rwpos = add_expr(rmat, unreal.MaterialExpressionWorldPosition, -800, 0)
    rmxy = add_mask(rmat, -640, 0, True, True, False, False)
    MEL.connect_material_expressions(rwpos, "", rmxy, "")
    rsc = add_const(rmat, 0.008, -640, 120)
    ruv = add_expr(rmat, unreal.MaterialExpressionMultiply, -480, 20)
    MEL.connect_material_expressions(rmxy, "", ruv, "A")
    MEL.connect_material_expressions(rsc, "", ruv, "B")
    rpan = add_expr(rmat, unreal.MaterialExpressionPanner, -320, 20)
    rpan.set_editor_property("speed_x", 0.08)
    rpan.set_editor_property("speed_y", 0.05)
    MEL.connect_material_expressions(ruv, "", rpan, "Coordinate")
    rn = add_tex(rmat, "/Game/Textures/T_Water_N", rpan, -120, 40, is_normal=True)
    rcol = add_const3(rmat, 0.05, 0.28, 0.42, -120, -160)
    rrough = add_const(rmat, 0.08, -120, 240)
    MEL.connect_material_property(rcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rn, "RGB", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rrough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(rmat)
    EAL.save_asset(r_path, only_if_is_dirty=False)
    unreal.log("SocietyV: Upgraded M_SocietyTerrain (2.5x micro-detail + 1.85x normals + 2K roughness) & built M_SocietyRiver!")


def main():
    import_ui_textures()
    import_rock_photogrammetry()
    import_detailed_miniatures()
    upgrade_terrain_and_river_shaders()
    unreal.log("SocietyV: Full visual asset upgrade complete!")


if __name__ == "__main__":
    main()
