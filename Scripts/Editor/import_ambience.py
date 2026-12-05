"""Import the project-owned ambience WAVs into /Game/Audio/Ambience."""

from pathlib import Path

import unreal


DESTINATION = "/Game/Audio/Ambience"
SOURCES = Path(__file__).resolve().parents[2] / "Audio" / "Raw"
SOUNDS = (
    "S_Rain_Interior_Loop",
    "S_Foghorn",
    "S_Lift_Travel",
    "S_Pipe_Knock",
    "S_Wardrobe_Creak",
    "S_Step_Concrete_01",
    "S_Step_Concrete_02",
    "S_Step_Concrete_03",
    "S_Heartbeat",
    "S_Breath",
    "S_Radio_Static",
    "S_Radio_Melody",
    "S_Grandmother_Voicemail",
    "S_Grandmother_TooLate",
    "S_Grandmother_Broadcast",
    "S_CareHome_NurseGoodMorning",
    "S_CareHome_NurseCheck",
    "S_CareHome_TVBulletin",
)
LOOPS = {"S_Rain_Interior_Loop", "S_Heartbeat", "S_Breath"}


def main():
    pending = []
    for name in SOUNDS:
        asset_path = f"{DESTINATION}/{name}"
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            continue
        path = SOURCES / (name + ".wav")
        if not path.is_file():
            raise FileNotFoundError(path)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(path))
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        pending.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(pending)
    for name in SOUNDS:
        asset_path = f"{DESTINATION}/{name}"
        sound = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not isinstance(sound, unreal.SoundWave):
            raise RuntimeError(f"SoundWave import failed: {asset_path}")
        if name in LOOPS:
            sound.set_editor_property("looping", True)
            sound.set_editor_property("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT)
            unreal.EditorAssetLibrary.save_loaded_asset(sound)
        unreal.log(f"UNDERTOW_AUDIO_READY {asset_path}")


main()
