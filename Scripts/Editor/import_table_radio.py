"""Import the original radio into the staging map and place it on the 3B table."""

from pathlib import Path

import unreal


MAP = "/Game/Maps/L_Undertow_Staging"
ASSETS = "/Game/Environment/Props/TableRadio"
NAME = "SM_Radio_Tabletop"
MODEL = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "TableRadio" / f"{NAME}.fbx"
COLORS = {
    "Radio_Walnut": ((0.127, 0.052, 0.023), 0.50, 0.0),
    "Radio_Bakelite": ((0.028, 0.031, 0.034), 0.43, 0.0),
    "Radio_Grille": ((0.19, 0.124, 0.064), 0.62, 0.31),
    "Radio_SpeakerCloth": ((0.023, 0.019, 0.017), 0.91, 0.0),
    "Radio_BrushedAlloy": ((0.43, 0.44, 0.40), 0.32, 0.78),
    "Radio_DialLettering": ((0.69, 0.58, 0.37), 0.58, 0.0),
    "Radio_DialGlass": ((0.037, 0.037, 0.025), 0.35, 0.0),
    "Radio_DialNeedle": ((0.82, 0.205, 0.048), 0.43, 0.0),
}


def load_mesh():
    path = f"{ASSETS}/{NAME}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    if not MODEL.is_file():
        raise FileNotFoundError(MODEL)
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", False)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(MODEL))
    task.set_editor_property("destination_path", ASSETS)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("factory", unreal.FbxFactory())
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(path)


def tune_materials(mesh):
    edit = unreal.MaterialEditingLibrary
    materials = mesh.get_editor_property("static_materials")
    for index, entry in enumerate(materials):
        names = [str(entry.material_slot_name)]
        if entry.material_interface:
            names.append(entry.material_interface.get_name())
        name = next((candidate for candidate in names if candidate in COLORS), None)
        values = COLORS.get(name)
        if not values:
            raise RuntimeError(f"No tuning entry for radio material slot {index}: {names}")
        package = f"{ASSETS}/M_{name}"
        material = unreal.load_asset(package)
        if material is None:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                f"M_{name}", ASSETS, unreal.Material, unreal.MaterialFactoryNew()
            )
        color, roughness, metallic = values
        edit.delete_all_material_expressions(material)
        base = edit.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -350, 10)
        base.set_editor_property("constant", unreal.LinearColor(*color, 1))
        edit.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        for value, plug, y in (
            (roughness, unreal.MaterialProperty.MP_ROUGHNESS, 150),
            (metallic, unreal.MaterialProperty.MP_METALLIC, 300),
        ):
            node = edit.create_material_expression(material, unreal.MaterialExpressionConstant, -350, y)
            node.set_editor_property("r", value)
            edit.connect_material_property(node, "", plug)
        edit.recompile_material(material)
        unreal.EditorAssetLibrary.save_loaded_asset(material)
        mesh.set_material(index, material)
    if len(materials) != len(COLORS):
        raise RuntimeError(f"Expected {len(COLORS)} radio slots but received {len(materials)}")
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)


def main():
    radio = load_mesh()
    if not isinstance(radio, unreal.StaticMesh):
        raise RuntimeError(f"No static mesh imported from {MODEL}")
    box = radio.get_bounding_box()
    dimensions = box.max - box.min
    if not 36 < max(dimensions.x, dimensions.y) < 47 or not 19 < dimensions.z < 24:
        raise ValueError(f"Radio has incorrect dimensions in cm: {dimensions}")
    tune_materials(radio)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actors.get_all_level_actors():
        if "UT_Radio_3B_Model" in [str(tag) for tag in actor.tags]:
            return
    pos = unreal.Vector(61, 612, 721.5 - box.min.z)
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, pos)
    actor.set_actor_label("Radio on the 3B kitchen table")
    actor.set_editor_property("tags", [unreal.Name("UT_Radio_3B_Model")])
    actor.static_mesh_component.set_static_mesh(radio)
    actor.set_actor_enable_collision(False)
    if not levels.save_current_level():
        raise RuntimeError("Could not save the staging radio placement")
    unreal.log(f"UNDERTOW_RADIO_READY {radio.get_path_name()} size_cm={dimensions}")


main()
