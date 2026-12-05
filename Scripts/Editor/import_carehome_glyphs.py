"""Import the approved original language atlas used by the care-home HUD."""

from pathlib import Path

import unreal


def import_glyph_atlas():
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    atlas = project / "Art" / "Glyphs" / "atlas_L1.png"
    if not atlas.is_file():
        raise FileNotFoundError(atlas)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(atlas))
    task.set_editor_property("destination_path", "/Game/CareHome/UI")
    task.set_editor_property("destination_name", "T_CareGlyphs")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset("/Game/CareHome/UI/T_CareGlyphs")
    if texture is None:
        raise RuntimeError("Care-home glyph atlas import failed")
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("filter", unreal.TextureFilter.TF_BILINEAR)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    unreal.log("CARE_GLYPHS_READY")


import_glyph_atlas()
