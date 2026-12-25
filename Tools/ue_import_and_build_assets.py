"""Headless UE 5.9 Editor Python pipeline:
1. Imports 2K CC0 Poly Haven photogrammetry PBR textures + painterly Civ V cloud fog sheet.
2. Imports real CC0 Poly Haven photogrammetry 3D GLTF trees & mountain cliffs (with real alpha-masked leaf/needle cards).
3. Builds UE 5.9 Master PBR Materials (M_SocietyTerrain, M_SocietyWater w/ shoreline foam, M_SocietyCloudFog painterly canopy, M_SocietyBorder, M_SocietyUnitTeam).
4. Wires real 2K Poly Haven masonry/terracotta/cobble PBR maps onto the Classical City and enables HISM instancing on ALL materials.
5. Rebuilds the sunlit /Game/Maps/SocietyV_Main level with Lumen GI & SkyAtmosphere.
"""

from pathlib import Path
import unreal

REPO_ROOT = Path(__file__).resolve().parent.parent
TEX_DIR = REPO_ROOT / "Art" / "Textures"
PH_MODELS_DIR = REPO_ROOT / "Art" / "PolyHaven" / "Models"
FBX_DIR = REPO_ROOT / "Art" / "Blender" / "Exports" / "HighPoly"

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def ensure_dir(content_path: str) -> None:
    if not EAL.does_directory_exist(content_path):
        EAL.make_directory(content_path)


def import_textures() -> dict:
    ensure_dir("/Game/Textures")
    tasks = []
    files = sorted(list(TEX_DIR.glob("*.png")) + list(TEX_DIR.glob("*.jpg")))
    for img in files:
        asset_path = f"/Game/Textures/{img.stem}"
        if not EAL.does_asset_exist(asset_path):
            task = unreal.AssetImportTask()
            task.filename = str(img)
            task.destination_path = "/Game/Textures"
            task.destination_name = img.stem
            task.automated = True
            task.replace_existing = True
            task.save = True
            tasks.append(task)

    if tasks:
        AT.import_asset_tasks(tasks)

    loaded = {}
    for img in files:
        asset_path = f"/Game/Textures/{img.stem}"
        tex = EAL.load_asset(asset_path)
        if tex:
            if img.stem.endswith("_N"):
                tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                tex.set_editor_property("srgb", False)
            elif img.stem.endswith("_R"):
                tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
                tex.set_editor_property("srgb", False)
            else:
                tex.set_editor_property("srgb", True)
            EAL.save_asset(asset_path, only_if_is_dirty=False)
            loaded[img.stem] = tex
    unreal.log(f"SocietyV: Ready with {len(loaded)} PBR textures (including 2K Poly Haven photogrammetry).")
    return loaded


def import_polyhaven_gltf_models() -> dict:
    """Import real CC0 Poly Haven photogrammetry trees & mountain crags via UE 5.9 Interchange glTF."""
    ensure_dir("/Game/Meshes/Photogrammetry")
    imported_meshes = {}

    for model_dir in sorted(PH_MODELS_DIR.iterdir()):
        if not model_dir.is_dir():
            continue
        gltf_files = list(model_dir.glob("*.gltf"))
        if not gltf_files:
            continue
        gltf = gltf_files[0]
        dest_pkg = f"/Game/Meshes/Photogrammetry/{model_dir.name}"
        ensure_dir(dest_pkg)

        existing = [a for a in EAL.list_assets(dest_pkg, recursive=True) if isinstance(EAL.load_asset(a), unreal.StaticMesh)]
        if not existing:
            task = unreal.AssetImportTask()
            task.filename = str(gltf)
            task.destination_path = dest_pkg
            task.automated = True
            task.replace_existing = True
            task.save = True
            AT.import_asset_tasks([task])

        # Enable HISM instancing on ALL materials inside this photogrammetry folder & save StaticMesh path
        for asset_path in EAL.list_assets(dest_pkg, recursive=True):
            obj = EAL.load_asset(asset_path)
            if isinstance(obj, unreal.Material):
                obj.set_editor_property("used_with_instanced_static_meshes", True)
                MEL.recompile_material(obj)
                EAL.save_asset(asset_path, only_if_is_dirty=False)
            elif isinstance(obj, unreal.MaterialInstanceConstant):
                parent = obj.get_editor_property("parent")
                if isinstance(parent, unreal.Material):
                    parent.set_editor_property("used_with_instanced_static_meshes", True)
                    MEL.recompile_material(parent)
                    EAL.save_asset(parent.get_path_name().split(".")[0], only_if_is_dirty=False)
                EAL.save_asset(asset_path, only_if_is_dirty=False)
            elif isinstance(obj, unreal.StaticMesh):
                imported_meshes[model_dir.name] = obj.get_path_name()
                EAL.save_asset(asset_path, only_if_is_dirty=False)

    unreal.log(f"SocietyV: Photogrammetry StaticMeshes ready: {imported_meshes}")
    return imported_meshes


