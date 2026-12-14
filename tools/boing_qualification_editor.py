# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Run guarded Unreal probes, matched captures and live gameplay evidence."""

from contextlib import contextmanager, nullcontext
from pathlib import Path
from statistics import median
from urllib.error import URLError
from urllib.request import Request, urlopen
import csv
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import time

from tools import boing_qualification_checks as refs
from tools import boing_qualification_soak as soak_checks
from tools.measure_boing_performance import summarize
from tools.qualify_boing import Blocked, ROOT, digest, json_write, project_version


PROJECT = "/Game/Boing/Maps/L_Boing"
PREFERENCES = ROOT / "Saved/Config/BoingDemo.json"
LIBRARY = PREFERENCES.with_name("BoingPresets.json")
LIBRARY_BACKUP = LIBRARY.with_suffix(".json.bak")
LOG = ROOT / "Saved/Logs/Demo_Amiga_Boing.log"
APP = "EditorToolset.EditorAppToolset"
AUTOMATION_NAMES = ("AudioSettings", "Preferences", "PresentationPolicy")


def wait_for(probe, seconds, reason):
    """Poll a bounded lifecycle condition using a monotonic deadline."""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if result := probe():
            return result
        time.sleep(0.35)
    raise TimeoutError(reason)


def remote(run, label, *options, limit=None):
    """Run the project-scoped CLI and require a successful structured report."""
    cli = run.args.remote_cli.resolve()
    if not cli.is_file():
        raise Blocked(f"Unreal Remote CLI unavailable: {cli}")
    report = run.path / f"{label}.json"
    run.command(label, [sys.executable, cli, "--project-root", ROOT, "--report", report, *options],
                timeout=limit)
    result = json.loads(report.read_text(encoding="utf-8-sig"))
    if result.get("success") is not True:
        raise RuntimeError(f"Unreal Remote CLI failed: {label}")
    return result["result"]


def remote_python(run, label, source):
    """Run an explicit scoped editor inspection or probe through the existing CLI."""
    result = remote(run, label, "--allow-write", "--exec", f"exec({source!r})")
    if result.get("success") is not True:
        raise RuntimeError(f"Editor Python failed: {label}")
    return result


def engine_executable(run):
    """Resolve the verified build environment or an explicit editor executable."""
    if run.args.engine:
        executable = run.args.engine.resolve()
    else:
        info = remote(run, "engine-discovery", "--build-info")
        executable = Path(info["engine"]) / "Binaries/Win64/UnrealEditor.exe"
    if not executable.is_file():
        raise Blocked(f"Unreal executable unavailable: {executable}")
    return executable


def build(run):
    """Invoke the installed Unreal build tool on the designated Win64 target."""
    info = remote(run, "build-environment", "--build-info")
    if not info.get("can_execute"):
        raise Blocked(f"Unreal build prerequisites: {info.get('blockers')}")
    if editor_pids(run, "build-processes"):
        raise Blocked("The Unreal Remote CLI requires all UnrealEditor processes closed for compilation")
    result = remote(run, "build", "--build", "--allow-write", "--build-target", "Demo_Amiga_BoingEditor",
                    "--build-configuration", "Development", "--build-timeout", str(max(60, run.timeout)),
                    limit=max(65, run.timeout + 5))
    transcript = Path(result["log"])
    if not result.get("build_succeeded") or not transcript.is_file():
        raise RuntimeError("Missing successful UBT build transcript")
    shutil.copyfile(transcript, run.path / "build-ubt.txt")
    return {"target": "Demo_Amiga_BoingEditor", "engine": result["engine"]}


def strict(run):
    """Require all original strict editor checks and a current viewport screenshot."""
    if not editor_pids(run, "editor-processes"):
        if not run.args.start_editor:
            raise Blocked("Start the Boing editor or pass --start-editor")
        launch_editor(run)
    result = remote(run, "strict", "--qualify", "--qualification-screenshot", "--strict-qualification",
                    "--width", "1920", "--height", "1080")
    if not result.get("qualified") or result.get("counts") != {"pass": 6, "fail": 0, "skip": 0}:
        raise ValueError("Strict Unreal Remote CLI qualification was incomplete")
    checks = {check["name"]: check["detail"] for check in result["checks"]}
    if checks["active_level"]["level"] != PROJECT or checks["active_level"]["dirty_packages"]:
        raise Blocked("The intended Boing level must be loaded and saved")
    shutil.copyfile(checks["editor_screenshot"]["path"], run.path / "editor.png")
    return {"level": PROJECT, "checks": 6, "engine": checks["editor_connection"]["output"]}


def editor_pids(run, label):
    """Check for existing UE processes without making any changes to them."""
    transcript = run.command(label, ["powershell", "-NoProfile", "-Command",
        "Get-Process UnrealEditor -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id; exit 0"])
    return [int(line) for line in transcript.read_text(encoding="utf-8-sig").splitlines() if line.strip().isdigit()]


def launch_editor(run):
    """Launch a clean owned editor and register guarded cleanup before discovery."""
    executable = engine_executable(run)
    argv = [str(executable), str(ROOT / "Demo_Amiga_Boing.uproject")]
    output = run.path / "managed-editor-launch.json"
    process = subprocess.Popen(argv, cwd=ROOT)
    json_write(output, {"argv": argv, "pid": process.pid})

    cleanup_attempt = 0

    def cleanup():
        """Close only our clean editor through Unreal's Slate main-frame command."""
        nonlocal cleanup_attempt
        if process.poll() is not None:
            return
        cleanup_attempt += 1
        label = "managed-cleanup" if cleanup_attempt == 1 else f"managed-cleanup-{cleanup_attempt}"
        owner = verify_editor_owner(run, label)
        if owner != process.pid or remote(run, label + "-pie", "--play-status")["active"]:
            raise Blocked(f"Owned editor PID {process.pid} remains open for safe recovery")
        # Execute after the remote reply. Verify identity, dirty packages and PIE again
        # at the point of close, since the user may have interacted since discovery.
        remote_python(run, label + "-slate-close", f"""
import os, unreal
assert os.getpid() == {process.pid}
worlds = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
def is_clean():
    return (not worlds.get_game_world()
            and not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
            and not unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages())
assert is_clean()
def close_editor_on_next_tick(delta):
    unreal.unregister_slate_post_tick_callback(close_handle)
    if is_clean():
        unreal.SystemLibrary.execute_console_command(worlds.get_editor_world(), 'CLOSE_SLATE_MAINFRAME')
close_handle = unreal.register_slate_post_tick_callback(close_editor_on_next_tick)
""")
        process.wait(timeout=30)

    run.cleanup.append(cleanup)
    run.managed_editor = cleanup
    deadline = time.monotonic() + run.timeout
    attempt = 0
    while process.poll() is None and time.monotonic() < deadline:
        attempt += 1
        try:
            if verify_editor_owner(run, f"managed-ready-{attempt}") == process.pid:
                return
        except (Blocked, RuntimeError):
            time.sleep(1)
    raise Blocked("The managed editor did not become available")


