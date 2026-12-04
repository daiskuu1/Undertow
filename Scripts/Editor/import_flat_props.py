"""Import the flat's kettle, cup and beech chair from their FBX masters."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_panel_van import load_mesh, material


SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "Flat4B"
DESTINATION = "/Game/Environment/Props/Flat4B"
SURFACES = {
    "Flat_Enamel": ((.55, .63, .56), .36, 0),
    "Flat_Nickel": ((.34, .35, .36), .32, .82),
    "Flat_Bakelite": ((.027, .019, .016), .68, 0),
    "Flat_Glaze": ((.65, .56, .42), .29, 0),
    "Flat_Clay": ((.27, .16, .08), .88, 0),
    "Flat_Blue": ((.042, .103, .16), .30, 0),
    "Flat_Beech": ((.26, .12, .056), .61, 0),
}


def main():
    palette = {}
    timber = unreal.load_asset("/Game/Environment/Staging/M_ApartmentTimber")
    if timber:
        palette["Flat_Beech"] = timber
    for name in ("SM_NanKettle", "SM_TeaMug", "SM_BeechChair"):
        mesh = load_mesh(name, SOURCE, DESTINATION)
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"Could not import {name}")
        for i, slot in enumerate(mesh.get_editor_property("static_materials")):
            key = str(slot.material_slot_name)
            if key not in palette:
                palette[key] = material(key, SURFACES, DESTINATION)
            mesh.set_material(i, palette[key])
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        unreal.log(f"UNDERTOW_FLAT_READY {name} {mesh.get_bounding_box()}")


if __name__ == "__main__":
    main()