def create_or_reset_material(name: str, pkg_path: str = "/Game/Materials"):
    ensure_dir(pkg_path)
    full_path = f"{pkg_path}/{name}"
    if EAL.does_asset_exist(full_path):
        mat = EAL.load_asset(full_path)
        MEL.delete_all_material_expressions(mat)
    else:
        factory = unreal.MaterialFactoryNew()
        mat = AT.create_asset(name, pkg_path, unreal.Material, factory)
    return mat, full_path


def add_expr(mat, cls, x: int, y: int):
    return MEL.create_material_expression(mat, cls, x, y)


def add_mask(mat, x: int, y: int, r: bool, g: bool, b: bool, a: bool):
    m = add_expr(mat, unreal.MaterialExpressionComponentMask, x, y)
    m.set_editor_property("r", r)
    m.set_editor_property("g", g)
    m.set_editor_property("b", b)
    m.set_editor_property("a", a)
    return m


def add_const(mat, val: float, x: int, y: int):
    c = add_expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", float(val))
    return c


def add_const3(mat, r: float, g: float, b: float, x: int, y: int):
    c = add_expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    c.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return c


def add_tex_sample(mat, tex, uv_node, x: int, y: int, is_normal: bool = False):
    node = add_expr(mat, unreal.MaterialExpressionTextureSample, x, y)
    node.set_editor_property("texture", tex)
    if is_normal:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    elif not tex.get_editor_property("srgb"):
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    else:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if uv_node is not None:
        MEL.connect_material_expressions(uv_node, "", node, "UVs")
    return node


