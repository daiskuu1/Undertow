"""Night-only dressing with real imported models. Every placement is bounds-checked against
everything placed before it; overlaps are skipped and logged (CH_MODELS CLASH), never stacked."""
import math
import unreal

ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EAL = unreal.EditorAssetLibrary
V = unreal.Vector
PLACED = []          # (label, minx, maxx, miny, maxy, minz, maxz)
CLASHES = []


def _mesh(name):
    for p in EAL.list_assets(f"/Game/CareHome/Props/{name}", recursive=False):
        a = unreal.load_asset(p)
        if isinstance(a, unreal.StaticMesh):
            return a
    return None


def _aabb(mesh, x, y, z, yaw, s):
    b = mesh.get_bounding_box()
    c, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    xs, ys = [], []
    for px in (b.min.x, b.max.x):
        for py in (b.min.y, b.max.y):
            xs.append(x + (px * c - py * sn) * s)
            ys.append(y + (px * sn + py * c) * s)
    return min(xs), max(xs), min(ys), max(ys), z + b.min.z * s, z + b.max.z * s


def place(label, name, x, y, z=0, yaw=0, scale=1.0, pitch=0, roll=0, solid=True, margin=2, allow_touch=()):
    mesh = _mesh(name)
    if not mesh:
        print(f"CH_MODELS MISSING {name}")
        return None
    box = _aabb(mesh, x, y, z, yaw, scale)
    NATURE = ("nettle", "moss", "fern", "grass", "root", "branch", "bark")
    if pitch == 0 and roll == 0 and not (not solid and any(w in name for w in NATURE)):  # nature may overlap
        for other in PLACED:
            if other[0] in allow_touch or any(w in other[0].lower() for w in NATURE):
                continue
            if (box[0] < other[2] - margin and box[1] > other[1] + margin and
                    box[2] < other[4] - margin and box[3] > other[3] + margin and
                    box[4] < other[6] - margin and box[5] > other[5] + margin):
                CLASHES.append((label, other[0]))
                print(f"CH_MODELS CLASH {label} vs {other[0]} (skipped)")
                return None
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(x, y, z),
                                   unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_label(f"MD_{label}")
    a.set_actor_scale3d(V(scale, scale, scale))
    if not solid:
        a.static_mesh_component.set_collision_profile_name("NoCollision")
    a.tags = list(a.tags) + [unreal.Name("UT_Care_NightOnly")]
    PLACED.append((label,) + box)
    return a


def common_room():
    # Window wall y=+450 (windows 0 and 3 shut); door at x=-200 on y=-450; chair at x=0, y~345.
    # Lane door->chair (x -260..60) stays empty.
    place("CR_WardrobeWin0", "painted_wooden_cabinet_02", -673, 405, yaw=180)       # tall wardrobe against shut window
    place("CR_ShelvesWin0", "painted_wooden_shelves", -580, 420, yaw=180, solid=False)
    place("CR_CommodeWin3", "GothicCommode_01", 307, 415, yaw=180)
    place("CR_DrawerWin3", "drawer_cabinet", 420, 418, yaw=172)
    place("CR_Sofa", "painted_wooden_sofa", -640, 60, yaw=-90)
    place("CR_Rocking", "Rockingchair_01", -520, -180, yaw=35)
    place("CR_SchoolChair", "SchoolChair_01", 520, -60, yaw=0, pitch=0, roll=88, solid=False)   # fallen
    place("CR_Monobloc", "plastic_monobloc_chair_01", 640, 200, yaw=200)
    place("CR_Bench", "painted_wooden_bench", 760, -330, yaw=90)
    place("CR_Shelf", "Shelf_01", -880, -300, yaw=90)
    place("CR_Books", "book_encyclopedia_set_01", -862, -330, z=74, yaw=90, solid=False)
    place("CR_Mirror", "ornate_mirror_01", 899, 100, z=170, yaw=-90, solid=False)
    for k, (x, y, yaw) in enumerate(((-760, 280, 10), (-700, 330, 70), (450, -220, 140))):
        place(f"CR_Box{k}", "cardboard_box_01", x, y, yaw=yaw)
    place("CR_Trash", "plastic_crate_01", 380, 300, yaw=25, solid=False)
    place("CR_Pot", "pot_enamel_01", 650, 160, z=0, yaw=40, solid=False)
    place("CR_Notes", "office_notepads", -300, 160, yaw=17, solid=False)
    # Nature creeping in under the broken windows and along the damp west wall.
    for k, (x, y, yaw, s) in enumerate(((-880, 380, 0, 1.0), (-880, 150, 20, 0.8), (880, 380, 180, 0.9),
                                        (-150, 430, 90, 0.6), (150, 430, 90, 0.6))):
        place(f"CR_Nettle{k}", "nettle_plant", x, y, yaw=yaw, scale=s * 1.3, solid=False)
    for k, (x, y, yaw) in enumerate(((-820, 400, 0), (820, 400, 180), (-400, 430, 0))):
        place(f"CR_Moss{k}", "moss_01", x, y, yaw=yaw, scale=3.0, solid=False)
    place("CR_Branches", "dry_branches_medium_01", 700, 300, yaw=60, solid=False)
    # Roots and ferns pushing in through the broken west breach and under the shut windows.
    place("CR_Roots", "root_cluster_01", -860, 200, yaw=90, scale=0.55, solid=False)
    place("CR_FernW", "fern_02", -820, 330, yaw=200, scale=0.8, solid=False)
    place("CR_FernE", "fern_02", 780, 360, yaw=20, scale=0.7, solid=False)
    for k, (x, y) in enumerate(((-300, 400), (250, 410), (-600, 0), (600, -200))):
        place(f"CR_Grass{k}", "grass_medium_01", x, y, yaw=k * 37, scale=0.12, solid=False)
    place("CR_Bark", "bark_debris_01", -700, 300, yaw=30, solid=False)
    # Lit growth: inside the lamp pools so the decay actually reads on camera.
    for k, (x, y, yaw) in enumerate(((180, 120, 30), (60, 250, 200), (-420, 40, 110), (300, -120, 300))):
        place(f"CR_MossLit{k}", "moss_01", x, y, yaw=yaw, scale=2.5, solid=False)
    for k, (x, y, yaw, s) in enumerate(((-60, 445, 0, 1.0), (330, 440, 160, 0.8), (-480, 440, 30, 0.9))):
        place(f"CR_NettleLit{k}", "nettle_plant", x, y, yaw=yaw, scale=s * 1.2, solid=False)
    for k, (x, y) in enumerate(((-100, -100), (120, -40), (380, 60), (-250, -220), (40, 180), (500, 120))):
        place(f"CR_GrassLit{k}", "grass_medium_01", x, y, yaw=k * 53, scale=0.12, solid=False)
    place("CR_FernLit", "fern_02", 420, 400, yaw=250, scale=0.75, solid=False)


SKINS = (  # label prefix -> decay instance; walls/floors/ceilings of the finished-map rooms only
    (("CR_Floor", "UT_Care_Corridor_Floor", "UT_Care_Entrance_Floor"), "MI_CH_DecayTerrazzo"),
    (("UT_Care_Room31_Floor",), "MI_CH_DecayWoodFloor"),
    (("UT_Care_Station_Floor",), "MI_CH_DecayLino"),
    (("CR_WallLeft", "CR_WallRight", "UT_Care_Corridor_S", "UT_Care_Room31_WallS", "UT_Care_Room31_WallE",
      "UT_Care_Room31_WallW"), "MI_CH_DecayWallDamp"),
    (("CR_WallBack", "UT_Care_Entrance_Wall", "UT_Care_Station_Wall", "CR_SeaLintel", "CR_SeaSill", "CR_Pier", "CR_Reveal"), "MI_CH_DecayWall"),
    (("CR_DoorLintel", "UT_Care_Corridor_R31Lintel", "UT_Care_Station_Lintel"), "MI_CH_DecayWallDamp"),
    (("CR_Ceiling", "UT_Care_Corridor_Ceil", "UT_Care_Room31_Ceil", "UT_Care_Entrance_Ceil"), "MI_CH_DecayCeiling"),
)


def decay_skins():
    """Night-only copy of each surface, pushed 0.4 cm toward the room, wearing the decay material."""
    n = 0
    for a in list(ACT.get_all_level_actors()):
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        lab = a.get_actor_label()
        mat = next((m for pre, m in SKINS if lab.startswith(pre)), None)
        if not mat or "Wains" in lab or "Rail" in lab:
            continue
        o, e = a.get_actor_bounds(False)
        s = a.get_actor_scale3d()
        thin = min((e.x, "x"), (e.y, "y"), (e.z, "z"))[1]
        off = V(0, 0, 0.4 if "Floor" in lab else (-0.4 if "Ceil" in lab else 0))
        grow = V(s.x + (0.012 if thin == "x" else 0), s.y + (0.012 if thin == "y" else 0),
                 s.z + (0.012 if thin == "z" else 0))   # 1.2 cm thicker: covers both faces of the box
        sk = ACT.spawn_actor_from_class(unreal.StaticMeshActor, a.get_actor_location() + off, a.get_actor_rotation())
        sk.static_mesh_component.set_static_mesh(a.static_mesh_component.static_mesh)
        sk.set_actor_scale3d(grow)
        sk.static_mesh_component.set_material(0, unreal.load_asset(f"/Game/CareHome/Materials/{mat}"))
        sk.static_mesh_component.set_collision_profile_name("NoCollision")
        sk.set_actor_label(f"MD_Skin_{lab}")
        sk.tags = list(sk.tags) + [unreal.Name("UT_Care_NightOnly")]
        n += 1
    print(f"CH_MODELS skins={n}")


def wake_chair():
    """Empty wheelchair waiting in front of the wake-up spot (Start_ByChair at (-20, 230), looking -Y)."""
    place("CR_Wheelchair", "wheelchair_01", -20, 95, yaw=0, solid=False)


