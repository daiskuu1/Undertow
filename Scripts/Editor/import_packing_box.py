"""Import the scanned packing box by Rahul Chaudhary (Poly Haven, CC0)."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_panel_van import load_mesh
from apply_staging_surfaces import expression


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Blender" / "Props" / "PackingBox"
DESTINATION = "/Game/Environment/Props/PackingBox"
EDIT = unreal.MaterialEditingLibrary


def sample(material, name, y, compression, sampler, srgb, flip_green=False):
    package = f"{DESTINATION}/{name}"
    image = unreal.load_asset(package)
    if not image:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(SOURCE / (name + ".jpg")))
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        image = unreal.load_asset(package)
    if not image:
        raise RuntimeError(f"Could not import {name}")
    image.set_editor_property("compression_settings", compression)
    image.set_editor_property("srgb", srgb)
    if flip_green:
        image.set_editor_property("flip_green_channel", True)
    unreal.EditorAssetLibrary.save_loaded_asset(image)
    node = expression(material, unreal.MaterialExpressionTextureSample, -480, y)
    node.set_editor_property("texture", image)
    node.set_editor_property("sampler_type", sampler)
    return node


def main():
    mesh = load_mesh("SM_PackingBox", SOURCE, DESTINATION)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError("Could not import packing box mesh")
    paper = unreal.load_asset(f"{DESTINATION}/M_PackingBox")
    if not paper:
        paper = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_PackingBox", DESTINATION, unreal.Material, unreal.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(paper)
    compression = unreal.TextureCompressionSettings
    sampler = unreal.MaterialSamplerType
    diffuse = sample(paper, "T_Box_D", -210, compression.TC_DEFAULT, sampler.SAMPLERTYPE_COLOR, True)
    normal = sample(paper, "T_Box_N", 0, compression.TC_NORMALMAP, sampler.SAMPLERTYPE_NORMAL, False, True)
    packed = sample(paper, "T_Box_ARM", 210, compression.TC_MASKS, sampler.SAMPLERTYPE_MASKS, False)
    EDIT.connect_material_property(diffuse, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    EDIT.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    EDIT.connect_material_property(packed, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    EDIT.connect_material_property(packed, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    EDIT.connect_material_property(packed, "B", unreal.MaterialProperty.MP_METALLIC)
    EDIT.recompile_material(paper)
    unreal.EditorAssetLibrary.save_loaded_asset(paper)
    for i, _ in enumerate(mesh.get_editor_property("static_materials")):
        mesh.set_material(i, paper)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    unreal.log(f"UNDERTOW_PACKING_BOX {mesh.get_bounding_box()}")


if __name__ == "__main__":
    main()
