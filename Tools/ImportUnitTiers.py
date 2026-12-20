"""Import the private Frontier castle and full-body unit sheets using the Unreal Python commandlet."""
from pathlib import Path

import unreal as u

folder = "Levels/FrontierArt/HUDArt"
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / folder / "Source"
for sheet in ("T_UnitBodiesA", "T_UnitBodiesB", "T_CastleViews", "T_FieldBodies"):
    source = root / (sheet + ".png")
    assert source.is_file(), source
    task = u.AssetImportTask()
    for name, value in dict(filename=str(source), destination_path="/Game/" + folder,
                            replace_existing=True, automated=True, save=False).items():
        task.set_editor_property(name, value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    assert len(paths) == 1, paths
    texture = u.load_asset(paths[0])
    texture.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("never_stream", True)
    texture.set_editor_property("srgb", True)
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False)
    u.log("EW_UNIT_ATLAS saved " + paths[0])
