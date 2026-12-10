# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Run repeatable in-process timing trials on the Boing viewport only."""
import ctypes
from ctypes import wintypes
import json
from pathlib import Path
import runpy
import time
import traceback
import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
work = Path(globals().get("BOING_QUALIFICATION_DIR", project / "Saved/v070"))
request = json.loads((work / "bench-request.json").read_text(encoding="utf-8-sig"))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
assert world.get_name() == "L_Boing"
pc = unreal.GameplayStatics.get_player_controller(world, 0)
bridge, = [obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world]
ball, = [actor for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
         if actor.get_actor_label() == "BoingBall"]
hwnd = runpy.run_path(str(project / "tools/boing_render_sequence.py"))["find_preview"]()
user = ctypes.windll.user32
system = unreal.SystemLibrary
cvars = ("t.MaxFPS", "r.VSync", "r.VSyncEditor", "r.ScreenPercentage", "r.DynamicRes.OperationMode",
         "r.SecondaryScreenPercentage.GameViewport", "r.AntiAliasingMethod", "r.Shadow.Virtual.Enable",
         "r.Lumen.HardwareRayTracing", "r.RayTracing.Shadows", "r.Lumen.DiffuseIndirect.Allow",
         "r.Lumen.Reflections.Allow", "r.ReflectionMethod", "r.TSR.History.ScreenPercentage", "r.GPUCsvStatsEnabled",
         "r.Shadow.Virtual.SMRT.RayCountLocal", "r.Shadow.Virtual.SMRT.SamplesPerRayLocal")
original = {name: system.get_console_variable_float_value(name) for name in cvars}
due = 0
phase = 0
trials = iter(request["trials"])
trial = None
attempts = 0
started = None
results = []
folder = work / request["label"]
folder.mkdir()
csvroot = project / "Saved/Profiling/CSV"
post_volume = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PostProcessVolume)[0]
profile_fields = ("lumen_final_gather_quality", "lumen_reflection_quality",
                  "override_lumen_final_gather_quality", "override_lumen_reflection_quality")
initial_post = {key: post_volume.get_editor_property("settings").get_editor_property(key) for key in profile_fields}
profiles = {"Low": (0.5, 0.5), "Medium": (1.0, 0.75), "High": (2.0, 1.0), "Ultra": (4.0, 2.0)}
diagnostic_cvars = ("r.Lumen.DiffuseIndirect.Allow", "r.Lumen.Reflections.Allow",
                    "r.TSR.History.ScreenPercentage", "r.Shadow.Virtual.SMRT.RayCountLocal", "r.Lumen.HardwareRayTracing")
applied_ui = "hidden"
audio_muted = False


def cmd(value):
    """Execute a renderer or profiling command on the active PIE viewport."""
    system.execute_console_command(world, value, pc)


def read_values():
    """Record runtime configuration including the live camera and scene volume."""
    post = post_volume.get_editor_property("settings")
    view = pc.get_view_target()
    p = view.get_actor_location()
    rotation = view.get_actor_rotation()
    ball_position = ball.get_actor_location()
    ball_quaternion = ball.get_actor_transform().rotation
    config = project / "Saved/Config"
    library = config / "BoingPresets.json"
    preferences = (json.loads(library.read_text(encoding="utf-8-sig"))["working"]["settings"] if library.exists()
                   else json.loads((config / "BoingDemo.json").read_text(encoding="utf-8-sig")))
    education = {}
    if hasattr(bridge, "get_visualization_history_bytes"):
        education = {"samples": bridge.get_visualization_history_samples(),
                     "history_bytes": bridge.get_visualization_history_bytes(),
                     "contacts": bridge.get_visualization_contact_count()}
    return {
        "education": education,
        "console": {name: system.get_console_variable_float_value(name) for name in cvars},
        "post": {key: post.get_editor_property(key) for key in (
            "lumen_final_gather_quality", "lumen_scene_lighting_quality",
            "lumen_reflection_quality", "auto_exposure_min_brightness", "auto_exposure_max_brightness")},
        "camera": [p.x, p.y, p.z],
        "camera_rotation_deg": [rotation.roll, rotation.pitch, rotation.yaw],
        "ball_center_cm": [ball_position.x, ball_position.y, ball_position.z],
        "ball_quaternion": [ball_quaternion.x, ball_quaternion.y, ball_quaternion.z, ball_quaternion.w],
        "size": list(pc.get_viewport_size()),
        "preferences": preferences,
        "panel": pc.get_editor_property("show_mouse_cursor"),
    }


def resize(actual, expected):
    """Resize only the floating preview and allow the render target to settle."""
    rect = wintypes.RECT()
    assert user.GetWindowRect(hwnd, ctypes.byref(rect))
    assert user.SetWindowPos(hwnd, 0, 0, 0, rect.right - rect.left + expected[0] - actual[0],
                             rect.bottom - rect.top + expected[1] - actual[1], 0x0004 | 0x0010)


