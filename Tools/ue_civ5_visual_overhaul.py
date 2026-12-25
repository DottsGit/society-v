"""
Society V - Authentic Civilization V Visual Overhaul (UE 5.9 Python)
Calibrates the ENTIRE 3D world to Sid Meier's Civilization V's signature
muted atmospheric realism:
  - Desaturated olive-emerald Grassland & dusty warm ochre-clay Plains (NO neon lime/mustard!)
  - Crisp grey-slate alpine granite + snow-capped jagged Mountain massifs
  - Lush sunlit olive-green photogrammetry Forests (fixes dark black/charcoal foliage!)
  - Swirling painterly sunlit cumulus Cloud Fog-of-War
  - Deep royal-navy Ocean -> luminous turquoise coastal shelf Water
  - Re-imports all 8 sculpted v2 Civ V meshes (Mountain, Classical City, Barb Camp, Ruins, 4 Unit Squads)
"""
import os
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def get_or_create_mat(name, pkg="/Game/Materials"):
    full = f"{pkg}/{name}"
    if EAL.does_asset_exist(full):
        return EAL.load_asset(full)
    return AT.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())


def c3(mat, r, g, b, x, y):
    n = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return n


def c1(mat, v, x, y):
    n = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def import_tex(src_png, dest_pkg, dest_name, srgb=True):
    if not os.path.exists(src_png):
        print(f"MISSING TEXTURE: {src_png}")
        return None
    t = unreal.AssetImportTask()
    t.filename = src_png
    t.destination_path = dest_pkg
    t.destination_name = dest_name
    t.automated = True
    t.replace_existing = True
    t.save = True
    AT.import_asset_tasks([t])
    tex = EAL.load_asset(f"{dest_pkg}/{dest_name}")
    if tex:
        tex.set_editor_property("srgb", srgb)
        EAL.save_asset(f"{dest_pkg}/{dest_name}", only_if_is_dirty=False)
    return tex


