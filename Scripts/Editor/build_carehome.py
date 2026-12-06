"""Build /Game/Maps/L_CareHome. Part 1: common room (sanatorium veranda). Headless."""
import unreal
eal, les = unreal.EditorAssetLibrary, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MAP = "/Game/Maps/L_CareHome"
ELS = unreal.EditorLoadingAndSavingUtils
if eal.does_asset_exist(MAP):
    les.load_level(MAP)
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(a)
else:
    ELS.new_blank_map(False)
    ELS.save_map(unreal.EditorLevelLibrary.get_editor_world(), MAP)
ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
MAT = lambda s: unreal.load_asset(f"/Game/CareHome/Materials/MI_CH_{s}")
def PROP(n):
    for p in eal.list_assets(f"/Game/CareHome/Props/{n}", recursive=False):
        a = unreal.load_asset(p)
        if isinstance(a, unreal.StaticMesh): return a
    return None
V = unreal.Vector
R = lambda p=0, y=0, r=0: unreal.Rotator(roll=r, pitch=p, yaw=y)  # (pitch, yaw, roll) order

def box(name, c, size, mat, rot=(0, 0, 0)):
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(*c), R(*rot))
    a.static_mesh_component.set_static_mesh(CUBE)
    a.set_actor_label(name); a.set_actor_scale3d(V(size[0] / 100, size[1] / 100, size[2] / 100))
    if mat: a.static_mesh_component.set_material(0, mat)
    return a
def prop(n, c, yaw=0, s=1.0):
    m = PROP(n)
    if not m: print("CH_BUILD missing", n); return None
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(*c), R(0, yaw, 0))
    a.static_mesh_component.set_static_mesh(m)
    a.set_actor_label(n); a.set_actor_scale3d(V(s, s, s)); return a

FLOOR, WALL, LOW, CEIL = MAT("terrazzo_tiles"), MAT("painted_plaster_wall"), MAT("wood_floor_worn"), MAT("white_plaster_rough_01")
L, W, H, T = 1800, 900, 400, 30     # room length (X), depth (Y), height, wall thickness
box("CR_Floor", (0, 0, -10), (L, W, 20), FLOOR)
box("CR_Ceiling", (0, 0, H + 10), (L, W, 20), CEIL)
DX, DW, DH = -200, 120, 225
def split(name, yc, z, th, h, mat, top=None):
    a0, a1 = -L / 2, DX - DW / 2; b0, b1 = DX + DW / 2, L / 2
    box(name + "_A", ((a0 + a1) / 2, yc, z), (a1 - a0, th, h), mat)
    box(name + "_B", ((b0 + b1) / 2, yc, z), (b1 - b0, th, h), mat)
split("CR_WallBack", -W / 2 - T / 2, H / 2, T, H, MAT("worn_plaster_wall"))
box("CR_DoorLintel", (DX, -W / 2 - T / 2, (DH + H) / 2), (DW, T, H - DH), MAT("worn_plaster_wall"))
for side in (-1, 1):
    box(f"CR_DoorCasing{side}", (DX + side * (DW / 2 + 4), -W / 2 + 2, DH / 2), (8, 6, DH), LOW)
box("CR_DoorCasingTop", (DX, -W / 2 + 2, DH + 4), (DW + 16, 6, 8), LOW)
box("CR_WallLeft", (-L / 2 - T / 2, 0, H / 2), (T, W + 2 * T, H), MAT("worn_plaster_wall"))
box("CR_WallRight", (L / 2 + T / 2, 0, H / 2), (T, W + 2 * T, H), MAT("worn_plaster_wall"))
split("CR_Wainscot", -W / 2 + 2, 55, 4, 110, MAT("worn_plaster_wall"))           # painted dado band
split("CR_DadoRail", -W / 2 + 4, 112, 6, 5, LOW)
# Sea wall (+Y): five tall windows, piers between, sill and lintel.
y, n, win, sill, top = W / 2 + T / 2, 5, 220, 80, 340
pier = (L - n * win) / (n + 1)
box("CR_SeaSill", (0, y, sill / 2), (L, T, sill), WALL)
box("CR_SeaLintel", (0, y, (top + H) / 2), (L, T, H - top), WALL)
glass = unreal.load_asset("/Game/CareHome/Materials/M_CH_Glass")
for i in range(n + 1):
    x = -L / 2 + pier / 2 + i * (pier + win)
    box(f"CR_Pier{i}", (x, y, (sill + top) / 2), (pier, T, top - sill), MAT("worn_plaster_wall"))
for i in range(n):
    x = -L / 2 + pier + win / 2 + i * (pier + win)
    g = box(f"CR_Glass{i}", (x, y, (sill + top) / 2), (win, 2, top - sill), glass)
    g.static_mesh_component.set_cast_shadow(False)
    box(f"CR_Mullion{i}", (x, y - 4, (sill + top) / 2), (6, 6, top - sill), LOW)
    box(f"CR_Transom{i}", (x, y - 4, 270), (win, 6, 6), LOW)
    box(f"CR_SillBoard{i}", (x, y - T / 2 - 8, sill + 2), (win + 20, 22, 4), LOW)
    if i == 2: CHAIR_X = x
