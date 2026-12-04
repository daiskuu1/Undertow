"""Model an original compact panel van and a separate cabin for UNDERTOW."""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Blender" / "Props" / "PanelVan"
PROOF = ROOT / "Saved" / "Screenshots" / "Art"


def material(name, color, roughness, metallic=0, emission=0):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1)
    result.use_nodes = True
    shader = result.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Emission Color"].default_value = (*color, 1)
    shader.inputs["Emission Strength"].default_value = emission
    return result


def assign(name, surface, bevel=0):
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(surface)
    round_edges(obj, bevel)
    return obj


def round_edges(obj, size):
    if size:
        bevel = obj.modifiers.new("Radius", "BEVEL")
        bevel.width = size
        bevel.segments = 3
        obj.modifiers.new("Face normals", "WEIGHTED_NORMAL")


def cube(name, at, size, surface, bevel=0, pitch=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at)
    obj = bpy.context.object
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.rotation_euler.y = math.radians(pitch)
    return assign(name, surface, bevel)


def cylinder(name, at, radius, depth, surface, bevel=0):
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=48, radius=radius, depth=depth, location=at, rotation=(math.pi / 2, 0, 0)
    )
    return assign(name, surface, bevel)


def hull(name, sections, surface, bevel=0):
    vertices = [(x, y, z) for x, outline in sections for y, z in outline]
    stride = len(sections[0][1])
    faces = [tuple(reversed(range(stride)))]
    for row in range(len(sections) - 1):
        for col in range(stride):
            anchor = row * stride + col
            neighbor = row * stride + (col + 1) % stride
            faces.append((anchor, neighbor, neighbor + stride, anchor + stride))
    faces.append(tuple(range(len(vertices) - stride, len(vertices))))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(surface)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj.select_set(False)
    round_edges(obj, bevel)
    return obj


def lower_section(width, upper, bottom):
    return [
        (-width * 0.94, bottom), (-width, bottom + 0.20), (-width * 0.98, upper - 0.08),
        (-width * 0.88, upper), (width * 0.88, upper), (width * 0.98, upper - 0.08),
        (width, bottom + 0.20), (width * 0.94, bottom),
    ]


def top_section(width, top, bottom):
    return [
        (-width, bottom), (-width * 0.98, top - 0.10), (-width * 0.88, top),
        (width * 0.88, top), (width * 0.98, top - 0.10), (width, bottom),
    ]


def clear_selection():
    bpy.ops.object.select_all(action="DESELECT")


def arch(body, x, surfaces):
    cutter = cylinder("Wheel housing cutter", (x, 0, 0.353), 0.416, 2.4, surfaces["Rubber"])
    clear_selection()
    body.select_set(True)
    bpy.context.view_layer.objects.active = body
    boolean = body.modifiers.new("Wheel housing", "BOOLEAN")
    boolean.operation = "DIFFERENCE"
    boolean.object = cutter
    bpy.ops.object.modifier_apply(modifier=boolean.name)
    bpy.data.objects.remove(cutter, do_unlink=True)


