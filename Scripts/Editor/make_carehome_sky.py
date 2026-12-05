"""Unlit night sky backdrop: dark zenith, pale horizon band. Headless."""
import unreal
MEL, eal = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
p = "/Game/CareHome/Materials/M_CH_NightSky"
if eal.does_asset_exist(p): eal.delete_asset(p)
m = tools.create_asset("M_CH_NightSky", "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
wp = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 0)
mask = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -700, 0)
mask.set_editor_property("r", False); mask.set_editor_property("g", False); mask.set_editor_property("b", True)
MEL.connect_material_expressions(wp, "", mask, "")
div = MEL.create_material_expression(m, unreal.MaterialExpressionDivide, -550, 0)
d = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -700, 120); d.set_editor_property("r", 9000.0)
MEL.connect_material_expressions(mask, "", div, "A"); MEL.connect_material_expressions(d, "", div, "B")
sat = MEL.create_material_expression(m, unreal.MaterialExpressionSaturate, -400, 0)
MEL.connect_material_expressions(div, "", sat, "")
lo = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, -200); lo.set_editor_property("constant", unreal.LinearColor(0.035, 0.045, 0.07, 1))
hi = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 200); hi.set_editor_property("constant", unreal.LinearColor(0.012, 0.016, 0.03, 1))
lerp = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -200, 0)
MEL.connect_material_expressions(lo, "", lerp, "A"); MEL.connect_material_expressions(hi, "", lerp, "B"); MEL.connect_material_expressions(sat, "", lerp, "Alpha")
MEL.connect_material_property(lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(m); eal.save_asset(p)
print("CH_SKY_MAT saved")
