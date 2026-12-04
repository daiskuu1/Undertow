"""Create a walkable UNDERTOW staging set alongside the team's apartment map."""

import math

import unreal


MAP = "/Game/Maps/L_Undertow_Staging"
PALETTE = "/Game/Environment/Staging"
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MATERIAL_EDIT = unreal.MaterialEditingLibrary
MESHES = {
    name: unreal.load_asset(f"/Engine/BasicShapes/{name}.{name}")
    for name in ("Cube", "Cylinder", "Sphere")
}


def material(name, color, roughness, metallic=0.0, emissive=0.0):
    path = f"{PALETTE}/M_{name}"
    existing = unreal.EditorAssetLibrary.load_asset(path)
    if existing:
        return existing
    result = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        f"M_{name}", PALETTE, unreal.Material, unreal.MaterialFactoryNew()
    )
    rgb = unreal.LinearColor(*color, 1)
    base = MATERIAL_EDIT.create_material_expression(result, unreal.MaterialExpressionConstant3Vector, -400, 0)
    base.set_editor_property("constant", rgb)
    MATERIAL_EDIT.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for property_name, value, y in (
        (unreal.MaterialProperty.MP_ROUGHNESS, roughness, 180),
        (unreal.MaterialProperty.MP_METALLIC, metallic, 360),
    ):
        scalar = MATERIAL_EDIT.create_material_expression(result, unreal.MaterialExpressionConstant, -400, y)
        scalar.set_editor_property("r", value)
        MATERIAL_EDIT.connect_material_property(scalar, "", property_name)
    if emissive:
        glow = MATERIAL_EDIT.create_material_expression(result, unreal.MaterialExpressionConstant3Vector, -400, 540)
        glow.set_editor_property("constant", unreal.LinearColor(*(x * emissive for x in color), 1))
        MATERIAL_EDIT.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MATERIAL_EDIT.recompile_material(result)
    unreal.EditorAssetLibrary.save_loaded_asset(result)
    return result


def spawn(cls, name, location, rotation=(0, 0, 0), tags=()):
    actor = ACTORS.spawn_actor_from_class(
        cls, unreal.Vector(*location), unreal.Rotator(*rotation)
    )
    if not actor:
        raise RuntimeError(f"Actor spawn failed: {name}")
    actor.set_actor_label(name)
    if tags:
        actor.set_editor_property("tags", [unreal.Name(tag) for tag in tags])
    return actor


def mesh(name, location, size, surf, shape="Cube", rotation=(0, 0, 0), tags=(), collision=True):
    actor = spawn(unreal.StaticMeshActor, name, location, rotation, tags)
    actor.set_actor_scale3d(unreal.Vector(*(axis / 100 for axis in size)))
    component = actor.static_mesh_component
    component.set_static_mesh(MESHES[shape])
    component.set_material(0, surf)
    if not collision:
        actor.set_actor_enable_collision(False)
    return actor


def box(name, surf, x0, x1, y0, y1, z0, z1, **options):
    return mesh(
        name, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
        (x1 - x0, y1 - y0, z1 - z0), surf, **options
    )


def point(name, location, rgb, intensity, radius, tags=()):
    actor = spawn(unreal.PointLight, name, location, tags=tags)
    component = actor.point_light_component
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_intensity(intensity)
    component.set_attenuation_radius(radius)
    component.set_light_color(unreal.LinearColor(*rgb, 1))
    component.set_editor_property("source_radius", 18.0)
    return actor


def marker(name, location, yaw=0):
    return spawn(unreal.TargetPoint, name, location, (0, 0, yaw), (name,))


def label(name, pos, value, color, yaw, size=34):
    actor = spawn(unreal.TextRenderActor, name, pos, (0, 0, yaw))
    component = actor.text_render
    component.set_text(unreal.Text(value))
    component.set_world_size(size)
    component.set_text_render_color(unreal.Color(*color, 255))
    component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    return actor


def ceiling_fixture(name, x, y, z, tint, amount, radius, tagged=False):
    mesh(name + "_Housing", (x, y, z + 6), (86, 24, 11), P["iron"])
    mesh(name + "_Diffuser", (x, y, z), (78, 16, 5), P["cold_glow"])
    return point(name, (x, y, z - 28), tint, amount, radius, ("UT_PressureLight",) if tagged else ())


