"""M_CH_Decay: base surface blended with a damage layer and a nature (moss/leaf) layer by
world-space noise masks, so decay lives in the surface itself. One instance per room surface. Headless."""
import unreal
MEL = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
BASE, T = "/Game/CareHome/Materials", "/Game/CareHome/Textures"


def tx(setname, kind):
    """Resolve a texture whatever naming the import used (old: _diff, new: _diff_2k / _nor_gl_2k)."""
    cands = {"diff": ("diff_2k", "diff"), "nor": ("nor_gl_2k", "nor"), "rough": ("rough_2k", "rough")}[kind]
    for c in cands:
        p = f"{T}/{setname}/{setname}_{c}"
        if eal.does_asset_exist(p):
            t = unreal.load_asset(p)
            if kind == "nor":
                t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                t.set_editor_property("srgb", False)
            elif kind == "rough":
                t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
                t.set_editor_property("srgb", False)
            eal.save_asset(p)
            return t
    raise RuntimeError(f"missing texture {setname} {kind}")


mp = f"{BASE}/M_CH_Decay"
if eal.does_asset_exist(mp):
    eal.delete_asset(mp)
m = tools.create_asset("M_CH_Decay", BASE, unreal.Material, unreal.MaterialFactoryNew())
node = lambda cls, x, y: MEL.create_material_expression(m, cls, x, y)

wp = node(unreal.MaterialExpressionWorldPosition, -1600, 0)
vn = node(unreal.MaterialExpressionVertexNormalWS, -1600, 200)
uv = node(unreal.MaterialExpressionCustom, -1350, 0)
uv.set_editor_property("code", "float3 a=abs(N); float2 u=(a.z>a.x&&a.z>a.y)?P.xy:((a.x>a.y)?P.yz:P.xz); return u/280.0;")
uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
ins = [unreal.CustomInput(), unreal.CustomInput()]
ins[0].set_editor_property("input_name", "P"); ins[1].set_editor_property("input_name", "N")
uv.set_editor_property("inputs", ins)
MEL.connect_material_expressions(wp, "", uv, "P"); MEL.connect_material_expressions(vn, "", uv, "N")

# Masks: smooth value-noise blobs in world space. Damage is broad; nature hugs low walls / floor edges.
mask = node(unreal.MaterialExpressionCustom, -1350, 400)
mask.set_editor_property("code", """
struct NZ {
 float h(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
 float n(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}
};
NZ z;
float3 a=abs(N); float2 q=(a.z>a.x&&a.z>a.y)?P.xy:((a.x>a.y)?P.yz:P.xz);
float f=z.n(q/240)*.55+z.n(q/90)*.3+z.n(q/31)*.15;
float pa=z.n(q/620+11.7)*.7+z.n(q/260+5.3)*.3;            /* big world-space patches: worse/better zones */
float da=saturate(DamageAmt+(pa-.5)*.9);
float dmg=saturate((f-(1-da))*5);
float g=z.n(q/170+7.3)*.6+z.n(q/45+3.1)*.4;
float low=(a.z>.6)?1:saturate(1.6-P.z/120);          /* walls: creep up from the floor */
float na=saturate(NatureAmt+(z.n(q/540+23.1)-.5)*.8);
float nat=saturate((g-(1-na))*6)*low;
return float3(dmg,nat,0);""")
mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
mi = [unreal.CustomInput() for _ in range(4)]
for c, nm in zip(mi, ("P", "N", "DamageAmt", "NatureAmt")):
    c.set_editor_property("input_name", nm)
mask.set_editor_property("inputs", mi)
MEL.connect_material_expressions(wp, "", mask, "P"); MEL.connect_material_expressions(vn, "", mask, "N")
for nm, y, dv in (("DamageAmt", 560, .45), ("NatureAmt", 660, .25)):
    s = node(unreal.MaterialExpressionScalarParameter, -1600, y)
    s.set_editor_property("parameter_name", nm); s.set_editor_property("default_value", dv)
    MEL.connect_material_expressions(s, "", mask, nm)
dm = node(unreal.MaterialExpressionComponentMask, -1100, 400)
dm.set_editor_property("r", True); dm.set_editor_property("g", False); dm.set_editor_property("b", False)
nmk = node(unreal.MaterialExpressionComponentMask, -1100, 500)
nmk.set_editor_property("r", False); nmk.set_editor_property("g", True); nmk.set_editor_property("b", False)
MEL.connect_material_expressions(mask, "", dm, ""); MEL.connect_material_expressions(mask, "", nmk, "")


