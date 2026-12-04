"""Close the block's shell and connect the woodland, pump house and sea wall."""

from pathlib import Path
import math
import random
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_staging_apartment import MAP, ACTORS, LEVELS, mesh, point, label, marker
from import_panel_van import load_mesh


SCENE = {}
PALETTE = {}
RNG = random.Random(901)
TAGS = ("UT_ExpandedWorld",)
STAGING = "/Game/Environment/Staging"
TITLE = "/Game/Environment/TitleSet"


def place(name, surface, bounds, *, yaw=0, pitch=0, shape="Cube", collision=True, tags=()):
    x0, x1, y0, y1, z0, z1 = bounds
    actor = mesh(name, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                 (x1 - x0, y1 - y0, z1 - z0), PALETTE[surface], shape,
                 rotation=(0, pitch, yaw), tags=TAGS + tags, collision=collision)
    if any(tag in tags for tag in ("UT_ForestGateLeaf", "UT_PumpDoorLeaf", "UT_ReceiverDoorLeaf",
                                  "UT_PressureWheel", "UT_BypassWheel")):
        actor.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    return actor


def fixture(name, xyz, color, strength, radius):
    actor = point(name, xyz, color, strength, radius, tags=TAGS)
    actor.point_light_component.set_editor_property("cast_shadows", True)
    return actor


def prop(name, key, xyz, yaw=0, size=None):
    source = unreal.load_asset(f"/Game/Environment/Props/Campaign/{key}")
    if not source:
        raise RuntimeError(f"Import {key} before rebuilding the map")
    actor = place(name, "trim", (xyz[0] - 50, xyz[0] + 50, xyz[1] - 50, xyz[1] + 50,
                  xyz[2] - 50, xyz[2] + 50), yaw=yaw, collision=False)
    actor.static_mesh_component.set_static_mesh(source)
    actor.static_mesh_component.set_material(0, source.get_material(0))
    if size:
        bounds = source.get_bounding_box()
        dimensions = bounds.max - bounds.min
        scale = unreal.Vector(size[0] / dimensions.x, size[1] / dimensions.y, size[2] / dimensions.z)
        actor.set_actor_scale3d(scale)
    return actor


def text(name, xyz, copy, yaw, size=17):
    actor = label(name, xyz, copy, (201, 202, 177), yaw, size)
    actor.set_editor_property("tags", [unreal.Name(TAGS[0])])
    return actor


def mark(name, xyz, yaw=0):
    actor = marker(name, xyz, yaw)
    actor.set_editor_property("tags", [unreal.Name(name), unreal.Name(TAGS[0])])
    return actor


def battery(name, key, xyz, facing):
    x, y, z = xyz
    tag = (f"UT_Cell_{key}",)
    for offset in (-4, 4):
        bounds = (x - 3.2, x + 3.2, y + offset - 2.8, y + offset + 2.8, z, z + 5.2)
        place("Flashlight cell sleeve", "red", bounds, shape="Cylinder", pitch=90,
              collision=False, tags=tag)
        cap = (x + 2.7, x + 3.8, y + offset - 2.2, y + offset + 2.2, z + .7, z + 4.5)
        place("Flashlight cell terminal", "brass", cap, shape="Cylinder", pitch=90,
              collision=False, tags=tag)
    mark(name, (x, y, z + 14), facing)

def hide(actor):
    actor.set_actor_hidden_in_game(True)
    actor.set_actor_enable_collision(False)


def reposition(name, xyz, yaw=0, scale=None):
    actor = SCENE[name]
    actor.set_actor_location(unreal.Vector(*xyz), False, False)
    actor.set_actor_rotation(unreal.Rotator(yaw=yaw), False)
    if scale:
        actor.set_actor_scale3d(unreal.Vector(*(value / 100 for value in scale)))
    return actor


