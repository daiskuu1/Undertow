"""Build the animated title shot from a separate copy of the care-home veranda."""

import unreal

SOURCE = "/Game/Maps/L_CareHome"
TITLE = "/Game/Maps/L_CareHomeTitle"
ASSETS = unreal.EditorAssetLibrary
IO = unreal.EditorLoadingAndSavingUtils
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if not ASSETS.does_asset_exist(TITLE):
    if ASSETS.duplicate_asset(SOURCE, TITLE) is None:
        source_world = IO.load_map(SOURCE)
        if not source_world or not IO.save_map(source_world, TITLE):
            raise RuntimeError("Could not copy the veranda into its separate title map")

world = IO.load_map(TITLE)
if world is None or not world.get_path_name().startswith(f"{TITLE}."):
    raise RuntimeError("Refusing to edit a world other than the title copy")

for actor in ACTORS.get_all_level_actors():
    label = actor.get_actor_label()
    center = actor.get_actor_location()
    veranda_prop = (
        isinstance(actor, unreal.StaticMeshActor)
        and abs(center.x) < 910
        and -455 <= center.y <= 470
        and -15 <= center.z <= 450
    )
    title_backdrop = label.startswith(("CR_", "EXT_")) or label in ("Moon", "Sky", "Fog", "PP_Interior")
    if label.startswith("UT_Care_") or not (veranda_prop or title_backdrop):
        ACTORS.destroy_actor(actor)


def marker(tag, x, y, z):
    point = ACTORS.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(x, y, z))
    point.set_actor_label(tag)
    point.set_editor_property("tags", [unreal.Name(tag)])


# The menu art lives on the left. Keep the chair and sea-lit glass beyond its lettering.
marker("UT_MenuCamera", -515, -59, 152)
marker("UT_MenuAim", 54, 233, 142)

for x, y, z in ((-180, 645, 113), (140, 740, 152), (424, 640, 172), (52, 1240, 130), (-315, 1030, 156)):
    marker("UT_MenuFirefly", x, y, z)

start = ACTORS.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-510, -60, 94))
start.set_actor_label("Title parking spot")
settings = world.get_world_settings()
settings.set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Undertow.UndertowGameMode"))
settings.set_editor_property("force_no_precomputed_lighting", True)
if not IO.save_map(world, TITLE):
    raise RuntimeError("Could not save the care-home title map")
unreal.log("CARE_TITLE_READY")
