"""Shared Blender 5.3 helpers for Society V pointy-top hex assets (1m = 100 UE cm)."""

import math
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector

HEX_RADIUS_M = 1.0  # 1.0 m in Blender == 100.0 cm in UE 5.9


def reset_scene() -> None:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0


def make_pbr_material(name: str, base_color: tuple, roughness: float = 0.72, metallic: float = 0.0):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Roughness"].default_value = roughness
        bsdf.inputs["Metallic"].default_value = metallic
    return mat


def create_pointy_hex_prism(name: str, radius: float = HEX_RADIUS_M, top_z: float = 0.08, bottom_z: float = -0.30, bevel: float = 0.04, material=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()
    inner_r = radius - bevel
    outer_verts_bot = []
    outer_verts_top = []
    inner_verts_top = []

    for i in range(6):
        ang = math.radians(60.0 * i - 30.0)
        cx = math.cos(ang)
        cy = math.sin(ang)
        outer_verts_bot.append(bm.verts.new((radius * cx, radius * cy, bottom_z)))
        outer_verts_top.append(bm.verts.new((radius * cx, radius * cy, top_z - bevel * 0.6)))
        inner_verts_top.append(bm.verts.new((inner_r * cx, inner_r * cy, top_z)))

    center_top = bm.verts.new((0.0, 0.0, top_z))
    bm.verts.ensure_lookup_table()

    for i in range(6):
        nxt = (i + 1) % 6
        bm.faces.new((center_top, inner_verts_top[i], inner_verts_top[nxt]))
        bm.faces.new((inner_verts_top[i], outer_verts_top[i], outer_verts_top[nxt], inner_verts_top[nxt]))
        bm.faces.new((outer_verts_top[i], outer_verts_bot[i], outer_verts_bot[nxt], outer_verts_top[nxt]))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()

    if material is not None:
        obj.data.materials.append(material)
    return obj


def export_objects_glb(objects: list, output_path: Path) -> None:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    if objects:
        bpy.context.view_layer.objects.active = objects[0]

    bpy.ops.export_scene.gltf(
        filepath=str(output_path),
        export_format="GLB",
        use_selection=True,
        export_apply=True,
        export_yup=True,
        export_materials="EXPORT",
    )
