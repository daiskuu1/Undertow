"""Extend Przystań through the delivery yard, service wing and glasshouses."""

import random

import unreal


box = KIT["box"]
mesh = KIT["mesh"]
slab = KIT["slab"]
wall = KIT["wall"]
label = KIT["wall_label"]
room = KIT["floor_ceiling"]
light = KIT["light"]
marker = KIT["marker"]
material = KIT["material"]
asset = KIT["asset"]
furnishing = KIT["furnishing"]
CYLINDER = KIT["CYLINDER"]


def tagged(actor, tag):
    actor.set_editor_property("tags", [unreal.Name("UT_Care_" + tag)])
    return actor


def clue(name, x, y, z=115):
    return marker("UT_Care_" + name, (x, y, z))


def door(name, x, y, along_x, finish):
    sizes = (225, 12, 216) if along_x else (12, 225, 216)
    actor = box("StoryDoor_" + name, (x, y, 108), sizes, finish)
    actor.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return tagged(actor, "Gate" + name)


def document(name, x, y, paper, wood, z=0):
    box(name + "Desk", (x, y, z + 49), (150, 70, 98), wood)
    box(name + "Sheet", (x + 5, y - 7, z + 100), (25, 30, 2), paper, solid=False)
    return clue(name, x + 5, y - 21, z + 117)


def machine(name, x, y, iron, painted, face_y=-1):
    box(name + "Case", (x, y, 67), (122, 74, 134), iron)
    box(name + "Panel", (x, y + face_y * 39, 101), (94, 6, 40), painted, solid=False)
    for column in range(-2, 3):
        mesh(f"{name}Dial{column}", CYLINDER, (x + column * 15, y + face_y * 44, 108),
             (0.09, 0.09, 0.035), mat=iron, solid=False)
    clue(name, x, y + face_y * 47, 105)


def delivery_yard():
    brick = asset("/Game/Environment/TitleSet/M_Title_brick2")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    plaster = material("painted_plaster_wall")
    paper = material("white_plaster_rough_01")
    wood = material("StationDesk")
    paving = material("terrazzo_tiles")
    slab("DeliveryYard", 2000, 3650, -1060, -180, paving)
    wall("DeliveryWest", False, 2000, -1060, -180, brick, ((-730, -480),))
    wall("DeliverySouth", True, -1060, 2000, 3650, brick, ((2510, 2750),), height=298)
    wall("DeliveryNorth", True, -180, 2000, 3650, brick, height=236)
    slab("DeliveryAwning", 2000, 2500, -810, -410, paper, ceiling=True)
    for x in (2160, 2540, 2960, 3410):
        box(f"DeliveryDrain{x}", (x, -607, 1), (12, 420, 2), iron, solid=False)
    for i, x in enumerate((2390, 2750, 3150, 3510)):
        box(f"DeliveryPillar{i}", (x, -1029, 127), (57, 55, 254), brick)
        light(f"DeliveryWallLamp{i}", (x, -1005, 226), (215, 191, 157), 12, 650)

    document("Manifest", 2760, -395, paper, wood)
    box("CartRail", (2760, -352, 116), (145, 5, 10), iron, solid=False)
    for i, x in enumerate((2250, 2325, 3110, 3230)):
        box(f"DeliveryCrate{i}", (x, -889 + (i % 2) * 29, 34), (62, 69, 68), wood)
        box(f"DeliveryCrateRim{i}", (x, -889 + (i % 2) * 29, 70), (67, 72, 4), plaster)
    label("DeliverySign", "DOSTAWY", (2007, -610, 262), 0)
    label("ArchiveSign", "ARCHIWUM", (3628, -610, 246), 180)
    light("ManifestLight", (2760, -418, 217), (238, 216, 177), 16, 440, downward=True)
    marker("UT_Care_Cue", (3030, -985, 92))


