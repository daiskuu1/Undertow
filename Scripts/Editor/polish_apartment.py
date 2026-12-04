"""Place the finished van and give the stair route a readable edge in the dark."""

import unreal


MAP = "/Game/Maps/L_Undertow_Staging"
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
FLAT_PROPS = "/Game/Environment/Props/Flat4B"


def place_mesh(scene, name, mesh, location, yaw):
    actor = scene.get(name)
    if not actor:
        actor = ACTORS.spawn_actor_from_class(
            unreal.StaticMeshActor, location, unreal.Rotator(yaw=yaw))
        actor.set_actor_label(name)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_enable_collision(False)
    return actor


def furnish_flat(scene):
    kettle, mug, chair = (unreal.load_asset(f"{FLAT_PROPS}/{name}")
                          for name in ("SM_NanKettle", "SM_TeaMug", "SM_BeechChair"))
    if not all((kettle, mug, chair)):
        raise RuntimeError("Import the 4B furniture first")
    for flat in ("3B", "4B"):
        table = scene[f"TableTop_{flat}"].get_actor_location()
        for y, angle in ((515, -12), (660, 171)):
            place_mesh(scene, f"BeechChair_{flat}_{y}", chair,
                       unreal.Vector(117, y, table.z - 78), angle)
            for name, actor in scene.items():
                if name.startswith((f"ChairSeat_{flat}_{y}", f"ChairBack_{flat}_{y}",
                                    f"ChairStand_{flat}_{y}_")):
                    actor.set_actor_hidden_in_game(True)
        if flat == "3B":
            continue
        top = table.z + 3.5
        place_mesh(scene, "EnamelKettle_4B", kettle, unreal.Vector(36, 614, top), 21)
        place_mesh(scene, "TeaCup_4B_Left", mug, unreal.Vector(71, 570, top), 49)
        place_mesh(scene, "TeaCup_4B_Right", mug, unreal.Vector(157, 608, top), -101)
        for name in ("Kettle_4B", "Mug_4B_71", "Mug_4B_152"):
            scene[name].set_actor_hidden_in_game(True)
        room_light = scene["RoomLight_4B"].point_light_component
        room_light.set_intensity(1670)
        room_light.set_editor_property("source_radius", 34.0)


def dress_packing_table(scene):
    box = unreal.load_asset("/Game/Environment/Props/PackingBox/SM_PackingBox")
    if not box:
        raise RuntimeError("Import the packing box first")
    box_source = scene["PackingBox"]
    table = scene["TableTop_3B"].get_actor_location()
    box_location = box_source.get_actor_location()
    scale = .85
    bounds = box.get_bounding_box()
    box_location.z = table.z + 3.5 - bounds.min.z * scale
    prop = place_mesh(scene, "PackedBox_3B", box, box_location, -22)
    prop.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    prop.set_editor_property("tags", [unreal.Name("UT_Packing_3B_Model")])
    box_source.set_actor_hidden_in_game(True)
    box_source.set_actor_enable_collision(False)
    radio = scene["Radio on the 3B kitchen table"]
    radio.set_actor_rotation(unreal.Rotator(yaw=180), False)


def stair_fill(scene, name, location, intensity, radius, shadow):
    fill = scene.get(name)
    if not fill:
        fill = ACTORS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*location), unreal.Rotator())
        fill.set_actor_label(name)
    component = fill.point_light_component
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_intensity(intensity)
    component.set_attenuation_radius(radius)
    component.set_light_color(unreal.LinearColor(.70, .76, .86, 1))
    component.set_editor_property("source_radius", 18.0)
    component.set_editor_property("cast_shadows", shadow)


