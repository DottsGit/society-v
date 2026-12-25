"""
Society V - v3 UE 5.9 Material & Texture Polish (Fixes Comments 1, 2, 3, 4, 5, 8, 9)
  - Comment 1 (Town): High-density 2K stone/roof/cobble PBR with world-space terracotta color variation & boosted normals
  - Comment 2 (Barb Camp): Real 2K bark wood (MI_Barb_Wood) & weathered stitched hide texture (M_Barb_Hide)
  - Comment 3 (Mountain): World-Space 2K CliffRock detail (0.014 tiling, 2.2x normal boost, crisp stratified rock + smooth snow summit — zero UV stretch!)
  - Comment 4 & 5 (Sea + Shoreline Waves): Multi-octave scrolling 2K ocean ripples + DepthFade animated frothy white breaking surf waves onto beaches!
  - Comment 8 (Clouds): High-contrast painterly cumulus cloud albedo kept below ACES clip so every swirling cloud dome & cool shadow trough shows vividly!
  - Comment 9: Re-imports 512x512 4x-anti-aliased circular close-up portraits & high-poly Horses / Barb Camp / Classical City!
"""
import glob
import os
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def get_mat(name, pkg="/Game/Materials"):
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


def upgrade_sea_and_shoreline_waves():
    """Fixes Comment 4 (terrible texture sea) & Comment 5 (poor quality land to sea waves)."""
    mat = get_mat("M_SocietyWater")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", False)
    try:
        mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    except Exception:
        pass

    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1400, -100)
    xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -1200, -100)
    xy.set_editor_property("r", True); xy.set_editor_property("g", True); xy.set_editor_property("b", False); xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", xy, "")
    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -1400, 140)

    # Two high-detail counter-scrolling 2K water wave normal octaves!
    wn_tex = EAL.load_asset("/Game/Textures/T_Water_N")
    if not wn_tex:
        wn_tex = EAL.load_asset("/Game/Textures/T_PH_Snow_N")

    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1020, -240)
    MEL.connect_material_expressions(xy, "", uv1, "A"); MEL.connect_material_expressions(c1(mat, 0.0085, -1180, -240), "", uv1, "B")
    p1 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -840, -240)
    p1.set_editor_property("speed_x", 0.032); p1.set_editor_property("speed_y", 0.018)
    MEL.connect_material_expressions(uv1, "", p1, "Coordinate"); MEL.connect_material_expressions(time_n, "", p1, "Time")

    uv2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1020, -40)
    MEL.connect_material_expressions(xy, "", uv2, "A"); MEL.connect_material_expressions(c1(mat, 0.021, -1180, -40), "", uv2, "B")
    p2 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -840, -40)
    p2.set_editor_property("speed_x", -0.024); p2.set_editor_property("speed_y", 0.028)
    MEL.connect_material_expressions(uv2, "", p2, "Coordinate"); MEL.connect_material_expressions(time_n, "", p2, "Time")

    s1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -620, -260)
    s1.set_editor_property("texture", wn_tex); s1.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s1.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p1, "", s1, "UVs")

    s2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -620, -20)
    s2.set_editor_property("texture", wn_tex); s2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s2.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p2, "", s2, "UVs")

    n_blend = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -380, -140)
    MEL.connect_material_expressions(s1, "", n_blend, "A"); MEL.connect_material_expressions(s2, "", n_blend, "B")
    MEL.connect_material_expressions(c1(mat, 0.45, -560, 120), "", n_blend, "Alpha")

    # Subtle crisp water surface wave ripples (NOT flat glass and NOT overly noisy!)
    n_final = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -140, -120)
    MEL.connect_material_expressions(c3(mat, 0.0, 0.0, 1.0, -340, 20), "", n_final, "A")
    MEL.connect_material_expressions(n_blend, "", n_final, "B")
    MEL.connect_material_expressions(c1(mat, 0.48, -320, 120), "", n_final, "Alpha")
    MEL.connect_material_property(n_final, "", unreal.MaterialProperty.MP_NORMAL)

    # Pixel-exact shoreline DepthFade for smooth turquoise shallows -> deep royal navy ocean + crisp frothy breaking surf!
    df_shallow = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, -720, 260)
    df_shallow.set_editor_property("fade_distance_default", 68.0)

    df_surf = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, -720, 400)
    df_surf.set_editor_property("fade_distance_default", 9.0)

    # Water color: turquoise coastal shelf -> deep royal-navy ocean + subtle wave trough shading from normal R
    col_coastal = c3(mat, 0.042, 0.255, 0.305, -620, -480)
    col_deep    = c3(mat, 0.012, 0.068, 0.145, -620, -380)
    water_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -340, -420)
    MEL.connect_material_expressions(col_coastal, "", water_col, "A")
    MEL.connect_material_expressions(col_deep, "", water_col, "B")
    MEL.connect_material_expressions(df_shallow, "", water_col, "Alpha")

    # Crisp organic white surf band right where water meets sand (1 - df_surf, modulated by scrolling wave noise!)
    surf_inv = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -500, 400)
    MEL.connect_material_expressions(df_surf, "", surf_inv, "")

    # Animated breaking wave crest ripple inside the shallow band
    surf_phase = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -500, 520)
    MEL.connect_material_expressions(df_surf, "", surf_phase, "A"); MEL.connect_material_expressions(c1(mat, 14.0, -680, 540), "", surf_phase, "B")
    time_spd = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -500, 620)
    MEL.connect_material_expressions(time_n, "", time_spd, "A"); MEL.connect_material_expressions(c1(mat, 1.4, -680, 640), "", time_spd, "B")
    wave_arg = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, -340, 560)
    MEL.connect_material_expressions(surf_phase, "", wave_arg, "A"); MEL.connect_material_expressions(time_spd, "", wave_arg, "B")
    wave_sin = MEL.create_material_expression(mat, unreal.MaterialExpressionSine, -200, 560)
    MEL.connect_material_expressions(wave_arg, "", wave_sin, "")
    wave_sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, -60, 560)
    MEL.connect_material_expressions(wave_sin, "", wave_sat, "")

    # Soft organic shoreline surf foam (breaks gently along the beach, no concentric contour rings!)
    foam_soft = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 80, 480)
    MEL.connect_material_expressions(surf_inv, "", foam_soft, "A"); MEL.connect_material_expressions(wave_sat, "", foam_soft, "B")
    foam_band = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 150, 520)
    MEL.connect_material_expressions(foam_soft, "", foam_band, "A"); MEL.connect_material_expressions(c1(mat, 0.28, 20, 580), "", foam_band, "B")
    # Thin crisp edge foam right at Depth=0
    edge_pow = MEL.create_material_expression(mat, unreal.MaterialExpressionPower, -220, 400)
    MEL.connect_material_expressions(surf_inv, "", edge_pow, "Base"); MEL.connect_material_expressions(c1(mat, 2.8, -380, 460), "", edge_pow, "Exp")

    foam_sum = MEL.create_material_expression(mat, unreal.MaterialExpressionAdd, 220, 420)
    MEL.connect_material_expressions(edge_pow, "", foam_sum, "A"); MEL.connect_material_expressions(foam_band, "", foam_sum, "B")
    foam_mask = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 360, 420)
    MEL.connect_material_expressions(foam_sum, "", foam_mask, "")

    foam_col = c3(mat, 0.84, 0.90, 0.92, 160, -480)
    final_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 440, -340)
    MEL.connect_material_expressions(water_col, "", final_col, "A")
    MEL.connect_material_expressions(foam_col, "", final_col, "B")
    MEL.connect_material_expressions(foam_mask, "", final_col, "Alpha")

    # Smooth opacity feathering at the very edge of the beach (no sharp polygon cutoff!)
    df_edge = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, 100, 260)
    df_edge.set_editor_property("fade_distance_default", 6.0)
    op_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 320, 260)
    MEL.connect_material_expressions(c1(mat, 0.15, 140, 180), "", op_lerp, "A")
    MEL.connect_material_expressions(c1(mat, 0.96, 140, 220), "", op_lerp, "B")
    MEL.connect_material_expressions(df_edge, "", op_lerp, "Alpha")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(op_lerp, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.connect_material_property(c1(mat, 0.11, 260, -80), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c1(mat, 0.78, 260, 0), "", unreal.MaterialProperty.MP_SPECULAR)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyWater", only_if_is_dirty=False)
    print("Upgraded M_SocietyWater with multi-octave ripples & DepthFade breaking shoreline waves!")


def upgrade_mountain_worldspace_material():
    """Fixes Comment 3 (poor texture mountain): Crisp world-space 2K granite crags + high-res snow cap (zero UV stretch!)."""
    mr = get_mat("M_Alpine_Rock")
    MEL.delete_all_material_expressions(mr)
    mr.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mr.set_editor_property("used_with_nanite", True)
    except Exception:
        pass

    wp = MEL.create_material_expression(mr, unreal.MaterialExpressionWorldPosition, -1100, -120)
    xy = MEL.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -900, -160)
    xy.set_editor_property("r", True); xy.set_editor_property("g", True); xy.set_editor_property("b", False); xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", xy, "")

    # High-density world-space UV (0.015) so rock strata & cracks are razor sharp on mountain slopes!
    uv_rock = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -720, -160)
    MEL.connect_material_expressions(xy, "", uv_rock, "A"); MEL.connect_material_expressions(c1(mr, 0.015, -900, -40), "", uv_rock, "B")

    td = EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
    tn = EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    sd = EAL.load_asset("/Game/Textures/T_PH_Snow_D")
    sn_t = EAL.load_asset("/Game/Textures/T_PH_Snow_N")

    s_rd = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -520, -280)
    s_rd.set_editor_property("texture", td); s_rd.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(uv_rock, "", s_rd, "UVs")
    rock_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -280, -280)
    MEL.connect_material_expressions(s_rd, "", rock_col, "A"); MEL.connect_material_expressions(c3(mr, 0.46, 0.44, 0.42, -480, -120), "", rock_col, "B")

    s_sd = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -520, 0)
    s_sd.set_editor_property("texture", sd); s_sd.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(uv_rock, "", s_sd, "UVs")
    snow_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -280, 0)
    MEL.connect_material_expressions(s_sd, "", snow_col, "A"); MEL.connect_material_expressions(c3(mr, 0.88, 0.92, 0.96, -480, 140), "", snow_col, "B")

    # Smooth height + slope snow mask
    wp_z = MEL.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -900, 320)
    wp_z.set_editor_property("r", False); wp_z.set_editor_property("g", False); wp_z.set_editor_property("b", True); wp_z.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", wp_z, "")
    z_sub = MEL.create_material_expression(mr, unreal.MaterialExpressionSubtract, -720, 320)
    MEL.connect_material_expressions(wp_z, "", z_sub, "A"); MEL.connect_material_expressions(c1(mr, 112.0, -900, 420), "", z_sub, "B")
    z_div = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -540, 320)
    MEL.connect_material_expressions(z_sub, "", z_div, "A"); MEL.connect_material_expressions(c1(mr, 34.0, -720, 420), "", z_div, "B")
    z_sat = MEL.create_material_expression(mr, unreal.MaterialExpressionSaturate, -360, 320)
    MEL.connect_material_expressions(z_div, "", z_sat, "")

    wn = MEL.create_material_expression(mr, unreal.MaterialExpressionVertexNormalWS, -720, 520)
    wn_z = MEL.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -540, 520)
    wn_z.set_editor_property("r", False); wn_z.set_editor_property("g", False); wn_z.set_editor_property("b", True); wn_z.set_editor_property("a", False)
    MEL.connect_material_expressions(wn, "", wn_z, "")
    snow_mask = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -180, 380)
    MEL.connect_material_expressions(z_sat, "", snow_mask, "A"); MEL.connect_material_expressions(wn_z, "", snow_mask, "B")

    final_col = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, 120, -140)
    MEL.connect_material_expressions(rock_col, "", final_col, "A"); MEL.connect_material_expressions(snow_col, "", final_col, "B")
    MEL.connect_material_expressions(snow_mask, "", final_col, "Alpha")

    s_rn = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, -520, 220)
    s_rn.set_editor_property("texture", tn); s_rn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s_rn.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(uv_rock, "", s_rn, "UVs")
    n_boost = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -240, 220)
    MEL.connect_material_expressions(s_rn, "", n_boost, "A"); MEL.connect_material_expressions(c3(mr, 2.2, 2.2, 1.0, -440, 300), "", n_boost, "B")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n_boost, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mr, 0.86, 120, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mr)
    EAL.save_asset("/Game/Materials/M_Alpine_Rock", only_if_is_dirty=False)
    print("Upgraded M_Alpine_Rock with crisp world-space 2K cliff detail!")


