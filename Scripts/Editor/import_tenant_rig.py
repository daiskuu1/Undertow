"""Import the Tenant's rig and walk loop with the coat's existing PBR materials."""

from pathlib import Path
import unreal


DIR = "/Game/Environment/Tenant"
DESTINATION = f"{DIR}/Rig"
SOURCE = Path(__file__).resolve().parents[2] / "Blender" / "Tenant" / "WetCoat" / "SK_Tenant_Rig.fbx"
MATERIALS = {
    "Tenant_WetCloth": "M_Tenant_WetCoat",
    "Tenant_Lining": "M_Tenant_DeepLining",
    "Tenant_Seam": "M_Tenant_Seam",
    "Tenant_Hand": "M_Tenant_Hand",
    "Tenant_Boot": "M_Tenant_Boot",
}


def main():
    options = unreal.FbxImportUI()
    for key, value in {
        "automated_import_should_detect_type": False,
        "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH,
        "import_as_skeletal": True,
        "import_mesh": True,
        "import_materials": False,
        "import_textures": False,
        "import_animations": True,
        "create_physics_asset": False,
        "override_animation_name": "A_TenantWalk",
    }.items():
        options.set_editor_property(key, value)
    task = unreal.AssetImportTask()
    for key, value in {
        "filename": str(SOURCE), "destination_path": DESTINATION, "automated": True,
        "factory": unreal.FbxFactory(), "options": options, "save": True, "replace_existing": False,
    }.items():
        task.set_editor_property(key, value)
    mesh = unreal.load_asset(f"{DESTINATION}/SK_Tenant_Rig")
    if not mesh:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = unreal.load_asset(f"{DESTINATION}/SK_Tenant_Rig")
    animation = unreal.load_asset(f"{DESTINATION}/A_TenantWalk")
    if not isinstance(mesh, unreal.SkeletalMesh) or not isinstance(animation, unreal.AnimSequence):
        raise RuntimeError(f"Skeletal mesh or walk import missing: {unreal.EditorAssetLibrary.list_assets(DESTINATION)}")
    skeleton = mesh.get_editor_property("skeleton")
    if not isinstance(skeleton, unreal.Skeleton) or animation.get_editor_property("skeleton") != skeleton:
        raise RuntimeError("The mesh and walk must share the same saved skeleton")
    if not unreal.EditorAssetLibrary.save_loaded_asset(skeleton, only_if_is_dirty=False):
        raise RuntimeError(f"Unable to save the skeleton: {skeleton.get_path_name()}")
    material_slots = mesh.get_editor_property("materials")
    for slot in material_slots:
        key = str(slot.material_slot_name)
        from_path = f"{DIR}/{MATERIALS[key]}"
        target = f"{DESTINATION}/M_Rig_{key.removeprefix('Tenant_')}"
        surface = unreal.load_asset(target) or unreal.EditorAssetLibrary.duplicate_asset(from_path, target)
        if not surface:
            raise RuntimeError(f"Missing rig material {from_path}")
        surface.set_editor_property("used_with_skeletal_mesh", True)
        unreal.MaterialEditingLibrary.recompile_material(surface)
        unreal.EditorAssetLibrary.save_loaded_asset(surface)
        slot.set_editor_property("material_interface", surface)
    mesh.set_editor_property("materials", material_slots)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    unreal.EditorAssetLibrary.save_loaded_asset(animation)
    unreal.log(f"UNDERTOW_TENANT_WALK_READY {mesh.get_path_name()} {animation.get_path_name()} {skeleton.get_path_name()}")


if __name__ == "__main__":
    main()
