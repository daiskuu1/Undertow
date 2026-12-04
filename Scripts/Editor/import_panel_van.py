"""Import the exterior van and the separate ending cabin."""

from pathlib import Path

import unreal


SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "PanelVan"
DESTINATION = "/Game/Environment/Props/PanelVan"
EDIT = unreal.MaterialEditingLibrary
SURFACES = {
    "Van_Paint": ((.285, .340, .375), .48, .17),
    "Van_Panel": ((.155, .190, .209), .53, .12),
    "Van_Rubber": ((.021, .024, .026), .78, 0),
    "Van_Glass": ((.026, .050, .063), .18, .32),
    "Van_Alloy": ((.334, .357, .356), .33, .71),
    "Van_Lens": ((.650, .654, .590), .22, .10),
    "Van_Amber": ((.504, .146, .026), .26, .08),
    "Van_Red": ((.43, .018, .016), .29, .08),
    "Van_Plate": ((.64, .62, .53), .57, 0),
    "Van_Cloth": ((.122, .131, .129), .92, 0),
    "Van_Headliner": ((.164, .164, .149), .83, 0),
}


def load_mesh(name, source_dir=SOURCE, destination=DESTINATION):
    package = f"{destination}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(package):
        return unreal.load_asset(package)
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source_dir / (name + ".fbx")))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("factory", unreal.FbxFactory())
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(package)


def material(name, surfaces=SURFACES, destination=DESTINATION):
    package = f"{destination}/M_{name}"
    asset = unreal.load_asset(package)
    if not asset:
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            f"M_{name}", destination, unreal.Material, unreal.MaterialFactoryNew()
        )
    EDIT.delete_all_material_expressions(asset)
    if name == "Van_Mirror":
        asset.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        node = EDIT.create_material_expression(asset, unreal.MaterialExpressionTextureSampleParameter2D, -400, 0)
        node.set_editor_property("parameter_name", "ReflectionFrame")
        node.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/Black.Black"))
        gain = EDIT.create_material_expression(asset, unreal.MaterialExpressionMultiply, -150, 0)
        gain.set_editor_property("const_b", 6.0)
        EDIT.connect_material_expressions(node, "RGB", gain, "A")
        tint = EDIT.create_material_expression(asset, unreal.MaterialExpressionConstant3Vector, -150, 150)
        tint.set_editor_property("constant", unreal.LinearColor(.003, .005, .008, 1))
        combined = EDIT.create_material_expression(asset, unreal.MaterialExpressionAdd, 20, 0)
        EDIT.connect_material_expressions(gain, "", combined, "A")
        EDIT.connect_material_expressions(tint, "", combined, "B")
        EDIT.connect_material_property(combined, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        color, roughness, metallic = surfaces[name]
        base = EDIT.create_material_expression(asset, unreal.MaterialExpressionConstant3Vector, -400, 0)
        base.set_editor_property("constant", unreal.LinearColor(*color, 1))
        EDIT.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        for value, plug, y in (
            (roughness, unreal.MaterialProperty.MP_ROUGHNESS, 150),
            (metallic, unreal.MaterialProperty.MP_METALLIC, 300),
        ):
            scalar = EDIT.create_material_expression(asset, unreal.MaterialExpressionConstant, -400, y)
            scalar.set_editor_property("r", value)
            EDIT.connect_material_property(scalar, "", plug)
    EDIT.recompile_material(asset)
    unreal.EditorAssetLibrary.save_loaded_asset(asset)
    return asset


def main():
    palette = {}
    for name in ("SM_PanelVan_Exterior", "SM_PanelVan_Cabin"):
        mesh = load_mesh(name)
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"Van static mesh failed to import: {name}")
        bounds = mesh.get_bounding_box()
        dimensions = bounds.max - bounds.min
        if not 185 < dimensions.y < 230 or not 158 < dimensions.z < 221:
            raise RuntimeError(f"Unexpected {name} dimensions in cm: {dimensions}")
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            slot_name = str(slot.material_slot_name)
            if slot_name not in palette:
                palette[slot_name] = material(slot_name)
            mesh.set_material(index, palette[slot_name])
            if slot_name == "Van_Mirror":
                unreal.log(f"UNDERTOW_VAN_MIRROR_SLOT {index}")
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        unreal.log(f"UNDERTOW_VAN_READY {mesh.get_path_name()} size_cm={dimensions} min_z={bounds.min.z:.2f}")


if __name__ == "__main__":
    main()
