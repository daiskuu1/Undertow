"""Build the cabin clearing for the main menu."""

from pathlib import Path
import math
import random
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from apply_staging_surfaces import build_surface


MAP = "/Game/Maps/L_Title"
ASSETS = "/Game/Environment/TitleSet"
STAGING = "/Game/Environment/Staging"
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EDIT = unreal.MaterialEditingLibrary
PALETTE = {}
RNG = random.Random(9843)
SHAPES = {}
CENTER = unreal.Vector(510, 820, 0)
SET_TAG = unreal.Name("UT_CabinSet")


def spawn(cls, name, location, tags=(), rotation=None):
    if not isinstance(location, unreal.Vector):
        location = unreal.Vector(*location)
    actor = ACTORS.spawn_actor_from_class(cls, location, rotation or unreal.Rotator())
    if not actor:
        raise RuntimeError(f"Unable to place {name}")
    actor.set_actor_label(name)
    actor.set_editor_property("tags", [SET_TAG] + [unreal.Name(tag) for tag in tags])
    return actor


def surface(name, rgb, roughness, emission=0):
    mat = unreal.load_asset(f"{ASSETS}/{name}")
    if mat:
        return mat
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ASSETS, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(f"Could not make {name}")
    base = EDIT.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    base.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
    EDIT.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = EDIT.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 160)
    rough.set_editor_property("r", roughness)
    EDIT.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emission:
        glow = EDIT.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 310)
        glow.set_editor_property("constant", unreal.LinearColor(*(x * emission for x in rgb), 1))
        EDIT.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def block(name, pos, size, key, shape="Cube", rotation=None, local=True):
    location = unreal.Vector(*pos) if not isinstance(pos, unreal.Vector) else pos
    if local:
        location = location + CENTER
    actor = spawn(unreal.StaticMeshActor, name, location, rotation=rotation)
    actor.set_actor_scale3d(unreal.Vector(*(x / 100 for x in size)))
    component = actor.static_mesh_component
    component.set_static_mesh(SHAPES[shape])
    component.set_material(0, PALETTE[key])
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return actor


def timber(name, start, end, width, thickness, key):
    a = unreal.Vector(*start)
    b = unreal.Vector(*end)
    direction = b - a
    return block(name, (a + b) / 2.0, (direction.length(), width, thickness),
                 key, rotation=direction.rotator())


def light(name, pos, color, strength, radius, shadow=True):
    actor = spawn(unreal.PointLight, name, CENTER + unreal.Vector(*pos))
    component = actor.point_light_component
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_intensity(strength)
    component.set_attenuation_radius(radius)
    component.set_light_color(unreal.LinearColor(*color, 1))
    component.set_editor_property("source_radius", 34.0)
    component.set_editor_property("cast_shadows", shadow)
    return actor


def window(name, pos, lit, side=False):
    x, y, z = pos

    def frame(part, normal, width, height, size, key):
        p = (x + width, y + normal, z + height) if side else (x + normal, y + width, z + height)
        s = (size[1], size[0], size[2]) if side else size
        block(name + " " + part, p, s, key)

    frame("recess", -4, 0, 0, (13, 144, 164), "shadow")
    frame("glass", -12, 0, 0, (5, 120, 139), "gold" if lit else "cold")
    for d in (-67, -1, 66):
        frame("vertical", -16, d, 0, (9, 8, 151), "trim")
    for d in (-73, -6, 73):
        frame("horizontal", -16, 0, d, (9, 137, 8), "trim")
    for d in (-65, -46, 41, 58):
        frame("curtain", -13, d, 25, (4, 10, 87), "curtain" if lit else "shadow")
    frame("sill", -22, 0, -83, (40, 155, 11), "wood")


