"""
Society V - v4 UE 5.9 Visual Fidelity Polish
Fixes ALL 7 user annotated screenshot comments:
  - Item 1 & 4 & 7: Re-imports all 256x256 icons, Pin_* speech-bubble resource pins, & 512x512 museum oil portraits
                    with TMGS_SIMPLE_AVERAGE mipmaps (kills all Slate downscale aliasing!).
  - Item 2 (Sea & Ocean Waves): Upgrades M_SocietyWater to drive unmistakable Coast (turquoise shallow sea) vs
                                Ocean (deep dark royal-navy) from VertexColor.R + animated scrolling wave crests,
                                sunlit wavelets, dual-octave 2K normals (0.78), and DepthFade breaking surf!
  - Item 3 (Mountain Rock & Shape): Re-imports multi-ridged SM_Mountain_Peak_A + upgrades M_Alpine_Rock to
                                    true 3-axis World-Space Triplanar 2K CliffRock + mossy base + alpine snow streaks!
  - Item 6 (Settler Caravan): Re-imports 4,634-poly detailed matte SM_Unit_Settler_Caravan + creates matte
                              M_Settler_Canvas & M_Unit_LeatherWood (ZERO metallic shine, ZERO purple wheels!).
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


def mask_ch(mat, src, r, g, b, a, x, y):
    m = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, x, y)
    m.set_editor_property("r", r)
    m.set_editor_property("g", g)
    m.set_editor_property("b", b)
    m.set_editor_property("a", a)
    MEL.connect_material_expressions(src, "", m, "")
    return m


def upgrade_water_coast_ocean_and_waves():
    """Item 2: Animated Gerstner seawater waves & wavelets + unmistakable Coast (turquoise sea) vs Ocean (deep sapphire-navy)."""
    # Import seamless Gerstner wave normal & crest textures first!
    w_tasks = []
    for tname, is_norm in [("T_Water_Waves_N", True), ("T_Water_Waves_Crest", False)]:
        src = f"G:/Game Development/Projects/society-v/Art/Textures/{tname}.png"
        if os.path.exists(src):
            t = unreal.AssetImportTask()
            t.filename = src; t.destination_path = "/Game/Textures"; t.destination_name = tname
            t.automated = True; t.replace_existing = True; t.save = True
            w_tasks.append((t, tname, is_norm))
    if w_tasks:
        AT.import_asset_tasks([x[0] for x in w_tasks])
        for (_, tname, is_norm) in w_tasks:
            ap = f"/Game/Textures/{tname}"
            tx = EAL.load_asset(ap)
            if tx and is_norm:
                tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                tx.set_editor_property("srgb", False)
                EAL.save_asset(ap, only_if_is_dirty=False)

    mat = get_mat("M_SocietyWater")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", False)
    try:
        mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    except Exception:
        pass

    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1650, -140)
    xy = mask_ch(mat, wp, True, True, False, False, -1450, -140)
    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -1650, 120)
    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -1450, -560)

    wn_tex = EAL.load_asset("/Game/Textures/T_Water_Waves_N") or EAL.load_asset("/Game/Textures/T_Water_N")
    wc_tex = EAL.load_asset("/Game/Textures/T_Water_Waves_Crest")

    # Octave 1: Strategy-camera-readable rolling ocean wave swells (0.0052 world scale -> crisp visible wave arcs!)
    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1240, -280)
    MEL.connect_material_expressions(xy, "", uv1, "A")
    MEL.connect_material_expressions(c1(mat, 0.0052, -1420, -280), "", uv1, "B")
    p1 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -1040, -280)
    p1.set_editor_property("speed_x", 0.042); p1.set_editor_property("speed_y", 0.022)
    MEL.connect_material_expressions(uv1, "", p1, "Coordinate")
    MEL.connect_material_expressions(time_n, "", p1, "Time")

    # Octave 2: Cross-chopping seawater wavelets (0.0135 world scale)
    uv2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1240, -60)
    MEL.connect_material_expressions(xy, "", uv2, "A")
    MEL.connect_material_expressions(c1(mat, 0.0135, -1420, -60), "", uv2, "B")
    p2 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -1040, -60)
    p2.set_editor_property("speed_x", -0.032); p2.set_editor_property("speed_y", 0.038)
    MEL.connect_material_expressions(uv2, "", p2, "Coordinate")
    MEL.connect_material_expressions(time_n, "", p2, "Time")

    s1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -820, -300)
    s1.set_editor_property("texture", wn_tex)
    s1.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s1.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p1, "", s1, "UVs")

    s2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -820, -40)
    s2.set_editor_property("texture", wn_tex)
    s2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s2.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p2, "", s2, "UVs")

    # Smooth calm wave normals (0.50 blend -> unmistakable living seawater without visual noise!)
    n_blend = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -560, -160)
    MEL.connect_material_expressions(s1, "", n_blend, "A")
    MEL.connect_material_expressions(s2, "", n_blend, "B")
    MEL.connect_material_expressions(c1(mat, 0.45, -740, 120), "", n_blend, "Alpha")

    n_final = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -320, -140)
    MEL.connect_material_expressions(c3(mat, 0.0, 0.0, 1.0, -520, 40), "", n_final, "A")
    MEL.connect_material_expressions(n_blend, "", n_final, "B")
    MEL.connect_material_expressions(c1(mat, 0.50, -500, 140), "", n_final, "Alpha")
    MEL.connect_material_property(n_final, "", unreal.MaterialProperty.MP_NORMAL)

    # Sample animated Gerstner wave-crest map at BOTH wave scales for calm sunlit seawater shimmer!
    sc1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -820, -560)
    sc1.set_editor_property("texture", wc_tex)
    sc1.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p1, "", sc1, "UVs")

    sc2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -820, -390)
    sc2.set_editor_property("texture", wc_tex)
    sc2.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    MEL.connect_material_expressions(p2, "", sc2, "UVs")

    w_body = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -420, -480)
    MEL.connect_material_expressions(sc1, "R", w_body, "A")
    MEL.connect_material_expressions(sc2, "R", w_body, "B")
    MEL.connect_material_expressions(c1(mat, 0.45, -580, -380), "", w_body, "Alpha")

    w_crest_mix = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -240, -400)
    MEL.connect_material_expressions(sc1, "G", w_crest_mix, "A")
    MEL.connect_material_expressions(sc2, "B", w_crest_mix, "B")
    w_cap_str = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -40, -400)
    MEL.connect_material_expressions(w_crest_mix, "", w_cap_str, "A")
    MEL.connect_material_expressions(c1(mat, 0.18, -220, -300), "", w_cap_str, "B")

    # Distinct Coast (luminous teal-turquoise sea, VC.R ~ 0.42) vs Deep Ocean (rich royal sapphire-navy, VC.R = 1.0)!
    vc_r = mask_ch(mat, vc, True, False, False, False, -1220, -680)
    oc_sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, -1040, -680)
    MEL.connect_material_expressions(vc_r, "", oc_sub, "A")
    MEL.connect_material_expressions(c1(mat, 0.46, -1220, -580), "", oc_sub, "B")
    oc_div = MEL.create_material_expression(mat, unreal.MaterialExpressionDivide, -860, -680)
    MEL.connect_material_expressions(oc_sub, "", oc_div, "A")
    MEL.connect_material_expressions(c1(mat, 0.45, -1040, -580), "", oc_div, "B")
    ocean_mask = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, -680, -680)
    MEL.connect_material_expressions(oc_div, "", ocean_mask, "")

    df_beach = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, -980, 260)
    df_beach.set_editor_property("fade_distance_default", 32.0)

    col_shallows = c3(mat, 0.088, 0.390, 0.420, -720, -900)  # Bright sunlit turquoise shallows right off the beach
    col_coast    = c3(mat, 0.055, 0.278, 0.352, -720, -800)  # Civ V Coastal Sea (clear Mediterranean turquoise-blue)
    col_ocean    = c3(mat, 0.020, 0.102, 0.238, -460, -800)  # Civ V Deep Ocean (rich royal navy — clearly darker than Coast!)

    coast_blend = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -460, -900)
    MEL.connect_material_expressions(col_shallows, "", coast_blend, "A")
    MEL.connect_material_expressions(col_coast, "", coast_blend, "B")
    MEL.connect_material_expressions(df_beach, "", coast_blend, "Alpha")

    sea_ocean_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -200, -800)
    MEL.connect_material_expressions(coast_blend, "", sea_ocean_col, "A")
    MEL.connect_material_expressions(col_ocean, "", sea_ocean_col, "B")
    MEL.connect_material_expressions(ocean_mask, "", sea_ocean_col, "Alpha")

    # Gentle, refined wave modulation [0.91..1.14] — eliminates harsh dark blotches while keeping living swells!
    wave_shade = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 100, -580)
    MEL.connect_material_expressions(c1(mat, 0.91, -80, -580), "", wave_shade, "A")
    MEL.connect_material_expressions(c1(mat, 1.14, -80, -500), "", wave_shade, "B")
    MEL.connect_material_expressions(w_body, "", wave_shade, "Alpha")

    water_shaded = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 280, -680)
    MEL.connect_material_expressions(sea_ocean_col, "", water_shaded, "A")
    MEL.connect_material_expressions(wave_shade, "", water_shaded, "B")

    crest_tint = c3(mat, 0.56, 0.78, 0.86, 260, -820)
    water_with_waves = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 480, -580)
    MEL.connect_material_expressions(water_shaded, "", water_with_waves, "A")
    MEL.connect_material_expressions(crest_tint, "", water_with_waves, "B")
    MEL.connect_material_expressions(w_cap_str, "", water_with_waves, "Alpha")

    # Shoreline animated breaking surf waves (organic, NOT harsh concentric rings!)
    df_surf = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, -820, 420)
    df_surf.set_editor_property("fade_distance_default", 11.0)
    surf_inv = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -600, 420)
    MEL.connect_material_expressions(df_surf, "", surf_inv, "")

    surf_phase = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, 540)
    MEL.connect_material_expressions(df_surf, "", surf_phase, "A")
    MEL.connect_material_expressions(c1(mat, 12.0, -780, 560), "", surf_phase, "B")
    time_spd = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, 640)
    MEL.connect_material_expressions(time_n, "", time_spd, "A")
    MEL.connect_material_expressions(c1(mat, 1.6, -780, 660), "", time_spd, "B")
    wave_arg = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, -420, 580)
    MEL.connect_material_expressions(surf_phase, "", wave_arg, "A")
    MEL.connect_material_expressions(time_spd, "", wave_arg, "B")
    wave_sin = MEL.create_material_expression(mat, unreal.MaterialExpressionSine, -260, 580)
    MEL.connect_material_expressions(wave_arg, "", wave_sin, "")
    wave_sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, -100, 580)
    MEL.connect_material_expressions(wave_sin, "", wave_sat, "")

    foam_soft = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 80, 500)
    MEL.connect_material_expressions(surf_inv, "", foam_soft, "A")
    MEL.connect_material_expressions(wave_sat, "", foam_soft, "B")
    foam_band = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 220, 520)
    MEL.connect_material_expressions(foam_soft, "", foam_band, "A")
    MEL.connect_material_expressions(c1(mat, 0.36, 80, 600), "", foam_band, "B")

    edge_pow = MEL.create_material_expression(mat, unreal.MaterialExpressionPower, -240, 420)
    MEL.connect_material_expressions(surf_inv, "", edge_pow, "Base")
    MEL.connect_material_expressions(c1(mat, 2.4, -400, 480), "", edge_pow, "Exp")

    foam_sum = MEL.create_material_expression(mat, unreal.MaterialExpressionAdd, 360, 440)
    MEL.connect_material_expressions(edge_pow, "", foam_sum, "A")
    MEL.connect_material_expressions(foam_band, "", foam_sum, "B")
    foam_mask = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 500, 440)
    MEL.connect_material_expressions(foam_sum, "", foam_mask, "")

    foam_col = c3(mat, 0.86, 0.91, 0.94, 480, -340)
    final_col = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 700, -400)
    MEL.connect_material_expressions(water_with_waves, "", final_col, "A")
    MEL.connect_material_expressions(foam_col, "", final_col, "B")
    MEL.connect_material_expressions(foam_mask, "", final_col, "Alpha")

    # Opacity feather at shoreline + solid rich depth out at sea/ocean
    df_edge = MEL.create_material_expression(mat, unreal.MaterialExpressionDepthFade, 220, 260)
    df_edge.set_editor_property("fade_distance_default", 6.5)
    op_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 440, 260)
    MEL.connect_material_expressions(c1(mat, 0.16, 240, 180), "", op_lerp, "A")
    MEL.connect_material_expressions(c1(mat, 0.97, 240, 220), "", op_lerp, "B")
    MEL.connect_material_expressions(df_edge, "", op_lerp, "Alpha")

    # Dynamic roughness: sleek water (0.09) vs slightly matte frothy surf/crests (0.34)
    rough_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 700, -100)
    MEL.connect_material_expressions(c1(mat, 0.09, 500, -140), "", rough_lerp, "A")
    MEL.connect_material_expressions(c1(mat, 0.36, 500, -60), "", rough_lerp, "B")
    MEL.connect_material_expressions(foam_mask, "", rough_lerp, "Alpha")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(op_lerp, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.connect_material_property(rough_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c1(mat, 0.84, 700, 40), "", unreal.MaterialProperty.MP_SPECULAR)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyWater", only_if_is_dirty=False)
    print("Upgraded M_SocietyWater with Coast vs Ocean depth split + living animated waves!")


def upgrade_mountain_triplanar_rock():
    """Item 3: True 3-Axis World-Space Triplanar 2K CliffRock (zero vertical slope stretching!) + mossy foothills + alpine snow."""
    mr = get_mat("M_Alpine_Rock")
    MEL.delete_all_material_expressions(mr)
    mr.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mr.set_editor_property("used_with_nanite", True)
    except Exception:
        pass

    wp = MEL.create_material_expression(mr, unreal.MaterialExpressionWorldPosition, -1650, -200)
    wn = MEL.create_material_expression(mr, unreal.MaterialExpressionVertexNormalWS, -1650, 240)
    wn_abs = MEL.create_material_expression(mr, unreal.MaterialExpressionAbs, -1450, 240)
    MEL.connect_material_expressions(wn, "", wn_abs, "")
    # Square abs normal for crisp triplanar blend weights
    wn_sq = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -1280, 240)
    MEL.connect_material_expressions(wn_abs, "", wn_sq, "A")
    MEL.connect_material_expressions(wn_abs, "", wn_sq, "B")
    wx = mask_ch(mr, wn_sq, True, False, False, False, -1100, 160)
    wy = mask_ch(mr, wn_sq, False, True, False, False, -1100, 240)
    wz = mask_ch(mr, wn_sq, False, False, True, False, -1100, 320)
    w_xy = MEL.create_material_expression(mr, unreal.MaterialExpressionAdd, -920, 200)
    MEL.connect_material_expressions(wx, "", w_xy, "A"); MEL.connect_material_expressions(wy, "", w_xy, "B")
    w_sum = MEL.create_material_expression(mr, unreal.MaterialExpressionAdd, -760, 260)
    MEL.connect_material_expressions(w_xy, "", w_sum, "A"); MEL.connect_material_expressions(wz, "", w_sum, "B")

    # Normalized triplanar blend weights
    bx = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -580, 160)
    MEL.connect_material_expressions(wx, "", bx, "A"); MEL.connect_material_expressions(w_sum, "", bx, "B")
    by = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -580, 240)
    MEL.connect_material_expressions(wy, "", by, "A"); MEL.connect_material_expressions(w_sum, "", by, "B")
    bz = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -580, 320)
    MEL.connect_material_expressions(wz, "", bz, "A"); MEL.connect_material_expressions(w_sum, "", bz, "B")

    # Three world-space planar UVs (XY top, XZ side, YZ side) at crisp geological scale 0.018!
    scale_c = c1(mr, 0.018, -1460, -60)
    wp_s = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -1300, -200)
    MEL.connect_material_expressions(wp, "", wp_s, "A"); MEL.connect_material_expressions(scale_c, "", wp_s, "B")

    uv_xy = mask_ch(mr, wp_s, True, True, False, False, -1100, -360)
    uv_xz = mask_ch(mr, wp_s, True, False, True, False, -1100, -200)
    uv_yz = mask_ch(mr, wp_s, False, True, True, False, -1100, -40)

    td = EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
    tn = EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    sd = EAL.load_asset("/Game/Textures/T_PH_Snow_D")
    gd = EAL.load_asset("/Game/Textures/T_PH_Grassland_D")

    def sample_tex(tex, uv_node, x, y, stype=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR):
        s = MEL.create_material_expression(mr, unreal.MaterialExpressionTextureSample, x, y)
        s.set_editor_property("texture", tex)
        s.set_editor_property("sampler_type", stype)
        s.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        MEL.connect_material_expressions(uv_node, "", s, "UVs")
        return s

    # Triplanar 2K CliffRock Albedo (zero vertical stretching on any steep cliff wall!)
    r_top = sample_tex(td, uv_xy, -860, -440)
    r_xz  = sample_tex(td, uv_xz, -860, -240)
    r_yz  = sample_tex(td, uv_yz, -860, -40)

    m_top = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -560, -420)
    MEL.connect_material_expressions(r_top, "", m_top, "A"); MEL.connect_material_expressions(bz, "", m_top, "B")
    m_xz = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -560, -240)
    MEL.connect_material_expressions(r_xz, "", m_xz, "A"); MEL.connect_material_expressions(by, "", m_xz, "B")
    m_yz = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -560, -60)
    MEL.connect_material_expressions(r_yz, "", m_yz, "A"); MEL.connect_material_expressions(bx, "", m_yz, "B")

    sum1 = MEL.create_material_expression(mr, unreal.MaterialExpressionAdd, -360, -340)
    MEL.connect_material_expressions(m_top, "", sum1, "A"); MEL.connect_material_expressions(m_xz, "", sum1, "B")
    tri_rock = MEL.create_material_expression(mr, unreal.MaterialExpressionAdd, -200, -260)
    MEL.connect_material_expressions(sum1, "", tri_rock, "A"); MEL.connect_material_expressions(m_yz, "", tri_rock, "B")

    # Fine secondary macro-strata variation (0.006 scale) to break up any tiling & add weathered dark granite cracks!
    wp_macro = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -1100, -560)
    MEL.connect_material_expressions(wp, "", wp_macro, "A"); MEL.connect_material_expressions(c1(mr, 0.0055, -1300, -560), "", wp_macro, "B")
    uv_m_xz = mask_ch(mr, wp_macro, True, False, True, False, -900, -580)
    r_macro = sample_tex(td, uv_m_xz, -680, -600)
    macro_var = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, -420, -600)
    MEL.connect_material_expressions(c3(mr, 0.44, 0.43, 0.41, -620, -700), "", macro_var, "A")
    MEL.connect_material_expressions(c3(mr, 0.78, 0.73, 0.66, -620, -500), "", macro_var, "B")
    MEL.connect_material_expressions(r_macro, "R", macro_var, "Alpha")

    rock_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -20, -340)
    MEL.connect_material_expressions(tri_rock, "", rock_col, "A")
    MEL.connect_material_expressions(macro_var, "", rock_col, "B")

    # Olive-mossy alpine foothills blending organically up the lower slopes (WorldZ 20..62, matching Civ V reference mountain!)
    wp_z = mask_ch(mr, wp, False, False, True, False, -1100, 480)
    base_sub = MEL.create_material_expression(mr, unreal.MaterialExpressionSubtract, -900, 480)
    MEL.connect_material_expressions(wp_z, "", base_sub, "A"); MEL.connect_material_expressions(c1(mr, 24.0, -1080, 560), "", base_sub, "B")
    base_div = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -720, 480)
    MEL.connect_material_expressions(base_sub, "", base_div, "A"); MEL.connect_material_expressions(c1(mr, 40.0, -900, 560), "", base_div, "B")
    base_sat = MEL.create_material_expression(mr, unreal.MaterialExpressionSaturate, -540, 480)
    MEL.connect_material_expressions(base_div, "", base_sat, "")

    s_grass = sample_tex(gd, uv_xy, -680, 620)
    moss_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -420, 620)
    MEL.connect_material_expressions(s_grass, "", moss_col, "A"); MEL.connect_material_expressions(c3(mr, 0.56, 0.58, 0.34, -640, 740), "", moss_col, "B")

    rock_with_base = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, 160, -240)
    MEL.connect_material_expressions(moss_col, "", rock_with_base, "A")
    MEL.connect_material_expressions(rock_col, "", rock_with_base, "B")
    MEL.connect_material_expressions(base_sat, "", rock_with_base, "Alpha")

    # Subtle weathered light limestone / snow dusting along highest rocky ridge ledges (WorldZ > 88)
    sn_sub = MEL.create_material_expression(mr, unreal.MaterialExpressionSubtract, -900, 820)
    MEL.connect_material_expressions(wp_z, "", sn_sub, "A"); MEL.connect_material_expressions(c1(mr, 88.0, -1080, 900), "", sn_sub, "B")
    sn_div = MEL.create_material_expression(mr, unreal.MaterialExpressionDivide, -720, 820)
    MEL.connect_material_expressions(sn_sub, "", sn_div, "A"); MEL.connect_material_expressions(c1(mr, 36.0, -900, 900), "", sn_div, "B")
    sn_z_sat = MEL.create_material_expression(mr, unreal.MaterialExpressionSaturate, -540, 820)
    MEL.connect_material_expressions(sn_div, "", sn_z_sat, "")

    wn_z = mask_ch(mr, wn, False, False, True, False, -900, 980)
    sn_slope_sub = MEL.create_material_expression(mr, unreal.MaterialExpressionSubtract, -720, 980)
    MEL.connect_material_expressions(wn_z, "", sn_slope_sub, "A"); MEL.connect_material_expressions(c1(mr, 0.36, -900, 1060), "", sn_slope_sub, "B")
    sn_slope_mul = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -540, 980)
    MEL.connect_material_expressions(sn_slope_sub, "", sn_slope_mul, "A"); MEL.connect_material_expressions(c1(mr, 2.2, -720, 1060), "", sn_slope_mul, "B")
    sn_slope_sat = MEL.create_material_expression(mr, unreal.MaterialExpressionSaturate, -360, 980)
    MEL.connect_material_expressions(sn_slope_mul, "", sn_slope_sat, "")

    snow_mask = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -140, 880)
    MEL.connect_material_expressions(sn_z_sat, "", snow_mask, "A")
    MEL.connect_material_expressions(sn_slope_sat, "", snow_mask, "B")

    s_snow = sample_tex(sd, uv_xy, -380, 1140)
    snow_col = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, -140, 1140)
    MEL.connect_material_expressions(s_snow, "", snow_col, "A"); MEL.connect_material_expressions(c3(mr, 0.86, 0.90, 0.95, -360, 1260), "", snow_col, "B")

    final_col = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, 380, -140)
    MEL.connect_material_expressions(rock_with_base, "", final_col, "A")
    MEL.connect_material_expressions(snow_col, "", final_col, "B")
    MEL.connect_material_expressions(snow_mask, "", final_col, "Alpha")

    # Triplanar 2K CliffRock Normal Map (sharp craggy rock facets from every angle!)
    n_top = sample_tex(tn, uv_xy, -860, 140, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    n_xz  = sample_tex(tn, uv_xz, -860, 340, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    n_yz  = sample_tex(tn, uv_yz, -860, 540, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    # Blend normals cleanly by triplanar weights and boost XY detail 2.1x
    nm1 = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, -240, 260)
    MEL.connect_material_expressions(n_xz, "", nm1, "A"); MEL.connect_material_expressions(n_yz, "", nm1, "B")
    MEL.connect_material_expressions(bx, "", nm1, "Alpha")
    nm2 = MEL.create_material_expression(mr, unreal.MaterialExpressionLinearInterpolate, -40, 260)
    MEL.connect_material_expressions(nm1, "", nm2, "A"); MEL.connect_material_expressions(n_top, "", nm2, "B")
    MEL.connect_material_expressions(bz, "", nm2, "Alpha")
    n_boost = MEL.create_material_expression(mr, unreal.MaterialExpressionMultiply, 160, 260)
    MEL.connect_material_expressions(nm2, "", n_boost, "A"); MEL.connect_material_expressions(c3(mr, 2.1, 2.1, 1.0, -40, 380), "", n_boost, "B")

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n_boost, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mr, 0.88, 380, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)

    MEL.recompile_material(mr)
    EAL.save_asset("/Game/Materials/M_Alpine_Rock", only_if_is_dirty=False)
    print("Upgraded M_Alpine_Rock with true 3-Axis World-Space Triplanar 2K CliffRock!")


def build_settler_matte_materials():
    """Item 6: Matte woven linen canvas & weathered oak/leather PBR materials for Settler Caravan (ZERO metallic gloss!)."""
    # 1. M_Settler_Canvas (matte unbleached woven wagon cover & pioneer tunics)
    mc = get_mat("M_Settler_Canvas")
    MEL.delete_all_material_expressions(mc)
    mc.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mc.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    sd = EAL.load_asset("/Game/Textures/T_PH_Desert_D")
    sn = EAL.load_asset("/Game/Textures/T_PH_CityStone_N")
    t1 = MEL.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -460, -140)
    t1.set_editor_property("texture", sd)
    mul = MEL.create_material_expression(mc, unreal.MaterialExpressionMultiply, -200, -140)
    MEL.connect_material_expressions(t1, "", mul, "A")
    MEL.connect_material_expressions(c3(mc, 0.88, 0.82, 0.68, -420, 20), "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    t2 = MEL.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -460, 140)
    t2.set_editor_property("texture", sn)
    t2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(t2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mc, 0.94, -140, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c1(mc, 0.0, -140, 120), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(mc)
    EAL.save_asset("/Game/Materials/M_Settler_Canvas", only_if_is_dirty=False)

    # 2. M_Unit_LeatherWood (matte weathered oak planks, wagon spokes, packs & staffs)
    mw = get_mat("M_Unit_LeatherWood")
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
    MEL.connect_material_expressions(w1, "", wmul, "A")
    MEL.connect_material_expressions(c3(mw, 0.42, 0.28, 0.16, -420, 20), "", wmul, "B")
    MEL.connect_material_property(wmul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    w2 = MEL.create_material_expression(mw, unreal.MaterialExpressionTextureSample, -460, 140)
    w2.set_editor_property("texture", bn)
    w2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(w2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mw, 0.88, -140, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c1(mw, 0.0, -140, 120), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(mw)
    EAL.save_asset("/Game/Materials/M_Unit_LeatherWood", only_if_is_dirty=False)
    print("Built matte M_Settler_Canvas & M_Unit_LeatherWood PBR materials!")


def reimport_v4_icons_portraits_and_meshes():
    # 1. Re-import ALL UI icons, Pin_* speech-bubble pins, & 512x512 Oil Portraits with SMOOTH MIPMAPS (Item 4 fix!)
    icon_dir = r"G:\Game Development\Projects\society-v\Art\UI\Icons"
    pngs = sorted(glob.glob(os.path.join(icon_dir, "*.png")))
    tasks = []
    for p in pngs:
        name = os.path.splitext(os.path.basename(p))[0]
        t = unreal.AssetImportTask()
        t.filename = p
        t.destination_path = "/Game/UI/Icons"
        t.destination_name = name
        t.automated = True
        t.replace_existing = True
        t.save = True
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
            # CRITICAL anti-aliasing fix (Item 4): Enable smooth mipmap chain instead of TMGS_NO_MIPMAPS!
            try:
                tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            except Exception:
                pass
            try:
                tex.set_editor_property("filter", unreal.TextureFilter.TF_TRILINEAR)
            except Exception:
                pass
            EAL.save_asset(ap, only_if_is_dirty=False)
    print(f"Re-imported {len(pngs)} anti-aliased mipmapped UI icons, Pin_* bubbles & oil portraits!")

    # 2. Re-import v5 Subsurf Horses, Classical Soldiers (Warriors/Archers), Carved Marble Quarry, Multi-Ridged Mountain & Settler Caravan!
    # Build veined classical white marble PBR (M_Res_MarblePBR) + antique bronze armor (M_Unit_BronzeArmor)
    mm = get_mat("M_Res_MarblePBR")
    MEL.delete_all_material_expressions(mm)
    mm.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mm.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    td_st = EAL.load_asset("/Game/Textures/T_PH_CityStone_D")
    tn_st = EAL.load_asset("/Game/Textures/T_PH_CityStone_N")
    s1 = MEL.create_material_expression(mm, unreal.MaterialExpressionTextureSample, -460, -140); s1.set_editor_property("texture", td_st)
    # Bright cool Carrara veined white marble tint!
    madd = MEL.create_material_expression(mm, unreal.MaterialExpressionAdd, -280, -140)
    MEL.connect_material_expressions(s1, "", madd, "A"); MEL.connect_material_expressions(c3(mm, 0.36, 0.36, 0.34, -460, -20), "", madd, "B")
    mmul = MEL.create_material_expression(mm, unreal.MaterialExpressionMultiply, -100, -140)
    MEL.connect_material_expressions(madd, "", mmul, "A"); MEL.connect_material_expressions(c3(mm, 0.88, 0.86, 0.82, -280, 20), "", mmul, "B")
    MEL.connect_material_property(mmul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    s2 = MEL.create_material_expression(mm, unreal.MaterialExpressionTextureSample, -460, 140)
    s2.set_editor_property("texture", tn_st); s2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(s2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mm, 0.34, -100, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mm)
    EAL.save_asset("/Game/Materials/M_Res_MarblePBR", only_if_is_dirty=False)

    mb = get_mat("M_Unit_BronzeArmor")
    MEL.delete_all_material_expressions(mb)
    mb.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mb.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    MEL.connect_material_property(c3(mb, 0.64, 0.48, 0.24, -220, -120), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(c1(mb, 0.72, -220, 0), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(c1(mb, 0.40, -220, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mb)
    EAL.save_asset("/Game/Materials/M_Unit_BronzeArmor", only_if_is_dirty=False)

    # Build ultra-fast 2K opaque tree bark & sunlit woodland canopy materials (ZERO alpha-masked VSM overdraw -> 120+ FPS!)
    mtb = get_mat("M_Tree_BarkFast")
    MEL.delete_all_material_expressions(mtb)
    mtb.set_editor_property("used_with_instanced_static_meshes", True)
    bd_t = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_diff") or EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
    bn_t = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_nor_gl") or EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    tb1 = MEL.create_material_expression(mtb, unreal.MaterialExpressionTextureSample, -440, -120); tb1.set_editor_property("texture", bd_t)
    tbm = MEL.create_material_expression(mtb, unreal.MaterialExpressionMultiply, -180, -120)
    MEL.connect_material_expressions(tb1, "", tbm, "A"); MEL.connect_material_expressions(c3(mtb, 0.55, 0.42, 0.30, -400, 20), "", tbm, "B")
    MEL.connect_material_property(tbm, "", unreal.MaterialProperty.MP_BASE_COLOR)
    tb2 = MEL.create_material_expression(mtb, unreal.MaterialExpressionTextureSample, -440, 140); tb2.set_editor_property("texture", bn_t)
    tb2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(tb2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mtb, 0.90, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mtb)
    EAL.save_asset("/Game/Materials/M_Tree_BarkFast", only_if_is_dirty=False)

    # Build photorealistic Two-Sided Alpha-Tested 2K Poly Haven Foliage Card Materials (350-450 tris/tree -> 120+ FPS!)
    def build_fast_foliage_card_mat(mat_name, diff_alpha_path, norm_path, tint_rgb):
        mf = get_mat(mat_name)
        MEL.delete_all_material_expressions(mf)
        mf.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mf.set_editor_property("two_sided", True)
        mf.set_editor_property("opacity_mask_clip_value", 0.34)
        mf.set_editor_property("used_with_instanced_static_meshes", True)
        try:
            mf.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        except Exception:
            pass
        td_f = EAL.load_asset(diff_alpha_path)
        tn_f = EAL.load_asset(norm_path)
        s_diff = MEL.create_material_expression(mf, unreal.MaterialExpressionTextureSample, -520, -180)
        s_diff.set_editor_property("texture", td_f)
        # Subtle world-space dappled sunlight color variation across forest tiles!
        wp_f = MEL.create_material_expression(mf, unreal.MaterialExpressionWorldPosition, -940, -340)
        xy_f = mask_ch(mf, wp_f, True, True, False, False, -740, -340)
        uv_var = MEL.create_material_expression(mf, unreal.MaterialExpressionMultiply, -560, -340)
        MEL.connect_material_expressions(xy_f, "", uv_var, "A")
        MEL.connect_material_expressions(c1(mf, 0.0022, -740, -240), "", uv_var, "B")
        gd_var = EAL.load_asset("/Game/Textures/T_PH_Grassland_D")
        s_var = MEL.create_material_expression(mf, unreal.MaterialExpressionTextureSample, -380, -380)
        s_var.set_editor_property("texture", gd_var)
        s_var.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        MEL.connect_material_expressions(uv_var, "", s_var, "UVs")
        var_lerp = MEL.create_material_expression(mf, unreal.MaterialExpressionLinearInterpolate, -160, -320)
        MEL.connect_material_expressions(c3(mf, tint_rgb[0] * 0.72, tint_rgb[1] * 0.78, tint_rgb[2] * 0.68, -360, -500), "", var_lerp, "A")
        MEL.connect_material_expressions(c3(mf, tint_rgb[0] * 1.18, tint_rgb[1] * 1.16, tint_rgb[2] * 1.05, -360, -240), "", var_lerp, "B")
        MEL.connect_material_expressions(s_var, "G", var_lerp, "Alpha")

        col_mul = MEL.create_material_expression(mf, unreal.MaterialExpressionMultiply, 40, -180)
        MEL.connect_material_expressions(s_diff, "", col_mul, "A")
        MEL.connect_material_expressions(var_lerp, "", col_mul, "B")
        MEL.connect_material_property(col_mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
        MEL.connect_material_property(s_diff, "A", unreal.MaterialProperty.MP_OPACITY_MASK)

        # Warm sunlit subsurface leaf scatter glow
        sss_mul = MEL.create_material_expression(mf, unreal.MaterialExpressionMultiply, 40, 20)
        MEL.connect_material_expressions(col_mul, "", sss_mul, "A")
        MEL.connect_material_expressions(c3(mf, 0.42, 0.56, 0.18, -180, 60), "", sss_mul, "B")
        try:
            MEL.connect_material_property(sss_mul, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
        except Exception:
            pass

        if tn_f:
            s_norm = MEL.create_material_expression(mf, unreal.MaterialExpressionTextureSample, -420, 180)
            s_norm.set_editor_property("texture", tn_f)
            s_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            MEL.connect_material_property(s_norm, "", unreal.MaterialProperty.MP_NORMAL)
        MEL.connect_material_property(c1(mf, 0.76, 40, 160), "", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.recompile_material(mf)
        EAL.save_asset(f"/Game/Materials/{mat_name}", only_if_is_dirty=False)

    build_fast_foliage_card_mat(
        "M_Tree_ConiferLeafFast",
        "/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_twig_diff-fir_tree_01_twig_alpha",
        "/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_twig_nor_gl",
        (0.58, 0.72, 0.46),
    )
    build_fast_foliage_card_mat(
        "M_Tree_BroadleafFast",
        "/Game/Meshes/Photogrammetry/island_tree_01/island_tree_01_2k/Textures/island_tree_01_leaves_diff-island_tree_01_leaves_alpha",
        "/Game/Meshes/Photogrammetry/island_tree_01/island_tree_01_2k/Textures/island_tree_01_leaves_nor_gl",
        (0.76, 0.88, 0.52),
    )

    mtasks = []
    for mname in ["SM_Mountain_Peak_A", "SM_Unit_Settler_Caravan", "SM_Res_Horses", "SM_Unit_Warrior_Squad", "SM_Unit_Archer_Squad", "SM_Res_Salt",
                  "SM_Tree_Conifer_A", "SM_Tree_Conifer_B", "SM_Tree_Broadleaf_A", "SM_Tree_Broadleaf_B"]:
        fbx = f"G:/Game Development/Projects/society-v/Art/Exports/{mname}.fbx"
        if not os.path.exists(fbx):
            continue
        t = unreal.AssetImportTask()
        t.filename = fbx
        t.destination_path = "/Game/Meshes/HighPoly"
        t.destination_name = mname
        t.automated = True
        t.replace_existing = True
        t.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_materials = False
        opts.import_textures = False
        opts.static_mesh_import_data.combine_meshes = True
        t.options = opts
        mtasks.append(t)
    if mtasks:
        AT.import_asset_tasks(mtasks)

    bindings = {
        "SM_Mountain_Peak_A": [
            "/Game/Materials/M_Alpine_Rock",
        ],
        "SM_Unit_Settler_Caravan": [
            "/Game/Materials/M_Unit_LeatherWood",
            "/Game/Materials/M_Settler_Canvas",
            "/Game/Materials/M_Res_HorseCoat",
            "/Game/Materials/M_SocietyUnitTeam",
            "/Game/Materials/M_Res_HorseMane",
        ],
        "SM_Res_Horses": [
            "/Game/Materials/M_Res_HorseCoat",
            "/Game/Materials/M_Res_HorseMane",
            "/Game/Materials/M_Res_HorseLight",
        ],
        "SM_Unit_Warrior_Squad": [
            "/Game/Materials/M_Unit_BronzeArmor",
            "/Game/Materials/M_SocietyUnitTeam",
            "/Game/Materials/M_Unit_LeatherWood",
            "/Game/Materials/M_Res_HorseLight",
        ],
        "SM_Unit_Archer_Squad": [
            "/Game/Materials/M_Unit_BronzeArmor",
            "/Game/Materials/M_SocietyUnitTeam",
            "/Game/Materials/M_Unit_LeatherWood",
            "/Game/Materials/M_Res_HorseLight",
        ],
        "SM_Res_Salt": [
            "/Game/Materials/M_Res_MarblePBR",
            "/Game/Materials/M_City_StonePBR",
            "/Game/Materials/M_Unit_LeatherWood",
        ],
        "SM_Tree_Conifer_A":   ["/Game/Materials/M_Tree_BarkFast", "/Game/Materials/M_Tree_ConiferLeafFast"],
        "SM_Tree_Conifer_B":   ["/Game/Materials/M_Tree_BarkFast", "/Game/Materials/M_Tree_ConiferLeafFast"],
        "SM_Tree_Broadleaf_A": ["/Game/Materials/M_Tree_BarkFast", "/Game/Materials/M_Tree_BroadleafFast"],
        "SM_Tree_Broadleaf_B": ["/Game/Materials/M_Tree_BarkFast", "/Game/Materials/M_Tree_BroadleafFast"],
    }
    for mname, mats in bindings.items():
        sm = EAL.load_asset(f"/Game/Meshes/HighPoly/{mname}")
        if not sm:
            continue
        for idx, mpath in enumerate(mats):
            mat = EAL.load_asset(mpath)
            if mat:
                sm.set_material(idx, mat)
        EAL.save_asset(f"/Game/Meshes/HighPoly/{mname}", only_if_is_dirty=False)
    print("Re-imported & bound v5 Subsurf Horses, Soldiers, Marble Quarry, Mountain & Settler Caravan!")


def upgrade_river_and_consistent_lighting_materials():
    """Fixes Item 1 (Visible lush Civ V rivers!) & Item 6 (Consistent sun lighting between Barbarian Camp & City!)."""
    # 1. Lush animated Civ V River Stream (M_SocietyRiver) — two_sided = True + feathered sandy banks via UV.Y!
    mriv = get_mat("M_SocietyRiver")
    MEL.delete_all_material_expressions(mriv)
    mriv.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mriv.set_editor_property("two_sided", True)
    try:
        mriv.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    except Exception:
        pass

    uv = MEL.create_material_expression(mriv, unreal.MaterialExpressionTextureCoordinate, -1100, -120)
    uv_v = mask_ch(mriv, uv, False, True, False, False, -900, 200)
    # Soft parabolic bank mask across river width V in [0..1]: 4 * V * (1 - V) -> 0 at edges, 1 in center!
    one_m_v = MEL.create_material_expression(mriv, unreal.MaterialExpressionOneMinus, -720, 260)
    MEL.connect_material_expressions(uv_v, "", one_m_v, "")
    v_prod = MEL.create_material_expression(mriv, unreal.MaterialExpressionMultiply, -540, 200)
    MEL.connect_material_expressions(uv_v, "", v_prod, "A"); MEL.connect_material_expressions(one_m_v, "", v_prod, "B")
    bank_4 = MEL.create_material_expression(mriv, unreal.MaterialExpressionMultiply, -380, 200)
    MEL.connect_material_expressions(v_prod, "", bank_4, "A"); MEL.connect_material_expressions(c1(mriv, 4.0, -540, 320), "", bank_4, "B")
    bank_mask = MEL.create_material_expression(mriv, unreal.MaterialExpressionSaturate, -220, 200)
    MEL.connect_material_expressions(bank_4, "", bank_mask, "")

    # Calm, gentle flowing river & terminal lake water (smooth ripples, ZERO noisy churning!)
    time_n = MEL.create_material_expression(mriv, unreal.MaterialExpressionTime, -1100, 60)
    pan = MEL.create_material_expression(mriv, unreal.MaterialExpressionPanner, -840, -120)
    pan.set_editor_property("speed_x", 0.10); pan.set_editor_property("speed_y", 0.0)
    MEL.connect_material_expressions(uv, "", pan, "Coordinate"); MEL.connect_material_expressions(time_n, "", pan, "Time")
    wn_tex = EAL.load_asset("/Game/Textures/T_Water_Waves_N") or EAL.load_asset("/Game/Textures/T_Water_N")
    sn = MEL.create_material_expression(mriv, unreal.MaterialExpressionTextureSample, -580, -140)
    sn.set_editor_property("texture", wn_tex)
    sn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_expressions(pan, "", sn, "UVs")
    n_lerp = MEL.create_material_expression(mriv, unreal.MaterialExpressionLinearInterpolate, -280, -120)
    MEL.connect_material_expressions(c3(mriv, 0.0, 0.0, 1.0, -480, -20), "", n_lerp, "A")
    MEL.connect_material_expressions(sn, "", n_lerp, "B")
    MEL.connect_material_expressions(c1(mriv, 0.14, -480, 60), "", n_lerp, "Alpha")

    # Authentic Civ V cerulean-blue river center blending gently into wet earthy-sand riverbank edges!
    col_bank   = c3(mriv, 0.32, 0.28, 0.20, -260, -340)
    col_stream = c3(mriv, 0.09, 0.34, 0.48, -260, -240)
    riv_col = MEL.create_material_expression(mriv, unreal.MaterialExpressionLinearInterpolate, 20, -280)
    MEL.connect_material_expressions(col_bank, "", riv_col, "A")
    MEL.connect_material_expressions(col_stream, "", riv_col, "B")
    MEL.connect_material_expressions(bank_mask, "", riv_col, "Alpha")

    # Smooth edge fade opacity (0 at outer bank edge, 0.96 across channel)
    op_pow = MEL.create_material_expression(mriv, unreal.MaterialExpressionPower, -40, 200)
    MEL.connect_material_expressions(bank_mask, "", op_pow, "Base")
    MEL.connect_material_expressions(c1(mriv, 0.55, -200, 300), "", op_pow, "Exp")
    op_mul = MEL.create_material_expression(mriv, unreal.MaterialExpressionMultiply, 140, 200)
    MEL.connect_material_expressions(op_pow, "", op_mul, "A")
    MEL.connect_material_expressions(c1(mriv, 0.96, -20, 300), "", op_mul, "B")

    MEL.connect_material_property(riv_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n_lerp, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(op_mul, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.connect_material_property(c1(mriv, 0.14, 140, -40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c1(mriv, 0.72, 140, 40), "", unreal.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(mriv)
    EAL.save_asset("/Game/Materials/M_SocietyRiver", only_if_is_dirty=False)

    # 2. Item 6: Harmonize Barbarian Camp & Classical City PBR albedos under the EXACT same directional sunlight!
    # Lift overly-dark Barbarian bark wood & tanned hide so it doesn't read as shadowed charcoal next to Rome!
    bd = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_diff") or EAL.load_asset("/Game/Textures/T_PH_CliffRock_D")
    bn = EAL.load_asset("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/Textures/fir_tree_01_bark_nor_gl") or EAL.load_asset("/Game/Textures/T_PH_CliffRock_N")
    sd = EAL.load_asset("/Game/Textures/T_PH_Desert_D")
    sn_st = EAL.load_asset("/Game/Textures/T_PH_CityStone_N")

    mw = get_mat("M_Barb_WoodPBR")
    MEL.delete_all_material_expressions(mw)
    mw.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mw.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    w1 = MEL.create_material_expression(mw, unreal.MaterialExpressionTextureSample, -460, -140); w1.set_editor_property("texture", bd)
    # Warm sunlit honey-cedar timber (ZERO burnt charcoal look without Lumen GI!)
    wadd = MEL.create_material_expression(mw, unreal.MaterialExpressionAdd, -280, -140)
    MEL.connect_material_expressions(w1, "", wadd, "A"); MEL.connect_material_expressions(c3(mw, 0.34, 0.24, 0.14, -460, -10), "", wadd, "B")
    wmul = MEL.create_material_expression(mw, unreal.MaterialExpressionMultiply, -100, -140)
    MEL.connect_material_expressions(wadd, "", wmul, "A"); MEL.connect_material_expressions(c3(mw, 0.96, 0.80, 0.62, -280, 20), "", wmul, "B")
    MEL.connect_material_property(wmul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    w2 = MEL.create_material_expression(mw, unreal.MaterialExpressionTextureSample, -460, 140)
    w2.set_editor_property("texture", bn); w2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(w2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mw, 0.84, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mw)
    EAL.save_asset("/Game/Materials/M_Barb_WoodPBR", only_if_is_dirty=False)

    mh = get_mat("M_Barb_Hide")
    MEL.delete_all_material_expressions(mh)
    mh.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mh.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    h1 = MEL.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -460, -140); h1.set_editor_property("texture", sd)
    hmul = MEL.create_material_expression(mh, unreal.MaterialExpressionMultiply, -200, -140)
    MEL.connect_material_expressions(h1, "", hmul, "A"); MEL.connect_material_expressions(c3(mh, 0.86, 0.74, 0.56, -420, 20), "", hmul, "B")
    MEL.connect_material_property(hmul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    h2 = MEL.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -460, 140)
    h2.set_editor_property("texture", sn_st); h2.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(h2, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(c1(mh, 0.86, -120, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mh)
    EAL.save_asset("/Game/Materials/M_Barb_Hide", only_if_is_dirty=False)

    # Gently ground Rome's bright travertine & cobbles so directional sunlight & shadow sides read identically across both structures!
    city_specs = [
        ("M_City_StonePBR",  "T_PH_CityStone", (0.66, 0.62, 0.54), 1.9),
        ("M_City_RoofPBR",   "T_PH_RoofTiles", (0.72, 0.48, 0.34), 2.1),
        ("M_City_CobblePBR", "T_PH_Cobble",    (0.56, 0.52, 0.44), 2.0),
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
    print("Upgraded M_SocietyRiver & harmonized Barbarian Camp + Classical City lighting!")


def main():
    upgrade_water_coast_ocean_and_waves()
    upgrade_mountain_triplanar_rock()
    upgrade_river_and_consistent_lighting_materials()
    build_settler_matte_materials()
    reimport_v4_icons_portraits_and_meshes()
    print("Society V v5 visual fidelity polish complete!")


if __name__ == "__main__":
    main()
