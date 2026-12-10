# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Import the hash-verified alpha.6 PCM bank through Unreal's SoundWave factory."""

from hashlib import sha256
import json
from pathlib import Path
import re

import unreal

DESTINATION = "/Game/Boing/Audio"
NAME = re.compile(r"SW_Boing(?:Retro|Soft|Metallic|Bells)(?:Floor|Wall|Ceiling|Pair|Front)\.wav")


def main():
    """Import twenty reviewed sources and verify each saved SoundWave's PCM properties."""
    root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source_dir = root / "Audio/Source"
    manifest_path = source_dir / "impact_profiles.json"
    manifest = json.loads(manifest_path.read_bytes())
    records = manifest["files"]
    if len(records) != 20 or any(not NAME.fullmatch(filename) for filename in records):
        raise ValueError("Expected the twenty alpha.6 clips. Original assets are outside the import bank.")
    tasks = []
    for filename, record in records.items():
        source = source_dir / filename
        payload = source.read_bytes()
        if len(payload) != record["bytes"] or sha256(payload).hexdigest() != record["sha256"]:
            raise ValueError(f"Regenerate or restore the reviewed PCM bytes for {filename}")
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("destination_name", source.stem)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        tasks.append((task, source.stem, record))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([row[0] for row in tasks])

    inventory = {}
    for task, name, record in tasks:
        paths = list(task.get_editor_property("imported_object_paths"))
        if paths != [f"{DESTINATION}/{name}.{name}"]:
            raise RuntimeError(f"Unexpected object paths for {name}. Received {paths}")
        sound = unreal.load_asset(paths[0])
        if not isinstance(sound, unreal.SoundWave):
            raise RuntimeError(f"{paths[0]} is not a SoundWave")
        sound.set_editor_property("sound_asset_compression_type", unreal.SoundAssetCompressionType.PCM)
        channels = sound.get_editor_property("num_channels")
        duration = sound.get_editor_property("duration")
        if channels != 1 or abs(duration - record["duration_seconds"]) > .0001:
            raise RuntimeError(f"Unexpected imported channel count or duration for {name}")
        if not unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {paths[0]}")
        asset = root / "Content/Boing/Audio" / f"{name}.uasset"
        payload = asset.read_bytes()
        inventory[name] = {"object_path": paths[0], "channels": channels, "duration_seconds": duration,
                           "source_sha256": record["sha256"], "asset_sha256": sha256(payload).hexdigest()}

    evidence = root / "Saved/AudioProfileAuthoring"
    evidence.mkdir(parents=True, exist_ok=True)
    (evidence / "import.json").write_text(json.dumps(inventory, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Imported and verified {len(inventory)} mono PCM profile assets.")


if __name__ == "__main__":
    main()
