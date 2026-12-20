"""Import Frontier town panoramas and looping stereo music with Unreal Python."""
from pathlib import Path

import unreal as u

folder = "Levels/FrontierArt/Towns"
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / folder / "Source"
for source in sorted(root.glob("Town*.*")):
    if source.suffix not in (".png", ".wav"):
        continue
    task = u.AssetImportTask()
    for name, value in dict(filename=str(source), destination_path="/Game/" + folder,
                            replace_existing=True, automated=True, save=False).items():
        task.set_editor_property(name, value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    assert len(paths) == 1, paths
    asset = u.load_asset(paths[0])
    if source.suffix == ".png":
        asset.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        asset.set_editor_property("never_stream", True)
        asset.set_editor_property("srgb", True)
    else:
        asset.set_editor_property("looping", True)
        assert asset.get_editor_property("looping")
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False)
    u.log("EW_CITY_ASSET saved " + paths[0])
