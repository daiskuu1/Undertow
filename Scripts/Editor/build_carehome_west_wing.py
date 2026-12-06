"""Build the dining room, service rooms, night garden, and far end of the east-west hall."""

from functools import lru_cache
import random

import unreal

ART = "/Game/CareHome"
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ASSETS = unreal.EditorAssetLibrary
V = unreal.Vector
T = 28
WALL_HEIGHT = 310
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
CYLINDER = unreal.load_asset("/Engine/BasicShapes/Cylinder")
SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")


def angle(yaw=0, pitch=0):
    return unreal.Rotator(yaw=yaw, pitch=pitch, roll=0)


@lru_cache(maxsize=None)
def asset(path):
    if not ASSETS.does_asset_exist(path):
        raise RuntimeError(f"Missing west-wing asset {path}")
    return unreal.load_asset(path)


def material(name):
    return asset(f"{ART}/Materials/MI_CH_{name}")


@lru_cache(maxsize=None)
def poly_mesh(name):
    for path in ASSETS.list_assets(f"{ART}/Props/{name}", recursive=False):
        candidate = unreal.load_asset(path)
        if isinstance(candidate, unreal.StaticMesh):
            return candidate
    raise RuntimeError(f"Missing west-wing furnishing {name}")


def mesh(label, mesh_asset, point, size=(1, 1, 1), yaw=0, mat=None, solid=True):
    actor = ACTORS.spawn_actor_from_class(unreal.StaticMeshActor, V(*point), angle(yaw))
    actor.set_actor_label(f"WW_{label}")
    actor.set_actor_scale3d(V(*size))
    component = actor.static_mesh_component
    component.set_static_mesh(mesh_asset)
    if mat:
        component.set_material(0, mat)
    if solid:
        component.set_collision_profile_name("BlockAll")
    else:
        component.set_collision_profile_name("NoCollision")
    return actor


def box(label, point, size, mat, solid=True):
    return mesh(label, CUBE, point, tuple(value / 100 for value in size), mat=mat, solid=solid)


def furnishing(label, name, point, yaw=0, scale=1, solid=True):
    return mesh(label, poly_mesh(name), point, (scale, scale, scale), yaw, solid=solid)


def slab(label, x0, x1, y0, y1, mat, ceiling=False):
    height = WALL_HEIGHT + 10 if ceiling else -10
    box(label, ((x0 + x1) / 2, (y0 + y1) / 2, height), (x1 - x0, y1 - y0, 20), mat)


def wall(label, along_x, fixed, start, end, mat, doors=(), height=WALL_HEIGHT):
    lower = start
    for index, (opening_start, opening_end) in enumerate(doors):
        face(label + f"_Pier{index}", along_x, fixed, lower, opening_start, height, height / 2, mat)
        face(label + f"_Lintel{index}", along_x, fixed, opening_start, opening_end,
             height - 220, (height + 220) / 2, mat)
        frame(label + f"_Frame{index}", along_x, fixed, opening_start, opening_end)
        lower = opening_end
    face(label + "_Last", along_x, fixed, lower, end, height, height / 2, mat)


def face(label, along_x, fixed, start, end, height, z, mat):
    if end <= start or height <= 0:
        return
    center = (start + end) / 2
    point = (center, fixed, z) if along_x else (fixed, center, z)
    size = (end - start, T, height) if along_x else (T, end - start, height)
    box(label, point, size, mat)


def frame(label, along_x, fixed, start, end):
    center = (start + end) / 2
    wood = material("wood_floor_worn")
    for suffix, side in (("Left", start - 4), ("Right", end + 4)):
        point = (side, fixed, 110) if along_x else (fixed, side, 110)
        size = (8, T + 6, 220) if along_x else (T + 6, 8, 220)
        box(label + suffix, point, size, wood)
    point = (center, fixed, 224) if along_x else (fixed, center, 224)
    size = (end - start + 16, T + 6, 8) if along_x else (T + 6, end - start + 16, 8)
    box(label + "Top", point, size, wood)