def portal(name, y, z, opening, wall_start, wall_end, closed=False):
    left = opening - 59
    right = opening + 59
    box(name + "_LeftWall", P["plaster"], wall_start, left, y - 10, y + 10, z, z + 300)
    box(name + "_RightWall", P["plaster"], right, wall_end, y - 10, y + 10, z, z + 300)
    box(name + "_Header", P["plaster"], left, right, y - 10, y + 10, z + 216, z + 300)
    box(name + "_FrameL", P["wood"], left - 11, left + 3, y - 14, y + 14, z, z + 224)
    box(name + "_FrameR", P["wood"], right - 3, right + 11, y - 14, y + 14, z, z + 224)
    box(name + "_FrameTop", P["wood"], left - 11, right + 11, y - 14, y + 14, z + 214, z + 226)
    if closed:
        leaf = box(name + "_Leaf", P["door"], left + 3, right - 3, y - 3, y + 4, z + 2, z + 213,
                   tags=("UT_AcceptDoorMesh",))
        box(name + "_Handle", P["brass"], right - 21, right - 13, y - 15, y - 3, z + 96, z + 106,
            tags=("UT_AcceptDoorMesh",), collision=False)
        return leaf
    box(name + "_OpenLeaf", P["door"], left + 3, left + 10, y + 12, y + 122, z + 3, z + 211)
    return None


def lobby():
    box("LobbyFloor", P["floor"], 0, 720, -278, 278, -26, 0)
    box("LobbyCeiling", P["plaster"], 0, 620, -278, 278, 298, 322)
    for side in (-1, 1):
        y = 278 * side
        box("LobbyWall_" + str(side), P["plaster"], 0, 620, y - 12, y + 12, 0, 320)
        mesh("LobbyBaseboard_" + str(side), (300, y - side * 15, 7), (600, 7, 14), P["wood"])
        box("EntranceJamb_" + str(side), P["plaster"], -15, 0, side * 190 - 88, side * 190 + 88, 0, 320)
    box("EntranceHeader", P["plaster"], -24, 10, -102, 102, 223, 320)
    box("EntranceMat", P["mat"], 20, 190, -100, 100, 0, 2)
    box("LiftRecess", P["iron"], 310, 473, 260, 279, 0, 218)
    for x in (350, 433):
        mesh("LiftDoorPanel_" + str(x), (x, 250, 109), (78, 14, 215), P["black_metal"])
    box("LiftCallButton", P["brass"], 487, 507, 247, 264, 96, 123)
    label("LiftDigit", (460, 243, 241), "0", (180, 191, 170), -90, 28)
    for index in range(10):
        row, column = divmod(index, 5)
        x = 89 + column * 28
        z = 135 + row * 28
        mesh(f"PostBox_{index:02}", (x, -262, z), (26, 18, 26), P["iron"])
        mesh(f"PostBoxSlot_{index:02}", (x, -251, z + 5), (15, 2, 2), P["black_metal"])
    ceiling_fixture("LobbyFluorescent", 246, 30, 277, (0.66, 0.79, 0.86), 1800, 800)
    ceiling_fixture("StairSignLight", 552, 45, 277, (0.60, 0.73, 0.84), 1400, 610, True)
    label("StairSign", (568, -245, 224), "STAIRS", (216, 225, 209), 90, 23)
    marker("UT_LiftAudio", (397, 240, 156))
    marker("UT_EntranceRain", (-65, 0, 180))
    spawn(unreal.PlayerStart, "UT_LobbyStart", (215, 10, 96), tags=("UT_LobbyStart",))


