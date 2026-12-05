"""Import the modeled player hand and the care-home story props."""

from pathlib import Path
import unreal

PROPS = Path(__file__).resolve().parents[2] / "Blender" / "Props"


def import_static_mesh(source, destination, name, force_front_x_axis=False):
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", False)
    mesh_data = options.get_editor_property("static_mesh_import_data")
    mesh_data.set_editor_property("combine_meshes", True)
    mesh_data.set_editor_property("auto_generate_collision", False)
    mesh_data.set_editor_property("force_front_x_axis", force_front_x_axis)
    mesh_data.set_editor_property("generate_lightmap_u_vs", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("options", options)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    mesh = unreal.load_asset(f"{destination}/{name}")
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError(f"No static mesh imported from {source}")
    unreal.log(f"CARE_PROP_READY {mesh.get_path_name()} {mesh.get_bounding_box()}")


if __name__ == "__main__":
    import_static_mesh(PROPS / "ViewHand" / "ViewHand.fbx", "/Game/Player/CareHome", "SM_CareViewHand", force_front_x_axis=True)
    for prop in ("CareRecorder", "CareChart", "CarePostcard", "CareDayCurtain", "CareTV"):
        name = f"SM_{prop}"
        import_static_mesh(PROPS / "CareHomeClues" / f"{name}.fbx", "/Game/CareHome/Clues", name)