def light(label, point, rgb, intensity, radius, downward=False):
    actor_class = unreal.RectLight if downward else unreal.PointLight
    component_class = unreal.RectLightComponent if downward else unreal.PointLightComponent
    actor = ACTORS.spawn_actor_from_class(actor_class, V(*point), angle(pitch=-90 if downward else 0))
    actor.set_actor_label(f"WW_{label}")
    component = actor.get_component_by_class(component_class)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_editor_property("light_color", unreal.Color(r=rgb[0], g=rgb[1], b=rgb[2], a=255))
    component.set_editor_property("intensity", intensity)
    component.set_editor_property("attenuation_radius", radius)
    if downward:
        component.set_editor_property("source_width", 66)
        component.set_editor_property("source_height", 28)
    return actor


def marker(tag, point, yaw=0):
    actor = ACTORS.spawn_actor_from_class(unreal.TargetPoint, V(*point), angle(yaw))
    actor.set_actor_label(f"WW_{tag}")
    actor.set_editor_property("tags", [unreal.Name(tag)])
    return actor


def floor_ceiling(label, bounds, mat):
    slab(label + "_Floor", *bounds, mat)
    slab(label + "_Ceiling", *bounds, material("white_plaster_rough_01"), ceiling=True)


def wall_label(label, value, point, yaw):
    text = ACTORS.spawn_actor_from_class(unreal.TextRenderActor, V(*point), angle(yaw))
    text.set_actor_label(f"WW_{label}")
    component = text.text_render
    component.set_text(value)
    component.set_world_size(12)
    component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(unreal.Color(r=174, g=174, b=151, a=255))
    return text


def connector():
    floor_ceiling("Connector", (-1240, -930, -740, -480), material("LinoNight"))
    wall("ConnectorNorth", True, -480, -1240, -900, material("CorridorWall"))
    wall("ConnectorSouth", True, -740, -1240, -900, material("CorridorWall"))
    box("ConnectorCeilingJoin", (-915, -610, 305), (30, 260, 14), material("white_plaster_rough_01"))
    wall_label("DiningSign", "JADALNIA", (-1223, -610, 244), 0)
    light("ConnectorLight", (-1040, -610, 280), (217, 219, 201), 6.5, 410, downward=True)


def dining_room():
    floor_ceiling("Dining", (-2490, -1240, -1060, -175), material("terrazzo_tiles"))
    plaster = material("painted_plaster_wall")
    worn = material("worn_plaster_wall")
    wall("DiningEast", False, -1240, -1060, -175, plaster, ((-700, -520),))
    wall("DiningWest", False, -2490, -1060, -175, worn, ((-700, -520),))
    wall("DiningSouth", True, -1060, -2490, -1240, plaster, ((-1915, -1675),))
    wall("DiningNorth", True, -175, -2490, -1240, worn, ((-1905, -1685),))
    wood = material("wood_floor_worn")
    box("DiningRailSouth", (-1865, -1040, 103), (1250, 7, 9), wood)
    box("DiningRailNorthWest", (-2198, -197, 103), (580, 7, 9), wood)
    box("DiningRailNorthEast", (-1462, -197, 103), (440, 7, 9), wood)
    table_height = poly_mesh("round_wooden_table_01").get_bounding_box().max.z
    for index, (x, y) in enumerate(((-1540, -860), (-1900, -868), (-2240, -862), (-2200, -330), (-1450, -330))):
        furnishing(f"DiningTable{index}", "round_wooden_table_01", (x, y, 0), yaw=23 * index)
        for side, (dx, dy, yaw) in enumerate(((-65, 0, 6), (0, 65, 98), (65, 0, 184))):
            if (index, side) == (3, 0):
                continue
            if (index, side) == (1, 1):
                dy += 16
                yaw -= 42
            furnishing(f"DiningChair{index}_{side}", "painted_wooden_chair_01", (x + dx, y + dy, 0), yaw + index * 6)
        for side, (dx, dy) in enumerate(((-20, -14), (22, 14))):
            mesh(f"DiningPlate{index}_{side}", CYLINDER, (x + dx, y + dy, table_height + 0.9), (0.22, 0.22, 0.014),
                 mat=material("white_plaster_rough_01"), solid=False)
    for index, x in enumerate((-1510, -1900, -2280)):
        furnishing(f"DiningTube{index}", "mounted_fluorescent_lights", (x, -610, 303), yaw=90, solid=False)
        light(f"DiningPool{index}", (x, -610, 278), (220, 213, 192), (13, 7, 11)[index], 620, downward=True)

    box("DiningServingShelf", (-2250, -1040, 153), (170, 37, 5), material("StationDesk"))
    for i in range(5):
        mesh(f"DiningCup{i}", CYLINDER, (-2296 + i * 22, -1033 + (i % 2) * 5, 161),
             (0.073, 0.073, 0.081), mat=material("white_plaster_rough_01"), solid=False)
    furnishing("DiningSideboard", "painted_wooden_cabinet", (-2250, -1029, 0))
    furnishing("DiningPlant", "potted_plant_01", (-1310, -225, 0), yaw=75, scale=1.2)
    furnishing("DiningClock", "wall_clock", (-1245, -842, 214), yaw=-90, solid=False)
    wall_label("ServiceSign", "ZAPLECZE", (-2470, -610, 242), 0)
    wall_label("GardenSign", "OGRÓD", (-1795, -193, 244), -90)
    marker("UT_Care_Quiet", (-1580, -600, 94))
    marker("UT_Care_Cue", (-2250, -943, 89), yaw=35)