def cabin():
    block("Fieldstone plinth", (0, 0, 26), (904, 644, 52), "stone")
    block("Timber core", (0, 0, 180), (873, 610, 278), "shadow")
    for course in range(13):
        z = 62 + course * 20.0
        for sign in (-1, 1):
            # Leave each dark seam visible in glancing light.
            block("Gable end log", (sign * 444, 0, z), (22, 641, 17), "wood")
            block("Eave wall log", (0, sign * 314, z + 4), (909, 21, 17), "wood")
            for offset in (-294, 294):
                block("Log end grain", (sign * 459, offset, z), (11, 34, 17), "cutwood")
    for course in range(13):
        z = 326 + 18 * course
        width = 645 - course * 47
        for sign in (-1, 1):
            block("Upper gable board", (sign * 438, 0, z), (24, width, 16), "wood")
    for side in (-1, 1):
        for i in range(2):
            for j in range(11):
                x = (j - 5) * 80 + (i % 2) * 28
                z = 15 + i * 22 + RNG.uniform(-3, 3)
                block("Hand laid stone", (x, side * 323, z),
                      (RNG.uniform(68, 87), 27, RNG.uniform(17, 26)), "stone" if j % 3 else "stone2",
                      shape="Sphere")
        lower = side * 387
        rise = 294
        eave = 290
        for idx in range(10):
            t0, t1 = idx / 10, (idx + 1) / 10 + .017
            left_y, right_y = lower * t0, lower * t1
            left_z, right_z = eave + rise * (1 - t0), eave + rise * (1 - t1)
            for col in range(10):
                x = -468 + 104 * col + (15 if idx % 2 else -15)
                key = RNG.choice(("roof", "roof", "roof", "roof2", "roof3"))
                timber("Wet staggered shingle", (x, left_y, left_z),
                       (x, right_y, right_z), 102, 9.5, key)
        for x in (-514, 514):
            timber("Notched bargeboard", (x, 0, 582), (x, lower + side * 8, 284), 12, 16, "trim")
        block("Eave gutter", (0, side * 402, 291), (1060, 16, 15), "iron")
        block("Eave bead", (0, side * 414, 294), (1060, 5, 5), "roof2")
        for idx in range(10):
            block("Exposed rafter", (-470 + idx * 103, side * 359, 294), (13, 91, 13), "wood")
    block("Ridge cap", (0, 0, 587), (1060, 34, 13), "roof2")
    for offset in range(11):
        block("Folded ridge seam", (-509 + offset * 101, 0, 594), (4, 34, 3), "iron")

    block("Brick chimney core", (220, 137, 530), (113, 120, 328), "shadow")
    for row in range(12):
        z = 391 + row * 25
        for side in (-1, 1):
            for offset in (-36, 0, 36):
                block("Chimney brick", (220 + side * 58, 137 + offset, z),
                      (13, 33, 23), RNG.choice(("brick", "brick2")))
                block("Chimney brick return", (220 + offset, 137 + side * 63, z),
                      (33, 13, 23), RNG.choice(("brick", "brick2")))
    block("Weathered chimney cap", (220, 137, 695), (149, 152, 15), "stone")
    block("Clay chimney pot", (220, 137, 719), (49, 49, 46), "brick", "Cylinder")

    window("Front window", (-452, 152, 171), True)
    window("Attic window", (-452, 0, 403), False)
    window("Side window", (-143, -320, 171), True, side=True)
    window("Side window dark", (233, -320, 170), False, side=True)
    block("Door recess", (-459, -137, 153), (27, 154, 227), "shadow")
    for i in range(7):
        block("Door board", (-475, -196 + 20 * i, 153), (20, 19, 212), "wood")
    for z in (67, 239):
        block("Door cross batten", (-489, -137, z), (13, 147, 19), "trim")
    block("Door handle", (-497, -82, 147), (24, 21, 10), "iron")
    block("Porch ledgers", (-542, -17, 44), (184, 526, 32), "trim")
    for i in range(24):
        block("Porch floor board", (-542, -266 + i * 21, 62), (193, 18, 12), "wood")
    for height in range(3):
        block("Front step nosing", (-724 + height * 34, -136, 10 + height * 14),
              (110, 178, 14), "wood")
    for y in (-267, 234):
        for x in (-617, -493):
            block("Porch post", (x, y, 145), (18, 17, 168), "trim")
            block("Porch post collar", (x, y, 219), (23, 24, 8), "wood")
        block("Porch side rail", (-562, y, 146), (140, 16, 13), "wood")
        for x in (-589, -565, -541, -517):
            block("Porch side baluster", (x, y, 105), (8, 9, 75), "trim")
    for y0, y1 in ((-266, -246), (-29, 234)):
        block("Porch front rail", (-629, (y0 + y1) / 2, 146), (16, y1 - y0, 13), "wood")
        for y in range(y0 + 13, y1, 27):
            block("Porch front baluster", (-629, y, 105), (9, 8, 76), "trim")
    block("Porch hood", (-538, -115, 277), (215, 308, 14), "roof",
          rotation=unreal.Rotator(pitch=12))
    block("Porch hood front bead", (-638, -115, 254), (12, 310, 18), "trim")
    block("Kerosene lantern", (-502, -47, 217), (15, 20, 29), "gold", "Cylinder")
    for z in (202, 232):
        block("Lantern iron cap", (-502, -47, z), (20, 25, 6), "iron", "Cylinder")
    light("Porch lantern glow", (-555, -57, 204), (1.0, .54, .24), 2350, 620)
    light("Amber gable spill", (-527, 161, 133), (1.0, .62, .31), 1280, 450)
    light("Amber side spill", (-142, -386, 112), (1.0, .50, .23), 1020, 470)