# Night sea and sky beyond the glass: dark horizon band + faint sky, lit by the moon.
def tinted(src, name, rgb, rough=1.0):
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/CareHome/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()) if not eal.does_asset_exist(f"/Game/CareHome/Materials/{name}") else unreal.load_asset(f"/Game/CareHome/Materials/{name}")
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, MAT(src).get_editor_property("parent"))
    for p_, sfx in (("Diffuse", "diff"), ("Normal", "nor"), ("Rough", "rough"), ("AO", "ao")):
        unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, p_, unreal.load_asset(f"/Game/CareHome/Textures/{src}/{src}_{sfx}"))
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(*rgb, 1))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(mi, "RoughMul", rough)
    if not eal.save_asset(mi.get_path_name()):
        raise RuntimeError(f"Could not save care-home material {mi.get_path_name()}")
    return mi
box("EXT_Sea", (0, W / 2 + 4000, -200), (60000, 6000, 20), tinted("old_linoleum_flooring_01", "MI_CH_NightSea", (0.02, 0.03, 0.05), 0.15))
box("EXT_SkyWall", (0, W / 2 + 7000, 1500), (60000, 20, 4000), unreal.load_asset("/Game/CareHome/Materials/M_CH_NightSky"))
spill = ACT.spawn_actor_from_class(unreal.SpotLight, V(CHAIR_X, W / 2 + 150, 320), R(-35, -90, 0)); spill.set_actor_label("CR_MoonSpill")
sc = spill.get_component_by_class(unreal.SpotLightComponent)
sc.set_editor_property("intensity", 40.0); sc.set_editor_property("light_color", unreal.Color(r=160, g=185, b=230, a=255))
sc.set_editor_property("outer_cone_angle", 28.0); sc.set_editor_property("attenuation_radius", 900.0)
# Moon disc low over the sea, seen through the glass.
mdisc = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(1700, W / 2 + 3000, 520), R())
mdisc.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Sphere"))
mdisc.set_actor_scale3d(V(1.4, 0.1, 1.4)); mdisc.set_actor_label("EXT_MoonDisc")
mdisc.static_mesh_component.set_material(0, unreal.load_asset("/Game/CareHome/Materials/M_CH_Moon"))
mdisc.static_mesh_component.set_cast_shadow(False)
# Moon glitter on the sea, under the disc.
import random as _rnd
_r = _rnd.Random(31)
for gi in range(14):
    d = 900 + gi * 160
    gx = 1700 + _r.uniform(-60, 60) * (1 + gi * 0.08)
    gl = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(gx, W / 2 + d, -188), R(0, _r.uniform(-8, 8), 0))
    gl.static_mesh_component.set_static_mesh(CUBE); gl.set_actor_label(f"EXT_MoonGlitter{gi}")
    w_ = max(0.08, 0.9 - gi * 0.05) * _r.uniform(0.4, 1.0)
    gl.set_actor_scale3d(V(w_, 0.35, 0.01)); gl.static_mesh_component.set_material(0, unreal.load_asset("/Game/CareHome/Materials/M_CH_Moon"))
    gl.static_mesh_component.set_cast_shadow(False)
# Cold rim on the near window frames so the panes are not dead voids.
rim = ACT.spawn_actor_from_class(unreal.RectLight, V(-700, W / 2 + 60, 220), R(0, -90, 0)); rim.set_actor_label("CR_WindowRim")
rc = rim.get_component_by_class(unreal.RectLightComponent)
rc.set_editor_property("intensity", 4.0); rc.set_editor_property("light_color", unreal.Color(r=150, g=175, b=220, a=255))
rc.set_editor_property("source_width", 900); rc.set_editor_property("source_height", 250); rc.set_cast_shadows(False)
# Ceiling bounce: wide, dim, warm-grey up-light so the room keeps its height.
for k, bx in enumerate((-500, 500)):
    b = ACT.spawn_actor_from_class(unreal.PointLight, V(bx, 0, 60), R()); b.set_actor_label(f"CR_Bounce{k}")
    bc = b.get_component_by_class(unreal.PointLightComponent)
    bc.set_editor_property("intensity", 6.0); bc.set_editor_property("attenuation_radius", 1000.0)
    bc.set_editor_property("light_color", unreal.Color(r=190, g=185, b=175, a=255)); bc.set_cast_shadows(False)
# Cold key on the chair's face, from the glass side, low.
key = ACT.spawn_actor_from_class(unreal.SpotLight, V(CHAIR_X - 160, W / 2 - 260, 190), R(-25, 60, 0)); key.set_actor_label("CR_ChairKey")
kc = key.get_component_by_class(unreal.SpotLightComponent)
kc.set_editor_property("intensity", 8.0); kc.set_editor_property("light_color", unreal.Color(r=170, g=180, b=200, a=255))
kc.set_editor_property("outer_cone_angle", 22.0); kc.set_editor_property("attenuation_radius", 400.0)
split("CR_SkirtBack", -W / 2 + 3, 9, 6, 18, LOW)
# Architectural detail: skirting, radiators under windows, window reveals.
IRON = unreal.load_asset("/Game/CareHome/Materials/MI_CH_DecayWoodFloor") or unreal.load_asset("/Game/Environment/Staging/M_DarkSteel")
for nm, c, sz in (("CR_SkirtSea", (0, W / 2 - 3, 9), (L, 6, 18)),
                  ("CR_SkirtL", (-L / 2 + 3, 0, 9), (6, W, 18)), ("CR_SkirtR", (L / 2 - 3, 0, 9), (6, W, 18))):
    box(nm, c, sz, LOW)
