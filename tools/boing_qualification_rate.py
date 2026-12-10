# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Measure the real Boing playback clock at one configured setting in owned PIE."""

import json
from pathlib import Path
import time
import unreal


output = Path(BOING_QUALIFICATION_DIR)
request = json.loads((output / "request.json").read_text(encoding="utf-8"))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
bridge, = [value for value in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if value.get_outer() == world]
assert not bridge.is_playback_paused()
assert bridge.reset_playback()
start = time.monotonic()
initial_sim = bridge.get_simulation_seconds()


def sample(_delta):
    """Record the elapsed physical and playback intervals once the window closes."""
    elapsed = time.monotonic() - start
    if elapsed >= request["duration"]:
        observed = (bridge.get_simulation_seconds() - initial_sim) / elapsed
        (output / "result.json").write_text(json.dumps({"requested": request["rate"],
            "observed": observed, "wall_seconds": elapsed}, indent=2) + "\n", encoding="utf-8")
        unreal.unregister_slate_post_tick_callback(handle)


handle = unreal.register_slate_post_tick_callback(sample)
