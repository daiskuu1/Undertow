"""Generate the Task 02 QA map /Game/QA/QA_Interact.

Separate from QA_Flashlight and the apartment map. Safe to re-run.
Player spawns at origin facing +X; camera height is about Z=154.
  - QA_Target_Clear   at X=150 straight ahead (in range, 225 cm reach)
  - QA_Target_Far     at Y=-400 (yaw -90 view), out of range
  - QA_Target_Blocked at Y=+200 behind QA_Blocker wall at Y=+100 (yaw +90 view)

Run:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file> -unattended -nopause -nosplash
"""
import unreal

MAP_PATH = "/Game/QA/QA_Interact"
CUBE = "/Engine/BasicShapes/Cube.Cube"
EYE_Z = 154

level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    unreal.EditorAssetLibrary.delete_asset(MAP_PATH)
if not level_subsys.new_level(MAP_PATH):
    raise RuntimeError("Could not create " + MAP_PATH)

cube_mesh = unreal.load_asset(CUBE)
target_class = unreal.load_class(None, "/Script/Undertow.UndertowQATarget")
if target_class is None:
    raise RuntimeError("UndertowQATarget class not found; build the module first")


def block(label, location, scale):
    a = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*location))
    a.set_actor_label(label)
    a.set_actor_scale3d(unreal.Vector(*scale))
    a.static_mesh_component.set_static_mesh(cube_mesh)
    return a


def target(label, location):
    a = actor_subsys.spawn_actor_from_class(target_class, unreal.Vector(*location))
    a.set_actor_label(label)
    return a


block("QA_Floor", (0, 0, -50), (20, 20, 1))
target("QA_Target_Clear", (150, 0, EYE_Z))
target("QA_Target_Far", (0, -400, EYE_Z))
target("QA_Target_Blocked", (0, 200, EYE_Z))
block("QA_Blocker", (0, 100, EYE_Z), (2, 0.1, 2))

start = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
start.set_actor_label("QA_PlayerStart")

sky = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600))
sky.set_actor_label("QA_SkyLight")
sky.light_component.set_intensity(1.0)

level_subsys.save_current_level()
unreal.log("QA map saved: " + MAP_PATH)
