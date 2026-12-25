"""
Society V - Final Visual Material & Unit Mesh Import/Polish Script (UE 5.9)
Run via:
  UnrealEditor-Cmd.exe SocietyV.uproject -AllowCommandletRendering -ExecutePythonScript=G:/Game Development/Projects/society-v/Tools/ue_polish_materials_and_units.py -unattended -nop4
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


def make_const3(mat, r, g, b, x, y):
    n = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return n


def make_const(mat, v, x, y):
    n = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def fix_nanite_and_hism_flags():
    """Ensure every material used on Nanite or HISM meshes has proper usage flags."""
    mats = [
        "/Game/Materials/M_Alpine_Rock",
        "/Game/Materials/M_Alpine_Snow",
        "/Game/Materials/M_City_StonePBR",
        "/Game/Materials/M_City_RoofPBR",
        "/Game/Materials/M_City_CobblePBR",
        "/Game/Meshes/HighPoly/MI_Ruins_Stone",
        "/Game/Meshes/HighPoly/MI_Ruins_Moss",
        "/Game/Meshes/HighPoly/MI_Barb_Wood",
        "/Game/Meshes/HighPoly/MI_Barb_Hide",
        "/Game/Meshes/HighPoly/MI_Barb_Fire",
        "/Game/Meshes/HighPoly/MI_Ore_Rock",
        "/Game/Meshes/HighPoly/MI_Ore_Vein",
    ]
    for p in mats:
        if not EAL.does_asset_exist(p):
            continue
        m = EAL.load_asset(p)
        if isinstance(m, unreal.Material):
            m.set_editor_property("used_with_instanced_static_meshes", True)
            try:
                m.set_editor_property("used_with_nanite", True)
            except Exception:
                pass
            MEL.recompile_material(m)
            EAL.save_asset(p, only_if_is_dirty=False)
            print(f"Updated Nanite/HISM flags on {p}")


def upgrade_river_material():
    """Deep natural Mediterranean river teal matching ocean palette (no neon cyan!)."""
    mat = get_or_create_mat("M_SocietyRiver")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("two_sided", False)

    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -800, 0)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -800, -160)
    mask_xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -620, -160)
    mask_xy.set_editor_property("r", True)
    mask_xy.set_editor_property("g", True)
    mask_xy.set_editor_property("b", False)
    mask_xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", mask_xy, "")

    uv_scale = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -440, -160)
    MEL.connect_material_expressions(mask_xy, "", uv_scale, "A")
    MEL.connect_material_expressions(make_const(mat, 0.006, -620, -40), "", uv_scale, "B")

    panner = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -260, -160)
    panner.set_editor_property("speed_x", 0.14)
    panner.set_editor_property("speed_y", 0.06)
    MEL.connect_material_expressions(uv_scale, "", panner, "Coordinate")
    MEL.connect_material_expressions(time_n, "", panner, "Time")

    n_tex = EAL.load_asset("/Game/Textures/T_PH_Snow_N")
    if n_tex:
        ns = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -60, 120)
        ns.set_editor_property("texture", n_tex)
        ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        MEL.connect_material_expressions(panner, "", ns, "UVs")
        # Gentle subtle water ripples
        flat = make_const3(mat, 0.0, 0.0, 1.0, -60, 290)
        lerp_n = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 160, 140)
        MEL.connect_material_expressions(flat, "", lerp_n, "A")
        MEL.connect_material_expressions(ns, "", lerp_n, "B")
        MEL.connect_material_expressions(make_const(mat, 0.25, -40, 360), "", lerp_n, "Alpha")
        MEL.connect_material_property(lerp_n, "", unreal.MaterialProperty.MP_NORMAL)

    # Rich realistic river water color (deep sapphire-teal, never glowing cyan)
    col = make_const3(mat, 0.032, 0.145, 0.210, 0, -180)
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(make_const(mat, 0.08, 0, -40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(make_const(mat, 0.72, 0, 40), "", unreal.MaterialProperty.MP_SPECULAR)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyRiver", only_if_is_dirty=False)
    print("Upgraded M_SocietyRiver")


def upgrade_cloud_fog_material():
    """Soft painterly Civ V sunlit white billowing clouds (Unlit Emissive, never black!)."""
    mat = get_or_create_mat("M_SocietyCloudFog")
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)

    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -720, 220)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, -160)
    mask_xy = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -920, -160)
    mask_xy.set_editor_property("r", True)
    mask_xy.set_editor_property("g", True)
    mask_xy.set_editor_property("b", False)
    mask_xy.set_editor_property("a", False)
    MEL.connect_material_expressions(wp, "", mask_xy, "")

    time_n = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -1100, 20)

    # Two drifting cloud octaves using T_PH_Snow_D (natural organic puffy cloud texture!)
    snow_d = EAL.load_asset("/Game/Textures/T_PH_Snow_D")
    uv1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -740, -240)
    MEL.connect_material_expressions(mask_xy, "", uv1, "A")
    MEL.connect_material_expressions(make_const(mat, 0.00055, -900, -260), "", uv1, "B")
    pan1 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -560, -240)
    pan1.set_editor_property("speed_x", 0.008)
    pan1.set_editor_property("speed_y", 0.004)
    MEL.connect_material_expressions(uv1, "", pan1, "Coordinate")
    MEL.connect_material_expressions(time_n, "", pan1, "Time")

    uv2 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -740, -60)
    MEL.connect_material_expressions(mask_xy, "", uv2, "A")
    MEL.connect_material_expressions(make_const(mat, 0.00135, -900, -60), "", uv2, "B")
    pan2 = MEL.create_material_expression(mat, unreal.MaterialExpressionPanner, -560, -60)
    pan2.set_editor_property("speed_x", -0.005)
    pan2.set_editor_property("speed_y", 0.009)
    MEL.connect_material_expressions(uv2, "", pan2, "Coordinate")
    MEL.connect_material_expressions(time_n, "", pan2, "Time")

    if snow_d:
        t1 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -340, -260)
        t1.set_editor_property("texture", snow_d)
        MEL.connect_material_expressions(pan1, "", t1, "UVs")

        t2 = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -340, -40)
        t2.set_editor_property("texture", snow_d)
        MEL.connect_material_expressions(pan2, "", t2, "UVs")

        # Average cloud puffs
        cloud_avg = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -100, -140)
        MEL.connect_material_expressions(t1, "R", cloud_avg, "A")
        MEL.connect_material_expressions(t2, "R", cloud_avg, "B")
        MEL.connect_material_expressions(make_const(mat, 0.45, -240, 120), "", cloud_avg, "Alpha")

        # Warm sunlit Civ V parchment-white tops & soft sky-blue cloud shadows (Emissive Unlit)
        col_shadow = make_const3(mat, 0.72, 0.77, 0.84, -100, -340)
        col_sun = make_const3(mat, 0.96, 0.95, 0.92, -100, -240)
        col_lerp = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 140, -260)
        MEL.connect_material_expressions(col_shadow, "", col_lerp, "A")
        MEL.connect_material_expressions(col_sun, "", col_lerp, "B")
        MEL.connect_material_expressions(cloud_avg, "", col_lerp, "Alpha")
        MEL.connect_material_property(col_lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        # Organic puffy cloud edge: saturate(VertexAlpha * 1.45 - (1 - cloud_avg) * 0.55)
        one_minus = MEL.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -60, 80)
        MEL.connect_material_expressions(cloud_avg, "", one_minus, "")
        erode = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, 80, 80)
        MEL.connect_material_expressions(one_minus, "", erode, "A")
        MEL.connect_material_expressions(make_const(mat, 0.50, -60, 180), "", erode, "B")

        va_boost = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -60, 260)
        MEL.connect_material_expressions(vc, "A", va_boost, "A")
        MEL.connect_material_expressions(make_const(mat, 1.38, -240, 320), "", va_boost, "B")

        sub = MEL.create_material_expression(mat, unreal.MaterialExpressionSubtract, 220, 160)
        MEL.connect_material_expressions(va_boost, "", sub, "A")
        MEL.connect_material_expressions(erode, "", sub, "B")

        sat = MEL.create_material_expression(mat, unreal.MaterialExpressionSaturate, 380, 160)
        MEL.connect_material_expressions(sub, "", sat, "")
        MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
    else:
        MEL.connect_material_property(make_const3(mat, 0.92, 0.92, 0.90, 0, 0), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        MEL.connect_material_property(vc, "A", unreal.MaterialProperty.MP_OPACITY)

    MEL.recompile_material(mat)
    EAL.save_asset("/Game/Materials/M_SocietyCloudFog", only_if_is_dirty=False)
    print("Upgraded M_SocietyCloudFog with sunlit Unlit billowing painterly clouds!")


def create_realistic_unit_materials():
    """Realistic bronze/iron armor, muted woven team cloth, dark leather/wood, natural skin."""
    # Slot 0: Bronze/Iron Armor
    m0 = get_or_create_mat("M_Unit_ArmorBronze")
    MEL.delete_all_material_expressions(m0)
    MEL.connect_material_property(make_const3(m0, 0.54, 0.45, 0.28, -200, -100), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(make_const(m0, 0.80, -200, 20), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(make_const(m0, 0.36, -200, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m0)
    EAL.save_asset("/Game/Materials/M_Unit_ArmorBronze", only_if_is_dirty=False)

    # Slot 1: Muted Woven Historical Team Cloth (NOT glowing magenta plastic!)
    m1 = get_or_create_mat("M_SocietyUnitTeam")
    MEL.delete_all_material_expressions(m1)
    tp = MEL.create_material_expression(m1, unreal.MaterialExpressionVectorParameter, -420, -120)
    tp.set_editor_property("parameter_name", "TeamColor")
    tp.set_editor_property("default_value", unreal.LinearColor(0.42, 0.12, 0.26, 1.0))
    # Tone down saturation/brightness slightly for grounded historical wool dye
    mul = MEL.create_material_expression(m1, unreal.MaterialExpressionMultiply, -180, -120)
    MEL.connect_material_expressions(tp, "", mul, "A")
    MEL.connect_material_expressions(make_const(m1, 0.68, -340, 20), "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(make_const(m1, 0.0, -180, 40), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(make_const(m1, 0.84, -180, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m1)
    EAL.save_asset("/Game/Materials/M_SocietyUnitTeam", only_if_is_dirty=False)

    # Slot 2: Dark Oak Wood & Tanned Leather
    m2 = get_or_create_mat("M_Unit_LeatherWood")
    MEL.delete_all_material_expressions(m2)
    MEL.connect_material_property(make_const3(m2, 0.20, 0.12, 0.065, -200, -100), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(make_const(m2, 0.0, -200, 20), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(make_const(m2, 0.86, -200, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m2)
    EAL.save_asset("/Game/Materials/M_Unit_LeatherWood", only_if_is_dirty=False)

    # Slot 3: Warm Historical Skin
    m3 = get_or_create_mat("M_Unit_Skin")
    MEL.delete_all_material_expressions(m3)
    MEL.connect_material_property(make_const3(m3, 0.66, 0.48, 0.36, -200, -100), "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(make_const(m3, 0.0, -200, 20), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(make_const(m3, 0.72, -200, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m3)
    EAL.save_asset("/Game/Materials/M_Unit_Skin", only_if_is_dirty=False)

    return m0, m1, m2, m3


def import_and_bind_units(mats):
    unit_fbxs = [
        "SM_Unit_Warrior_Squad",
        "SM_Unit_Archer_Squad",
        "SM_Unit_Settler_Caravan",
        "SM_Unit_Worker_Squad",
    ]
    tasks = []
    for name in unit_fbxs:
        fbx = f"G:/Game Development/Projects/society-v/Art/Exports/{name}.fbx"
        if not os.path.exists(fbx):
            print(f"MISSING FBX: {fbx}")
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

    m0, m1, m2, m3 = mats
    for name in unit_fbxs:
        asset_path = f"/Game/Meshes/HighPoly/{name}"
        sm = EAL.load_asset(asset_path)
        if not sm:
            continue
        for idx, m in enumerate([m0, m1, m2, m3]):
            try:
                sm.set_material(idx, m)
            except Exception:
                pass
        EAL.save_asset(asset_path, only_if_is_dirty=False)
        print(f"Bound 4 realistic PBR materials to {asset_path}")


def main():
    fix_nanite_and_hism_flags()
    upgrade_river_material()
    upgrade_cloud_fog_material()
    mats = create_realistic_unit_materials()
    import_and_bind_units(mats)
    print("VISUAL MATERIAL & UNIT POLISH COMPLETE!")


if __name__ == "__main__":
    main()