def exterior(m):
    body = hull("Lower pressed steel shell", [
        (x, lower_section(w, z, bottom)) for x, w, z, bottom in (
            (-2.23, .79, .95, .38), (-2.12, .86, 1.06, .32), (-1.50, .90, 1.14, .32),
            (-0.89, .91, 1.17, .32), (1.66, .91, 1.18, .32),
            (2.05, .86, 1.17, .34), (2.13, .80, 1.13, .39),
        )
    ], m["Paint"])
    for x in (-1.41, 1.29):
        arch(body, x, m)
    round_edges(body, 0.021)
    roof = [(-1.36, .86, 1.22), (-1.18, .84, 1.44), (-.70, .83, 1.92),
            (-.52, .86, 1.98), (1.77, .87, 1.98), (2.03, .84, 1.90), (2.11, .80, 1.78)]
    hull("Cab and roof steel", [(x, top_section(w, z, 1.102)) for x, w, z in roof], m["Paint"], .024)
    cube("Raked windshield", (-.96, 0, 1.654), (.59, 1.44, .029), m["Glass"], .012, -45)
    for y in (-.877, .877):
        sign = -1 if y < 0 else 1
        hull(f"Cab glass {sign}", [
            (x, top_section(.007, top, 1.26)) for x, top in (
                (-1.164, 1.32), (-.705, 1.802), (-.575, 1.862), (.029, 1.862),
            )
        ], m["Glass"], .003).location.y = y
        cube(f"Recessed side cargo panel {sign}", (.92, y, 1.56), (1.715, .052, .57), m["Panel"], .033)
        cube(f"Side rub rail {sign}", (.56, sign * .919, .744), (2.24, .043, .048), m["Rubber"], .009)
        cube(f"Door seam {sign}", (.09, sign * .918, 1.04), (.013, .018, .58), m["Rubber"], .004)
        cube(f"Side door handle {sign}", (.255, sign * .927, 1.119), (.129, .028, .036), m["Rubber"], .012)
        cube(f"Mirror mount {sign}", (-.782, sign * .920, 1.346), (.12, .14, .072), m["Rubber"], .019)
        cube(f"Side mirror housing {sign}", (-.794, sign * 1.035, 1.412), (.092, .19, .145), m["Rubber"], .026)
        cube(f"Side mirror glass {sign}", (-.742, sign * 1.039, 1.416), (.014, .156, .105), m["Glass"], .012)
        cube(f"Front lamp {sign}", (-2.165, sign * .639, .852), (.145, .372, .192), m["Lens"], .033)
        cube(f"Front indicator {sign}", (-2.146, sign * .795, .825), (.169, .104, .141), m["Amber"], .028)
        cube(f"Rear lamp {sign}", (2.093, sign * .738, 1.022), (.090, .162, .315), m["Red"], .023)
        cube(f"Rear upper lamp strip {sign}", (2.144, sign * .738, 1.097), (.024, .142, .065), m["Amber"], .012)
        cube(f"Rear door glass {sign}", (2.105, sign * .373, 1.475), (.079, .573, .441), m["Glass"], .043)
        for x in (-1.41, 1.29):
            cylinder(f"Tire {x} {sign}", (x, sign * .867, .363), .364, .21, m["Rubber"], .024)
            cylinder(f"Wheel steel {x} {sign}", (x, sign * .981, .363), .242, .028, m["Alloy"], .012)
            cylinder(f"Wheel center {x} {sign}", (x, sign * 1.001, .363), .080, .019, m["Panel"], .009)
            for index in range(6):
                angle = index * math.tau / 6
                position = (x + .149 * math.cos(angle), sign * .998, .363 + .149 * math.sin(angle))
                cylinder(f"Wheel recess {x} {sign} {index}", position, .036, .01, m["Rubber"], .003)
    cube("Front bumper", (-2.155, 0, .461), (.203, 1.77, .203), m["Rubber"], .043)
    cube("Rear bumper", (2.112, 0, .474), (.177, 1.76, .18), m["Rubber"], .037)
    cube("Rear center seam", (2.134, 0, 1.162), (.021, .016, 1.285), m["Rubber"], .003)
    cube("Rear door handle", (2.146, -.096, .994), (.037, .108, .036), m["Rubber"], .012)
    cube("Rear plate", (2.141, .29, .707), (.024, .34, .095), m["Plate"], .008)
    cube("Front grille backing", (-2.225, 0, .775), (.035, .877, .195), m["Rubber"], .018)
    for z in (.715, .756, .798, .839):
        cube("Front grille bar", (-2.247, 0, z), (.018, .842, .018), m["Panel"], .004)
    cube("Front plate", (-2.271, 0, .503), (.021, .337, .097), m["Plate"], .008)


