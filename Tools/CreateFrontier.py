"""Run via the UE PythonScript commandlet once after frontier_terrain.py."""
import json
import math
import random
from pathlib import Path
import unreal as u

folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Frontier'
layout = json.loads((folder/'layout.json').read_text())
towns, camps = (layout[k] for k in ('places', 'sites'))
level = '/Game/Levels/Frontier'
dest = '/Game/Levels/FrontierArt'
assets = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
rng = random.Random(141)

if assets.does_asset_exist(level):
    raise RuntimeError('Frontier already exists. Refusing to overwrite a level.')

def asset(path):
    obj = u.load_asset(path if path.startswith('/') else '/Game/'+path)
    if not obj:
        raise RuntimeError(path)
    return obj


def spawn(kind, name, x=0, y=0, z=0, yaw=0, pitch=0):
    actor = actors.spawn_actor_from_class(kind, u.Vector(-y, x, z), u.Rotator(0,pitch,yaw))
    actor.set_actor_label(name)
    return actor


def mesh(path, name, x, y, width, yaw=0, z=0):
    data = asset(path)
    b = data.get_bounds()
    scale = width / (2*max(b.box_extent.x,b.box_extent.y))
    actor = spawn(u.StaticMeshActor, name, x,y,z+(b.box_extent.z-b.origin.z)*scale, yaw)
    comp = actor.static_mesh_component
    comp.set_static_mesh(data)
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    actor.set_actor_scale3d(u.Vector(scale,scale,scale))
    return actor


def material():
    if not assets.does_asset_exist(dest+'/T_Frontier'):
        task = u.AssetImportTask()
        for key, value in dict(filename=str(folder/'T_Frontier.png'),destination_path=dest,
                               automated=True,save=True).items():
            task.set_editor_property(key,value)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = asset(dest+'/T_Frontier')
    if assets.does_asset_exist(dest+'/M_Frontier'):
        return asset(dest+'/M_Frontier')
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset('M_Frontier',dest,u.Material,u.MaterialFactoryNew())
    lib = u.MaterialEditingLibrary
    sample = lib.create_material_expression(mat,u.MaterialExpressionTextureSample,-350,0)
    sample.set_editor_property('texture', tex)
    assert lib.connect_material_property(sample,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    assets.save_loaded_asset(mat)
    return mat


ground = material()
assert levels.new_level(level)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',u.EWFrontierMode.static_class())
board = spawn(u.EWFrontierBoard,'Frontier | Campaign')
board.set_editor_property('places',[u.Vector2D(*p) for p in towns])
board.set_editor_property('sites',[u.Vector2D(*p) for p in camps])
for prop, paths in {
    'figures':['4-Character/Wingman/wingman_rigged_01','1-Units/StoneGolem/Mesh/stone_golem_ue4'],
    'animations':['4-Character/Wingman/Animation/Breathing_Idle_Anim',
                  '4-Character/Wingman/Animation/Standard_Run_2_Anim',
                  '1-Units/StoneGolem/Mesh/Slow_Mutant_Walking_Anim'],
    'portraits':['4-Character/Wingman/Wingman_Icon','2-Building/TempleofWings/TempleOfWing_Icon',
                 '2-Building/AltarOfGolem/AltarOfMana/AltarOfMana_Icon',
                 '2-Building/AltarOfGolem/EarthTemple/EarthTemple_Icon',
                 '2-Building/ResearchFront/EnergyTower/energy_tower_icon'],
    'sounds':['SFX/etc/open_panel_01','SFX/etc/coin_obtain_sound']
}.items():
    board.set_editor_property(prop,[asset(p) for p in paths])

floor = mesh('/Engine/BasicShapes/Plane','Vale | Terrain',0,0,16800,90)
floor.set_actor_scale3d(u.Vector(layout['width']/100,layout['height']/100,1))
floor.static_mesh_component.set_material(0,ground)
sun = spawn(u.DirectionalLight,'Vale | Sun',z=4500,yaw=44,pitch=-51)
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_intensity(3.2)
sun.light_component.set_light_color(u.LinearColor(1,.91,.76,1))
sky = spawn(u.SkyLight,'Vale | Sky',z=4900)
sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sky.light_component.set_intensity(1.0)
sky.light_component.set_editor_property('lower_hemisphere_is_black',False)
sky.light_component.set_editor_property('source_type',u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.light_component.set_editor_property('cubemap',asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
spawn(u.PlayerStart,'Vale | Start',towns[0][0]+900,400,140)
facing = {str(k):v for k,v in board.get_editor_property('city_facing').items()}
for i,(path,width) in enumerate([
    ('TempleofWings/TempleofWings',1120),('City/ArcaneTower/ArcaneTower',830),
    ('City/EarthGolemTemple/EarthGolemTemple',980),('AltarOfGolem/AltarOfMana/AltarOfMana',1180),
    ('EnemyBuildings/GolemSanctuary/StaticMeshes/golem_sanctuary_retopoed',930),
    ('ResearchFront/EnergyTower/EnergyTower',670),('EnemyBuildings/ImmuneCore/ImmuneCoreMesh',1140)
]):
    mesh('2-Building/'+path,'City %02d'%i,*towns[i],width,facing[path.split('/')[-1]])

foliage = 'Fab/Stylescape/Foliage/'
for i,(x,y) in enumerate(camps):
    for j in range(5):
        a = j*1.24
        rock = mesh(foliage+'Ground/SM_RockMedium_01','Circle %02d'%i,
                    x+165*math.cos(a),y+150*math.sin(a),139,j*74,-20)
        rock.set_actor_scale3d(rock.get_actor_scale3d()*u.Vector(1,1,2.2))


def clear(x,y):
    if abs(x-3580-620*math.sin(y/800)-212*math.sin(y/374))<250:
        return False
    if any(math.hypot(x-u,y-v)<650 for u,v in towns+camps):
        return False
    return True


for kind, points in layout['landmarks'].items():
    for i, (x,y) in enumerate(points):
        obj = mesh(foliage+kind,f'Wilds | Landmark {i:03}',x,y,240+36*(i%4),i*137%360,-12)
        obj.set_folder_path('Wilds')

for n in range(260):
    cx,cy = rng.uniform(-layout['width']/2,layout['width']/2),rng.uniform(-layout['width']/4,layout['width']/4)
    tree = rng.choice(['Trees/SM_SS_SpruceTree','Trees/SM_SS_OakTree01','Ground/SM_RockLarge_01'])
    for k in range(6):
        x,y = rng.gauss(cx,464),rng.gauss(cy,386)
        if clear(x,y):
            kind = tree if k<4 else 'Ground/SM_Bush_01'
            width = rng.uniform(215,410) if k<4 else rng.uniform(90,175)
            obj = mesh(foliage+kind,'Wilds',x,y,width,rng.randrange(360),-12)
            obj.set_folder_path('Wilds')
actors.select_nothing()
assert levels.save_current_level()
u.log('FR_COMPLETE saved Frontier')
