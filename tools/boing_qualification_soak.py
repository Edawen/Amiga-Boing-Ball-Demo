# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Run the accepted gameplay loop in an owned Unreal standalone process."""

import argparse
import csv
from datetime import datetime
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time


ROOT = Path(__file__).resolve().parents[1]
if __package__ in (None, ""):
    sys.path.insert(0, str(ROOT))
PATTERN = re.compile(r"^\[([^]]+)\].*LogBoingSimulation: Display: phase=(\w+) (.*)$")
WARNINGS = re.compile(r"audio buffer underrun|audio.*buffer underflow|audio.*device invalidated", re.IGNORECASE)
SCREENSAVER_TAG = "LogBoingScreensaver: Display: BoingScreensaverQualification "
SCREENSAVER_FAILURES = ("failed_transitions", "bounds_violations", "unresolved_overlaps",
                       "dropped_seconds", "collision_limits")


def screensaver_telemetry(path):
    """Read development-only observations emitted by the active screensaver session."""
    source = path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""
    # A concurrent logger write can leave the final line incomplete until the next poll.
    lines = source[:source.rfind("\n") + 1].splitlines()
    return ([json.loads(line.partition(SCREENSAVER_TAG)[2]) for line in lines if SCREENSAVER_TAG in line],
            [line for line in lines if WARNINGS.search(line)])


def verify_screensaver(observations, warnings, minimum):
    """Require continuous playback, repeated scene changes and bounded observed resources."""
    if len(observations) < 3 or observations[0]["phase"] != "begin" or observations[-1]["phase"] != "end":
        raise ValueError("Missing the screensaver activation, transition or shutdown observations")
    if any(item["phase"] not in {"interval", "transition"} for item in observations[1:-1]):
        raise ValueError("Screensaver did not remain in one uninterrupted session")
    if warnings or any(item[key] != 0 for item in observations for key in SCREENSAVER_FAILURES):
        raise ValueError("Screensaver transitions, simulation or audio mixer reported a failure")
    for key in ("wall_seconds", "simulated_seconds", "completed_transitions"):
        values = [item[key] for item in observations]
        if (any(type(value) not in {int, float} or not math.isfinite(value) or value < 0 for value in values)
                or values != sorted(values)):
            raise ValueError(f"Invalid cumulative screensaver measurement: {key}")
    end = observations[-1]
    wall, simulated = end["wall_seconds"], end["simulated_seconds"]
    if min(wall, simulated) < minimum or abs(simulated / wall - 1) > 0.025:
        raise ValueError("Insufficient continuous screensaver wall and simulated time at 1x")
    if (observations[0]["completed_transitions"] != 0
            or any(right["wall_seconds"] - left["wall_seconds"] > 70
                   for left, right in zip(observations, observations[1:]))):
        raise ValueError("Screensaver evidence lacks periodic observation coverage")
    transitions = [item for item in observations if item["phase"] == "transition"]
    if (len(transitions) < 2 or len({item["demo_id"] for item in transitions}) < 2
            or [item["completed_transitions"] for item in transitions] != list(range(1, len(transitions) + 1))
            or end["completed_transitions"] != len(transitions)):
        raise ValueError("Screensaver evidence lacks complete observations of repeated demonstration changes")
    impacts = end["impacts"]
    if set(impacts) != {"-X", "+X", "-Y", "+Y", "floor", "ceiling"} or any(
            type(count) is not int or count <= 0 for count in impacts.values()):
        raise ValueError("Screensaver evidence lacks all six collision boundaries")
    for item in observations:
        if (not 0 <= item["voices"] <= 6 or not 1 <= item["balls"] <= 64
                or item["lights"] < 0 or item["surfaces"] < 0):
            raise ValueError("Screensaver reported an invalid voice, ball, surface or light count")
    counts = {}
    for item in transitions:
        counts.setdefault(item["demo_id"], set()).add((item["balls"], item["surfaces"], item["lights"]))
    if any(len(samples) > 1 for samples in counts.values()):
        raise ValueError("Repeated demonstrations did not preserve their scene resource counts")
    return {key: end[key] for key in ("wall_seconds", "simulated_seconds", "completed_transitions",
                                     "impacts", *SCREENSAVER_FAILURES)} | {
        "audio_buffer_warnings": warnings, "samples": len(observations),
        "peak_observed_voices": max(item["voices"] for item in observations),
        "scene_counts": {key: dict(zip(("balls", "surfaces", "lights"), next(iter(samples))))
                         for key, samples in sorted(counts.items())}}


