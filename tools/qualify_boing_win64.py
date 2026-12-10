# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise an independently extracted Win64 game over its visible desktop window."""

import argparse
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import subprocess
import sys
import time

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.package_boing_win64 import PROJECT, SHIPPING, runtime_inventory, verify_binary
from tools.package_v020 import MANIFEST
from tools.qualify_boing import digest, json_write, timestamp


def window_for(pid):
    """Find a visible top-level window owned by the exact game child process."""
    user = ctypes.windll.user32
    windows = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(hwnd, _):
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user.IsWindowVisible(hwnd) and user.GetWindowTextLengthW(hwnd):
            windows.append(hwnd)
        return True

    user.EnumWindows(visit, 0)
    return windows[0] if windows else None


def focus(hwnd):
    """Foreground the owned game or stop before sending keyboard input."""
    user = ctypes.windll.user32
    if user.GetForegroundWindow() != hwnd:
        user.keybd_event(0x12, 0, 0, 0)
        user.keybd_event(0x12, 0, 2, 0)
        user.SetForegroundWindow(hwnd)
    if user.GetForegroundWindow() != hwnd:
        foreground = user.GetForegroundWindow()
        foreground_thread = user.GetWindowThreadProcessId(foreground, None)
        window_thread = user.GetWindowThreadProcessId(hwnd, None)
        attached = (foreground_thread and window_thread and foreground_thread != window_thread
                    and user.AttachThreadInput(foreground_thread, window_thread, True))
        try:
            user.BringWindowToTop(hwnd)
            user.SetForegroundWindow(hwnd)
        finally:
            if attached:
                user.AttachThreadInput(foreground_thread, window_thread, False)
    if user.GetForegroundWindow() != hwnd:
        raise RuntimeError("Unable to focus the owned game window")


def key(code):
    """Send an ordinary key press and release so Unreal sees both input edges."""
    user = ctypes.windll.user32
    user.keybd_event(code, 0, 0, 0)
    time.sleep(0.08)
    user.keybd_event(code, 0, 2, 0)


def scene(hwnd, path, expected_size=None):
    """Capture actual game-client pixels and measure the red checkerboard centroid."""
    import numpy as np
    from PIL import ImageGrab

    user = ctypes.windll.user32
    rect = wintypes.RECT()
    point = wintypes.POINT()
    if not user.GetClientRect(hwnd, ctypes.byref(rect)) or not user.ClientToScreen(hwnd, ctypes.byref(point)):
        raise RuntimeError("Unable to locate the game client area")
    if expected_size is not None and [rect.right, rect.bottom] != list(expected_size):
        raise RuntimeError(f"Game client is {rect.right}x{rect.bottom}, expected {expected_size}")
    image = ImageGrab.grab((point.x, point.y, point.x + rect.right, point.y + rect.bottom), all_screens=True).convert("RGB")
    pixels = np.asarray(image, dtype=np.int16)
    r, g, b = pixels.transpose(2, 0, 1)
    y, x = np.nonzero((r > 110) & (r > g * 1.9) & (r > b * 1.9))
    if len(x) < 200 or x.max() - x.min() > rect.right // 3 or y.max() - y.min() > rect.bottom // 2:
        raise RuntimeError("No recognizable red checkerboard ball in the game window")
    image.save(path, compress_level=2)
    return {"size": list(image.size), "ball_xy": [round(float(x.mean()), 2), round(float(y.mean()), 2)],
            "red_pixels": len(x), "image": path.name}


def require_motion(first, second, *, paused=False):
    """Require a stable paused centroid or a resolved displacement during play."""
    distance = sum((a - b) ** 2 for a, b in zip(first["ball_xy"], second["ball_xy"])) ** 0.5
    if (paused and distance > 2) or (not paused and distance < 8):
        raise RuntimeError(f"Unexpected checkerboard displacement: {distance:.2f} pixels")
    return round(distance, 2)


