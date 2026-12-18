"""Import the five meshes produced by PrepareSolenheim.py into Frontier."""
from pathlib import Path
import unreal as u

base = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Solenheim"
dest = "/Game/Levels/FrontierArt/Solenheim"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
material = "M_Solenheim"
if not assets.does_asset_exist(dest + "/" + material):
    mat = tools.create_asset(material, dest, u.Material, u.MaterialFactoryNew())
else:
    mat = u.load_asset(dest + "/" + material)

# FBX stores sRGB vertex colors. Restore contrast under the bright map light.
color = lib.get_material_property_input_node(mat, u.MaterialProperty.MP_BASE_COLOR)
if color is None:
    color = lib.create_material_expression(mat, u.MaterialExpressionVertexColor, -660, 0)
if isinstance(color, u.MaterialExpressionVertexColor):
    linear = lib.create_material_expression(mat, u.MaterialExpressionPower, -440, 0)
    linear.set_editor_property("const_exponent", 2.2)
    scale = lib.create_material_expression(mat, u.MaterialExpressionMultiply, -220, 0)
    scale.set_editor_property("const_b", .43)
    assert lib.connect_material_expressions(color, "", linear, "Base")
    assert lib.connect_material_expressions(linear, "", scale, "A")
    assert lib.connect_material_property(scale, "", u.MaterialProperty.MP_BASE_COLOR)
    mat.set_editor_property("two_sided", True)
    assert assets.save_loaded_asset(mat, False)
else:
    assert isinstance(color, u.MaterialExpressionMultiply)
u.log("SOLENHEIM vertex material ready")

for stage in range(1, 6):
    name = f"SM_Solenheim_{stage:02}"
    task = u.AssetImportTask()
    options = u.FbxImportUI()
    options.import_as_skeletal = False
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    data = options.static_mesh_import_data
    data.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    for k, v in dict(filename=str(base / (name+".fbx")), destination_path=dest,
                     automated=True, replace_existing=True, save=False, options=options).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    assert task.get_editor_property("imported_object_paths"), name
    mesh = u.load_asset(dest + "/" + name)
    assert mesh and len(mesh.get_editor_property("static_materials")) == 1, name
    mesh.set_material(0, mat)
    assert assets.save_loaded_asset(mesh, False)
    u.log(f"SOLENHEIM {name} {mesh.get_bounds().box_extent}")
