"""Unlit pale moon material. Headless."""
import unreal
MEL, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
p = "/Game/CareHome/Materials/M_CH_Moon"
if eal.does_asset_exist(p): eal.delete_asset(p)
m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_CH_Moon", "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
c.set_editor_property("constant", unreal.LinearColor(0.85, 0.9, 1.0, 1))
MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(m); eal.save_asset(p); print("CH_MOON_MAT saved")
