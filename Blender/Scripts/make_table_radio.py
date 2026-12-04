"""Model and render the original tabletop radio that appears in 3B."""

import math
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[2]
EXPORT = ROOT / "Blender" / "Props" / "TableRadio"
PROOF = ROOT / "Saved" / "Screenshots" / "Art"


def surface(name, base, roughness, metallic=0, glow=0):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*base, 1)
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*base, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    if glow:
        shader.inputs["Emission Color"].default_value = (*base, 1)
        shader.inputs["Emission Strength"].default_value = glow
    return material


def assign(name, material, bevel=0):
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(material)
    if bevel:
        mod = obj.modifiers.new("Machined edge", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        obj.modifiers.new("Weighted corner normals", "WEIGHTED_NORMAL")
    return obj


def box(name, origin, size, material, bevel=0.001):
    bpy.ops.mesh.primitive_cube_add(size=1, location=origin)
    bpy.context.object.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return assign(name, material, bevel)


def knob(name, x, z, radius, depth, material):
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=radius, depth=depth,
                                      location=(x, -0.083, z), rotation=(math.pi / 2, 0, 0))
    return assign(name, material, 0.0007)


def marking(value, x, z, size, material):
    bpy.ops.object.text_add(location=(x, -0.0708, z), rotation=(math.pi / 2, 0, 0))
    obj = bpy.context.object
    obj.data.body = value
    obj.data.size = size
    obj.data.align_x = "CENTER"
    obj.data.align_y = "CENTER"
    bpy.ops.object.convert(target="MESH")
    return assign(f"Dial {value}", material)