def stairs():
    box("StairEastWall", P["plaster"], 1234, 1255, -280, 280, 0, 1285)
    for y in (-278, 278):
        mesh("StairTowerWall_" + str(y), (935, y, 639), (620, 22, 1278), P["plaster"])
    box("StairTowerRoof", P["plaster"], 610, 1250, -278, 278, 1260, 1285)
    for level in range(4):
        z = level * 320
        box(f"Landing_{level + 1}", P["floor"], 565, 726, -267, 267, z - 25, z)
        ceiling_fixture(f"LandingLight_{level + 1}", 670, 35, z + 276, (0.65, 0.78, 0.90), 1250, 620, True)
        label(f"FloorDigit_{level + 1}", (620, -260, z + 225), str(level + 1), (216, 225, 209), 90, 31)
        if level == 3:
            box("StairUpperGuard", P["iron"], 720, 736, -260, -10, z, z + 92)
            break
        box(f"MidLanding_{level + 1}", P["floor"], 1113, 1237, -267, 267, z + 138, z + 160)
        for flight, direction, lane_y, start_x in ((0, 1, -136, 724), (1, -1, 136, 1114)):
            for step in range(10):
                top = z + flight * 160 + (step + 1) * 16
                x = start_x + direction * (20 + 39 * step)
                mesh(f"Stair_{level}_{flight}_{step:02}", (x, lane_y, top - 8), (40, 222, 16), P["floor"])
                mesh(f"Nosing_{level}_{flight}_{step:02}", (x - direction * 18, lane_y, top + 0.6),
                     (4, 222, 1.2), P["iron"], collision=False)
            for step in (0, 3, 6, 9):
                x = start_x + direction * (20 + 39 * step)
                z_top = z + flight * 160 + (step + 1) * 16
                mesh(f"RailPost_{level}_{flight}_{step}", (x, lane_y / 8, z_top + 45),
                     (5, 5, 90), P["iron"], collision=False)
            pitch = -direction * math.degrees(math.atan2(160, 390))
            mesh(f"Handrail_{level}_{flight}", (920, lane_y / 8, z + flight * 160 + 172),
                 (420, 6, 7), P["iron"], rotation=(0, pitch, 0), collision=False)
        for y in (-255, 255):
            mesh(f"LandingPipe_{level}_{y}", (1211, y, z + 160), (9, 9, 320), P["iron"], "Cylinder")
        # A closed wall between the first and upper flight stops shortcuts across the well.
        box(f"StairwellDivider_{level}", P["iron"], 720, 1113, -9, 9, z + 54, z + 237)
    for z in (320,):
        box("ServiceLandingClose", P["plaster"], 550, 574, -267, 267, z, z + 300)


def hall(z, floor):
    box(f"HallFloor_{floor}", P["floor"], -277, 622, -11, 277, z - 24, z)
    box(f"HallCeiling_{floor}", P["plaster"], -277, 620, -11, 277, z + 295, z + 320)
    box(f"HallReturnWall_{floor}", P["plaster"], -278, 560, -23, -10, z, z + 300)
    box(f"HallEndWall_{floor}", P["plaster"], -288, -270, -11, 276, z, z + 300)
    # The upper landing is open toward the hall on the positive-Y flight.
    box(f"LandingGuard_{floor}", P["plaster"], 542, 558, -270, -11, z, z + 300)
    for x in (-165, 220, 488):
        ceiling_fixture(f"HallLamp_{floor}_{x}", x, 114, z + 275, (0.58, 0.71, 0.87), 1080, 625, True)
        mesh(f"HallServicePipe_{floor}_{x}", (x, 9, z + 247), (287, 6, 6), P["iron"], collision=False)
    mesh(f"HallBaseboard_{floor}", (143, -5, z + 7), (835, 9, 14), P["wood"])
    marker(f"UT_Hall_{floor}", (254, 121, z + 90), 180)