def shell():
    place("North masonry envelope", "wall", (-310, 1277, -316, -289, -22, 1305))
    place("West masonry upper envelope", "wall", (-319, -294, -312, 832, 316, 1305))
    place("East masonry envelope", "wall", (1254, 1278, -312, 838, -22, 1305))
    place("South masonry upper envelope", "wall", (-314, 1278, 818, 844, 618, 1305))
    place("Upper roof slab", "dark", (-311, 1277, -310, 844, 1273, 1310))
    place("Lower south wall backing", "wall", (0, 724, 287, 310, -12, 618))
    place("North stairs ceiling seam", "wall", (617, 640, -288, -249, 298, 323))
    place("South stairs ceiling seam", "wall", (617, 640, 249, 287, 298, 323))
    for height in (640, 960):
        place(f"Upper floor closure {height}", "wall", (-293, -268, -26, 827, height + 283, height + 319))
        place(f"Stair landing ceiling return {height}", "wall", (555, 583, -266, -18, height + 284, height + 318))
    for f, z in (("3B", 640), ("4B", 960)):
        # Put the plaque on the jamb wall. The 3B leaf is open and the 4B leaf moves.
        door_x = 368 if f == "3B" else -105
        x = door_x + 89
        reposition(f"RoomNumberBacking_{f}", (x, 260.5, z + 171), scale=(35, 3.5, 23))
        reposition(f"RoomNumber_{f}", (x, 258, z + 179), -90)
        SCENE[f"RoomNumber_{f}"].text_render.set_world_size(16)
    place("Stairwell masonry core", "wall", (727, 1106, -13, 13, -12, 1262))
    for f in range(3):
        z = 320 * f
        hide(SCENE[f"StairwellDivider_{f}"])
        for flight, direction, lane, start in ((0, 1, -136, 724), (1, -1, 136, 1114)):
            hide(SCENE[f"Handrail_{f}_{flight}"])
            for index in (0, 3, 6, 9):
                hide(SCENE[f"RailPost_{f}_{flight}_{index}"])
            top = z + 160 * flight + 79
            slope = math.degrees(math.atan2(160, 390)) * direction
            place(f"Continuous stair soffit {f}/{flight}", "wall",
                  (707, 1131, lane - 109, lane + 109, top - 27, top - 12),
                  pitch=slope, collision=False)
            wall_side = -1 if lane < 0 else 1
            y = wall_side * 241
            rail_z = top + 92
            place(f"Wall mounted handrail {f}/{flight}", "iron",
                  (707, 1131, y - 3.3, y + 3.3, rail_z - 3, rail_z + 3),
                  pitch=slope, collision=False)
            for x in (777, 912, 1054):
                bracket_z = rail_z + direction * (x - 919) * 160 / 390
                place(f"Wall rail mount {f}/{flight}/{x}", "iron",
                      (x - 3, x + 3, min(y, y + 25 * wall_side), max(y, y + 25 * wall_side),
                       bracket_z - 12, bracket_z - 7), collision=False)
        fixture(f"Landing wall light {f + 1}", (1165, -167, z + 286), (.62, .72, .79), 285, 460)
    for name in ("Door4BLight",):
        SCENE[name].point_light_component.set_intensity(690)
    place("Babcia's note in the mailbox", "card", (136, 158, -249, -246, 147, 168),
          yaw=10, collision=False)
    mark("UT_MailboxNote", (146, -228, 157), -90)
    place("4B report folder", "card", (105, 137, 595, 624, 1041, 1044), yaw=-12, collision=False,
          tags=("UT_ReportIn4B",))
    place("4B report pages", "trim", (110, 133, 597, 622, 1044, 1045), yaw=-12, collision=False,
          tags=("UT_ReportIn4B",))


