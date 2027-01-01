"""Local, offline Blender bridge. Output is a temporary, Y-up triangle OBJ."""
from pathlib import Path
import sys
import bpy

source, target = map(Path, sys.argv[sys.argv.index("--") + 1:])
kind = source.suffix.lower()
if kind == ".blend":
    status = bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if kind == ".fbx":
        # Blender 5.1 and 4.x support different importer entry points.
        importer = bpy.ops.wm.fbx_import if "fbx_import" in dir(bpy.ops.wm) else bpy.ops.import_scene.fbx
    elif kind in (".glb", ".gltf"):
        importer = bpy.ops.import_scene.gltf
    elif kind == ".stl":
        importer = bpy.ops.wm.stl_import
    elif kind == ".ply":
        importer = bpy.ops.wm.ply_import
    else:
        raise ValueError("Unsupported mesh type")
    status = importer(filepath=str(source))
if "FINISHED" not in status:
    raise ValueError("Blender could not import this scene")

graph = bpy.context.evaluated_depsgraph_get()
vertices = triangles = 0
with target.open("x", encoding="utf-8", newline="\n") as output:
    for instance in graph.object_instances:
        obj = instance.object
        if obj.type not in {"MESH", "CURVE", "FONT", "SURFACE"} or not instance.show_self:
            continue
        mesh = obj.to_mesh()
        try:
            mesh.calc_loop_triangles()
            if len(mesh.vertices) + vertices > 4000000 or len(mesh.loop_triangles) + triangles > 2000000:
                raise ValueError("Reduce the mesh before import")
            if not mesh.loop_triangles:
                continue
            transform = instance.matrix_world
            for v in mesh.vertices:
                x, y, z = transform @ v.co
                output.write(f"v {x:.9g} {z:.9g} {-y:.9g}\n")
            previous = None
            for face in mesh.loop_triangles:
                if face.material_index != previous:
                    previous = face.material_index
                    slot = mesh.materials[previous] if previous < len(mesh.materials) else None
                    name = slot.name.lower() if slot else ""
                    token = next((s for s in ("brass", "gold", "iron", "soot", "ember") if s in name), "base")
                    output.write(f"usemtl {token}\n")
                a, b, c = (vertices + i + 1 for i in face.vertices)
                output.write(f"f {a} {b} {c}\n")
            vertices += len(mesh.vertices)
            triangles += len(mesh.loop_triangles)
            if output.tell() > 192 << 20:
                raise ValueError("Intermediate file exceeds 192 MiB")
        finally:
            obj.to_mesh_clear()
if not triangles:
    raise ValueError("No evaluated mesh triangles in the active scene")
print(f"Converted {triangles} triangles from {source.name}")