def service_rooms():
    floor_ceiling("Service", (-3220, -2490, -865, -380), material("old_linoleum_flooring_01"))
    plaster = material("painted_plaster_wall")
    worn = material("worn_plaster_wall")
    wall("ServiceNorth", True, -380, -3220, -2490, plaster)
    wall("ServiceSouth", True, -865, -3220, -2490, worn, ((-3090, -2850),))
    wall("ServiceWest", False, -3220, -865, -380, worn, ((-700, -520),))
    low = material("StationDesk")
    for index, x in enumerate((-2605, -2780, -3125)):
        furnishing(f"ServiceCabinet{index}", "painted_wooden_cabinet", (x, -824, 0), yaw=180)

    # Worktop height is explicit so the imported recorder and roof of its trace box agree.
    for index, x in enumerate((-2994, -2790)):
        box(f"RecorderDeskLeg{index}", (x, -446, 44), (8, 61, 88), low)
    box("RecorderDeskTop", (-2892, -445, 90), (225, 72, 5), low)
    box("RecorderDeskFront", (-2892, -475, 77), (225, 5, 24), low)
    mesh("TapeRecorder", asset(f"{ART}/Clues/SM_CareRecorder"), (-2900, -448, 92.5), yaw=180, solid=False)
    marker("UT_Care_Tape", (-2900, -448, 109), yaw=-90)
    lamp = furnishing("RecorderLamp", "desk_lamp_arm_01", (-2970, -430, 92.5), yaw=20, solid=False)
    lamp.static_mesh_component.set_cast_shadow(False)
    desk_pool = light("DeskPool", (-2933, -462, 164), (242, 207, 162), 8, 320, downward=True)
    desk_pool.get_component_by_class(unreal.RectLightComponent).set_cast_shadows(False)
    box("RecorderArchivePlaque", (-2892, -397, 192), (73, 4, 25), material("StationDesk"), solid=False)
    wall_label("RecorderArchiveText", "ARCHIWUM", (-2892, -399, 189), -90)
    light("ServiceSpill", (-3118, -614, 225), (174, 193, 198), 6, 570, downward=True)
    furnishing("ServiceChair", "painted_wooden_chair_01", (-2760, -510, 0), yaw=150)
    furnishing("ServiceClock", "wall_clock", (-2855, -396, 226), yaw=-90, solid=False)
    box("TrimToDeepWing", (-3160, -824, 112), (88, 7, 7), low)
    wall_label("StaffOnly", "TYLKO DLA PERSONELU", (-3198, -610, 245), 0)
    marker("UT_Care_Cue", (-3140, -775, 91))