def caretaker():
    hide(SCENE["ServiceLandingClose"])
    place("2A plank floor", "wood", (-504, 574, -279, 276, 297, 320))
    place("2A concrete undercroft soffit", "wall", (-510, 3, -286, 287, 280, 298))
    place("2A undercroft crossbeam", "wall", (-502, -459, -318, 318, 263, 302))
    for y in (-302, 302):
        place("2A undercroft masonry pier", "wall", (-504, -458, y - 16, y + 16, -12, 277))
    place("2A ceiling", "wall", (-510, 575, -288, 290, 614, 641))
    place("2A back wall", "wall", (-520, -497, -285, 293, 320, 629))
    place("2A outer wall north", "wall", (-518, 573, -294, -272, 320, 627))
    place("2A outer wall south", "wall", (-518, 574, 272, 293, 320, 627))
    place("2A entry southern panel", "wall", (554, 576, -279, 42, 320, 627))
    place("2A entry northern panel", "wall", (554, 576, 227, 277, 320, 627))
    place("2A entry header", "wall", (550, 574, 41, 229, 544, 628))
    place("2A frame top", "wood", (548, 580, 41, 229, 537, 550), collision=False)
    for y in (41, 225):
        place("2A frame side", "wood", (546, 580, y - 6, y + 6, 320, 546), collision=False)
    text("2A hall plate", (582, 256, 497), "2A", 0, 20)
    text("2A little office plaque", (574, -78, 519), "DOZORCA", 0)
    place("Caretaker interior wall", "wall", (-517, 142, -16, 5, 320, 622))
    return_desk = place("Caretaker return desk", "wood", (35, 146, 40, 162, 320, 404))
    return_desk.set_actor_hidden_in_game(True)
    prop("2A writing desk", "SM_ArchiveDesk", (90.5, 101, 320), 90, (122, 111, 84))
    filing = place("Caretaker filing table", "wood", (-379, -259, 100, 249, 320, 404))
    filing.set_actor_hidden_in_game(True)
    prop("2A filing desk", "SM_ArchiveDesk", (-320, 174.5, 320), 90, (149, 120, 84))
    place("Caretaker old filing cabinet", "iron", (-503, -432, 35, 151, 320, 533))
    for z in range(345, 525, 35):
        place("Filing cabinet label slot", "trim", (-429, -425, 67, 117, z, z + 5), collision=False)
    prop("Caretaker cloth ledger", "SM_DutyLedger", (98, 131, 404), 19)
    place("Caretaker key plate", "trim", (-353, -310, 139, 158, 405, 410), collision=False)
    place("Caretaker key", "brass", (-337, -320, 143, 149, 410, 413), collision=False,
          tags=("UT_CaretakerKeyProp",))
    mark("UT_Registry", (159, 130, 411), 0)
    mark("UT_CaretakerKey", (-330, 165, 424), 90)
    battery("UT_BatteryCaretaker", "battery_caretaker", (-304, 221, 404), 90)
    fixture("Warm desk corner", (145, 171, 565), (1.0, .74, .44), 880, 660)
    fixture("Weak bulb over cabinet", (-403, 142, 567), (1.0, .77, .53), 640, 560)


def flat_alcove():
    place("3B alcove divider low run", "wall", (-40, -20, 286, 479, 640, 939))
    place("3B alcove divider high run", "wall", (-40, -20, 607, 793, 640, 939))
    place("3B alcove header", "wood", (-43, -16, 475, 610, 848, 939))
    place("3B archive cabinet", "wood", (-251, -197, 546, 739, 640, 783))
    for z in (686, 727):
        place("3B drawer handle", "brass", (-198, -188, 604, 648, z, z + 6), collision=False)
    place("3B reading chair", "wood", (-211, -157, 406, 456, 639, 691))
    place("3B chair upper back", "wood", (-210, -158, 403, 411, 681, 747))
    place("3B stair side rug", "card", (-178, -58, 471, 610, 640, 641.6), collision=False)
    place("Cassette shell", "iron", (-225, -207, 635, 648, 784, 788), yaw=-12, collision=False)
    for y in (639, 644):
        place("Cassette spool", "brass", (-221, -220, y - 1, y + 1, 788, 788.8),
              shape="Cylinder", collision=False)
    mark("UT_CassetteHidden", (-184, 642, 802), 180)
    fixture("3B alcove lamp", (-185, 577, 833), (1, .74, .41), 370, 430)
    place("3B switch rail", "trim", (-15, -12, 453, 475, 744, 770), collision=False)