def delivery_passage():
    worn = material("worn_plaster_wall")
    lino = material("LinoNight")
    wood = material("StationDesk")
    room("DeliveryPassage", (-1090, 2750, -1550, -1290), lino)
    room("DeliveryPassageTurn", (2510, 2750, -1290, -1060), lino)
    wall("DeliveryPassageSouth", True, -1550, -1090, 2750, worn)
    wall("DeliveryPassageNorth", True, -1290, -1090, 2510, worn)
    wall("DeliveryPassageEast", False, 2750, -1550, -1060, worn)
    wall("DeliveryPassageTurnWest", False, 2510, -1290, -1060, worn)
    door("Laundry", 2630, -1060, True, wood)
    label("DeliveryLaundrySign", "PRALNIA", (2630, -1040, 248), 90)
    label("PassageLaundrySign", "PRALNIA", (-1070, -1420, 248), 0)
    for i, x in enumerate((-930, -510, 30, 550, 1080, 1600, 2160, 2630)):
        box(f"PassageConduit{i}", (x, -1525, 245), (375, 12, 12), wood, solid=False)
        light(f"PassageLamp{i}", (x, -1420, 265), (193, 205, 182), 9, 580, downward=True)


def records_office():
    paint = material("painted_plaster_wall")
    worn = material("worn_plaster_wall")
    lino = material("old_linoleum_flooring_01")
    paper = material("white_plaster_rough_01")
    wood = material("StationDesk")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    room("Records", (3650, 5450, -1400, -155), lino)
    wall("RecordsWest", False, 3650, -1400, -155, paint, ((-730, -480),))
    wall("RecordsSouth", True, -1400, 3650, 5450, paint)
    wall("RecordsEast", False, 5450, -1400, -155, worn)
    wall("RecordsNorth", True, -155, 3650, 5450, worn, ((4490, 4720),))
    wall("SortingDivider", False, 4070, -1400, -155, paint, ((-750, -505),))
    wall("FileDivider", True, -718, 4280, 5450, worn, ((4650, 4880),))
    document("ArchiveIndex", 3840, -385, paper, wood)
    label("IndexDeskSign", "SPIS", (3840, -360, 159), -90)
    light("IndexPool", (3840, -472, 246), (229, 212, 177), 15, 470, downward=True)

    for row, y in enumerate((-1230, -975, -312)):
        for column, x in enumerate((4250, 4450, 5040, 5230)):
            if (row, column) in ((0, 2), (2, 2)):
                continue
            box(f"FileShelf{row}_{column}", (x, y, 100), (117, 55, 200), iron)
            for deck in range(3):
                z = 45 + deck * 54
                box(f"FileBox{row}_{column}_{deck}", (x + deck * 4, y - 27, z), (88, 9, 35), wood, solid=False)
    document("WrongFile", 5040, -1200, paper, wood)
    document("Parcel", 5090, -358, paper, wood)
    label("WrongFileLabel", "A-31", (5040, -1160, 169), 90)
    label("CorrectFileLabel", "B-31", (5090, -332, 155), -90)
    light("FileColdLight", (4665, -995, 265), (175, 199, 205), 17, 570, downward=True)
    light("FileWarmLight", (5100, -410, 247), (231, 210, 178), 13, 455, downward=True)
    light("ArchiveThreshold", (4150, -620, 251), (205, 218, 201), 10, 455, downward=True)
    label("DispatchSign", "PORTIERNIA", (4605, -173, 246), -90)
    marker("UT_Care_Quiet", (3815, -504, 92))

    room("Dispatch", (4210, 5320, -155, 970), material("terrazzo_tiles"))
    wall("DispatchWest", False, 4210, -155, 970, paint)
    wall("DispatchEast", False, 5320, -155, 970, paint)
    wall("DispatchNorth", True, 970, 4210, 5320, worn)
    wall("DispatchSplit", True, 310, 4210, 5320, worn, ((4490, 4720),))
    machine("Switchboard", 5000, 176, iron, paint)
    for i in range(4):
        box(f"BulwarkWire{i}", (4965 + i * 18, 218, 174), (3, 10, 85), iron, solid=False)
    label("SwitchboardSign", "LACZNICA", (5000, 146, 190), -90)
    document("CallDesk", 5045, 778, paper, wood)
    box("TelephoneBody", (4998, 756, 108), (38, 29, 15), iron, solid=False)
    box("TelephoneHandpiece", (4998, 751, 121), (42, 10, 9), iron, solid=False)
    furnishing("DispatchChair", "GreenChair_01", (4370, 782, 0), yaw=-24)
    light("SwitchboardLight", (5010, 65, 245), (173, 222, 201), 13, 490, downward=True)
    light("PhoneLight", (5007, 705, 246), (232, 198, 155), 18, 540, downward=True)
    light("DispatchHallLight", (4595, 460, 243), (185, 196, 205), 7, 520, downward=True)
    marker("UT_Care_Cue", (5065, 744, 111))