class LocalMcp:
    """Use Unreal's loopback toolset for the floating PIE mode the CLI lacks."""

    def __init__(self, timeout):
        self.timeout = timeout
        self.sequence = 0
        self.headers = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream"}
        reply = self.send("initialize", {"protocolVersion": "2025-03-26", "capabilities": {},
                          "clientInfo": {"name": "Boing qualification", "version": "0.8.0"}})
        self.headers["MCP-Protocol-Version"] = reply["protocolVersion"]
        self.send("notifications/initialized", {}, notification=True)

    def send(self, method, parameters, notification=False):
        """Send one bounded JSON-RPC request to the editor service."""
        self.sequence += 1
        request = {"jsonrpc": "2.0", "method": method, "params": parameters}
        if not notification:
            request["id"] = self.sequence
        try:
            with urlopen(Request("http://127.0.0.1:8000/mcp", json.dumps(request).encode(), self.headers),
                         timeout=self.timeout) as response:
                if response.headers.get("Mcp-Session-Id"):
                    self.headers["Mcp-Session-Id"] = response.headers["Mcp-Session-Id"]
                raw = response.read()
        except URLError as error:
            raise Blocked(f"Native Unreal MCP is unavailable: {error.reason}") from error
        if not raw:
            return {}
        if raw.startswith(b"event:"):
            messages = [json.loads(line[6:]) for line in raw.splitlines() if line.startswith(b"data: ")]
            reply = next(message for message in messages if message.get("id") == self.sequence)
        else:
            reply = json.loads(raw)
        if "error" in reply:
            raise RuntimeError(f"Native Unreal MCP request failed: {reply['error']}")
        return reply.get("result", {})

    def app(self, tool, **arguments):
        """Call an explicit native editor tool and extract the typed response."""
        result = self.send("tools/call", {"name": "call_tool",
                           "arguments": {"toolset_name": APP, "tool_name": tool, "arguments": arguments}})
        items = result.get("content", [])
        if result.get("isError") or not items:
            raise RuntimeError(f"Native editor tool {tool} failed: {items}")
        return json.loads(items[0]["text"])["returnValue"]

    def close(self):
        """Release this client's MCP session without affecting any other session."""
        if "Mcp-Session-Id" in self.headers:
            try:
                with urlopen(Request("http://127.0.0.1:8000/mcp", headers=self.headers, method="DELETE"),
                             timeout=2):
                    pass
            except URLError:
                pass


def unchanged_defaults():
    """Read the exact accepted default preferences from published benchmark metadata."""
    name = "docs/evidence/performance/final-fixed/initial.json"
    return json.loads(refs.reference_members("0.7.0", [name])[name])["preferences"]


def verify_editor_owner(run, label):
    """Match the PID resolved by the project CLI to the native loopback listener."""
    marker = "BOING_QUALIFY_EDITOR:"
    result = remote_python(run, label + "-editor-owner",
        f"import os,unreal; print({marker!r}+str(os.getpid()));"
        " assert not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages();"
        " assert not unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()")
    pids = [re.search(r"BOING_QUALIFY_EDITOR:(\d+)", entry.get("output", ""))
            for entry in result["output"] if marker in entry.get("output", "")]
    if len(pids) != 1 or pids[0] is None:
        raise Blocked("Unable to verify the project editor process")
    actual = pids[0][1]
    # The process ID derives from the already-scoped local editor, not user input.
    run.command(label + "-mcp-owner", ["powershell", "-NoProfile", "-Command",
        f"if (!(Get-NetTCPConnection -State Listen -LocalPort 8000 -ErrorAction SilentlyContinue"
        f" | Where-Object OwningProcess -eq {actual})) {{ exit 1 }}"])
    return int(actual)


@contextmanager
def owned_pie(run, label, preferences=None, *, preset_library=None):
    """Start and stop only the PIE session owned by this qualification probe."""
    lock = ROOT / "Saved/Qualification/editor.lock"
    lock.parent.mkdir(parents=True, exist_ok=True)
    try:
        descriptor = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
    except FileExistsError as error:
        raise Blocked(f"Another qualification owns the editor: {lock}") from error
    client = None
    started = False
    backups = {}
    try:
        with os.fdopen(descriptor, "w") as stream:
            stream.write(f"{os.getpid()} {run.path}\n")
        status = remote(run, label + "-pre-pie", "--play-status")
        if status["active"]:
            raise Blocked("The editor already has an active PIE session")
        verify_editor_owner(run, label)
        client = LocalMcp(run.timeout)
        if client.app("IsPIERunning"):
            raise Blocked("The native editor already has an active PIE session")
        if preferences is not None:
            for path, suffix in ((PREFERENCES, ""), (LIBRARY, "-library"), (LIBRARY_BACKUP, "-library-backup")):
                backup = path.read_bytes() if path.exists() else None
                backups[path] = backup
                saved = run.path / (label + suffix + "-preferences-before.json")
                saved.write_bytes(backup if backup is not None else b"null\n")
            PREFERENCES.parent.mkdir(parents=True, exist_ok=True)
            json_write(PREFERENCES, preferences)
            LIBRARY.unlink(missing_ok=True)
            LIBRARY_BACKUP.unlink(missing_ok=True)
            if preset_library is not None:
                json_write(LIBRARY, preset_library)
        started = True
        client.app("StartPIE", options={"bSimulate": False, "playMode": "PlayMode_InEditorFloating",
                                       "warmupSeconds": 0.5})
        yield
    finally:
        try:
            if client and started and client.app("IsPIERunning"):
                client.app("StopPIE")
                wait_for(lambda: not client.app("IsPIERunning"), 10, "Owned PIE did not stop")
        finally:
            if client:
                client.close()
            for path, backup in backups.items():
                if backup is None:
                    path.unlink(missing_ok=True)
                else:
                    path.write_bytes(backup)
            lock.unlink()


def editor_script(run, label, filename, output):
    """Set a run-owned destination and execute a specific project-side editor script."""
    filename = ROOT / "tools" / filename
    source = (f"BOING_QUALIFICATION_DIR = {str(output)!r}\n"
              f"exec(compile(open({str(filename)!r}, encoding='utf-8-sig').read(), {str(filename)!r}, 'exec'))")
    return remote_python(run, label, source)