def outside():
    for name in ("SeaWall", "Seawall cap", "ParkingSide_-371", "ParkingSide_371",
                 "Coastal night sky", "Water beyond the seawall", "South breakwater", "North breakwater"):
        if name in SCENE:
            hide(SCENE[name])
    place("Parking retaining wall left return", "wall", (-840, -812, -367, -157, -6, 115))
    place("Parking retaining wall right return", "wall", (-840, -812, 382, 723, -6, 115))
    place("Continuous forest ground", "soil", (-8460, 1610, -6190, 6190, -96, -15))
    place("Coastal access road", "asphalt", (-8460, -815, -147, 385, -31, -1))
    place("Parking approach left curb", "wall", (-2200, -820, -161, -148, -15, 5))
    place("Parking approach right curb", "wall", (-2200, -820, 384, 396, -15, 5))
    place("Cabin branch path", "soil", (-3735, -3410, 340, 1220, -31, -3))
    place("Pumping station access path", "soil", (-6140, -5810, -1000, -130, -31, -3))
    place("Dock ramp", "wood", (-8740, -8240, 4, 260, -22, 0))
    place("Breakwater deck", "wall", (-11200, -8450, 0, 267, -43, 0))
    place("Beacon apron", "wall", (-11545, -10855, -273, 557, -54, 0))
    place("Offshore water", "water", (-25000, -8448, -24400, 24500, -137, -127), collision=False)
    # Shore rail gaps exist only where the deck meets the access road.
    for y0, y1 in ((-6200, 0), (267, 6200)):
        place("Sea rail outside the boardwalk", "iron", (-8448, -8420, y0, y1, -14, 105))
    for y in (-10, 274):
        place("Breakwater guard", "iron", (-11210, -8450, y - 6, y + 6, -1, 100))
    for name, bounds in (
        ("Apron west guard", (-11543, -11530, -271, 555, -5, 105)),
        ("Apron south guard", (-11540, -10855, -273, -260, -5, 105)),
        ("Apron north guard", (-11540, -10855, 544, 557, -5, 105)),
        ("Apron east south guard", (-10867, -10854, -273, -1, -5, 105)),
        ("Apron east north guard", (-10867, -10854, 269, 557, -5, 105)),
    ):
        place(name, "iron", bounds)
    for y in (-6160, 6090):
        place("Forest escarpment", "earthwall", (-8470, 1620, y, y + 75, -16, 250))
    place("Escarpment inland", "earthwall", (1538, 1620, -6190, 6190, -16, 240))
    sky = place("Night sky dome", "sky", (-34000, 34000, -34000, 34000, -34000, 34000),
                shape="Sphere", collision=False)
    sky.static_mesh_component.set_cast_shadow(False)

    for x, y, label_text in ((-1120, 344, "DROGA"), (-3910, 486, "CHATKA"),
                             (-6230, -180, "POMPOWNIA"), (-8195, 297, "FALOCHRON")):
        place("Road sign post", "iron", (x - 4, x + 4, y - 4, y + 4, -2, 164))
        place("Road sign face", "trim", (x - 11, x + 11, y - 78, y + 78, 118, 157), collision=False)
        text(f"Sign {label_text}", (x + 12, y, 147), label_text, 0, 15)
    for x, y, name in ((-1270, 355, "Drive"), (-2470, 352, "Gate"), (-3660, 372, "Cabin junction"),
                       (-5230, 350, "Far turnout"), (-6080, -145, "Pump turn"),
                       (-7670, 355, "Seawall turn"), (-9350, 240, "Breakwater"),
                       (-10570, 241, "Beacon approach")):
        place(f"{name} lamp pole", "iron", (x - 6, x + 6, y - 6, y + 6, 0, 328))
        place(f"{name} lamp bracket", "iron", (x - 12, x + 12, y - 41, y + 12, 311, 327), collision=False)
        place(f"{name} lamp glass", "amber", (x - 13, x + 13, y - 55, y - 16, 306, 314), collision=False)
        fixture(f"{name} lamp falloff", (x, y - 39, 291), (1.0, .70, .44), 2100, 810)
    for y0, y1 in ((-6160, -144), (383, 6135)):
        place("Forest service fence", "earthwall", (-2460, -2429, y0, y1, -10, 155))
    for y in (-145, 382):
        place("Forest gate pillar", "wall", (-2480, -2413, y - 29, y + 29, -7, 205))
    place("Forest service gate", "iron", (-2454, -2435, -146, 384, -3, 150), tags=("UT_ForestGateLeaf",))
    text("Forest gate plate", (-2409, 382, 162), "LAS", 0)
    mark("UT_ForestGate", (-2410, 95, 106))
    forest()


