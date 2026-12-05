"""Build the daylight materials used only after the final blackout."""

import unreal

EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
DESTINATION = "/Game/CareHome/Morning"

DAWN = """
float height = smoothstep(-160.0, 4200.0, P.z);
float3 horizon = float3(0.61, 0.41, 0.30);
float3 zenith = float3(0.20, 0.37, 0.54);
float3 sky = lerp(horizon, zenith, height);
float2 fromSun = float2(P.x - 1490.0, (P.z - 245.0) * 1.12);
float haze = exp(-dot(fromSun, fromSun) / 3150000.0);
sky += haze * float3(0.29, 0.20, 0.10) * (1.0 - height * 0.52);
float qx = P.x * 0.00052;
float qz = P.z * 0.0017;
float contour = sin(qx * 1.25 + qz * 6.8 + sin(qx * 0.77) * 1.26);
float lace = sin(qx * 2.4 - qz * 10.1) * 0.35 + sin(qx * 5.3 + qz * 14.8) * 0.17;
float wisps = smoothstep(0.90, 1.36, contour + lace) * smoothstep(110.0, 480.0, P.z)
    * (1.0 - smoothstep(1470.0, 3150.0, P.z));
sky = lerp(sky, float3(0.78, 0.65, 0.56), wisps * 0.18);
float disc = 1.0 - smoothstep(39.0, 50.0, length(fromSun));
return sky + disc * float3(1.38, 0.88, 0.48);
"""

SEA = """
float depth = smoothstep(500.0, 8100.0, P.y);
float3 sea = lerp(float3(0.066, 0.15, 0.19), float3(0.24, 0.29, 0.32), depth);
float warp = sin(P.x * 0.0024 + T * 0.15) * 37.0 + sin(P.x * 0.0105 - T * 0.28) * 9.0;
float wave = sin((P.y + warp) * 0.081 + T * 0.44);
float small = sin(P.y * 0.172 + P.x * 0.020 - T * 0.65) * 0.30;
float ripples = smoothstep(0.64, 1.19, wave + small);
float path = exp(-pow(abs(P.x - 1490.0) / lerp(920.0, 235.0, depth), 1.6));
sea += float3(0.28, 0.20, 0.13) * path * ripples * (0.25 + 0.75 * depth);
sea += ripples * float3(0.016, 0.024, 0.031) * (1.0 - depth);
return sea;
"""


def create_material(name, code, moving=False):
    path = f"{DESTINATION}/{name}"
    material = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else None
    if material is None:
        material = TOOLS.create_asset(name, DESTINATION, unreal.Material, unreal.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    position = EDIT.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -600, 0)
    expression = EDIT.create_material_expression(material, unreal.MaterialExpressionCustom, -340, 0)
    expression.set_editor_property("description", "Distant shore at 06:15")
    expression.set_editor_property("code", code)
    expression.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    world_input = unreal.CustomInput()
    world_input.set_editor_property("input_name", "P")
    inputs = [world_input]
    if moving:
        time_input = unreal.CustomInput()
        time_input.set_editor_property("input_name", "T")
        inputs.append(time_input)
    expression.set_editor_property("inputs", inputs)
    EDIT.connect_material_expressions(position, "", expression, "P")
    if moving:
        clock = EDIT.create_material_expression(material, unreal.MaterialExpressionTime, -590, 150)
        EDIT.connect_material_expressions(clock, "", expression, "T")
    EDIT.connect_material_property(expression, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material, False)
    unreal.log(f"CARE_MORNING_READY {material.get_path_name()}")


create_material("M_CareDawnSky", DAWN)
create_material("M_CareDawnSea", SEA, moving=True)