def dress_coast(scene):
    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    for label, material, position, dimensions, yaw in (
        ("Water beyond the seawall", "M_DistantWater", (-5050, 0, -184), (8400, 12300, 25), 0),
        ("Coastal night sky", "M_ExteriorSky", (-9120, 0, 1060), (12, 28000, 7200), 0),
        ("Seawall cap", "M_PaintedConcrete", (-822, 0, 121), (39, 738, 11), 0),
        ("North breakwater", "M_PaintedConcrete", (-5800, 3250, -89), (1600, 170, 142), -12),
        ("South breakwater", "M_PaintedConcrete", (-7250, -2900, -108), (1300, 200, 125), 15),
    ):
        surface = unreal.load_asset(f"/Game/Environment/Staging/{material}")
        if not surface:
            raise RuntimeError(f"Missing coastal material {material}")
        part = place_mesh(scene, label, cube, unreal.Vector(*position), yaw)
        part.set_actor_scale3d(unreal.Vector(*(value / 100 for value in dimensions)))
        part.static_mesh_component.set_material(0, surface)
        part.static_mesh_component.set_cast_shadow(False)


def main():
    if not LEVELS.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}")
    scene = {actor.get_actor_label(): actor for actor in ACTORS.get_all_level_actors()}

    sign = scene["StairSign"]
    sign.text_render.set_text(unreal.Text("SCHODY"))
    sign.set_actor_location(unreal.Vector(523, -242, 224), False, False)
    sign.set_actor_rotation(unreal.Rotator(yaw=90.0), False)

    stair_fill(scene, "StairStepFill", (700, -106, 211), 240, 380, True)
    for floor in range(3):
        stair_fill(scene, f"StairTreadBounce_{floor + 1}", (952, -161, 255 + floor * 320),
                   175, 380, False)
    nosing = unreal.load_asset("/Game/Environment/Staging/M_StairNosing")
    if not nosing:
        raise RuntimeError("Missing stair nosing material")
    for label, actor in scene.items():
        if label.startswith("Nosing_"):
            actor.static_mesh_component.set_material(0, nosing)
    for name in ("LandingLight_1", "LandingLight_2", "LandingLight_3", "LandingLight_4"):
        if name in scene:
            scene[name].point_light_component.set_intensity(630)

    window_rain = unreal.load_asset("/Game/Environment/Staging/M_WindowRain")
    if not window_rain:
        raise RuntimeError("Missing animated rain material")
    for name in ("ColdWindow_3B", "ColdWindow_4B"):
        scene[name].static_mesh_component.set_material(0, window_rain)

    exterior = unreal.load_asset("/Game/Environment/Props/PanelVan/SM_PanelVan_Exterior")
    if not exterior:
        raise RuntimeError("Missing van mesh")
    van = scene.get("PanelVanExterior")
    if not van:
        van = ACTORS.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(-563, 159, 0), unreal.Rotator())
        van.set_actor_label("PanelVanExterior")
    van.static_mesh_component.set_static_mesh(exterior)
    van.set_actor_enable_collision(False)
    paint = unreal.load_asset("/Game/Environment/Props/PanelVan/M_VanWeathered")
    paint_slot = van.static_mesh_component.get_material_index(unreal.Name("Van_Paint"))
    if not paint or paint_slot < 0:
        raise RuntimeError("Van paint material or slot is missing")
    van.static_mesh_component.set_material(paint_slot, paint)

    legacy = ("VanLowerBody", "VanCabin", "VanRoof", "VanWindscreen", "VanFrontBumper", "VanRearBumper",
              "VanRearWindow_", "VanTailLight_", "VanTire_", "VanHub_")
    for name, actor in scene.items():
        if name in legacy[:6] or name.startswith(legacy[6:]):
            actor.set_actor_hidden_in_game(True)
            actor.set_actor_enable_collision(name == "VanLowerBody")

    furnish_flat(scene)
    dress_packing_table(scene)
    dress_coast(scene)
    if not LEVELS.save_current_level():
        raise RuntimeError(f"Could not save {MAP}")
    unreal.log("UNDERTOW_APARTMENT_POLISHED")


main()
