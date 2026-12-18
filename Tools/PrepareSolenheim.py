"""Blender background script. Pass the original Solenheim GLB after --."""
from pathlib import Path
import sys
import math

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

source = Path(sys.argv[sys.argv.index("--") + 1])
out = Path(sys.argv[-1]) if len(sys.argv) > sys.argv.index("--") + 2 else Path(__file__).resolve().parents[1] / "Saved" / "Solenheim"
out.mkdir(exist_ok=True, parents=True)
# GLB has named material slots but procedural shaders lose their base colors.
# Stable linear colors for the miniature. The GLB contains no texture images.
palette = {"Sol_" + key: color for key, color in {
    "Limestone": (.71,.59,.45), "LimestoneTrim": (.84,.72,.55), "MarbleIvory": (.91,.85,.74),
    "Cobble": (.55,.47,.37), "TimberDark": (.14,.065,.03), "WoodWarm": (.40,.21,.09),
    "WoodPalisade": (.41,.23,.11), "Plaster": (.89,.79,.63), "ThatchGold": (.91,.51,.09),
    "RoofTerracotta": (.58,.12,.037), "RoofCrimson": (.39,.019,.035), "FabricCrimson": (.54,.018,.03),
    "Gold": (.98,.58,.075), "Iron": (.10,.12,.16), "GrassInner": (.25,.39,.12),
    "DirtInner": (.46,.33,.20), "Water": (.07,.33,.49), "WindowGlow": (1.,.72,.28),
    "WindowDark": (.044,.065,.10), "AwningStriped": (.68,.08,.10), "Foliage": (.12,.31,.065),
}.items()}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source), merge_vertices=False)
parts = [obj for obj in bpy.context.scene.objects if obj.type == 'MESH']
assert all(obj.name.startswith(tuple(f"S{i}_" for i in range(1,6))) for obj in parts)
groups = [[obj for obj in parts if obj.name.startswith(f"S{i}_")] for i in range(1,6)]
directions = []
for i in range(18):
    z = (i + .5) / 9 - 1
    r = math.sqrt(1 - z*z)
    directions.append(Vector((r*math.sin(i*2.4), r*math.cos(i*2.4), z)))

for step, group in enumerate(groups, 1):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in group:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = group[0]
    bpy.ops.object.join()
    obj = group[0]
    obj.name = f"SM_Solenheim_{step:02}"
    obj.location.x -= (step - 3) * 9.35
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mesh = obj.data
    mesh.name = obj.name
    attr = mesh.color_attributes.new(name="City", type='BYTE_COLOR', domain='CORNER')
    # Short rays darken recessed details even at the map camera's small scale.
    tree = BVHTree.FromPolygons([v.co for v in mesh.vertices], [p.vertices[:] for p in mesh.polygons])
    shades = {}
    for face in mesh.polygons:
        base = palette[mesh.materials[face.material_index].name]
        for index in face.loop_indices:
            loop = mesh.loops[index]
            normal = loop.normal
            key = (loop.vertex_index, normal.to_tuple(2))
            if key not in shades:
                at = mesh.vertices[loop.vertex_index].co + normal * .012
                rays = [d for d in directions if normal.dot(d) > .08]
                blocked = sum(tree.ray_cast(at, d, .85)[0] is not None for d in rays)
                shades[key] = .96 - .68 * blocked / max(1, len(rays))
            attr.data[index].color = (*(v * shades[key] for v in base), 1.)
    mesh.materials.clear()
    print("SOLENHEIM", obj.name, tuple(obj.dimensions), len(mesh.polygons), flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out / (obj.name + ".fbx")), use_selection=True,
        object_types={'MESH'}, axis_forward='-Y', axis_up='Z', colors_type='SRGB',
        mesh_smooth_type="FACE", use_triangles=True, bake_anim=False, add_leaf_bones=False)
