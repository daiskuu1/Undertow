"""Build the woodland pine mesh used on the title map. Run in Blender."""

import math
import random
import sys
from pathlib import Path

import bpy
from mathutils import Vector


rng = random.Random(1864)
verts, faces, slots = [], [], []


def rings(centers, radii, sides, material):
    first = len(verts)
    direction = (Vector(centers[-1]) - Vector(centers[0])).normalized()
    across = direction.cross(Vector((0, 1, 0))).normalized()
    up = direction.cross(across)
    for center, radius in zip(centers, radii):
        for side in range(sides):
            angle = side * math.tau / sides
            radial = math.cos(angle) * across + math.sin(angle) * up
            verts.append(Vector(center) + radial * radius * rng.uniform(.87, 1.13))
    for row in range(len(centers) - 1):
        for side in range(sides):
            a = first + row * sides + side
            b = first + row * sides + (side + 1) % sides
            faces.append((a, b, b + sides, a + sides))
            slots.append(material)


def needles(base, tip, width):
    start = len(verts)
    direction = (tip - base).normalized()
    across = Vector((-direction.y, direction.x, 0)).normalized()
    lift = Vector((0, 0, 1))
    middle = base.lerp(tip, .48)
    verts.extend((base, middle + across * width, tip, middle - across * width,
                  middle + lift * width * .59, middle - lift * width * .22))
    faces.extend(tuple(start + v for v in triangle)
                 for triangle in ((0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4),
                                  (0, 5, 1), (1, 5, 2), (2, 5, 3), (3, 5, 0)))
    slots.extend([rng.choice((1, 1, 2, 3))] * 8)


def tree():
    centers = [(math.sin(z) * .10, math.sin(z * .6) * .06, z)
               for z in (0, .35, 1.5, 3, 5, 7, 9.5, 11.6, 12.35)]
    rings(centers, (.32, .25, .20, .17, .14, .106, .067, .034, .003), 9, 0)
    for ring in range(13):
        z = 2.3 + ring * .75
        reach = (1 - (ring / 14) ** 1.23) * 3.17 + .17
        for i in range(6 if ring < 10 else 4):
            angle = ring * 2.39 + i * math.tau / (6 if ring < 10 else 4) + rng.uniform(-.22, .22)
            radial = Vector((math.cos(angle), math.sin(angle), 0))
            across = Vector((-radial.y, radial.x, 0))
            length = reach * rng.uniform(.72, 1.15)
            origin = Vector((math.sin(z) * .10, math.sin(z * .6) * .06, z + rng.uniform(-.30, .30)))
            bend = origin + radial * length * .53 + Vector((0, 0, -length * .25))
            tip = origin + radial * length + Vector((0, 0, -length * .10))
            rings((origin, bend, tip), (.031, .021, .004), 5, 0)
            for pair in range(1, 7):
                factor = pair / 7
                root = origin.lerp(bend, factor * 2) if factor < .5 else bend.lerp(tip, factor * 2 - 1)
                for side in (-1, 1):
                    spread = length * (.66 - factor * .47) * rng.uniform(.65, 1.2)
                    end = root + across * side * spread + radial * spread * rng.uniform(.65, 1.25)
                    end.z += rng.uniform(-.22, .34) * spread
                    needles(root, end, spread * .41)
                    for step in (.32, .63, .85):
                        edge = root.lerp(end, step)
                        for sign in (-1, 1):
                            offset = spread * (.36 - step * .19) * rng.uniform(.65, 1.25)
                            point = edge + radial * (offset * sign) + across * side * offset * .62
                            point.z += offset * rng.uniform(-.40, .65)
                            needles(edge, point, offset * .39)
            needles(bend, tip + radial * .19, length * .081)


def main():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    tree()
    data = bpy.data.meshes.new("Pine")
    data.from_pydata(verts, [], faces)
    data.update()
    pine = bpy.data.objects.new("SM_TitlePine", data)
    bpy.context.collection.objects.link(pine)
    for name in ("Pine bark", "Dark needles", "New needles", "Dead needles"):
        data.materials.append(bpy.data.materials.new(name))
    for polygon, index in zip(data.polygons, slots):
        polygon.material_index = index
        polygon.use_smooth = index == 0
    bpy.context.view_layer.objects.active = pine
    pine.select_set(True)
    destination = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
    bpy.ops.export_scene.fbx(filepath=str(destination), use_selection=True,
                             apply_unit_scale=True, mesh_smooth_type="FACE")
    print(f"UNDERTOW_PINE_READY {len(faces)} faces {destination}")


if __name__ == "__main__":
    main()
