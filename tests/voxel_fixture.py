"""Generate a simple import witness in each format with Blender's Python."""
from pathlib import Path
import sys
import bpy
from mathutils import Matrix, Vector

folder = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
folder.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
metal = bpy.data.materials.new("Brass")
dark = bpy.data.materials.new("Iron")
# A compact pulley with a pierced hub, a rounded tire and six spokes.
for radius, section, mat in ((1.15, 0.14, dark), (0.32, 0.11, metal), (1.04, 0.045, metal)):
    bpy.ops.mesh.primitive_torus_add(major_radius=radius, minor_radius=section,
                                   major_segments=64, minor_segments=16)
    bpy.context.object.data.materials.append(mat)
for i in range(3):
    bpy.ops.mesh.primitive_cube_add(size=1)
    obj = bpy.context.object
    obj.scale = (0.84, 0.14, 0.13)
    obj.rotation_euler.z = i * 1.0471975512
    obj.data.materials.append(dark)
    # Split each spoke at the bore, preserving actual negative space.
    direction = obj.rotation_euler.to_matrix() @ Vector((0.71, 0, 0))
    obj.location = direction
    other = obj.copy()
    other.data = obj.data.copy()
    other.location = -direction
    bpy.context.collection.objects.link(other)
for obj in bpy.context.scene.objects:
    obj.location = (obj.location.x, -obj.location.z, obj.location.y)
    obj.rotation_euler = (Matrix.Rotation(1.5707963268, 3, "X") @ obj.rotation_euler.to_matrix()).to_euler()
bpy.ops.wm.save_as_mainfile(filepath=str(folder / "wheel.blend"))
bpy.ops.wm.obj_export(filepath=str(folder / "wheel.obj"), export_triangulated_mesh=True)
bpy.ops.export_scene.fbx(filepath=str(folder / "wheel.fbx"), use_selection=False, bake_anim=False)
bpy.ops.export_scene.gltf(filepath=str(folder / "wheel.glb"), export_format="GLB")
bpy.ops.export_scene.gltf(filepath=str(folder / "wheel.gltf"), export_format="GLTF_SEPARATE")
bpy.ops.wm.ply_export(filepath=str(folder / "wheel.ply"))
bpy.ops.wm.stl_export(filepath=str(folder / "wheel.stl"))