def build_terrain_material(textures: dict):
    """M_SocietyTerrain: 2K Poly Haven Photogrammetry 5-Layer PBR Terrain + Slope Cliff Rock + Explored Parchment Shroud."""
    mat, path = create_or_reset_material("M_SocietyTerrain")

    # World-aligned tiling UVs + macro breakup UV
    wpos = add_expr(mat, unreal.MaterialExpressionWorldPosition, -1500, -200)
    mask_xy = add_mask(mat, -1320, -200, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")

    uv_scale = add_const(mat, 0.0032, -1320, -80)
    uv_mul = add_expr(mat, unreal.MaterialExpressionMultiply, -1140, -180)
    MEL.connect_material_expressions(mask_xy, "", uv_mul, "A")
    MEL.connect_material_expressions(uv_scale, "", uv_mul, "B")

    # Macro UV (4.3x larger) for subtle painterly tone modulation that kills any tiling grid
    macro_scale = add_const(mat, 0.00075, -1320, 80)
    macro_uv = add_expr(mat, unreal.MaterialExpressionMultiply, -1140, 80)
    MEL.connect_material_expressions(mask_xy, "", macro_uv, "A")
    MEL.connect_material_expressions(macro_scale, "", macro_uv, "B")

    t_grass_d = add_tex_sample(mat, textures["T_PH_Grassland_D"], uv_mul, -860, -640)
    t_plains_d = add_tex_sample(mat, textures["T_PH_Plains_D"], uv_mul, -860, -400)
    t_desert_d = add_tex_sample(mat, textures["T_PH_Desert_D"], uv_mul, -860, -160)
    t_tundra_d = add_tex_sample(mat, textures["T_PH_Tundra_D"], uv_mul, -860, 80)
    t_cliff_d = add_tex_sample(mat, textures["T_PH_CliffRock_D"], uv_mul, -860, 320)

    t_grass_n = add_tex_sample(mat, textures["T_PH_Grassland_N"], uv_mul, -860, 620, is_normal=True)
    t_plains_n = add_tex_sample(mat, textures["T_PH_Plains_N"], uv_mul, -860, 860, is_normal=True)
    t_desert_n = add_tex_sample(mat, textures["T_PH_Desert_N"], uv_mul, -860, 1100, is_normal=True)
    t_cliff_n = add_tex_sample(mat, textures["T_PH_CliffRock_N"], uv_mul, -860, 1340, is_normal=True)

    # Subtle Civ V painterly warm color calibration per biome
    def tint(node, r, g, b, y):
        c = add_const3(mat, r, g, b, -640, y - 40)
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -520, y)
        MEL.connect_material_expressions(node, "RGB", m, "A")
        MEL.connect_material_expressions(c, "", m, "B")
        return m

    grass_cal = tint(t_grass_d, 0.85, 1.08, 0.72, -620)   # Lush sunlit Civ V Mediterranean green
    plains_cal = tint(t_plains_d, 1.18, 1.06, 0.72, -380)  # Golden Civ V steppe savanna
    desert_cal = tint(t_desert_d, 1.12, 0.98, 0.78, -140)  # Warm Saharan sand

    vcol = add_expr(mat, unreal.MaterialExpressionVertexColor, -860, -900)

    def weighted(node, vcol_pin: str, y: int):
        m = add_expr(mat, unreal.MaterialExpressionMultiply, -340, y)
        MEL.connect_material_expressions(node, "", m, "A")
        MEL.connect_material_expressions(vcol, vcol_pin, m, "B")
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

    # Macro tonal variation using aerial grass rock luminance (kills any tiling pattern from strategic altitude!)
    t_macro = add_tex_sample(mat, textures["T_PH_Plains_R"], macro_uv, -160, -760)
    c_m_lo = add_const(mat, 0.80, -160, -900)
    c_m_hi = add_const(mat, 1.18, -160, -840)
    macro_mod = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 20, -780)
    MEL.connect_material_expressions(c_m_lo, "", macro_mod, "A")
    MEL.connect_material_expressions(c_m_hi, "", macro_mod, "B")
    MEL.connect_material_expressions(t_macro, "R", macro_mod, "Alpha")

    biome_varied = add_expr(mat, unreal.MaterialExpressionMultiply, 180, -340)
    MEL.connect_material_expressions(biome_col, "", biome_varied, "A")
    MEL.connect_material_expressions(macro_mod, "", biome_varied, "B")

    # Slope-driven Alpine Cliff Rock on hillsides (VertexNormalWS.Z)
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

    # Multi-layer 2K Normal blending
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
    unreal.log("SocietyV: Built 2K Poly Haven Photogrammetry M_SocietyTerrain")