def automation(run):
    """Run UE's production settings and presentation automation while PIE is stopped."""
    status = remote(run, "automation-pre-pie", "--play-status")
    if status["active"]:
        raise Blocked("Stop PIE before Unreal automation")
    offset = LOG.stat().st_size
    remote_python(run, "automation-request",
        "import unreal; w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); "
        "unreal.SystemLibrary.execute_console_command(w, 'Automation RunTests Boing')")
    expected = set(AUTOMATION_NAMES)
    if project_version() in {"1.1.0-alpha.1", "1.1.0-alpha.2", "1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("PresetLibrary", "PresetReview"))
    if project_version() in {"1.1.0-alpha.2", "1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("BallDefinition", "BallLibrary"))
    if project_version() in {"1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("BallSets", "BallSetPortable"))
    if project_version() in {"1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("RoomLibrary", "RuntimeRoomGeometry", "RuntimeRoomFrustum",
                         "RoomDefinition", "MaterialPattern", "LightingDefinition"))

    if project_version() in {"1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("ProfileData", "Envelope", "FollowAndGestures", "FactoryDemonstrations", "ChristmasBundle"))

    if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("PresentationPresets", "Values", "HistoryAndPrediction"))
        expected.add("Audio.ProfileData")
    if project_version() in {"1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("Benchmark.Statistics", "Benchmark.LifecycleAndReports",
                         "DisplayPlan", "DisplayConfirmation", "DisplayPresets", "DisplayEngineOverrides",
                         "Rendering.QualityProfiles", "ScreenshotOutput", "ScreenshotCoordination"))
    if project_version() in {"1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        expected.update(("Screensaver.ActivationAndDismissal", "Screensaver.PlaylistSchedule",
                         "Screensaver.TemporaryAudioPolicy", "PlaylistPersistence", "PlaylistTransfer"))

    def results():
        """Read only new native automation results from this requested run."""
        with LOG.open("rb") as stream:
            stream.seek(offset)
            text = stream.read().decode("utf-8", errors="replace")
        matches = dict((name, outcome) for outcome, name in re.findall(
            r"Test Completed\. Result=\{(\w+)\}.*Path=\{Boing\.(?:Controls\.|Scene\.|Camera\.|Visualization\.)?(\w+(?:\.\w+)?)\}", text))
        return matches if expected <= matches.keys() else None

    observed = wait_for(results, run.timeout, "Unreal automation did not produce all expected results")
    json_write(run.path / "automation.json", observed)
    if any(observed[name] != "Success" for name in expected):
        raise ValueError(f"Unreal automation did not pass: {observed}")
    return observed


def _async_result(folder, name, seconds):
    """Wait for asynchronous Unreal callbacks and preserve their first error."""
    def collect():
        """Read an error marker or the requested complete evidence document."""
        error = folder / "error.txt"
        if error.is_file():
            raise RuntimeError(error.read_text(encoding="utf-8", errors="replace"))
        output = folder / name
        if output.is_file():
            try:
                return json.loads(output.read_text(encoding="utf-8"))
            except json.JSONDecodeError:
                pass
        return None

    return wait_for(collect, seconds, f"Missing editor callback evidence: {name}")


