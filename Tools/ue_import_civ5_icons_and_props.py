"""
Society V - Import Exact Civ V Icons, 3D Studio Portraits, & 3D Resource Props (UE 5.9)
Imports:
  - All 33 PNG icons & 3D-rendered portraits from Art/UI/Icons/ -> /Game/UI/Icons/ (UI TextureGroup, TC_Default, sRGB)
  - 3D Resource Props: SM_Res_Horses, SM_Res_Salt, SM_Res_Wheat, and updated grounded SM_Mountain_Peak_A -> /Game/Meshes/HighPoly/
  - Grounded earthy-granite M_Alpine_Rock matching the user's Civ V reference mountain!
"""
import glob
import os
import unreal

EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary


def import_ui_icons():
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
            try:
                tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            except Exception:
                pass
            EAL.save_asset(ap, only_if_is_dirty=False)
    print(f"Imported {len(pngs)} Civ V UI icons & 3D portraits into /Game/UI/Icons")


def make_simple_pbr(name, rgb, rough=0.80):
    full = f"/Game/Materials/{name}"
    mat = EAL.load_asset(full) if EAL.does_asset_exist(full) else AT.create_asset(name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(mat)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        mat.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    c = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -220, -80)
    c.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    r = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -220, 60)
    r.set_editor_property("r", float(rough))
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    EAL.save_asset(full, only_if_is_dirty=False)
    return mat


def import_props_and_mountain():
    m_horse_coat = make_simple_pbr("M_Res_HorseCoat", (0.28, 0.14, 0.06), 0.78)
    m_horse_mane = make_simple_pbr("M_Res_HorseMane", (0.08, 0.05, 0.03), 0.86)
    m_salt_crys  = make_simple_pbr("M_Res_SaltCrystal", (0.86, 0.89, 0.92), 0.38)
    m_salt_base  = make_simple_pbr("M_Res_SaltBase", (0.42, 0.40, 0.34), 0.88)
    m_wheat_gold = make_simple_pbr("M_Res_WheatGold", (0.68, 0.56, 0.22), 0.86)

    meshes = ["SM_Res_Horses", "SM_Res_Salt", "SM_Res_Wheat", "SM_Mountain_Peak_A"]
    tasks = []
    for name in meshes:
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

    # Bind materials
    m_alpine = EAL.load_asset("/Game/Materials/M_Alpine_Rock")
    bindings = {
        "SM_Res_Horses": [m_horse_coat, m_horse_mane],
        "SM_Res_Salt":   [m_salt_crys, m_salt_base],
        "SM_Res_Wheat":  [m_wheat_gold],
        "SM_Mountain_Peak_A": [m_alpine, m_alpine],
    }
    for name, mats in bindings.items():
        ap = f"/Game/Meshes/HighPoly/{name}"
        sm = EAL.load_asset(ap)
        if not sm:
            continue
        for i, m in enumerate(mats):
            if m:
                try:
                    sm.set_material(i, m)
                except Exception:
                    pass
        EAL.save_asset(ap, only_if_is_dirty=False)
        print(f"Bound materials to {ap}")


def main():
    import_ui_icons()
    import_props_and_mountain()
    print("CIV V EXACT ICONS, 3D PORTRAITS, & 3D RESOURCE PROPS IMPORTED!")


if __name__ == "__main__":
    main()