def make_radio():
    veneer = surface("Radio_Walnut", (0.127, 0.052, 0.023), 0.48)
    wood_tree = veneer.node_tree
    wood_shader = wood_tree.nodes.get("Principled BSDF")
    grain = wood_tree.nodes.new("ShaderNodeTexNoise")
    grain.inputs["Scale"].default_value = 7.0
    grain.inputs["Detail"].default_value = 5.0
    coords = wood_tree.nodes.new("ShaderNodeTexCoord")
    stretch = wood_tree.nodes.new("ShaderNodeVectorMath")
    stretch.operation = "MULTIPLY"
    stretch.inputs[1].default_value = (1, 21, 31)
    wood_tree.links.new(coords.outputs["Object"], stretch.inputs[0])
    wood_tree.links.new(stretch.outputs["Vector"], grain.inputs["Vector"])
    grain_color = wood_tree.nodes.new("ShaderNodeValToRGB")
    grain_color.color_ramp.elements[0].color = (0.047, 0.016, 0.007, 1)
    grain_color.color_ramp.elements[1].color = (0.21, 0.087, 0.038, 1)
    wood_tree.links.new(grain.outputs["Fac"], grain_color.inputs["Fac"])
    wood_tree.links.new(grain_color.outputs["Color"], wood_shader.inputs["Base Color"])

    black = surface("Radio_Bakelite", (0.028, 0.031, 0.034), 0.43)
    grille = surface("Radio_Grille", (0.19, 0.124, 0.064), 0.62, 0.31)
    cloth = surface("Radio_SpeakerCloth", (0.023, 0.019, 0.017), 0.91)
    chrome = surface("Radio_BrushedAlloy", (0.43, 0.44, 0.40), 0.32, 0.78)
    offwhite = surface("Radio_DialLettering", (0.69, 0.58, 0.37), 0.58)
    dial = surface("Radio_DialGlass", (0.037, 0.037, 0.025), 0.35)
    indicator = surface("Radio_DialNeedle", (0.82, 0.205, 0.048), 0.43, glow=0.28)

    box("Walnut cabinet", (0, 0.004, 0.113), (0.402, 0.148, 0.202), veneer, 0.014)
    box("Composite rear cover", (0, 0.079, 0.114), (0.366, 0.018, 0.172), black, 0.008)
    box("Recessed face plate", (0, -0.068, 0.116), (0.368, 0.017, 0.164), black, 0.006)
    box("Grille surround", (-0.086, -0.078, 0.115), (0.178, 0.007, 0.143), chrome, 0.003)
    box("Grille cloth", (-0.086, -0.083, 0.115), (0.166, 0.007, 0.132), cloth, 0.006)
    for row in range(20):
        length = 0.155 - 0.0025 * max(0, abs(row - 9.5) - 6)
        box(f"Speaker rib {row + 1}", (-0.086, -0.088, 0.055 + row * 0.0063),
            (length, 0.003, 0.0014), grille, 0.00045)
    box("Crystal bezel", (0.091, -0.078, 0.151), (0.149, 0.009, 0.056), chrome, 0.003)
    box("Crystal window", (0.091, -0.084, 0.151), (0.141, 0.010, 0.047), dial, 0.002)
    for number, value in enumerate(("88", "92", "96", "100", "104", "108")):
        x = 0.031 + number * 0.024
        type_obj = marking(value, x, 0.155, 0.0064, offwhite)
        type_obj.location.y = -0.0893
    for mark in range(26):
        length = 0.005 if mark % 5 == 0 else 0.0030
        box(f"FM dial graduation {mark}", (0.031 + mark * 0.0048, -0.0896, 0.146),
            (0.00065, 0.0007, length), offwhite, 0)
    box("Dial needle", (0.109, -0.0902, 0.153), (0.0012, 0.0008, 0.031), indicator, 0)
    wordmark = marking("BRACKEN  /  FM", 0.091, 0.174, 0.0062, offwhite)
    wordmark.location.y = -0.0893
    for control, x in (("Tuning", 0.130), ("Volume", 0.049)):
        knob(control + " collar", x, 0.086, 0.021, 0.012, chrome)
        cap = knob(control + " grip", x, 0.086, 0.0179, 0.015, black)
        cap.location.y = -0.090
        box(control + " position stripe", (x, -0.099, 0.094), (0.0013, 0.001, 0.008), offwhite, 0)
    for x in (-0.143, 0.143):
        for y in (-0.042, 0.053):
            box("Rubber foot", (x, y, 0.009), (0.028, 0.024, 0.015), black, 0.003)
    for x in (-0.165, 0.165):
        for z in (0.048, 0.186):
            screw = knob("Fastener", x, z, 0.0032, 0.002, chrome)
            screw.location.y = 0.089


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def area(name, origin, color, strength, size):
    light = bpy.data.lights.new(name, "AREA")
    light.energy = strength
    light.color = color
    light.shape = "DISK"
    light.size = size
    obj = bpy.data.objects.new(name, light)
    bpy.context.collection.objects.link(obj)
    obj.location = origin
    aim(obj, (0, 0, 0.12))


def main():
    EXPORT.mkdir(parents=True, exist_ok=True)
    PROOF.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    make_radio()
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.export_scene.fbx(
        filepath=str(EXPORT / "SM_Radio_Tabletop.fbx"), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        apply_unit_scale=True, use_mesh_modifiers=True,
    )
    bpy.ops.wm.save_as_mainfile(filepath=str(EXPORT / "TableRadio.blend"))

    stage = surface("Studio plinth", (0.062, 0.069, 0.075), 0.72)
    box("Studio Ground", (0, 0, -0.015), (5, 5, 0.025), stage)
    area("Cloudy key", (-0.58, -0.66, 0.72), (0.77, 0.89, 1.0), 33, 0.69)
    area("Warm rim", (0.42, 0.23, 0.45), (1.0, 0.70, 0.42), 23, 0.30)
    area("Soft front", (0.48, -0.66, 0.37), (1.0, 0.89, 0.75), 6, 0.43)
    bpy.ops.object.camera_add(location=(0.39, -0.82, 0.35))
    scene.camera = bpy.context.object
    scene.camera.data.lens = 62
    aim(scene.camera, (0, 0, 0.115))
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 900
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(PROOF / "TableRadio_Blender.png")
    bpy.ops.render.render(write_still=True)


main()
