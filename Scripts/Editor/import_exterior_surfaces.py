"""Dress the parking area beyond the playable route and import weathering."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from apply_staging_surfaces import build_surface, expression

ROOT = Path(__file__).resolve().parents[2]
STAGING = "/Game/Environment/Staging"
VAN = "/Game/Environment/Props/PanelVan"
EDIT = unreal.MaterialEditingLibrary


def ensure(name, destination):
    material = unreal.load_asset(f"{destination}/{name}")
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, destination, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError(f"Cannot create {name}")
    return material


def color(material, rgb, channel):
    node = expression(material, unreal.MaterialExpressionConstant3Vector, -420, 10)
    node.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
    EDIT.connect_material_property(node, "", channel)


def number(material, value, channel):
    node = expression(material, unreal.MaterialExpressionConstant, -420, 150)
    node.set_editor_property("r", value)
    EDIT.connect_material_property(node, "", channel)


def save(material):
    EDIT.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def main():
    rain = ensure("M_ExteriorRain", STAGING)
    EDIT.delete_all_material_expressions(rain)
    rain.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    rain.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    rain.set_editor_property("used_with_instanced_static_meshes", True)
    color(rain, (.32, .45, .64), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    number(rain, .36, unreal.MaterialProperty.MP_OPACITY)
    save(rain)

    sky = ensure("M_ExteriorSky", STAGING)
    EDIT.delete_all_material_expressions(sky)
    sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    sky.set_editor_property("two_sided", True)
    color(sky, (.047, .060, .086), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save(sky)

    water = ensure("M_DistantWater", STAGING)
    EDIT.delete_all_material_expressions(water)
    color(water, (.013, .023, .039), unreal.MaterialProperty.MP_BASE_COLOR)
    number(water, .36, unreal.MaterialProperty.MP_ROUGHNESS)
    number(water, .29, unreal.MaterialProperty.MP_METALLIC)
    color(water, (.002, .005, .008), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save(water)

    nosing = ensure("M_StairNosing", STAGING)
    EDIT.delete_all_material_expressions(nosing)
    color(nosing, (.12, .13, .14), unreal.MaterialProperty.MP_BASE_COLOR)
    number(nosing, .77, unreal.MaterialProperty.MP_ROUGHNESS)
    color(nosing, (.006, .007, .008), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save(nosing)

    ensure("M_VanWeathered", VAN)
    build_surface("VanWeathering", "VanWeathered", 245, (.57, .63, .70), .77,
                  source_dir=ROOT / "Blender" / "Props" / "PanelVan" / "Textures",
                  material_dir=VAN, texture_dir=f"{VAN}/Textures")
    unreal.log("UNDERTOW_OUTSIDE_MATERIALS")


if __name__ == "__main__":
    main()
