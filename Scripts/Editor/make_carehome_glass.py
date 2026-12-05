"""Thin translucent window glass for the care home. Headless."""
import unreal
MEL, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
p = "/Game/CareHome/Materials/M_CH_Glass"
if eal.does_asset_exist(p): eal.delete_asset(p)
m = tools.create_asset("M_CH_Glass", "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
def const(v, x, y):
    n = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, x, y); n.set_editor_property("r", v); return n
col = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, -100)
col.set_editor_property("constant", unreal.LinearColor(0.55, 0.62, 0.7, 1))
MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(const(0.05, -400, 50), "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(const(0.9, -400, 150), "", unreal.MaterialProperty.MP_SPECULAR)
MEL.connect_material_property(const(0.2, -400, 250), "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(m); eal.save_asset(p)
print("CH_GLASS_MAT saved")
