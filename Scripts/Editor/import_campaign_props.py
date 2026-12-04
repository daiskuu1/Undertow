"""Import the desks, ledgers, receiver and stove used in the expanded route."""

from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_panel_van import load_mesh, material


SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "Campaign"
DESTINATION = "/Game/Environment/Props/Campaign"
PALETTE = {
    "Campaign_Wood": "/Game/Environment/Staging/M_ApartmentTimber",
    "Campaign_Iron": "/Game/Environment/Staging/M_GalvanizedIron",
    "Campaign_Glow": "/Game/Environment/TitleSet/M_Title_gold",
    "Campaign_Red": "/Game/Environment/Staging/M_TailLight",
}
SURFACES = {
    "Campaign_Black": ((.022, .028, .031), .73, 0),
    "Campaign_Brass": ((.31, .213, .103), .51, .33),
    "Campaign_Leather": ((.092, .035, .028), .91, 0),
    "Campaign_Paper": ((.64, .54, .38), .94, 0),
    "Campaign_Dust": ((.32, .25, .16), .93, 0),
}


def main():
    palette = {key: unreal.load_asset(path) for key, path in PALETTE.items()}
    for name in ("SM_ArchiveDesk", "SM_DutyLedger", "SM_CoastalReceiver", "SM_CabinStove"):
        mesh = load_mesh(name, SOURCE, DESTINATION)
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"Could not import {name}")
        for i, slot in enumerate(mesh.get_editor_property("static_materials")):
            key = str(slot.material_slot_name)
            if key not in palette:
                palette[key] = material(key, SURFACES, DESTINATION)
            mesh.set_material(i, palette[key])
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        unreal.log(f"UNDERTOW_CAMPAIGN_PROP {name} {mesh.get_bounding_box()}")


if __name__ == "__main__":
    main()
