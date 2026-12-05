"""First-person right hand gripping a flashlight, built from an MPFB2 (MakeHuman, CC0) human.

Run: blender -b --python make_view_hand.py
Outputs Blender/Props/ViewHand/ViewHand.fbx and ViewHand_preview.png
"""
import math
from pathlib import Path

import bpy
from mathutils import Vector
from bl_ext.blender_org.mpfb.services.humanservice import HumanService

OUT = Path(__file__).resolve().parents[1] / "Props" / "ViewHand"
OUT.mkdir(parents=True, exist_ok=True)

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)

body = HumanService.create_human()
rig = HumanService.add_builtin_rig(body, "default")

# ---- Pose: fingers wrapped around a ~4 cm handle, thumb over the top ----
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="POSE")
pb = rig.pose.bones
curl = {1: 75, 2: 85, 3: 60}            # per-segment bend (degrees)
for f in (2, 3, 4, 5):
    spread = (f - 3.5) * 3.0
    for seg in (1, 2, 3):
        b = pb.get(f"finger{f}-{seg}.R")
        if b:
            b.rotation_mode = "XYZ"
            b.rotation_euler = (math.radians(curl[seg] + (f - 2) * 3), 0, math.radians(spread if seg == 1 else 0))
for seg, ang in ((1, (20, 0, -25)), (2, (25, 0, 0)), (3, (30, 0, 0))):
    b = pb.get(f"finger1-{seg}.R")
    if b:
        b.rotation_mode = "XYZ"
        b.rotation_euler = tuple(math.radians(a) for a in ang)
w = pb.get("wrist.R")
if w:
    w.rotation_mode = "XYZ"
    w.rotation_euler = (0, math.radians(-8), math.radians(6))
bpy.ops.object.mode_set(mode="OBJECT")

# Grip axis from posed knuckles: pinky -> index; centre between knuckles and curled tips.
M = rig.matrix_world
k2 = M @ pb["finger2-1.R"].head; k5 = M @ pb["finger5-1.R"].head
tips = [M @ pb[f"finger{f}-3.R"].tail for f in (2, 3, 4, 5)]
tip_mid = sum(tips, Vector()) / 4
GRIP_AXIS = (k2 - k5).normalized()
mids = [M @ pb[f"finger{f}-2.R"].head for f in (2, 3, 4, 5)]
GRIP_CENTRE = sum(mids, Vector()) / 4 + (tip_mid - (k2 + k5) / 2) * 0.15
# Bake the pose into the mesh.
bpy.context.view_layer.objects.active = body
body.select_set(True)
if body.data.shape_keys:
    bpy.ops.object.shape_key_remove(all=True, apply_mix=True)
for m in list(body.modifiers):
    if m.type == "ARMATURE":
        bpy.ops.object.modifier_apply(modifier=m.name)

# ---- Keep only forearm + hand ----
keep = {"lowerarm02.R", "wrist.R"} | {f"finger{f}-{s}.R" for f in range(1, 6) for s in (1, 2, 3)} \
     | {f"metacarpal{i}.R" for i in range(1, 5)} | {"lowerarm01.R"}
idx = {g.index for g in body.vertex_groups if g.name in keep}
helper = body.vertex_groups.get("HelperGeometry")
joints = body.vertex_groups.get("JointCubes")
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="DESELECT")
bpy.ops.object.mode_set(mode="OBJECT")
for v in body.data.vertices:
    wsum = sum(g.weight for g in v.groups if g.group in idx)
    is_helper = helper and any(g.group == helper.index and g.weight > 0.5 for g in v.groups)
    is_joint = joints and any(g.group == joints.index and g.weight > 0.0 for g in v.groups)
    v.select = wsum < 0.35 or bool(is_helper) or bool(is_joint)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.delete(type="VERT")
bpy.ops.object.mode_set(mode="OBJECT")
for m in list(body.modifiers):
    body.modifiers.remove(m)
bpy.data.objects.remove(rig, do_unlink=True)
body.name = "ViewHand_Skin"
# Drop every loose island except the largest (stray marker cubes, eyelash/teeth scraps).
import bmesh
bm = bmesh.new(); bm.from_mesh(body.data); bm.verts.ensure_lookup_table()
seen, islands = set(), []
for v in bm.verts:
    if v.index in seen: continue
    stack, isl = [v], []
    seen.add(v.index)
    while stack:
        x = stack.pop(); isl.append(x)
        for e in x.link_edges:
            o = e.other_vert(x)
            if o.index not in seen: seen.add(o.index); stack.append(o)
    islands.append(isl)
islands.sort(key=len, reverse=True)
drop = [v for isl in islands[1:] for v in isl]
print("HAND islands", len(islands), "dropped verts", len(drop))
bmesh.ops.delete(bm, geom=drop, context="VERTS")
bm.to_mesh(body.data); bm.free()

sub = body.modifiers.new("Smooth", "SUBSURF")
sub.levels = sub.render_levels = 1
bpy.ops.object.modifier_apply(modifier=sub.name)
bpy.ops.object.shade_smooth()