def import_pine():
    package = f"{ASSETS}/SM_TitlePine"
    pine = unreal.load_asset(package)
    if not pine:
        task = unreal.AssetImportTask()
        source = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "TitleSet" / "SM_TitlePine.fbx"
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", ASSETS)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_materials", False)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("import_mesh", True)
        ui.set_editor_property("import_as_skeletal", False)
        ui.static_mesh_import_data.set_editor_property("combine_meshes", True)
        task.set_editor_property("options", ui)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        pine = unreal.load_asset(package)
    if not isinstance(pine, unreal.StaticMesh):
        raise RuntimeError(f"Missing pine mesh {package}")
    materials = ("bark", "pine1", "pine2", "pine3")
    for i, key in enumerate(materials):
        pine.set_material(i, PALETTE[key])
    settings = pine.get_editor_property("nanite_settings")
    settings.set_editor_property("enabled", True)
    pine.set_editor_property("nanite_settings", settings)
    unreal.EditorAssetLibrary.save_loaded_asset(pine)
    unreal.log(f"UNDERTOW_PINE_SIZE {pine.get_bounding_box()}")
    return pine


def woodland():
    block("Wet earth", (1000, 1000, -70), (16200, 20200, 130), "earth", local=False)
    for i in range(28):
        x = -657 - i * 42
        y = -140 - (i * 3.8) - math.sin(i / 5) * 28
        block("Worn path", (x, y, -9), (RNG.uniform(76, 158), RNG.uniform(140, 214), 13),
              "stone2" if i % 11 == 0 else "path", "Sphere")
    for _ in range(79):
        x, y = RNG.uniform(-1840, 2550), RNG.uniform(-1690, 2050)
        if -750 < x < 495 and -405 < y < 430:
            continue
        diameter = RNG.uniform(36, 220)
        block("Mossy rock", (x, y, -2), (diameter, diameter * RNG.uniform(.53, .9), diameter * .26),
              "stone" if RNG.random() < .24 else "moss", "Sphere",
              unreal.Rotator(pitch=RNG.uniform(-11, 11), yaw=RNG.uniform(0, 360)))
    pine = import_pine()
    positions = [(-1870, -1870, 1.24), (-1435, -1270, 1.30), (-878, -895, .91),
                 (-2020, 2290, 1.30), (-1080, 1770, 1.16), (-308, 1740, .93)]
    for x in range(-1750, 9200, 515):
        for y in range(-4250, 6690, 534):
            px, py = x + RNG.uniform(-182, 182), y + RNG.uniform(-193, 193)
            if x < 1720 and -400 - (2000 - x) * .27 < py < 1410 + (2000 - x) * .10:
                continue
            if RNG.random() < .20 or (x < -1000 and RNG.random() < .58):
                continue
            if x > 4700 and RNG.random() < .39:
                continue
            positions.append((px, py, RNG.uniform(.53, 1.38)))
    for index, (x, y, size) in enumerate(positions):
        actor = spawn(unreal.StaticMeshActor, f"Pine {index + 1}", (x, y, -23),
                      rotation=unreal.Rotator(yaw=RNG.uniform(0, 360)))
        width = size * RNG.uniform(.83, 1.14)
        actor.set_actor_scale3d(unreal.Vector(width, width, size))
        part = actor.static_mesh_component
        part.set_static_mesh(pine)
        part.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if x > 3400:
            part.set_cast_shadow(False)


