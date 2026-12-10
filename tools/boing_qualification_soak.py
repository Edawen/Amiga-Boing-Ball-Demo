# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Run the accepted gameplay loop in an owned Unreal standalone process."""

import argparse
import csv
from datetime import datetime
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import time


ROOT = Path(__file__).resolve().parents[1]
PATTERN = re.compile(r"^\[([^]]+)\].*LogBoingSimulation: Display: phase=(\w+) (.*)$")
WARNINGS = re.compile(r"audio buffer underrun|audio.*buffer underflow|audio.*device invalidated", re.IGNORECASE)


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


def run(engine, output, seconds, *, fixture=None):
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
            observations, warnings = telemetry(log, multi=bool(fixture))
            if warnings or any(sample["phase"] == "error" or int(sample["out_of_bounds"])
                               or float(sample["dropped_s"]) or any(int(sample.get(key, 0))
                                   for key in ("rejected_steps", "rejected_frames", "overlaps"))
                               for sample in observations):
                raise ValueError("Unreal reported a gameplay bounds, timing or audio-buffer failure")
            if observations and float(observations[-1]["simulated_s"]) >= seconds:
                break
            time.sleep(5)
        else:
            raise TimeoutError("Standalone gameplay did not reach the target duration")
    finally:
        close_owned(process)
        if monitor is not None and monitor.poll() is None:
            monitor.terminate()
            monitor.wait(timeout=10)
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
    parser.add_argument("--fixture", type=Path)
    args = parser.parse_args()
    if args.seconds < 1 or not args.engine.is_file() or not shutil.which("powershell"):
        parser.error("A Windows UE executable, PowerShell and positive duration are required")
    run(args.engine.resolve(), args.output.resolve(), args.seconds, fixture=args.fixture)


if __name__ == "__main__":
    main()
