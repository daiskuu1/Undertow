"""Import the CC0 texture masters and connect the four staging architecture materials."""

from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Blender" / "Building" / "Textures"
MATERIALS = "/Game/Environment/Staging"
TEXTURES = f"{MATERIALS}/Textures"
FUNCTIONS = "/Engine/Functions/Engine_MaterialFunctions01/Texturing"
EDIT = unreal.MaterialEditingLibrary
SURFACES = (
    ("Plaster", "PaintedConcrete", 200, (0.54, 0.66, 0.67), 0.90),
    ("Terrazzo", "WornTerrazzo", 200, (0.39, 0.52, 0.52), 0.70),
    ("Timber", "ApartmentTimber", 200, (0.66, 0.52, 0.38), 0.87),
    ("Asphalt", "WetAsphalt", 1250, (0.52, 0.59, 0.68), 0.37),
)


def load_texture(surface, channel, source_dir, texture_dir):
    name = f"T_{surface}_{channel}"
    package = f"{texture_dir}/{name}"
    if not unreal.EditorAssetLibrary.does_asset_exist(package):
        source = source_dir / (name + (".png" if channel == "N" else ".jpg"))
        if not source.is_file():
            raise FileNotFoundError(source)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("destination_path", texture_dir)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(package)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError(f"Texture import failed: {package}")
    if channel != "D":
        texture.set_editor_property("srgb", False)
        compression = (
            unreal.TextureCompressionSettings.TC_NORMALMAP
            if channel == "N" else unreal.TextureCompressionSettings.TC_MASKS
        )
        texture.set_editor_property("compression_settings", compression)
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
    return texture


def expression(mat, cls, x, y):
    node = EDIT.create_material_expression(mat, cls, x, y)
    if not node:
        raise RuntimeError(f"Cannot create {cls} in {mat.get_name()}")
    return node


def connect(source, output, destination, input_name):
    if not EDIT.connect_material_expressions(source, output, destination, input_name):
        raise RuntimeError(f"Cannot connect {output} to {input_name}")


def align(mat, texture, normal, size, y):
    name = "WorldAlignedNormal" if normal else "WorldAlignedTexture"
    function = unreal.load_asset(f"{FUNCTIONS}/{name}")
    if not function:
        raise RuntimeError(f"Missing material function {name}")
    function_node = expression(mat, unreal.MaterialExpressionMaterialFunctionCall, -600, y)
    function_node.set_material_function(function)
    object_node = expression(mat, unreal.MaterialExpressionTextureObject, -980, y)
    object_node.set_editor_property("texture", texture)
    sampler = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else (
        unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if texture.get_editor_property("srgb")
        else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    )
    object_node.set_editor_property("sampler_type", sampler)
    connect(object_node, "", function_node, "TextureObject")
    connect(size, "", function_node, "TextureSize")
    return function_node


def build_surface(surface, material_name, scale, tint, roughness_scale, *,
                  source_dir=SOURCE, material_dir=MATERIALS, texture_dir=TEXTURES):
    mat = unreal.load_asset(f"{material_dir}/M_{material_name}")
    if not isinstance(mat, unreal.Material):
        raise RuntimeError(f"Create the staging map first to obtain M_{material_name}")
    EDIT.delete_all_material_expressions(mat)
    size = expression(mat, unreal.MaterialExpressionConstant3Vector, -980, -200)
    size.set_editor_property("constant", unreal.LinearColor(scale, scale, scale, 1))
    albedo = align(mat, load_texture(surface, "D", source_dir, texture_dir), False, size, 0)
    normal = align(mat, load_texture(surface, "N", source_dir, texture_dir), True, size, 400)
    rough = align(mat, load_texture(surface, "R", source_dir, texture_dir), False, size, 800)
    color = expression(mat, unreal.MaterialExpressionConstant3Vector, -600, -200)
    color.set_editor_property("constant", unreal.LinearColor(*tint, 1))
    tinted = expression(mat, unreal.MaterialExpressionMultiply, -280, 0)
    connect(albedo, "XYZ Texture", tinted, "A")
    connect(color, "", tinted, "B")
    rough_mask = expression(mat, unreal.MaterialExpressionComponentMask, -350, 800)
    rough_mask.set_editor_property("r", True)
    connect(rough, "XYZ Texture", rough_mask, "")
    rough_scaled = expression(mat, unreal.MaterialExpressionMultiply, -170, 800)
    rough_scaled.set_editor_property("const_b", roughness_scale)
    connect(rough_mask, "", rough_scaled, "A")
    for node, output, plug in (
        (tinted, "", unreal.MaterialProperty.MP_BASE_COLOR),
        (normal, "XYZ Texture", unreal.MaterialProperty.MP_NORMAL),
        (rough_scaled, "", unreal.MaterialProperty.MP_ROUGHNESS),
    ):
        if not EDIT.connect_material_property(node, output, plug):
            raise RuntimeError(f"Failed to connect {plug} in {mat.get_name()}")
    EDIT.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"UNDERTOW_SURFACE_READY {mat.get_path_name()}")
    return mat


if __name__ == "__main__":
    for surface in SURFACES:
        build_surface(*surface)