def build_water_material(textures: dict):
    """M_SocietyWater: Sunlit Civ V Ocean with dual scrolling wave normals, turquoise coast, & animated white shoreline foam."""
    mat, path = create_or_reset_material("M_SocietyWater")

    wpos = add_expr(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    mask_xy = add_mask(mat, -1000, 0, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")

    uv_scale = add_const(mat, 0.0024, -1000, 120)
    base_uv = add_expr(mat, unreal.MaterialExpressionMultiply, -820, 20)
    MEL.connect_material_expressions(mask_xy, "", base_uv, "A")
    MEL.connect_material_expressions(uv_scale, "", base_uv, "B")

    panner1 = add_expr(mat, unreal.MaterialExpressionPanner, -620, -40)
    panner1.set_editor_property("speed_x", 0.016)
    panner1.set_editor_property("speed_y", 0.010)
    MEL.connect_material_expressions(base_uv, "", panner1, "Coordinate")

    panner2 = add_expr(mat, unreal.MaterialExpressionPanner, -620, 180)
    panner2.set_editor_property("speed_x", -0.013)
    panner2.set_editor_property("speed_y", 0.019)
    uv2_scale = add_const(mat, 1.75, -820, 220)
    uv2 = add_expr(mat, unreal.MaterialExpressionMultiply, -700, 180)
    MEL.connect_material_expressions(base_uv, "", uv2, "A")
    MEL.connect_material_expressions(uv2_scale, "", uv2, "B")
    MEL.connect_material_expressions(uv2, "", panner2, "Coordinate")

    wn1 = add_tex_sample(mat, textures["T_Water_N"], panner1, -400, -40, is_normal=True)
    wn2 = add_tex_sample(mat, textures["T_Water_N"], panner2, -400, 200, is_normal=True)
    n_blend = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -140, 80)
    MEL.connect_material_expressions(wn1, "RGB", n_blend, "A")
    MEL.connect_material_expressions(wn2, "RGB", n_blend, "B")
    c_half = add_const(mat, 0.5, -320, 140)
    MEL.connect_material_expressions(c_half, "", n_blend, "Alpha")

    # VertexColor.R = Depth (0=turquoise coast, 1=deep Civ V sapphire), VertexColor.G = Shoreline Foam, VertexColor.B = Shroud
    vcol = add_expr(mat, unreal.MaterialExpressionVertexColor, -580, -340)
    c_shallow = add_const3(mat, 0.07, 0.38, 0.48, -580, -540)
    c_deep = add_const3(mat, 0.015, 0.09, 0.25, -580, -440)
    water_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -300, -440)
    MEL.connect_material_expressions(c_shallow, "", water_col, "A")
    MEL.connect_material_expressions(c_deep, "", water_col, "B")
    MEL.connect_material_expressions(vcol, "R", water_col, "Alpha")

    # Animated white coastal shoreline foam
    c_foam = add_const3(mat, 0.88, 0.93, 0.96, -300, -600)
    foam_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, -80, -440)
    MEL.connect_material_expressions(water_col, "", foam_col, "A")
    MEL.connect_material_expressions(c_foam, "", foam_col, "B")
    MEL.connect_material_expressions(vcol, "G", foam_col, "Alpha")

    c_shroud = add_const3(mat, 0.05, 0.07, 0.11, -80, -600)
    final_col = add_expr(mat, unreal.MaterialExpressionLinearInterpolate, 140, -440)
    MEL.connect_material_expressions(foam_col, "", final_col, "A")
    MEL.connect_material_expressions(c_shroud, "", final_col, "B")
    MEL.connect_material_expressions(vcol, "B", final_col, "Alpha")

    rough = add_const(mat, 0.09, 140, -160)
    spec = add_const(mat, 0.90, 140, -80)

    MEL.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n_blend, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    MEL.recompile_material(mat)
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("SocietyV: Built M_SocietyWater with coastal foam & animated wave normals")


