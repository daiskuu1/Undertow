"""Add or update a fixed-exposure, unbound PostProcessVolume in /Game/Maps/L_Undertow_Staging.

Without it, default auto-exposure lifts the dim interiors to near white.
Safe to re-run: it reuses the actor labelled UT_StagingPostProcess.

Run:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file> -unattended -nopause -nosplash
"""
import unreal

MAP = "/Game/Maps/L_Undertow_Staging"
LABEL = "UT_StagingPostProcess"
EXPOSURE_BIAS = -6.0  # manual exposure compensation; higher = brighter

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(MAP):
    raise RuntimeError("Could not load " + MAP)

ppv = next((a for a in actors.get_all_level_actors()
            if isinstance(a, unreal.PostProcessVolume) and a.get_actor_label() == LABEL), None)
if ppv is None:
    ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label(LABEL)

ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
s.set_editor_property("override_auto_exposure_method", True)
s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
s.set_editor_property("override_auto_exposure_bias", True)
s.set_editor_property("auto_exposure_bias", EXPOSURE_BIAS)
ppv.set_editor_property("settings", s)

if not levels.save_current_level():
    raise RuntimeError("Map save failed: " + MAP)
unreal.log(f"UNDERTOW_EXPOSURE_APPLIED bias={EXPOSURE_BIAS}")
