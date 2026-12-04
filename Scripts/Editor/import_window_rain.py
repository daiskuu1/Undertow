"""Import the window material. Assign it to the glass panes in 3B and 4B."""

from pathlib import Path

import unreal


DESTINATION = "/Game/Environment/Staging"
TEXTURE_NAME = "T_WindowRain"
MATERIAL_NAME = "M_WindowRain"
SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Building" / "Textures" / f"{TEXTURE_NAME}.png"
EDIT = unreal.MaterialEditingLibrary


def expression(mat, cls, x, y):
    return EDIT.create_material_expression(mat, cls, x, y)


def connect(source, output, destination, input_name):
    if not EDIT.connect_material_expressions(source, output, destination, input_name):
        raise RuntimeError(f"Unable to connect {output} to {input_name}")


def set_property(node, output, property_name):
    if not EDIT.connect_material_property(node, output, property_name):
        raise RuntimeError(f"Unable to set {property_name}")


def load_mask():
    package = f"{DESTINATION}/Textures/{TEXTURE_NAME}"
    if not unreal.EditorAssetLibrary.does_asset_exist(package):
        if not SOURCE.is_file():
            raise FileNotFoundError(SOURCE)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(SOURCE))
        task.set_editor_property("destination_path", f"{DESTINATION}/Textures")
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(package)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError("Rain mask was not imported")
    texture.set_editor_property("srgb", False)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)
    return texture


def main():
    material = unreal.load_asset(f"{DESTINATION}/{MATERIAL_NAME}")
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            MATERIAL_NAME, DESTINATION, unreal.Material, unreal.MaterialFactoryNew()
        )
    EDIT.delete_all_material_expressions(material)
    base = expression(material, unreal.MaterialExpressionConstant3Vector, -680, -180)
    base.set_editor_property("constant", unreal.LinearColor(0.008, 0.013, 0.017, 1.0))
    set_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    panner = expression(material, unreal.MaterialExpressionPanner, -1040, 120)
    panner.set_editor_property("speed_y", -0.082)
    sample = expression(material, unreal.MaterialExpressionTextureSample, -800, 140)
    sample.set_editor_property("texture", load_mask())
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    connect(panner, "", sample, "UVs")

    rough = expression(material, unreal.MaterialExpressionLinearInterpolate, -410, 140)
    rough.set_editor_property("const_a", 0.27)
    rough.set_editor_property("const_b", 0.065)
    connect(sample, "R", rough, "Alpha")
    set_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    glow = expression(material, unreal.MaterialExpressionConstant3Vector, -800, 470)
    glow.set_editor_property("constant", unreal.LinearColor(0.032, 0.053, 0.076, 1.0))
    color = expression(material, unreal.MaterialExpressionMultiply, -410, 395)
    connect(glow, "", color, "A")
    connect(sample, "R", color, "B")
    set_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    unreal.log(f"UNDERTOW_WINDOW_READY {material.get_path_name()}")


main()
