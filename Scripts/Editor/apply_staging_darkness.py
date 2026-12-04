"""Darker staging pass. Re-runnable: sets absolute values, never compounds.

- Hall lamps: middle lamp of each upper corridor off, ends dimmed to pools.
- Landing/lobby fixtures dimmed but kept to protect stairs and room numbers.
- 3B room light kept warm; 4B finale light untouched (night logic owns it).
- Mirrored STAIRS sign flipped to read correctly.
"""
import unreal

MAP = "/Game/Maps/L_Undertow_Staging"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Could not load " + MAP)

SETTINGS = {
    "HallLamp_3_220": 0.0, "HallLamp_4_220": 0.0,      # break the even white run
    "HallLamp_3_-165": 420.0, "HallLamp_4_-165": 380.0,  # far-end pool toward 4B / end wall
    "HallLamp_3_488": 520.0, "HallLamp_4_488": 520.0,    # pool at the landing entry
    "LobbyFluorescent": 700.0, "StairSignLight": 520.0,
    "RoomLight_3B": 1500.0,
}
changed = 0
for a in actors.get_all_level_actors():
    label = a.get_actor_label()
    if isinstance(a, unreal.PointLight):
        comp = a.point_light_component
        if label in SETTINGS:
            comp.set_intensity(SETTINGS[label]); changed += 1
        elif label.startswith("LandingLight_"):
            comp.set_intensity(480.0); changed += 1
        if label == "RoomLight_3B":
            comp.set_light_color(unreal.LinearColor(1.0, 0.62, 0.36, 1.0))
    if label == "StairSign":
        r = a.get_actor_rotation()
        a.set_actor_rotation(unreal.Rotator(r.roll, r.pitch, -90.0), False); changed += 1

if not levels.save_current_level():
    raise RuntimeError("save failed")
unreal.log(f"UNDERTOW_DARKNESS_APPLIED {changed}")
