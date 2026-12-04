"""Model the Tenant's coat silhouette, visible hand and closed storm hood."""

import math
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[2]
EXPORT = ROOT / "Blender" / "Tenant" / "WetCoat"
PROOF = ROOT / "Saved" / "Screenshots" / "Art"


def surface(name, base, roughness, cloth=False):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*base, 1)
    mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*base, 1)
    shader.inputs["Roughness"].default_value = roughness
    if cloth:
        texture = tree.nodes.new("ShaderNodeTexNoise")
        texture.inputs["Scale"].default_value = 24
        texture.inputs["Detail"].default_value = 4
        wet = tree.nodes.new("ShaderNodeValToRGB")
        wet.color_ramp.elements[0].position = 0.26
        wet.color_ramp.elements[0].color = (0.18, 0.18, 0.18, 1)
        wet.color_ramp.elements[1].position = 0.69
        wet.color_ramp.elements[1].color = (0.66, 0.66, 0.66, 1)
        tree.links.new(texture.outputs["Fac"], wet.inputs["Fac"])
        tree.links.new(wet.outputs["Color"], shader.inputs["Roughness"])
        weave = tree.nodes.new("ShaderNodeTexNoise")
        weave.inputs["Scale"].default_value = 240
        weave.inputs["Detail"].default_value = 2
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.21
        bump.inputs["Distance"].default_value = 0.003
        tree.links.new(weave.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def strip(name, rings, material, closed, thickness=0):
    vertices = [point for ring in rings for point in ring]
    width = len(rings[0])
    faces = []
    for row in range(len(rings) - 1):
        for column in range(width if closed else width - 1):
            current = row * width + column
            next_col = row * width + (column + 1) % width
            faces.append((current, next_col, next_col + width, current + width))
    if closed and not thickness:
        faces.extend([tuple(reversed(range(width))), tuple(range(len(vertices) - width, len(vertices)))])
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    uvs = data.uv_layers.new(name="Coat UV")
    for polygon in data.polygons:
        columns = [index % width for index in polygon.vertices]
        at_seam = closed and 0 in columns and width - 1 in columns
        for loop_index in polygon.loop_indices:
            row, column = divmod(data.loops[loop_index].vertex_index, width)
            u = column / (width if closed else width - 1)
            uvs.data[loop_index].uv = (1 if at_seam and column == 0 else u, row / (len(rings) - 1))
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    data.materials.append(material)
    for poly in data.polygons:
        poly.use_smooth = True
    if thickness:
        solid = obj.modifiers.new("Cloth edge thickness", "SOLIDIFY")
        solid.thickness = thickness
    return obj


def tube(name, centers, material, sides=18, folds=0.0):
    rings = []
    for index, (xyz, size) in enumerate(centers):
        center = Vector(xyz)
        before = Vector(centers[max(0, index - 1)][0])
        after = Vector(centers[min(len(centers) - 1, index + 1)][0])
        direction = (after - before).normalized()
        cross = direction.cross(Vector((0, 1, 0))).normalized()
        if cross.length < 0.5:
            cross = direction.cross(Vector((1, 0, 0))).normalized()
        second = direction.cross(cross).normalized()
        ring = []
        for k in range(sides):
            angle = 2 * math.pi * k / sides
            radius = size * (1 + folds * math.sin(5 * angle + index * 1.7))
            ring.append(center + radius * (math.cos(angle) * cross + math.sin(angle) * second))
        rings.append(ring)
    return strip(name, rings, material, True)


def oval(name, pos, scale, material, segments=32):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=16, location=pos)
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    obj.data.materials.append(material)
    for polygon in obj.data.polygons:
        polygon.use_smooth = True
    return obj


def welt(name, path, width, material):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.bevel_depth = width
    curve.bevel_resolution = 2
    spline = curve.splines.new("POLY")
    spline.points.add(len(path) - 1)
    for index, xyz in enumerate(path):
        spline.points[index].co = (*xyz, 1)
    obj = bpy.data.objects.new(name, curve)
    bpy.context.collection.objects.link(obj)
    curve.materials.append(material)
    return obj