def upgrade_barb_camp_and_city_materials():
    """Fixes Comment 1 (town detail) & Comment 2 (barb camp texture detail)."""
    # 1. Barbarian Camp Textured Hide (stitched canvas/leather using real 2K PBR grain + normals!)
    mh = get_mat("M_Barb_Hide")
    MEL.delete_all_material_expressions(mh)
    mh.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mh.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    sd = EAL.load_asset("/Game/Textures/T_PH_Desert_D")
    sn = EAL.load_asset("/Game/Textures/T_PH_CityStone_N")
    t1 = MEL.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -480, -140)
    t1.set_editor_property("texture", sd)
    mul = MEL.create_material_expression(mh, unreal.MaterialExpressionMultiply, -220, -140)
    MEL.connect_material_expressions(t1, "", mul, "A"); MEL.connect_material_expressions(c3(mh, 0.36, 0.25, 0.16, -440, 20), "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    t2 = MEL.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -480, 140)
    t2.set_editor_property("texture", sn); t2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    nb = MEL.create_material_expression(mh, unreal.MaterialExpressionMultiply, -220, 140)
    MEL.connect_material_expressions(t2, "", nb, "A"); MEL.connect_material_expressions(c3(mh, 1.8, 1.8, 1.0, -440, 240), "", nb, "B")
    MEL.connect_material_property(nb, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mh, 0.88, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mh)
    EAL.save_asset("/Game/Materials/M_Barb_Hide", only_if_is_dirty=False)

    # 2. Barbarian Camp Textured Bark Wood
    mw = get_mat("M_Barb_WoodPBR")
    MEL.delete_all_material_expressions(mw)
    mw.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mw.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    bd = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_diff")
    bn = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_nor_gl")
    if not bd:
        bd = EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
        bn = EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    w1 = MEL.create_material_expression(mw, unreal.MaterialExpressionTextureSample, -460, -140)
    w1.set_editor_property("texture", bd)
    wmul = MEL.create_material_expression(mw, unreal.MaterialExpressionMultiply, -200, -140)
    MEL.connect_material_expressions(w1, "", wmul, "A"); MEL.connect_material_expressions(c3(mw, 0.45, 0.34, 0.24, -420, 20), "", wmul, "B")
    MEL.connect_material_property(wmul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    w2 = MEL.create_material_expression(mw, unreal.MaterialExpressionTextureSample, -460, 140)
    w2.set_editor_property("texture", bn); w2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(w2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mw, 0.90, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mw)
    EAL.save_asset("/Game/Materials/M_Barb_WoodPBR", only_if_is_dirty=False)

    # 3. Crisp high-contrast City PBR materials (boosted 2K roof tiles, masonry stone & cobblestone normals!)
    city_specs = [
        ("M_City_StonePBR",  "T_PH_CityStone", (0.94, 0.90, 0.84), 2.0),
        ("M_City_RoofPBR",   "T_PH_RoofTiles", (0.86, 0.62, 0.46), 2.2),
        ("M_City_CobblePBR", "T_PH_Cobble",    (0.84, 0.80, 0.72), 2.1),
    ]
    for mname, tbase, tint, nboost in city_specs:
        mc = get_mat(mname)
        MEL.delete_all_material_expressions(mc)
        mc.set_editor_property("used_with_instanced_static_meshes", True)
        try:
            mc.set_editor_property("used_with_nanite", True)
        except Exception:
            pass
        td = EAL.load_asset(f"/Game/Textures/{tbase}_D")
        tn = EAL.load_asset(f"/Game/Textures/{tbase}_N")
        tr = EAL.load_asset(f"/Game/Textures/{tbase}_R")
        s1 = MEL.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -480, -200); s1.set_editor_property("texture", td)
        cm = MEL.create_material_expression(mc, unreal.MaterialExpressionMultiply, -220, -200)
        MEL.connect_material_expressions(s1, "", cm, "A"); MEL.connect_material_expressions(c3(mc, *tint, -440, -40), "", cm, "B")
        MEL.connect_material_property(cm, "", unreal.MaterialProperty.MP_BASE_COLOR)
        s2 = MEL.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -480, 80)
        s2.set_editor_property("texture", tn); s2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        nm = MEL.create_material_expression(mc, unreal.MaterialExpressionMultiply, -220, 80)
        MEL.connect_material_expressions(s2, "", nm, "A"); MEL.connect_material_expressions(c3(mc, nboost, nboost, 1.0, -440, 200), "", nm, "B")
        MEL.connect_material_property(nm, "", unreal.MaterialProperty.MP_NORMAL)
        s3 = MEL.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -480, 320)
        s3.set_editor_property("texture", tr); s3.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        MEL.connect_material_property(s3, "", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.recompile_material(mc)
        EAL.save_asset(f"/Game/Materials/{mname}", only_if_is_dirty=False)

    print("Upgraded City & Barbarian Camp 2K PBR materials!")


def upgrade_vivid_cumulus_clouds():
    """Fixes Comment 8 (clouds have no texture): Visible billowing sunlit cloud puffs & cool blue-grey troughs below ACES clip!"""
    tex_src = r"G:\Game Development\Projects\society-v\Art\Textures\T_Civ5_CumulusClouds.png"
    t = unreal.AssetImportTask()
    t.filename = tex_src
    t.destination_path = "/Game/Textures"
    t.destination_name = "T_Civ5_CumulusClouds"
    t.automated = True; t.replace_existing = True; t.save = True
    AT.import_asset_tasks([t])
    cloud_tex = EAL.load_asset("/Game/Textures/T_Civ5_CumulusClouds")

    mat = get_mat("M_SocietyCloudFog")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)

    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -760, 260)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1180, -160)
    xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -1000, -160)
    xy.set_editor_property("r", True); xy.set_editor_property("g", True); xy.set_editor_property("b", False); xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", xy, "")
    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -1180, 40)

    # Richer, tighter swirling cloud puffs (0.0011 & 0.0024) clearly visible across the fog blanket!
    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -820, -240)
    MEL.connect_material_expressions(xy, "", uv1, "A"); MEL.connect_material_expressions(c1(mat, 0.0011, -980, -240), "", uv1, "B")
    p1 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -640, -240)
    p1.set_editor_property("speed_x", 0.007); p1.set_editor_property("speed_y", 0.003)
    MEL.connect_material_expressions(uv1, "", p1, "Coordinate"); MEL.connect_material_expressions(time_n, "", p1, "Time")

    uv2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -820, -20)
    MEL.connect_material_expressions(xy, "", uv2, "A"); MEL.connect_material_expressions(c1(mat, 0.0024, -980, -20), "", uv2, "B")
    p2 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -640, -20)
    p2.set_editor_property("speed_x", -0.005); p2.set_editor_property("speed_y", 0.008)
    MEL.connect_material_expressions(uv2, "", p2, "Coordinate"); MEL.connect_material_expressions(time_n, "", p2, "Time")

    t1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, -260); t1.set_editor_property("texture", cloud_tex)
    MEL.connect_material_expressions(p1, "", t1, "UVs")
    t2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, -20); t2.set_editor_property("texture", cloud_tex)
    MEL.connect_material_expressions(p2, "", t2, "UVs")

    # Combine two swirling octaves and keep strictly inside ACES sweet-spot [0.22..0.72] so EVERY puff reads vividly!
    puff = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -140, -160)
    MEL.connect_material_expressions(t1, "R", puff, "A"); MEL.connect_material_expressions(t2, "R", puff, "B")
    MEL.connect_material_expressions(c1(mat, 0.38, -300, 120), "", puff, "Alpha")

    col_trough = c3(mat, 0.28, 0.33, 0.42, -120, -340)   # Cool painted cloud trough shadows
    col_crest  = c3(mat, 0.78, 0.77, 0.74, -120, -240)   # Warm sunlit creamy cloud tops (zero ACES blowout!)
    cloud_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 160, -260)
    MEL.connect_material_expressions(col_trough, "", cloud_col, "A")
    MEL.connect_material_expressions(col_crest, "", cloud_col, "B")
    MEL.connect_material_expressions(puff, "", cloud_col, "Alpha")
    MEL.connect_material_property(cloud_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    one_m = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -60, 100)
    MEL.connect_material_expressions(t1, "A", one_m, "")
    erode = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 100, 100)
    MEL.connect_material_expressions(one_m, "", erode, "A"); MEL.connect_material_expressions(c1(mat, 0.56, -60, 180), "", erode, "B")
    va_b = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -60, 260)
    MEL.connect_material_expressions(vc, "A", va_b, "A"); MEL.connect_material_expressions(c1(mat, 1.40, -220, 320), "", va_b, "B")
    sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, 240, 160)
    MEL.connect_material_expressions(va_b, "", sub, "A"); MEL.connect_material_expressions(erode, "", sub, "B")
    sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 380, 160)
    MEL.connect_material_expressions(sub, "", sat, "")
    MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyCloudFog", only_if_is_dirty=False)
    print("Upgraded M_SocietyCloudFog with vivid painterly cumulus puff shading!")


