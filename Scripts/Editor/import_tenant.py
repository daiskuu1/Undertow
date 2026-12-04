"""Import the Tenant's posed mesh and original PBR coat maps into Unreal."""

from pathlib import Path

import unreal


SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Tenant" / "WetCoat"
DESTINATION = "/Game/Environment/Tenant"
EDIT = unreal.MaterialEditingLibrary
SURFACES = {
    "Tenant_WetCoat": ((0.021, 0.029, 0.030), 0.43),
    "Tenant_DeepLining": ((0.007, 0.008, 0.011), 0.89),
    "Tenant_Seam": ((0.030, 0.036, 0.037), 0.56),
    "Tenant_Hand": ((0.17, 0.170, 0.151), 0.65),
    "Tenant_Boot": ((0.014, 0.018, 0.019), 0.47),
}


def load_or_import(filename, options=None):
    source = SOURCE / filename
    package = f"{DESTINATION}/{source.stem}"
    if unreal.EditorAssetLibrary.does_asset_exist(package):
        return unreal.load_asset(package)
    if not source.is_file():
        raise FileNotFoundError(source)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", DESTINATION)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", False)
    if options:
        task.set_editor_property("factory", unreal.FbxFactory())
        task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(package)


def coat_texture(material, key, plug, row):
    texture = load_or_import(f"T_TenantCoat_{key}.png")
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError(f"Unable to import the Tenant coat channel {key}")
    sampler = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    if key != "D":
        texture.set_editor_property("srgb", False)
        if key == "N":
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            sampler = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        else:
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            sampler = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
    node = EDIT.create_material_expression(material, unreal.MaterialExpressionTextureSample, -420, row)
    node.set_editor_property("texture", texture)
    node.set_editor_property("sampler_type", sampler)
    if not EDIT.connect_material_property(node, "R" if key == "R" else "RGB", plug):
        raise RuntimeError(f"Unable to connect coat channel {key}")


def make_surface(name, tint, roughness):
    package = f"{DESTINATION}/M_{name}"
    material = unreal.load_asset(package)
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            f"M_{name}", DESTINATION, unreal.Material, unreal.MaterialFactoryNew()
        )
    EDIT.delete_all_material_expressions(material)
    if name == "Tenant_WetCoat":
        coat_texture(material, "D", unreal.MaterialProperty.MP_BASE_COLOR, 0)
        coat_texture(material, "N", unreal.MaterialProperty.MP_NORMAL, 260)
        coat_texture(material, "R", unreal.MaterialProperty.MP_ROUGHNESS, 520)
    else:
        base = EDIT.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -350, 10)
        base.set_editor_property("constant", unreal.LinearColor(*tint, 1))
        EDIT.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        value = EDIT.create_material_expression(material, unreal.MaterialExpressionConstant, -350, 170)
        value.set_editor_property("r", roughness)
        EDIT.connect_material_property(value, "", unreal.MaterialProperty.MP_ROUGHNESS)
    EDIT.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def main():
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    mesh = load_or_import("SM_Tenant_WetCoat.fbx", options)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError("Tenant static mesh import failed")
    box = mesh.get_bounding_box()
    dimensions = box.max - box.min
    if not 220 < dimensions.z < 248 or not 54 < max(dimensions.x, dimensions.y) < 100:
        raise RuntimeError(f"Unexpected Tenant dimensions in cm: {dimensions}")
    materials = mesh.get_editor_property("static_materials")
    used = set()
    for index, slot in enumerate(materials):
        name = str(slot.material_slot_name)
        if name not in SURFACES:
            raise RuntimeError(f"Unexpected Tenant material slot: {name}")
        used.add(name)
        mesh.set_material(index, make_surface(name, *SURFACES[name]))
    if used != set(SURFACES):
        raise RuntimeError(f"Incomplete Tenant materials: {sorted(used)}")
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    unreal.log(f"UNDERTOW_TENANT_READY {mesh.get_path_name()} size_cm={dimensions} min_z={box.min.z:.2f}")


main()