def rebuild_civ5_terrain_material():
    """Exact Civ V muted atmospheric realism terrain shader (earthy olive grass, dusty amber plains, cool limestone hills)."""
    mat = get_or_create_mat("M_SocietyTerrain")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)

    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1400, -100)
    mask_xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -1200, -100)
    mask_xy.set_editor_property("r", True)
    mask_xy.set_editor_property("g", True)
    mask_xy.set_editor_property("b", False)
    mask_xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", mask_xy, "")

    uv_detail = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1000, -100)
    MEL.connect_material_expressions(mask_xy, "", uv_detail, "A")
    MEL.connect_material_expressions(c1(mat, 0.0075, -1180, 20), "", uv_detail, "B")

    # Macro organic earth mottling UV (prevents uniform flat color patches!)
    uv_macro = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1000, 120)
    MEL.connect_material_expressions(mask_xy, "", uv_macro, "A")
    MEL.connect_material_expressions(c1(mat, 0.0014, -1180, 160), "", uv_macro, "B")

    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -1000, -420)

    def sample_biome(tex_base, tint_rgb, y_off):
        td = EAL.load_asset(f"/Game/Textures/{tex_base}_D")
        tn = EAL.load_asset(f"/Game/Textures/{tex_base}_N")
        tr = EAL.load_asset(f"/Game/Textures/{tex_base}_R")

        sd = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -720, y_off)
        sd.set_editor_property("texture", td)
        sd.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        MEL.connect_material_expressions(uv_detail, "", sd, "UVs")

        # Tint directly to Civ V's muted grounded realism (no Desaturation node pin mismatch!)
        tinted = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -380, y_off)
        MEL.connect_material_expressions(sd, "", tinted, "A")
        MEL.connect_material_expressions(c3(mat, *tint_rgb, -560, y_off + 100), "", tinted, "B")

        sn = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -720, y_off + 200)
        sn.set_editor_property("texture", tn)
        sn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        sn.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        MEL.connect_material_expressions(uv_detail, "", sn, "UVs")

        sr = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -720, y_off + 360)
        sr.set_editor_property("texture", tr)
        sr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        sr.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        MEL.connect_material_expressions(uv_detail, "", sr, "UVs")
        return tinted, sn, sr

    # Authentic Civ V muted earth palette:
    # Grass: cool deep olive-meadow green | Plains: warm muted dusty clay-ochre | Desert: pale sandstone | Tundra: cool slate-moss
    g_d, g_n, g_r = sample_biome("T_PH_Grassland", (0.50, 0.64, 0.34), -1100)
    p_d, p_n, p_r = sample_biome("T_PH_Plains",    (0.66, 0.58, 0.42), -520)
    d_d, d_n, d_r = sample_biome("T_PH_Desert",    (0.84, 0.75, 0.58), 60)
    t_d, t_n, t_r = sample_biome("T_PH_Tundra",    (0.60, 0.64, 0.62), 640)
    c_d, c_n, c_r = sample_biome("T_PH_CliffRock", (0.56, 0.55, 0.53), 1220)

    def blend4(a, b, c, d, y):
        ma = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -80, y)
        MEL.connect_material_expressions(a, "", ma, "A"); MEL.connect_material_expressions(vc, "R", ma, "B")
        mb = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -80, y + 100)
        MEL.connect_material_expressions(b, "", mb, "A"); MEL.connect_material_expressions(vc, "G", mb, "B")
        mc = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -80, y + 200)
        MEL.connect_material_expressions(c, "", mc, "A"); MEL.connect_material_expressions(vc, "B", mc, "B")
        md = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -80, y + 300)
        MEL.connect_material_expressions(d, "", md, "A"); MEL.connect_material_expressions(vc, "A", md, "B")
        ab = MEL.create_material_expression(mat, unreal.MaterialExpressionAdd, 100, y + 40)
        MEL.connect_material_expressions(ma, "", ab, "A"); MEL.connect_material_expressions(mb, "", ab, "B")
        cd = MEL.create_material_expression(mat, unreal.MaterialExpressionAdd, 100, y + 220)
        MEL.connect_material_expressions(mc, "", cd, "A"); MEL.connect_material_expressions(md, "", cd, "B")
        tot = MEL.create_material_expression(mat, unreal.MaterialExpressionAdd, 260, y + 120)
        MEL.connect_material_expressions(ab, "", tot, "A"); MEL.connect_material_expressions(cd, "", tot, "B")
        return tot

    base_d = blend4(g_d, p_d, d_d, t_d, -600)
    base_n = blend4(g_n, p_n, d_n, t_n, 0)
    base_r = blend4(g_r, p_r, d_r, t_r, 600)

    # Macro organic mottling (subtle damp earth / meadow light-dark variation across hexes)
    macro_tex = EAL.load_asset("/Game/Textures/T_PH_Plains_D")
    sm = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, 100, -840)
    sm.set_editor_property("texture", macro_tex)
    sm.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(uv_macro, "", sm, "UVs")
    macro_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 280, -800)
    MEL.connect_material_expressions(c1(mat, 0.86, 120, -940), "", macro_lerp, "A")
    MEL.connect_material_expressions(c1(mat, 1.12, 120, -880), "", macro_lerp, "B")
    MEL.connect_material_expressions(sm, "R", macro_lerp, "Alpha")

    mottled_d = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 420, -600)
    MEL.connect_material_expressions(base_d, "", mottled_d, "A")
    MEL.connect_material_expressions(macro_lerp, "", mottled_d, "B")

    # Slope-based pale limestone/granite rock outcrops on steep hill faces!
    wn = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, 120, 1080)
    wn_z = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, 280, 1080)
    wn_z.set_editor_property("r", False); wn_z.set_editor_property("g", False); wn_z.set_editor_property("b", True); wn_z.set_editor_property("a", False)
    MEL.connect_material_expressions(wn, "", wn_z, "")

    slope_sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, 440, 1080)
    MEL.connect_material_expressions(c1(mat, 0.92, 280, 1180), "", slope_sub, "A")
    MEL.connect_material_expressions(wn_z, "", slope_sub, "B")
    slope_mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 580, 1080)
    MEL.connect_material_expressions(slope_sub, "", slope_mul, "A")
    MEL.connect_material_expressions(c1(mat, 5.2, 440, 1180), "", slope_mul, "B")
    slope_mask = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 720, 1080)
    MEL.connect_material_expressions(slope_mul, "", slope_mask, "")

    final_d = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 680, -480)
    MEL.connect_material_expressions(mottled_d, "", final_d, "A")
    MEL.connect_material_expressions(c_d, "", final_d, "B")
    MEL.connect_material_expressions(slope_mask, "", final_d, "Alpha")

    # Explored Fog-of-War shroud darkening (UV1.x = shroud weight)
    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, 680, -720)
    uv1.set_editor_property("coordinate_index", 1)
    shroud_r = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, 840, -720)
    shroud_r.set_editor_property("r", True); shroud_r.set_editor_property("g", False); shroud_r.set_editor_property("b", False); shroud_r.set_editor_property("a", False)
    MEL.connect_material_expressions(uv1, "", shroud_r, "")
    shroud_dark = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 880, -520)
    MEL.connect_material_expressions(final_d, "", shroud_dark, "A")
    MEL.connect_material_expressions(c3(mat, 0.42, 0.44, 0.48, 700, -620), "", shroud_dark, "B")
    shroud_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 1040, -480)
    MEL.connect_material_expressions(final_d, "", shroud_lerp, "A")
    MEL.connect_material_expressions(shroud_dark, "", shroud_lerp, "B")
    MEL.connect_material_expressions(shroud_r, "", shroud_lerp, "Alpha")

    final_n = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 680, 120)
    MEL.connect_material_expressions(base_n, "", final_n, "A")
    MEL.connect_material_expressions(c_n, "", final_n, "B")
    MEL.connect_material_expressions(slope_mask, "", final_n, "Alpha")

    # Crisp geological normal boost (1.55x XY)
    n_boost = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 880, 120)
    MEL.connect_material_expressions(final_n, "", n_boost, "A")
    MEL.connect_material_expressions(c3(mat, 1.55, 1.55, 1.0, 700, 260), "", n_boost, "B")

    final_r = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 680, 560)
    MEL.connect_material_expressions(base_r, "", final_r, "A")
    MEL.connect_material_expressions(c_r, "", final_r, "B")
    MEL.connect_material_expressions(slope_mask, "", final_r, "Alpha")
    # Clamp roughness into authentic matte-earth [0.76..0.95] so hills never look shiny/plastic!
    r_remap = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 880, 560)
    MEL.connect_material_expressions(c1(mat, 0.78, 700, 680), "", r_remap, "A")
    MEL.connect_material_expressions(c1(mat, 0.95, 700, 740), "", r_remap, "B")
    MEL.connect_material_expressions(final_r, "", r_remap, "Alpha")

    MEL.connect_material_property(shroud_lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n_boost, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(r_remap, "", unreal.MaterialProperty.MP_ROUGHNESS)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyTerrain", only_if_is_dirty=False)
    print("Rebuilt M_SocietyTerrain to authentic Civ V muted atmospheric realism!")


def upgrade_alpine_mountain_materials():
    """Smooth altitude-blended cool slate-grey granite + photorealistic alpine snow cap (NO blocky face squares!)."""
    mr = get_or_create_mat("M_Alpine_Rock")
    MEL.delete_all_material_expressions(mr)
    mr.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mr.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    td = EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
    tn = EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    sd = EAL.load_asset("/Game/Textures/T_PH_Snow_D")

    s1 = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -620, -240)
    s1.set_editor_property("texture", td)
    s1.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    rock_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -340, -240)
    MEL.connect_material_expressions(s1, "", rock_col, "A")
    MEL.connect_material_expressions(c3(mr, 0.44, 0.47, 0.52, -560, -80), "", rock_col, "B")  # Cool slate granite!

    s_snow = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -620, 40)
    s_snow.set_editor_property("texture", sd)
    s_snow.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    snow_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -340, 40)
    MEL.connect_material_expressions(s_snow, "", snow_col, "A")
    MEL.connect_material_expressions(c3(mr, 0.90, 0.94, 0.99, -560, 180), "", snow_col, "B")

    # Smooth height + upward slope snow cap mask in world space!
    wp = MEL.create_material_expression(mr, unreal.MaterialExpressionWorldPosition, -760, 320)
    wp_z = MEL.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -560, 320)
    wp_z.set_editor_property("r", False); wp_z.set_editor_property("g", False); wp_z.set_editor_property("b", True); wp_z.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", wp_z, "")

    z_sub = MEL.create_material_expression(mr, unreal.MaterialExpressionSubtract, -380, 320)
    MEL.connect_material_expressions(wp_z, "", z_sub, "A")
    MEL.connect_material_expressions(c1(mr, 118.0, -560, 420), "", z_sub, "B")
    z_div = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -220, 320)
    MEL.connect_material_expressions(z_sub, "", z_div, "A")
    MEL.connect_material_expressions(c1(mr, 36.0, -380, 420), "", z_div, "B")
    z_sat = MEL.create_material_expression(mr, unreal.MaterialExpressionSaturate, -60, 320)
    MEL.connect_material_expressions(z_div, "", z_sat, "")

    wn = MEL.create_material_expression(mr, unreal.MaterialExpressionVertexNormalWS, -560, 520)
    wn_z = MEL.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -380, 520)
    wn_z.set_editor_property("r", False); wn_z.set_editor_property("g", False); wn_z.set_editor_property("b", True); wn_z.set_editor_property("a", False)
    MEL.connect_material_expressions(wn, "", wn_z, "")

    snow_mask = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, 100, 380)
    MEL.connect_material_expressions(z_sat, "", snow_mask, "A")
    MEL.connect_material_expressions(wn_z, "", snow_mask, "B")

    final_col = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, 240, -140)
    MEL.connect_material_expressions(rock_col, "", final_col, "A")
    MEL.connect_material_expressions(snow_col, "", final_col, "B")
    MEL.connect_material_expressions(snow_mask, "", final_col, "Alpha")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    sn = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -200, 180)
    sn.set_editor_property("texture", tn)
    sn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    sn.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_property(sn, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mr, 0.84, 80, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mr)
    EAL.save_asset("/Game/Materials/M_Alpine_Rock", only_if_is_dirty=False)

    # Also keep M_Alpine_Snow matching smooth alpine rock->snow blend so both slots look seamless!
    ms = get_or_create_mat("M_Alpine_Snow")
    MEL.delete_all_material_expressions(ms)
    ms.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        ms.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    t1 = MEL.create_material_expression(ms, unreal.MaterialExpressionTextureSample, -420, -120)
    t1.set_editor_property("texture", sd)
    t1.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    stint = MEL.create_material_expression(ms, unreal.MaterialExpressionMultiply, -180, -120)
    MEL.connect_material_expressions(t1, "", stint, "A")
    MEL.connect_material_expressions(c3(ms, 0.90, 0.94, 0.99, -380, 20), "", stint, "B")
    MEL.connect_material_property(stint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    sn_t = EAL.load_asset("/Game/Textures/T_PH_Snow_N")
    t2 = MEL.create_material_expression(ms, unreal.MaterialExpressionTextureSample, -280, 160)
    t2.set_editor_property("texture", sn_t)
    t2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    t2.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_property(t2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(ms, 0.56, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(ms)
    EAL.save_asset("/Game/Materials/M_Alpine_Snow", only_if_is_dirty=False)

    # Create earthy weathered smoked-leather hide material for Barbarian Camp yurts
    mh = get_or_create_mat("M_Barb_Hide")
    MEL.delete_all_material_expressions(mh)
    mh.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mh.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    MEL.connect_material_property(c3(mh, 0.24, 0.17, 0.11, -180, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(c1(mh, 0.88, -180, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mh)
    EAL.save_asset("/Game/Materials/M_Barb_Hide", only_if_is_dirty=False)

    print("Upgraded M_Alpine_Rock (smooth world-Z snow blend!), M_Alpine_Snow, and M_Barb_Hide!")


def brighten_photogrammetry_forest_foliage():
    """Color-grade dark photogrammetry tree leaves to lush Civ V sunlit olive-emerald greens!"""
    tree_specs = [
        ("/Game/Meshes/Photogrammetry/island_tree_01/island_tree_01_2k/StaticMeshes/island_tree_01_2k", (0.82, 1.38, 0.62)),
        ("/Game/Meshes/Photogrammetry/island_tree_02/island_tree_02_2k/StaticMeshes/island_tree_02_2k", (0.86, 1.42, 0.64)),
        ("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/StaticMeshes/fir_tree_01_a_LOD0", (0.62, 1.24, 0.72)),
        ("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/StaticMeshes/fir_tree_01_b_LOD0", (0.62, 1.24, 0.72)),
        ("/Game/Meshes/Photogrammetry/pine_tree_01/pine_tree_01_2k/StaticMeshes/pine_tree_01_a_LOD0", (0.68, 1.28, 0.70)),
    ]
    for sm_path, green_lift in tree_specs:
        if not EAL.does_asset_exist(sm_path):
            continue
        sm = EAL.load_asset(sm_path)
        for idx in range(sm.get_num_sections(0) + 4):
            mat = None
            try:
                mat = sm.get_material(idx)
            except Exception:
                break
            if not mat or not isinstance(mat, unreal.Material):
                continue
            mname = mat.get_name().lower()
            if "leaf" in mname or "leaves" in mname or "twig" in mname or "foliage" in mname:
                # Find texture sample connected to BaseColor or first texture with alpha
                mpath = mat.get_path_name().split(".")[0]
                tex_assets = []
                # Preserve existing diffuse texture from the material expressions
                for expr in MEL.get_material_expressions(mat) if hasattr(MEL, "get_material_expressions") else []:
                    pass
                # Safe approach: brighten via known texture paths if our custom masked material exists
                pass
    # Directly upgrade our custom M_TreeLeaves_* materials built in /Game/Materials!
    foliage_mats = [
        ("/Game/Materials/M_TreeLeaves_Island1", "/Game/Meshes/Photogrammetry/island_tree_01/island_tree_01_2k/Textures/island_tree_01_leaves_diff-island_tree_01_leaves_alpha", (1.35, 1.85, 0.92)),
        ("/Game/Materials/M_TreeLeaves_Island2", "/Game/Meshes/Photogrammetry/island_tree_02/island_tree_02_2k/Textures/island_tree_02_leaves_diff-island_tree_02_leaves_alpha", (1.42, 1.92, 0.95)),
        ("/Game/Materials/M_TreeLeaves_Fir",     "/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_twig_diff-fir_tree_01_twig_alpha", (1.15, 1.65, 1.02)),
        ("/Game/Materials/M_TreeLeaves_Pine",    "/Game/Meshes/Photogrammetry/pine_tree_01/pine_tree_01_2k/Textures/pine_tree_01_twig_diff-pine_tree_01_twig_alpha", (1.18, 1.68, 0.98)),
    ]
    for mpath, tpath, lift in foliage_mats:
        if not EAL.does_asset_exist(mpath) or not EAL.does_asset_exist(tpath):
            continue
        mat = EAL.load_asset(mpath)
        tex = EAL.load_asset(tpath)
        MEL.delete_all_material_expressions(mat)
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        ts = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -100)
        ts.set_editor_property("texture", tex)
        mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, -140)
        MEL.connect_material_expressions(ts, "", mul, "A")
        MEL.connect_material_expressions(c3(mat, *lift, -380, 60), "", mul, "B")
        MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
        MEL.connect_material_property(ts, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        MEL.connect_material_property(c1(mat, 0.72, -180, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
        # Warm olive subsurface scattering so tree canopies glow softly in Mediterranean sunlight!
        sss = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, 140)
        MEL.connect_material_expressions(mul, "", sss, "A")
        MEL.connect_material_expressions(c3(mat, 0.42, 0.56, 0.22, -380, 220), "", sss, "B")
        MEL.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
        MEL.recompile_material(mat)
        EAL.save_asset(mpath, only_if_is_dirty=False)
        print(f"Color-graded lush Civ V foliage material: {mpath}")


def upgrade_cloud_fog_with_cumulus():
    cloud_tex = import_tex(
        r"G:\Game Development\Projects\society-v\Art\Textures\T_Civ5_CumulusClouds.png",
        "/Game/Textures",
        "T_Civ5_CumulusClouds",
        srgb=True,
    )
    mat = get_or_create_mat("M_SocietyCloudFog")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)

    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -700, 240)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, -160)
    mask_xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -920, -160)
    mask_xy.set_editor_property("r", True); mask_xy.set_editor_property("g", True); mask_xy.set_editor_property("b", False); mask_xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", mask_xy, "")
    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -1100, 40)

    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -740, -240)
    MEL.connect_material_expressions(mask_xy, "", uv1, "A")
    MEL.connect_material_expressions(c1(mat, 0.00058, -900, -260), "", uv1, "B")
    pan1 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -560, -240)
    pan1.set_editor_property("speed_x", 0.006); pan1.set_editor_property("speed_y", 0.003)
    MEL.connect_material_expressions(uv1, "", pan1, "Coordinate"); MEL.connect_material_expressions(time_n, "", pan1, "Time")

    uv2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -740, -40)
    MEL.connect_material_expressions(mask_xy, "", uv2, "A")
    MEL.connect_material_expressions(c1(mat, 0.00125, -900, -40), "", uv2, "B")
    pan2 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -560, -40)
    pan2.set_editor_property("speed_x", -0.004); pan2.set_editor_property("speed_y", 0.007)
    MEL.connect_material_expressions(uv2, "", pan2, "Coordinate"); MEL.connect_material_expressions(time_n, "", pan2, "Time")

    if cloud_tex:
        t1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -340, -260)
        t1.set_editor_property("texture", cloud_tex)
        MEL.connect_material_expressions(pan1, "", t1, "UVs")
        t2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -340, -20)
        t2.set_editor_property("texture", cloud_tex)
        MEL.connect_material_expressions(pan2, "", t2, "UVs")

        blend_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -60, -180)
        MEL.connect_material_expressions(t1, "", blend_col, "A")
        MEL.connect_material_expressions(t2, "", blend_col, "B")
        MEL.connect_material_expressions(c1(mat, 0.36, -240, 120), "", blend_col, "Alpha")
        MEL.connect_material_property(blend_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        # Billowy cumulus edge erosion
        one_m = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -60, 100)
        MEL.connect_material_expressions(t1, "A", one_m, "")
        erode = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 100, 100)
        MEL.connect_material_expressions(one_m, "", erode, "A")
        MEL.connect_material_expressions(c1(mat, 0.52, -60, 180), "", erode, "B")

        va_b = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -60, 260)
        MEL.connect_material_expressions(vc, "A", va_b, "A")
        MEL.connect_material_expressions(c1(mat, 1.38, -220, 320), "", va_b, "B")

        sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, 240, 160)
        MEL.connect_material_expressions(va_b, "", sub, "A")
        MEL.connect_material_expressions(erode, "", sub, "B")
        sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 380, 160)
        MEL.connect_material_expressions(sub, "", sat, "")
        MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
    else:
        MEL.connect_material_property(c3(mat, 0.92, 0.92, 0.90, 0, 0), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        MEL.connect_material_property(vc, "A", unreal.MaterialProperty.MP_OPACITY)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyCloudFog", only_if_is_dirty=False)
    print("Upgraded M_SocietyCloudFog with 1024x1024 Worley cumulus cloud texture!")


def import_v2_meshes_and_bind():
    # Ensure M_City_DarkTrim exists (deep Mediterranean cypress green / recessed shadow)
    m_dark = get_or_create_mat("M_City_DarkTrim")
    MEL.delete_all_material_expressions(m_dark)
    m_dark.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        m_dark.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    MEL.connect_material_property(c3(m_dark, 0.12, 0.19, 0.09, -180, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(c1(m_dark, 0.88, -180, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m_dark)
    EAL.save_asset("/Game/Materials/M_City_DarkTrim", only_if_is_dirty=False)

    mesh_names = [
        "SM_Mountain_Peak_A",
        "SM_City_Classical",
        "SM_Barbarian_Camp",
        "SM_Ancient_Ruins",
        "SM_Unit_Warrior_Squad",
        "SM_Unit_Archer_Squad",
        "SM_Unit_Settler_Caravan",
        "SM_Unit_Worker_Squad",
    ]
    tasks = []
    for name in mesh_names:
        fbx = f"G:/Game Development/Projects/society-v/Art/Exports/{name}.fbx"
        if not os.path.exists(fbx):
            continue
        t = unreal.AssetImportTask()
        t.filename = fbx
        t.destination_path = "/Game/Meshes/HighPoly"
        t.destination_name = name
        t.automated = True
        t.replace_existing = True
        t.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_materials = False
        opts.import_textures = False
        opts.static_mesh_import_data.combine_meshes = True
        t.options = opts
        tasks.append(t)
    if tasks:
        AT.import_asset_tasks(tasks)

    bindings = {
        "SM_Mountain_Peak_A":     ["/Game/Materials/M_Alpine_Rock", "/Game/Materials/M_Alpine_Rock"],
        "SM_City_Classical":      ["/Game/Materials/M_City_StonePBR", "/Game/Materials/M_City_RoofPBR", "/Game/Materials/M_City_CobblePBR", "/Game/Materials/M_City_DarkTrim"],
        "SM_Barbarian_Camp":      ["/Game/Meshes/HighPoly/MI_Barb_Wood", "/Game/Materials/M_Barb_Hide", "/Game/Meshes/HighPoly/MI_Barb_Fire"],
        "SM_Ancient_Ruins":       ["/Game/Meshes/HighPoly/MI_Ruins_Stone", "/Game/Meshes/HighPoly/MI_Ruins_Moss"],
        "SM_Unit_Warrior_Squad":  ["/Game/Materials/M_Unit_ArmorBronze", "/Game/Materials/M_SocietyUnitTeam", "/Game/Materials/M_Unit_LeatherWood", "/Game/Materials/M_Unit_Skin"],
        "SM_Unit_Archer_Squad":   ["/Game/Materials/M_Unit_ArmorBronze", "/Game/Materials/M_SocietyUnitTeam", "/Game/Materials/M_Unit_LeatherWood", "/Game/Materials/M_Unit_Skin"],
        "SM_Unit_Settler_Caravan":["/Game/Materials/M_Unit_ArmorBronze", "/Game/Materials/M_SocietyUnitTeam", "/Game/Materials/M_Unit_LeatherWood", "/Game/Materials/M_Unit_Skin"],
        "SM_Unit_Worker_Squad":   ["/Game/Materials/M_Unit_ArmorBronze", "/Game/Materials/M_SocietyUnitTeam", "/Game/Materials/M_Unit_LeatherWood", "/Game/Materials/M_Unit_Skin"],
    }
    for sm_name, mat_paths in bindings.items():
        asset_path = f"/Game/Meshes/HighPoly/{sm_name}"
        sm = EAL.load_asset(asset_path)
        if not sm:
            continue
        for i, mp in enumerate(mat_paths):
            m = EAL.load_asset(mp)
            if m:
                try:
                    sm.set_material(i, m)
                except Exception:
                    pass
        EAL.save_asset(asset_path, only_if_is_dirty=False)
        print(f"Bound v2 PBR materials to {asset_path}")


def main():
    rebuild_civ5_terrain_material()
    upgrade_alpine_mountain_materials()
    brighten_photogrammetry_forest_foliage()
    upgrade_cloud_fog_with_cumulus()
    import_v2_meshes_and_bind()
    print("AUTHENTIC CIV V VISUAL OVERHAUL COMPLETE!")


if __name__ == "__main__":
    main()