for i in range(n):
    x = -L / 2 + pier + win / 2 + i * (pier + win)
    for f in range(9):
        box(f"CR_Rad{i}_{f}", (x - 72 + f * 18, W / 2 - 14, 44), (10, 12, 50), IRON)
    box(f"CR_RadTop{i}", (x, W / 2 - 14, 68), (156, 7, 5), IRON)
    box(f"CR_RadBot{i}", (x, W / 2 - 14, 20), (156, 7, 5), IRON)
    for fx in (-70, 70):
        box(f"CR_RadFoot{i}_{fx}", (x + fx, W / 2 - 14, 9), (6, 10, 18), IRON)
    box(f"CR_RevealL{i}", (x - win / 2 - 3, W / 2 + 2, (sill + top) / 2), (6, 30, top - sill), WALL)
    box(f"CR_RevealR{i}", (x + win / 2 + 3, W / 2 + 2, (sill + top) / 2), (6, 30, top - sill), WALL)
# The window chair, third window, facing the glass.
prop("GreenChair_01", (CHAIR_X, W / 2 - 110, 0), yaw=90)
prop("side_table_01", (CHAIR_X + 95, W / 2 - 100, 0))
# Room furniture: scattered seating left where residents were wheeled away.
_ac = prop("ArmChair_01", (-560, 120, 0), yaw=130); _ac and setattr(_ac, "tags", list(_ac.tags) + [unreal.Name("UT_Care_DayOnly")])
prop("ArmChair_01", (560, 60, 0), yaw=40)
prop("round_wooden_table_01", (-300, -120, 0))
for k, yaw in enumerate((0, 95, 200)):
    prop("painted_wooden_chair_01", (-300 + (70, -10, -70)[k], -120 + (0, 75, -20)[k], 0), yaw=yaw)
prop("painted_wooden_cabinet", (650, -W / 2 + 35, 0), yaw=0)
_pp = prop("potted_plant_01", (-L / 2 + 70, W / 2 - 70, 0)); _pp and setattr(_pp, "tags", list(_pp.tags) + [unreal.Name("UT_Care_DayOnly")])
_pp = prop("potted_plant_01", (L / 2 - 70, W / 2 - 70, 0), yaw=40); _pp and setattr(_pp, "tags", list(_pp.tags) + [unreal.Name("UT_Care_DayOnly")])
prop("ArmChair_01", (-620, 260, 0), yaw=70); prop("side_table_01", (-520, 300, 0))
prop("ArmChair_01", (420, 280, 0), yaw=110)
prop("vintage_day_bed", (-650, -W / 2 + 115, 0), yaw=90)
prop("painted_wooden_nightstand", (-480, -W / 2 + 40, 0))
prop("painted_wooden_cabinet", (250, -W / 2 + 35, 0))
clock = prop("wall_clock", (0, -W / 2 + 1, 260), yaw=0)
for i, x in enumerate((-420, 0, 600)):
    # Old enamel cone pendant + bare bulb: shadowed soft-edged downward cone + dim omni glow,
    # so the pool grades off and the shade/ceiling catch light instead of one hard disc.
    dead = (i == 1)
    shade = prop("hanging_industrial_lamp", (x, 0, H))
    if shade: shade.static_mesh_component.set_collision_profile_name("NoCollision")
    bulb = prop("lightbulb_01", (x, 0, H - 128))
    if bulb: bulb.static_mesh_component.set_collision_profile_name("NoCollision")
    l = ACT.spawn_actor_from_class(unreal.SpotLight, V(x, 0, H - 122), R(-90, 0, 0)); l.set_actor_label(f"CR_Fluor{i}")
    c = l.get_component_by_class(unreal.SpotLightComponent)
    c.set_editor_property("intensity", 0.0 if dead else 60.0)
    c.set_editor_property("light_color", unreal.Color(r=214, g=208, b=188, a=255))
    c.set_editor_property("inner_cone_angle", 18.0); c.set_editor_property("outer_cone_angle", 62.0)
    c.set_editor_property("attenuation_radius", 900.0); c.set_editor_property("source_radius", 4.0)
    c.set_cast_shadows(True)
    g = ACT.spawn_actor_from_class(unreal.PointLight, V(x, 0, H - 118), R()); g.set_actor_label(f"CR_BulbGlow{i}")
    gc = g.get_component_by_class(unreal.PointLightComponent)
    gc.set_editor_property("intensity", 0.0 if dead else 6.0)
    gc.set_editor_property("light_color", unreal.Color(r=200, g=198, b=186, a=255))
    gc.set_editor_property("attenuation_radius", 750.0); gc.set_editor_property("source_radius", 3.0)
    gc.set_cast_shadows(False)