# ---- Orient: grip centre at origin, fingers' handle axis along +X ----
rot = GRIP_AXIS.rotation_difference(Vector((1, 0, 0)))
for v in body.data.vertices:
    v.co = rot @ (v.co - GRIP_CENTRE)

# ---- Flashlight (proper bevelled cylinders, not boxes) ----
def cyl(name, r, depth, x, mat, verts=48):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=depth, location=(x, 0, 0), rotation=(0, math.radians(90), 0))
    o = bpy.context.active_object
    o.name = name
    bev = o.modifiers.new("Bevel", "BEVEL"); bev.width = 0.0012; bev.segments = 3
    bpy.ops.object.modifier_apply(modifier="Bevel")
    bpy.ops.object.shade_smooth()
    o.data.materials.append(mat)
    return o

def material(name, base, rough, metal=0.0, sss=0.0, emit=None):
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*base, 1)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if sss:
        p.inputs["Subsurface Weight"].default_value = sss
        p.inputs["Subsurface Radius"].default_value = (1.0, 0.35, 0.2)
    if emit:
        p.inputs["Emission Color"].default_value = (*emit, 1)
        p.inputs["Emission Strength"].default_value = 6.0
    return m

skin = material("M_ViewHand_Skin", (0.62, 0.47, 0.40), 0.48, sss=0.25)   # pale, slightly cold
nt = skin.node_tree; P = nt.nodes["Principled BSDF"]
noise = nt.nodes.new("ShaderNodeTexNoise"); noise.inputs["Scale"].default_value = 60.0
ramp = nt.nodes.new("ShaderNodeValToRGB")
ramp.color_ramp.elements[0].color = (0.56, 0.36, 0.31, 1)   # redder blotches / knuckles
ramp.color_ramp.elements[1].color = (0.68, 0.53, 0.46, 1)   # pale base
nt.links.new(noise.outputs["Fac"], ramp.inputs["Fac"]); nt.links.new(ramp.outputs["Color"], P.inputs["Base Color"])
pores = nt.nodes.new("ShaderNodeTexNoise"); pores.inputs["Scale"].default_value = 900.0
bump = nt.nodes.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.25
nt.links.new(pores.outputs["Fac"], bump.inputs["Height"]); nt.links.new(bump.outputs["Normal"], P.inputs["Normal"])
cloth = material("M_ViewHand_Sleeve", (0.06, 0.07, 0.08), 0.9)
steel = material("M_ViewHand_Torch", (0.05, 0.055, 0.06), 0.35, metal=0.9)
rubber = material("M_ViewHand_Grip", (0.015, 0.015, 0.017), 0.85)
lens = material("M_ViewHand_Lens", (0.9, 0.85, 0.7), 0.05, emit=(1.0, 0.92, 0.78))
body.data.materials.append(skin)

parts = [cyl("Torch_Grip", 0.019, 0.095, 0.0, rubber),
         cyl("Torch_Body", 0.018, 0.07, 0.082, steel),
         cyl("Torch_Head", 0.026, 0.035, 0.132, steel),
         cyl("Torch_Lens", 0.022, 0.003, 0.151, lens),
         cyl("Torch_Tail", 0.0195, 0.012, -0.053, steel)]
for i in range(6):
    parts.append(cyl(f"Torch_Knurl{i}", 0.0193, 0.003, -0.035 + i * 0.012, steel, 32))

# ---- Export ----
for o in bpy.data.objects:
    o.select_set(o.type == "MESH")
bpy.ops.export_scene.fbx(filepath=str(OUT / "ViewHand.fbx"), use_selection=True,
                         apply_unit_scale=True, global_scale=100.0, mesh_smooth_type="FACE",
                         axis_forward="X", axis_up="Z")
print("HAND verts", len(body.data.vertices), "exported", OUT / "ViewHand.fbx")

# ---- Preview render ----
bpy.ops.object.light_add(type="AREA", location=(0.25, -0.3, 0.35)); bpy.context.active_object.data.energy = 8
bpy.ops.object.light_add(type="AREA", location=(-0.3, 0.2, 0.1)); bpy.context.active_object.data.energy = 3
bpy.ops.object.camera_add(location=(-0.05, -0.42, 0.16))
cam = bpy.context.active_object
cam.rotation_euler = (Vector((0.03, 0, 0)) - cam.location).to_track_quat("-Z", "Y").to_euler()
sc = bpy.context.scene; sc.camera = cam
sc.render.engine = "BLENDER_EEVEE_NEXT" if "BLENDER_EEVEE_NEXT" in {e.identifier for e in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items} else "BLENDER_EEVEE"
sc.render.resolution_x, sc.render.resolution_y = 1000, 700
sc.world = sc.world or bpy.data.worlds.new("W")
sc.render.filepath = str(OUT / "ViewHand_preview.png")
bpy.ops.render.render(write_still=True)
print("HAND preview", sc.render.filepath)