def forest():
    pine = unreal.load_asset(f"{TITLE}/SM_TitlePine")
    if not pine:
        raise RuntimeError("Missing woodland pine")
    source = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "TitleSet"
    low = load_mesh("SM_ExteriorPine", source, "/Game/Environment/Exterior")
    if not isinstance(low, unreal.StaticMesh):
        raise RuntimeError("Missing background woodland pine")
    did_change = False
    for i, key in enumerate(("bark", "pine1", "pine2", "pine3")):
        material = unreal.load_asset(f"{TITLE}/M_Title_{key}")
        if low.get_material(i) != material:
            low.set_material(i, material)
            did_change = True
    if did_change and not unreal.EditorAssetLibrary.save_loaded_asset(low):
        raise RuntimeError("Could not save the pine's background materials")
    for x in range(-8300, 850, 625):
        for y in range(-4620, 4510, 695):
            px, py = x + RNG.uniform(-165, 165), y + RNG.uniform(-160, 160)
            if -525 < py < 750 or (px > -1700 and -1050 < py < 1100):
                continue
            if -4510 < px < -2700 and 420 < py < 2320:
                continue
            if -6840 < px < -5160 and -2130 < py < 0:
                continue
            if -3660 < px < -2790 and -3960 < py < -135:
                continue
            if RNG.random() < .24:
                continue
            height = RNG.uniform(.70, 1.53)
            actor = place("Woodland conifer", "pine", (px - 50, px + 50, py - 50, py + 50, -65, 35),
                          yaw=RNG.uniform(0, 360), collision=False)
            actor.static_mesh_component.set_static_mesh(pine if px > -2500 else low)
            actor.static_mesh_component.set_cast_shadow(px > -3000 and abs(py) < 2250)
            actor.set_actor_scale3d(unreal.Vector(height * .85, height * .85, height))
            if abs(py) < 2350:
                place("Trunk collision and roots", "earthwall",
                      (px - 15, px + 15, py - 15, py + 15, -16, 143), shape="Cylinder")
    for x, y in ((-1420, -630), (-1940, 798), (-3300, 800), (-4400, 660), (-5870, -443),
                 (-7100, 722), (-7950, -480)):
        fixture("Cold spill on trees", (x, y, 640), (.44, .59, .82), 11300, 1460)
    for index in range(65):
        x, y = RNG.uniform(-8150, -1160), RNG.choice((-1, 1)) * RNG.uniform(505, 3880)
        if -4450 < x < -2780 and 500 < y < 2210:
            continue
        if -6810 < x < -5140 and -2120 < y < 0:
            continue
        size = RNG.uniform(35, 135)
        place("Rock and moss", "earthwall", (x - size, x + size, y - size * .7, y + size * .7,
                                           -42, RNG.uniform(0, 42)), shape="Sphere",
              yaw=RNG.uniform(0, 360), collision=False)


def cabin():
    place("Cabin foundation floor", "wood", (-4140, -3040, 1080, 1855, -21, 0))
    place("Cabin west plank wall", "wood", (-4147, -4124, 1080, 1862, 0, 326))
    place("Cabin east plank wall", "wood", (-3058, -3035, 1080, 1862, 0, 326))
    place("Cabin rear plank wall", "wood", (-4150, -3035, 1838, 1862, 0, 326))
    place("Cabin front wall west", "wood", (-4147, -3712, 1076, 1100, 0, 326))
    place("Cabin front wall east", "wood", (-3452, -3034, 1076, 1100, 0, 326))
    place("Cabin entrance header", "wood", (-3722, -3443, 1075, 1102, 225, 326))
    place("Cabin vestibule strip", "wood", (-3733, -3410, 963, 1102, -24, -2))
    for side in (-1, 1):
        center_y = 1468 + side * 212
        pitch = side * 26
        place("Cabin slate roof", "roof", (-3830, -3353, center_y - 626, center_y + 626, 403, 433),
              yaw=90, pitch=-pitch)
    for index in range(10):
        half = 377 - index * 36
        z = 325 + index * 18
        for x in (-4138, -3043):
            place("Cabin timber gable", "wood", (x - 11, x + 11, 1468 - half, 1468 + half, z, z + 19))
    place("Cabin finished ceiling", "wood", (-4148, -3033, 1079, 1863, 306, 326))
    note_desk = place("Cabin note desk", "wood", (-3992, -3816, 1702, 1826, 0, 89))
    note_desk.set_actor_hidden_in_game(True)
    prop("Cabin writing desk", "SM_ArchiveDesk", (-3904, 1764, 0), 180, (176, 124, 89))
    place("Cabin bunk frame", "wood", (-3304, -3159, 1511, 1793, 0, 35))
    place("Cabin wool mattress", "card", (-3300, -3163, 1515, 1786, 35, 49))
    prop("Cabin duty book", "SM_DutyLedger", (-3897, 1742, 89), -17)
    prop("Cold stove", "SM_CabinStove", (-3970, 1330, 0), 78)
    place("Cabin heavy shelf", "wood", (-4113, -4067, 1278, 1612, 0, 184))
    place("Cabin small toy", "brass", (-4098, -4077, 1275, 1310, 185, 202), shape="Sphere", collision=False)
    mark("UT_CabinReceipt", (-3892, 1704, 105), 90)
    mark("UT_CabinToy", (-4082, 1264, 183), 90)
    fixture("Cabin porch lantern", (-3590, 1050, 229), (1, .60, .28), 1550, 590)
    fixture("Cabin table lamp", (-3800, 1570, 234), (1, .76, .50), 1600, 620)
    fixture("Cabin bunk reflected moon", (-3260, 1680, 241), (.45, .60, .82), 470, 560)
    text("Cabin number", (-3740, 1073, 193), "CHATKA", -90)