# Moonlight from the sea through the windows.
moon = ACT.spawn_actor_from_class(unreal.DirectionalLight, V(0, 3000, 2000), R(-22, -100, 0)); moon.set_actor_label("Moon")
mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
mc.set_editor_property("intensity", 2.5); mc.set_editor_property("light_color", unreal.Color(r=150, g=175, b=220, a=255))
sky = ACT.spawn_actor_from_class(unreal.SkyLight, V(0, 0, 600), R()); sky.set_actor_label("Sky")
sky.get_component_by_class(unreal.SkyLightComponent).set_editor_property("intensity", 1.1)
ACT.spawn_actor_from_class(unreal.ExponentialHeightFog, V(0, 0, 0), R()).set_actor_label("Fog")
ppv = ACT.spawn_actor_from_class(unreal.PostProcessVolume, V(0, 0, 0), R()); ppv.set_actor_label("PP_Interior")
ppv.set_editor_property("unbound", True)
s = ppv.settings
s.set_editor_property("override_auto_exposure_method", True); s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_bias", True); s.set_editor_property("auto_exposure_bias", 0.0)
s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True); s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
s.set_editor_property("override_vignette_intensity", True); s.set_editor_property("vignette_intensity", 0.5)
s.set_editor_property("override_film_grain_intensity", True); s.set_editor_property("film_grain_intensity", 0.15)
ppv.set_editor_property("settings", s)
ACT.spawn_actor_from_class(unreal.PlayerStart, V(CHAIR_X - 20, W / 2 - 220, 100), R(0, -90, 0)).set_actor_label("Start_ByChair")
ws = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
ws.set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Undertow.UndertowGameMode"))
def marker(tag, c, yaw=0, pitch=0):
    t = ACT.spawn_actor_from_class(unreal.TargetPoint, V(*c), R(pitch, yaw, 0))
    t.set_actor_label(tag); t.tags = [unreal.Name(tag)]
    print(f"CH_MARKER {tag} loc={c} pitch={pitch} yaw={yaw}")
    return t
# ---------------- Corridor (UT_Care_Corridor) ----------------
LINO, PAINT = tinted("old_linoleum_flooring_01", "MI_CH_LinoNight", (0.32, 0.36, 0.30), 1.3), MAT("painted_plaster_wall")
WAINS = tinted("painted_plaster_wall", "MI_CH_CorridorWains", (0.30, 0.36, 0.32), 1.4)
DESKW = tinted("wood_floor_worn", "MI_CH_StationDesk", (0.42, 0.30, 0.22), 1.3)
CWALL = tinted("worn_plaster_wall", "MI_CH_CorridorWall", (0.7, 0.72, 0.68))
CW, CY = 260, -W / 2 - T - 130          # corridor width, centre line
CS = CY - CW / 2                          # south wall face
CH = 300
box("UT_Care_Corridor_Floor", (0, CY, -10), (L + 60, CW, 20), LINO)
box("UT_Care_Corridor_Ceil", (0, CY, CH + 10), (L + 60, CW, 20), CEIL)
box("UT_Care_Corridor_EndW", (-L / 2 - 15, CY, CH / 2), (30, CW, CH), MAT("worn_plaster_wall"))
# East end opens into the entrance hall (UT_Care_Entrance).
EX0, EL, EW = L / 2, 700, 600
box("UT_Care_Entrance_Floor", (EX0 + EL / 2, CY, -10), (EL, EW, 20), FLOOR)
box("UT_Care_Entrance_Ceil", (EX0 + EL / 2, CY, CH + 10), (EL, EW, 20), CEIL)
box("UT_Care_Entrance_WallN", (EX0 + EL / 2, CY + EW / 2 + 15, CH / 2), (EL, 30, CH), CWALL)
box("UT_Care_Entrance_WallS", (EX0 + EL / 2, CY - EW / 2 - 15, CH / 2), (EL, 30, CH), CWALL)
box("UT_Care_Entrance_WallE", (EX0 + EL + 15, CY, CH / 2), (30, EW, CH), CWALL)  # porch door closed
for sgn in (-1, 1):
    box(f"UT_Care_Entrance_Jamb{sgn}", (EX0 + 15, CY + sgn * (CW / 2 + (EW - CW) / 4), CH / 2), (30, (EW - CW) / 2, CH), CWALL)