def make_coat(body, lining, seam, hand, rubber):
    pattern = (
        (0.60, 0.212, 0.137, 0.30),
        (0.66, 0.207, 0.133, 0.27),
        (0.82, 0.195, 0.126, 0.20),
        (1.07, 0.172, 0.117, 0.16),
        (1.28, 0.168, 0.118, 0.13),
        (1.46, 0.158, 0.114, 0.10),
        (1.63, 0.163, 0.126, 0.15),
        (1.79, 0.209, 0.129, 0.18),
        (1.90, 0.232, 0.117, 0.28),
        (1.97, 0.169, 0.098, 0.36),
        (2.01, 0.103, 0.076, 0.42),
    )
    rings = []
    for row, (z, rx, ry, gap) in enumerate(pattern):
        ring = []
        for index in range(52):
            angle = gap + (2 * math.pi - 2 * gap) * index / 51
            fold = 1 + 0.055 * math.sin(9 * angle + 0.70 * row) + 0.024 * math.sin(15 * angle - row)
            center = 0.016 * math.sin(z * 2.4)
            hem = (0.032 * math.sin(angle * 3 - 0.45) + 0.017 * math.cos(angle * 7)) if row < 2 else 0
            ring.append((center + rx * math.sin(angle) * fold, -ry * math.cos(angle) * fold, z + hem))
        rings.append(ring)
    strip("Storm coat outer panels", rings, body, False, 0.006)
    welt("Coat left front binding", [ring[0] for ring in rings], 0.0032, seam)
    welt("Coat right front binding", [ring[-1] for ring in rings], 0.0032, seam)
    welt("Low coat hem", rings[0], 0.0034, seam)
    welt("Coat rear pleat", [ring[27] for ring in rings], 0.0019, seam)
    for side in (-1, 1):
        pocket = [(side * 0.092, -0.116, 1.28), (side * 0.137, -0.101, 1.25), (side * 0.166, -0.082, 1.20)]
        welt(f"Pocket lip {side}", pocket, 0.0031, seam)
        tube(f"Trouser leg {side}", [
            ((side * 0.087, 0.010, 0.20), 0.039),
            ((side * 0.096, 0.015, 0.46), 0.048),
            ((side * 0.092, 0.006, 0.84), 0.060),
        ], lining, folds=0.05)
        oval(f"Rubber boot {side}", (side * 0.092, -0.042, 0.076), (0.052, 0.128, 0.074), rubber)
    oval("Recess behind front seam", (0.0, -0.017, 1.28), (0.102, 0.096, 0.58), lining)
    sleeves = {
        -1: [(0.158, 0.014, 1.898), (0.250, 0.014, 1.777), (0.295, -0.055, 1.505),
             (0.309, -0.098, 1.382), (0.326, -0.133, 1.259), (0.333, -0.153, 1.197)],
        1: [(0.162, 0.008, 1.894), (0.244, 0.036, 1.765), (0.265, 0.001, 1.500),
            (0.249, -0.029, 1.360), (0.226, -0.062, 1.262), (0.218, -0.067, 1.187)],
    }
    for side, positions in sleeves.items():
        points = [(tuple((side * x, y, z)), size)
                  for (x, y, z), size in zip(positions, [0.081, 0.078, 0.065, 0.058, 0.048, 0.045])]
        tube(f"Heavy coat sleeve {side}", points, body, sides=28, folds=0.083)
        wrist = Vector(points[-1][0])
        oval(f"Sleeve cuff {side}", wrist, (0.048, 0.046, 0.023), seam)
        # A long, relaxed hand with separately shaped fingers. The left stays mostly behind the hem.
        center = wrist + Vector((side * 0.009, -0.006, -0.053))
        oval(f"Palm {side}", center, (0.031, 0.016, 0.047), hand)
        for finger, length in enumerate((0.053, 0.072, 0.076, 0.060)):
            base = center + Vector(((finger - 1.5) * 0.015, -0.001, -0.024))
            bend = Vector((side * 0.006, -0.006, -length * 0.62))
            tip = base + Vector((side * 0.006, -0.016, -length))
            tube(f"Finger {side} {finger + 1}", [(base, 0.008), (base + bend, 0.0066), (tip, 0.0056)],
                 hand, sides=10)
            oval(f"Fingertip {side} {finger + 1}", tip, (0.0056, 0.0056, 0.008), hand, segments=12)
        thumb = center + Vector((-side * 0.022, -0.008, -0.012))
        tube(f"Thumb {side}", [(thumb, 0.011), (thumb + Vector((-side * 0.020, -0.007, -0.025)), 0.008),
                                (thumb + Vector((-side * 0.025, -0.016, -0.045)), 0.006)], hand, sides=12)


