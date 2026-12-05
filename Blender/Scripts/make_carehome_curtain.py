"""Fold a narrow cotton curtain panel for the dawn veranda shot."""

import math
from pathlib import Path
import bpy

root = Path(__file__).resolve().parents[2]
out = root / "Blender" / "Props" / "CareHomeClues"
out.mkdir(parents=True, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system = "METRIC"
width, height = .51, 2.92
columns, rows = 90, 44
vertices = []
faces = []
for r in range(rows + 1):
    v = r / rows
    spread = 1.0 - 0.16 * v + 0.06 * math.sin(v * math.pi)
    for c in range(columns + 1):
        u = c / columns
        x = (u - 0.5) * width * spread + 0.017 * math.sin(v * 2.9)
        flutes = (
            0.060 * math.sin(u * math.tau * 5 + v * 0.55)
            + 0.011 * math.sin(u * math.tau * 13 + math.sin(v * 4.1))
        )
        y = flutes * (0.63 + 0.37 * v) + 0.021 * math.sin(math.pi * v)
        z = v * height + 0.014 * math.sin(u * math.tau * 4.1) * (1.0 - v) ** 2
        vertices.append((x, y, z))
        if r and c:
            idx = len(vertices) - 1
            prev = idx - columns - 1
            faces.append((prev - 1, prev, idx, idx - 1))

mesh = bpy.data.meshes.new("Folded cotton")
mesh.from_pydata(vertices, [], faces)
mesh.update()
obj = bpy.data.objects.new("Veranda curtain panel", mesh)
bpy.context.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
uv = mesh.uv_layers.new(name="Cloth")
for polygon in mesh.polygons:
    polygon.use_smooth = True
    for loop in polygon.loop_indices:
        point = mesh.loops[loop].vertex_index
        uv.data[loop].uv = (point % (columns + 1) / columns, point // (columns + 1) / rows)
shell = obj.modifiers.new("Lined cloth", "SOLIDIFY")
shell.thickness = 0.002
bpy.ops.object.modifier_apply(modifier=shell.name)
mat = bpy.data.materials.new("Care_CottonLinen")
mat.diffuse_color = (.38, .39, .28, 1)
mat.use_nodes = True
bsdf = mat.node_tree.nodes["Principled BSDF"]
bsdf.inputs["Base Color"].default_value = mat.diffuse_color
bsdf.inputs["Roughness"].default_value = .86
obj.data.materials.append(mat)
bpy.ops.export_scene.fbx(filepath=str(out / "SM_CareDayCurtain.fbx"), use_selection=True,
    object_types={"MESH"}, axis_forward="-Y", axis_up="Z", apply_unit_scale=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out / "CareDayCurtain.blend"))