def garden():
    r = random.Random(31)
    brick = asset("/Game/Environment/TitleSet/M_Title_brick2")
    trim = material("white_plaster_rough_01")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    soil = asset("/Game/Environment/TitleSet/M_Title_moss")
    worn = material("terrazzo_tiles")
    slab("GardenFloor", -2365, -1270, -175, 955, worn)
    box("GardenExteriorGround", (-1960, 665, -22), (2450, 2560, 24), brick, solid=False)
    for line, along_x, fixed, start, end in (
        ("West", False, -2365, -175, 955),
        ("East", False, -1270, -175, 955),
        ("North", True, 955, -2365, -1270),
    ):
        if line == "North":
            for suffix, edge0, edge1 in (("Left", start, -2310), ("Right", -2090, end)):
                wall(f"Garden{line}{suffix}", along_x, fixed, edge0, edge1, brick, height=135)
                face(f"GardenCap{line}{suffix}", along_x, fixed, edge0, edge1, 9, 138, trim)
        elif line == "West":
            for suffix, edge0, edge1 in (("Lower", start, 390), ("Upper", 630, end)):
                wall(f"Garden{line}{suffix}", along_x, fixed, edge0, edge1, brick, height=135)
                face(f"GardenCap{line}{suffix}", along_x, fixed, edge0, edge1, 9, 138, trim)
        else:
            wall("Garden" + line, along_x, fixed, start, end, brick, height=135)
            face("GardenCap" + line, along_x, fixed, start, end, 9, 138, trim)

    for index, (x, y, w, d) in enumerate(((-2180, 170, 275, 300), (-1470, 340, 230, 290), (-1850, 755, 485, 215))):
        box(f"RaisedPlantBed{index}", (x, y, 27), (w, d, 54), brick)
        box(f"PlantBedSoil{index}", (x, y, 55), (w - 9, d - 9, 3), soil)
        for plant in range(7):
            px = x + r.uniform(-w * .36, w * .36)
            py = y + r.uniform(-d * .36, d * .36)
            furnishing(f"GardenPlant{index}_{plant}", "potted_plant_01", (px, py, 38), yaw=r.randrange(360), scale=r.uniform(.65, 1.25), solid=False)

    for index, x in enumerate((-2105, -1595)):
        for end in (-67, 67):
            box(f"Bench{index}Leg{end}", (x + end, 624, 24), (10, 28, 48), iron)
        for plank in (-14, 0, 14):
            box(f"Bench{index}Plank{plank}", (x, 624 + plank, 49), (156, 12, 4), material("wood_floor_worn"))
        box(f"Bench{index}Back", (x, 638, 79), (156, 8, 18), material("wood_floor_worn"))

    for index, (x, y) in enumerate(((-2810, 445), (-2840, 670), (-4250, 1870), (-1560, 1910), (-1355, 2070), (-1120, 1595), (-2600, 1080), (-1440, 2320))):
        scale = r.uniform(.71, 1.02)
        mesh(f"PinesBeyondFence{index}", asset("/Game/Environment/TitleSet/SM_TitlePine"), (x, y, -20),
             (scale, scale, scale), r.randrange(360), solid=False)
    box("GardenPlaquePost", (-1765, 639, 48), (8, 8, 96), iron)
    box("GardenPlaque", (-1765, 639, 110), (39, 7, 24), iron)
    wall_label("VerandaPlaque", "1931", (-1765, 633, 110), -90)
    marker("UT_Care_Garden", (-1765, 626, 110), yaw=-90)
    light("GardenMoonBounce", (-1920, 365, 490), (153, 175, 202), 27, 1280, downward=True)
    light("GardenBrickFill", (-1840, 768, 243), (185, 184, 159), 9, 610)
    light("GardenDoorLight", (-1795, -102, 244), (238, 204, 148), 17, 430)
    marker("UT_Care_Cue", (-2160, 738, 94), yaw=-80)


