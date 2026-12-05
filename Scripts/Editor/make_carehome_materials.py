"""Master tiling PBR material + one instance per Poly Haven texture set. Headless."""
import unreal
MEL = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
BASE = "/Game/CareHome/Materials"
T = "/Game/CareHome/Textures"
for s_ in ["terrazzo_tiles", "old_linoleum_flooring_01", "painted_plaster_wall", "worn_plaster_wall", "white_plaster_rough_01", "wood_floor_worn"]:
    for suf, srgb in (("diff", True), ("nor", False), ("rough", False), ("ao", False)):
        tx = unreal.load_asset(f"{T}/{s_}/{s_}_{suf}")
        if suf == "nor": tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif suf != "diff": tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tx.set_editor_property("srgb", srgb); eal.save_asset(tx.get_path_name())
mp = f"{BASE}/M_CH_Surface"
if eal.does_asset_exist(mp): eal.delete_asset(mp)
m = tools.create_asset("M_CH_Surface", BASE, unreal.Material, unreal.MaterialFactoryNew())
def node(cls, x, y): return MEL.create_material_expression(m, cls, x, y)
# UV = world-aligned-ish via TexCoord * Tiling
wp = node(unreal.MaterialExpressionWorldPosition, -1200, 0)
vn = node(unreal.MaterialExpressionVertexNormalWS, -1200, 150)
tc = node(unreal.MaterialExpressionCustom, -1000, 0)
tc.set_editor_property("code", "float3 a=abs(N); float2 uv = (a.z>a.x && a.z>a.y) ? P.xy : ((a.x>a.y) ? P.yz : P.xz); return uv/320.0;")
tc.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
ci = [unreal.CustomInput(), unreal.CustomInput()]; ci[0].set_editor_property("input_name","P"); ci[1].set_editor_property("input_name","N")
tc.set_editor_property("inputs", ci)
MEL.connect_material_expressions(wp, "", tc, "P"); MEL.connect_material_expressions(vn, "", tc, "N")
til = node(unreal.MaterialExpressionScalarParameter, -900, 120); til.set_editor_property("parameter_name", "Tiling"); til.set_editor_property("default_value", 1.0)
mul = node(unreal.MaterialExpressionMultiply, -700, 40)
MEL.connect_material_expressions(tc, "", mul, "A"); MEL.connect_material_expressions(til, "", mul, "B")
DEF = {"Diffuse": "diff", "Normal": "nor", "Rough": "rough", "AO": "ao"}
def tex(name, y, sampler):
    t = node(unreal.MaterialExpressionTextureSampleParameter2D, -450, y)
    t.set_editor_property("texture", unreal.load_asset(f"/Game/CareHome/Textures/terrazzo_tiles/terrazzo_tiles_{DEF[name]}"))
    t.set_editor_property("parameter_name", name); t.set_editor_property("sampler_type", sampler)
    MEL.connect_material_expressions(mul, "", t, "UVs"); return t
d = tex("Diffuse", -300, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
n = tex("Normal", 0, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
r = tex("Rough", 300, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
a = tex("AO", 600, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
tint = node(unreal.MaterialExpressionVectorParameter, -450, -500); tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
tm = node(unreal.MaterialExpressionMultiply, -150, -350)
MEL.connect_material_expressions(d, "RGB", tm, "A"); MEL.connect_material_expressions(tint, "", tm, "B")
rs = node(unreal.MaterialExpressionScalarParameter, -450, 450); rs.set_editor_property("parameter_name", "RoughMul"); rs.set_editor_property("default_value", 1.0)
rm = node(unreal.MaterialExpressionMultiply, -150, 320)
MEL.connect_material_expressions(r, "R", rm, "A"); MEL.connect_material_expressions(rs, "", rm, "B")
MEL.connect_material_property(tm, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(rm, "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(a, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
MEL.recompile_material(m); eal.save_asset(mp)
T = "/Game/CareHome/Textures"
for s in ["terrazzo_tiles", "old_linoleum_flooring_01", "painted_plaster_wall", "worn_plaster_wall", "white_plaster_rough_01", "wood_floor_worn"]:
    for suf, srgb in (("diff", True), ("nor", False), ("rough", False), ("ao", False)):
        tx = unreal.load_asset(f"{T}/{s}/{s}_{suf}")
        if suf == "nor": tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif suf != "diff": tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tx.set_editor_property("srgb", srgb); eal.save_asset(tx.get_path_name())
    ip = f"{BASE}/MI_CH_{s}"
    if eal.does_asset_exist(ip): eal.delete_asset(ip)
    mi = tools.create_asset(f"MI_CH_{s}", BASE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, m)
    for p, suf in (("Diffuse", "diff"), ("Normal", "nor"), ("Rough", "rough"), ("AO", "ao")):
        MEL.set_material_instance_texture_parameter_value(mi, p, unreal.load_asset(f"{T}/{s}/{s}_{suf}"))
    eal.save_asset(ip)
    print("CH_MAT", ip)
print("CH_MAT done")
