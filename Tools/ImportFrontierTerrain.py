"""Update the Frontier landscape texture and the separate material for captured roads."""
from pathlib import Path
import unreal as u

folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Frontier'
dest = '/Game/Levels/FrontierArt'
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
for name in ['T_Frontier', 'T_FrontierTrack']:
    task = u.AssetImportTask()
    for key, value in dict(filename=str(folder/(name+'.png')),destination_path=dest,
                           replace_existing=True,automated=True,save=True).items():
        task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    assert task.get_editor_property('imported_object_paths'), name

if not assets.does_asset_exist(dest+'/M_FrontierTrack'):
    mat = tools.create_asset('M_FrontierTrack',dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    lib = u.MaterialEditingLibrary
    sample = lib.create_material_expression(mat,u.MaterialExpressionTextureSample,-350,0)
    sample.set_editor_property('texture',u.load_asset(dest+'/T_FrontierTrack'))
    assert lib.connect_material_property(sample,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    assert lib.connect_material_property(sample,'A',u.MaterialProperty.MP_OPACITY_MASK)
    assert assets.save_loaded_asset(mat,False)
u.log('FR_TERRAIN imported terrain and road')