def verify_resource_samples(path, minimum):
    """Check periodic process and GPU resource observations for sustained growth."""
    with path.open(encoding="utf-8-sig", newline="") as stream:
        samples = list(csv.DictReader(stream))
    if len(samples) < max(2, minimum // 60 - 1) or float(samples[-1]["elapsed_s"]) < minimum - 70:
        raise ValueError("Soak resource coverage is incomplete")
    ranges = {}
    for key in ("working_set_bytes", "private_commit_bytes", "wddm_dedicated_bytes", "wddm_commit_bytes"):
        settled = [int(sample[key]) for sample in (samples[2:] or samples[-1:]) if sample.get(key)]
        if settled:
            if settled[-1] > max(settled[0] * 1.25, settled[0] + 512 * 1024 * 1024):
                raise ValueError(f"Substantial post-start {key} growth requires investigation")
            ranges[key] = [min(settled), max(settled)]
    if not {"working_set_bytes", "private_commit_bytes"} <= ranges.keys():
        raise ValueError("Missing process working set or private committed memory")
    return {"resource_samples": len(samples), "settled_resource_ranges": ranges}


def verify_screensaver_evidence(folder, minimum, version):
    """Bind the screensaver summary to the observed version, mixer, log and resource samples."""
    path = folder / "unreal.log"
    source = path.read_text(encoding="utf-8", errors="replace")
    options = json.loads((folder / "launch.json").read_bytes())
    if ("-BoingScreensaverQualification" not in options or "-DisablePython" not in options
            or "Python disabled via command-line flag '-DisablePython'" not in source
            or f"Set ProjectVersion to {version}." not in source
            or not re.search(r"Callback Buffer Frame Size To Use:\s+512", source)):
        raise ValueError("Screensaver soak launch, standalone Python isolation, application version or mixer differs")
    result = verify_screensaver(*screensaver_telemetry(path), minimum)
    result.update(verify_resource_samples(folder / "resources.csv", minimum))
    recorded = json.loads((folder / "soak.json").read_bytes())
    if json.loads(json.dumps(result)) != recorded:
        raise ValueError("Screensaver soak summary does not match the original measurements")
    return recorded


def telemetry(path, *, multi=False):
    """Read observed lifecycle samples and any mixer warnings from the owned log."""
    source = path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""
    observations = []
    pattern = re.compile(PATTERN.pattern.replace("Display: phase", "Display: multi phase")) if multi else PATTERN
    for line in source.splitlines():
        if match := pattern.match(line):
            stamp, phase, data = match.groups()
            fields = dict(re.findall(r"(\w+)=(\S+)", data))
            if not {"simulated_s", "dropped_s", "impacts", "out_of_bounds", "max_position_error_cm"} <= fields.keys():
                continue
            fields.update(phase=phase, timestamp=stamp)
            observations.append(fields)
    return observations, [line for line in source.splitlines() if WARNINGS.search(line)]


def verify(observations, warnings, minimum, *, multi=False):
    """Require uninterrupted wall and simulation time with a final valid presentation."""
    if len(observations) < 2 or observations[0]["phase"] != "begin" or observations[-1]["phase"] != "end":
        raise ValueError("Missing observed begin/end samples")
    if any(item["phase"] != "interval" for item in observations[1:-1]):
        raise ValueError("Unexpected reset, restart or simulation failure")
    if any(int(item["out_of_bounds"]) or float(item["dropped_s"]) for item in observations):
        raise ValueError("Bounds violation or dropped simulation time")
    begin, end = observations[0], observations[-1]
    wall = (datetime.strptime(end["timestamp"], "%Y.%m.%d-%H.%M.%S:%f") -
            datetime.strptime(begin["timestamp"], "%Y.%m.%d-%H.%M.%S:%f")).total_seconds()
    hits = dict((label, int(value)) for label, value in re.findall(r"([^,(]+):(\d+)", end["impacts"]))
    simulation = float(end["simulated_s"])
    if (wall < minimum or simulation < minimum or set(hits) != {"-X", "+X", "-Y", "+Y", "floor", "ceiling"}
            or min(hits.values()) <= 0):
        raise ValueError("Insufficient wall/simulation duration or missing boundary hits")
    if float(begin.get("simulated_s", 0)) != 0 or abs(simulation / wall - 1) > 0.025:
        raise ValueError("Soak did not start at zero and run at the default 1x playback rate")
    if any(float(item.get("max_position_error_cm", 0)) > 0.0001 for item in observations):
        raise ValueError("Soak presentation exceeded the accepted position tolerance")
    if warnings:
        raise ValueError("Unreal logged an audio buffer warning")
    result = {"wall_seconds": wall, "simulated_seconds": simulation,
              "impacts": hits, "samples": len(observations), "out_of_bounds": 0,
              "dropped_seconds": 0, "audio_buffer_warnings": warnings}
    if multi:
        failures = ("rejected_steps", "rejected_frames", "overlaps")
        if any(int(row[key]) for row in observations for key in failures):
            raise ValueError("Multi-ball soak logged a rejected step, rejected frame or overlap")
        if (int(begin["balls"]) < 2 or any(row["balls"] != begin["balls"] for row in observations)
                or int(end["pair_impacts"]) <= 0 or int(end["pair_tests"]) <= 0
                or float(end["pending_s"]) >= 1.0 / 120 + 0.000001):
            raise ValueError("Missing continuous multi-ball and complete fixed-step evidence")
        result.update({key: int(end[key]) for key in ("balls", "pair_impacts", "pair_tests", *failures)})
    return result


def close_owned(process):
    """Gracefully close the owned window, then bound cleanup to that child process."""
    if process.poll() is not None:
        return
    subprocess.run(["powershell", "-NoProfile", "-Command",
                    f"(Get-Process -Id {process.pid} -ErrorAction SilentlyContinue).CloseMainWindow()"],
                   capture_output=True, timeout=15)
    try:
        process.wait(timeout=20)
    except subprocess.TimeoutExpired:
        process.terminate()
        process.wait(timeout=10)


def run(engine, output, seconds, *, fixture=None, screensaver=False):
    """Start standalone gameplay with default rendering and record its independent lifecycle."""
    output.mkdir(parents=True, exist_ok=False)
    log = output / "unreal.log"
    if fixture:
        fixture_copy = output / "input-library.json"
        shutil.copyfile(fixture, fixture_copy)
        library = output / "user/Saved/Config/BoingPresets.json"
        library.parent.mkdir(parents=True)
        shutil.copyfile(fixture_copy, library)
    options = [str(engine), str(ROOT / "Demo_Amiga_Boing.uproject"), "/Game/Boing/Maps/L_Boing",
               "-game", "-windowed", "-ResX=1920", "-ResY=1080", f"-ABSLOG={log}",
               f"-UserDir={output / 'user'}", "-ExecCmds=boing.AudioTrace 1"]
    from tools.qualify_boing import project_version

    if screensaver:
        options.append("-BoingScreensaverQualification")
    if screensaver or project_version(ROOT) == "1.1.0":
        # Match the cooked startup boundary for standalone Release measurements.
        options.append("-DisablePython")
    (output / "launch.json").write_text(json.dumps(options, indent=2), encoding="utf-8")
    script = (ROOT / "tools/boing_resource_monitor.ps1").read_text(encoding="utf-8-sig")
    process = subprocess.Popen(options, cwd=ROOT)
    started = time.monotonic()
    monitor = None
    try:
        sampler = output / "monitor.ps1"
        sampler.write_text("param($LogPath,$OwnedPid,$Output,$Duration,$Interval)\n& {\n" + script +
                           "\n} -EditorPid $OwnedPid -OutputCsv $Output -Seconds $Duration"
                           " -LogPath $LogPath -Interval $Interval\n",
                           encoding="utf-8")
        shell = ["powershell", "-NoProfile", "-Command",
                 "& ([scriptblock]::Create([IO.File]::ReadAllText($env:BOING_MONITOR_SCRIPT)))"
                 " -LogPath $env:BOING_MONITOR_LOG -OwnedPid ([int]$env:BOING_MONITOR_PID)"
                 " -Output $env:BOING_MONITOR_CSV -Duration ([int]$env:BOING_MONITOR_SEC)"
                 " -Interval ([int]$env:BOING_MONITOR_INTERVAL)"]
        env = dict(os.environ, BOING_MONITOR_SCRIPT=str(sampler), BOING_MONITOR_LOG=str(log),
                   BOING_MONITOR_PID=str(process.pid), BOING_MONITOR_CSV=str(output / "resources.csv"),
                   BOING_MONITOR_SEC=str(seconds + 90), BOING_MONITOR_INTERVAL=str(min(60, max(5, seconds // 3))))
        with (output / "monitor.log").open("wb") as transcript:
            monitor = subprocess.Popen(shell, env=env, stdout=transcript, stderr=subprocess.STDOUT)
        while time.monotonic() - started < seconds + 180:
            if process.poll() is not None:
                raise RuntimeError(f"Unreal exited during gameplay with code {process.returncode}")
            if screensaver:
                observations, warnings = screensaver_telemetry(log)
                invalid = any(sample["phase"] == "end" or any(sample[key] for key in SCREENSAVER_FAILURES)
                              for sample in observations)
                reached = observations and min(observations[-1][key] for key in
                                                ("simulated_seconds", "wall_seconds")) >= seconds
            else:
                observations, warnings = telemetry(log, multi=bool(fixture))
                invalid = any(sample["phase"] == "error" or int(sample["out_of_bounds"])
                              or float(sample["dropped_s"]) or any(int(sample.get(key, 0))
                                  for key in ("rejected_steps", "rejected_frames", "overlaps"))
                              for sample in observations)
                reached = observations and float(observations[-1]["simulated_s"]) >= seconds
            if warnings or invalid:
                raise ValueError("Unreal reported a gameplay bounds, timing or audio-buffer failure")
            if reached:
                break
            time.sleep(5)
        else:
            raise TimeoutError("Standalone gameplay did not reach the target duration")
    finally:
        close_owned(process)
        if monitor is not None and monitor.poll() is None:
            monitor.terminate()
            monitor.wait(timeout=10)
    if screensaver:
        result = verify_screensaver(*screensaver_telemetry(log), seconds)
        result.update(verify_resource_samples(output / "resources.csv", seconds))
        (output / "soak.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        return
    observations, warnings = telemetry(log, multi=bool(fixture))
    result = verify(observations, warnings, seconds, multi=bool(fixture))
    with (output / "resources.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) < max(1, seconds // 60):
        raise ValueError("Insufficient process resource samples")
    voices = [int(value) for value in re.findall(r"\bvoice id=.*? active=(\d+)", log.read_text(errors="replace"))]
    if not voices or not (min(voices) == 1 and max(voices) <= 6):
        raise ValueError("Missing bounded voice delivery and cleanup evidence")
    result.update(resource_samples=len(rows), minimum_observed_active_voices=min(voices),
                  maximum_observed_active_voices=max(voices), submitted_voices=len(voices))
    (output / "soak.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))


def main():
    """Read explicit executable and output locations before starting live gameplay."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--seconds", type=int, default=1800)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--fixture", type=Path)
    modes.add_argument("--screensaver", action="store_true")
    args = parser.parse_args()
    if args.seconds < 1 or not args.engine.is_file() or not shutil.which("powershell"):
        parser.error("A Windows UE executable, PowerShell and positive duration are required")
    run(args.engine.resolve(), args.output.resolve(), args.seconds, fixture=args.fixture, screensaver=args.screensaver)


if __name__ == "__main__":
    main()