def make_hood(body, lining, seam):
    rings = []
    for row, (y, rx, rz, zc) in enumerate((
        (-0.143, 0.077, 0.125, 2.105),
        (-0.118, 0.092, 0.141, 2.121),
        (-0.061, 0.118, 0.154, 2.135),
        (0.014, 0.118, 0.147, 2.142),
        (0.080, 0.096, 0.117, 2.126),
        (0.120, 0.050, 0.071, 2.102),
        (0.142, 0.006, 0.013, 2.080),
    )):
        points = []
        for index in range(40):
            angle = 2 * math.pi * (1 - index / 40)
            ripple = 1 + 0.047 * math.sin(3 * angle + row * 0.80)
            points.append((0.021 + rx * math.sin(angle) * ripple, y, zc + rz * math.cos(angle) * ripple))
        rings.append(points)
    strip("Storm hood shell", rings, body, True, 0.005)
    welt("Folded hood opening", rings[0] + [rings[0][0]], 0.0040, seam)
    oval("Deep shadow inside the hood", (0.022, -0.064, 2.099), (0.083, 0.034, 0.117), lining)


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def area(name, origin, color, strength, size):
    source = bpy.data.lights.new(name, "AREA")
    source.energy = strength
    source.color = color
    source.size = size
    obj = bpy.data.objects.new(name, source)
    bpy.context.collection.objects.link(obj)
    obj.location = origin
    aim(obj, (0, 0, 1.35))


def main():
    EXPORT.mkdir(parents=True, exist_ok=True)
    PROOF.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    body = surface("Tenant_WetCoat", (0.021, 0.029, 0.030), 0.41, cloth=True)
    lining = surface("Tenant_DeepLining", (0.007, 0.008, 0.011), 0.89)
    seam = surface("Tenant_Seam", (0.030, 0.036, 0.037), 0.56)
    hand = surface("Tenant_Hand", (0.17, 0.170, 0.151), 0.65)
    rubber = surface("Tenant_Boot", (0.014, 0.018, 0.019), 0.47)
    make_coat(body, lining, seam, hand, rubber)
    make_hood(body, lining, seam)

    bpy.ops.wm.save_as_mainfile(filepath=str(EXPORT / "Tenant_WetCoat.blend"))
    bpy.ops.object.select_all(action="DESELECT")
    for obj in tuple(scene.objects):
        if obj.type != "CURVE":
            continue
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.convert(target="MESH")
        bpy.ops.object.select_all(action="DESELECT")
    bpy.ops.object.select_by_type(type="MESH")
    bpy.ops.export_scene.fbx(
        filepath=str(EXPORT / "SM_Tenant_WetCoat.fbx"), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        apply_unit_scale=True, use_mesh_modifiers=True,
    )

    wall = surface("Proof concrete", (0.028, 0.043, 0.057), 0.82)
    for name, pos, scale in (
        ("Floor", (0, 0, -0.10), (6, 6, 0.1)),
        ("Back wall", (0, 1.5, 1.5), (3, 0.11, 1.6)),
        ("Near doorway", (-0.53, -0.76, 1.36), (0.32, 0.19, 1.6)),
    ):
        bpy.ops.mesh.primitive_cube_add(size=2, location=pos)
        obj = bpy.context.object
        obj.name = name
        obj.scale = scale
        obj.data.materials.append(wall)
    area("Pale landing spill", (0.76, 0.55, 2.57), (0.59, 0.76, 1.0), 180, 0.55)
    area("Dim doorway light", (-0.59, -1.50, 1.85), (0.72, 0.83, 1.0), 18, 1.2)
    bpy.ops.object.camera_add(location=(-0.34, -3.27, 1.65))
    scene.camera = bpy.context.object
    scene.camera.data.lens = 58
    aim(scene.camera, (0.009, 0.0, 1.55))
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 900
    scene.render.resolution_y = 1200
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(PROOF / "Tenant_CoatStudy.png")
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main()
