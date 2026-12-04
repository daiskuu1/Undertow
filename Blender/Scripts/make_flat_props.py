"""Model the things still on the table and the chairs in 4B."""

import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).parent))
from make_panel_van import cube, material


BASE = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "Flat4B"


def bands(name, profile, surfaces, segments=64):
    vertices = [(radius * math.cos(angle * math.tau / segments),
                 radius * math.sin(angle * math.tau / segments), height)
                for radius, height, _ in profile for angle in range(segments)]
    faces = [tuple(reversed(range(segments)))]
    for row in range(len(profile) - 1):
        for col in range(segments):
            i = row * segments + col
            j = row * segments + (col + 1) % segments
            faces.append((i, j, j + segments, i + segments))
    faces.append(tuple(range(len(vertices) - segments, len(vertices))))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    part = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(part)
    for surface in surfaces:
        mesh.materials.append(surface)
    for face in mesh.polygons[1:-1]:
        face.material_index = profile[(face.index - 1) // segments][2]
        face.use_smooth = True
    mesh.polygons[-1].material_index = profile[-1][2]
    return part


def tube(name, points, width, surface):
    path = bpy.data.curves.new(name, "CURVE")
    path.dimensions = "3D"
    path.resolution_u = 14
    path.bevel_resolution = 4
    path.bevel_depth = width
    path.use_fill_caps = True
    spline = path.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for point, position in zip(spline.bezier_points, points):
        point.co = position
        point.handle_left_type = "AUTO"
        point.handle_right_type = "AUTO"
    obj = bpy.data.objects.new(name, path)
    bpy.context.collection.objects.link(obj)
    path.materials.append(surface)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.convert(target="MESH")
    for polygon in bpy.context.object.data.polygons:
        polygon.use_smooth = True


def kettle(enamel, silver, rubber):
    bands("Kettle body", [(0.064, 0.000, 1), (.081, .004, 1), (.094, .013, 1),
          (.105, .021, 0), (.115, .052, 0), (.114, .091, 0), (.100, .122, 0),
          (.073, .146, 0), (.048, .154, 1), (.045, .161, 1)], (enamel, silver))
    bands("Removable lid", [(.036, .153, 0), (.052, .155, 1), (.054, .160, 1),
          (.041, .169, 0), (.028, .176, 0), (.020, .186, 2), (.024, .193, 2),
          (.023, .204, 2), (.018, .207, 2)], (enamel, silver, rubber))
    tube("Enamel spout", [(0.089, 0, .079), (.125, 0, .083), (.161, 0, .109),
                         (.189, 0, .149)], .016, enamel)
    tube("Spout rim", [(.180, 0, .135), (.190, 0, .150)], .018, silver)
    tube("Overhead handle", [(-.081, 0, .124), (-.102, 0, .195), (-.071, 0, .259),
                            (.030, 0, .264), (.074, 0, .198), (.073, 0, .137)], .010, silver)
    tube("Bakelite grip", [(-.067, 0, .260), (-.027, 0, .269), (.028, 0, .263)], .020, rubber)
    for x in (-.080, .077):
        cube("Handle bracket", (x, 0, .136), (.029, .040, .028), silver, .005)


def mug(glaze, clay, stripe):
    bands("Glazed mug", [(.028, .000, 1), (.033, .002, 1), (.036, .006, 0),
          (.039, .017, 0), (.044, .059, 0), (.0445, .073, 2), (.045, .077, 0),
          (.0453, .086, 0), (.044, .088, 0), (.040, .088, 0), (.039, .084, 0),
          (.039, .072, 0), (.034, .030, 0), (.029, .014, 0), (.021, .010, 0)], (glaze, clay, stripe))
    tube("Thumb handle", [(0, .040, .068), (0, .067, .071), (0, .078, .051),
                         (0, .063, .029), (0, .038, .031)], .0072, glaze)


def folk_chair(wood):
    cube("Seat", (0, 0, .455), (.437, .414, .039), wood, .017)
    for x in (-.171, .171):
        for y in (-.155, .155):
            obj = cube("Tapered beech leg", (x, y, .228), (.042, .039, .452), wood, .005)
            obj.rotation_euler.x = math.copysign(math.radians(4), y)
            obj.rotation_euler.y = -math.copysign(math.radians(3), x)
        post = cube("Back upright", (x, -.181, .683), (.049, .045, .508), wood, .011)
        post.rotation_euler.x = math.radians(6)
        cube("Seat apron", (x, 0, .411), (.031, .342, .058), wood, .004)
        cube("Leg brace", (x, 0, .177), (.027, .307, .030), wood, .004)
    for y in (-.157, .157):
        cube("Seat cross member", (0, y, .412), (.352, .023, .054), wood, .004)
        cube("Front leg brace", (0, y, .205 if y < 0 else .238), (.338, .025, .031), wood, .004)
    cube("Bottom back rail", (0, -.195, .602), (.352, .032, .046), wood, .008)
    cube("Upper spoon back", (0, -.207, .883), (.377, .041, .081), wood, .014)
    for x in (-.097, 0, .097):
        rail = cube("Back spindle", (x, -.205, .739), (.028, .025, .238), wood, .009)
        rail.rotation_euler.x = math.radians(6)


def export(name):
    bpy.ops.object.select_by_type(type="MESH")
    bpy.ops.export_scene.fbx(filepath=str(BASE / f"{name}.fbx"), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_unit_scale=True, use_mesh_modifiers=True)
    bpy.ops.object.delete(use_global=False)
    print(f"UNDERTOW_FLAT_PROP {name}")


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    BASE.mkdir(parents=True, exist_ok=True)
    enamel = material("Flat_Enamel", (.55, .63, .56), .36)
    silver = material("Flat_Nickel", (.34, .35, .36), .32, .82)
    rubber = material("Flat_Bakelite", (.027, .019, .016), .68)
    glaze = material("Flat_Glaze", (.65, .56, .42), .29)
    clay = material("Flat_Clay", (.27, .16, .08), .88)
    stripe = material("Flat_Blue", (.042, .103, .16), .30)
    wood = material("Flat_Beech", (.26, .12, .056), .61)
    kettle(enamel, silver, rubber)
    export("SM_NanKettle")
    mug(glaze, clay, stripe)
    export("SM_TeaMug")
    folk_chair(wood)
    export("SM_BeechChair")


if __name__ == "__main__":
    main()
