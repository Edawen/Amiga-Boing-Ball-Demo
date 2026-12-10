# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Capture comparison images and CSV timings from a paused floating Boing PIE viewport.

Run through Unreal Remote CLI after opening a floating PIE window and applying
the comparison pose. Only the preview window is resized. Both viewport size
and timing evidence are recorded separately from screenshot dimensions.
"""
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import time

import unreal

WIDTH, HEIGHT = 1920, 1080
LABEL = "baseline"
directory = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "v040"
request = json.loads((directory / "capture-request.json").read_text(encoding="utf-8-sig"))
WIDTH, HEIGHT = tuple(request["size"])
LABEL = request["label"]
assert tuple(request["size"]) in {(1920, 1080), (3840, 2160)}
assert LABEL.replace("-", "").isalnum()

preview_world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
assert preview_world and preview_world.get_name() == "L_Boing"
gameplay = unreal.GameplayStatics
expected_pause = request.get("paused", True)
assert gameplay.is_game_paused(preview_world) == expected_pause, "PIE pause state differs from the requested test"
controller = gameplay.get_player_controller(preview_world, 0)
system = unreal.SystemLibrary
user32 = ctypes.windll.user32
window_api = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
window_matches = []

@window_api
def visit_window(hwnd, _parameter):
    """Find only this process's floating Unreal preview window."""
    pid = wintypes.DWORD()
    user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
    title = ctypes.create_unicode_buffer(512)
    user32.GetWindowTextW(hwnd, title, len(title))
    if pid.value == os.getpid() and title.value.startswith("Demo_Amiga_Boing Preview ["):
        window_matches.append(hwnd)
    return True

def run(command):
    """Execute a documented Unreal console command on the PIE controller."""
    system.execute_console_command(preview_world, command, controller)

def resize_preview(hwnd, measured):
    """Adjust the window by the difference between desired and actual render size."""
    outer = wintypes.RECT()
    assert user32.GetWindowRect(hwnd, ctypes.byref(outer)), "GetWindowRect failed"
    width = outer.right - outer.left + WIDTH - measured[0]
    height = outer.bottom - outer.top + HEIGHT - measured[1]
    assert user32.SetWindowPos(hwnd, 0, 0, 0, width, height, 0x0004 | 0x0010), "SetWindowPos failed"

def record():
    """Persist renderer resolution, settling duration, and capture paths."""
    (directory / f"{LABEL}-{WIDTH}x{HEIGHT}-run.json").write_text(
        json.dumps(evidence, indent=2) + "\n", encoding="utf-8"
    )

def tick(_delta_time):
    """Wait for viewport updates and collect separated rendering observations."""
    global next_action, remaining, resized, start_csv, first_stable
    try:
        current = time.monotonic()
        if current < next_action:
            return
        size = tuple(controller.get_viewport_size())
        if size != (WIDTH, HEIGHT):
            if resized >= 5:
                raise RuntimeError(f"Expected exact viewport {WIDTH}x{HEIGHT}, saw {size}")
            resize_preview(window_matches[0], size)
            resized += 1
            next_action = current + 1
            first_stable = None
            return
        if first_stable is None:
            first_stable = current
            next_action = first_stable + 8
            return
        if remaining > 0:
            index = request.get("frames", 4) - remaining + 1
            image = directory / f"{LABEL}-{WIDTH}x{HEIGHT}-{index:02}.png"
            run(f'HighResShot {WIDTH}x{HEIGHT} filename="{image.as_posix()}"')
            evidence["paths"].append(image.name)
            remaining -= 1
            next_action = current + 1.5
            return
        if not start_csv:
            evidence["viewport"] = list(size)
            evidence["settle_seconds"] = 8
            evidence["internal_screen_percentage"] = system.get_console_variable_float_value("r.ScreenPercentage")
            if request.get("csv", True):
                run("r.GPUCsvStatsEnabled 1")
                run("csvprofile frames=300")
                evidence["csv_frames"] = 300
            record()
            start_csv = True
            unreal.unregister_slate_post_tick_callback(callback)
    except Exception as error:
        evidence["error"] = str(error)
        record()
        unreal.unregister_slate_post_tick_callback(callback)
        unreal.log_error(str(error))

user32.EnumWindows(visit_window, 0)
assert len(window_matches) == 1, f"Expected one floating Boing PIE window, found {window_matches}"
remaining = request.get("frames", 4)
resized = 0
first_stable = None
next_action = time.monotonic()
start_csv = False
evidence = {"label": LABEL, "target": [WIDTH, HEIGHT], "paused": expected_pause, "paths": []}
run("r.ScreenPercentage 100")
callback = unreal.register_slate_post_tick_callback(tick)
print(f"Started {LABEL} for {WIDTH}x{HEIGHT}")