def pumphouse():
    place("Pump hall floor", "floor", (-6590, -5270, -2180, -800, -27, 0))
    place("Pump west walls", "wall", (-6604, -6577, -2190, -787, 0, 385))
    place("Pump east walls", "wall", (-5280, -5251, -2190, -787, 0, 385))
    place("Pump south walls", "wall", (-6602, -5251, -2202, -2173, 0, 385))
    place("Pump north jamb left", "wall", (-6600, -6104, -817, -788, 0, 385))
    place("Pump north jamb right", "wall", (-5830, -5251, -817, -788, 0, 385))
    place("Pump lintel", "wall", (-6115, -5818, -822, -783, 250, 386))
    place("Pump roof", "wall", (-6610, -5240, -2208, -775, 377, 403))
    place("Pump sliding door", "iron", (-6105, -5830, -812, -790, 0, 249), tags=("UT_PumpDoorLeaf",))
    place("Pump switch office partition", "wall", (-6578, -6030, -1620, -1601, 0, 344))
    place("Pump motor", "iron", (-5620, -5443, -1548, -1245, 0, 119), shape="Cylinder")
    place("Pump motor base", "wall", (-5654, -5402, -1600, -1203, 0, 22))
    place("Pump pipe horizontal", "iron", (-5957, -5533, -1481, -1420, 114, 173),
          shape="Cylinder", pitch=90)
    place("Pump pipe riser", "iron", (-5648, -5574, -1439, -1365, 102, 351), shape="Cylinder")
    for x in (-6535, -5395):
        place("Pump utility high pipe", "iron", (x - 13, x + 13, -2167, -840, 278, 304))
    place("Valve living pipe", "iron", (-5605, -5542, -1052, -989, 0, 256), shape="Cylinder")
    place("Valve wheel", "red", (-5641, -5600, -1052, -987, 103, 169), shape="Cylinder", pitch=90,
          tags=("UT_PressureWheel",))
    for offset in (-19, 0, 19):
        place("Valve spoke", "iron", (-5643, -5639, -1029 + offset, -1025 + offset, 109, 163),
              collision=False, tags=("UT_PressureWheel",))
    mark("UT_PumpDoor", (-5972, -776, 110), -90)
    mark("UT_PressureValve", (-5664, -1015, 136), 0)
    place("Bypass vertical pipe", "iron", (-5460, -5398, -1718, -1657, 0, 266), shape="Cylinder")
    place("Bypass wheel", "brass", (-5489, -5443, -1730, -1646, 100, 177), shape="Cylinder", pitch=90,
          tags=("UT_BypassWheel",))
    mark("UT_PressureBypass", (-5518, -1689, 136), 0)
    text("Intake label", (-5638, -1021, 200), "WLOT", 180, 12)
    text("Bypass label", (-5487, -1689, 203), "POMOCNICZY", 180, 12)
    desk = place("Pump office desk", "wood", (-6488, -6281, -2070, -1936, 0, 87))
    desk.set_actor_hidden_in_game(True)
    prop("Pump report desk", "SM_ArchiveDesk", (-6385, -2003, 0), 180, (207, 134, 87))
    prop("Pump's official report", "SM_DutyLedger", (-6380, -2014, 87), 33)
    place("Pump office stool", "wood", (-6430, -6382, -1880, -1837, 0, 45))
    mark("UT_PumpLog", (-6382, -1910, 105), -90)
    fixture("Pump control overhead", (-5740, -1110, 278), (.64, .75, .86), 2250, 890)
    fixture("Pump office desk bulb", (-6383, -1909, 242), (1, .77, .53), 1550, 790)
    fixture("Pump approach sconce", (-5980, -742, 214), (.61, .74, .87), 1800, 665)
    text("Pump exterior plaque", (-5767, -786, 212), "POMPOWNIA", 90, 21)
    place("Pump spare battery rack", "iron", (-6063, -6049, -1522, -1438, 77, 91))
    for y in (-1506, -1453):
        place("Pump rack upright", "iron", (-6067, -6055, y - 4, y + 4, 0, 87))
    battery("UT_BatteryPump", "battery_pump", (-6038, -1477, 91), 0)