bf = ACT.spawn_actor_from_class(unreal.PointLight, V(EX0 + 560, CY - 150, 200), R()); bf.set_actor_label("UT_Care_Entrance_BackFill")
bfc = bf.get_component_by_class(unreal.PointLightComponent)
bfc.set_cast_shadows(False); bfc.set_editor_property("intensity", 4.0); bfc.set_editor_property("attenuation_radius", 500.0)
bfc.set_editor_property("light_color", unreal.Color(r=190, g=200, b=215, a=255))
box("UT_Care_Entrance_Counter", (EX0 + 420, CY + 170, 52), (240, 60, 104), unreal.load_asset("/Game/CareHome/Materials/MI_CH_DecayWoodFloor"))
box("UT_Care_Entrance_CounterTop", (EX0 + 420, CY + 165, 106), (250, 70, 4), unreal.load_asset("/Game/CareHome/Materials/MI_CH_DecayWoodFloor"))
prop("painted_wooden_chair_01", (EX0 + 420, CY + 240, 0), yaw=-90)
_pp = prop("potted_plant_01", (EX0 + 640, CY - 230, 0)); _pp and setattr(_pp, "tags", list(_pp.tags) + [unreal.Name("UT_Care_DayOnly")])
prop("wall_clock", (EX0 + 420, CY + EW / 2 - 1, 230), yaw=180)
el = ACT.spawn_actor_from_class(unreal.SpotLight, V(EX0 + 420, CY + 100, 260), R(-75, 90, 0)); el.set_actor_label("UT_Care_Entrance_DeskLight")
elc = el.get_component_by_class(unreal.SpotLightComponent)
elc.set_editor_property("intensity", 7.0); elc.set_editor_property("outer_cone_angle", 35.0); elc.set_editor_property("attenuation_radius", 450.0)
elc.set_editor_property("light_color", unreal.Color(r=255, g=215, b=170, a=255))
_esh = prop("hanging_industrial_lamp", (EX0 + 300, CY, CH))
if _esh: _esh.static_mesh_component.set_collision_profile_name("NoCollision"); _esh.set_actor_scale3d(V(1, 1, 0.55))
_ebb = prop("lightbulb_01", (EX0 + 300, CY, CH - 70))
if _ebb: _ebb.static_mesh_component.set_collision_profile_name("NoCollision")
ef = ACT.spawn_actor_from_class(unreal.SpotLight, V(EX0 + 300, CY, CH - 64), R(-90, 0, 0)); ef.set_actor_label("UT_Care_Entrance_Fluor")
efc = ef.get_component_by_class(unreal.SpotLightComponent)
efc.set_editor_property("intensity", 40.0); efc.set_editor_property("light_color", unreal.Color(r=214, g=208, b=188, a=255))
efc.set_editor_property("inner_cone_angle", 18.0); efc.set_editor_property("outer_cone_angle", 64.0)
efc.set_editor_property("attenuation_radius", 700.0); efc.set_editor_property("source_radius", 4.0); efc.set_cast_shadows(True)
eg = ACT.spawn_actor_from_class(unreal.PointLight, V(EX0 + 300, CY, CH - 60), R()); eg.set_actor_label("UT_Care_Entrance_Glow")
egc = eg.get_component_by_class(unreal.PointLightComponent)
egc.set_editor_property("intensity", 4.0); egc.set_editor_property("light_color", unreal.Color(r=200, g=198, b=186, a=255))
egc.set_editor_property("attenuation_radius", 500.0); egc.set_cast_shadows(False)
box("UT_Care_Entrance_LogBook", (EX0 + 420, CY + 165, 109), (30, 22, 3), unreal.load_asset("/Game/Environment/Staging/M_PackingCard"))
marker("UT_Care_Ledger", (EX0 + 420, CY + 165, 115), yaw=-90)
R31X, R31W, R31D = 600, 120, 450
# South wall with door to room 31.
NSX, NSW, NSD = -500, 120, 500
for nm, x0, x1 in (("A", -L / 2, NSX - NSW / 2), ("M", NSX + NSW / 2, R31X - R31W / 2), ("B", R31X + R31W / 2, L / 2)):
    box(f"UT_Care_Corridor_S{nm}", ((x0 + x1) / 2, CS - 15, CH / 2), (x1 - x0, 30, CH), CWALL)
    box(f"UT_Care_Corridor_Wains{nm}", ((x0 + x1) / 2, CS + 2, 55), (x1 - x0, 4, 110), WAINS)
    box(f"UT_Care_Corridor_Rail{nm}", ((x0 + x1) / 2, CS + 4, 112), (x1 - x0, 6, 5), LOW)
box("UT_Care_Corridor_R31Lintel", (R31X, CS - 15, (225 + CH) / 2), (R31W, 30, CH - 225), MAT("worn_plaster_wall"))
for k, cx in enumerate((-600, 0, 600)):
    # Cone-shade pendant + bare bulb, matching the common room; middle lamp dead for a dark stretch.
    dead = (k == 1)
    _sh = prop("hanging_industrial_lamp", (cx, CY, CH))
    if _sh: _sh.static_mesh_component.set_collision_profile_name("NoCollision"); _sh.set_actor_scale3d(V(1, 1, 0.55))
    _bb = prop("lightbulb_01", (cx, CY, CH - 70))
    if _bb: _bb.static_mesh_component.set_collision_profile_name("NoCollision")
    l = ACT.spawn_actor_from_class(unreal.SpotLight, V(cx, CY, CH - 64), R(-90, 0, 0)); l.set_actor_label(f"UT_Care_Corridor_Light{k}")
    c = l.get_component_by_class(unreal.SpotLightComponent)
    c.set_editor_property("intensity", 0.0 if dead else 45.0)
    c.set_editor_property("light_color", unreal.Color(r=214, g=208, b=188, a=255))
    c.set_editor_property("inner_cone_angle", 18.0); c.set_editor_property("outer_cone_angle", 64.0)
    c.set_editor_property("attenuation_radius", 700.0); c.set_editor_property("source_radius", 4.0)
    c.set_cast_shadows(True)
    g = ACT.spawn_actor_from_class(unreal.PointLight, V(cx, CY, CH - 60), R()); g.set_actor_label(f"UT_Care_Corridor_Glow{k}")
    gc = g.get_component_by_class(unreal.PointLightComponent)
    gc.set_editor_property("intensity", 0.0 if dead else 5.0)
    gc.set_editor_property("light_color", unreal.Color(r=200, g=198, b=186, a=255))
    gc.set_editor_property("attenuation_radius", 550.0); gc.set_editor_property("source_radius", 3.0)
    gc.set_cast_shadows(False)
for side in (-1, 1):
    box(f"UT_Care_Room31_Casing{side}", (R31X + side * (R31W / 2 + 4), CS + 3, 112), (8, 6, 225), LOW)
box("UT_Care_Room31_CasingTop", (R31X, CS + 3, 229), (R31W + 16, 6, 8), LOW)
box("UT_Care_Room31_NumberPlate", (R31X + R31W / 2 + 30, CS + 3, 160), (14, 2, 10), unreal.load_asset("/Game/Environment/Staging/M_DullBrass"))
# ---------------- Nurses' station (UT_Care_Station) ----------------
box("UT_Care_Station_Lintel", (NSX, CS - 15, (225 + CH) / 2), (NSW, 30, CH - 225), CWALL)
for side in (-1, 1):
    box(f"UT_Care_Station_Casing{side}", (NSX + side * (NSW / 2 + 4), CS + 3, 112), (8, 6, 225), LOW)