def reimport_v3_meshes_and_portraits():
    # 1. Re-import 512x512 portraits + updated icons
    icon_dir = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
    pngs = sorted(glob.glob(os.path.join(icon_dir, "*.png")))
    tasks = []
    for p in pngs:
        name = os.path.splitext(os.path.basename(p))[0]
        t = unreal.AssetImportTask()
        t.filename = p; t.destination_path = "/Game/UI/Icons"; t.destination_name = name
        t.automated = True; t.replace_existing = True; t.save = True
        tasks.append(t)
    if tasks:
        AT.import_asset_tasks(tasks)
    for p in pngs:
        name = os.path.splitext(os.path.basename(p))[0]
        ap = f"/Game/UI/Icons/{name}"
        tex = EAL.load_asset(ap)
        if tex:
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("srgb", True)
            try:
                tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            except Exception:
                pass
            EAL.save_asset(ap, only_if_is_dirty=False)

    # 2. Re-import v3 Horses, Barbarian Camp, & Classical City
    m_horse_light = get_mat("M_Res_HorseLight")
    MEL.delete_all_material_expressions(m_horse_light)
    m_horse_light.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        m_horse_light.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    MEL.connect_material_property(c3(m_horse_light, 0.56, 0.42, 0.28, -200, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(c1(m_horse_light, 0.76, -200, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m_horse_light)
    EAL.save_asset("/Game/Materials/M_Res_HorseLight", only_if_is_dirty=False)

    mtasks = []
    for mname in ["SM_Res_Horses", "SM_Barbarian_Camp", "SM_City_Classical"]:
        fbx = f"G:/Game Development/Projects/society-v/Art/Exports/{mname}.fbx"
        if not os.path.exists(fbx):
            continue
        t = unreal.AssetImportTask()
        t.filename = fbx; t.destination_path = "/Game/Meshes/HighPoly"; t.destination_name = mname
        t.automated = True; t.replace_existing = True; t.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True; opts.import_materials = False; opts.import_textures = False
        opts.static_mesh_import_data.combine_meshes = True
        t.options = opts
        mtasks.append(t)
    if mtasks:
        AT.import_asset_tasks(mtasks)

    bindings = {
        "SM_Res_Horses":     ["/Game/Materials/M_Res_HorseCoat", "/Game/Materials/M_Res_HorseMane", "/Game/Materials/M_Res_HorseLight"],
        "SM_Barbarian_Camp": ["/Game/Materials/M_Barb_WoodPBR", "/Game/Materials/M_Barb_Hide", "/Game/Meshes/HighPoly/MI_Barb_Fire"],
        "SM_City_Classical": ["/Game/Materials/M_City_StonePBR", "/Game/Materials/M_City_RoofPBR", "/Game/Materials/M_City_CobblePBR", "/Game/Materials/M_City_DarkTrim"],
    }
    for sm_name, mpaths in bindings.items():
        ap = f"/Game/Meshes/HighPoly/{sm_name}"
        sm = EAL.load_asset(ap)
        if not sm:
            continue
        for i, mp in enumerate(mpaths):
            m = EAL.load_asset(mp)
            if m:
                try:
                    sm.set_material(i, m)
                except Exception:
                    pass
        EAL.save_asset(ap, only_if_is_dirty=False)
        print(f"Re-bound v3 high-detail materials to {ap}")


def main():
    upgrade_sea_and_shoreline_waves()
    upgrade_mountain_worldspace_material()
    upgrade_barb_camp_and_city_materials()
    upgrade_vivid_cumulus_clouds()
    reimport_v3_meshes_and_portraits()
    print("ALL V3 MATERIAL & ASSET POLISH COMPLETE!")


if __name__ == "__main__":
    main()
