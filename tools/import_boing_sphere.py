# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Import the procedural Boing sphere into a dedicated Unreal asset package."""

from pathlib import Path
import runpy
import tempfile

import unreal


MESH_PATH = "/Game/Boing/Meshes/SM_BoingBall_UV128"
EXPECTED_TRIANGLES = 2 * 128 * 63


def import_sphere(mesh_path=MESH_PATH):
    """Create the mesh if missing and verify LOD0 bounds and triangle count."""
    mesh = unreal.load_asset(mesh_path) if unreal.EditorAssetLibrary.does_asset_exist(mesh_path) else None
    if mesh is None:
        source = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
        generate = runpy.run_path(str(source / "tools" / "boing_uv_sphere.py"))["write_sphere_obj"]
        with tempfile.TemporaryDirectory(prefix="boing-mesh-", dir=source / "Saved") as directory:
            directory_path, asset_name = mesh_path.rsplit("/", 1)
            obj = Path(directory) / (asset_name + ".obj")
            generate(obj)
            options = unreal.FbxImportUI()
            options.set_editor_property("import_materials", False)
            options.set_editor_property("import_textures", False)
            options.set_editor_property("import_as_skeletal", False)
            options.static_mesh_import_data.set_editor_property(
                "normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
            )
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", str(obj))
            task.set_editor_property("destination_path", directory_path)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", False)
            task.set_editor_property("save", False)
            task.set_editor_property("options", options)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            mesh = unreal.load_asset(mesh_path)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError("Boing sphere import did not produce the designated static mesh")
    bounds = mesh.get_bounds()
    if mesh.get_num_triangles(0) != EXPECTED_TRIANGLES:
        raise RuntimeError(f"Unexpected LOD0 triangle count: {mesh.get_num_triangles(0)}")
    if any(abs(value - 50) > 0.01 for value in (bounds.box_extent.x, bounds.box_extent.y, bounds.box_extent.z)):
        raise RuntimeError(f"Unexpected sphere dimensions: {bounds}")
    if any(abs(value) > 0.01 for value in (bounds.origin.x, bounds.origin.y, bounds.origin.z)):
        raise RuntimeError(f"Sphere pivot is off center: {bounds}")
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Unable to save high-resolution Boing mesh")
    print(f"Boing UV128 LOD0: {mesh.get_num_vertices(0)} render vertices, "
          f"{mesh.get_num_triangles(0)} triangles, {bounds}")
    return mesh


if __name__ == "__main__":
    import_sphere()