def sampler(param, setname, kind, x, y, tiling=1.0):
    t = node(unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    t.set_editor_property("texture", tx(setname, kind))
    t.set_editor_property("parameter_name", param)
    t.set_editor_property("sampler_type", {"diff": unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
                                           "nor": unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                                           "rough": unreal.MaterialSamplerType.SAMPLERTYPE_MASKS}[kind])
    MEL.connect_material_expressions(uv, "", t, "UVs")
    return t


layers = {}
for li, (lay, default) in enumerate((("Base", "terrazzo_tiles"), ("Damage", "damaged_concrete_floor"),
                                     ("Nature", "concrete_moss"))):
    layers[lay] = {k: sampler(f"{lay}_{k}", default, k, -900, -600 + li * 600 + j * 180)
                   for j, k in enumerate(("diff", "nor", "rough"))}

out = {}
for k, pin in (("diff", "RGB"), ("nor", "RGB"), ("rough", "R")):
    l1 = node(unreal.MaterialExpressionLinearInterpolate, -500, {"diff": -300, "nor": 0, "rough": 300}[k])
    MEL.connect_material_expressions(layers["Base"][k], pin, l1, "A")
    MEL.connect_material_expressions(layers["Damage"][k], pin, l1, "B")
    MEL.connect_material_expressions(dm, "", l1, "Alpha")
    l2 = node(unreal.MaterialExpressionLinearInterpolate, -300, {"diff": -300, "nor": 0, "rough": 300}[k])
    MEL.connect_material_expressions(l1, "", l2, "A")
    MEL.connect_material_expressions(layers["Nature"][k], pin, l2, "B")
    MEL.connect_material_expressions(nmk, "", l2, "Alpha")
    out[k] = l2

# Grime darkening + tint so even "clean" patches read old.
tint = node(unreal.MaterialExpressionVectorParameter, -500, -600)
tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(.8, .78, .72, 1))
tm = node(unreal.MaterialExpressionMultiply, -100, -300)
MEL.connect_material_expressions(out["diff"], "", tm, "A"); MEL.connect_material_expressions(tint, "", tm, "B")
MEL.connect_material_property(tm, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(out["nor"], "", unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(out["rough"], "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(m)
eal.save_asset(mp)

INST = {
    # name: (base, damage, nature, damageAmt, natureAmt, tint)
    "MI_CH_DecayTerrazzo":  ("terrazzo_tiles", "damaged_concrete_floor", "dry_decay_leaves", .8, .55, (.78, .76, .7)),
    "MI_CH_DecayLino":      ("old_linoleum_flooring_01", "dirty_tiles", "forest_leaves_02", .75, .4, (.75, .78, .72)),
    "MI_CH_DecayWoodFloor": ("wood_floor_worn", "distressed_painted_planks", "dry_decay_leaves", .7, .35, (.72, .68, .62)),
    "MI_CH_DecayWall":      ("worn_plaster_wall", "decrepit_wallpaper", "concrete_moss", .8, .55, (.85, .85, .8)),
    "MI_CH_DecayWallDamp":  ("worn_plaster_wall", "damaged_plaster", "concrete_moss", .85, .75, (.78, .82, .75)),
    "MI_CH_DecayCeiling":   ("white_plaster_rough_01", "broken_wall", "concrete_moss", .75, .25, (.7, .68, .64)),
}
for name, (b, d, nat, da, na, tn) in INST.items():
    ip = f"{BASE}/{name}"
    if eal.does_asset_exist(ip):
        eal.delete_asset(ip)
    inst = tools.create_asset(name, BASE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(inst, m)
    for lay, s in (("Base", b), ("Damage", d), ("Nature", nat)):
        for k in ("diff", "nor", "rough"):
            MEL.set_material_instance_texture_parameter_value(inst, f"{lay}_{k}", tx(s, k))
    MEL.set_material_instance_scalar_parameter_value(inst, "DamageAmt", da)
    MEL.set_material_instance_scalar_parameter_value(inst, "NatureAmt", na)
    MEL.set_material_instance_vector_parameter_value(inst, "Tint", unreal.LinearColor(*tn, 1))
    eal.save_asset(ip)
    print("CH_DECAYMAT", ip)
print("CH_DECAYMAT done")