def extra_landmarks():
    place("Bus shelter foundation", "wall", (-1900, -1305, 414, 777, -22, 1))
    place("Bus shelter back panel", "wood", (-1892, -1314, 732, 759, 0, 225))
    place("Bus shelter sloped roof", "roof", (-1910, -1295, 399, 768, 216, 233), pitch=4)
    for x in (-1868, -1341):
        place("Shelter front post", "iron", (x - 7, x + 7, 438, 451, 0, 227))
    for x in (-1766, -1444):
        place("Bus bench bracket", "iron", (x - 10, x + 10, 641, 692, 2, 45))
    place("Bus bench timber seat", "wood", (-1795, -1417, 629, 693, 43, 53))
    place("Bus stop painted board", "trim", (-1763, -1431, 727, 734, 112, 203), collision=False)
    text("Old bus timetable heading", (-1597, 726, 194), "AUTOBUS", -90, 17)
    for index in range(5):
        row = 120 + index * 12
        place("Timetable worn rule", "card", (-1742, -1453, 722, 726, row, row + 2.3), collision=False)
    place("Photograph folded into the board", "card", (-1548, -1517, 717, 721, 135, 157),
          yaw=6, collision=False)
    mark("UT_BusPhoto", (-1530, 705, 144), -90)
    fixture("Bus stop fluorescents", (-1568, 559, 204), (.63, .73, .85), 1120, 520)

    place("South ranger trail", "soil", (-3375, -3045, -3745, -122, -27, -2))
    place("Lookout boardwalk nose", "wood", (-3438, -3006, -3570, -3290, -16, -1))
    place("Lookout front step", "wood", (-3370, -3065, -3654, -3551, -14, 11))
    place("Lookout sheltered deck", "wood", (-3500, -2914, -4090, -3650, -13, 23))
    place("Weathered lookout roof", "roof", (-3540, -2870, -4125, -3629, 252, 275))
    for x in (-3468, -2945):
        for y in (-4059, -3674):
            place("Lookout post", "wood", (x - 12, x + 12, y - 11, y + 11, 23, 268))
    place("Lookout south wind screen", "wood", (-3482, -2930, -4077, -4064, 23, 127))
    place("Lookout west railing", "wood", (-3492, -3477, -4067, -3676, 23, 109))
    place("Lookout east railing", "wood", (-2934, -2919, -4067, -3676, 23, 109))
    for x in (-3416, -3243):
        place("Signal display upright", "wood", (x - 8, x + 8, -4061, -4041, 23, 201))
    place("Signal display board", "trim", (-3419, -3240, -4052, -4031, 107, 210))
    text("Signal board header", (-3333, -4030, 193), "ALARM", 90, 18)
    for x in (-3380, -3333, -3290):
        place("Signal board painted flash", "amber", (x - 8, x + 8, -4030, -4028, 143, 148),
              collision=False)
    mark("UT_WatchSignal", (-3333, -4009, 152), 90)
    place("Watch spare cells bench", "iron", (-3137, -2988, -4026, -3919, 23, 112))
    battery("UT_BatteryWatch", "battery_watch", (-3039, -3950, 112), 90)
    for y in (-992, -2121, -3240):
        place("Trail blaze post", "wood", (-3400, -3387, y - 9, y + 9, -13, 146))
        place("Trail painted blaze", "red", (-3395, -3379, y - 12, y + 12, 118, 130), collision=False)
    text("Lookout trail sign", (-3389, -137, 151), "PUNKT 3", 90, 15)
    fixture("Watch trail first light", (-3239, -463, 256), (.51, .65, .81), 830, 597)
    fixture("Watch route low light", (-3189, -2682, 332), (.47, .61, .80), 860, 710)
    fixture("Lookout amber practical", (-3239, -3891, 226), (1, .66, .35), 1390, 655)
    fixture("Faint pines beyond the lookout", (-3970, -4550, 690), (.36, .51, .72), 2600, 1500)