def runtime(run):
    """Verify live input, settings reload, view fit and exact fixed-step reset."""
    output = run.path / "runtime"
    output.mkdir()
    defaults = unchanged_defaults()
    legacy = {**defaults, "version": 1, "keys": defaults["keys"][:5]}
    del legacy["audio"]
    with owned_pie(run, "runtime-controls", legacy):
        editor_script(run, "runtime-controls-script", "boing_qualification_runtime.py", output)
        report = _async_result(output, "result.json", 45)
        library = json.loads(LIBRARY.read_text(encoding="utf-8-sig")) if LIBRARY.exists() else None
        modified = library["working"]["settings"] if library else json.loads(PREFERENCES.read_text(encoding="utf-8-sig"))
        alpha7 = project_version() in {"1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}
        expected_settings_version = 3 if alpha7 else 2
        if modified["version"] != expected_settings_version or not modified["audio"]["muted"]:
            raise ValueError("Legacy settings did not migrate or persist the mute action")
        if alpha7 and modified["keys"] != [*defaults["keys"][:5], "F4", "F12"]:
            raise ValueError("Legacy bindings did not retain mute and gain the default screenshot action")
        if project_version() in {"1.1.0-alpha.1", "1.1.0-alpha.2", "1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"} and not library:
            raise ValueError("Preset library migration was not observed")
    with owned_pie(run, "runtime-restart", legacy if library else modified, preset_library=library):
        result = remote_python(run, "runtime-restart-policy",
            "import unreal; w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(); "
            "o,=[x for x in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if x.get_outer()==w]; "
            "assert not o.test_audio(); assert o.get_simulation_seconds()>0")
    report.update(legacy_migrated=True, mute_persisted=bool(result["success"]), defaults_restored=True)
    report["playback_rates"] = playback_rates(run, output, defaults)
    if project_version() in {"1.1.0-alpha.2", "1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        report["ball_materials"] = alpha2_material_trials(run, defaults)
    if project_version() in {"1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        report["ball_sets"] = alpha3_set_trials(run, defaults)
    if project_version() in {"1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        report["custom_rooms"] = alpha4_scene_trials(run, defaults)
    if project_version() in {"1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        report["advanced_demonstrations"] = alpha5_runtime(run, output, defaults)
    if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha6_trials import educational_runtime
        report["education"] = educational_runtime(run, defaults)
    json_write(output / "result.json", report)
    return report


def alpha5_runtime(run, output, defaults):
    """Exercise camera-only transactions and export a production independent Christmas bundle."""
    target = (output / "Christmas-Ornaments.json").as_posix()
    with owned_pie(run, "runtime-advanced-demo", defaults):
        result = remote_python(run, "runtime-advanced-demo-test", f"""
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
bridge, = [obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == w]
if not bridge.is_playback_paused():
    bridge.toggle_playback()
assert bridge.reset_playback()
original = bridge.get_demonstration_view()
before = bridge.get_simulation_seconds()
for camera in ('front', 'left', 'right', 'overhead', 'orbit', 'auto'):
    assert bridge.apply_scene_preset(f'factory:{{camera}}-camera'), camera
    assert bridge.get_simulation_seconds() == before
assert bridge.apply_scene_preset('factory:camera')
restored = bridge.get_demonstration_view()
position_error = sum((getattr(original.translation, a) - getattr(restored.translation, a)) ** 2
                     for a in ('x', 'y', 'z')) ** 0.5
rotation_dot = abs(sum(getattr(original.rotation, a) * getattr(restored.rotation, a)
                       for a in ('x', 'y', 'z', 'w')))
assert position_error <= 1e-4 and abs(1 - rotation_dot) <= 1e-9, (position_error, rotation_dot)
print('BOING_CAMERA_RESTORE', position_error, rotation_dot)
assert bridge.apply_scene_preset('factory:christmas-ornaments')
assert bridge.get_active_ball_count() == 6
assert bridge.export_working_demonstration({target!r})
assert bridge.apply_scene_preset('factory:metallic-showcase')
assert bridge.get_active_ball_count() == 3
assert bridge.apply_scene_preset('factory:demonstration')
assert bridge.get_active_ball_count() == 1
assert not unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Pawn)
""")
    if not result["success"] or not Path(target).is_file():
        raise ValueError("The advanced camera transaction or portable Christmas export failed")
    bundle = json.loads(Path(target).read_bytes())
    record, = bundle["records"]
    expected_version = {"1.1.0-alpha.6": 6, "1.1.0-alpha.7": 7, "1.1.0-beta.1": 8, "1.1.0-beta.2": 8, "1.1.0-rc.1": 8, "1.1.0-rc.2": 8}.get(project_version(), 5)
    if bundle["version"] != expected_version or bundle["format"] != "bundle" or record["links"] or len(
            record["value"]["ball_set"]["instances"]) != 6:
        raise ValueError("The Christmas example is not a resolved portable independent snapshot")
    if expected_version >= 6 and record["value"]["audio_profile"]["sounds"] != ["bells"] * 5:
        raise ValueError("The Christmas snapshot did not preserve the complete Bells profile")
    return {"verified_camera_changes": 7, "returned_to_authored": True, "portable_christmas": Path(target).name}


def alpha2_material_trials(run, defaults):
    """Check all seven runtime material paths with known positions and structural data."""
    from tools.boing_alpha2_material_trials import PIE_FACTORIES, library_for

    observations = []
    source = ROOT / "tools/boing_alpha2_material_trials.py"
    for i, name in enumerate(PIE_FACTORIES):
        position = [0, 0, 400] if i % 2 == 0 else [145, -120, 290]
        diameter = 243.84 if i % 2 == 0 else 160
        angles = [0, 0, 0] if i % 2 == 0 else [24, -15, 39]
        expected = library_for(name, defaults, position, angles, diameter)
        label = "runtime-ball-" + name
        with owned_pie(run, label, defaults, preset_library=expected):
            result = remote_python(run, label + "-probe",
                f"import json,runpy; t=runpy.run_path({str(source)!r}); "
                f"print('BOING_MATERIAL:'+json.dumps(t['observe']({position!r},{angles!r},{diameter!r},{name!r})))")
        marker = "BOING_MATERIAL:"
        reports = [entry["output"].split(marker, 1)[1] for entry in result["output"] if marker in entry.get("output", "")]
        if len(reports) != 1:
            raise ValueError(f"No verified live material measurement for {name}")
        observations.append(json.loads(reports[0]))
    return observations


def alpha3_set_trials(run, defaults):
    """Inspect repeatable multi-ball launches in real PIE and retain native measurements."""
    from tools.boing_alpha3_trials import library_for, stress_library

    results = {}
    for name in ("checkerboard", "metallic", "beach", "ornaments", "stress64"):
        stress = name == "stress64"
        fixture = stress_library(64, defaults) if stress else library_for(name, defaults)
        count = len(fixture["working"]["resolved_balls"])
        label = "runtime-set-" + name
        output = run.path / "runtime" / name
        output.mkdir()
        json_write(output / "fixture.json", fixture)
        with owned_pie(run, label, defaults, preset_library=fixture):
            script = ROOT / "tools/boing_alpha3_trials.py"
            remote_python(run, label + "-probe",
                f"import runpy; p=runpy.run_path({str(script)!r}); p['observe']({str(output)!r},{count},{stress!r})")
            results[name] = _async_result(output, "result.json", 30)
    matrix = run.path / "runtime" / "factory-switches"
    matrix.mkdir()
    with owned_pie(run, "runtime-factory-switches", defaults):
        script = ROOT / "tools/boing_alpha3_trials.py"
        remote_python(run, "runtime-factory-switches-probe",
            f"import runpy; p=runpy.run_path({str(script)!r}); p['switch_factories']({str(matrix)!r})")
        results["factory_switches"] = _async_result(matrix, "result.json", 40)
    return results


def alpha4_scene_trials(run, defaults):
    """Collect actual custom geometry, camera and production timings in owned PIE."""
    from tools.boing_alpha4_trials import custom_library

    results = {}
    for count in (1, 4, 8):
        label = f"runtime-room-{count}"
        output = run.path / "runtime" / f"room-{count}"
        output.mkdir()
        fixture = custom_library("reflective", count, defaults)
        size = fixture["working"]["room"]["size_cm"]
        json_write(output / "fixture.json", fixture)
        with owned_pie(run, label, defaults, preset_library=fixture):
            script = ROOT / "tools/boing_alpha4_trials.py"
            remote_python(run, label + "-probe",
                f"import runpy; p=runpy.run_path({str(script)!r}); p['observe']({str(output)!r},{count},{size!r})")
            results[str(count)] = _async_result(output, "result.json", 30)
    label = "runtime-scene-switches"
    output = run.path / "runtime" / "scene-switches"
    output.mkdir()
    with owned_pie(run, label, defaults, preset_library=custom_library("reflective", 4, defaults)):
        script = ROOT / "tools/boing_alpha4_trials.py"
        remote_python(run, label + "-probe",
            f"import runpy; p=runpy.run_path({str(script)!r}); p['switch_scenes']({str(output)!r})")
        _async_result(output, "result.json", 40)
    return results


def playback_rates(run, output, defaults):
    """Load all four playback rates in PIE and observe an audible enabled front event."""
    observations = []
    for index, rate in enumerate((0.25, 0.5, 1.0, 2.0)):
        label = f"runtime-rate-{index}"
        capture = output / f"rate-{index}"
        capture.mkdir()
        front = rate == 2.0
        settings = {**defaults, "playback_speed": rate}
        settings["audio"] = {**defaults["audio"], "front": front}
        json_write(capture / "request.json", {"rate": rate, "duration": 4.5 if front else 1.2})
        with owned_pie(run, label, settings):
            offset = LOG.stat().st_size
            with audio_observation(run, label) if front else nullcontext():
                editor_script(run, label + "-script", "boing_qualification_rate.py", capture)
                timing = _async_result(capture, "result.json", 35)
                if abs(timing["observed"] - rate) > rate * 0.05 + 0.012:
                    raise ValueError(f"Live {rate}x playback did not match the expected rate")
                if front:
                    with LOG.open("rb") as stream:
                        stream.seek(offset)
                        body = stream.read().decode("utf-8", errors="replace")
                    events = [line for line in body.splitlines() if "LogBoingAudio:" in line]
                    (capture / "front-audio.log").write_text("\n".join(events) + "\n", encoding="utf-8")
                    if not any(re.search(r"voice id=\d+ .* face=2 .* preview=0", line) for line in events):
                        raise ValueError("No enabled front voice was submitted during live 2x playback")
                    timing["enabled_front_voice_observed"] = True
                observations.append(timing)
    return observations


@contextmanager
def audio_observation(run, label):
    """Enable collision logging temporarily and restore the original diagnostic value."""
    snapshot = remote_python(run, label + "-trace-state", "import unreal; "
        "print('BOING_TRACE_STATE:'+str(unreal.SystemLibrary.get_console_variable_int_value('boing.AudioTrace')))")
    previous = [re.search(r"BOING_TRACE_STATE:(-?\d+)", entry.get("output", ""))
                for entry in snapshot["output"] if "BOING_TRACE_STATE:" in entry.get("output", "")]
    if len(previous) != 1 or not previous[0]:
        raise RuntimeError("Unable to record the current audio trace setting")
    command = ('import unreal; w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(); '
               'unreal.SystemLibrary.execute_console_command(w,"boing.AudioTrace {}")')
    try:
        remote_python(run, label + "-trace-on", command.format(1))
        yield
    finally:
        remote_python(run, label + "-trace-restored", command.format(int(previous[0][1])))


def trials(run, label, request, *, preset_library=None):
    """Run the existing render/capture harness with a unique run-local request."""
    work = run.path / f"{label}-request"
    work.mkdir()
    json_write(work / "bench-request.json", {"label": "captures", "trials": request})
    folder = work / "captures"
    with owned_pie(run, label, unchanged_defaults(), preset_library=preset_library):
        try:
            editor_script(run, f"{label}-script", "boing_performance_session.py", work)
            done = _async_result(folder, "complete.json", max(run.timeout, 20 * len(request)))
        finally:
            initial = folder / "initial.json"
            if initial.is_file() and not (folder / "complete.json").exists() and not (folder / "error.txt").exists():
                original = json.loads(initial.read_text(encoding="utf-8"))["console"]
                remote_python(run, f"{label}-restore-cvars",
                    "import unreal\n"
                    "w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()\n"
                    "if 'callback' in globals(): unreal.unregister_slate_post_tick_callback(callback)\n"
                    f"for name, value in {original!r}.items():\n"
                    "    unreal.SystemLibrary.execute_console_command(w, f'{name} {value}')\n")
        if done != {"trials": len(request)}:
            raise ValueError("One or more requested benchmark trials are missing")
    return folder


def install_check(*modules):
    """Report optional toolchain modules as prerequisites when a profile needs them."""
    unavailable = [name for name in modules if importlib.util.find_spec(name) is None]
    if unavailable:
        raise Blocked(f"Install profiling dependencies: {', '.join(unavailable)}")


def alpha4_visual_matrix(run, output):
    """Capture custom rooms at exact native viewports and matched reflection comparisons."""
    from PIL import Image
    import numpy as np
    from tools.boing_alpha4_trials import custom_library

    dimensions = {"1080p": (1920, 1080), "2160p": (3840, 2160)}
    defaults = unchanged_defaults()
    root = output / "custom"
    root.mkdir()
    records = {}
    for label in ("red", "black", "independent", "solid", "metallic", "ornaments"):
        style = "reflective" if label == "metallic" else label
        count = 6 if label == "ornaments" else 4 if label in {"metallic", "independent"} else 1
        fixture = custom_library(style, count, defaults)
        request = [{"name": res, "size": size, "cap": 0, "frames": 60, "screenshot": res}
                   for res, size in dimensions.items()]
        if label == "metallic":
            request.extend([
                {"name": "scene-reflections-disabled", "size": dimensions["1080p"], "cap": 0, "frames": 150,
                 "screenshot": "scene-reflections-disabled", "diagnostic_overrides": {"r.Lumen.Reflections.Allow": 0}},
                {"name": "hardware-reflections-disabled", "size": dimensions["1080p"], "cap": 0, "frames": 150,
                 "screenshot": "hardware-reflections-disabled", "diagnostic_overrides": {"r.Lumen.HardwareRayTracing": 0}},
            ])
        captures = trials(run, f"visual-room-{label}", request, preset_library=fixture)
        for trial in request:
            name, (width, height) = trial["name"], trial["size"]
            with Image.open(captures / f"{name}.png") as raw:
                frame = raw.crop((6, 70, 6 + width, 70 + height)) if raw.size == (width + 12, height + 76) else raw.copy()
                assert frame.size == (width, height), (label, name, frame.size)
                frame.convert("RGB").save(root / f"{label}-{name}.png")
        records[label] = json.loads((captures / "trials.json").read_text(encoding="utf-8"))
    with Image.open(root / "metallic-1080p.png") as image:
        baseline = np.asarray(image, dtype=np.int16)
    for name in ("scene-reflections-disabled", "hardware-reflections-disabled"):
        with Image.open(root / f"metallic-{name}.png") as image:
            candidate = np.asarray(image, dtype=np.int16)
        subtract = np.abs(baseline - candidate)
        floor = subtract[780:1050, 480:1440]
        records[name] = {"floor_mean_rgb_codes": float(floor.mean()),
                         "floor_p99_rgb_codes": float(np.percentile(floor, 99))}
        Image.fromarray(np.minimum(subtract * 8, 255).astype("uint8")).save(root / f"{name}-difference.png")
    json_write(root / "comparison.json", records)
    return {name: records[name] for name in ("scene-reflections-disabled", "hardware-reflections-disabled")}


def visual(run):
    """Compare fixed reference pose pixels without requiring temporal pixel equality."""
    install_check("PIL", "numpy")
    from PIL import Image
    import numpy as np

    output = run.path / "visual"
    output.mkdir()
    sizes = {"1080p": (1920, 1080), "2160p": (3840, 2160)}
    names = {"1080p": "docs/screenshots/gameplay.png",
             "2160p": "docs/evidence/performance/ultra-candidate-fixed.png"}
    reference = refs.reference_members("0.7.0", names.values())
    folder = trials(run, "visual", [{"name": name, "size": size, "cap": 0, "frames": 60, "screenshot": name}
                                    for name, size in sizes.items()])
    observed = json.loads((folder / "trials.json").read_text(encoding="utf-8"))
    for trial in observed:
        if (trial["start_sim_s"] != 0 or trial["state"]["ball_center_cm"] != [0, 0, 400]
                or trial["state"]["console"]["r.ScreenPercentage"] != 100
                or trial["state"]["console"]["r.SecondaryScreenPercentage.GameViewport"] != 100):
            raise ValueError("Visual capture did not use the fixed pose and native internal scale")
    measurements = {}
    for name, (width, height) in sizes.items():
        source = output / f"{name}-reference.png"
        source.write_bytes(reference[names[name]])
        with Image.open(folder / f"{name}.png") as window:
            if window.size == (width + 12, height + 76):
                current = window.crop((6, 70, 6 + width, 70 + height)).convert("RGB")
            else:
                current = window.convert("RGB")
        with Image.open(source) as image:
            baseline = image.convert("RGB")
        if current.size != (width, height) or baseline.size != current.size:
            raise ValueError(f"Incorrect viewport dimensions: {name}")
        current.save(output / f"{name}.png")
        delta = np.abs(np.asarray(current, dtype=np.int16) - np.asarray(baseline, dtype=np.int16))
        box = {"scene": (0, 0, 1, 1), "ball": (0.42, 0.41, 0.58, 0.71),
               "floor": (0.25, 0.74, 0.75, 0.98), "walls": (0.25, 0.25, 0.75, 0.41)}
        measurements[name] = {}
        for region, (left, top, right, bottom) in box.items():
            pixels = delta[int(top * height):int(bottom * height), int(left * width):int(right * width)]
            measurements[name][region] = {"mean_rgb_codes": float(pixels.mean()),
                                           "p99_rgb_codes": float(np.percentile(pixels, 99))}
        Image.fromarray(np.minimum(delta * 8, 255).astype("uint8")).save(output / f"{name}-difference.png")
    json_write(output / "visual.json", measurements)
    if any(m["mean_rgb_codes"] > 2.5 or m["p99_rgb_codes"] > 12
           for frame in measurements.values() for m in frame.values()):
        raise ValueError("Visual threshold exceeded. Inspect native screenshots and region differences")
    if project_version() == "1.1.0-alpha.4":
        measurements["custom_reflections"] = alpha4_visual_matrix(run, output)
    if project_version() in {"1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha5_trials import demonstration_matrix
        measurements["demonstrations"] = demonstration_matrix(run, output, trials,
            legacy_diagnostics=project_version() == "1.1.0-alpha.5")
    if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha6_trials import educational_visuals
        measurements["education"] = educational_visuals(run, output, trials)
    return measurements


def performance_band(accepted, current, comparable):
    """Treat repeatable separations from the matched trial range as regressions."""
    old, new = median(accepted), median(current)
    ratio = new / old - 1 if old else 0
    band = "measured"
    if comparable and ratio > 0.30 and min(current) > max(accepted) * 1.20:
        band = "failure"
    elif comparable and ratio > 0.10 and min(current) > max(accepted):
        band = "warning"
    return {"reference_ms": old, "observed_ms": new, "relative_percent": round(100 * ratio, 3),
            "disposition": band}


def local_overhead(data, reference_group, comparisons, timers):
    """Summarize UI or audio intervention cost within the same current run."""
    reference = [row for name, row in data.items() if name.startswith(reference_group)]
    output = {}
    for group in comparisons:
        current = [row for name, row in data.items() if name.startswith(group)]
        output[group] = {}
        for timer, metric in timers:
            old = [row["timings"][timer][metric] for row in reference if timer in row["timings"]]
            new = [row["timings"][timer][metric] for row in current if timer in row["timings"]]
            output[group][f"{timer}/{metric}"] = performance_band(old, new, False) if old and new else None
    return output


def performance(run):
    """Run repeated native-resolution trials and compare within a matching hardware class."""
    request = [{"name": f"{group}-{i}", "size": size, "cap": 0, "frames": 300, **options}
               for i in range(1, 4) for group, size, options in (
                   ("1080p-fixed", [1920, 1080], {}), ("2160p-fixed", [3840, 2160], {}),
                   ("1080p-moving", [1920, 1080], {"moving": True}),
                   ("2160p-controls", [3840, 2160], {"ui": "controls"}),
                   ("2160p-diagnostics", [3840, 2160], {"ui": "diagnostics"}),
                   ("2160p-audio", [3840, 2160], {"ui": "audio"}),
                   ("1080p-muted", [1920, 1080], {"moving": True, "mute": True}),
               )]
    folder = trials(run, "performance", request)
    output = run.path / "performance"
    output.mkdir()
    data = summarize(folder)
    json_write(output / "summary.json", data)
    archive_files = ("docs/evidence/performance/benchmark-summary.json",
                     "docs/evidence/performance/environment.json")
    raw = refs.reference_members("0.7.0", archive_files)
    accepted = json.loads(raw[archive_files[0]])
    gpu = None
    if shutil.which("nvidia-smi"):
        driver = run.command("gpu-identification", ["nvidia-smi", "--query-gpu=name,driver_version",
                              "--format=csv,noheader"])
        gpu = driver.read_text(encoding="utf-8", errors="replace").splitlines()[0].strip()
    engine = json.loads((run.path / "strict.json").read_text(encoding="utf-8-sig"))["result"]["checks"][0]
    observed_engine = engine["detail"].get("output", [{}])[0].get("output", "")
    same_hardware = (gpu == "NVIDIA GeForce RTX 4090, 610.88" and "58902052" in observed_engine
                     and "i9-13900K" in os.environ.get("PROCESSOR_IDENTIFIER", ""))
    if gpu and "RTX 4090" in gpu:
        cpu = run.command("cpu-identification", ["powershell", "-NoProfile", "-Command",
                          "(Get-CimInstance Win32_Processor).Name"]).read_text(encoding="utf-8", errors="replace")
        same_hardware = "i9-13900K" in cpu and gpu.endswith("610.88") and "58902052" in observed_engine
    result = {"gpu": gpu, "engine": observed_engine, "matched_reference_hardware": same_hardware,
              "warnings": [], "failures": [], "groups": {}}
    if not same_hardware:
        result["warnings"].append("The local capture was measured. Historical hardware thresholds were not applied.")
    for group, reference in (("1080p-fixed", "1080p-open"), ("2160p-fixed", "2160p-open"),
                             ("1080p-moving", "1080p-moving")):
        current = [r for name, r in data.items() if name.startswith(group)]
        base = [r for name, r in accepted["moving-retest" if group.endswith("moving") else "final-fixed"].items()
                if name.startswith(reference)]
        if len(current) != 3 or len(base) != 3:
            raise ValueError(f"Unmatched repeated performance condition: {group}")
        result["groups"][group] = {}
        for timer, metric in (("FrameTime", "median_ms"), ("FrameTime", "p95_ms"), ("FrameTime", "p99_ms"),
                              ("GPUTime", "median_ms"), ("GameThreadTime", "median_ms")):
            key = f"{timer}/{metric}"
            old = [r["timings"][timer][metric] for r in base if timer in r["timings"]]
            new = [r["timings"][timer][metric] for r in current if timer in r["timings"]]
            if not old or not new:
                result["groups"][group][key] = None
                continue
            comparison = performance_band(old, new, same_hardware and timer == "FrameTime")
            result["groups"][group][key] = comparison
            if comparison["disposition"] == "warning":
                result["warnings"].append(f"{group} {key} exceeds warning margin")
            if comparison["disposition"] == "failure":
                result["failures"].append(f"{group} {key} exceeds reproducible failure margin")
    result["interface_overhead"] = local_overhead(data, "2160p-fixed",
        ("2160p-controls", "2160p-diagnostics", "2160p-audio"),
        (("FrameTime", "median_ms"), ("FrameTime", "p99_ms"),
         ("Slate/GameThread/DrawWindows_Private", "median_ms")))
    result["audio_overhead"] = local_overhead(data, "1080p-muted", ("1080p-moving",),
        (("FrameTime", "median_ms"), ("FrameTime", "p99_ms"), ("GameThreadTime", "median_ms")))
    json_write(output / "comparison.json", result)
    if result["failures"]:
        raise ValueError("Reproducible performance regression: " + ", ".join(result["failures"]))
    if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha6_trials import educational_performance
        result["education"] = educational_performance(run, trials, unchanged_defaults())
        json_write(output / "comparison.json", result)
    if project_version() in {"1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha7_quality import measure
        result["graphics_quality"] = measure(run, trials)
    return result


def audible(run):
    """Prove actual WASAPI output separately from standalone event-policy checks."""
    install_check("pyaudiowpatch", "PIL", "numpy")
    if not shutil.which("ffmpeg"):
        raise Blocked("FFmpeg is required for synchronized audiovisual evidence")
    output = run.path / "audible"
    with owned_pie(run, "audible", unchanged_defaults()):
        with audio_observation(run, "audible"):
            remote_python(run, "audible-reset",
                'import unreal; w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(); '
                'o,=[a for a in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if a.get_outer()==w]; '
                'assert o.reset_playback()')
            run.command("loopback", [sys.executable, ROOT / "tools/record_boing_loopback.py", output])
            audio_log = [line for line in LOG.read_text(encoding="utf-8", errors="replace").splitlines()
                         if "LogBoingAudio:" in line or "Callback Buffer Frame Size To Use:" in line]
            (output / "unreal.log").write_text("\n".join(audio_log) + "\n", encoding="utf-8")
    run.command("waveform-analysis", [sys.executable, ROOT / "tools/analyze_boing_audio.py",
                                     "--evidence", output, "--log", output / "unreal.log"])
    report = json.loads((output / "audio-verification.json").read_text(encoding="utf-8"))
    events = [event for event in report["events"] if event["sample_correlation"] >= 0.9]
    if len(events) < 9 or {event["variant"] for event in events} != {"Floor", "Wall", "Ceiling"}:
        raise ValueError("Loopback does not establish audible floor, wall and ceiling impacts")
    if not report.get("unsounded_front_events"):
        raise ValueError("Default front-plane suppression was not observed")
    offsets = [event["estimated_loopback_offset_ms"] for event in events]
    result = {"matched_impacts": len(events), "loopback_ms": {"minimum": min(offsets), "median": median(offsets),
                                                            "maximum": max(offsets)},
              "unsounded_front_impacts": report["unsounded_front_events"],
              "scope": "Windows mix plus recording clock"}
    if project_version() in {"1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        result["sphere_pairs"] = alpha3_audible(run)
    if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha6_audio import qualify_profiles
        result["profiles"] = qualify_profiles(run)
    return result


def alpha3_audible(run):
    """Join actual rendered sphere-pair contacts to voice IDs and the recorded samples."""
    from tools.boing_alpha3_trials import library_for

    output = run.path / "multi-audible"
    defaults = unchanged_defaults()
    with owned_pie(run, "multi-audible", defaults, preset_library=library_for("metallic", defaults)):
        with audio_observation(run, "multi-audible"):
            offset = LOG.stat().st_size
            remote_python(run, "multi-audible-reset", """
import time, unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
bridge, = [obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == w]
assert bridge.get_active_ball_count() == 4
if not bridge.is_playback_paused():
    bridge.toggle_playback()
start = time.monotonic() + 3
def release_paused_set(_):
    if time.monotonic() >= start:
        assert bridge.reset_playback()
        bridge.toggle_playback()
        unreal.unregister_slate_post_tick_callback(delayed_multi_reset)
delayed_multi_reset = unreal.register_slate_post_tick_callback(release_paused_set)
""")
            run.command("multi-loopback", [sys.executable, ROOT / "tools/record_boing_loopback.py", output])
            with LOG.open("rb") as source:
                source.seek(offset)
                lines = source.read().decode("utf-8", errors="replace").splitlines()
            audio_log = "\n".join(line for line in lines if "LogBoingAudio:" in line)
            (output / "unreal.log").write_text(audio_log+"\n", encoding="utf-8")
    run.command("multi-waveform-analysis", [sys.executable, ROOT / "tools/analyze_boing_audio.py",
                "--evidence", output, "--log", output / "unreal.log"])
    report = json.loads((output / "audio-verification.json").read_text(encoding="utf-8"))
    contacts = {int(seq): [int(a), int(b)] for seq, a, b in
                re.findall(r"multi_impact id=(\d+).*? ball_a=(\d+) ball_b=(\d+)", audio_log) if int(b)}
    matches = [{**event, "balls": contacts[event["sequence"]]} for event in report["events"]
               if event["sequence"] in contacts and event["sample_correlation"] >= 0.9]
    if not matches or len({event["sequence"] for event in matches}) != len(matches):
        raise ValueError("Missing unique audible contact evidence for the sphere pairs")
    json_write(output / "pair-audio.json", matches)
    return {"matched_pair_impacts": len(matches),
            "median_loopback_ms": median(event["estimated_loopback_offset_ms"] for event in matches)}


def configured_multi_soak_fixture(version, defaults):
    """Select the exact customized scene exercised by this milestone's live soak."""
    if version in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        from tools.boing_alpha6_trials import educational_soak_fixture
        return educational_soak_fixture(defaults)
    if version in {"1.1.0-alpha.4", "1.1.0-alpha.5"}:
        from tools.boing_alpha4_trials import custom_library
        value = custom_library("reflective", 4, defaults)
        if version == "1.1.0-alpha.5":
            from tools.boing_alpha5_trials import with_advanced_camera
            return with_advanced_camera(value)
        return value
    from tools.boing_alpha3_trials import library_for
    return library_for("metallic", defaults)


def soak(run):
    """Run an owned standalone soak or validate a separately observed current run."""
    output = run.path / "soak"
    seconds = run.args.soak_seconds
    if getattr(run, "managed_editor", None):
        run.managed_editor()
        run.cleanup.remove(run.managed_editor)
        run.managed_editor = None
    adopted = None
    if getattr(run.args, "adopt_soaks_from", None):
        from tools.boing_soak_adoption import adopt

        adopted = adopt(run, run.args.adopt_soaks_from)
    elif run.args.soak_evidence:
        evidence = run.args.soak_evidence.resolve()
        if not evidence.is_dir():
            raise Blocked("The supplied live soak evidence directory is unavailable")
        output.mkdir()
        for name in ("unreal.log", "resources.csv", "soak.json", "launch.json"):
            shutil.copyfile(evidence / name, output / name)
    else:
        if editor_pids(run, "soak-processes"):
            raise Blocked("Close other UnrealEditor processes before starting an exclusive live soak")
        executable = engine_executable(run)
        run.command("live-soak", [sys.executable, ROOT / "tools/boing_qualification_soak.py",
                    "--engine", executable, "--output", output, "--seconds", seconds], timeout=seconds + 240)
    launch = json.loads((output / "launch.json").read_text(encoding="utf-8"))
    if Path(launch[1]).resolve() != ROOT / "Demo_Amiga_Boing.uproject" or PROJECT not in launch:
        raise ValueError("Soak evidence belongs to a different project")
    source = (output / "unreal.log").read_text(encoding="utf-8", errors="replace")
    if f"Set ProjectVersion to {run.report['application_version']}." not in source or not re.search(
            r"Callback Buffer Frame Size To Use:\s+512", source):
        raise ValueError("Soak did not report the current application version and accepted mixer")
    telemetry, warnings = soak_checks.telemetry(output / "unreal.log")
    result = soak_checks.verify(telemetry, warnings, seconds)
    with (output / "resources.csv").open(encoding="utf-8-sig", newline="") as stream:
        samples = list(csv.DictReader(stream))
    if len(samples) < max(2, seconds // 60 - 1) or float(samples[-1]["elapsed_s"]) < seconds - 70:
        raise ValueError("Soak resource coverage is incomplete")
    ranges = {}
    for name in ("working_set_bytes", "private_commit_bytes", "wddm_dedicated_bytes", "wddm_commit_bytes"):
        settled = [int(row[name]) for row in (samples[2:] or samples[-1:]) if row.get(name)]
        if settled:
            if settled[-1] > max(settled[0] * 1.25, settled[0] + 512 * 1024 * 1024):
                raise ValueError(f"Substantial post-start {name} growth requires investigation")
            ranges[name] = [min(settled), max(settled)]
    raw = json.loads((output / "soak.json").read_text(encoding="utf-8"))
    if int(raw.get("minimum_observed_active_voices", 0)) != 1 or not 1 <= int(
            raw.get("maximum_observed_active_voices", 0)) <= 6:
        raise ValueError("Soak evidence lacks observed voice delivery and cleanup")
    result.update(resource_samples=len(samples), settled_resource_ranges=ranges,
                  adopted_existing_measurement=bool(run.args.soak_evidence or adopted))
    if adopted:
        result["paired_evidence_adoption"] = adopted
    if project_version() in {"1.1.0-alpha.3", "1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        multi = run.path / "multi-soak"
        fixture = run.path / "multi-soak-input.json"
        json_write(fixture, configured_multi_soak_fixture(project_version(), unchanged_defaults()))
        if adopted:
            if json.loads(fixture.read_bytes()) != json.loads((multi / "input-library.json").read_bytes()):
                raise ValueError("Adopted custom scene differs from the current qualification fixture")
        else:
            run.command("multi-live-soak", [sys.executable, ROOT / "tools/boing_qualification_soak.py",
                        "--engine", engine_executable(run), "--output", multi, "--seconds", seconds,
                        "--fixture", fixture], timeout=seconds + 240)
        live = json.loads((multi / "soak.json").read_text(encoding="utf-8"))
        observed, warnings = soak_checks.telemetry(multi / "unreal.log", multi=True)
        live.update(soak_checks.verify(observed, warnings, seconds, multi=True))
        if live.get("minimum_observed_active_voices") != 1 or not 1 <= live.get("maximum_observed_active_voices", 0) <= 6:
            raise ValueError("The customized soak lacks bounded audio voice delivery")
        live["adopted_existing_measurement"] = bool(adopted)
        log = (multi / "unreal.log").read_text(encoding="utf-8", errors="replace")
        if f"Set ProjectVersion to {run.report['application_version']}." not in log or not re.search(
                r"Callback Buffer Frame Size To Use:\s+512", log):
            raise ValueError("Multi-ball soak application or audio mixer mismatch")
        if project_version() in {"1.1.0-alpha.4", "1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
            room = re.findall(r"committed_room_cm=\(([\d.,]+)\) custom_meshes=(\d+) custom_lights=(\d+)", log)
            if room != [("1500.000,1450.000,1320.000", "6", "3")]:
                raise ValueError(f"Customized soak did not retain its expected room and lights: {room}")
            live["custom_room"] = {"size_cm": [1500, 1450, 1320], "mesh_count": 6, "light_count": 3}
        if project_version() in {"1.1.0-alpha.5", "1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
            camera = re.findall(r"camera_mode=(\d+) valid=(\d+) update_us=([\d.]+)", log)
            if len(camera) < seconds // 30 or any(mode != "8" or valid != "1" for mode, valid, _ in camera):
                raise ValueError("The customized soak lacks continuous valid Follow Ball evidence")
            costs = sorted(float(cost) for _, _, cost in camera if float(cost) > 0)
            if not costs:
                raise ValueError("No advanced camera update samples were observed")
            live["camera"] = {"samples": len(camera), "mode": "follow-ball", "median_update_us": median(costs),
                              "max_sample_update_us": max(costs)}
        if project_version() in {"1.1.0-alpha.6", "1.1.0-alpha.7", "1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
            history = [tuple(map(int, values)) for values in
                       re.findall(r"visualization samples=(\d+) history_bytes=(\d+) contacts=(\d+)", log)]
            if (len(history) < seconds // 30 or max(sample[0] for sample in history) <= 0
                    or any(samples > 4 * 301 or allocated > 4 * 301 * 64 or contacts > 128
                           for samples, allocated, contacts in history)):
                raise ValueError("Educational soak lacks observed bounded trajectory and contact history")
            live["education"] = {"samples": len(history), "peak_trajectory_points": max(x[0] for x in history),
                "peak_history_bytes": max(x[1] for x in history), "peak_contact_markers": max(x[2] for x in history)}
        with (multi / "resources.csv").open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.DictReader(stream))
        if len(rows) < max(2, seconds // 60 - 1) or float(rows[-1]["elapsed_s"]) < seconds - 70:
            raise ValueError("Multi-ball resource coverage incomplete")
        live["settled_resource_ranges"] = {}
        for name in ("working_set_bytes", "private_commit_bytes", "wddm_dedicated_bytes"):
            readings = [int(row[name]) for row in (rows[2:] or rows[-1:]) if row.get(name)]
            if readings:
                if readings[-1] > max(readings[0] * 1.25, readings[0] + 512 * 1024 * 1024):
                    raise ValueError(f"Substantial multi-ball {name} growth requires investigation")
                live["settled_resource_ranges"][name] = [min(readings), max(readings)]
        result["multi_ball"] = live
    if project_version() in {"1.1.0-beta.1", "1.1.0-beta.2", "1.1.0-rc.1", "1.1.0-rc.2"}:
        screen = run.path / "screensaver-soak"
        run.command("screensaver-live-soak", [sys.executable, ROOT / "tools/boing_qualification_soak.py",
                    "--engine", engine_executable(run), "--output", screen, "--seconds", seconds,
                    "--screensaver"], timeout=seconds + 240)
        result["screensaver"] = soak_checks.verify_screensaver_evidence(screen, seconds, project_version())
    return result