def laundry_and_pumps():
    painted = material("painted_plaster_wall")
    worn = material("worn_plaster_wall")
    paper = material("white_plaster_rough_01")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    wood = material("StationDesk")
    room("Laundry", (-2670, -1090, -3370, -1060), material("terrazzo_tiles"))
    wall("LaundryNorthWest", True, -1060, -2670, -2490, worn)
    wall("LaundryNorthEast", True, -1060, -1240, -1090, worn)
    wall("LaundryWest", False, -2670, -3370, -1060, worn, ((-2980, -2735),))
    wall("LaundryEast", False, -1090, -3370, -1060, worn, ((-1540, -1300),))
    wall("LaundrySouth", True, -3370, -2670, -1090, worn)
    for i, y in enumerate((-1605, -2475)):
        wall(f"LaundryPartition{i}", True, y, -2670, -1090, painted, ((-1920, -1670),))
        light(f"LaundryJunction{i}", (-1795, y + 145, 254), (197, 215, 205), 12, 564, downward=True)
    document("PlantDiagram", -2160, -1335, paper, wood)
    light("PlantDiagramLight", (-2150, -1410, 237), (227, 216, 185), 13, 438, downward=True)

    for i, (x, y) in enumerate(((-2480, -1740), (-2450, -2250), (-1410, -1860), (-1330, -2280), (-1435, -2690))):
        box(f"WasherCase{i}", (x, y, 55), (101, 109, 110), painted)
        body = mesh(f"WasherDoor{i}", CYLINDER, (x, y - 56, 58), (0.67, 0.67, 0.08), mat=iron, solid=False)
        body.set_actor_rotation(unreal.Rotator(roll=90, pitch=0, yaw=0), False)
        box(f"WasherPlinth{i}", (x, y, 7), (112, 115, 14), iron)
    for x in (-2330, -1290):
        for y in (-1810, -2165, -2800, -3160):
            box(f"PipeRun{x}_{y}", (x, y, 211), (15, 365, 15), iron, solid=False)
    for name, x, y, text in (("DrainValve", -2295, -1965, "ODPLYW"), ("FeedValve", -1450, -2080, "DOPLYW"),
                              ("ReturnValve", -2150, -3180, "POWROT")):
        machine(name, x, y, iron, painted, face_y=1)
        label(name + "Label", text, (x, y + 46, 159), 90)
        light(name + "Pool", (x + 15, y + 60, 229), (181, 211, 183), 9, 450, downward=True)
    for i, (x, y) in enumerate(((-2380, -1870), (-1280, -2000), (-1960, -3040))):
        marker("UT_Care_Cue", (x, y, 100 + i * 15))