def play(root, output, configuration, width, height, seconds=0, record=False, *, extra=(), audio=False):
    """Launch the cooked game with no map override and retain actual session observations."""
    user = ctypes.windll.user32
    user.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
    name = SHIPPING if configuration == "Shipping" else f"{PROJECT}/Binaries/Win64/{PROJECT}.exe"
    executable = root / name
    mode = "-fullscreen" if height == 2160 else "-windowed"
    opts = [str(executable), mode, "-ForceRes", f"-ResX={width}", f"-ResY={height}",
            f"-ABSLOG={output / 'unreal.log'}", *extra]
    if height == 1080:
        opts.extend(("-WinX=100", "-WinY=100"))
    proc = subprocess.Popen(opts, cwd=root)
    start = time.monotonic()
    begin_utc = timestamp()
    window = None
    try:
        while time.monotonic() - start < 70 and proc.poll() is None:
            window = window_for(proc.pid)
            if window is not None:
                break
            time.sleep(0.5)
        if window is None:
            raise RuntimeError(f"Game did not create a visible window. Exit code {proc.poll()}")
        problem = "gameplay was not visible"
        for attempt in range(28):
            if proc.poll() is not None:
                raise RuntimeError(f"Game closed at startup with code {proc.returncode}")
            try:
                window = window_for(proc.pid) or window
                focus(window)
                first = scene(window, output / "gameplay.png", (width, height))
                break
            except RuntimeError as error:
                problem = str(error)
                time.sleep(0.75)
        else:
            raise RuntimeError(f"The Boing scene did not appear after startup: {problem}")
        time.sleep(0.4)
        moved = scene(window, output / "moving.png")
        changes = {"animation_pixels": require_motion(first, moved)}
        if audio:
            from tools.record_boing_loopback import capture

            changes["loopback"] = capture(output, window)
        if seconds:
            running = time.monotonic()
            samples = []
            while time.monotonic() - running < seconds:
                time.sleep(max(0, min(30, seconds - (time.monotonic() - running))))
                if proc.poll() is not None or window_for(proc.pid) != window:
                    raise RuntimeError("Game unexpectedly exited or changed its window during soak")
                if len(samples) % 5 == 0:
                    samples.append(scene(window, output / f"soak-{len(samples):03}.png"))
                else:
                    samples.append({"elapsed_seconds": round(time.monotonic() - running, 2)})
            changes.update(wall_seconds=round(time.monotonic() - running, 2), soak_samples=samples)
        if record:
            focus(window)
            key(0x70)  # F1
            time.sleep(0.45)
            scene(window, output / "controls.png")
            key(0x1B)  # Escape
            time.sleep(0.3)
            key(0x20)  # Space
            time.sleep(0.35)
            paused = scene(window, output / "paused.png")
            time.sleep(0.6)
            paused_again = scene(window, output / "paused-stable.png")
            changes["pause_drift_pixels"] = require_motion(paused, paused_again, paused=True)
            key(0x71)  # F2
            time.sleep(0.3)
            scene(window, output / "diagnostics.png")
            key(0x52)  # R
            time.sleep(0.35)
            reset = scene(window, output / "reset.png")
            changes["reset_displacement_pixels"] = require_motion(paused, reset)
        user.PostMessageW(window, 0x0010, 0, 0)  # WM_CLOSE, the standard window close path
        if proc.wait(timeout=20) != 0:
            raise RuntimeError(f"Game shutdown returned {proc.returncode}")
        return {"configuration": configuration, "begin_utc": begin_utc, "gameplay": first, "checks": changes,
                "executable_sha256": digest(executable), "shutdown_code": proc.returncode}
    finally:
        if proc.poll() is None:
            if window:
                user.PostMessageW(window, 0x0010, 0, 0)
            try:
                proc.wait(timeout=15)
            except subprocess.TimeoutExpired:
                proc.terminate()
                proc.wait(timeout=15)


def main():
    """Run a focused desktop check and retain both success and failure evidence."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--configuration", choices=("Development", "Shipping"), default="Shipping")
    parser.add_argument("--resolution", choices=("1080p", "2160p"), default="1080p")
    parser.add_argument("--controls", action="store_true")
    parser.add_argument("--audio", action="store_true")
    parser.add_argument("--seconds", type=int, default=0)
    args = parser.parse_args()
    root, output = args.directory.resolve(), args.output.resolve()
    output.mkdir(parents=True)
    report = {"status": "FAIL"}
    preferences = Path(os.environ["LOCALAPPDATA"]) / PROJECT / "Saved/Config/BoingDemo.json"
    original_preferences = preferences.read_bytes() if args.controls and preferences.is_file() else None
    try:
        if args.seconds < 0:
            raise ValueError("Soak duration must be nonnegative")
        if args.configuration == "Shipping":
            verify_binary(root)
            files = runtime_inventory(json.loads((root / MANIFEST).read_text(encoding="utf-8")))
            if any(digest(root / path) != sha for path, sha in files.items()):
                raise ValueError("Extracted files do not match the verified Shipping manifest")
            report["runtime_files"] = files
        width, height = (3840, 2160) if args.resolution == "2160p" else (1920, 1080)
        report.update(play(root, output, args.configuration, width, height, args.seconds, args.controls, audio=args.audio))
        report["status"] = "PASS"
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        if args.controls:
            if original_preferences is None:
                preferences.unlink(missing_ok=True)
            else:
                preferences.write_bytes(original_preferences)
        json_write(output / "result.json", report)


if __name__ == "__main__":
    main()
