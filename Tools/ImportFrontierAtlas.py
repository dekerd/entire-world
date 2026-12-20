"""Create the runtime terrain material once with the authored terrain as its preview."""
import unreal as u

dest = '/Game/Levels/FrontierArt'
assets = u.EditorAssetLibrary
if not assets.does_asset_exist(dest+'/M_FrontierAtlas'):
    tools = u.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset('M_FrontierAtlas',dest,u.Material,u.MaterialFactoryNew())
    lib = u.MaterialEditingLibrary
    sample = lib.create_material_expression(mat,u.MaterialExpressionTextureSampleParameter2D,-350,0)
    sample.set_editor_property('texture',u.load_asset(dest+'/T_Frontier'))
    sample.set_editor_property('parameter_name',u.Name('Atlas'))
    assert lib.connect_material_property(sample,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    assert assets.save_loaded_asset(mat,False)
u.log('EW_ATLAS ready')