def hydrotherapy():
    paint = material("painted_plaster_wall")
    worn = material("worn_plaster_wall")
    paper = material("white_plaster_rough_01")
    wood = material("StationDesk")
    tile = material("terrazzo_tiles")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    room("Hydrotherapy", (-4600, -2670, -3370, -1550), tile)
    wall("HydroWest", False, -4600, -3370, -1550, worn)
    wall("HydroSouth", True, -3370, -4600, -2670, paint)
    wall("HydroNorth", True, -1550, -4600, -2670, worn, ((-3090, -2850),))
    wall("PoolHall", True, -2390, -4600, -2670, worn, ((-4140, -3880),))
    wall("LockerHall", False, -3625, -2390, -1550, paint, ((-2140, -1895),))
    door("Therapy", -2670, -2858, False, iron)
    label("HydroDoorSign", "HYDROTERAPIA", (-2650, -2860, 252), 0)

    for index, (x, y) in enumerate(((-3150, -3180), (-3560, -3145), (-3205, -2580))):
        box(f"PoolPod{index}", (x, y, 38), (236, 147, 76), paper)
        box(f"PoolBasin{index}", (x, y, 77), (197, 103, 2), iron, solid=False)
        for dx in (-130, 130):
            box(f"PoolRail{index}_{dx}", (x + dx, y, 99), (6, 122, 6), iron, solid=False)
            for dy in (-50, 50):
                box(f"PoolRailLeg{index}_{dx}_{dy}", (x + dx, y + dy, 51), (6, 6, 97), iron, solid=False)
    document("TreatmentRegister", -4290, -3020, paper, wood)
    light("TreatmentLamp", (-4260, -2910, 230), (226, 211, 173), 16, 510, downward=True)
    light("PoolReflection", (-3310, -2850, 257), (143, 191, 199), 25, 695, downward=True)
    light("LockerPassage", (-4000, -2295, 258), (178, 205, 196), 12, 500, downward=True)

    document("LockerNotice", -4290, -2090, paper, wood)
    label("LockerNoticeSign", "SZATNIA", (-3920, -2374, 246), 90)
    for i, x in enumerate((-4360, -4200, -3920, -3410, -3265, -3110, -2880)):
        box(f"Locker{i}", (x, -1750, 101), (89, 49, 201), wood)
        box(f"LockerPlate{i}", (x, -1777, 154), (31, 5, 14), iron, solid=False)
        label(f"LockerNumber{i}", "31" if i == 5 else str(18 + i * 3), (x, -1781, 154), -90)
    clue("WrongLocker", -3410, -1785, 147)
    clue("Locker31", -3110, -1785, 147)
    light("LockerColdLight", (-3190, -1980, 254), (167, 193, 212), 15, 545, downward=True)
    light("LockerBenchLight", (-4150, -1936, 237), (220, 202, 174), 11, 500, downward=True)
    marker("UT_Care_Quiet", (-4220, -1940, 93))

    room("ServiceReturn", (-3090, -2850, -1550, -1020), material("LinoNight"))
    room("ServiceReturnCross", (-3390, -3090, -1290, -1030), material("LinoNight"))
    room("ServiceReturnTurn", (-3630, -3390, -1290, -740), material("LinoNight"))
    wall("ServiceReturnWest", False, -3090, -1550, -1020, worn, ((-1290, -1030),))
    wall("ServiceReturnEast", False, -2850, -1550, -1020, worn)
    wall("ServiceReturnEnd", True, -1020, -3090, -2850, worn)
    wall("ServiceReturnCrossNorth", True, -1030, -3390, -3090, worn)
    wall("ServiceReturnCrossSouth", True, -1290, -3630, -3090, worn)
    wall("ServiceReturnTurnWest", False, -3630, -1290, -740, worn)
    wall("ServiceReturnTurnEast", False, -3390, -1030, -740, worn)
    door("HydroReturn", -2970, -1550, True, iron)
    label("HydroConnectorSign", "LACZNIK", (-2970, -1568, 246), -90)
    light("ShortcutTube", (-2970, -1160, 257), (191, 214, 199), 13, 575, downward=True)
    light("ShortcutTurnTube", (-3495, -995, 258), (195, 205, 177), 11, 565, downward=True)


