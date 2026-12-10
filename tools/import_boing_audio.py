# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Import the original Boing PCM source as independent Unreal SoundWave assets."""
from pathlib import Path
import unreal


def main():
    """Create or reimport and save the three authored audio assets."""
    root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    tasks = []
    for variant in ("Floor", "Wall", "Ceiling"):
        name = f"SW_Boing{variant}"
        source = root / "Audio" / "Source" / f"{name}.wav"
        assert source.is_file(), source
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", "/Game/Boing/Audio")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        paths = task.get_editor_property("imported_object_paths")
        assert len(paths) == 1, paths
        sound = unreal.load_asset(paths[0])
        assert isinstance(sound, unreal.SoundWave), paths
        sound.set_editor_property("sound_asset_compression_type", unreal.SoundAssetCompressionType.PCM)
        assert unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False)
        print((paths[0], sound.get_editor_property("duration")))


if __name__ == "__main__":
    main()
