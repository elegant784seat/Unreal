import os
import unreal

project = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
tools = unreal.AssetToolsHelpers.get_asset_tools()
for name in ("Hero", "Zombie"):
    dest = f"/Game/Characters/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{dest}/{name}"):
        continue
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property("import_as_skeletal", True)
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_animations", True)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    options.set_editor_property("create_physics_asset", False)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(project, "RawAssets", name + ".fbx"))
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    unreal.log(f"{name} imported: {list(paths)}")
    if not paths:
        raise RuntimeError(f"No Unreal assets were imported for {name}")