def glasshouses():
    brick = asset("/Game/Environment/TitleSet/M_Title_brick2")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")
    wood = material("StationDesk")
    paper = material("white_plaster_rough_01")
    soil = asset("/Game/Environment/TitleSet/M_Title_moss")
    glass = asset("/Game/CareHome/Materials/M_CH_Glass")
    paving = material("terrazzo_tiles")
    slab("GardenExtension", -2310, -2090, 946, 1230, paving)
    light("GardenExtensionLamp", (-2211, 1115, 256), (220, 213, 178), 13, 480, downward=True)
    slab("GardenSidePath", -3360, -2365, 390, 630, paving)
    slab("GlasshouseSidePath", -3360, -3100, 630, 1230, paving)
    wall("GardenSidePathSouth", True, 390, -3360, -2365, brick, height=133)
    wall("GardenSidePathNorth", True, 630, -3100, -2365, brick, height=133)
    wall("GlasshouseSidePathWest", False, -3360, 390, 1230, brick, height=135)
    wall("GlasshouseSidePathEast", False, -3100, 630, 1230, brick, height=135)
    label("GlasshouseSideSign", "SZKLARNIA", (-2385, 508, 155), 0)
    light("GlasshouseSideLight", (-3240, 820, 222), (212, 199, 157), 15, 560)

    slab("GlasshouseFloor", -4170, -1620, 1230, 3000, paving)
    wall("GlasshouseSouth", True, 1230, -4170, -1620, brick, ((-3350, -3110), (-2320, -2080)))
    door("Glasshouse", -3230, 1230, True, iron)
    wall("GlasshouseNorth", True, 3000, -4170, -1620, brick, ((-3090, -2850),))
    for x in (-4170, -1620):
        wall(f"GlasshouseFoundation{x}", False, x, 1230, 3000, brick, height=90)
        for i, y in enumerate(range(1390, 2960, 245)):
            box(f"GlasshouseUpright{x}_{i}", (x, y, 177), (24, 21, 354), iron)
            box(f"GlasshousePane{x}_{i}", (x, y + 121, 218), (3, 224, 252), glass)
    for i, y in enumerate((1325, 1650, 1975, 2290, 2610, 2930)):
        box(f"GlasshouseBeam{i}", (-2895, y, 352), (2540, 20, 20), iron, solid=False)
        box(f"GlasshouseRafter{i}", (-2895, y, 419), (19, 305, 19), iron, solid=False)
    wall("GlasshousePartition", True, 2110, -4170, -1620, brick, ((-2900, -2660),))

    rng = random.Random(31)
    for i, (x, y) in enumerate(((-3970, 1540), (-3490, 1910), (-2260, 1960), (-3780, 2540), (-2160, 2490))):
        box(f"GlasshouseBed{i}", (x, y, 35), (185, 245, 70), brick)
        box(f"GlasshouseSoil{i}", (x, y, 71), (168, 228, 4), soil)
        for plant in range(5):
            furnishing(f"GlasshousePot{i}_{plant}", "potted_plant_01",
                       (x + rng.randrange(-65, 66), y + rng.randrange(-86, 87), 65),
                       yaw=rng.randrange(360), scale=rng.uniform(0.65, 1.15), solid=False)
    document("SignalLog", -2550, 1500, paper, wood)
    for name, x, y, text in (("SignalLow", -2010, 1780, "NISKI"), ("SignalHigh", -3740, 1790, "WYSOKI"),
                              ("SignalMid", -3110, 2540, "SREDNI")):
        machine(name, x, y, iron, paper)
        label(name + "Label", text, (x, y - 46, 163), -90)
        light(name + "Pool", (x, y - 87, 241), (184, 216, 191), 12, 510, downward=True)
    light("GlasshouseDeskLight", (-2520, 1410, 254), (236, 208, 163), 15, 490, downward=True)
    light("GlasshouseMoonWash", (-2930, 2475, 486), (157, 181, 218), 32, 1320, downward=True)

    door("Memorial", -2970, 3000, True, iron)
    room("WaitingRoom", (-3880, -2220, 3000, 3800), material("wood_floor_worn"))
    wall("WaitingRoomEast", False, -2220, 3000, 3800, brick)
    wall("WaitingRoomWest", False, -3880, 3000, 3800, brick, ((3310, 3550),))
    wall("WaitingRoomNorth", True, 3800, -3880, -2220, brick)
    document("LastLetter", -3100, 3500, paper, wood)
    furnishing("WaitingChair", "GreenChair_01", (-2870, 3520, 0), yaw=-95)
    furnishing("WaitingTable", "side_table_01", (-2770, 3555, 0), yaw=0)
    furnishing("WaitingClock", "wall_clock", (-3100, 3780, 233), yaw=-90, solid=False)
    door("Echo", -3880, 3430, False, wood)
    light("WaitingLamp", (-3050, 3380, 258), (242, 207, 165), 18, 620, downward=True)
    marker("UT_Care_Quiet", (-3030, 3320, 93))


