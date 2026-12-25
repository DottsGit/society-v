"""Fast UE 5.9 fixup script:
1. Fixes SAMPLERTYPE_MASKS on M_SocietyTerrain & City/Mountain PBR materials (unlocks all 2K Poly Haven textures!).
2. Disables Nanite on glTF photogrammetry trees & sets UsedWithInstancedStaticMeshes on Interchange master materials so ALL real leaf/needle canopies render crisply!
3. Sets TwoSided=True on M_SocietyBorder so Civ V cultural borders & hex grid lines are always visible from above.
"""

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def add_expr(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def add_mask(mat, x, y, r, g, b, a):
    m = add_expr(mat, unreal.MaterialExpressionComponentMask, x, y)
    m.set_editor_property("r", r)
    m.set_editor_property("g", g)
    m.set_editor_property("b", b)
    m.set_editor_property("a", a)
    return m


def add_const(mat, val, x, y):
    c = add_expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", float(val))
    return c


def add_const3(mat, r, g, b, x, y):
    c = add_expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    c.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return c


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


def rebuild_terrain_material():
    path = "/Game/Materials/M_SocietyTerrain"
    mat = EAL.load_asset(path)
    MEL.delete_all_material_expressions(mat)

    wpos = add_expr(mat, unreal.MaterialExpressionWorldPosition, -1500, -200)
    mask_xy = add_mask(mat, -1320, -200, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")

    uv_scale = add_const(mat, 0.0032, -1320, -80)
    uv_mul = add_expr(mat, unreal.MaterialExpressionMultiply, -1140, -180)
    MEL.connect_material_expressions(mask_xy, "", uv_mul, "A")
    MEL.connect_material_expressions(uv_scale, "", uv_mul, "B")

    macro_scale = add_const(mat, 0.00075, -1320, 80)
    macro_uv = add_expr(mat, unreal.MaterialExpressionMultiply, -1140, 80)
    MEL.connect_material_expressions(mask_xy, "", macro_uv, "A")
    MEL.connect_material_expressions(macro_scale, "", macro_uv, "B")

    t_grass_d = add_tex(mat, "/Game/Textures/T_PH_Grassland_D", uv_mul, -860, -640)
    t_plains_d = add_tex(mat, "/Game/Textures/T_PH_Plains_D", uv_mul, -860, -400)
    t_desert_d = add_tex(mat, "/Game/Textures/T_PH_Desert_D", uv_mul, -860, -160)
    t_tundra_d = add_tex(mat, "/Game/Textures/T_PH_Tundra_D", uv_mul, -860, 80)
    t_cliff_d = add_tex(mat, "/Game/Textures/T_PH_CliffRock_D", uv_mul, -860, 320)

    t_grass_n = add_tex(mat, "/Game/Textures/T_PH_Grassland_N", uv_mul, -860, 620, is_normal=True)
    t_plains_n = add_tex(mat, "/Game/Textures/T_PH_Plains_N", uv_mul, -860, 860, is_normal=True)
    t_desert_n = add_tex(mat, "/Game/Textures/T_PH_Desert_N", uv_mul, -860, 1100, is_normal=True)
    t_cliff_n = add_tex(mat, "/Game/Textures/T_PH_CliffRock_N", uv_mul, -860, 1340, is_normal=True)

    def tint(node, r, g, b, y):
        c = add_const3(mat, r, g, b, -640, y - 40)
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -520, y)
        MEL.connect_material_expressions(node, "RGB", m, "A")
        MEL.connect_material_expressions(c, "", m, "B")
        return m

    grass_cal = tint(t_grass_d, 0.88, 1.15, 0.70, -620)
    plains_cal = tint(t_plains_d, 1.24, 1.10, 0.72, -380)
    desert_cal = tint(t_desert_d, 1.16, 1.00, 0.78, -140)

    vcol = add_expr(mat, unreal.MaterialExpressionVertexColor, -860, -900)

    def weighted(node, pin, y):
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -340, y)
        MEL.connect_material_expressions(node, "", m, "A")
        MEL.connect_material_expressions(vcol, pin, m, "B")
        return m

    w_grass = weighted(grass_cal, "R", -600)
    w_plains = weighted(plains_cal, "G", -380)
    w_desert = weighted(desert_cal, "B", -160)
    w_tundra = add_expr(mat, unreal.MaterialExpressionMultiply, -340, 60)
    MEL.connect_material_expressions(t_tundra_d, "RGB", w_tundra, "A")
    MEL.connect_material_expressions(vcol, "A", w_tundra, "B")

    add1 = add_expr(mat, unreal.MaterialExpressionAdd, -160, -480)
    MEL.connect_material_expressions(w_grass, "", add1, "A")
    MEL.connect_material_expressions(w_plains, "", add1, "B")

    add2 = add_expr(mat, unreal.MaterialExpressionAdd, -160, -80)
    MEL.connect_material_expressions(w_desert, "", add2, "A")
    MEL.connect_material_expressions(w_tundra, "", add2, "B")

    biome_col = add_expr(mat, unreal.MaterialExpressionAdd, 20, -280)
    MEL.connect_material_expressions(add1, "", biome_col, "A")
    MEL.connect_material_expressions(add2, "", biome_col, "B")

    # FIXED: is_masks=True matches TC_MASKS on T_PH_Plains_R!
    t_macro = add_tex(mat, "/Game/Textures/T_PH_Plains_R", macro_uv, -160, -760, is_masks=True)
    c_m_lo = add_const(mat, 0.80, -160, -900)
    c_m_hi = add_const(mat, 1.20, -160, -840)
    macro_mod = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 20, -780)
    MEL.connect_material_expressions(c_m_lo, "", macro_mod, "A")
    MEL.connect_material_expressions(c_m_hi, "", macro_mod, "B")
    MEL.connect_material_expressions(t_macro, "R", macro_mod, "Alpha")

    biome_varied = add_expr(mat, unreal.MaterialExpressionMultiply, 180, -340)
    MEL.connect_material_expressions(biome_col, "", biome_varied, "A")
    MEL.connect_material_expressions(macro_mod, "", biome_varied, "B")

    # Slope cliff rock reveal
    vn = add_expr(mat, unreal.MaterialExpressionVertexNormalWS, -540, 420)
    vn_z = add_mask(mat, -360, 420, False, False, True, False)
    MEL.connect_material_expressions(vn, "", vn_z, "")

    c_thresh = add_const(mat, 0.89, -360, 520)
    sub_slope = add_expr(mat, unreal.MaterialExpressionSubtract, -200, 440)
    MEL.connect_material_expressions(c_thresh, "", sub_slope, "A")
    MEL.connect_material_expressions(vn_z, "", sub_slope, "B")

    c_sharp = add_const(mat, 5.2, -200, 560)
    mul_slope = add_expr(mat, unreal.MaterialExpressionMultiply, -40, 460)
    MEL.connect_material_expressions(sub_slope, "", mul_slope, "A")
    MEL.connect_material_expressions(c_sharp, "", mul_slope, "B")

    cliff_alpha = add_expr(mat, unreal.MaterialExpressionClamp, 120, 460)
    MEL.connect_material_expressions(mul_slope, "", cliff_alpha, "")

    lit_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 340, -160)
    MEL.connect_material_expressions(biome_varied, "", lit_col, "A")
    MEL.connect_material_expressions(t_cliff_d, "RGB", lit_col, "B")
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

    sepia_tint = add_const3(mat, 0.44, 0.37, 0.28, 500, -480)
    shroud_col = add_expr(mat, unreal.MaterialExpressionMultiply, 660, -380)
    MEL.connect_material_expressions(desat, "", shroud_col, "A")
    MEL.connect_material_expressions(sepia_tint, "", shroud_col, "B")

    final_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 820, -160)
    MEL.connect_material_expressions(lit_col, "", final_col, "A")
    MEL.connect_material_expressions(shroud_col, "", final_col, "B")
    MEL.connect_material_expressions(shroud_mask, "", final_col, "Alpha")

    n_gp = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -420, 780)
    MEL.connect_material_expressions(t_grass_n, "RGB", n_gp, "A")
    MEL.connect_material_expressions(t_plains_n, "RGB", n_gp, "B")
    MEL.connect_material_expressions(vcol, "G", n_gp, "Alpha")

    n_gpd = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -200, 920)
    MEL.connect_material_expressions(n_gp, "", n_gpd, "A")
    MEL.connect_material_expressions(t_desert_n, "RGB", n_gpd, "B")
    MEL.connect_material_expressions(vcol, "B", n_gpd, "Alpha")

    final_n = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 320, 920)
    MEL.connect_material_expressions(n_gpd, "", final_n, "A")
    MEL.connect_material_expressions(t_cliff_n, "RGB", final_n, "B")
    MEL.connect_material_expressions(cliff_alpha, "", final_n, "Alpha")

    rough = add_const(mat, 0.86, 620, 220)

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(final_n, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    MEL.recompile_material(mat)
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("FIXED M_SocietyTerrain (TC_MASKS sampler)!")


def fix_city_and_mountain_pbr():
    def wire(mat_path, d_path, n_path, r_path, tiling):
        mat = EAL.load_asset(mat_path)
        if not isinstance(mat, unreal.Material):
            return
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        MEL.delete_all_material_expressions(mat)
        uv = add_expr(mat, unreal.MaterialExpressionTextureCoordinate, -640, 0)
        uv.set_editor_property("u_tiling", tiling)
        uv.set_editor_property("v_tiling", tiling)
        td = add_tex(mat, d_path, uv, -380, -180)
        tn = add_tex(mat, n_path, uv, -380, 60, is_normal=True)
        tr = add_tex(mat, r_path, uv, -380, 300, is_masks=True)
        MEL.connect_material_property(td, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
        MEL.connect_material_property(tr, "R", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.recompile_material(mat)
        EAL.save_asset(mat_path, only_if_is_dirty=False)

    wire("/Game/Meshes/HighPoly/MI_City_Cobble", "/Game/Textures/T_PH_Cobble_D", "/Game/Textures/T_PH_Cobble_N", "/Game/Textures/T_PH_Cobble_R", 4.0)
    wire("/Game/Meshes/HighPoly/MI_City_Stucco", "/Game/Textures/T_PH_CityStone_D", "/Game/Textures/T_PH_CityStone_N", "/Game/Textures/T_PH_CityStone_R", 2.5)
    wire("/Game/Meshes/HighPoly/MI_City_Terracotta", "/Game/Textures/T_PH_RoofTiles_D", "/Game/Textures/T_PH_RoofTiles_N", "/Game/Textures/T_PH_RoofTiles_R", 3.5)
    wire("/Game/Meshes/HighPoly/MI_Mtn_Rock", "/Game/Textures/T_PH_CliffRock_D", "/Game/Textures/T_PH_CliffRock_N", "/Game/Textures/T_PH_CliffRock_R", 2.8)
    wire("/Game/Meshes/HighPoly/MI_Mtn_Snow", "/Game/Textures/T_PH_Snow_D", "/Game/Textures/T_PH_Snow_N", "/Game/Textures/T_PH_Snow_R", 2.5)
    unreal.log("FIXED City & Mountain 2K PBR materials!")


def fix_borders_and_trees():
    # 1. Two-sided cultural borders & hex grid
    mat_b = EAL.load_asset("/Game/Materials/M_SocietyBorder")
    if isinstance(mat_b, unreal.Material):
        mat_b.set_editor_property("two_sided", True)
        MEL.recompile_material(mat_b)
        EAL.save_asset("/Game/Materials/M_SocietyBorder", only_if_is_dirty=False)

    # 2. Fix Photogrammetry Trees: disable Nanite on tree StaticMeshes (so translucent/masked foliage cards render in full lush green!)
    #    AND ensure every material / parent material used by photogrammetry trees & cliffs has UsedWithInstancedStaticMeshes=True!
    parents_fixed = set()
    for asset_path in EAL.list_assets("/Game/Meshes/Photogrammetry", recursive=True):
        obj = EAL.load_asset(asset_path)
        if isinstance(obj, unreal.StaticMesh):
            if any(k in asset_path.lower() for k in ("tree", "fir", "pine", "island", "jacaranda")):
                ns = obj.get_editor_property("nanite_settings")
                ns.set_editor_property("enabled", False)
                obj.set_editor_property("nanite_settings", ns)
                EAL.save_asset(asset_path, only_if_is_dirty=False)
                unreal.log(f"Disabled Nanite for full foliage rendering on {asset_path}")
        elif isinstance(obj, unreal.Material):
            obj.set_editor_property("used_with_instanced_static_meshes", True)
            obj.set_editor_property("used_with_nanite", True)
            MEL.recompile_material(obj)
            EAL.save_asset(asset_path, only_if_is_dirty=False)
        elif isinstance(obj, unreal.MaterialInstanceConstant):
            # Walk up parent chain to Interchange master material (often in /Interchange/gltf/!)
            cur = obj.get_editor_property("parent")
            while cur is not None:
                if isinstance(cur, unreal.Material):
                    p_path = cur.get_path_name().split(".")[0]
                    if p_path not in parents_fixed and p_path.startswith("/Game/"):
                        cur.set_editor_property("used_with_instanced_static_meshes", True)
                        cur.set_editor_property("used_with_nanite", True)
                        MEL.recompile_material(cur)
                        EAL.save_asset(p_path, only_if_is_dirty=False)
                        parents_fixed.add(p_path)
                    break
                cur = cur.get_editor_property("parent") if hasattr(cur, "get_editor_property") else None

    # 3. Also clone any /Interchange/ engine-plugin parent materials used by photogrammetry trees into local /Game/Materials/
    #    OR rebuild clean masked HISM foliage materials directly using the imported photogrammetry leaf & bark textures!
    def build_instanced_foliage_mat(mi_path: str, is_leaf: bool):
        mi = EAL.load_asset(mi_path)
        if not isinstance(mi, unreal.MaterialInstanceConstant):
            return None
        base_tex = None
        norm_tex = None
        for tp in mi.get_editor_property("texture_parameter_values"):
            pname = str(tp.parameter_info.name).lower()
            tval = tp.parameter_value
            if not tval:
                continue
            if "basecolor" in pname or "diffuse" in pname or "albedo" in pname or "color" in pname:
                base_tex = tval
            elif "normal" in pname:
                norm_tex = tval
        if not base_tex:
            return None

        short_name = "M_PG_" + mi.get_name()
        pkg = "/Game/Materials/Photogrammetry"
        if not EAL.does_directory_exist(pkg):
            EAL.make_directory(pkg)
        full = f"{pkg}/{short_name}"
        if EAL.does_asset_exist(full):
            m = EAL.load_asset(full)
            MEL.delete_all_material_expressions(m)
        else:
            m = AT.create_asset(short_name, pkg, unreal.Material, unreal.MaterialFactoryNew())

        m.set_editor_property("used_with_instanced_static_meshes", True)
        if is_leaf:
            m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
            m.set_editor_property("two_sided", True)
            m.set_editor_property("opacity_mask_clip_value", 0.35)
            m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        else:
            m.set_editor_property("used_with_nanite", True)

        td = add_expr(m, unreal.MaterialExpressionTextureSample, -380, -140)
        td.set_editor_property("texture", base_tex)
        td.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        MEL.connect_material_property(td, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        if is_leaf:
            MEL.connect_material_property(td, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
            # Warm sunlit foliage subsurface scattering (signature Civ V lush sunlit tree canopy!)
            sub = add_const3(m, 0.20, 0.36, 0.08, -160, 260)
            MEL.connect_material_property(sub, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
        if norm_tex:
            tn = add_expr(m, unreal.MaterialExpressionTextureSample, -380, 120)
            tn.set_editor_property("texture", norm_tex)
            tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
        r = add_const(m, 0.72 if is_leaf else 0.88, -160, 180)
        MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)

        MEL.recompile_material(m)
        EAL.save_asset(full, only_if_is_dirty=False)
        return m

    # Assign clean HISM-compatible masked foliage & bark materials directly onto each photogrammetry StaticMesh slot!
    for asset_path in EAL.list_assets("/Game/Meshes/Photogrammetry", recursive=True):
        sm = EAL.load_asset(asset_path)
        if not isinstance(sm, unreal.StaticMesh):
            continue
        static_mats = sm.get_editor_property("static_materials")
        changed = False
        for idx, smat in enumerate(static_mats):
            cur_mat = smat.material_interface
            if isinstance(cur_mat, unreal.MaterialInstanceConstant):
                mname = cur_mat.get_name().lower()
                is_leaf = any(w in mname for w in ("leaf", "leaves", "twig", "needle", "frond", "foliage"))
                new_mat = build_instanced_foliage_mat(cur_mat.get_path_name().split(".")[0], is_leaf)
                if new_mat:
                    sm.set_material(idx, new_mat)
                    changed = True
        if changed:
            EAL.save_asset(asset_path, only_if_is_dirty=False)
            unreal.log(f"Bound HISM foliage/PBR materials onto {asset_path}")


def main():
    rebuild_terrain_material()
    fix_city_and_mountain_pbr()
    fix_borders_and_trees()
    unreal.log("SocietyV: All terrain, city, border, and photogrammetry foliage material fixes complete!")


if __name__ == "__main__":
    main()