box("UT_Care_Station_CasingTop", (NSX, CS + 3, 229), (NSW + 16, 6, 8), LOW)
SY = CS - 30 - NSD / 2
DECAYW = unreal.load_asset("/Game/CareHome/Materials/MI_CH_DecayWoodFloor")
box("UT_Care_Station_Floor", (NSX, SY, -10), (480, NSD, 20), LINO)
box("UT_Care_Station_Ceil", (NSX, SY, CH + 10), (480, NSD, 20), CEIL)
box("UT_Care_Station_WallS", (NSX, SY - NSD / 2 - 15, CH / 2), (540, 30, CH), CWALL)
box("UT_Care_Station_WallW", (NSX - 245, SY, CH / 2), (30, NSD, CH), CWALL)
box("UT_Care_Station_WallE", (NSX + 245, SY, CH / 2), (30, NSD, CH), CWALL)
box("UT_Care_Threshold_Station", (NSX, CS - 15, -10), (NSW + 20, 70, 20), LINO)
box("UT_Care_Station_DeskTop", (NSX, SY - 60, 90), (200, 80, 5), DECAYW)
for dx in (-95, 95):
    box(f"UT_Care_Station_DeskLeg{dx}", (NSX + dx, SY - 60, 44), (6, 74, 88), DECAYW)
box("UT_Care_Station_DeskModesty", (NSX, SY - 98, 50), (196, 4, 70), DECAYW)
prop("painted_wooden_chair_01", (NSX + 20, SY - 130, 0), yaw=90)
prop("painted_wooden_cabinet", (NSX - 170, SY - 200, 0), yaw=90)
prop("wall_clock", (NSX - 140, SY - NSD / 2 + 1, 215), yaw=0)
ch_ = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(NSX - 10, SY - 50, 92.5), R(0, -8, 0))
_cm = unreal.load_asset("/Game/CareHome/Clues/SM_CareChart")
if _cm: ch_.static_mesh_component.set_static_mesh(_cm); ch_.set_actor_label("UT_Care_Station_Chart")
else: print("CH_BUILD missing SM_CareChart")
dl = ACT.spawn_actor_from_class(unreal.SpotLight, V(NSX + 40, SY - 30, 230), R(-80, -90, 0)); dl.set_actor_label("UT_Care_Station_DeskLight")
dlc = dl.get_component_by_class(unreal.SpotLightComponent)
dlc.set_editor_property("intensity", 9.0); dlc.set_editor_property("outer_cone_angle", 35.0); dlc.set_editor_property("attenuation_radius", 400.0)
dlc.set_editor_property("light_color", unreal.Color(r=210, g=230, b=210, a=255))
_ssh = prop("hanging_industrial_lamp", (NSX, SY - 20, CH))
if _ssh: _ssh.static_mesh_component.set_collision_profile_name("NoCollision"); _ssh.set_actor_scale3d(V(1, 1, 0.55))
_sbb = prop("lightbulb_01", (NSX, SY - 20, CH - 70))
if _sbb: _sbb.static_mesh_component.set_collision_profile_name("NoCollision")
sf = ACT.spawn_actor_from_class(unreal.SpotLight, V(NSX, SY - 20, CH - 64), R(-90, 0, 0)); sf.set_actor_label("UT_Care_Station_Fluor")
sfc = sf.get_component_by_class(unreal.SpotLightComponent)
sfc.set_editor_property("intensity", 40.0); sfc.set_editor_property("light_color", unreal.Color(r=214, g=208, b=188, a=255))
sfc.set_editor_property("inner_cone_angle", 18.0); sfc.set_editor_property("outer_cone_angle", 64.0)
sfc.set_editor_property("attenuation_radius", 650.0); sfc.set_editor_property("source_radius", 4.0); sfc.set_cast_shadows(True)
sg = ACT.spawn_actor_from_class(unreal.PointLight, V(NSX, SY - 20, CH - 60), R()); sg.set_actor_label("UT_Care_Station_Glow")
sgc = sg.get_component_by_class(unreal.PointLightComponent)
sgc.set_editor_property("intensity", 4.0); sgc.set_editor_property("light_color", unreal.Color(r=200, g=198, b=186, a=255))
sgc.set_editor_property("attenuation_radius", 500.0); sgc.set_cast_shadows(False)
CARD = unreal.load_asset("/Game/Environment/Staging/M_PackingCard")
box("UT_Care_Station_Board", (NSX + 60, SY - NSD / 2 + 3, 170), (140, 3, 90), tinted("wood_floor_worn", "MI_CH_Cork", (0.32, 0.24, 0.16), 1.8))
import random as _r2
_g = _r2.Random(7)
for k in range(7):
    box(f"UT_Care_Station_Note{k}", (NSX + 60 + _g.uniform(-55, 55), SY - NSD / 2 + 5.5, 170 + _g.uniform(-30, 30)), (_g.uniform(14, 22), 1, _g.uniform(18, 26)), CARD, (0, 0, _g.uniform(-6, 6)))
_dl = prop("desk_lamp_arm_01", (NSX + 75, SY - 75, 92), yaw=200)
if _dl:
    _dl.static_mesh_component.set_cast_shadow(False)
    _dl.static_mesh_component.set_collision_profile_name("NoCollision")  # asset hull spans ~18 m