def cabin(m):
    cube("Cab floor", (-.49, 0, .36), (2.74, 1.75, .12), m["Rubber"], .055)
    cube("Cab headliner", (-.40, 0, 1.96), (2.64, 1.76, .12), m["Headliner"], .067)
    cube("Bulkhead", (.75, 0, 1.148), (.10, 1.76, 1.52), m["Headliner"], .045)
    cube("Instrument cowl", (-1.27, 0, 1.151), (.65, 1.68, .21), m["Rubber"], .092, -9)
    cube("Dashboard", (-1.46, 0, .994), (.48, 1.70, .27), m["Panel"], .064)
    cube("Dark windscreen", (-1.78, 0, 1.553), (.047, 1.64, .75), m["Glass"], .038, -15)
    for y in (-.884, .884):
        side = 1 if y > 0 else -1
        cube(f"Door card {side}", (-.48, y, .97), (2.40, .12, 1.03), m["Panel"], .072)
        cube(f"Side glass {side}", (-.49, y, 1.602), (2.49, .083, .66), m["Glass"], .037)
        cube(f"Side pillar {side}", (.54, y, 1.6), (.11, .135, .74), m["Headliner"], .026)
        cube(f"Arm rest {side}", (-.28, y * .932, 1.064), (.63, .143, .075), m["Rubber"], .03)
        cube(f"Seat plinth {side}", (.24, side * .429, .486), (.56, .53, .24), m["Rubber"], .07)
        cube(f"Seat cushion {side}", (.124, side * .429, .646), (.630, .565, .19), m["Cloth"], .085)
        cube(f"Seat back {side}", (.410, side * .429, 1.04), (.18, .555, .71), m["Cloth"], .075, -11)
        cube(f"Headrest {side}", (.482, side * .429, 1.514), (.163, .285, .245), m["Cloth"], .066, -11)
    cube("Mirror support", (-1.16, 0, 1.848), (.068, .064, .221), m["Rubber"], .018, 19)
    cube("Mirror frame", (-1.067, 0, 1.736), (.055, .39, .142), m["Rubber"], .025)
    glass = bpy.data.meshes.new("Mirror glass")
    glass.from_pydata(
        [(-1.036, -.174, 1.683), (-1.036, .174, 1.683),
         (-1.036, .174, 1.789), (-1.036, -.174, 1.789)],
        [], [(0, 1, 2, 3)],
    )
    glass.update()
    uvs = glass.uv_layers.new(name="Mirror UV")
    for index, uv in enumerate(((1, 0), (0, 0), (0, 1), (1, 1))):
        uvs.data[index].uv = uv
    mirror = bpy.data.objects.new("Mirror glass", glass)
    bpy.context.collection.objects.link(mirror)
    glass.materials.append(m["Mirror"])
    cube("Column", (-.95, .463, .993), (.37, .125, .11), m["Rubber"], .032, -21)
    bpy.ops.mesh.primitive_torus_add(major_segments=40, minor_segments=10, location=(-.753, .464, 1.04),
                                    rotation=(0, math.pi / 2 - .23, 0), major_radius=.187, minor_radius=.017)
    assign("Steering wheel", m["Rubber"])
    cube("Steering horn pad", (-.751, .464, 1.039), (.026, .254, .119), m["Rubber"], .026, -15)


def export(name):
    bpy.ops.object.select_by_type(type="MESH")
    bpy.ops.export_scene.fbx(
        filepath=str(OUT / (name + ".fbx")), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        apply_unit_scale=True, use_mesh_modifiers=True,
    )


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    surfaces = {
        "Paint": ((.285, .340, .375), .48, .17, 0),
        "Panel": ((.155, .190, .209), .53, .12, 0),
        "Rubber": ((.021, .024, .026), .78, 0, 0),
        "Glass": ((.026, .050, .063), .18, .32, 0),
        "Alloy": ((.334, .357, .356), .33, .71, 0),
        "Lens": ((.650, .654, .590), .22, .1, 0),
        "Amber": ((.504, .146, .026), .26, .08, .05),
        "Red": ((.43, .018, .016), .29, .08, .07),
        "Plate": ((.64, .62, .53), .57, 0, 0),
        "Cloth": ((.122, .131, .129), .92, 0, 0),
        "Headliner": ((.164, .164, .149), .83, 0, 0),
        "Mirror": ((.025, .030, .042), .14, .88, 0),
    }
    return {name: material(f"Van_{name}", *values) for name, values in surfaces.items()}


def render_exterior(palette):
    scene = bpy.context.scene
    cube("Preview ground", (0, 0, -.10), (100, 100, .19), palette["Panel"])
    for name, at, color, strength, size in (
        ("Driveway softbox", (-1.4, -4.5, 6), (.78, .87, 1.0), 1650, 4.2),
        ("Distant practical", (2.9, 2.0, 3.4), (1.0, .73, .45), 640, 2.6),
        ("Rear fill", (2.4, -2.0, 2.7), (.63, .76, .91), 210, 4.0),
    ):
        light = bpy.data.lights.new(name, "AREA")
        light.color, light.energy, light.size = color, strength, size
        obj = bpy.data.objects.new(name, light)
        bpy.context.collection.objects.link(obj)
        obj.location = at
        aim(obj, (0, 0, .85))
    bpy.ops.object.camera_add(location=(5.4, -7.5, 3.3))
    scene.camera = bpy.context.object
    scene.camera.data.lens = 58
    aim(scene.camera, (0, 0, .96))
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 900
    scene.render.resolution_percentage = 100
    scene.render.filepath = str(PROOF / "PanelVan_Blender.png")
    bpy.ops.render.render(write_still=True)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    PROOF.mkdir(parents=True, exist_ok=True)
    if "--cabin-only" not in sys.argv:
        palette = setup()
        exterior(palette)
        export("SM_PanelVan_Exterior")
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "PanelVan_Exterior.blend"))
        render_exterior(palette)
    palette = setup()
    cabin(palette)
    export("SM_PanelVan_Cabin")
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "PanelVan_Cabin.blend"))


if __name__ == "__main__":
    main()
