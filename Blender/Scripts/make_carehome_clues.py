"""Build the three objects the player handles while exploring the care home."""

import math
from pathlib import Path

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
EXPORT = ROOT / "Blender" / "Props" / "CareHomeClues"
PROOF = ROOT / "Saved" / "ProducerTools" / "CareHomeEvidence"


def material(name, color, roughness, metallic=0.0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    return mat


def assign(name, mat, bevel=0):
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(mat)
    if bevel:
        edge = obj.modifiers.new("Rounded manufacturing edge", "BEVEL")
        edge.width = bevel
        edge.segments = 3
        obj.modifiers.new("Corner normals", "WEIGHTED_NORMAL")
    return obj


def box(name, at, size, mat, bevel=0.00055, yaw=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at)
    bpy.context.object.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj = assign(name, mat, bevel)
    obj.rotation_euler.z = yaw
    return obj


def cylinder(name, at, radius, depth, mat, segments=32):
    bpy.ops.mesh.primitive_cylinder_add(vertices=segments, radius=radius, depth=depth, location=at)
    return assign(name, mat, min(0.00055, depth / 5))


def type_on_top(label, x, y, z, size, mat, font, align="CENTER"):
    bpy.ops.object.text_add(location=(x, y, z))
    type_obj = bpy.context.object
    type_obj.data.body = label
    type_obj.data.size = size
    type_obj.data.align_x = align
    type_obj.data.font = font
    bpy.ops.object.convert(target="MESH")
    return assign(label, mat)


def recorder(font):
    housing = material("Recorder_OlivePolymer", (0.105, 0.116, 0.090), 0.53)
    rubber = material("Recorder_CharcoalRubber", (0.026, 0.026, 0.023), 0.83)
    alloy = material("Recorder_BrushedAlloy", (0.32, 0.31, 0.26), 0.41, 0.68)
    speaker = material("Recorder_CoarseSpeakerCloth", (0.036, 0.034, 0.029), 0.93)
    ivory = material("Recorder_WornLegend", (0.60, 0.55, 0.42), 0.65)
    tape = material("Recorder_TapeBrown", (0.074, 0.046, 0.031), 0.30)
    red = material("Recorder_OxideRed", (0.32, 0.063, 0.040), 0.60)

    box("Lower housing", (0, 0, 0.022), (0.292, 0.168, 0.040), rubber, 0.007)
    box("Ash and olive upper shell", (0, 0, 0.046), (0.296, 0.170, 0.031), housing, 0.008)
    box("Front aluminum trim", (0, -0.084, 0.043), (0.269, 0.0045, 0.0105), alloy, 0.0015)
    box("Key tray", (0.061, -0.055, 0.062), (0.149, 0.035, 0.006), rubber, 0.002)
    box("Tape surround", (0.062, 0.021, 0.062), (0.147, 0.083, 0.005), rubber, 0.003)
    box("Cassette shell", (0.062, 0.021, 0.066), (0.125, 0.069, 0.006), housing, 0.0013)
    box("Tape window", (0.062, 0.022, 0.069), (0.092, 0.034, 0.003), rubber, 0.0009)
    box("Spool guide", (0.061, 0.022, 0.0708), (0.059, 0.013, 0.0019), tape, 0.0004)
    for x in (0.034, 0.090):
        cylinder("Tape around the spool", (x, 0.022, 0.0717), 0.015, 0.0025, tape, 40)
        cylinder("Tape hub", (x, 0.022, 0.0731), 0.010, 0.0028, ivory, 36)
        cylinder("Dark receiver spindle", (x, 0.022, 0.075), 0.005, 0.0018, rubber, 24)
        for tab in range(6):
            angle = tab * math.tau / 6
            box("Drive teeth", (x + 0.0054 * math.cos(angle), 0.022 + 0.0054 * math.sin(angle), 0.0754),
                (0.0024, 0.0014, 0.0013), ivory, 0.00015, angle)

    box("Speaker mounting plate", (-0.083, 0.017, 0.061), (0.095, 0.106, 0.004), alloy, 0.004)
    box("Speaker mesh", (-0.083, 0.017, 0.063), (0.086, 0.095, 0.004), speaker, 0.003)
    for index in range(26):
        line_y = -0.027 + index * 0.0036
        line_width = 0.080 - max(0, abs(index - 12.5) - 9) * 0.004
        box("Stamped grille bar", (-0.083, line_y, 0.066), (line_width, 0.0015, 0.0014),
            housing, 0.00035)

    for index, (text, mat) in enumerate((("ZAPIS", red), ("GRAJ", housing), ("STOP", ivory), ("  <<", housing), (">>  ", housing))):
        x = 0.005 + index * 0.028
        box("Mechanical transport key", (x, -0.052, 0.069), (0.023, 0.026, 0.013), mat, 0.002)
        ink = rubber if text == "STOP" else ivory
        type_on_top(text, x, -0.0545, 0.0758, 0.0035, ink, font)

    for x in (-0.127, 0.128):
        for y in (-0.056, 0.065):
            cylinder("Countersunk screw", (x, y, 0.0615), 0.003, 0.0016, alloy, 20)
            box("Screwdriver slot", (x, y, 0.0625), (0.0038, 0.0006, 0.00040), rubber)
            box("Isolation foot", (x, y, 0.004), (0.018, 0.014, 0.007), rubber, 0.0015)

    box("Paper archive label", (-0.079, -0.056, 0.062), (0.082, 0.021, 0.001), ivory, 0.00025)
    type_on_top("PRZYSTAŃ  /  31", -0.079, -0.058, 0.0627, 0.006, rubber, font)


def chart(font):
    board = material("Chart_DarkFiberboard", (0.15, 0.094, 0.058), 0.87)
    paper = material("Chart_WarmPaper", (0.60, 0.53, 0.39), 0.92)
    ruled = material("Chart_RuleInk", (0.16, 0.19, 0.15), 0.90)
    clip = material("Chart_SatinSteel", (0.31, 0.32, 0.30), 0.40, 0.81)
    pencil = material("Chart_PencilInk", (0.039, 0.036, 0.028), 0.89)
    box("Fiberboard", (0, 0, 0.004), (0.244, 0.329, 0.008), board, 0.004)
    box("Lower document", (0.004, -0.006, 0.009), (0.211, 0.297, 0.0017), paper, 0.0004, 0.015)
    box("Top document", (-0.004, -0.008, 0.011), (0.208, 0.297, 0.002), paper, 0.0004)
    box("Clamp back", (0, 0.137, 0.017), (0.103, 0.027, 0.012), clip, 0.0035)
    box("Folded clip", (0, 0.125, 0.024), (0.079, 0.019, 0.007), clip, 0.002)
    for x in (-0.039, 0.039):
        cylinder("Clip rivet", (x, 0.139, 0.024), 0.004, 0.002, clip)
    type_on_top("KARTA DYŻURU", -0.084, 0.089, 0.0122, 0.015, pencil, font, "LEFT")
    type_on_top("31     /     21:40", -0.084, 0.062, 0.0122, 0.010, ruled, font, "LEFT")
    for row in range(7):
        y = 0.044 - row * 0.022
        box("Preprinted rule", (-0.005, y, 0.0121), (0.173, 0.00062, 0.00024), ruled, 0)
    type_on_top("Podano leki.", -0.084, 0.028, 0.0122, 0.010, pencil, font, "LEFT")
    type_on_top("Przesadzić do fotela", -0.084, 0.006, 0.0122, 0.010, pencil, font, "LEFT")
    type_on_top("przy trzecim oknie.", -0.084, -0.016, 0.0122, 0.010, pencil, font, "LEFT")


def postcard(font):
    old_card = material("Postcard_UncoatedBoard", (0.62, 0.55, 0.42), 0.94)
    faded_blue = material("Postcard_FadedBlueInk", (0.079, 0.109, 0.135), 0.90)
    stamp = material("Postcard_FadedPostage", (0.29, 0.11, 0.084), 0.92)
    box("Postcard", (0, 0, 0.0014), (0.149, 0.105, 0.0028), old_card, 0.0012)
    box("Postage mark", (0.050, 0.034, 0.0029), (0.026, 0.022, 0.00025), stamp, 0.0005, -0.045)
    box("Printed divider", (0.004, 0, 0.0029), (0.00045, 0.088, 0.00022), faded_blue, 0)
    for y in (0.013, -0.001, -0.015):
        box("Address line", (0.035, y, 0.0029), (0.045, 0.00035, 0.00022), faded_blue, 0)
    type_on_top("Tato,", -0.064, 0.030, 0.0031, 0.010, faded_blue, font, "LEFT")
    type_on_top("przyjadę", -0.064, 0.013, 0.0031, 0.009, faded_blue, font, "LEFT")
    type_on_top("w niedzielę.", -0.064, -0.002, 0.0031, 0.009, faded_blue, font, "LEFT")
    type_on_top("K.", -0.031, -0.029, 0.0031, 0.010, faded_blue, font, "LEFT")


def television(font):
    housing = material("TV_DarkABS", (0.062, 0.066, 0.058), 0.55)
    trim = material("TV_FadedVentPlastic", (0.112, 0.113, 0.092), 0.66)
    bezel = material("TV_DarkBezel", (0.026, 0.027, 0.023), 0.49)
    screen = material("TV_PhosphorGlass", (0.072, 0.095, 0.088), 0.22, 0.16)
    led = material("TV_PowerLED", (0.27, 0.35, 0.12), 0.46)
    box("Rounded CRT shell", (0, 0.008, 0.170), (0.383, 0.321, 0.319), housing, 0.022)
    box("Rear neck moulding", (0, 0.142, 0.180), (0.309, 0.101, 0.239), bezel, 0.023)
    box("Front frame", (0, -0.150, 0.168), (0.369, 0.039, 0.301), trim, 0.016)
    box("Screen gasket", (-0.037, -0.170, 0.171), (0.276, 0.016, 0.240), bezel, 0.018)

    vertices, faces = [], []
    columns, rows = 32, 24
    for row in range(rows + 1):
        v = (row / rows) * 2 - 1
        for column in range(columns + 1):
            u = (column / columns) * 2 - 1
            x = -0.037 + 0.125 * u * (1 - 0.088 * abs(v) ** 6)
            y = -0.182 - 0.018 * max(0, 1 - 0.65 * u * u - 0.65 * v * v)
            z = 0.171 + 0.102 * v * (1 - 0.054 * abs(u) ** 6)
            vertices.append((x, y, z))
            if row and column:
                a = len(vertices) - 1
                b = a - columns - 1
                faces.append((b - 1, b, a, a - 1))
    glass = bpy.data.meshes.new("Curved CRT glass")
    glass.from_pydata(vertices, [], faces)
    glass.update()
    glass.materials.append(screen)
    for polygon in glass.polygons:
        polygon.use_smooth = True
    tube = bpy.data.objects.new("Curved CRT glass", glass)
    bpy.context.collection.objects.link(tube)

    box("Speaker recess", (0.132, -0.173, 0.192), (0.060, 0.009, 0.135), bezel, 0.006)
    for row in range(17):
        box("Speaker slit", (0.132, -0.180, 0.131 + row * 0.0071), (0.050, 0.0040, 0.0016), trim, 0.00055)
    for x in (0.116, 0.150):
        box("Channel button", (x, -0.174, 0.102), (0.023, 0.012, 0.015), trim, 0.002)
    box("Power indicator", (0.137, -0.173, 0.077), (0.010, 0.007, 0.004), led, 0.0005)
    for index in range(12):
        box("Horizontal cooling slit", (-0.110 + index * 0.020, 0.071, 0.330),
            (0.003, 0.087, 0.0008), bezel, 0.0004)
    for x in (-0.139, 0.139):
        for y in (-0.095, 0.115):
            box("Rubber rest", (x, y, 0.006), (0.031, 0.033, 0.012), bezel, 0.002)


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def preview(scene):
    stage = material("Studio_Felt", (0.065, 0.056, 0.047), 0.92)
    box("Display surface", (0, 0, -0.010), (3, 3, 0.01), stage)
    for name, pos, color, intensity, diameter in (
        ("Window light", (-0.29, -0.42, 0.52), (0.78, 0.88, 1.0), 24, 0.45),
        ("Hall spill", (0.36, 0.25, 0.42), (1.0, 0.78, 0.55), 16, 0.27),
    ):
        light = bpy.data.lights.new(name, "AREA")
        light.energy = intensity
        light.color = color
        light.size = diameter
        obj = bpy.data.objects.new(name, light)
        bpy.context.collection.objects.link(obj)
        obj.location = pos
        aim(obj, (0, 0, 0.025))
    bpy.ops.object.camera_add(location=(0.32, -0.48, 0.39))
    scene.camera = bpy.context.object
    scene.camera.data.lens = 60
    aim(scene.camera, (0, 0, 0.032))
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 20
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1100
    scene.render.resolution_y = 760
    scene.render.resolution_percentage = 100
    scene.render.filepath = str(PROOF / "CareHomeRecorder_Blender.png")
    bpy.ops.render.render(write_still=True)


def main():
    EXPORT.mkdir(parents=True, exist_ok=True)
    PROOF.mkdir(parents=True, exist_ok=True)
    for name, build in (("CareRecorder", recorder), ("CareChart", chart), ("CarePostcard", postcard), ("CareTV", television)):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.unit_settings.system = "METRIC"
        font = bpy.data.fonts.load(str(ROOT / "Art" / "UI" / "Grenze-Regular.ttf"))
        build(font)
        bpy.ops.object.select_all(action="SELECT")
        bpy.ops.export_scene.fbx(filepath=str(EXPORT / f"SM_{name}.fbx"), use_selection=True,
            object_types={"MESH"}, axis_forward="-Y", axis_up="Z", apply_unit_scale=True,
            use_mesh_modifiers=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(EXPORT / f"{name}.blend"))
        if name == "CareRecorder":
            preview(scene)


if __name__ == "__main__":
    main()