sl = ACT.spawn_actor_from_class(unreal.PointLight, V(NSX + 70, SY - 85, 135), R()); sl.set_actor_label("UT_Care_Station_LampGlow")
slc = sl.get_component_by_class(unreal.PointLightComponent)
slc.set_cast_shadows(False); slc.set_editor_property("intensity", 3.0); slc.set_editor_property("attenuation_radius", 320.0)
slc.set_editor_property("light_color", unreal.Color(r=255, g=200, b=140, a=255))
prop("painted_wooden_cabinet", (NSX + 170, SY - 200, 0), yaw=90)
marker("UT_Care_Chart", (NSX - 10, SY - 50, 110), yaw=90)
marker("UT_Care_Quiet", (NSX, SY + 60, 90))
# ---------------- Room 31 (UT_Care_Room31) ----------------
RY = CS - 30 - R31D / 2
box("UT_Care_Room31_Floor", (R31X, RY, -10), (420, R31D, 20), FLOOR_WOOD := MAT("wood_floor_worn"))
box("UT_Care_Room31_Ceil", (R31X, RY, CH + 10), (420, R31D, 20), CEIL)
box("UT_Care_Room31_WallS", (R31X, RY - R31D / 2 - 15, CH / 2), (480, 30, CH), MAT("worn_plaster_wall"))
box("UT_Care_Room31_WallW", (R31X - 225, RY, CH / 2), (30, R31D, CH), CWALL)
box("UT_Care_Room31_WallE", (R31X + 225, RY, CH / 2), (30, R31D, CH), CWALL)
prop("vintage_day_bed", (R31X + 90, RY - 120, 0), yaw=0)
prop("painted_wooden_nightstand", (R31X - 40, RY - 190, 0))
prop("painted_wooden_cabinet", (R31X - 170, RY + 40, 0), yaw=90)
prop("painted_wooden_chair_01", (R31X + 40, RY + 120, 0), yaw=200)
prop("wall_clock", (R31X + 205, RY, 230), yaw=90)  # mesh face is +Y; yaw 90 turns it to -X (into the room)
_lp = prop("desk_lamp_arm_01", (R31X - 40, RY - 190, 62), yaw=40)
if _lp:
    _lp.static_mesh_component.set_cast_shadow(False); _lp.static_mesh_component.set_editor_property("affect_distance_field_lighting", False)
    _lp.static_mesh_component.set_collision_profile_name("NoCollision")  # asset hull spans ~18 m
lamp = ACT.spawn_actor_from_class(unreal.PointLight, V(R31X - 30, RY - 175, 100), R()); lamp.set_actor_label("UT_Care_Room31_Lamp")
lc = lamp.get_component_by_class(unreal.PointLightComponent)
lc.set_cast_shadows(False); lc.set_editor_property("intensity", 4.0); lc.set_editor_property("light_color", unreal.Color(r=255, g=200, b=140, a=255)); lc.set_editor_property("attenuation_radius", 500.0)
fill = ACT.spawn_actor_from_class(unreal.PointLight, V(R31X + 60, RY + 60, 180), R()); fill.set_actor_label("UT_Care_Room31_DoorFill")
fc = fill.get_component_by_class(unreal.PointLightComponent)
fc.set_editor_property("intensity", 3.5); fc.set_editor_property("attenuation_radius", 450.0)
fc.set_editor_property("light_color", unreal.Color(r=170, g=190, b=210, a=255)); fc.set_cast_shadows(False); fc.set_editor_property("volumetric_scattering_intensity", 0.0)
pc = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(R31X - 165, RY + 40, 118.5), R(0, 75, 0))
_pm = unreal.load_asset("/Game/CareHome/Clues/SM_CarePostcard")
if _pm: pc.static_mesh_component.set_static_mesh(_pm); pc.set_actor_label("UT_Care_Room31_Postcard")
else: print("CH_BUILD missing SM_CarePostcard")
cs = ACT.spawn_actor_from_class(unreal.SpotLight, V(R31X - 120, RY - 40, 200), R(-60, 120, 0)); cs.set_actor_label("UT_Care_Room31_CabinetSpill")
csc = cs.get_component_by_class(unreal.SpotLightComponent)
csc.set_editor_property("intensity", 6.0); csc.set_editor_property("outer_cone_angle", 25.0); csc.set_editor_property("attenuation_radius", 300.0)
csc.set_editor_property("light_color", unreal.Color(r=255, g=205, b=150, a=255)); csc.set_cast_shadows(False)
marker("UT_Care_Letter", (R31X - 165, RY + 40, 121), yaw=0)
marker("UT_Care_ChairMorning", (CHAIR_X, W / 2 - 105, 124), yaw=12, pitch=-7)
_qa = ACT.spawn_actor_from_class(unreal.TargetPoint, V(CHAIR_X - 260, W / 2 - 330, 115), R(-6, 38, 0)); _qa.set_actor_label("QA_MorningWide")
# ---------------- Morning dressing (UT_Care_DayOnly / UT_Care_NightOnly) ----------------
def tag(a, t):
    a.tags = list(a.tags) + [unreal.Name(t)]
for a in ACT.get_all_level_actors():
    lab = a.get_actor_label()
    if lab.startswith(("EXT_Moon", "CR_MoonSpill", "CR_WindowRim", "CR_Pier", "CR_WallBack", "CR_WallLeft", "CR_WallRight")):
        tag(a, "UT_Care_NightOnly")