def beacon():
    place("Beacon receiver hut floor", "wood", (-11477, -11073, -89, 402, -23, 0))
    place("Beacon receiver wall south", "wall", (-11497, -11064, -111, -87, 0, 280))
    place("Beacon receiver wall north", "wall", (-11497, -11064, 377, 402, 0, 280))
    place("Beacon receiver rear wall", "wall", (-11499, -11476, -111, 402, 0, 280))
    place("Beacon receiver front lower jamb", "wall", (-11083, -11062, -112, -5, 0, 280))
    place("Beacon receiver front upper jamb", "wall", (-11083, -11062, 296, 403, 0, 280))
    place("Beacon receiver door header", "wall", (-11086, -11061, -9, 301, 220, 280))
    place("Beacon receiver door", "iron", (-11080, -11063, -3, 295, 1, 219),
          tags=("UT_ReceiverDoorLeaf",))
    place("Beacon receiver roof", "roof", (-11511, -11043, -129, 421, 273, 294))
    desk = place("Beacon desk", "iron", (-11470, -11325, 32, 259, 0, 91))
    desk.set_actor_hidden_in_game(True)
    prop("Receiver stand", "SM_ArchiveDesk", (-11397, 146, 0), 90, (227, 145, 91))
    prop("Coastal radio and patch panel", "SM_CoastalReceiver", (-11408, 146, 91), size=(99, 164, 73))
    place("Beacon aerial base", "iron", (-11456, -11404, 111, 164, 292, 410))
    place("Beacon mast", "iron", (-11438, -11426, 131, 146, 408, 802), shape="Cylinder")
    for z in (529, 644, 746):
        place("Beacon antenna crosspiece", "iron", (-11438, -11424, 55, 225, z, z + 9), collision=False)
    mark("UT_Broadcast", (-11349, 146, 135), 180)
    mark("UT_BreakwaterCache", (-10415, 211, 52), 180)
    mark("UT_ReceiverKey", (-9476, 203, 100), 0)
    place("Breakwater emergency key box", "iron", (-9513, -9481, 211, 252, 31, 126), collision=False)
    place("Distress box copper tag", "brass", (-9479, -9473, 224, 240, 91, 103), collision=False)
    text("Emergency key lid", (-9472, 231, 110), "KLUCZ", 0, 10)
    place("Storm glass on tide rail", "amber", (-10429, -10408, 232, 241, 53, 78), shape="Cylinder")
    fixture("Beacon wet concrete spill", (-11115, 179, 207), (.63, .76, .91), 1440, 680)
    fixture("Beacon interior reading light", (-11291, 219, 211), (1.0, .73, .45), 1230, 488)
    text("Beacon station sign", (-11060, 350, 187), "STACJA", 0)


def main():
    if not LEVELS.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}")
    for actor in ACTORS.get_all_level_actors():
        if actor.actor_has_tag(unreal.Name(TAGS[0])):
            ACTORS.destroy_actor(actor)
        else:
            SCENE[actor.get_actor_label()] = actor
    for key, path in {
        "wall": f"{STAGING}/M_PaintedConcrete", "dark": f"{STAGING}/M_DarkSteel",
        "wood": f"{STAGING}/M_ApartmentTimber", "floor": f"{STAGING}/M_WornTerrazzo",
        "iron": f"{STAGING}/M_GalvanizedIron", "card": f"{STAGING}/M_PackingCard",
        "brass": f"{STAGING}/M_DullBrass", "amber": f"{TITLE}/M_Title_gold",
        "asphalt": f"{STAGING}/M_WetAsphalt", "soil": f"{TITLE}/M_TitleForest",
        "water": f"{STAGING}/M_DistantWater", "sky": f"{STAGING}/M_ExteriorSky",
        "earthwall": f"{TITLE}/M_Title_moss", "roof": f"{TITLE}/M_Title_roof",
        "trim": f"{TITLE}/M_Title_trim", "pine": f"{TITLE}/M_Title_pine1",
        "red": f"{STAGING}/M_TailLight",
    }.items():
        PALETTE[key] = unreal.load_asset(path)
        if not PALETTE[key]:
            raise RuntimeError(f"Missing material {path}")
    shell()
    caretaker()
    flat_alcove()
    place("Lift ticket curled corner", "card", (482, 508, 235, 239, 110, 125),
          yaw=-8, collision=False)
    mark("UT_LiftMemento", (497, 221, 117), -90)
    outside()
    extra_landmarks()
    cabin()
    pumphouse()
    beacon()
    if not LEVELS.save_current_level():
        raise RuntimeError(f"Could not save {MAP}")
    unreal.log("UNDERTOW_EXPANDED_WORLD_READY")


if __name__ == "__main__":
    main()