def room(z, fourth_floor=False):
    floor = "4B" if fourth_floor else "3B"
    door_x = -105 if fourth_floor else 368
    box(f"RoomFloor_{floor}", P["wood"], -278, 558, 270, 798, z - 23, z)
    box(f"RoomBackWall_{floor}", P["plaster"], -278, 558, 790, 811, z, z + 300)
    box(f"RoomSideWallL_{floor}", P["plaster"], -292, -270, 270, 808, z, z + 300)
    box(f"RoomSideWallR_{floor}", P["plaster"], 545, 567, 270, 808, z, z + 300)
    box(f"RoomCeiling_{floor}", P["plaster"], -280, 558, 270, 810, z + 295, z + 321)
    portal(f"Door_{floor}", 272, z, door_x, -276, 555, fourth_floor)
    mesh(f"RoomNumberBacking_{floor}", (door_x, 255, z + 181), (45, 7, 24), P["black_metal"], collision=False)
    label(f"RoomNumber_{floor}", (door_x, 250, z + 179), floor, (237, 220, 183), -90, 22)
    point(f"RoomLight_{floor}", (101, 565, z + 266), (1.0, 0.69, 0.43), 1950, 690)
    mesh(f"RoomLampShade_{floor}", (101, 565, z + 270), (44, 44, 17), P["warm_glow"], "Cylinder")
    mesh(f"TableTop_{floor}", (107, 593, z + 78), (172, 87, 7), P["wood"])
    for x in (34, 180):
        for y in (560, 626):
            mesh(f"TableLeg_{floor}_{x}_{y}", (x, y, z + 36), (8, 8, 74), P["wood"])
    mesh(f"ColdWindow_{floor}", (24, 788, z + 180), (197, 8, 107), P["glass"], collision=False)
    for x in (-73, 24, 121):
        mesh(f"WindowStile_{floor}_{x}", (x, 781, z + 179), (6, 6, 110), P["iron"])
    for y in (515, 660):
        mesh(f"ChairSeat_{floor}_{y}", (117, y, z + 47), (44, 42, 4), P["wood"])
        mesh(f"ChairBack_{floor}_{y}", (117, y + (-20 if y < 593 else 20), z + 75), (43, 4, 48), P["wood"])
        for x in (101, 134):
            mesh(f"ChairStand_{floor}_{y}_{x}", (x, y, z + 23), (5, 37, 46), P["wood"])
    if fourth_floor:
        for x in (71, 152):
            mesh(f"Mug_4B_{x}", (x, 584, z + 87), (9, 9, 10), P["ceramic"], "Cylinder", collision=False)
        mesh("Kettle_4B", (36, 614, z + 94), (22, 22, 24), P["iron"], "Cylinder", collision=False)
        mesh("Door4BLightHousing", (door_x, 232, z + 249), (53, 24, 17), P["black_metal"])
        mesh("Door4BLightLens", (door_x, 227, z + 239), (43, 21, 6), P["warm_glow"],
             tags=("UT_FinaleLightLens",), collision=False)
        light = point("Door4BLight", (door_x, 219, z + 233), (1.0, 0.70, 0.39), 1850, 440,
                      ("UT_FinaleLight",))
        light.point_light_component.set_visibility(False)
        marker("UT_End_4B", (door_x, 234, z + 126), 90)
        marker("UT_End_4B_Camera", (door_x, 371, z + 154), 47)
        return
    mesh("MemoryEnvelope", (100, 573, z + 83), (19, 13, 0.6), P["paper"], collision=False)
    mesh("PackingBox", (142, 617, z + 96), (42, 34, 29), P["cardboard"])
    marker("UT_Memory_3B", (100, 571, z + 87), 90)
    marker("UT_Pack_3B", (144, 608, z + 111), 90)
    marker("UT_Radio_3B", (64, 614, z + 85), -90)
    # Wardrobe body leaves a navigable inner volume and a clear exit in front.
    box("WardrobeBack", P["wood"], 415, 540, 770, 777, z, z + 210)
    box("WardrobeSideL", P["wood"], 414, 421, 695, 773, z, z + 210)
    box("WardrobeSideR", P["wood"], 535, 542, 695, 773, z, z + 210)
    box("WardrobeTop", P["wood"], 414, 542, 694, 777, z + 207, z + 214)
    box("WardrobeDoor", P["wood"], 414, 461, 685, 693, z + 2, z + 201)
    marker("UT_Hide_3B", (476, 690, z + 105), 90)
    marker("UT_Hide_3B_Inside", (478, 730, z + 91), -90)
    marker("UT_Hide_3B_Exit", (478, 625, z + 91), -90)


