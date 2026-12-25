"""Quick look-dev polish pass for Society V Golden Visual Slice:
- Re-imports the 44x44 multi-peak jagged alpine mountain massif (SM_Mountain_Peak_A)
- Binds rich, properly-exposed 2K Poly Haven CliffRock, Snow, Byzantine Stone, Terracotta Roof Tiles & Cobble PBR materials
- Calibrates M_SocietyTerrain to rich lush Civ V emerald grass & golden plains (zero washed-out highlights)
- Sets CivV_SunLight to warm golden 4.5 lux in /Game/Maps/SocietyV_Main so every brick, leaf, and hill shadow pops!
"""

from pathlib import Path
import unreal

REPO_ROOT = Path(__file__).resolve().parent.parent
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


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


def build_pbr_mat(name: str, d_path: str, n_path: str, r_path: str, tiling: float, tint_rgb: tuple):
    pkg = "/Game/Materials"
    full = f"{pkg}/{name}"
    if EAL.does_asset_exist(full):
        mat = EAL.load_asset(full)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = AT.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    uv = add_expr(mat, unreal.MaterialExpressionTextureCoordinate, -700, 0)
    uv.set_editor_property("u_tiling", tiling)
    uv.set_editor_property("v_tiling", tiling)
    td = add_tex(mat, d_path, uv, -460, -180)
    tn = add_tex(mat, n_path, uv, -460, 60, is_normal=True)
    tr = add_tex(mat, r_path, uv, -460, 300, is_masks=True)

    c_tint = add_const3(mat, tint_rgb[0], tint_rgb[1], tint_rgb[2], -260, -280)
    mul = add_expr(mat, unreal.MaterialExpressionMultiply, -140, -180)
    MEL.connect_material_expressions(td, "RGB", mul, "A")
    MEL.connect_material_expressions(c_tint, "", mul, "B")

    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(tr, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_asset(full, only_if_is_dirty=False)
    return mat


def reimport_craggy_mountain():
    fbx = REPO_ROOT / "Art" / "Blender" / "Exports" / "HighPoly" / "SM_Mountain_Peak_A.fbx"
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_textures = False
    opts.import_materials = False
    opts.import_as_skeletal = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    opts.static_mesh_import_data.combine_meshes = True
    opts.static_mesh_import_data.auto_generate_collision = False

    task = unreal.AssetImportTask()
    task.filename = str(fbx)
    task.destination_path = "/Game/Meshes/HighPoly"
    task.destination_name = "SM_Mountain_Peak_A"
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = opts
    AT.import_asset_tasks([task])

    m_rock = build_pbr_mat("M_Alpine_Rock", "/Game/Textures/T_PH_CliffRock_D", "/Game/Textures/T_PH_CliffRock_N", "/Game/Textures/T_PH_CliffRock_R", 4.5, (0.52, 0.48, 0.44))
    m_snow = build_pbr_mat("M_Alpine_Snow", "/Game/Textures/T_PH_Snow_D", "/Game/Textures/T_PH_Snow_N", "/Game/Textures/T_PH_Snow_R", 3.5, (0.86, 0.90, 0.96))

    sm = EAL.load_asset("/Game/Meshes/HighPoly/SM_Mountain_Peak_A")
    if isinstance(sm, unreal.StaticMesh):
        sm.set_material(0, m_rock)
        if sm.get_num_sections(0) > 1:
            sm.set_material(1, m_snow)
        EAL.save_asset("/Game/Meshes/HighPoly/SM_Mountain_Peak_A", only_if_is_dirty=False)

    # Also bind rich properly-exposed 2K PBR masonry & terracotta directly onto SM_City_Classical!
    m_cobble = build_pbr_mat("M_City_CobblePBR", "/Game/Textures/T_PH_Cobble_D", "/Game/Textures/T_PH_Cobble_N", "/Game/Textures/T_PH_Cobble_R", 4.0, (0.58, 0.54, 0.48))
    m_marble = build_pbr_mat("M_City_MarblePBR", "/Game/Textures/T_PH_CityStone_D", "/Game/Textures/T_PH_CityStone_N", "/Game/Textures/T_PH_CityStone_R", 3.0, (0.78, 0.74, 0.66))
    m_stucco = build_pbr_mat("M_City_StonePBR", "/Game/Textures/T_PH_CityStone_D", "/Game/Textures/T_PH_CityStone_N", "/Game/Textures/T_PH_CityStone_R", 3.0, (0.64, 0.58, 0.48))
    m_roof = build_pbr_mat("M_City_RoofPBR", "/Game/Textures/T_PH_RoofTiles_D", "/Game/Textures/T_PH_RoofTiles_N", "/Game/Textures/T_PH_RoofTiles_R", 4.0, (0.82, 0.42, 0.28))

    city_sm = EAL.load_asset("/Game/Meshes/HighPoly/SM_City_Classical")
    if isinstance(city_sm, unreal.StaticMesh):
        city_sm.set_material(0, m_cobble)
        city_sm.set_material(1, m_marble)
        city_sm.set_material(2, m_stucco)
        city_sm.set_material(3, m_roof)
        EAL.save_asset("/Game/Meshes/HighPoly/SM_City_Classical", only_if_is_dirty=False)
    unreal.log("Polished SM_Mountain_Peak_A & SM_City_Classical with rich 2K PBR materials!")


def calibrate_terrain_palette():
    """Deepen M_SocietyTerrain to authentic lush Civ V Mediterranean emerald grass & warm golden plains."""
    path = "/Game/Materials/M_SocietyTerrain"
    mat = EAL.load_asset(path)
    MEL.delete_all_material_expressions(mat)

    wpos = add_expr(mat, unreal.MaterialExpressionWorldPosition, -1500, -200)
    mask_xy = add_mask(mat, -1320, -200, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")

    uv_scale = add_const(mat, 0.0036, -1320, -80)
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

    # Calibrated deep painterly Civ V palette (rich emerald grass, warm golden ochre plains, toasted desert sand)
    grass_cal = tint(t_grass_d, 0.34, 0.64, 0.22, -620)
    plains_cal = tint(t_plains_d, 0.68, 0.56, 0.28, -380)
    desert_cal = tint(t_desert_d, 0.78, 0.64, 0.42, -140)
    tundra_cal = tint(t_tundra_d, 0.48, 0.52, 0.48, 80)
    cliff_cal = tint(t_cliff_d, 0.44, 0.40, 0.36, 320)

    vcol = add_expr(mat, unreal.MaterialExpressionVertexColor, -860, -900)

    def weighted(node, pin, y):
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -340, y)
        MEL.connect_material_expressions(node, "", m, "A")
        MEL.connect_material_expressions(vcol, pin, m, "B")
        return m

    w_grass = weighted(grass_cal, "R", -600)
    w_plains = weighted(plains_cal, "G", -380)
    w_desert = weighted(desert_cal, "B", -160)
    w_tundra = weighted(tundra_cal, "A", 60)

    add1 = add_expr(mat, unreal.MaterialExpressionAdd, -160, -480)
    MEL.connect_material_expressions(w_grass, "", add1, "A")
    MEL.connect_material_expressions(w_plains, "", add1, "B")

    add2 = add_expr(mat, unreal.MaterialExpressionAdd, -160, -80)
    MEL.connect_material_expressions(w_desert, "", add2, "A")
    MEL.connect_material_expressions(w_tundra, "", add2, "B")

    biome_col = add_expr(mat, unreal.MaterialExpressionAdd, 20, -280)
    MEL.connect_material_expressions(add1, "", biome_col, "A")
    MEL.connect_material_expressions(add2, "", biome_col, "B")

    t_macro = add_tex(mat, "/Game/Textures/T_PH_Plains_R", macro_uv, -160, -760, is_masks=True)
    c_m_lo = add_const(mat, 0.76, -160, -900)
    c_m_hi = add_const(mat, 1.24, -160, -840)
    macro_mod = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 20, -780)
    MEL.connect_material_expressions(c_m_lo, "", macro_mod, "A")
    MEL.connect_material_expressions(c_m_hi, "", macro_mod, "B")
    MEL.connect_material_expressions(t_macro, "R", macro_mod, "Alpha")

    biome_varied = add_expr(mat, unreal.MaterialExpressionMultiply, 180, -340)
    MEL.connect_material_expressions(biome_col, "", biome_varied, "A")
    MEL.connect_material_expressions(macro_mod, "", biome_varied, "B")

    vn = add_expr(mat, unreal.MaterialExpressionVertexNormalWS, -540, 420)
    vn_z = add_mask(mat, -360, 420, False, False, True, False)
    MEL.connect_material_expressions(vn, "", vn_z, "")

    c_thresh = add_const(mat, 0.90, -360, 520)
    sub_slope = add_expr(mat, unreal.MaterialExpressionSubtract, -200, 440)
    MEL.connect_material_expressions(c_thresh, "", sub_slope, "A")
    MEL.connect_material_expressions(vn_z, "", sub_slope, "B")

    c_sharp = add_const(mat, 5.5, -200, 560)
    mul_slope = add_expr(mat, unreal.MaterialExpressionMultiply, -40, 460)
    MEL.connect_material_expressions(sub_slope, "", mul_slope, "A")
    MEL.connect_material_expressions(c_sharp, "", mul_slope, "B")

    cliff_alpha = add_expr(mat, unreal.MaterialExpressionClamp, 120, 460)
    MEL.connect_material_expressions(mul_slope, "", cliff_alpha, "")

    lit_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 340, -160)
    MEL.connect_material_expressions(biome_varied, "", lit_col, "A")
    MEL.connect_material_expressions(cliff_cal, "", lit_col, "B")
    MEL.connect_material_expressions(cliff_alpha, "", lit_col, "Alpha")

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

    rough = add_const(mat, 0.88, 620, 220)
    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(final_n, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_asset(path, only_if_is_dirty=False)


def calibrate_sun_exposure():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_sub.load_level("/Game/Maps/SocietyV_Main")
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actor_sub.get_all_level_actors():
        if isinstance(actor, unreal.DirectionalLight):
            actor.light_component.set_intensity(4.6)
            actor.light_component.set_light_color(unreal.LinearColor(1.0, 0.94, 0.82, 1.0))
        elif isinstance(actor, unreal.SkyLight):
            actor.light_component.set_intensity(0.95)
    level_sub.save_current_level()
    unreal.log("Calibrated CivV_SunLight exposure in /Game/Maps/SocietyV_Main!")


def main():
    reimport_craggy_mountain()
    calibrate_terrain_palette()
    calibrate_sun_exposure()


if __name__ == "__main__":
    main()