def deeper_wing():
    lino = material("old_linoleum_flooring_01")
    worn = material("worn_plaster_wall")
    paint = material("painted_plaster_wall")
    floor_ceiling("DeeperHall", (-4300, -3220, -740, -480), lino)
    wall("DeeperNorth", True, -480, -4300, -3220, paint)
    wall("DeeperSouth", True, -740, -4300, -3220, worn, ((-3630, -3390),))
    for index, x in enumerate((-3480, -3850, -4130)):
        for y in (-706, -514):
            box(f"DeepPier{index}_{y}", (x, y, 148), (34, 36, 296), paint)
        box(f"DeepBeam{index}", (x, -610, 293), (34, 260, 34), paint)
        furnishing(f"DeepTube{index}", "mounted_fluorescent_lights", (x - 34, -610, 285), yaw=0, solid=False)
        light(f"DeepLight{index}", (x - 34, -610, 265), (175, 191, 190), (11, 5, 12)[index], 410, downward=True)

    marker("UT_Care_Threshold", (-4610, 1980, 90), yaw=-90)
    marker("UT_Care_ThresholdExit", (-4610, 1630, 90), yaw=-90)
    marker("UT_Care_Cue", (-4195, -666, 90), yaw=180)

    floor_ceiling("EchoRoom", (-5250, -4300, -980, -285), material("terrazzo_tiles"))
    wall("EchoEast", False, -4300, -980, -285, worn, ((-700, -520),))
    wall("EchoWest", False, -5250, -980, -285, paint)
    wall("EchoSouth", True, -980, -5250, -4300, worn)
    wall("EchoNorth", True, -285, -5250, -4300, paint, ((-4690, -4450),))
    furnishing("EchoWindowChair", "GreenChair_01", (-4930, -417, 0), yaw=90)
    furnishing("EchoSideTable", "side_table_01", (-4818, -411, 0), yaw=0)
    furnishing("EchoClock", "wall_clock", (-4930, -314, 241), yaw=-90, solid=False)
    box("EchoWindowSill", (-4930, -304, 95), (214, 36, 9), material("wood_floor_worn"))
    box("EchoWindowPaint", (-4930, -312, 183), (204, 10, 163), worn)
    box("EchoWindowBar", (-4930, -324, 183), (7, 9, 163), material("wood_floor_worn"))
    wall_label("EchoDoorNumber", "31", (-4282, -610, 245), 0)
    for offset in (-106, 106):
        box(f"EchoWindowSide{offset}", (-4930 + offset, -321, 182), (8, 11, 169), material("wood_floor_worn"))
    box("EchoWindowTop", (-4930, -320, 269), (221, 12, 9), material("wood_floor_worn"))
    light("EchoColdRectangle", (-4910, -353, 262), (142, 175, 215), 18, 445, downward=True)
    light("EchoChairBounce", (-4980, -551, 110), (149, 169, 183), 5, 330)
    light("EchoEntranceBounce", (-4520, -610, 255), (196, 179, 146), 11, 515, downward=True)
    marker("UT_Care_Return", (-4930, -431, 119), yaw=-90)

    repeat = furnishing("DoubledChair", "GreenChair_01", (-5090, -866, 0), yaw=23, solid=False)
    repeat.set_editor_property("tags", [unreal.Name("UT_Care_Repeat")])
    box("LedgerDeskTop", (-5110, -802, 91), (145, 66, 6), material("wood_floor_worn"))
    for x in (-5160, -5060):
        box(f"LedgerDeskLeg{x}", (x, -802, 44), (9, 53, 88), material("wood_floor_worn"))
    mesh("OpenLedger", asset(f"{ART}/Clues/SM_CareChart"), (-5112, -797, 94.5), yaw=106, solid=False)
    marker("UT_Care_EchoLedger", (-5112, -797, 109), yaw=0)
    light("LedgerLight", (-5110, -810, 210), (227, 208, 178), 13, 306, downward=True)


def attach_west_wing():
    editor_world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not editor_world or not editor_world.get_name().endswith("L_CareHome"):
        raise RuntimeError("The west wing must be attached to a care-home layout")
    old_actors = ACTORS.get_all_level_actors()
    end_wall = next((a for a in old_actors if a.get_actor_label() == "UT_Care_Corridor_EndW"), None)
    if end_wall is not None:
        end = end_wall.get_actor_location()
        if abs(end.x + 915) > 5 or abs(end.y + 610) > 5:
            raise RuntimeError(f"Care-home west connection moved to {end}. Check the opening before rebuilding.")
        ACTORS.destroy_actor(end_wall)
    elif not any(a.get_actor_label().startswith("WW_Connector") for a in old_actors):
        raise RuntimeError("No matching western corridor end found")

    for actor in old_actors:
        if unreal.SystemLibrary.is_valid(actor) and actor.get_actor_label().startswith("WW_"):
            ACTORS.destroy_actor(actor)
    connector()
    dining_room()
    service_rooms()
    garden()
    deeper_wing()
    unreal.log("CARE_WEST_WING_READY")
