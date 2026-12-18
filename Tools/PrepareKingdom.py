"""Run in Blender 5.2 with --disable-autoexec. Pass the Kingdom ZIP after --."""
from pathlib import Path
from array import array
import math
import sys
import zipfile

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

source = Path(sys.argv[sys.argv.index("--") + 1])
out = Path(__file__).resolve().parents[1] / "Saved" / "Kingdom"
out = out / 'Prepared'
out.mkdir(exist_ok=True, parents=True)
stages = ("01_Hamlet", "02_Market", "03_Fortress", "04_Castle", "05_Cathedral")
with zipfile.ZipFile(source) as package:
    for stage in stages:
        name = stage + ".blend"
        (out / name).write_bytes(package.read(name))

directions = []
for i in range(18):
    z = (i + .5) / 9 - 1
    r = math.sqrt(1 - z*z)
    directions.append(Vector((r*math.sin(i*2.4), r*math.cos(i*2.4), z)))

for step, stage in enumerate(stages, 1):
    bpy.ops.wm.open_mainfile(filepath=str(out / (stage + ".blend")), load_ui=False, use_scripts=False)
    bpy.ops.object.select_all(action='DESELECT')
    parts = [o for o in bpy.context.scene.objects if o.type == 'MESH' and not o.hide_render]
    if not parts:
        raise ValueError(f"No visible meshes in {stage}")
    for obj in parts:
        obj.select_set(True)
        # At map scale the studio bevels are subpixel. Retain the modeled geometry.
        for modifier in list(obj.modifiers):
            if modifier.type == 'BEVEL':
                obj.modifiers.remove(modifier)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = f"SM_Kingdom_{step:02}"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mesh = obj.data
    mesh.name = obj.name
    low, high = Vector(obj.bound_box[0]), Vector(obj.bound_box[6])
    center = (low + high) / 2
    center.z = low.z
    for vertex in mesh.vertices:
        vertex.co -= center
    mesh.update()
    colors = [m.diffuse_color[:3] for m in mesh.materials]
    if mesh.color_attributes.active_color:
        mesh.color_attributes.remove(mesh.color_attributes.active_color)
    attr = mesh.color_attributes.new(name="City", type='BYTE_COLOR', domain='CORNER')
    # Short rays darken recessed details even at the map camera's small scale.
    tree = BVHTree.FromPolygons([v.co for v in mesh.vertices], [p.vertices[:] for p in mesh.polygons])
    shades = {}
    # Batch reads and writes to avoid invalidating the corner normal cache per loop.
    normals = array("f", [0.0]) * (3 * len(mesh.loops))
    mesh.corner_normals.foreach_get("vector", normals)
    pixels = array("f", [1.0]) * (4 * len(mesh.loops))
    for face in mesh.polygons:
        base = colors[face.material_index]
        for index in face.loop_indices:
            loop = mesh.loops[index]
            normal = Vector(normals[3*index:3*index+3])
            key = (loop.vertex_index, normal.to_tuple(2))
            if key not in shades:
                at = mesh.vertices[loop.vertex_index].co + normal * .016
                rays = [d for d in directions if normal.dot(d) > .08]
                blocked = sum(tree.ray_cast(at, d, 1.22)[0] is not None for d in rays)
                shades[key] = .96 - .68 * blocked / max(1, len(rays))
            for channel, value in enumerate(base):
                pixels[4*index + channel] = value * shades[key]
    attr.data.foreach_set('color', pixels)
    # The originals use procedural shading. Supply noncollapsed UVs so UE
    # can construct tangents on walls as well as roofs without a texture.
    while mesh.uv_layers:
        mesh.uv_layers.remove(mesh.uv_layers[0])
    uv = mesh.uv_layers.new(name="Map")
    coords = array("f", [0.0]) * (2 * len(mesh.loops))
    for face in mesh.polygons:
        normal = face.normal
        axis = max(range(3), key=lambda i: abs(normal[i]))
        u, v = (axis + 1) % 3, (axis + 2) % 3
        for index in face.loop_indices:
            point = mesh.vertices[mesh.loops[index].vertex_index].co
            coords[2*index] = point[u]
            coords[2*index + 1] = point[v]
    uv.uv.foreach_set("vector", coords)
    mesh.materials.clear()
    print("KINGDOM", obj.name, tuple(obj.dimensions), len(mesh.polygons), flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out / (obj.name + ".fbx")), use_selection=True,
        object_types={'MESH'}, axis_forward='-Y', axis_up='Z', colors_type='SRGB',
        mesh_smooth_type="FACE", global_scale=.35, use_triangles=True, bake_anim=False, add_leaf_bones=False)