def woodland_return():
    brick = asset("/Game/Environment/TitleSet/M_Title_brick2")
    moss = asset("/Game/Environment/TitleSet/M_Title_moss")
    pine = asset("/Game/Environment/TitleSet/SM_TitlePine")
    paving = material("terrazzo_tiles")
    iron = asset("/Game/Environment/Staging/M_DarkSteel")

    slab("WaitingDeck", -4860, -3880, 3270, 3600, paving)
    slab("ForestReturn", -4860, -4410, -285, 3280, paving)
    box("ForestGround", (-4400, 1770, -40), (2900, 4550, 59), moss, solid=False)
    wall("ReturnDeckNorth", True, 3600, -4860, -3880, brick, height=136)
    wall("ReturnDeckSouth", True, 3270, -4410, -3880, brick, height=123)
    wall("ForestPathWest", False, -4860, -285, 3600, brick, height=136)
    wall("ForestPathEast", False, -4410, -285, 3290, brick, height=117)

    rng = random.Random(114)
    for i in range(27):
        side = i % 2
        x = rng.randrange(-5610, -5000) if side else rng.randrange(-4350, -4205)
        y = 55 + i * 122 + rng.randrange(-100, 120)
        size = rng.uniform(0.73, 1.22)
        mesh(f"ReturnPine{i}", pine, (x, y, -11), (size, size, size), rng.randrange(360), solid=False)
    for i, y in enumerate((90, 720, 1410, 2240, 2980)):
        x = -4778 if i % 2 == 0 else -4470
        box(f"PathLampPost{i}", (x, y, 75), (8, 8, 150), iron)
        light(f"ReturnPathLight{i}", (x, y, 159), (209, 195, 160), 10, 480)
    for i, y in enumerate((540, 1750, 2760)):
        echo = furnishing(f"ChairBeyondWall{i}", "GreenChair_01", (-4934, y, 1), yaw=62, solid=False)
        tagged(echo, "Repeat")
        marker("UT_Care_Cue", (-4940, y + 35, 94))
    light("EchoFromOutside", (-4555, -165, 226), (166, 190, 220), 14, 525, downward=True)
    label("ReturnVerandaSign", "WERANDA", (-4565, -261, 249), 90)


def build_campaign():
    delivery_yard()
    delivery_passage()
    records_office()
    laundry_and_pumps()
    hydrotherapy()
    glasshouses()
    woodland_return()
    unreal.log("CARE_EXPANDED_CAMPAIGN_READY")


def check_story_gates():
    actors = KIT["ACTORS"].get_all_level_actors()
    for name in ("Breaker", "Closet", "Laundry", "Therapy", "HydroReturn", "Glasshouse", "Memorial", "Echo"):
        tag = unreal.Name("UT_Care_Gate" + name)
        matches = [actor for actor in actors if actor.actor_has_tag(tag)]
        if len(matches) != 1 or not matches[0].get_actor_enable_collision():
            raise RuntimeError(f"Expected one closed story gate for {tag}; found {len(matches)}")
    unreal.log("CARE_STORY_GATES_READY")