def reset_pause(pause):
    """Restore the documented initial pose and the requested fixed or moving state."""
    if bridge.is_playback_paused() != pause:
        bridge.toggle_playback()
    assert bridge.reset_playback()


def foreground_key(key):
    """Focus the preview and send one native input event through the production controls."""
    user.keybd_event(0x12, 0, 0, 0)
    user.keybd_event(0x12, 0, 2, 0)
    user.SetForegroundWindow(hwnd)
    assert user.GetForegroundWindow() == hwnd, "Preview window did not accept focus"
    rect = wintypes.RECT()
    assert user.GetClientRect(hwnd, ctypes.byref(rect))
    if not pc.get_editor_property("show_mouse_cursor"):
        point = wintypes.POINT(rect.right * 2 // 3, rect.bottom // 3)
        assert user.ClientToScreen(hwnd, ctypes.byref(point))
        user.SetCursorPos(point.x, point.y)
        user.mouse_event(2, 0, 0, 0, 0)
        user.mouse_event(4, 0, 0, 0, 0)
    user.keybd_event(key, 0, 0, 0)
    user.keybd_event(key, 0, 2, 0)


def scroll_to_audio_section(audio):
    """Move the native scroll box to either end without changing viewport DPI."""
    point = wintypes.POINT(140, 465)
    assert user.ClientToScreen(hwnd, ctypes.byref(point))
    user.SetCursorPos(point.x, point.y)
    user.mouse_event(0x800, 0, 0, -3600 if audio else 3600, 0)


def set_interface(ui, mute):
    """Exercise the real panel, diagnostics and mute bindings only at trial boundaries."""
    global applied_ui, audio_muted
    shown = {"controls", "audio"}
    if (ui in shown) != (applied_ui in shown):
        foreground_key(0x70)
    if (ui == "diagnostics") != (applied_ui == "diagnostics"):
        foreground_key(0x71)
    if ui in shown:
        scroll_to_audio_section(ui == "audio")
    if mute != audio_muted:
        foreground_key(0x73)
    applied_ui, audio_muted = ui, mute


def apply_preset(label):
    """Exercise v0.6.0's exact gather/reflection mappings without saving preferences."""
    settings = post_volume.get_editor_property("settings")
    values = tuple(initial_post.values()) if label == "Ultra" else (*profiles[label], True, True)
    for name, value in zip(profile_fields, values):
        settings.set_editor_property(name, value)
    post_volume.set_editor_property("settings", settings)


def finish(success):
    """Restore the original runtime settings and save the observed trials."""
    unreal.unregister_slate_post_tick_callback(callback)
    for name, value in original.items():
        if system.get_console_variable_float_value(name) != value:
            cmd(f"{name} {value}")
    apply_preset("Ultra")
    set_interface("hidden", False)
    reset_pause(False)
    if success:
        (folder / "complete.json").write_text(json.dumps({"trials": len(results)}) + "\n", encoding="utf-8")


def tick(_dt):
    """Wait for exact resolution, collect one independent CSV, and move to the next trial."""
    global due, trial, phase, attempts, started, before, evidence, started_frame, capture_end_frame
    try:
        now = time.monotonic()
        if now < due:
            return
        if trial is None:
            trial = next(trials, None)
            if trial is None:
                finish(True)
                return
            phase, attempts = 0, 0
            cmd(f"t.MaxFPS {trial['cap']}")
            cmd("r.VSync 0")
            cmd("r.VSyncEditor 0")
            cmd("r.ScreenPercentage 100")
            cmd("r.SecondaryScreenPercentage.GameViewport 100")
            cmd("r.DynamicRes.OperationMode 0")
            cmd("r.GPUCsvStatsEnabled 1")
            overrides = trial.get("diagnostic_overrides", {})
            if overrides.keys() - set(diagnostic_cvars):
                raise ValueError("Only listed renderer isolation controls may be overridden")
            for name in diagnostic_cvars:
                value = overrides.get(name, original[name])
                assert isinstance(value, (float, int))
                if value != system.get_console_variable_float_value(name):
                    cmd(f"{name} {value}")
            if trial.get("scene"):
                assert bridge.apply_scene_preset(trial["scene"]), trial["scene"]
            if trial.get("camera"):
                assert bridge.apply_scene_preset(trial["camera"]), trial["camera"]
            for component in trial.get("components", ()):
                assert bridge.apply_scene_preset(component), component
            reset_pause(True)
            if trial.get("preset"):
                apply_preset(trial["preset"])
            set_interface(trial.get("ui", "hidden"), trial.get("mute", False))
        expected, actual = tuple(trial["size"]), tuple(pc.get_viewport_size())
        if actual != expected:
            if phase or attempts >= 5:
                raise RuntimeError(f"Viewport expected {expected}, observed {actual}")
            resize(actual, expected)
            attempts += 1
            due = now + 0.6
            return
        if phase == 0:
            started_frame = system.get_frame_count()
            phase = 1
            return
        if phase == 1:
            if system.get_frame_count() - started_frame < 150:
                return
            if trial.get("moving"):
                reset_pause(False)
            phase = 2
            due = now if trial.get("moving") else now + 0.5
            return
        if phase == 2:
            if trial.get("moving") and bridge.get_simulation_seconds() < trial.get("minimum_sim_seconds", 0.5):
                return
            evidence = {**trial, "state": read_values(), "start_sim_s": bridge.get_simulation_seconds()}
            if trial.get("expected_balls"):
                evidence["active_balls"] = bridge.get_active_ball_count()
                assert evidence["active_balls"] == trial["expected_balls"], trial["name"]
                assert not unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn), "Unexpected pawn"
            assert evidence["state"]["console"]["t.MaxFPS"] == trial["cap"]
            assert evidence["state"]["panel"] == (trial.get("ui") in {"controls", "audio"}), "Panel state mismatch"
            assert evidence["state"]["preferences"]["diagnostics"] == trial.get("factory_diagnostics", trial.get("ui") == "diagnostics"), "Overlay state mismatch"
            assert evidence["state"]["preferences"]["audio"]["muted"] == trial.get("mute", False), "Mute state mismatch"
            if "quality_probe" in trial:
                assert evidence["state"]["preferences"]["quality"] == trial["quality_probe"]
                assert evidence["state"]["console"]["r.ScreenPercentage"] == 100
                post = post_volume.get_editor_property("settings")
                quality_fields = ("lumen_scene_detail", "lumen_max_roughness_to_trace_reflections",
                                  "override_lumen_scene_detail", "override_lumen_max_roughness_to_trace_reflections",
                                  "override_reflection_method")
                evidence["quality_profile"] = {key: post.get_editor_property(key) for key in quality_fields}
                evidence["quality_profile"]["reflection_method"] = str(post.get_editor_property("reflection_method"))
            for name, value in trial.get("diagnostic_overrides", {}).items():
                assert evidence["state"]["console"][name] == value, name
            if "preset" in trial:
                gather, reflections = profiles[trial["preset"]]
                observed = evidence["state"]["post"]
                assert (observed["lumen_final_gather_quality"], observed["lumen_reflection_quality"]) == (
                    gather, reflections), f"{trial['preset']} yielded {observed}"
            if trial.get("screenshot") and not trial.get("screenshot_written"):
                label = trial["screenshot"]
                cmd(f'Shot showui filename="{(folder / (label + ".png")).as_posix()}" -nosuffix')
                trial["screenshot_written"] = True
                started_frame = system.get_frame_count()
                phase = 4
                return
            before = set(csvroot.glob("*.csv"))
            count = trial.get("frames", 300)
            started = now
            # The profiler starts at a frame boundary. Keep filesystem discovery outside
            # the sample even when this workstation retains many previous CSV captures.
            capture_end_frame = system.get_frame_count() + count + 3
            cmd(f"csvprofile frames={count}")
            phase = 3
            return
        if phase == 4:
            if system.get_frame_count() - started_frame >= 30:
                phase = 2
            return
        if now - started > 40:
            raise TimeoutError("CSV profile did not finish")
        if system.get_frame_count() < capture_end_frame:
            return
        paths = set(csvroot.glob("*.csv")) - before
        if not paths:
            return
        path, = paths
        try:
            data = path.read_bytes()
        except PermissionError:
            return
        if len(data) < 5000 or b"[HasHeaderRowAtEnd]," not in data[-3000:]:
            return
        name = trial["name"]
        (folder / f"{name}.csv").write_bytes(data)
        evidence.update(seconds=now - started, end_sim_s=bridge.get_simulation_seconds(), csv=path.name)
        results.append(evidence)
        (folder / "trials.json").write_text(json.dumps(results, indent=2) + "\n")
        trial = None
        phase = 0
    except Exception as error:
        (folder / "error.txt").write_text(f"{trial!r}\n{traceback.format_exc()}")
        finish(False)
        unreal.log_error(str(error))


initial = read_values()
initial_preferences = initial["preferences"]
assert not (initial["panel"] or initial_preferences["diagnostics"] or initial_preferences["audio"]["muted"])
(folder / "initial.json").write_text(json.dumps(initial, indent=2) + "\n")
callback = unreal.register_slate_post_tick_callback(tick)
