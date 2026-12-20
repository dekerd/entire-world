"""Apply a baked layout to an existing Frontier map, preserving its assets and references."""
import json
import math
from pathlib import Path
import unreal as u

folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Frontier'
layout = json.loads((folder/'layout.json').read_text())
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Levels/Frontier')
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
board, = [a for a in actors if isinstance(a, u.EWFrontierBoard)]
facing = {str(k):v for k,v in board.get_editor_property('city_facing').items()}
old = {key: [(p.x, p.y) for p in board.get_editor_property(key)] for key in ('places','sites')}
for key, places in old.items():
    assert len(places) == len(layout[key])
# The original terrain mesh had extra horizontal padding. Use city positions
# to keep the surrounding woods in the same regions when spacing changes.
stretch = layout['places'][0][0] / old['places'][0][0]
width = layout['width']
moved = dict(places=0, sites=0, ground=0)
# Reuse existing foliage instead of creating duplicate meshes on each bake.
landmarks = {Path(k).name: list(reversed(v)) for k,v in layout['landmarks'].items()}


def scenery_order(actor):
    label = actor.get_actor_label()
    return (0, label) if label.startswith('Wilds | Landmark') else (1, actor.get_name())


for actor in sorted(actors, key=scenery_order):
    name = actor.get_actor_label()
    loc = actor.get_actor_location()
    x, y = loc.y, -loc.x
    if name.startswith('City ') or name.startswith('Circle '):
        key = 'places' if name.startswith('City ') else 'sites'
        index = min(range(len(old[key])), key=lambda i: math.dist((x,y),old[key][i]))
        ox, oy = old[key][index]
        assert math.hypot(x-ox,y-oy)<225, name
        x, y = x-ox+layout[key][index][0], y-oy+layout[key][index][1]
        if key == 'places':
            model = actor.static_mesh_component.get_editor_property('static_mesh').get_name()
            actor.set_actor_rotation(u.Rotator(0,0,facing[model]),True)
        moved[key] += 1
    elif name.startswith('Wilds'):
        model = actor.static_mesh_component.get_editor_property('static_mesh').get_name()
        points = landmarks.get(model)
        x, y = points.pop() if points else (x*stretch, y*stretch)
        x = (x+width/2)%width-width/2
        # Move foliage off city and camp footprints, without moving the landmarks.
        for cx,cy in layout['places']+layout['sites']:
            if math.hypot(x-cx,y-cy) < 660:
                angle = math.atan2(y-cy,x-cx)
                x,y = cx+710*math.cos(angle),cy+710*math.sin(angle)
    elif name == 'Vale | Terrain':
        actor.set_actor_scale3d(u.Vector(width/100,layout['height']/100,1))
        moved['ground'] += 1
        continue
    elif name == 'Vale | Start':
        x,y = layout['places'][0][0]+900,400
    else:
        continue
    actor.set_actor_location(u.Vector(-y,x,loc.z),False,True)
assert not any(landmarks.values()), "Frontier is missing scenery for the trail markers"
assert moved == dict(places=len(old['places']), sites=5*len(old['sites']), ground=1), moved
for key in old:
    board.set_editor_property(key, [u.Vector2D(*p) for p in layout[key]])
assert levels.save_current_level()
u.log('FR_LAYOUT saved '+str(moved))
