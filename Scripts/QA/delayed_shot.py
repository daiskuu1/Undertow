"""In-game: wait ~N frames for lighting to settle, then BugItGo + HighResShot.
Re-applies the pose right before the shot and logs the camera's ACTUAL location (SHOTPOSE line),
so a frame can be verified against where the camera really was, not only the requested teleport."""
import os
import unreal

_pf = os.path.join(os.path.dirname(os.path.abspath(__file__)), "shot_pose.txt")
POSE = open(_pf).read().strip() if os.path.exists(_pf) else "-60 -150 165 -4 80 0"
state = {"n": 0}


def _world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()


def _log_camera(w, tag):
    try:
        pc = unreal.GameplayStatics.get_player_controller(w, 0)
        cam = pc.player_camera_manager
        loc, rot = cam.get_camera_location(), cam.get_camera_rotation()
        print(f"SHOTPOSE {tag} req=[{POSE}] actual=[{loc.x:.0f} {loc.y:.0f} {loc.z:.0f} "
              f"{rot.pitch:.0f} {rot.yaw:.0f} {rot.roll:.0f}]")
    except Exception as e:
        print(f"SHOTPOSE {tag} unavailable: {e}")


def tick(dt):
    state["n"] += 1
    w = _world()
    if state["n"] == 5:
        unreal.SystemLibrary.execute_console_command(w, f"BugItGo {POSE}")
    if state["n"] == 880:   # re-apply: anything that moved the pawn since frame 5 is undone
        unreal.SystemLibrary.execute_console_command(w, f"BugItGo {POSE}")
    if state["n"] == 898:
        _log_camera(w, "pre-shot")
    if state["n"] == 900:
        unreal.SystemLibrary.execute_console_command(w, "HighResShot 1600x900")
    if state["n"] == 960:
        unreal.SystemLibrary.execute_console_command(w, "quit")


unreal.register_slate_post_tick_callback(tick)
