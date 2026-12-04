"""Import David's original menu art and the static Grenze typefaces."""

from pathlib import Path

import unreal


SOURCE = Path(__file__).resolve().parents[2] / "Art" / "UI"
DESTINATION = "/Game/UI/Art"


def import_file(filename, name, factory=None, replace=False):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(SOURCE / filename))
    task.set_editor_property("destination_path", DESTINATION)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", replace)
    task.set_editor_property("save", True)
    if factory is not None:
        task.set_editor_property("factory", factory)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return list(task.get_editor_property("imported_object_paths"))


def main():
    texture = unreal.load_asset(f"{DESTINATION}/T_TitleMenu")
    if not texture:
        import_file("T_TitleMenu.png", "T_TitleMenu")
        texture = unreal.load_asset(f"{DESTINATION}/T_TitleMenu")
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError("Title menu art did not import as a texture")
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)
    unreal.log(f"UNDERTOW_TITLE_READY {texture.get_path_name()}")

    for kind in ("Regular", "Italic"):
        face = f"F_Grenze_{kind}"
        if not unreal.EditorAssetLibrary.does_asset_exist(f"{DESTINATION}/{face}_Font"):
            factory = unreal.FontFileImportFactory()
            factory.set_editor_property("batch_create_font_asset", unreal.BatchCreateFontAsset.YES)
            for path in import_file(f"Grenze-{kind}.ttf", face, factory, replace=True):
                unreal.log(f"UNDERTOW_FONT_READY {path}")
        font = unreal.load_asset(f"{DESTINATION}/{face}_Font")
        if not isinstance(font, unreal.Font):
            raise RuntimeError(f"No runtime Font created for {face}")
        if not unreal.EditorAssetLibrary.save_loaded_asset(font, only_if_is_dirty=False):
            raise RuntimeError(f"Unable to save {font.get_path_name()}")
    for path in unreal.EditorAssetLibrary.list_assets(DESTINATION, recursive=False):
        asset = unreal.load_asset(path)
        unreal.log(f"UNDERTOW_UI_ASSET {path} class={asset.get_class().get_name()}")


main()