def build_cloud_and_border_materials(textures: dict):
    # 1. Civ V Painterly Drifting Cumulus Cloud Blanket (Continuous translucent cloud canopy — ZERO 3D cloud balls!)
    mat_c, path_c = create_or_reset_material("M_SocietyCloudFog")
    mat_c.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat_c.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    wpos = add_expr(mat_c, unreal.MaterialExpressionWorldPosition, -900, 0)
    mask_xy = add_mask(mat_c, -720, 0, True, True, False, False)
    MEL.connect_material_expressions(wpos, "", mask_xy, "")
    c_scale = add_const(mat_c, 0.00072, -720, 120)
    uv = add_expr(mat_c, unreal.MaterialExpressionMultiply, -540, 20)
    MEL.connect_material_expressions(mask_xy, "", uv, "A")
    MEL.connect_material_expressions(c_scale, "", uv, "B")

    panner = add_expr(mat_c, unreal.MaterialExpressionPanner, -380, 20)
    panner.set_editor_property("speed_x", 0.0045)
    panner.set_editor_property("speed_y", 0.0022)
    MEL.connect_material_expressions(uv, "", panner, "Coordinate")

    t_cloud = add_tex_sample(mat_c, textures["T_CivV_CloudFog_D"], panner, -160, 0)
    vcol = add_expr(mat_c, unreal.MaterialExpressionVertexColor, -160, 220)

    MEL.connect_material_property(t_cloud, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(vcol, "A", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(mat_c)
    EAL.save_asset(path_c, only_if_is_dirty=False)

    # 2. Crisp Cultural Border / Hex Grid / Selection Overlay Material
    mat_b, path_b = create_or_reset_material("M_SocietyBorder")
    mat_b.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat_b.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    vc = add_expr(mat_b, unreal.MaterialExpressionVertexColor, -320, 0)
    boost = add_const(mat_b, 1.30, -320, 160)
    em = add_expr(mat_b, unreal.MaterialExpressionMultiply, -120, 0)
    MEL.connect_material_expressions(vc, "RGB", em, "A")
    MEL.connect_material_expressions(boost, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(vc, "A", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(mat_b)
    EAL.save_asset(path_b, only_if_is_dirty=False)

    # 3. Team-Colored Unit Shield/Tunic PBR Material
    mat_u, path_u = create_or_reset_material("M_SocietyUnitTeam")
    tparam = add_expr(mat_u, unreal.MaterialExpressionVectorParameter, -260, -80)
    tparam.set_editor_property("parameter_name", "TeamColor")
    tparam.set_editor_property("default_value", unreal.LinearColor(0.45, 0.12, 0.55, 1.0))
    urough = add_const(mat_u, 0.52, -260, 100)
    MEL.connect_material_property(tparam, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(urough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat_u)
    EAL.save_asset(path_u, only_if_is_dirty=False)
    unreal.log("SocietyV: Built painterly M_SocietyCloudFog, M_SocietyBorder, M_SocietyUnitTeam")


def enhance_city_and_unit_materials(textures: dict):
    """Wire real 2K Poly Haven Byzantine stone walls, clay roof tiles, and cobblestone PBR maps onto Classical City & ensure HISM flag on all HighPoly materials."""
    for asset_path in EAL.list_assets("/Game/Meshes/HighPoly", recursive=False):
        obj = EAL.load_asset(asset_path)
        if isinstance(obj, unreal.Material):
            obj.set_editor_property("used_with_instanced_static_meshes", True)
            MEL.recompile_material(obj)
            EAL.save_asset(asset_path, only_if_is_dirty=False)

    def wire_pbr(mat_asset_path: str, diff_key: str, norm_key: str, rough_key: str, tiling: float):
        if not EAL.does_asset_exist(mat_asset_path):
            return
        mat = EAL.load_asset(mat_asset_path)
        if not isinstance(mat, unreal.Material):
            return
        mat.set_editor_property("used_with_instanced_static_meshes", True)
        MEL.delete_all_material_expressions(mat)
        uv = add_expr(mat, unreal.MaterialExpressionTextureCoordinate, -640, 0)
        uv.set_editor_property("u_tiling", tiling)
        uv.set_editor_property("v_tiling", tiling)
        td = add_tex_sample(mat, textures[diff_key], uv, -380, -180)
        tn = add_tex_sample(mat, textures[norm_key], uv, -380, 60, is_normal=True)
        tr = add_tex_sample(mat, textures[rough_key], uv, -380, 300)
        MEL.connect_material_property(td, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        MEL.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
        MEL.connect_material_property(tr, "R", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.recompile_material(mat)
        EAL.save_asset(mat_asset_path, only_if_is_dirty=False)

    wire_pbr("/Game/Meshes/HighPoly/MI_City_Cobble", "T_PH_Cobble_D", "T_PH_Cobble_N", "T_PH_Cobble_R", 4.0)
    wire_pbr("/Game/Meshes/HighPoly/MI_City_Stucco", "T_PH_CityStone_D", "T_PH_CityStone_N", "T_PH_CityStone_R", 2.5)
    wire_pbr("/Game/Meshes/HighPoly/MI_City_Terracotta", "T_PH_RoofTiles_D", "T_PH_RoofTiles_N", "T_PH_RoofTiles_R", 3.5)
    wire_pbr("/Game/Meshes/HighPoly/MI_Mtn_Rock", "T_PH_CliffRock_D", "T_PH_CliffRock_N", "T_PH_CliffRock_R", 2.5)
    wire_pbr("/Game/Meshes/HighPoly/MI_Mtn_Snow", "T_PH_Snow_D", "T_PH_Snow_N", "T_PH_Snow_R", 2.5)
    unreal.log("SocietyV: Wired real 2K Poly Haven PBR maps onto City & Mountain materials.")


def build_playable_level():
    ensure_dir("/Game/Maps")
    map_path = "/Game/Maps/SocietyV_Main"
    if EAL.does_asset_exist(map_path):
        EAL.delete_asset(map_path)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_sub.new_level(map_path)

    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(-44.0, -36.0, 0.0))
    sun.set_actor_label("CivV_SunLight")
    sun_comp = sun.light_component
    sun_comp.set_intensity(9.0)
    sun_comp.set_light_color(unreal.LinearColor(1.0, 0.94, 0.84, 1.0))
    sun_comp.set_editor_property("atmosphere_sun_light", True)
    sun_comp.set_editor_property("cast_shadows", True)

    sky_atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    sky_atmo.set_actor_label("CivV_SkyAtmosphere")

    sky_light = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky_light.set_actor_label("CivV_SkyLight")
    sl_comp = sky_light.light_component
    sl_comp.set_editor_property("real_time_capture", True)
    sl_comp.set_intensity(1.25)

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    fog.set_actor_label("CivV_AerialFog")
    fog_comp = fog.component
    fog_comp.set_editor_property("fog_density", 0.0018)
    fog_comp.set_editor_property("start_distance", 3200.0)
    try:
        fog_comp.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.55, 0.68, 0.86, 1.0))
    except Exception:
        pass

    ppv = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("CivV_PostProcess")
    ppv.set_editor_property("unbound", True)
    settings = ppv.get_editor_property("settings")
    settings.set_editor_property("override_auto_exposure_min_brightness", True)
    settings.set_editor_property("override_auto_exposure_max_brightness", True)
    settings.set_editor_property("auto_exposure_min_brightness", 0.90)
    settings.set_editor_property("auto_exposure_max_brightness", 1.30)
    ppv.set_editor_property("settings", settings)

    level_sub.save_current_level()
    unreal.log(f"SocietyV: Saved sunlit /Game/Maps/SocietyV_Main")


def main():
    textures = import_textures()
    import_polyhaven_gltf_models()
    build_terrain_material(textures)
    build_water_material(textures)
    build_cloud_and_border_materials(textures)
    enhance_city_and_unit_materials(textures)
    build_playable_level()
    unreal.log("SocietyV: Full Poly Haven 2K PBR & Photogrammetry pipeline complete!")


if __name__ == "__main__":
    main()