CLEAN = MAT("painted_plaster_wall")
day = []
day.append(box("DAY_CleanBack_A", ((-L / 2 + DX - DW / 2) / 2, -W / 2 + 1, H / 2), (DX - DW / 2 + L / 2, 2, H), CLEAN))
day.append(box("DAY_CleanBack_B", ((DX + DW / 2 + L / 2) / 2, -W / 2 + 1, H / 2), (L / 2 - DX - DW / 2, 2, H), CLEAN))
day.append(box("DAY_CleanLeft", (-L / 2 + 1, 0, H / 2), (2, W, H), CLEAN))
day.append(box("DAY_CleanRight", (L / 2 - 1, 0, H / 2), (2, W, H), CLEAN))
CURT = tinted("painted_plaster_wall", "MI_CH_Curtain", (0.62, 0.66, 0.52), 1.6)
for i in range(n):
    x = -L / 2 + pier + win / 2 + i * (pier + win)
    for sg in (-1, 1):
        cm_ = unreal.load_asset("/Game/CareHome/Clues/SM_CareDayCurtain")
        if cm_:
            ca = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(x + sg * (win / 2 - 18), W / 2 - 22, sill - 3), R())
            ca.static_mesh_component.set_static_mesh(cm_); ca.set_actor_label(f"DAY_Curtain{i}_{sg}"); day.append(ca)
        else: print("CH_BUILD missing SM_CareDayCurtain")
    day.append(box(f"DAY_CurtainRod{i}", (x, W / 2 - 22, top + 32), (win + 70, 4, 4), unreal.load_asset("/Game/Environment/Staging/M_DullBrass")))
for nm, c, yw in (("round_wooden_table_01", (CHAIR_X + 330, W / 2 - 260, 0), 0),
                  ("painted_wooden_chair_01", (CHAIR_X + 410, W / 2 - 220, 0), 200)):
    a = prop(nm, c, yaw=yw)
    if a: day.append(a)
BLANKET = tinted("painted_plaster_wall", "MI_CH_Blanket", (0.55, 0.42, 0.36), 1.8)
day.append(box("DAY_BlanketEdge", (CHAIR_X + 14, W / 2 - 92, 62), (30, 40, 6), BLANKET, (0, 0, 8)))
for k, fx in enumerate((-500, 200)):
    f_ = ACT.spawn_actor_from_class(unreal.RectLight, V(fx, 0, H - 30), R(-90, 0, 0)); f_.set_actor_label(f"DAY_Fill{k}")
    fcomp = f_.get_component_by_class(unreal.RectLightComponent)
    fcomp.set_editor_property("intensity", 30.0); fcomp.set_editor_property("source_width", 600); fcomp.set_editor_property("source_height", 400)
    fcomp.set_editor_property("light_color", unreal.Color(r=255, g=240, b=220, a=255)); fcomp.set_cast_shadows(False)
    day.append(f_)
for a in day:
    if a: tag(a, "UT_Care_DayOnly")
print(f"CH_DAY dayonly={len(day)}")
# Thresholds: flush solid slabs bridging the slab breaks.
box("UT_Care_Threshold_Veranda", (DX, -W / 2 - T / 2, -10), (DW + 20, T + 40, 20), FLOOR)
box("UT_Care_Threshold_Room31", (R31X, CS - 15, -10), (R31W + 20, 70, 20), FLOOR_WOOD)
# Fully dynamic map: every light movable, no baked lighting, captured-scene sky light.
for a in ACT.get_all_level_actors():
    for c in a.get_components_by_class(unreal.LightComponentBase):
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
skc = sky.get_component_by_class(unreal.SkyLightComponent)
skc.set_editor_property("real_time_capture", False)
skc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
ws.set_editor_property("force_no_precomputed_lighting", True)
import runpy, os
_ab = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "abandon_carehome.py"))
_ab["run"](L=L, W=W, T=T, H=H, door_x=DX, cy=CY, cx0=-L / 2, cx1=L / 2)
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["run"]()
_ww = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_carehome_west_wing.py"))
_ww["attach_west_wing"]()
_story = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_carehome_campaign.py"),
                        init_globals={"KIT": _ww})
_story["build_campaign"]()
# Jadalnia: seal only the south (laundry) doorway; east (spawn), north (porch/garden), west (Room 31 wing) stay open.
for _a in ACT.get_all_level_actors():
    if _a.get_actor_label().startswith(("WW_DiningSouth_Frame", "WW_ServiceSouth_Frame")):
        ACT.destroy_actor(_a)
box("JD_SealSouth", (-1795, -1060, 150), (250, 30, 300), MAT("painted_plaster_wall"))
box("JD_SealService", (-2970, -865, 150), (250, 30, 300), MAT("worn_plaster_wall"))
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["west_treatment"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["west_generic"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["polish"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["finish"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["fixes"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["intro_room"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["power_room"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["presence"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["closet"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["delivery_fix"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["radio_piano"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["fluid_task"]()
runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "dress_models.py"))["star_sky"]()
_story["check_story_gates"]()
for a in ACT.get_all_level_actors():
    for c in a.get_components_by_class(unreal.LightComponentBase):
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
if not les.save_current_level():
    raise RuntimeError(f"Could not save the care-home map {MAP}")
print("CH_BUILD saved", MAP, "chair_x", CHAIR_X)
