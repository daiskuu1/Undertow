"""Model The Tenant silhouette and small 3B/4B props, export FBX, render a proof.

Run: blender -b -P Blender/Scripts/make_tenant_and_props.py
"""
from pathlib import Path
import math
import bpy

ROOT = Path(__file__).resolve().parents[2]
OUT_T = ROOT / "Blender" / "Tenant"
OUT_P = ROOT / "Blender" / "Props" / "Small"
PROOF = ROOT / "Saved" / "Screenshots" / "Art"
for d in (OUT_T, OUT_P, PROOF):
    d.mkdir(parents=True, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)


def mat(name, rgb, rough, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*rgb, 1)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    return m


def finish(obj, m, subd=0, bevel=0.0):
    obj.data.materials.append(m)
    if bevel:
        b = obj.modifiers.new("Bevel", "BEVEL"); b.width = bevel; b.segments = 2
    if subd:
        s = obj.modifiers.new("Subd", "SUBSURF"); s.levels = subd; s.render_levels = subd
    bpy.ops.object.shade_smooth()
    return obj


def export(objs, path):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="FACE",
                             use_mesh_modifiers=True)


# ---------- The Tenant: 215 cm, gaunt, long wet coat, head bowed ----------
coat_m = mat("M_Tenant_WetCoat", (0.018, 0.02, 0.022), 0.18)
skin_m = mat("M_Tenant_Skin", (0.32, 0.30, 0.28), 0.55)
tenant = []

bpy.ops.mesh.primitive_cone_add(vertices=24, radius1=0.42, radius2=0.2, depth=1.55, location=(0, 0, 0.88))
coat = bpy.context.object; coat.name = "Coat"; coat.scale = (1, 0.62, 1)
finish(coat, coat_m, subd=2); tenant.append(coat)

bpy.ops.mesh.primitive_uv_sphere_add(radius=0.25, location=(0, 0, 1.72))
sh = bpy.context.object; sh.name = "Shoulders"; sh.scale = (1.15, 0.6, 0.45)
finish(sh, coat_m, subd=1); tenant.append(sh)

bpy.ops.mesh.primitive_cylinder_add(radius=0.06, depth=0.22, location=(0, 0.03, 1.88), rotation=(0.35, 0, 0))
finish(bpy.context.object, skin_m, subd=1); tenant.append(bpy.context.object)

bpy.ops.mesh.primitive_uv_sphere_add(radius=0.12, location=(0, 0.1, 2.0))
head = bpy.context.object; head.name = "Head"; head.scale = (0.85, 1, 1.15)
finish(head, skin_m, subd=1); tenant.append(head)

for side in (-1, 1):  # long arms hanging inside the sleeves, pale hands past the cuff
    bpy.ops.mesh.primitive_cylinder_add(radius=0.07, depth=0.95, location=(side * 0.33, 0, 1.25), rotation=(0, side * 0.08, 0))
    finish(bpy.context.object, coat_m, subd=1); tenant.append(bpy.context.object)
    bpy.ops.mesh.primitive_cube_add(size=0.1, location=(side * 0.37, 0, 0.68))
    hand = bpy.context.object; hand.scale = (0.45, 0.8, 1.9)
    finish(hand, skin_m, subd=2); tenant.append(hand)

export(tenant, OUT_T / "SM_Tenant.fbx")

# ---------- Small props ----------
ceramic = mat("M_Prop_Ceramic", (0.72, 0.66, 0.55), 0.3)
steel = mat("M_Prop_Steel", (0.45, 0.46, 0.47), 0.3, 1.0)
plastic = mat("M_Prop_Plastic", (0.06, 0.06, 0.065), 0.45)

bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=0.045, depth=0.095, location=(1.2, 0, 0.0475))
mug = bpy.context.object; mug.name = "SM_Mug"
bpy.ops.mesh.primitive_torus_add(major_radius=0.028, minor_radius=0.007, location=(1.25, 0, 0.05), rotation=(math.pi / 2, 0, 0))
bpy.context.object.data.materials.append(ceramic)
finish(mug, ceramic, bevel=0.004)
export([mug, bpy.context.object], OUT_P / "SM_Mug.fbx")

bpy.ops.mesh.primitive_uv_sphere_add(radius=0.1, location=(1.6, 0, 0.1))
kettle = bpy.context.object; kettle.name = "SM_Kettle"; kettle.scale = (1, 1, 0.9)
finish(kettle, steel, subd=1)
bpy.ops.mesh.primitive_cone_add(radius1=0.025, radius2=0.01, depth=0.12, location=(1.71, 0, 0.12), rotation=(0, 1.0, 0))
bpy.context.object.data.materials.append(steel)
export([kettle, bpy.context.object], OUT_P / "SM_Kettle.fbx")

bpy.ops.mesh.primitive_cube_add(size=1, location=(2.0, 0, 0.035))
am = bpy.context.object; am.name = "SM_AnswerMachine"; am.scale = (0.22, 0.16, 0.07)
finish(am, plastic, bevel=0.006)
export([am], OUT_P / "SM_AnswerMachine.fbx")

# ---------- Proof render ----------
scene = bpy.context.scene
scene.render.engine = "BLENDER_EEVEE_NEXT" if "BLENDER_EEVEE_NEXT" in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items.keys() else "BLENDER_EEVEE"
scene.render.resolution_x, scene.render.resolution_y = 1280, 720
bpy.ops.object.camera_add(location=(4.2, -3.2, 1.5), rotation=(math.radians(82), 0, math.radians(52)))
scene.camera = bpy.context.object
bpy.ops.object.light_add(type="AREA", location=(1, -2, 3)); bpy.context.object.data.energy = 400
bpy.ops.object.light_add(type="POINT", location=(-1, 1, 2.2)); bpy.context.object.data.energy = 150
scene.render.filepath = str(PROOF / "Tenant_Props_Blender.png")
bpy.ops.render.render(write_still=True)
print("UNDERTOW_BLENDER_DONE")