def corridor():
    """Corridor x -900..900, centre y -610, walls y -740 (south, doors at x -500 / 600) and -480 (north).
    Furniture hugs the walls; a 130 cm lane down the middle stays clear for the campaign route."""
    N, S = -495, -725
    place("CO_Cabinet2", "painted_wooden_cabinet_02", -760, N - 10, yaw=180)
    place("CO_Bench", "painted_wooden_bench", 470, N - 5, yaw=180)
    place("CO_Cabinet", "painted_wooden_cabinet", 250, N - 10, yaw=180)
    place("CO_ChairS", "painted_wooden_chair_01", -150, S + 20, yaw=80)
    place("CO_Drawer", "drawer_cabinet", 150, S + 10, yaw=0)
    place("CO_Boxes0", "cardboard_box_01", 820, N - 20, yaw=15)
    place("CO_Boxes1", "cardboard_box_01", 800, S + 25, yaw=-30)
    place("CO_FallenChair", "SchoolChair_01", 380, -600, roll=88, yaw=40, solid=False)
    place("CO_Notes", "office_notepads", -320, -640, yaw=33, solid=False)
    place("CO_Pot", "pot_enamel_01", 50, N - 15, yaw=10, solid=False)
    for k, (x, y, yaw) in enumerate(((-850, -560, 0), (0, -700, 90), (450, -500, 200))):
        place(f"CO_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.5, solid=False)
    for k, (x, y, yaw) in enumerate(((-860, N - 5, 30), (720, S + 10, 200), (-300, N - 5, 100))):
        place(f"CO_Nettle{k}", "nettle_plant", x, y, yaw=yaw, scale=1.2, solid=False)
    place("CO_Branches", "dry_branches_medium_01", -880, -700, yaw=70, solid=False)


def station():
    """Nurses' station x -740..-260, y -1270..-770 (door on the north side at x -500); desk at (-500,-1080)."""
    place("ST_FallenChair", "SchoolChair_01", -340, -900, roll=88, yaw=-30, solid=False)
    place("ST_Box0", "cardboard_box_01", -690, -820, yaw=25)
    place("ST_Box1", "cardboard_box_01", -310, -1230, yaw=-15)
    place("ST_Crate", "plastic_crate_01", -700, -960, yaw=70, solid=False)
    place("ST_Notes0", "office_notepads", -560, -880, yaw=40, solid=False)
    place("ST_Notes1", "office_notepads", -420, -960, yaw=-65, solid=False)
    place("ST_Books", "book_encyclopedia_set_01", -650, -1150, yaw=10, solid=False)
    for k, (x, y, yaw) in enumerate(((-720, -1250, 0), (-280, -800, 180), (-700, -820, 90))):
        place(f"ST_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.5, solid=False)
    for k, (x, y, yaw) in enumerate(((-725, -1100, 20), (-275, -1000, 200))):
        place(f"ST_Fern{k}", "fern_02", x, y, yaw=yaw, scale=0.6, solid=False)
    place("ST_Branches", "dry_branches_medium_01", -300, -1250, yaw=130, solid=False)


def entrance():
    """Entrance x 900..1600, y -910..-310; counter on the north side (y -440); door east at x 1600.
    Dressing hugs the south wall (y < -700); the lane along y -610 to the door stays clear."""
    S = -890
    place("EN_Bench", "painted_wooden_bench", 1150, S + 25, yaw=0)
    place("EN_Box0", "cardboard_box_01", 980, S + 30, yaw=20)
    place("EN_Box1", "cardboard_box_01", 1450, S + 35, yaw=-35)
    place("EN_FallenChair", "SchoolChair_01", 1300, -760, roll=88, yaw=110, solid=False)
    place("EN_Notes", "office_notepads", 1080, -700, yaw=-20, solid=False)
    for k, (x, y, yaw) in enumerate(((930, -880, 0), (1560, -880, 180), (1560, -340, 90))):
        place(f"EN_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.5, solid=False)
    for k, (x, y, yaw) in enumerate(((1580, -800, 200), (1580, -420, 160), (925, -760, 30))):
        place(f"EN_Nettle{k}", "nettle_plant", x, y, yaw=yaw, scale=1.2, solid=False)
    place("EN_Fern", "fern_02", 1240, S + 15, yaw=10, scale=0.6, solid=False)
    place("EN_Branches", "dry_branches_medium_01", 1540, -620, yaw=80, solid=False)


def room31():
    """Room 31 x 390..810, y -1220..-770, door north at x 600. Keep the lane door -> cabinet letter (435,-955) clear."""
    place("R31_Wardrobe", "painted_wooden_cabinet_02", 785, -840, yaw=-90)
    place("R31_Box0", "cardboard_box_01", 420, -1190, yaw=15)
    place("R31_Box1", "cardboard_box_01", 470, -1195, yaw=-25)
    place("R31_Crate", "plastic_crate_01", 780, -1000, yaw=60, solid=False)
    place("R31_Books", "book_encyclopedia_set_01", 520, -1130, yaw=80, solid=False)
    place("R31_Notes", "office_notepads", 660, -1010, yaw=-35, solid=False)
    place("R31_Pot", "pot_enamel_01", 410, -1100, yaw=20, solid=False)
    for k, (x, y, yaw) in enumerate(((400, -1210, 0), (800, -1210, 90), (800, -790, 180), (400, -790, 270))):
        place(f"R31_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.5, solid=False)
    for k, (x, y, yaw) in enumerate(((395, -1150, 20), (805, -1080, 200), (520, -1215, 100))):
        place(f"R31_Nettle{k}", "nettle_plant", x, y, yaw=yaw, scale=1.2, solid=False)
    place("R31_Fern", "fern_02", 795, -1180, yaw=230, scale=0.6, solid=False)
    place("R31_Roots", "root_cluster_01", 805, -950, yaw=90, scale=0.5, solid=False)
    place("R31_Branches", "dry_branches_medium_01", 450, -1215, yaw=10, solid=False)
    # Corridor stretch outside Room 31: crate, growth and paper drifting out of the doorway.
    place("CO_R31Crate", "plastic_crate_01", 720, -720, yaw=30, solid=False)
    place("CO_R31Notes", "office_notepads", 560, -700, yaw=50, solid=False)
    for k, (x, y, yaw) in enumerate(((680, -730, 0), (520, -490, 180), (760, -495, 90))):
        place(f"CO_R31Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.2, solid=False)
    place("CO_R31Nettle", "nettle_plant", 740, -495, yaw=210, scale=1.2, solid=False)
    place("CO_R31Fern", "fern_02", 460, -725, yaw=40, scale=0.55, solid=False)


def run():
    decay_skins()
    common_room()
    wake_chair()
    corridor()
    station()
    entrance()
    room31()
    print(f"CH_MODELS placed={len(PLACED)} clashes={len(CLASHES)}")


WW_SKINS = (
    (("WW_Dining_Floor", "WW_Connector_Floor"), "MI_CH_DecayTerrazzo"),
    (("WW_Service_Floor", "WW_ServiceReturn_Floor"), "MI_CH_DecayLino"),
    (("WW_DiningEast", "WW_DiningWest", "WW_DiningSouth", "WW_DiningNorth", "WW_Connector"), "MI_CH_DecayWallDamp"),
    (("WW_ServiceNorth", "WW_ServiceSouth", "WW_ServiceWest", "WW_ServiceReturn"), "MI_CH_DecayWall"),
    (("WW_Dining_Ceiling", "WW_Connector_Ceiling", "WW_Service_Ceiling", "WW_ServiceReturn_Ceiling"), "MI_CH_DecayCeiling"),
)


def _ww_lamp(label, x, y, h=300, dead=False):
    for name, z in (("hanging_industrial_lamp", h), ("lightbulb_01", h - 70)):
        a = place(f"{label}_{name}", name, x, y, z=z, solid=False)
        if a and name.startswith("hanging"):
            a.set_actor_scale3d(V(1, 1, 0.55))
    s = ACT.spawn_actor_from_class(unreal.SpotLight, V(x, y, h - 64), unreal.Rotator(pitch=-90, yaw=0, roll=0))
    s.set_actor_label(label)
    c = s.get_component_by_class(unreal.SpotLightComponent)
    c.set_editor_property("intensity", 0.0 if dead else 45.0)
    c.set_editor_property("light_color", unreal.Color(r=214, g=208, b=188, a=255))
    c.set_editor_property("inner_cone_angle", 18.0)
    c.set_editor_property("outer_cone_angle", 64.0)
    c.set_editor_property("attenuation_radius", 750.0)
    c.set_editor_property("source_radius", 4.0)
    g = ACT.spawn_actor_from_class(unreal.PointLight, V(x, y, h - 60), unreal.Rotator())
    g.set_actor_label(label + "_Glow")
    gc = g.get_component_by_class(unreal.PointLightComponent)
    gc.set_editor_property("intensity", 0.0 if dead else 5.0)
    gc.set_editor_property("light_color", unreal.Color(r=200, g=198, b=186, a=255))
    gc.set_editor_property("attenuation_radius", 550.0)
    gc.set_cast_shadows(False)


def west_treatment():
    """Runs after the west wing is attached: decay, pendant lamps and dressing for connector, jadalnia, service room."""
    n = 0
    for a in list(ACT.get_all_level_actors()):
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        lab = a.get_actor_label()
        if "Frame" in lab or "Rail" in lab or "Tube" in lab:
            continue
        mat = next((m for pre, m in WW_SKINS if lab.startswith(pre)), None)
        if not mat:
            continue
        o, e = a.get_actor_bounds(False)
        s = a.get_actor_scale3d()
        thin = min((e.x, "x"), (e.y, "y"), (e.z, "z"))[1]
        off = V(0, 0, 0.4 if "Floor" in lab else (-0.4 if "Ceil" in lab else 0))
        grow = V(s.x + (0.012 if thin == "x" else 0), s.y + (0.012 if thin == "y" else 0),
                 s.z + (0.012 if thin == "z" else 0))
        sk = ACT.spawn_actor_from_class(unreal.StaticMeshActor, a.get_actor_location() + off, a.get_actor_rotation())
        sk.static_mesh_component.set_static_mesh(a.static_mesh_component.static_mesh)
        sk.set_actor_scale3d(grow)
        sk.static_mesh_component.set_material(0, unreal.load_asset(f"/Game/CareHome/Materials/{mat}"))
        sk.static_mesh_component.set_collision_profile_name("NoCollision")
        sk.set_actor_label(f"MD_Skin_{lab}")
        sk.tags = list(sk.tags) + [unreal.Name("UT_Care_NightOnly")]
        n += 1
    for a in list(ACT.get_all_level_actors()):
        if a.get_actor_label().startswith(("WW_DiningTube", "WW_DiningPool", "WW_ConnectorLight", "WW_ServiceSpill")):
            ACT.destroy_actor(a)
    for i, x in enumerate((-1510, -1900, -2280)):
        _ww_lamp(f"JD_Lamp{i}", x, -610, dead=(i == 1))
    _ww_lamp("JD_ConnLamp", -1080, -610)
    _ww_lamp("JD_ServLamp", -2950, -620)
    place("JD_Box0", "cardboard_box_01", -1300, -1010, yaw=20)
    place("JD_Box1", "cardboard_box_01", -2430, -980, yaw=-30)
    place("JD_Crate", "plastic_crate_01", -2440, -260, yaw=40, solid=False)
    place("JD_FallenChair", "SchoolChair_01", -1700, -470, roll=88, yaw=70, solid=False)
    place("JD_Notes0", "office_notepads", -2050, -700, yaw=25, solid=False)
    place("JD_Notes1", "office_notepads", -1350, -560, yaw=-50, solid=False)
    place("JD_Pot", "pot_enamel_01", -2100, -1015, yaw=10, solid=False)
    place("JD_Books", "book_encyclopedia_set_01", -2440, -420, yaw=90, solid=False)
    for k, (x, y, yaw) in enumerate(((-1270, -1030, 0), (-2460, -1030, 90), (-2460, -210, 180),
                                     (-1270, -210, 270), (-1900, -1030, 40), (-2000, -210, 200))):
        place(f"JD_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.6, solid=False)
    for k, (x, y, yaw) in enumerate(((-1260, -950, 20), (-2470, -900, 200), (-2470, -300, 160), (-1600, -1040, 90))):
        place(f"JD_Nettle{k}", "nettle_plant", x, y, yaw=yaw, scale=1.2, solid=False)
    place("JD_Fern0", "fern_02", -1265, -300, yaw=30, scale=0.6, solid=False)
    place("JD_Fern1", "fern_02", -2465, -1000, yaw=220, scale=0.6, solid=False)
    place("JD_Roots", "root_cluster_01", -1250, -1000, yaw=0, scale=0.5, solid=False)
    place("JD_Branches", "dry_branches_medium_01", -2300, -1020, yaw=15, solid=False)
    place("SV_Box", "cardboard_box_01", -2560, -420, yaw=15)
    place("SV_Notes", "office_notepads", -2700, -650, yaw=40, solid=False)
    for k, (x, y, yaw) in enumerate(((-2520, -840, 0), (-3190, -410, 180), (-3190, -840, 90))):
        place(f"SV_Moss{k}", "moss_01", x, y, yaw=yaw, scale=2.4, solid=False)
    place("SV_Nettle", "nettle_plant", -2520, -420, yaw=210, scale=1.2, solid=False)
    place("SV_Fern", "fern_02", -3180, -770, yaw=40, scale=0.55, solid=False)
    place("CN_Moss", "moss_01", -1150, -735, yaw=0, scale=2.2, solid=False)
    place("CN_Nettle", "nettle_plant", -980, -490, yaw=180, scale=1.1, solid=False)
    print(f"CH_WEST skins={n} placed={len(PLACED)} clashes={len(CLASHES)}")


def west_generic():
    """Every remaining WW_ room: decay skins, pendant lamps instead of flat lights, corner growth."""
    import random
    rnd = random.Random(31)
    done = {a.get_actor_label()[8:] for a in ACT.get_all_level_actors() if a.get_actor_label().startswith("MD_Skin_")}
    n = 0
    floors = []
    for a in list(ACT.get_all_level_actors()):
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        lab = a.get_actor_label()
        if not lab.startswith("WW_") or lab in done or "Frame" in lab:
            continue
        kind = "Floor" if lab.endswith("_Floor") else "Ceil" if lab.endswith("_Ceiling") else \
            "Wall" if lab.endswith(("_Last", "_Pier0", "_Pier1", "_Lintel0", "_Lintel1")) else None
        if not kind:
            continue
        mat = {"Floor": "MI_CH_DecayTerrazzo", "Ceil": "MI_CH_DecayCeiling"}.get(kind) or \
            ("MI_CH_DecayWallDamp" if rnd.random() < 0.5 else "MI_CH_DecayWall")
        o, e = a.get_actor_bounds(False)
        s = a.get_actor_scale3d()
        thin = min((e.x, "x"), (e.y, "y"), (e.z, "z"))[1]
        off = V(0, 0, 0.4 if kind == "Floor" else (-0.4 if kind == "Ceil" else 0))
        grow = V(s.x + (0.012 if thin == "x" else 0), s.y + (0.012 if thin == "y" else 0),
                 s.z + (0.012 if thin == "z" else 0))
        sk = ACT.spawn_actor_from_class(unreal.StaticMeshActor, a.get_actor_location() + off, a.get_actor_rotation())
        sk.static_mesh_component.set_static_mesh(a.static_mesh_component.static_mesh)
        sk.set_actor_scale3d(grow)
        sk.static_mesh_component.set_material(0, unreal.load_asset(f"/Game/CareHome/Materials/{mat}"))
        sk.static_mesh_component.set_collision_profile_name("NoCollision")
        sk.set_actor_label(f"MD_Skin_{lab}")
        n += 1
        if kind == "Floor":
            floors.append((lab, o, e))
    # Flat rect lights -> pendants (indoor rooms only: skip garden/glasshouse/woodland sky lights).
    lamps = 0
    for a in list(ACT.get_all_level_actors()):
        lab = a.get_actor_label()
        if lab.startswith("WW_") and isinstance(a, unreal.RectLight) and not any(
                k in lab for k in ("Garden", "Glass", "Wood", "Moon", "Sky", "Desk", "Ledger")):
            p = a.get_actor_location()
            ACT.destroy_actor(a)
            _ww_lamp(f"WG_Lamp{lamps}", p.x, p.y, dead=(rnd.random() < 0.25))
            lamps += 1
    for a in list(ACT.get_all_level_actors()):
        if a.get_actor_label().startswith("WW_") and "fluorescent" in str(
                getattr(getattr(a, "static_mesh_component", None), "static_mesh", "")).lower():
            ACT.destroy_actor(a)
    # Corner growth + scattered paper per floor.
    for k, (lab, o, e) in enumerate(floors):
        if e.x < 120 or e.y < 120:
            continue
        for j, (sx, sy) in enumerate(((-1, -1), (1, -1), (1, 1), (-1, 1))):
            x, y = o.x + sx * (e.x - 35), o.y + sy * (e.y - 35)
            pick = rnd.random()
            if pick < 0.45:
                place(f"WG_Moss{k}_{j}", "moss_01", x, y, yaw=rnd.uniform(0, 360), scale=2.4, solid=False)
            elif pick < 0.75:
                place(f"WG_Nettle{k}_{j}", "nettle_plant", x, y, yaw=rnd.uniform(0, 360), scale=1.1, solid=False)
            elif pick < 0.9:
                place(f"WG_Fern{k}_{j}", "fern_02", x, y, yaw=rnd.uniform(0, 360), scale=0.55, solid=False)
        place(f"WG_Notes{k}", "office_notepads", o.x + rnd.uniform(-e.x, e.x) * 0.4,
              o.y + rnd.uniform(-e.y, e.y) * 0.4, yaw=rnd.uniform(0, 360), solid=False)
    print(f"CH_WESTGEN skins={n} lamps={lamps} floors={len(floors)}")


def _biggest(name):
    best, vol = None, -1
    for p in EAL.list_assets(f"/Game/CareHome/Props/{name}", recursive=False):
        a = unreal.load_asset(p)
        if isinstance(a, unreal.StaticMesh):
            b = a.get_bounding_box(); v = (b.max.x - b.min.x) * (b.max.y - b.min.y) * (b.max.z - b.min.z)
            if v > vol: best, vol = a, v
    return best


def _ground(a, z=0):
    o, e = a.get_actor_bounds(False)
    a.set_actor_location(a.get_actor_location() + V(0, 0, z - (o.z - e.z)), False, True)


def _spawn(label, mesh, x, y, z=0, yaw=0, pitch=0, roll=0, s=1.0, solid=True, mat=None):
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_scale3d(V(s, s, s) if not isinstance(s, tuple) else V(*s))
    a.set_actor_label(label)
    if mat:
        for i in range(a.static_mesh_component.get_num_materials()):
            a.static_mesh_component.set_material(i, mat)
    if not solid:
        a.static_mesh_component.set_collision_profile_name("NoCollision")
    return a


def _mat(n):
    return unreal.load_asset(f"/Game/CareHome/Materials/{n}")


def _setmat(a, m):
    c = a.static_mesh_component
    for i in range(c.get_num_materials()):
        c.set_material(i, m)


def _flicker_mis():
    tools = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary
    base = "/Game/CareHome/Materials/M_CH_FlickerSlow"
    if EAL.does_asset_exist(base):
        EAL.delete_asset(base)
    m = tools.create_asset("M_CH_FlickerSlow", "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    tm = MEL.create_material_expression(m, unreal.MaterialExpressionTime, -700, 0)
    sd = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 150)
    sd.set_editor_property("parameter_name", "Seed")
    cu = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 0)
    cu.set_editor_property("code", """
struct FL {
 float h(float x){return frac(sin(x*91.7+3.1)*43758.5453);}
 float n(float x){float i=floor(x),f=frac(x);f=f*f*(3-2*f);return lerp(h(i),h(i+1),f);}
};
FL z;
float P=10.0+z.h(S)*10.0;
float u=T+S*37.0;
float c=floor(u/P);
float t=frac(u/P);
float a=0.10+0.12*z.h(c*3.1+S);
float b=a+0.22+0.25*z.h(c*5.7+S);
float d=b+0.06+0.08*z.h(c*7.3+S);
float fl=step(0.42,z.n(u*4.5));
float v=0.85+0.15*z.n(u*0.7);
if(t<a) v=fl*(0.6+0.4*z.n(u*2.0));
else if(t<b) v=0.0;
else if(t<d) v=fl;
return v;""")
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ins = [unreal.CustomInput(), unreal.CustomInput()]
    ins[0].set_editor_property("input_name", "T"); ins[1].set_editor_property("input_name", "S")
    cu.set_editor_property("inputs", ins)
    MEL.connect_material_expressions(tm, "", cu, "T"); MEL.connect_material_expressions(sd, "", cu, "S")
    MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m); EAL.save_loaded_asset(m)
    out = []
    for i in range(8):
        p = f"/Game/CareHome/Materials/MI_CH_Flicker{i}"
        if EAL.does_asset_exist(p):
            EAL.delete_asset(p)
        mi = tools.create_asset(f"MI_CH_Flicker{i}", "/Game/CareHome/Materials", unreal.MaterialInstanceConstant,
                                unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        MEL.set_material_instance_scalar_parameter_value(mi, "Seed", i * 1.37 + 0.5)
        EAL.save_loaded_asset(mi)
        out.append(mi)
    return out


def polish():
    import random
    rnd = random.Random(77)
    acts = list(ACT.get_all_level_actors())
    lab = lambda a: a.get_actor_label()
    decay_wood, decay_wall, damp = _mat("MI_CH_DecayWoodFloor"), _mat("MI_CH_DecayWall"), _mat("MI_CH_DecayWallDamp")
    black = unreal.load_asset("/Game/Environment/Staging/M_BlackRubber")
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    kill = ("WW_LaundryDoorSign", "WW_ServiceShortcutSign", "AB_CR_CeilingSlab", "UT_Care_Corridor_Wains",
            "UT_Care_Corridor_Rail", "WW_GardenPlant", "WW_GlasshousePot", "WW_DiningPlant",
            "EXT_MoonDisc", "EXT_MoonGlitter", "WW_LedgerLight", "WW_GlasshouseDeskLight", "WW_SignalLowPool",
            "WW_SignalHighPool", "WW_SignalMidPool", "WW_DeskPool")
    for a in acts:
        if lab(a).startswith(kill):
            ACT.destroy_actor(a)
    acts = [a for a in ACT.get_all_level_actors()]
    # Signs: pull text off the wall so skins don't swallow it.
    for a in acts:
        if isinstance(a, unreal.TextRenderActor) and lab(a).startswith("WW_"):
            a.set_actor_location(a.get_actor_location() + a.get_actor_forward_vector() * 4.0, False, True)
    # Clocks facing into their rooms (mesh face points +Y).
    for name, yaw in (("WW_DiningClock", 90), ("WW_ServiceClock", 180), ("WW_EchoClock", 180), ("WW_WaitingClock", 180)):
        for a in acts:
            if lab(a) == name:
                a.set_actor_rotation(unreal.Rotator(yaw=yaw), True)
    # Materials: aged wood on furniture/frames, decayed plaster on every bare/white wall piece.
    old = ("round_wooden_table", "painted_wooden_chair", "painted_wooden_nightstand", "side_table", "GreenChair")
    for a in acts:
        if not isinstance(a, unreal.StaticMeshActor) or not a.static_mesh_component.static_mesh:
            continue
        l, mn = lab(a), a.static_mesh_component.static_mesh.get_name()
        m0 = a.static_mesh_component.get_material(0)
        mp = m0.get_path_name().lower() if m0 else ""
        if any(k in mn for k in old) or l.startswith(("WW_RecorderDesk", "WW_Bench", "UT_Care_Station_Board", "WW_DiningServingShelf")):
            _setmat(a, decay_wood)
        elif "_Frame" in l and (l.startswith("WW_") or l.startswith("UT_Care")):
            _setmat(a, decay_wood)
        elif l.startswith(("JD_Seal", "UT_Care_Entrance_WallE")):
            _setmat(a, damp)
        elif l.startswith("WW_Garden") and not l.startswith("WW_GardenExterior") and "Floor" not in l:
            _setmat(a, damp)
        elif l.startswith("WW_") and ("plaster" in mp or "white" in mp):
            _setmat(a, decay_wall)
    # Jadalnia broken down: knock over ~40% of the chairs, skew tables.
    for a in acts:
        if lab(a).startswith("WW_DiningChair") and rnd.random() < 0.4:
            r = a.get_actor_rotation()
            a.set_actor_rotation(unreal.Rotator(roll=86, pitch=0, yaw=r.yaw + rnd.uniform(-40, 40)), True)
            _ground(a, 0)
        elif lab(a).startswith("WW_DiningTable"):
            r = a.get_actor_rotation()
            a.set_actor_rotation(unreal.Rotator(roll=rnd.uniform(-3, 3), pitch=rnd.uniform(-3, 3), yaw=r.yaw + rnd.uniform(-25, 25)), True)
    # Waiting room: drop floating lights, one pendant in the middle.
    for a in acts:
        if "WG_Lamp" in lab(a) or lab(a).startswith("WW_WaitingLamp"):
            p = a.get_actor_location()
            if abs(p.x + 3050) < 900 and abs(p.y - 3400) < 450:
                ACT.destroy_actor(a)
    _ww_lamp("JD_WaitLamp", -3050, 3400)
    # Porch: iron gate, one leaf sagging, chained shut; boulder in front.
    leaf = _biggest("large_iron_gate")
    if leaf:
        g1 = _spawn("PL_GateA", leaf, -2260, 955, yaw=0, s=0.82); _ground(g1)
        g2 = _spawn("PL_GateB", leaf, -2140, 960, yaw=180, roll=7, s=0.82); _ground(g2, -4)
    place("PL_Boulder", "boulder_01", -2080, 905, yaw=40, scale=0.45, solid=False)
    # Szklarnia: roof collapse fills the doorway completely.
    _spawn("PL_SzkOcc", cube, -2200, 1250, 140, s=(2.6, 0.5, 2.9), mat=black)
    rocks = _biggest("coast_rocks_05")
    if rocks:
        r1 = _spawn("PL_SzkRubble", rocks, -2200, 1210, yaw=20, s=(0.85, 0.35, 1.6)); _ground(r1, -10)
    for i, (x, z, s) in enumerate(((-2290, 0, .5), (-2110, 0, .55), (-2200, 120, .45), (-2250, 190, .35), (-2150, 210, .3))):
        b = _spawn(f"PL_SzkBoulder{i}", _biggest("boulder_01"), x, 1205, z, yaw=rnd.uniform(0, 360), s=s)
    for i in range(4):
        _spawn(f"PL_SzkBeam{i}", cube, -2200 + rnd.uniform(-90, 90), 1190, 60 + i * 55, yaw=rnd.uniform(-30, 30),
               pitch=rnd.uniform(-35, 35), s=(2.4, 0.14, 0.12), mat=decay_wood, solid=False)
    # Garden: wilted growth instead of fresh pots, nature climbing the walls.
    for i, (x, y, w, d) in enumerate(((-2180, 170, 275, 300), (-1470, 340, 230, 290), (-1850, 755, 485, 215))):
        for j in range(5):
            px, py = x + rnd.uniform(-w * .35, w * .35), y + rnd.uniform(-d * .35, d * .35)
            nm = ("nettle_plant", "fern_02", "dry_branches_medium_01")[j % 3]
            place(f"PL_Bed{i}_{j}", nm, px, py, z=56, yaw=rnd.uniform(0, 360),
                  scale={"nettle_plant": 1.1, "fern_02": .5, "dry_branches_medium_01": .8}[nm], solid=False)
    for i in range(18):
        side = i % 3
        x, y = ((-2350, rnd.uniform(-150, 940)), (-1285, rnd.uniform(-150, 940)), (rnd.uniform(-2350, -1290), 940))[side]
        place(f"PL_WallMoss{i}", "moss_01" if i % 2 else "nettle_plant", x, y, yaw=rnd.uniform(0, 360),
              scale=3.0 if i % 2 else 1.3, solid=False)
    # Keep the fallen trunk along the shoulder of the return path.
    t2 = _biggest("dead_tree_trunk_02")
    if t2:
        tr = _spawn("PL_FallenTree", t2, -4820, 650, yaw=88, s=1.05, solid=False); _ground(tr, -8)
    t1 = _biggest("dead_tree_trunk")
    if t1:
        lg = _spawn("PL_FallenLog", t1, -4795, 790, yaw=82, s=0.85, solid=False); _ground(lg, -5)
    for i, (x, y, s) in enumerate(((-4800, 600, .5), (-4470, 700, .45), (-4700, 880, .35))):
        b = _spawn(f"PL_PathRock{i}", _biggest("boulder_01"), x, y, yaw=rnd.uniform(0, 360), s=s, solid=False); _ground(b, -15)
    for i in range(7):
        _spawn(f"PL_PathCrack{i}", cube, -4635 + rnd.uniform(-180, 180), 820 + i * 70, -9.5, yaw=rnd.uniform(-60, 60),
               s=(rnd.uniform(0.8, 2.2), rnd.uniform(0.05, 0.18), 0.02), mat=black, solid=False)
        place(f"PL_PathMoss{i}", "moss_01", -4635 + rnd.uniform(-200, 200), 650 + i * 90, yaw=rnd.uniform(0, 360),
              scale=2.4, solid=False)
    # Trees: dead trunks instead of low-poly green pines.
    for a in ACT.get_all_level_actors():
        if isinstance(a, unreal.StaticMeshActor) and a.static_mesh_component.static_mesh and \
                "TitlePine" in a.static_mesh_component.static_mesh.get_name() and t1:
            a.static_mesh_component.set_static_mesh(t1)
            for i in range(a.static_mesh_component.get_num_materials()):
                a.static_mesh_component.set_material(i, t1.get_material(i))
            s = rnd.uniform(1.6, 2.6)
            a.set_actor_scale3d(V(s, s, s))
            a.set_actor_rotation(unreal.Rotator(pitch=rnd.uniform(80, 95), yaw=rnd.uniform(0, 360), roll=0), True)
            _ground(a, -15)
    # Pitch black sky.
    for a in ACT.get_all_level_actors():
        if lab(a) == "EXT_SkyWall":
            _setmat(a, black)
        if isinstance(a, unreal.ExponentialHeightFog):
            fc = a.get_component_by_class(unreal.ExponentialHeightFogComponent)
            for prop, val in (("fog_inscattering_luminance", unreal.LinearColor(0, 0, 0, 1)),
                              ("fog_inscattering_color", unreal.LinearColor(0, 0, 0, 1))):
                try:
                    fc.set_editor_property(prop, val)
                except Exception:
                    pass
    # Lights: only two steady; ~40% dead; the rest slow flicker / off / flicker cycles.
    mis = _flicker_mis()
    skip = ("Moon", "Sky", "Beam", "Rim", "Bounce", "Key", "Fill", "EXT", "Window", "Glow", "Spill", "Wash", "Path")
    keep = ("CR_Fluor0", "UT_Care_Corridor_Light0")
    fates = {}
    stats = [0, 0, 0]
    for a in ACT.get_all_level_actors():
        c = a.get_component_by_class(unreal.LightComponent)
        if not c or isinstance(a, unreal.DirectionalLight) or any(k in lab(a) for k in skip):
            continue
        p = a.get_actor_location()
        if lab(a) in keep:
            fate = "on"
        else:
            fate = "dead" if rnd.random() < 0.4 else rnd.randrange(8)
        fates[(round(p.x / 20), round(p.y / 20))] = fate
        if fate == "dead":
            c.set_editor_property("intensity", 0.0); stats[1] += 1
        elif fate == "on":
            stats[0] += 1
        else:
            c.set_editor_property("light_function_material", mis[fate]); stats[2] += 1
    for a in ACT.get_all_level_actors():
        if "Glow" not in lab(a):
            continue
        c = a.get_component_by_class(unreal.LightComponent)
        p = a.get_actor_location()
        fate = fates.get((round(p.x / 20), round(p.y / 20)))
        if fate == "dead":
            c.set_editor_property("intensity", 0.0)
        elif isinstance(fate, int):
            c.set_editor_property("light_function_material", mis[fate])
    print(f"CH_POLISH lights steady={stats[0]} dead={stats[1]} flicker={stats[2]}")

def finish():
    """Moss inside and outside along wall bases and up walls, plus doorway skin-clipping fix."""
    import random
    rnd = random.Random(909)
    MEL = unreal.MaterialEditingLibrary
    # Stronger nature in every wall/floor decay instance (moss creeping in everywhere).
    for n, na in (("MI_CH_DecayWall", 0.6), ("MI_CH_DecayWallDamp", 0.85), ("MI_CH_DecayTerrazzo", 0.6),
                  ("MI_CH_DecayLino", 0.55), ("MI_CH_DecayWoodFloor", 0.5)):
        mi = unreal.load_asset(f"/Game/CareHome/Materials/{n}")
        if mi:
            MEL.set_material_instance_scalar_parameter_value(mi, "NatureAmt", na)
            EAL.save_loaded_asset(mi)
    # Clipping: skins only thicken through the wall, never past its ends; frames get a little proud of the wall.
    for a in list(ACT.get_all_level_actors()):
        l = a.get_actor_label()
        if l.startswith("MD_Skin_") and "Floor" not in l and "Ceil" not in l:
            s = a.get_actor_scale3d()
            o, e = a.get_actor_bounds(False)
            thin = min((e.x, "x"), (e.y, "y"))[1]
            a.set_actor_scale3d(V(s.x * (1 if thin == "x" else 0.985), s.y * (1 if thin == "y" else 0.985), s.z * 0.99))
        elif "_Frame" in l or "Casing" in l or "DoorFrame" in l:
            s = a.get_actor_scale3d()
            o, e = a.get_actor_bounds(False)
            if e.x < e.y:
                a.set_actor_scale3d(V(s.x * 1.6, s.y, s.z))
            else:
                a.set_actor_scale3d(V(s.x, s.y * 1.6, s.z))
    # Growth along the base of every wall piece, inside and outside (both faces).
    n = 0
    for a in list(ACT.get_all_level_actors()):
        l = a.get_actor_label()
        if not isinstance(a, unreal.StaticMeshActor) or l.startswith(("MD_", "PL_", "JD_", "WG_")):
            continue
        if not any(k in l for k in ("Wall", "_Last", "_Pier", "Garden", "Foundation", "Seal", "_S", "Path")):
            continue
        o, e = a.get_actor_bounds(False)
        if e.z < 40 or o.z - e.z > 30:
            continue
        along_x = e.x > e.y
        length, thick = (e.x, e.y) if along_x else (e.y, e.x)
        if length < 60 or thick > 40:
            continue
        for k in range(max(1, int(length * 2 / 260))):
            t = rnd.uniform(-length + 30, length - 30)
            side = rnd.choice((-1, 1))
            x = o.x + (t if along_x else side * (thick + 12))
            y = o.y + (side * (thick + 12) if along_x else t)
            r = rnd.random()
            if r < 0.5:
                place(f"FN_Moss{n}", "moss_01", x, y, yaw=rnd.uniform(0, 360), scale=rnd.uniform(2.2, 3.4), solid=False)
            elif r < 0.8:
                place(f"FN_Nettle{n}", "nettle_plant", x, y, yaw=rnd.uniform(0, 360), scale=rnd.uniform(1.0, 1.4), solid=False)
            else:
                place(f"FN_Fern{n}", "fern_02", x, y, yaw=rnd.uniform(0, 360), scale=rnd.uniform(0.45, 0.7), solid=False)
            n += 1
    print(f"CH_FINISH growth={n}")

def fixes():
    """Screenshot review fixes: gate, szklarnia, garden, path, sky, outdoor lamps, seams, props."""
    import random, zlib
    rnd = random.Random(4242)
    MEL = unreal.MaterialEditingLibrary
    m = lambda n: unreal.load_asset(f"/Game/CareHome/Materials/{n}")
    wood, damp, wall, terr = m("MI_CH_DecayWoodFloor"), m("MI_CH_DecayWallDamp"), m("MI_CH_DecayWall"), m("MI_CH_DecayTerrazzo")
    steel = unreal.load_asset("/Game/Environment/Staging/M_DarkSteel")
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    acts = list(ACT.get_all_level_actors())
    L = lambda a: a.get_actor_label()
    # Moss as patches, not a uniform band.
    for n, na in (("MI_CH_DecayWall", 0.42), ("MI_CH_DecayWallDamp", 0.55), ("MI_CH_DecayTerrazzo", 0.5)):
        mi = m(n)
        MEL.set_material_instance_scalar_parameter_value(mi, "NatureAmt", na); EAL.save_loaded_asset(mi)
    for a in acts:
        l = L(a)
        # Remove: second gate leaf, black panel, half-hidden sign, leftover strips, outdoor pendants.
        if l.startswith(("PL_GateB", "PL_SzkOcc", "WW_GlasshouseSign", "WW_Glasshouse_Frame")):
            ACT.destroy_actor(a); continue
        if isinstance(a, unreal.SkyAtmosphere) or isinstance(a, unreal.VolumetricCloud):
            ACT.destroy_actor(a); continue
        if "WG_Lamp" in l:
            p = a.get_actor_location()
            if p.y > -170 or p.x < -4300:
                ACT.destroy_actor(a); continue
        if not isinstance(a, unreal.StaticMeshActor):
            if l.startswith("WW_ReturnPathLight"):
                c = a.get_component_by_class(unreal.LightComponent)
                c.set_cast_shadows(False); c.set_editor_property("source_radius", 0.0)
            if isinstance(a, unreal.SkyLight):
                a.get_component_by_class(unreal.SkyLightComponent).set_editor_property("intensity", 0.25)
            continue
        c = a.static_mesh_component
        def setm(mat):
            for i in range(c.get_num_materials()):
                c.set_material(i, mat)
        if l.startswith("PL_Gate"):
            setm(steel)
        elif l.startswith("PL_SzkBeam"):
            setm(wood)
            p = a.get_actor_location()
            a.set_actor_location(V(p.x, p.y, max(15, p.z - 40)), False, True)
        elif l.startswith(("WW_RaisedPlantBed", "WW_GlasshouseBed", "WW_GardenCap")) or "Cap" in l and l.startswith("WW_"):
            setm(damp)
        elif l.startswith(("WW_PlantBedSoil", "WW_GlasshouseSoil", "WW_GardenFloor", "WW_GardenExteriorGround",
                           "WW_ForestGround", "WW_ForestReturn", "WW_WaitingDeck", "WW_GardenExtension")):
            setm(terr)
        elif ("Bench" in l or "Plaque" in l or "LedgerDesk" in l or "PathLampPost" in l) and l.startswith("WW_"):
            setm(wood)
            if "PathLampPost" in l:
                c.set_cast_shadow(False)
        elif l.startswith("MD_PL_Bed") and "fern" in l.lower():
            c.set_static_mesh(_mesh("nettle_plant"))
        elif l.startswith("MD_Skin_WW_") and "Floor" not in l and "Ceil" not in l:
            base = l[8:].split("_Pier")[0].split("_Lintel")[0].split("_Last")[0]   # one material per wall line
            setm(damp if zlib.crc32(base.encode()) % 2 else wall)
        elif l == "WW_ServiceCabinet1":
            dc = _mesh("drawer_cabinet")
            if dc: c.set_static_mesh(dc)
        elif l == "WW_ServiceCabinet2":
            a.set_actor_rotation(unreal.Rotator(yaw=168, roll=-4), True)
    # Gate hangs between rusted posts with a chain bar.
    for g in [x for x in ACT.get_all_level_actors() if x.get_actor_label() == "PL_GateA"]:
        o, e = g.get_actor_bounds(False)
        sc = g.get_actor_scale3d()
        k = 200.0 / max(1.0, e.x * 2)
        g.set_actor_scale3d(V(sc.x * k, sc.y, sc.z))
        o, e = g.get_actor_bounds(False)
        g.set_actor_location(g.get_actor_location() + V(-2200 - o.x, 955 - o.y, 0), False, True)
    for i, x in enumerate((-2302, -2098)):
        _spawn(f"PL_GatePost{i}", cube, x, 955, 150, s=(0.18, 0.18, 3.0), mat=steel)
    _spawn("PL_GateChain", cube, -2160, 950, 105, roll=12, s=(0.5, 0.03, 0.03), mat=steel, solid=False)
    # Szklarnia: solid collapse, no void visible.
    _spawn("PL_SzkFill", cube, -2200, 1255, 150, s=(2.7, 0.4, 3.0), mat=damp)
    bm = _biggest("boulder_01")
    for i in range(7):
        b = _spawn(f"PL_SzkPile{i}", bm, -2200 + rnd.uniform(-110, 110), 1215, rnd.uniform(0, 160),
                   yaw=rnd.uniform(0, 360), s=rnd.uniform(0.45, 0.7))
    # Empty deeper rooms get a little furniture/clutter each.
    k = 0
    for a in list(ACT.get_all_level_actors()):
        l = L(a)
        if l.startswith("WW_") and l.endswith("_Floor") and not l.startswith(("WW_Dining", "WW_Service", "WW_Garden", "WW_Forest")):
            o, e = a.get_actor_bounds(False)
            if e.x < 150 or e.y < 150:
                continue
            place(f"FX_Box{k}", "cardboard_box_01", o.x + e.x * 0.6, o.y - e.y * 0.6, yaw=rnd.uniform(0, 360))
            place(f"FX_Chair{k}", "SchoolChair_01", o.x - e.x * 0.4, o.y + e.y * 0.3, roll=88, yaw=rnd.uniform(0, 360), solid=False)
            place(f"FX_Crate{k}", "plastic_crate_01", o.x - e.x * 0.6, o.y - e.y * 0.55, yaw=rnd.uniform(0, 360), solid=False)
            k += 1
    print(f"CH_FIXES rooms={k}")


def intro_room():
    """Intact, modern resident room for the intro (far from the dream map). Tagged for C++."""
    AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary

    def flat(name, rgb, rough=0.6, emissive=0.0):
        path = f"/Game/CareHome/Materials/{name}"
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
        m = AT.create_asset(name, "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
        c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
        c.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
        MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
        r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 200)
        r.set_editor_property("r", rough)
        MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
        if emissive > 0:
            e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 400)
            e.set_editor_property("constant", unreal.LinearColor(rgb[0] * emissive, rgb[1] * emissive, rgb[2] * emissive, 1))
            MEL.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        MEL.recompile_material(m); EAL.save_loaded_asset(m)
        return m

    for a in ACT.get_all_level_actors():
        l = a.get_actor_label()
        if isinstance(a, unreal.Light) and any(k in l for k in ("Moon", "Window", "Spill", "Rim", "Gap", "Glitter")) and not l.startswith("IN_"):
            a.tags = list(a.tags) + [unreal.Name("UT_Care_Natural")]
    wall = _mat("MI_CH_painted_plaster_wall") or flat("M_CH_IntroWall", (0.78, 0.76, 0.71), 0.85)
    floor = _mat("MI_CH_wood_floor_worn") or flat("M_CH_IntroFloor", (0.42, 0.38, 0.32), 0.45)
    ceil = _mat("MI_CH_white_plaster_rough_01") or flat("M_CH_IntroCeil", (0.86, 0.86, 0.84), 0.9)
    curtain = _mat("MI_CH_Curtain") or wall
    blanket = _mat("MI_CH_Blanket") or wall
    trim = flat("M_CH_IntroTrim", (0.30, 0.33, 0.35), 0.5)
    door = flat("M_CH_IntroDoor", (0.55, 0.47, 0.37), 0.55)
    white = flat("M_CH_IntroWindow", (1.0, 1.0, 1.0), 1.0, emissive=6.0)
    scrub = flat("M_CH_IntroScrubs", (0.36, 0.55, 0.62), 0.8)
    skin = flat("M_CH_IntroSkin", (0.70, 0.55, 0.45), 0.7)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    sph = unreal.load_asset("/Engine/BasicShapes/Sphere")

    OX, OY = 20000.0, 0.0          # room centre; 600 x 500, 280 tall
    L, W, H, T = 600.0, 500.0, 280.0, 20.0

    def box(label, x, y, z, sx, sy, sz, mat, solid=True, yaw=0):
        a = _spawn(label, cube, OX + x, OY + y, z, yaw=yaw, s=(sx / 100, sy / 100, sz / 100), mat=mat, solid=solid)
        a.tags = [unreal.Name("UT_Care_Intro")]
        return a

    def tag(a, *t):
        if a:
            a.tags = list(a.tags) + [unreal.Name(x) for x in ("UT_Care_Intro",) + t]
        return a

    box("IN_Floor", 0, 0, -T / 2, L + 2 * T, W + 2 * T, T, floor)
    box("IN_Ceil", 0, 0, H + T / 2, L + 2 * T, W + 2 * T, T, ceil)
    # East wall: window (bright white). West wall: door. Player starts facing the door (west).
    box("IN_WallN", 0, W / 2 + T / 2, H / 2, L + 2 * T, T, H, wall)
    box("IN_WallS", 0, -W / 2 - T / 2, H / 2, L + 2 * T, T, H, wall)
    for y0, y1 in ((-W / 2, -110), (110, W / 2)):
        box(f"IN_WallE{int(y0)}", L / 2 + T / 2, (y0 + y1) / 2, H / 2, T, y1 - y0, H, wall)
    box("IN_WallESill", L / 2 + T / 2, 0, 45, T, 220, 90, wall)
    box("IN_WallEHead", L / 2 + T / 2, 0, 255, T, 220, 50, wall)
    tag(box("IN_Window", L / 2 + 6, 0, 160, 4, 220, 140, white, solid=False), "UT_Care_IntroWindow")
    box("IN_WindowSill", L / 2 - 6, 0, 92, 22, 236, 4, trim)
    for y0, y1 in ((-W / 2, -55), (55, W / 2)):
        box(f"IN_WallW{int(y0)}", -L / 2 - T / 2, (y0 + y1) / 2, H / 2, T, y1 - y0, H, wall)
    box("IN_WallWHead", -L / 2 - T / 2, 0, 250, T, 110, 60, wall)
    box("IN_Door", -L / 2 - 4, 0, 110, 5, 104, 218, door)
    box("IN_DoorHandle", -L / 2 + 2, 38, 100, 4, 12, 3, trim)
    for z in (8,):
        box("IN_SkirtN", 0, W / 2 - 1, z, L, 2, 16, trim); box("IN_SkirtS", 0, -W / 2 + 1, z, L, 2, 16, trim)

    # Furniture: clean bed, nightstand, wardrobe, armchair, table, plant, clock, ceiling light.
    def prop(label, name, x, y, z=0, yaw=0, s=1.0):
        m = _mesh(name)
        if not m:
            print(f"CH_INTRO MISSING {name}"); return None
        return tag(_spawn(label, m, OX + x, OY + y, z, yaw=yaw, s=s))

    prop("IN_Bed", "vintage_day_bed", 160, 170, yaw=0)
    prop("IN_Nightstand", "painted_wooden_nightstand", 40, 215, yaw=180)
    prop("IN_Wardrobe", "painted_wooden_cabinet", -220, 215, yaw=180)
    prop("IN_Armchair", "ArmChair_01", 220, -170, yaw=135)
    prop("IN_Table", "side_table_01", 120, -205)
    prop("IN_Plant", "potted_plant_01", 260, 80)
    prop("IN_Clock", "wall_clock", -60, W / 2 - 4, 200, yaw=180)
    prop("IN_Lamp", "desk_lamp_arm_01", 40, 215, 62, yaw=200)

    # Wheelchair: player sits facing the door (yaw 180).
    wc = prop("IN_Wheelchair", "wheelchair_01", 60, 0, yaw=180)
    tag(wc, "UT_Care_IntroChair")
    sp = ACT.spawn_actor_from_class(unreal.TargetPoint, V(OX + 60, OY, 118), unreal.Rotator(yaw=180))
    sp.set_actor_label("IN_Seat"); sp.tags = [unreal.Name("UT_Care_Intro"), unreal.Name("UT_Care_IntroSeat")]

    # Nurse: simple figure behind the chair, hands on the handles.
    nurse = []
    nurse.append(box("IN_NurseLegs", 130, 0, 45, 34, 40, 90, scrub, solid=False))
    nurse.append(box("IN_NurseBody", 130, 0, 125, 30, 46, 72, scrub, solid=False))
    for s_ in (-1, 1):
        nurse.append(box(f"IN_NurseArm{s_}", 108, s_ * 22, 120, 40, 8, 8, scrub, solid=False))
    h = _spawn("IN_NurseHead", sph, OX + 130, OY, 176, s=(0.22, 0.2, 0.26), mat=skin, solid=False)
    nurse.append(h)
    for a in nurse:
        a.tags = [unreal.Name("UT_Care_Intro"), unreal.Name("UT_Care_IntroNurse")]

    # Soft, ordinary daylight inside; a warm ceiling light.
    pl = ACT.spawn_actor_from_class(unreal.PointLight, V(OX, OY, H - 30))
    pl.set_actor_label("IN_CeilLight"); pl.tags = [unreal.Name("UT_Care_Intro")]
    c = pl.point_light_component
    c.set_intensity_units(unreal.LightUnits.LUMENS); c.set_intensity(700.0)
    c.set_light_color(unreal.LinearColor(1.0, 0.95, 0.88, 1)); c.set_attenuation_radius(900.0)
    _spawn("IN_CeilFixture", cyl, OX, OY, H - 4, s=(0.5, 0.5, 0.04), mat=white, solid=False).tags = [unreal.Name("UT_Care_Intro")]
    # Window light: C++ grows this to swallow the player.
    rl = ACT.spawn_actor_from_class(unreal.RectLight, V(OX + L / 2 - 20, OY, 160), unreal.Rotator(yaw=180))
    rl.set_actor_label("IN_WindowLight"); rl.tags = [unreal.Name("UT_Care_Intro"), unreal.Name("UT_Care_IntroBeam")]
    rc = rl.rect_light_component
    rc.set_intensity_units(unreal.LightUnits.LUMENS); rc.set_intensity(3500.0)
    rc.set_light_color(unreal.LinearColor(1.0, 0.98, 0.94, 1)); rc.set_attenuation_radius(1200.0)
    # Window: frame, mullions, sill, curtains pulled to the sides.
    for nm, y, z, sy, sz in (("FrameT", 0, 232, 228, 6), ("FrameB", 0, 88, 228, 6), ("FrameL", -112, 160, 6, 148),
                             ("FrameR", 112, 160, 6, 148), ("MullV", 0, 160, 4, 140), ("MullH", 0, 175, 220, 4)):
        box(f"IN_Win{nm}", L / 2 - 2, y, z, 8, sy, sz, trim, solid=False)
    for s_ in (-1, 1):
        for k in range(4):
            box(f"IN_Curtain{s_}_{k}", L / 2 - 16 - (k % 2) * 4, s_ * (128 + k * 9), 150, 4, 10, 250, curtain, solid=False)
    box("IN_CurtainRail", L / 2 - 18, 0, 268, 3, 300, 3, trim, solid=False)
    # Bed made up: mattress, blanket, pillow; call button cord; radiator under the window.
    box("IN_Blanket", 175, 170, 52, 150, 86, 6, blanket, solid=False)
    box("IN_Pillow", 95, 170, 58, 34, 60, 12, ceil, solid=False)
    for r in range(9):
        box(f"IN_Radiator{r}", L / 2 - 14, -80 + r * 20, 50, 8, 12, 56, trim, solid=False)
    box("IN_HandRail", -100, -W / 2 + 6, 90, 300, 5, 5, trim, solid=False)
    box("IN_CallPanel", 20, W / 2 - 3, 120, 4, 18, 24, trim, solid=False)
    box("IN_Frame", -60, W / 2 - 3, 160, 3, 60, 44, door, solid=False)
    box("IN_Rug", 60, -40, 1, 160, 110, 1, blanket, solid=False)
    prop("IN_Bin", "metal_trash_can", -240, -200)
    prop("IN_Books", "book_encyclopedia_set_01", 40, 218, 62, yaw=180)
    print("CH_INTRO room built")


def power_room():
    """Lighter on a table by the spawn, key in a porch planter, breaker room off the entrance hall."""
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    steel = unreal.load_asset("/Game/Environment/Staging/M_DarkSteel")
    iron = unreal.load_asset("/Game/Environment/Staging/M_GalvanizedIron")
    damp, wall, wood = _mat("MI_CH_DecayWallDamp"), _mat("MI_CH_DecayWall"), _mat("MI_CH_DecayWoodFloor")
    terr = _mat("MI_CH_DecayTerrazzo")

    def marker(tag, x, y, z, yaw=0):
        m = ACT.spawn_actor_from_class(unreal.TargetPoint, V(x, y, z), unreal.Rotator(yaw=yaw))
        m.set_actor_label(tag); m.tags = [unreal.Name(tag)]
        return m

    def tagged(a, *t):
        if a: a.tags = list(a.tags) + [unreal.Name(x) for x in t]
        return a

    # 1. Lighter: side table next to the spawn, lighter on top.
    st = next((a for a in ACT.get_all_level_actors() if a.get_actor_label() == "Start_ByChair"), None)
    if st:
        p = st.get_actor_location()
        tx, ty = p.x + 110, p.y - 60
        place("PW_LighterTable", "side_table_01", tx, ty, yaw=20, solid=True)
        for part in ("vintage_lighter_body", "vintage_lighter_hinge", "vintage_lighter_flintstone", "vintage_lighter_hammer"):
            lm = unreal.load_asset(f"/Game/CareHome/Props/vintage_lighter/{part}")
            if lm: tagged(_spawn(f"PW_Lighter_{part}", lm, tx, ty, 63, yaw=35, roll=90, solid=False), "UT_Care_PropLighter")
        marker("UT_Care_Lighter", tx, ty, 66)

    # 2. Key: pushed into a porch planter under dead stalks.
    kx, ky = -2180, 170
    place("PW_KeyPlanter", "planter_pot_clay", kx, ky, z=56, scale=1.3, solid=False)
    place("PW_KeyStalks", "dry_branches_medium_01", kx + 6, ky - 4, z=66, yaw=70, scale=0.6, solid=False)
    torus = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    kz, ky2 = 74, ky + 4
    rust = steel
    for nm, mesh, dx, dz, sc, pit in (("Bow", torus, -3.2, 0, (0.042, 0.042, 0.006), 90),
                                     ("BowHole", torus, -3.2, 0.01, (0.02, 0.02, 0.008), 90),
                                     ("Shaft", torus, 1.2, 0, (0.009, 0.009, 0.07), 90),
                                     ("Collar", torus, -0.9, 0, (0.016, 0.016, 0.006), 90)):
        tagged(_spawn(f"PW_Key{nm}", mesh, kx + 8 + dx, ky2, kz + dz, yaw=50, pitch=pit, roll=25, s=sc, mat=rust if nm != "BowHole" else wood, solid=False), "UT_Care_PropKey")
    for i, (dx, h) in enumerate(((3.4, 0.012), (4.2, 0.008), (4.9, 0.014))):
        tagged(_spawn(f"PW_KeyBit{i}", cube, kx + 8 + dx, ky2, kz - 0.9, yaw=50, roll=25, s=(0.006, 0.004, h), mat=rust, solid=False), "UT_Care_PropKey")
    marker("UT_Care_BreakerKey", kx, ky, 78)

    # 3. Breaker room behind the entrance hall's east wall (porch door stays sealed elsewhere).
    EX0, EL, EW, CY, CH = 900.0, 700.0, 600.0, -610.0, 300.0
    for a in list(ACT.get_all_level_actors()):
        if a.get_actor_label() == "UT_Care_Entrance_WallE":
            ACT.destroy_actor(a)
    WX = EX0 + EL + 15
    for sgn in (-1, 1):  # jambs leave a 110 cm doorway
        _spawn(f"PW_EWall{sgn}", cube, WX, CY + sgn * (55 + (EW / 2 - 55) / 2), CH / 2, s=(0.3, (EW / 2 - 55) / 100, CH / 100), mat=wall)
    _spawn("PW_EWallHead", cube, WX, CY, 262, s=(0.3, 1.1, 0.76), mat=wall)
    door = _spawn("PW_BreakerDoor", cube, WX - 10, CY, 112, s=(0.08, 1.04, 2.2), mat=iron)
    for nm, y, z, sy, sz in (("L", -58, 115, 0.08, 2.3), ("R", 58, 115, 0.08, 2.3), ("T", 0, 228, 1.24, 0.08)):
        _spawn(f"PW_DoorFrame{nm}", cube, WX - 16, CY + y, z, s=(0.06, sy, sz), mat=wood)
    _spawn("PW_DoorHandle", cube, WX - 18, CY + 38, 105, s=(0.04, 0.12, 0.03), mat=steel, solid=False)
    sl = ACT.spawn_actor_from_class(unreal.PointLight, V(WX - 60, CY, 250)); sl.set_actor_label("PW_DoorGlow")
    sl.tags = [unreal.Name("UT_Care_Natural")]
    slc = sl.point_light_component; slc.set_intensity_units(unreal.LightUnits.LUMENS); slc.set_intensity(18.0)
    slc.set_light_color(unreal.LinearColor(0.75, 0.82, 1.0, 1)); slc.set_attenuation_radius(260.0); slc.set_cast_shadows(False)
    door.tags = [unreal.Name("UT_Care_GateBreaker")]
    _spawn("PW_DoorPlate", cube, WX - 8, CY + 30, 165, s=(0.01, 0.2, 0.08), mat=iron, solid=False)
    marker("UT_Care_BreakerDoor", WX - 30, CY + 35, 105)
    # Room shell 380 x 340.
    RX0, RL, RW = WX + 15, 380.0, 340.0
    RC = RX0 + RL / 2
    _spawn("PW_RFloor", cube, RC, CY, -10, s=(RL / 100, RW / 100, 0.2), mat=terr)
    _spawn("PW_RCeil", cube, RC, CY, CH + 10, s=(RL / 100, RW / 100, 0.2), mat=damp)
    for sgn in (-1, 1):
        _spawn(f"PW_RWall{sgn}", cube, RC, CY + sgn * (RW / 2 + 15), CH / 2, s=(RL / 100, 0.3, CH / 100), mat=damp)
    _spawn("PW_RWallE", cube, RX0 + RL + 15, CY, CH / 2, s=(0.3, RW / 100 + 0.6, CH / 100), mat=damp)
    # Breaker cabinet on the far wall, fuse rows, conduits, lever.
    BX = RX0 + RL - 12
    _spawn("PW_Cabinet", cube, BX, CY, 140, s=(0.22, 1.2, 1.6), mat=steel)
    _spawn("PW_CabinetDoor", cube, BX - 30, CY - 75, 140, yaw=-60, s=(0.02, 0.9, 1.5), mat=steel, solid=False)
    for r in range(3):
        for c in range(6):
            _spawn(f"PW_Fuse{r}_{c}", cyl, BX - 12, CY - 45 + c * 18, 185 - r * 32, pitch=90, s=(0.05, 0.05, 0.06), mat=iron, solid=False)
    _spawn("PW_LeverBase", cube, BX - 14, CY + 40, 100, s=(0.06, 0.16, 0.24), mat=iron, solid=False)
    _spawn("PW_Lever", cyl, BX - 22, CY + 40, 92, pitch=-35, s=(0.03, 0.03, 0.34), mat=steel, solid=False)
    marker("UT_Care_Breaker", BX - 30, CY + 40, 100)
    for i in range(4):
        _spawn(f"PW_Conduit{i}", cyl, BX - 4, CY - 50 + i * 33, 260, s=(0.04, 0.04, 0.9), mat=iron, solid=False)
    place("PW_Pipes", "modular_pipes", RC, CY + RW / 2 - 20, 200, yaw=0, solid=False)
    place("PW_Cables", "modular_electric_cables", RC - 60, CY + RW / 2 - 12, 150, solid=False)
    place("PW_Crate", "plastic_crate_01", RX0 + 80, CY - RW / 2 + 45, yaw=17, solid=False)
    place("PW_Can", "metal_trash_can", RX0 + 60, CY + RW / 2 - 50, yaw=40)
    place("PW_Shelf", "painted_wooden_shelves", RC + 40, CY - RW / 2 + 28, yaw=0)
    place("PW_Bottle", "multi_cleaner_bottle", RX0 + 130, CY - RW / 2 + 40, yaw=80, solid=False)
    place("PW_Moss", "moss_01", RX0 + 200, CY + RW / 2 - 15, scale=2.4, solid=False)
    place("PW_Nettle", "nettle_plant", RX0 + 30, CY - RW / 2 + 20, scale=1.1, solid=False)
    # 4. Oil lamp on the shelf.
    lamp = _mesh("hanging_industrial_lamp")
    for part in ("Lantern_01", "Lantern_01_glass1"):
        lm = unreal.load_asset(f"/Game/CareHome/Props/Lantern_01/{part}")
        if lm: tagged(_spawn(f"PW_Lamp_{part}", lm, RC + 40, CY - RW / 2 + 30, 112, yaw=20, solid=False), "UT_Care_PropLamp")
    marker("UT_Care_Lamp", RC + 40, CY - RW / 2 + 30, 132)
    print("CH_POWER room built")


def presence():
    """Tags for the unseen presence, resident illusions, dream repeats and twist seeding."""
    import random
    rnd = random.Random(1313)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    sph = unreal.load_asset("/Engine/BasicShapes/Sphere")
    shade = _mat("MI_CH_DecayWallDamp")

    def tagpoint(tag, x, y, z):
        m = ACT.spawn_actor_from_class(unreal.TargetPoint, V(x, y, z))
        m.set_actor_label(tag); m.tags = [unreal.Name(tag)]

    acts = list(ACT.get_all_level_actors())
    floors = [a for a in acts if a.get_actor_label().endswith("_Floor") and not a.get_actor_label().startswith(("IN_", "PW_"))]
    cues = alters = ghosts = 0
    for i, f in enumerate(floors):
        o, e = f.get_actor_bounds(False)
        if e.x < 120 or e.y < 120:
            continue
        # Sound cue points: two per room, near corners.
        for sx, sy in ((0.7, 0.6), (-0.6, -0.7)):
            tagpoint("UT_Care_Cue", o.x + e.x * sx, o.y + e.y * sy, 120); cues += 1
        # Faint resident: a dark seated silhouette in some rooms, hidden when looked at.
        if i % 3 == 0:
            gx, gy = o.x - e.x * 0.5, o.y + e.y * 0.45
            parts = [
                _spawn(f"GH_Body{i}", cube, gx, gy, 85, s=(0.35, 0.4, 0.6), mat=shade, solid=False),
                _spawn(f"GH_Head{i}", sph, gx, gy, 135, s=(0.2, 0.18, 0.24), mat=shade, solid=False),
                _spawn(f"GH_Legs{i}", cube, gx + 20, gy, 45, s=(0.4, 0.35, 0.2), mat=shade, solid=False),
            ]
            for p in parts:
                p.tags = [unreal.Name("UT_Care_Ghost")]
            ghosts += 1
    # Altered: some loose chairs and boxes vanish once you've walked away.
    for a in acts:
        l = a.get_actor_label()
        if l.startswith(("MD_FX_Chair", "MD_FX_Box", "MD_FX_Crate")) and rnd.random() < 0.6:
            a.tags = list(a.tags) + [unreal.Name("UT_Care_Alter")]; alters += 1
    # Repeats: the starting wheelchair appearing in other wings (twist seeding).
    wc = _mesh("wheelchair_01")
    reps = 0
    if wc:
        for j, f in enumerate(floors[2::4][:5]):
            o, e = f.get_actor_bounds(False)
            r = _spawn(f"RP_Chair{j}", wc, o.x + e.x * 0.3, o.y - e.y * 0.3, 0, yaw=rnd.uniform(0, 360), solid=False)
            r.tags = [unreal.Name("UT_Care_Repeat")]; reps += 1
    print(f"CH_PRESENCE cues={cues} ghosts={ghosts} alters={alters} repeats={reps}")


def closet():
    """Janitor closet in the far west room: key on a wall hook, locked closet door, rubble, lamp and fuel."""
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    steel = unreal.load_asset("/Game/Environment/Staging/M_DarkSteel")
    iron = unreal.load_asset("/Game/Environment/Staging/M_GalvanizedIron")
    damp, wood = _mat("MI_CH_DecayWallDamp"), _mat("MI_CH_DecayWoodFloor")

    def tagged(a, *t):
        if a: a.tags = list(a.tags) + [unreal.Name(x) for x in t]
        return a

    def marker(tag, x, y, z):
        m = ACT.spawn_actor_from_class(unreal.TargetPoint, V(x, y, z)); m.set_actor_label(tag); m.tags = [unreal.Name(tag)]

    # Move the breaker-room lamp out: it now lives in the closet.
    for a in list(ACT.get_all_level_actors()):
        if a.get_actor_label().startswith("PW_Lamp") or a.get_actor_label() == "UT_Care_Lamp":
            ACT.destroy_actor(a)
    skip = ("IN_", "PW_", "WW_Garden", "WW_Forest", "WW_Dining", "WW_Service", "UT_Care_Corridor", "UT_Care_Entrance")
    floors = [a for a in ACT.get_all_level_actors()
              if a.get_actor_label().endswith("_Floor") and not a.get_actor_label().startswith(skip)]
    floors = [f for f in floors if f.get_actor_bounds(False)[1].x > 150 and f.get_actor_bounds(False)[1].y > 150]
    if not floors:
        print("CH_CLOSET no room found"); return
    room = min(floors, key=lambda f: f.get_actor_bounds(False)[0].x)
    o, e = room.get_actor_bounds(False)
    print(f"CH_CLOSET room={room.get_actor_label()} at {round(o.x)},{round(o.y)}")

    # Key on a wall hook near the room's entrance side.
    hx, hy = o.x + e.x - 25, o.y + e.y - 8
    _spawn("CL_Hook", cyl, hx, hy, 150, pitch=90, s=(0.02, 0.02, 0.05), mat=iron, solid=False)
    for nm, dx, dz, sc in (("Bow", 0, 0, (0.04, 0.04, 0.006)), ("Shaft", 0, -5, (0.009, 0.009, 0.06))):
        tagged(_spawn(f"CL_Key{nm}", cyl, hx, hy - 2, 140 + dz, roll=90 if nm == "Bow" else 0, s=sc, mat=steel, solid=False), "UT_Care_PropClosetKey")
    marker("UT_Care_ClosetKey", hx, hy - 10, 140)

    # Closet behind the reception desk: door in the entrance hall north wall, small room beyond.
    for x in list(ACT.get_all_level_actors()):
        if x.get_actor_label() == "UT_Care_Entrance_WallN":
            ACT.destroy_actor(x)
    _spawn("CL_HallWallW", cube, 1095, -295, 150, s=(3.9, 0.3, 3.0), mat=damp)
    _spawn("CL_HallWallE", cube, 1495, -295, 150, s=(2.1, 0.3, 3.0), mat=damp)
    _spawn("CL_HallWallHead", cube, 1340, -295, 262, s=(1.1, 0.3, 0.76), mat=damp)
    cx, cy = 1340.0, -195.0
    _spawn("CL_Floor", cube, cx, cy, -10, s=(2.2, 1.7, 0.2), mat=wood)
    _spawn("CL_Ceil", cube, cx, cy, 310, s=(2.2, 1.7, 0.2), mat=damp)
    for nm, x, y, sx, sy in (("WallW", cx - 115, cy, 0.3, 1.7), ("WallE", cx + 115, cy, 0.3, 1.7), ("WallN", cx, cy + 90, 2.6, 0.3)):
        _spawn(f"CL_{nm}", cube, x, y, 150, s=(sx, sy, 3.0), mat=damp)
    door = _spawn("CL_DoorLeaf", cube, cx, -306, 105, s=(1.0, 0.08, 2.1), mat=wood)
    door.tags = [unreal.Name("UT_Care_GateCloset")]
    for nm, x, z, sx, sz in (("L", -56, 112, 0.08, 2.25), ("R", 56, 112, 0.08, 2.25), ("T", 0, 224, 1.2, 0.08)):
        _spawn(f"CL_DoorFrame{nm}", cube, cx + x, -314, z, s=(sx, 0.06, sz), mat=wood)
    _spawn("CL_DoorKnob", cube, cx + 36, -316, 100, s=(0.04, 0.04, 0.04), mat=iron, solid=False)
    marker("UT_Care_ClosetDoor", cx, -345, 100)
    cy = -170.0
    # Inside: rubble, mop, bucket, bottles, crate, shelf, the lamp and a fuel can.
    bm = _biggest("boulder_01")
    for i, (dx, dy, s) in enumerate(((-40, -20, .18), (-10, -35, .14), (30, -30, .2))):
        if bm: _spawn(f"CL_Rubble{i}", bm, cx + dx, cy + dy, 0, yaw=i * 70, s=s, solid=False)
    place("CL_Broom", "plastic_broom", cx - 55, cy + 30, yaw=10, pitch=12, solid=False)
    place("CL_Bottle", "multi_cleaner_bottle", cx + 40, cy + 20, solid=False)
    place("CL_Crate", "plastic_crate_01", cx - 30, cy + 10, yaw=30, solid=False)
    place("CL_Bin", "metal_trash_can", cx + 45, cy - 35, solid=False)
    _spawn("CL_Shelf", cube, cx, cy + 45, 95, s=(1.2, 0.3, 0.04), mat=wood)
    for part in ("Lantern_01", "Lantern_01_glass1"):
        lm = unreal.load_asset(f"/Game/CareHome/Props/Lantern_01/{part}")
        if lm: tagged(_spawn(f"CL_Lamp_{part}", lm, cx - 25, cy + 45, 97, yaw=20, solid=False), "UT_Care_PropLamp")
    oil = _mesh("oil_tin") or _mesh("small_oil_can_01")
    tagged(_spawn("CL_Fuel", oil, cx + 25, cy + 45, 97, s=1.0, solid=False) if oil
           else _spawn("CL_Fuel", cyl, cx + 25, cy + 45, 108, s=(0.1, 0.1, 0.2), mat=iron, solid=False), "UT_Care_PropLamp")
    marker("UT_Care_Lamp", cx, cy + 45, 108)
    print("CH_CLOSET built")


def delivery_fix():
    """Open the breaker room's east wall onto the Delivery yard; move the cabinet to the north wall."""
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    damp = _mat("MI_CH_DecayWallDamp")
    RC, CY = 1820.0, -610.0
    for a in list(ACT.get_all_level_actors()):
        l = a.get_actor_label()
        if l == "PW_RWallE":
            ACT.destroy_actor(a)
        elif l.startswith(("PW_Cabinet", "PW_Fuse", "PW_Lever", "PW_Conduit")) or l == "UT_Care_Breaker":
            p = a.get_actor_location()
            dx, dy = p.x - RC, p.y - CY
            a.set_actor_location(V(RC - dy, CY + dx - 16, p.z), False, True)
            r = a.get_actor_rotation()
            a.set_actor_rotation(unreal.Rotator(roll=r.roll, pitch=r.pitch, yaw=r.yaw + 90), True)
    # Stubs either side of the Delivery doorway (y -728..-482).
    _spawn("PW_RWallE_S", cube, 2025, -769, 150, s=(0.3, 0.82, 3.0), mat=damp)
    _spawn("PW_RWallE_N", cube, 2025, -446, 150, s=(0.3, 0.72, 3.0), mat=damp)
    print("CH_DELIVERY opened")


def radio_piano():
    """Old radio in the long corridor; upright piano in the dining hall (fallback: biggest room)."""
    def marker(tag, x, y, z):
        m = ACT.spawn_actor_from_class(unreal.TargetPoint, V(x, y, z)); m.set_actor_label(tag); m.tags = [unreal.Name(tag)]
    cor = next((a for a in ACT.get_all_level_actors() if a.get_actor_label() == "UT_Care_Corridor_Floor"), None)
    if cor:
        o, e = cor.get_actor_bounds(False)
        rx, ry = o.x - e.x * 0.35, o.y - e.y + 40
        place("RD_Table", "side_table_01", rx, ry, solid=True)
        radio = _mesh("vintage_radio_transceiver") or _mesh("lightbulb_01")
        if radio:
            _spawn("RD_Radio", radio, rx, ry, 62, yaw=180, solid=False)
        marker("UT_Care_Radio", rx, ry, 75)
        print(f"CH_RADIO at {round(rx)},{round(ry)}")
    floors = [a for a in ACT.get_all_level_actors() if a.get_actor_label().endswith("_Floor")
              and not a.get_actor_label().startswith(("IN_", "PW_", "CL_", "MD_"))]
    room = next((f for f in floors if "Dining" in f.get_actor_label()), None) or \
        max(floors, key=lambda f: f.get_actor_bounds(False)[1].x * f.get_actor_bounds(False)[1].y)
    o, e = room.get_actor_bounds(False)
    px, py = o.x + e.x - 70, o.y + 139
    piano = _mesh("old_piano") or unreal.load_asset("/Game/CareHome/Props/old_piano/old_piano")
    if piano:
        a = _spawn("PN_Piano", piano, px, py, 0, yaw=90)
        _ground(a)
    place("PN_Stool", "wooden_stool_02", px - 168, py, solid=False)
    marker("UT_Care_Piano", px - 145, py, 100)
    print(f"CH_PIANO room={room.get_actor_label()} at {round(px)},{round(py)}")


def fluid_task():
    """Rust remover bottle on the crate in the breaker room."""
    m = unreal.load_asset("/Game/CareHome/HorrorItems/SM_Chem_Fluid")
    if m:
        a = _spawn("PW_Fluid", m, 1725, -735, 34, yaw=30, solid=False)
        a.tags = [unreal.Name("UT_Care_PropFluid")]
    t = ACT.spawn_actor_from_class(unreal.TargetPoint, V(1725, -735, 44))
    t.set_actor_label("UT_Care_Fluid"); t.tags = [unreal.Name("UT_Care_Fluid")]
    print("CH_FLUID placed")


def star_sky():
    """Black night dome with procedural stars; moon disc stays."""
    AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary
    path = "/Game/CareHome/Materials/M_CH_StarSky"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    m = AT.create_asset("M_CH_StarSky", "/Game/CareHome/Materials", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0)
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property("code",
        "float3 d = normalize(Parameters.CameraVector * -1); float3 col = float3(0.004,0.005,0.009) * saturate(d.z+0.3);"
        "for (int i = 0; i < 3; i++) { float s = 300.0 * (i + 1); float3 p = floor(d * s); "
        "float h = frac(sin(dot(p, float3(12.9898,78.233,37.719))) * 43758.5453); "
        "float3 f = frac(d * s) - 0.5; float st = step(0.9975 - i*0.0007, h) * saturate(1 - length(f) * 3.0); "
        "col += st * (1.4 - i*0.35) * lerp(float3(0.8,0.85,1), float3(1,0.92,0.8), h); } "
        "return col * step(-0.05, d.z);")
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m); EAL.save_loaded_asset(m)
    sph = unreal.load_asset("/Engine/BasicShapes/Sphere")
    for a in list(ACT.get_all_level_actors()):
        if a.get_actor_label() == "SKY_StarDome":
            ACT.destroy_actor(a)
    dome = _spawn("SKY_StarDome", sph, 0, 0, 0, s=(900.0, 900.0, 900.0), mat=m, solid=False)
    dome.static_mesh_component.set_cast_shadow(False)
    dome.tags = [unreal.Name("UT_Care_NightOnly")]
    print("CH_SKY stars")
