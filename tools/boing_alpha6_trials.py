# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Collect alpha.6 educational captures and matched optional-overhead measurements."""

import json
from statistics import median

from tools.boing_alpha4_trials import custom_library
from tools.boing_alpha5_trials import with_advanced_camera


AUDIO = ("factory:audio", "factory:audio-bells")
VISUAL = {
    "disabled": "factory:visualization",
    "vectors": "factory:visualization-motion",
    "trajectories": "factory:visualization-trajectories",
    "laboratory": "factory:visualization-physics-laboratory",
    "collisions": "factory:visualization-collision-analysis",
    "energy": "factory:visualization-energy-momentum",
}
SWITCHES = ("history", "prediction", "velocity", "spin", "gravity", "normals",
            "impulse", "contacts", "energy", "counters")


def educational_soak_fixture(settings):
    """Keep the qualified four-ball reflective room and enable measured educational outputs."""
    fixture = with_advanced_camera(custom_library("reflective", 4, settings))
    fixture["version"] = 6
    working = fixture["working"]
    working["visualization"] = dict.fromkeys(SWITCHES, True) | {
        "ball_id": "", "history_seconds": 2.5, "sample_hz": 20, "prediction_seconds": 1.5,
        "vector_scale": 1, "line_width": 2, "marker_seconds": 0.8,
        "history_color": "50E6DF", "prediction_color": "F6D95E", "velocity_color": "7AFBAB",
        "spin_color": "E485F7", "gravity_color": "79B6FF", "normal_color": "FFED99",
        "impulse_color": "FFA275", "contact_color": "FF6D6D",
    }
    working["audio_profile"] = {
        "sounds": ["bells"] * 5, "pitch": 1, "pitch_variation": 0.035, "inner_radius": 1350,
        "falloff": 2600, "threshold": 25, "full_speed": 1300, "voices": 6,
    }
    # Keep the short percussive voices unobtrusive during sustained motion.
    working["settings"]["audio"]["master"] = 0.65
    working["settings"]["audio"]["bounce"] = 0.45
    return fixture


def educational_visuals(run, output, trials):
    """Capture production overlays and telemetry at native 1080p and 4K."""
    from PIL import Image

    target = output / "education"
    target.mkdir()
    sizes = {"1080p": (1920, 1080), "2160p": (3840, 2160)}
    request = []
    for label in ("vectors", "trajectories", "collisions", "energy", "laboratory"):
        for resolution, size in sizes.items():
            name = f"{label}-{resolution}"
            request.append({"name": name, "size": size, "cap": 0, "frames": 45, "moving": True,
                            "minimum_sim_seconds": 2.25, "scene": "factory:physics-laboratory",
                            "components": [VISUAL[label]], "expected_balls": 3, "screenshot": name})
    captured = trials(run, "educational-visuals", request)
    observed = json.loads((captured / "trials.json").read_bytes())
    for trial, observed_trial in zip(request, observed):
        name, (w, h) = trial["name"], trial["size"]
        with Image.open(captured / f"{name}.png") as raw:
            image = raw.crop((6, 70, 6+w, 70+h)) if raw.size == (w+12, h+76) else raw.copy()
            if image.size != (w, h):
                raise ValueError(f"{name} was not captured at native size")
            image.convert("RGB").save(target / f"{name}.png")
        if trial["name"].startswith(("trajectories", "laboratory")):
            if observed_trial["state"]["education"]["samples"] <= 0:
                raise ValueError(f"{name} did not record any live trajectory history")
    (target / "trials.json").write_text(json.dumps(observed, indent=2) + "\n", encoding="utf-8")
    return {"native_captures": len(observed), "evidence": "visual/education/trials.json"}