def exterior():
    box("ParkingGround", P["asphalt"], -820, 12, -365, 365, -26, -0.5)
    box("CoveredEntry", P["iron"], -183, 15, -167, 167, 255, 275)
    for y in (-161, 161):
        mesh(f"EntryPost_{y}", (-151, y, 128), (12, 12, 257), P["iron"])
    point("ExteriorBlueFill", (-254, -157, 250), (0.44, 0.60, 0.80), 3350, 1050)
    point("VanWarmLight", (-366, 242, 240), (1.0, 0.65, 0.37), 2000, 580)
    box("SeaWall", P["plaster"], -840, -812, -371, 371, 0, 120)
    for y in (-371, 371):
        mesh(f"ParkingSide_{y}", (-412, y, 49), (830, 22, 98), P["plaster"])
    van = (-563, 159)
    mesh("VanLowerBody", (*van, 75), (430, 173, 100), P["door"])
    mesh("VanCabin", (-591, van[1], 141), (350, 158, 69), P["door"])
    mesh("VanRoof", (-592, van[1], 179), (350, 163, 12), P["door"])
    mesh("VanWindscreen", (-755, van[1], 147), (7, 144, 52), P["glass"])
    mesh("VanFrontBumper", (-782, van[1], 54), (12, 177, 14), P["black_metal"])
    mesh("VanRearBumper", (-340, van[1], 54), (19, 178, 14), P["black_metal"])
    for y in (91, 225):
        mesh(f"VanRearWindow_{y}", (-414, y, 148), (5, 62, 42), P["glass"], collision=False)
        mesh(f"VanTailLight_{y}", (-344, y, 98), (7, 14, 30), P["red_glow"], collision=False)
    for x in (-702, -425):
        for y in (72, 246):
            mesh(f"VanTire_{x}_{y}", (x, y, 35), (70, 70, 19), P["mat"], "Cylinder", (90, 0, 0))
            side = -1 if y < van[1] else 1
            mesh(f"VanHub_{x}_{y}", (x, y + 10 * side, 35), (37, 37, 4), P["iron"], "Cylinder",
                 (90, 0, 0), collision=False)
    marker("UT_Van_Interact", (-330, 158, 111), 180)
    marker("UT_Van_DoorAudio", (-366, 164, 125), 180)
    marker("UT_CoastHorn", (-804, 30, 123))


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        raise RuntimeError(f"The staging map already exists: {MAP}")
    if not LEVELS.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}")

    P.update({
        "plaster": material("PaintedConcrete", (0.23, 0.255, 0.255), 0.82),
        "floor": material("WornTerrazzo", (0.115, 0.130, 0.132), 0.47),
        "asphalt": material("WetAsphalt", (0.030, 0.034, 0.040), 0.29),
        "wood": material("ApartmentTimber", (0.21, 0.112, 0.061), 0.68),
        "door": material("PaintedSteel", (0.088, 0.13, 0.136), 0.49, 0.19),
        "iron": material("GalvanizedIron", (0.16, 0.17, 0.178), 0.42, 0.68),
        "black_metal": material("DarkSteel", (0.055, 0.065, 0.07), 0.52, 0.42),
        "brass": material("DullBrass", (0.24, 0.17, 0.079), 0.47, 0.68),
        "paper": material("CardPaper", (0.57, 0.49, 0.40), 0.86),
        "cardboard": material("PackingCard", (0.31, 0.18, 0.084), 0.93),
        "mat": material("BlackRubber", (0.022, 0.024, 0.030), 0.94),
        "glass": material("WetWindow", (0.044, 0.071, 0.092), 0.13, 0.21),
        "ceramic": material("Ceramic", (0.66, 0.59, 0.44), 0.34),
        "cold_glow": material("ColdFluorescent", (0.55, 0.70, 0.84), 0.48, emissive=0.8),
        "warm_glow": material("AmberDiffuser", (0.77, 0.52, 0.25), 0.52, emissive=0.9),
        "red_glow": material("TailLight", (0.34, 0.033, 0.023), 0.35, emissive=0.9),
    })
    lobby()
    exterior()
    stairs()
    for index, z in enumerate((640, 960), start=3):
        hall(z, index)
        room(z, fourth_floor=index == 4)
    marker("UT_Tenant_N1_Glimpse", (-235, 89, 641), 0)
    marker("UT_Tenant_N2_Enter", (-213, 92, 641), 0)
    marker("UT_Tenant_N2_HidePass", (372, 385, 641), 90)
    marker("UT_PipeAudio", (1191, 225, 525))
    if not LEVELS.save_current_level():
        raise RuntimeError(f"Map save failed: {MAP}")
    unreal.log(f"UNDERTOW_STAGING_READY {MAP}")


P = {}
if __name__ == "__main__":
    main()
