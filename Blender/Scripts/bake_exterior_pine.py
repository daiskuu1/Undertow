"""Bake the lower-detail background conifer from the title scene pine."""

from pathlib import Path
import bpy


ROOT = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "TitleSet"


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT / "SM_TitlePine.fbx"))
    pine, = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    pine.name = "SM_ExteriorPine"
    bpy.context.view_layer.objects.active = pine
    modifier = pine.modifiers.new("Background needle detail", "DECIMATE")
    modifier.ratio = .18
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    bpy.ops.export_scene.fbx(filepath=str(ROOT / "SM_ExteriorPine.fbx"), use_selection=True,
                             apply_unit_scale=True, mesh_smooth_type="FACE")
    print(f"UNDERTOW_BACKGROUND_PINE {len(pine.data.polygons)} faces")


if __name__ == "__main__":
    main()