def educational_performance(run, trials, defaults):
    """Measure three matched 300-frame trials per optional configuration."""
    from tools.measure_boing_performance import summarize

    request = []
    cases = {
        "disabled": ("disabled", AUDIO[0]),
        "vectors": ("vectors", AUDIO[0]),
        "trajectories": ("trajectories", AUDIO[0]),
        "laboratory": ("laboratory", AUDIO[0]),
        "laboratory-bells": ("laboratory", AUDIO[1]),
        "disabled-bells": ("disabled", AUDIO[1]),
    }
    for index in range(1, 4):
        for name, (presentation, sound) in cases.items():
            request.append({
                "name": f"{name}-{index}", "size": (1920, 1080), "cap": 0, "frames": 300,
                "moving": True, "minimum_sim_seconds": 2.0, "expected_balls": 4,
                "components": [VISUAL[presentation], sound],
            })
    folder = trials(run, "educational-performance", request, preset_library=custom_library("reflective", 4, defaults))
    observed = json.loads((folder / "trials.json").read_bytes())
    data = summarize(folder)
    result = {}
    for name in cases:
        rows = [trial for trial in observed if trial["name"].rsplit("-", 1)[0] == name]
        assert len(rows) == 3
        timers = []
        resources = []
        for row in rows:
            timers.append(data[row["name"]]["timings"])
            resources.append(row["state"]["education"])
        result[name] = {"frames_per_trial": 300, "trials": timers, "education": resources,
                        "median_frame_ms": median(row["FrameTime"]["median_ms"] for row in timers),
                        "p95_ms": median(row["FrameTime"]["p95_ms"] for row in timers),
                        "p99_ms": median(row["FrameTime"]["p99_ms"] for row in timers)}
        if name.startswith("disabled") and any(item["history_bytes"] for item in resources):
            raise ValueError("Disabled visualization retained active history allocation")
    (folder / "education.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    return result

def educational_runtime(run, defaults):
    """Exercise a genuine alpha.5 snapshot and reset/cleanup through live Production PIE."""
    from tools.boing_qualification_checks import reference_members
    from tools.boing_qualification_editor import owned_pie, remote_python
    from tools.qualify_boing import json_write, project_version

    legacy_name = "docs/examples/Christmas-Ornaments.json"
    bundle = json.loads(reference_members("1.1.0-alpha.5", (legacy_name,))[legacy_name])
    record, = bundle["records"]
    assert bundle["version"] == 5 and not record["links"]
    library = with_advanced_camera(custom_library("solid", 4, defaults))
    library["records"].extend(bundle["records"])
    destination = run.path / "runtime" / "legacy-christmas-alpha6.json"
    with owned_pie(run, "educational-runtime", defaults, preset_library=library):
        response = remote_python(run, "educational-lifecycle", f"""
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
bridge, = [o for o in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if o.get_outer() == w]
assert bridge.apply_scene_preset({record["id"]!r})
assert bridge.get_active_ball_count() == 6
assert bridge.export_working_demonstration({destination.as_posix()!r})
assert bridge.apply_scene_preset('factory:physics-laboratory')
if not bridge.is_playback_paused():
    bridge.toggle_playback()
assert bridge.reset_playback()
for step in range(84):
    assert bridge.step_playback()
assert abs(bridge.get_simulation_seconds() - .7) < 1e-8
assert 0 < bridge.get_visualization_history_samples() <= 3 * 301
assert str(bridge.get_physics_telemetry())
bridge.clear_visualization_history()
assert bridge.get_visualization_history_samples() == 0
assert bridge.get_visualization_contact_count() == 0
assert bridge.reset_playback()
assert bridge.get_simulation_seconds() == 0
assert bridge.apply_scene_preset('factory:demonstration')
assert bridge.get_active_ball_count() == 1
assert bridge.get_visualization_history_samples() == 0
assert bridge.get_visualization_history_bytes() == 0
assert bridge.get_visualization_contact_count() == 0
print('BOING_ALPHA6_LIFECYCLE_PASS')
""")
    if not response["success"] or not destination.exists():
        raise ValueError("Live educational reset, single-step, or migration did not pass")
    migrated = json.loads(destination.read_bytes())["records"][0]["value"]
    original = record["value"]
    for key in ("ball", "material", "ball_set", "room", "surfaces", "lighting", "camera"):
        if migrated[key] != original[key]:
            raise ValueError(f"Version-5 Christmas snapshot changed its legacy {key} values")
    expected_settings = original["settings"].copy()
    if project_version() in {"1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        if "F12" in expected_settings["keys"]:
            raise ValueError("The preserved Christmas fixture unexpectedly uses the screenshot binding")
        expected_settings.update(version=3, keys=[*expected_settings["keys"], "F12"])
        if migrated["display"] != {"width": 0, "height": 0, "mode": 0, "monitor": "", "vsync": -1,
                                    "frame_limit": -1, "render_scale": 0, "aspect": 0}:
            raise ValueError("The legacy Christmas fixture did not retain inherited display settings")
    if migrated["settings"] != expected_settings:
        raise ValueError("The migrated Christmas snapshot changed its legacy settings")
    if migrated["audio_profile"]["sounds"] != ["original"] * 5 or any(
            migrated["visualization"][switch] for switch in SWITCHES):
        raise ValueError("Migrated historical snapshot received new thematic presentation")
    evidence = {"alpha5_snapshot": "PASS", "stable_settings": "PASS", "paused_steps": 84,
                "histories_clear_and_reset": "PASS", "modern_original_disables_allocation": "PASS"}
    json_write(run.path / "runtime" / "education.json", evidence)
    return evidence
