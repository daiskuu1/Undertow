"""Generate the Task 01 QA map /Game/QA/QA_Flashlight.

QA-only map: separate from the teammate's apartment map. Engine BasicShapes only,
no custom assets. Safe to re-run: it recreates the map from scratch.

Run (after the editor module builds):
  "C:\\Users\\david\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" ^
    "C:\\Users\\david\\Desktop\\Undertow\\Undertow.uproject" ^
    -run=pythonscript -script="C:\\Users\\david\\Desktop\\Undertow\\Scripts\\Editor\\make_qa_flashlight.py" ^
    -unattended -nopause -nosplash
"""
import unreal

MAP_PATH = "/Game/QA/QA_Flashlight"
CUBE = "/Engine/BasicShapes/Cube.Cube"

level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    unreal.EditorAssetLibrary.delete_asset(MAP_PATH)

if not level_subsys.new_level(MAP_PATH):
    raise RuntimeError("Could not create " + MAP_PATH)

cube_mesh = unreal.load_asset(CUBE)


def block(label, location, scale):
    actor = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*location))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    actor.static_mesh_component.set_static_mesh(cube_mesh)
    return actor


# 20 m x 20 m room; BasicShapes cube is 100 uu.
block("QA_Floor", (0, 0, -50), (20, 20, 1))
block("QA_Wall_N", (1000, 0, 200), (0.5, 20, 4))
block("QA_Wall_S", (-1000, 0, 200), (0.5, 20, 4))
block("QA_Wall_E", (0, 1000, 200), (20, 0.5, 4))
block("QA_Wall_W", (0, -1000, 200), (20, 0.5, 4))
# Screenshot target: the player spawns facing this wall, 5 m away.
block("QA_TestWall", (500, 0, 150), (0.25, 6, 3))
# Small step to check collision against a low obstacle.
block("QA_Step", (0, 400, 15), (2, 2, 0.3))

start = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
start.set_actor_label("QA_PlayerStart")

# Very low ambient so the flashlight on/off/dim difference reads clearly.
sky = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600))
sky.set_actor_label("QA_DimSkyLight")
sky.light_component.set_intensity(0.05)

level_subsys.save_current_level()
unreal.log("QA map saved: " + MAP_PATH)