def sky_surface():
    sky = surface("M_TitleNight", (0.015, 0.025, 0.044), .99, emission=1)
    EDIT.delete_all_material_expressions(sky)
    sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    sky.set_editor_property("two_sided", True)
    position = EDIT.create_material_expression(sky, unreal.MaterialExpressionWorldPosition, -940, 80)
    height = EDIT.create_material_expression(sky, unreal.MaterialExpressionComponentMask, -760, 80)
    height.set_editor_property("b", True)
    EDIT.connect_material_expressions(position, "", height, "")
    height_scale = EDIT.create_material_expression(sky, unreal.MaterialExpressionDivide, -580, 80)
    height_scale.set_editor_property("const_b", 4900.0)
    EDIT.connect_material_expressions(height, "", height_scale, "A")
    blend_range = EDIT.create_material_expression(sky, unreal.MaterialExpressionSaturate, -400, 80)
    EDIT.connect_material_expressions(height_scale, "", blend_range, "")
    horizon = EDIT.create_material_expression(sky, unreal.MaterialExpressionConstant3Vector, -410, -120)
    horizon.set_editor_property("constant", unreal.LinearColor(.20, .29, .43, 1))
    zenith = EDIT.create_material_expression(sky, unreal.MaterialExpressionConstant3Vector, -410, -300)
    zenith.set_editor_property("constant", unreal.LinearColor(.028, .048, .090, 1))
    blend = EDIT.create_material_expression(sky, unreal.MaterialExpressionLinearInterpolate, -200, 80)
    EDIT.connect_material_expressions(horizon, "", blend, "A")
    EDIT.connect_material_expressions(zenith, "", blend, "B")
    EDIT.connect_material_expressions(blend_range, "", blend, "Alpha")
    if not EDIT.connect_material_property(blend, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Unable to connect title sky")
    EDIT.recompile_material(sky)
    unreal.EditorAssetLibrary.save_loaded_asset(sky)
    return sky


def night():
    PALETTE["sky"] = sky_surface()
    backdrop = block("Night sky", (10100, 1200, 3780), (15, 28000, 10000), "sky", local=False)
    backdrop.static_mesh_component.set_cast_shadow(False)
    moon_disc = block("Moon in the haze", (9420, 5160, 1940), (30, 114, 114),
                      "moon", "Sphere", local=False)
    moon_disc.static_mesh_component.set_cast_shadow(False)
    for i in range(34):
        diameter = RNG.uniform(11, 24)
        star = block("Distant star", (9610, RNG.uniform(-1300, 11000), RNG.uniform(1680, 3630)),
                     (diameter, diameter, diameter), "star", "Sphere", local=False)
        star.static_mesh_component.set_cast_shadow(False)
    moon = spawn(unreal.DirectionalLight, "Clouded moon", (1000, 0, 2000),
                 rotation=unreal.Rotator(pitch=-49, yaw=39))
    comp = moon.get_component_by_class(unreal.DirectionalLightComponent)
    comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    comp.set_intensity(1.46)
    comp.set_light_color(unreal.LinearColor(.49, .63, .93, 1))
    comp.set_editor_property("light_source_angle", 5.2)
    light("Front clearing bounce", (-660, -349, 915), (.45, .59, .90), 5900, 1650, False)
    light("Moon on the trees", (550, 695, 1550), (.40, .54, .85), 13000, 2520, False)
    fog = spawn(unreal.ExponentialHeightFog, "Mist below the treeline", (0, 0, -165))
    fog.component.set_editor_property("fog_density", 0.017)
    fog.component.set_editor_property("fog_height_falloff", 0.24)
    fog.component.set_editor_property("start_distance", 1950.0)
    fog.component.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(.031, .045, .078, 1))


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        if not LEVELS.load_level(MAP):
            raise RuntimeError(f"Can't load {MAP}")
        for actor in ACTORS.get_all_level_actors():
            if actor.actor_has_tag(SET_TAG):
                ACTORS.destroy_actor(actor)
    elif not LEVELS.new_level(MAP):
        raise RuntimeError(f"Can't make {MAP}")
    for shape in ("Cube", "Cylinder", "Sphere"):
        SHAPES[shape] = unreal.load_asset(f"/Engine/BasicShapes/{shape}.{shape}")
    for key, name in (("wood", "ApartmentTimber"), ("iron", "GalvanizedIron"),
                      ("stone2", "PaintedConcrete")):
        PALETTE[key] = unreal.load_asset(f"{STAGING}/M_{name}")
        if not PALETTE[key]:
            raise RuntimeError(f"Missing {name}")
    for key, (rgb, rough, emit) in {
        "shadow": ((.014, .012, .012), .91, 0),
        "stone": ((.081, .085, .083), .90, 0),
        "trim": ((.069, .037, .025), .82, 0),
        "cutwood": ((.123, .077, .044), .92, 0),
        "cold": ((.018, .023, .034), .24, 0),
        "gold": ((.83, .33, .09), .45, 1.64),
        "curtain": ((.27, .14, .07), .86, .35),
        "brick": ((.114, .048, .032), .84, 0),
        "brick2": ((.086, .039, .030), .84, 0),
        "roof": ((.050, .065, .077), .49, 0),
        "roof2": ((.067, .079, .091), .42, 0),
        "roof3": ((.039, .049, .062), .56, 0),
        "bark": ((.044, .034, .024), .89, 0),
        "pine1": ((.016, .038, .029), .85, 0),
        "pine2": ((.023, .055, .036), .86, 0),
        "pine3": ((.027, .033, .023), .89, 0),
        "moss": ((.039, .054, .034), .87, 0),
        "moon": ((.61, .68, .82), .87, 5.2),
        "star": ((.56, .68, .84), .87, 3.8),
        "firefly": ((1.0, .74, .11), .93, 7.3),
    }.items():
        PALETTE[key] = surface("M_Title_" + key, rgb, rough, emit)
    textures = Path(__file__).resolve().parents[2] / "Blender" / "Building" / "TitleTextures"
    surface("M_TitleForest", (.11, .069, .046), .91)
    PALETTE["earth"] = build_surface(
        "ForestGround", "TitleForest", 310, (.62, .60, .52), .92, source_dir=textures,
        material_dir=ASSETS, texture_dir=f"{ASSETS}/Textures")
    for key, tint, roughness in (("roof", (.47, .55, .66), .63),
                                 ("roof2", (.51, .58, .69), .57),
                                 ("roof3", (.42, .49, .61), .71)):
        PALETTE[key] = build_surface(
            "RoofSlate", f"Title_{key}", 307, tint, roughness, source_dir=textures,
            material_dir=ASSETS, texture_dir=f"{ASSETS}/Textures")
    PALETTE["path"] = PALETTE["earth"]
    cabin()
    woodland()
    night()
    camera = (-1970, -1120, 1420)
    spawn(unreal.TargetPoint, "Aerial camera", camera, ("UT_MenuCamera",))
    spawn(unreal.TargetPoint, "Cabin frame", (565, -240, 612), ("UT_MenuAim",))
    for index, position in enumerate(((-905, 150, 349), (-1060, -13, 610), (-1165, 667, 378),
                                      (-827, 825, 391), (-975, 540, 376), (-731, 1100, 417),
                                      (-515, 1220, 480), (-755, 200, 565), (-1380, 282, 700),
                                      (-340, 1750, 585), (-470, 815, 590))):
        spawn(unreal.TargetPoint, f"Firefly {index + 1}", position, ("UT_MenuFirefly",))
    spawn(unreal.PlayerStart, "Menu player start", camera)
    if not LEVELS.save_current_level():
        raise RuntimeError(f"Map save failed: {MAP}")
    unreal.log(f"UNDERTOW_TITLE_SET_READY {MAP}")


main()
