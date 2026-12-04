"""Rig and keyframe the Tenant's coat, boots and sleeves for the game."""

import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_tenant import EXPORT, make_coat, make_hood, oval, surface, welt


def build_shape():
    coat = surface("Tenant_WetCloth", (.085, .069, .055), .55, cloth=True)
    lining = surface("Tenant_Lining", (.020, .021, .024), .89)
    seam = surface("Tenant_Seam", (.032, .027, .023), .65)
    hand = surface("Tenant_Hand", (.33, .29, .26), .52)
    boot = surface("Tenant_Boot", (.014, .018, .019), .47)
    make_coat(coat, lining, seam, hand, boot)
    make_hood(coat, lining, seam)
    for side in (-1, 1):
        collar = [(side * .097, -.055, 2.009), (side * .149, -.102, 1.950),
                  (side * .195, -.091, 1.881), (side * .221, -.054, 1.838)]
        welt(f"Storm collar binding {side}", collar, .009, seam)
        welt(f"Storm collar fold {side}", collar[:-1], .016, coat)
        calf = [(side * .092, -.093, .163), (side * .093, -.095, .141)]
        welt(f"Rubber boot welt {side}", calf, .006, boot)
        oval(f"Rubber boot outsole {side}", (side * .091, -.048, .017), (.055, .125, .015), boot)
        for z in (1.39, 1.52, 1.65):
            oval(f"Storm coat snap {side}", (side * .063, -.111, z), (.012, .008, .012), seam, 16)
    for obj in tuple(bpy.context.scene.objects):
        if obj.type == "CURVE":
            bpy.ops.object.select_all(action="DESELECT")
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            bpy.ops.object.convert(target="MESH")


def skeleton():
    data = bpy.data.armatures.new("TenantBones")
    rig = bpy.data.objects.new("Armature", data)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")

    def add(name, head, tail, parent=None):
        bone = data.edit_bones.new(name)
        bone.head, bone.tail = head, tail
        if parent:
            bone.parent = data.edit_bones[parent]
        return bone

    add("root", (0, 0, 0), (0, 0, .22))
    add("hips", (0, 0, .915), (0, 0, 1.22), "root")
    add("spine", (0, 0, 1.22), (0, 0, 1.92), "hips")
    add("hood", (0, -.014, 1.935), (0, -.04, 2.244), "spine")
    for side, suffix in ((-1, "l"), (1, "r")):
        add("thigh_" + suffix, (side * .092, 0, .87), (side * .096, -.025, .48), "hips")
        add("shin_" + suffix, (side * .096, -.025, .48), (side * .090, .018, .148), "thigh_" + suffix)
        add("boot_" + suffix, (side * .090, .018, .148), (side * .092, -.151, .058), "shin_" + suffix)
        add("arm_" + suffix, (side * .18, .008, 1.898), (side * .277, -.038, 1.53), "spine")
        add("cuff_" + suffix, (side * .277, -.038, 1.53), (side * .287, -.095, 1.18), "arm_" + suffix)
    bpy.ops.object.mode_set(mode="OBJECT")
    return rig


def weight(obj, rig):
    name = obj.name.lower()
    deform = obj.modifiers.new("Tenant skin", "ARMATURE")
    deform.object = rig
    obj.parent = rig
    groups = {}

    def blend(a, b, t):
        t = min(1.0, max(0.0, t))
        return [(a, 1 - t), (b, t)]

    for vertex in obj.data.vertices:
        world = obj.matrix_world @ vertex.co
        x, _, z = world
        side = "l" if x < 0 else "r"
        if name.startswith("rubber boot"):
            weights = [("boot_" + side, 1.0)]
        elif name.startswith("trouser"):
            weights = (blend("boot_" + side, "shin_" + side, (z - .17) / .16) if z < .36
                       else blend("shin_" + side, "thigh_" + side, (z - .37) / .24))
        elif name.startswith(("heavy coat sleeve", "palm", "sleeve cuff", "finger", "thumb")):
            weights = blend("cuff_" + side, "arm_" + side, (z - 1.43) / .21)
        elif name.startswith(("storm hood", "folded hood", "deep shadow")):
            weights = [("hood", 1.0)]
        else:
            weights = blend("hips", "spine", (z - .93) / .50)
        for group, amount in weights:
            if amount <= 0.0001:
                continue
            if group not in groups:
                groups[group] = obj.vertex_groups.new(name=group)
            groups[group].add([vertex.index], amount, "REPLACE")


def animate(rig):
    scene = bpy.context.scene
    scene.render.fps = 30
    scene.frame_start = 1
    scene.frame_end = 41
    for frame in (1, 6, 11, 16, 21, 26, 31, 36, 41):
        phase = (frame - 1) * math.tau / 40
        hips = rig.pose.bones["hips"]
        hips.location = (.027 * math.cos(phase), .014 * math.cos(2 * phase), 0)
        hips.keyframe_insert("location", frame=frame, group=hips.name)
        motions = {
            "spine": (-.055 + .031 * math.cos(phase), -.040 * math.sin(phase), .036 * math.cos(phase)),
            "hood": (-.027 * math.cos(2 * phase), .032 * math.sin(phase), -.022 * math.cos(phase)),
        }
        for suffix, sign in (("l", -1), ("r", 1)):
            swing = math.sin(phase) * sign
            down = max(0, -swing)
            motions["thigh_" + suffix] = (.39 * swing - .035, .031 * sign, 0)
            motions["shin_" + suffix] = (-.08 - .49 * down, 0, 0)
            motions["boot_" + suffix] = (-.28 * swing + .22 * down, 0, 0)
            motions["arm_" + suffix] = (-.17 * swing, -.020 * sign, .04 * sign)
            motions["cuff_" + suffix] = (-.08 - .065 * down, 0, .024 * sign)
        for name, value in motions.items():
            joint = rig.pose.bones[name]
            joint.rotation_mode = "XYZ"
            joint.rotation_euler = value
            joint.keyframe_insert("rotation_euler", frame=frame, group=name)
    rig.animation_data.action.name = "TenantWalk"
    scene.frame_set(1)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    build_shape()
    rig = skeleton()
    for obj in bpy.context.scene.objects:
        if obj.type == "MESH":
            weight(obj, rig)
    animate(rig)
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(EXPORT / "Tenant_Rig.blend"))
    bpy.ops.export_scene.fbx(filepath=str(EXPORT / "SK_Tenant_Rig.fbx"), use_selection=True,
                             object_types={"ARMATURE", "MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_unit_scale=True, use_mesh_modifiers=True,
                             add_leaf_bones=False, bake_anim=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
                             bake_anim_step=1.0, bake_anim_simplify_factor=0)
    print("UNDERTOW_TENANT_RIG_READY")


if __name__ == "__main__":
    main()
