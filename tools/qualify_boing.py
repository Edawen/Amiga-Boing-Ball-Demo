# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Discover, run and record Amiga Boing qualification profiles."""

import argparse
from dataclasses import dataclass
from datetime import datetime, timezone
import hashlib
import json
import math
import os
from pathlib import Path, PurePosixPath, PureWindowsPath
import platform
import re
import subprocess
import sys
import time
from uuid import uuid4

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
if __name__ == "__main__":
    sys.modules["tools.qualify_boing"] = sys.modules[__name__]

ROOT = Path(__file__).resolve().parents[1]
STATUSES = {"PASS", "FAIL", "BLOCKED", "NOT TESTED", "WAIVED"}
HISTORICAL_WAIVERS = tuple({
    "release": "0.4.0", "requirement": name, "status": "WAIVED", "original_status": "FAIL",
    "authority": "Independent v0.4.0 final release acceptance, 2026-12-08",
    "evidence": "docs/V040_ACCEPTANCE_CHECKLIST.md",
    "archive_sha256": "1b36c6c55fce4177cd3030e8b35aa2a42e8e1d5df0720e7045b31723180cb5dd",
} for name in ("L03", "L04"))
PROFILES = {
    "quick": ("python", "wav"),
    "offline": ("python", "wav", "native", "equivalence", "preservation"),
    "integration": ("build", "editor", "automation", "runtime"),
    "visual": ("visual",),
    "performance": ("performance", "audible"),
    "soak": ("soak",),
    "release": ("python", "wav", "native", "equivalence", "preservation",
                "build", "editor", "automation", "runtime", "visual", "performance", "audible", "soak"),
}


class Blocked(RuntimeError):
    """A missing prerequisite prevented a test from executing."""


@dataclass(frozen=True)
class Test:
    """Document a probe and the test results it depends on."""

    description: str
    action: object
    dependencies: tuple = ()


def digest(path):
    """Hash an evidence file without buffering the whole file."""
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1048576), b""):
            h.update(chunk)
    return h.hexdigest()


def timestamp():
    """Return a portable UTC timestamp."""
    return datetime.now(timezone.utc).isoformat()


def json_write(path, document):
    """Replace a run-owned report atomically."""
    temporary = path.with_suffix(".writing")
    temporary.write_text(json.dumps(document, indent=2, allow_nan=False) + "\n", encoding="utf-8")
    temporary.replace(path)


def project_version(root=ROOT):
    """Read the candidate's configured application version."""
    text = (root / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    versions = re.findall(r"(?m)^ProjectVersion=(\S+)\s*$", text)
    if len(versions) != 1:
        raise ValueError("Expected one configured project version")
    return versions[0]


V110_MILESTONES = (*[f"alpha.{number}" for number in range(1, 8)],
                   "beta.1", "beta.2", "rc.1", "rc.2", "")


def includes_v110_milestone(version, milestone):
    """Retain each historical v1.1.0 gate and include all of them for stable."""
    base, _, suffix = version.partition("-")
    return (base == "1.1.0" and suffix in V110_MILESTONES
            and V110_MILESTONES.index(suffix) >= V110_MILESTONES.index(milestone))


def fingerprint_files(root=ROOT):
    """Return the path-to-digest inventory shared by qualification and source staging."""
    paths = [root / "Demo_Amiga_Boing.uproject"]
    # Include the old identity file when verifying an older archived fingerprint.
    legacy_identity = root / "etc-identity.json"
    if legacy_identity.is_file():
        paths.append(legacy_identity)
    preset_schema = root / "docs/preset-library.schema.json"
    if preset_schema.is_file():
        paths.append(preset_schema)
    for folder in ("Source", "Config", "Content/Boing", "Content/__ExternalActors__/Boing",
                   "Content/__ExternalObjects__/Boing", "Audio/Source", "tools"):
        paths.extend(path for path in (root / folder).rglob("*")
                     if path.is_file() and "__pycache__" not in path.parts
                     and not path.relative_to(root).as_posix().startswith("tools/unreal/"))
    return {path.relative_to(root).as_posix(): digest(path) for path in sorted(paths)}


def inventory_fingerprint(files):
    """Hash the inventory with the existing path, delimiter and binary SHA-256 format."""
    h = hashlib.sha256()
    # Use the original Windows path order even when a reviewer extracts the ZIP on Linux.
    for path in sorted(files, key=lambda name: (PureWindowsPath(name), name)):
        h.update(path.encode())
        h.update(b"\0")
        h.update(bytes.fromhex(files[path]))
    return h.hexdigest()


def fingerprint(root=ROOT):
    """Bind qualification to project source, assets, configuration and testing code."""
    return inventory_fingerprint(fingerprint_files(root))


class Run:
    """Own a unique output directory and preserve command transcripts even on failure."""

    def __init__(self, output, version, timeout, args=None):
        self.path = Path(output).resolve()
        self.path.mkdir(parents=True, exist_ok=False)
        self.timeout = timeout
        self.args = args
        self.commands = []
        self.results = {}
        self.cleanup = []
        self.report = {"schema": 1, "run_id": self.path.name, "application_version": version,
                       "started_utc": timestamp(), "host": platform.platform(), "python": platform.python_version(),
                       "profile": args.profile if args else None, "historical_waivers": HISTORICAL_WAIVERS,
                       "project_fingerprint": fingerprint() if args else None}

    def command(self, name, argv, timeout=None, cwd=ROOT, **kwargs):
        """Run one bounded child and record the actual command, output and exit code."""
        path = self.path / f"{len(self.commands):03d}-{name}.txt"
        argv = [str(item) for item in argv]
        limit = self.timeout if timeout is None else timeout
        record = {"argv": argv, "cwd": str(cwd), "log": path.name, "returncode": None,
                  "timed_out": False, "timeout_seconds": limit, "started_utc": timestamp()}
        self.commands.append(record)
        started = time.monotonic()
        with path.open("xb") as stream:
            try:
                process = subprocess.Popen(argv, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT, **kwargs)
                try:
                    record["returncode"] = process.wait(timeout=limit)
                except (subprocess.TimeoutExpired, KeyboardInterrupt):
                    stop_command(process)
                    record["returncode"] = process.returncode
                    raise
            except subprocess.TimeoutExpired as error:
                record["timed_out"] = True
                raise RuntimeError(f"{name} timed out after {limit} seconds") from error
            except FileNotFoundError as error:
                raise Blocked(f"Executable unavailable: {argv[0]}") from error
            finally:
                record["seconds"] = round(time.monotonic() - started, 3)
        if record["returncode"] != 0:
            raise RuntimeError(f"{name} exited with code {record['returncode']}. See {path.name}")
        return path

    def save(self, final=False):
        """Persist progress and hash the completed run's evidence."""
        self.report["results"] = self.results
        self.report["qualified"] = final and not self.report.get("cleanup_errors") and list(self.results) == list(PROFILES["release"]) and all(
            satisfied(name, item) for name, item in self.results.items()) and self.report["profile"] == "release"
        if final:
            self.report["finished_utc"] = timestamp()
            if self.args and fingerprint() != self.report["project_fingerprint"]:
                self.report["qualified"] = False
                self.report["integrity_error"] = "Project files changed during qualification"
            self.report["evidence"] = {
                path.relative_to(self.path).as_posix(): {"size": path.stat().st_size, "sha256": digest(path)}
                for path in sorted(self.path.rglob("*")) if path.is_file()
                and path.name not in {"report.json", "summary.txt", "report.writing"}
            }
            (self.path / "summary.txt").write_text("\n".join(
                f"{name:<14} {item['status']:<10} {item.get('reason', '')}" for name, item in self.results.items())
                + "\n", encoding="utf-8")
        json_write(self.path / "report.json", self.report)


def order(definitions, selection):
    """Expand prerequisites once in topological order and reject cyclic definitions."""
    visited, active, result = set(), set(), []

    def visit(name):
        """Traverse the dependencies for one test."""
        if name in active or name not in definitions:
            raise ValueError(f"Unknown or cyclic qualification test: {name}")
        if name in visited:
            return
        active.add(name)
        for dependency in definitions[name].dependencies:
            visit(dependency)
        active.remove(name)
        visited.add(name)
        result.append(name)

    for name in selection:
        visit(name)
    return result


def stop_command(process):
    """Stop a still-running command and its Windows child processes."""
    if process.poll() is not None:
        return
    if os.name == "nt":
        subprocess.run(["taskkill", "/PID", str(process.pid), "/T", "/F"],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10, check=False)
    if process.poll() is None:
        process.kill()
    process.wait(timeout=10)


def satisfied(name, result):
    """Apply current release authority. Current qualification checks require a pass."""
    return result.get("status") == "PASS" and not result.get("waiver")


def execute(run, definitions, selection):
    """Execute each selected test, isolating failure and blocking its dependants."""
    names = order(definitions, selection)
    run.results = {name: {"status": "NOT TESTED"} for name in names}
    run.save()
    try:
        for name in names:
            definition = definitions[name]
            begin = len(run.commands)
            print(f"[RUN] {name} | {definition.description}", flush=True)
            try:
                dependencies = [dep for dep in definition.dependencies if not satisfied(dep, run.results[dep])]
                if dependencies:
                    raise Blocked(f"Unmet dependencies: {', '.join(dependencies)}")
                details = definition.action(run)
                item = {"status": "PASS", "details": details or {}}
            except Blocked as error:
                item = {"status": "BLOCKED", "reason": str(error)}
            except Exception as error:
                item = {"status": "FAIL", "reason": str(error), "error_type": type(error).__name__}
            item.update(commands=run.commands[begin:], observed_utc=timestamp())
            run.results[name] = item
            run.save()
            print(f"[{item['status']}] {name} {item.get('reason', '')}", flush=True)
    finally:
        while run.cleanup:
            cleanup = run.cleanup.pop()
            try:
                cleanup()
            except Exception as error:
                run.report.setdefault("cleanup_errors", []).append(str(error))
        run.save(final=True)
    return run.results


def validate_release(path, version, root=ROOT):
    """Require a complete current Release run and validate all of its recorded evidence."""
    from tools.boing_qualification_checks import RELEASE_ARTIFACTS

    path = Path(path).resolve()
    report = json.loads(path.read_text(encoding="utf-8"))
    results = report.get("results", {})
    if (report.get("schema") != 1 or report.get("profile") != "release" or report.get("cleanup_errors")
            or report.get("qualified") is not True or report.get("application_version") != version
            or set(results) != set(PROFILES["release"]) or not report.get("finished_utc")
            or any(not satisfied(name, results[name]) for name in PROFILES["release"])):
        raise ValueError("Incomplete or unsuccessful Release qualification")
    if project_version(root) != version or report.get("project_fingerprint") != fingerprint(root):
        raise ValueError("Release qualification refers to a different project revision or version")
    if report.get("historical_waivers") != list(HISTORICAL_WAIVERS):
        raise ValueError("Historical conditional acceptance must retain its authority and original status")
    evidence = report.get("evidence", {})
    if not RELEASE_ARTIFACTS <= evidence.keys():
        raise ValueError("Release qualification lacks required captured evidence")
    for name, record in evidence.items():
        relative = PurePosixPath(name)
        if relative.is_absolute() or relative.as_posix() != name or ".." in relative.parts or "\\" in name or ":" in name:
            raise ValueError(f"Invalid qualification evidence path: {name}")
        file = (path.parent / name).resolve()
        if (not file.is_relative_to(path.parent) or not file.is_file()
                or file.stat().st_size != record["size"] or digest(file) != record["sha256"]):
            raise ValueError(f"Invalid qualification evidence: {name}")
    strict = json.loads((path.parent / "strict.json").read_text(encoding="utf-8-sig"))
    if not strict.get("success") or not strict.get("result", {}).get("qualified") or (
            strict["result"].get("counts") != {"pass": 6, "fail": 0, "skip": 0}):
        raise ValueError("Strict Unreal qualification evidence is invalid")
    soak = results["soak"].get("details", {})
    if (any(float(soak.get(field, 0)) < 1800 for field in ("wall_seconds", "simulated_seconds"))
            or soak.get("out_of_bounds") != 0 or soak.get("dropped_seconds") != 0
            or soak.get("audio_buffer_warnings") != [] or len(soak.get("impacts", {})) != 6):
        raise ValueError("The Release report lacks a completed 30-minute live soak")
    if version in {"1.1.0-alpha.3", "1.1.0-alpha.4"}:
        names = {
            "multi-soak/soak.json", "multi-soak/resources.csv", "multi-soak/unreal.log",
            "multi-soak/launch.json", "multi-soak/input-library.json", "multi-audible/gameplay-audio.mp4",
            "multi-audible/pair-audio.json", "multi-audible/waveform.png", "multi-performance-1.csv",
            "multi-extended-1.txt",
        }
        multi = soak.get("multi_ball", {})
        if (not names <= evidence.keys()
                or any(float(multi.get(field, 0)) < 1800 for field in ("wall_seconds", "simulated_seconds"))
                or any(multi.get(key) != 0 for key in ("rejected_steps", "rejected_frames", "overlaps",
                       "out_of_bounds", "dropped_seconds")) or multi.get("audio_buffer_warnings") != []
                or multi.get("pair_impacts", 0) <= 0 or multi.get("balls", 0) <= 1
                or len(multi.get("impacts", {})) != 6
                or results["audible"].get("details", {}).get("sphere_pairs", {}).get("matched_pair_impacts", 0) <= 0):
            raise ValueError("Alpha.3 Release lacks independently measured multi-ball qualification")
    if version == "1.1.0-alpha.4":
        fixture = json.loads((path.parent / "multi-soak/input-library.json").read_text(encoding="utf-8-sig"))
        working = fixture.get("working", {})
        timings = results["runtime"].get("details", {}).get("custom_rooms", {})
        if (set(timings) != {"1", "4", "8"} or fixture.get("version") != 4
                or working.get("room", {}).get("size_cm") == [1219.2] * 3
                or len(working.get("lighting", {}).get("lights", [])) < 2
                or working.get("lighting", {}).get("authored", True)
                or working.get("surfaces", [{}])[0].get("reflection", 0) <= 0):
            raise ValueError("Alpha.4 Release lacks a customized live soak and runtime scaling measurements")
    if includes_v110_milestone(version, "alpha.6"):
        from tools.boing_alpha6_audio import BANKS, verify_evidence

        multi = soak.get("multi_ball", {})
        required = {"multi-soak/soak.json", "multi-soak/resources.csv", "multi-soak/unreal.log",
                    "multi-soak/input-library.json", "visual/education/trials.json", "runtime/Christmas-Ornaments.json",
                    "runtime/education.json", "runtime/legacy-christmas-alpha6.json"}
        required.update(f"alpha6-audio/{name}/{file}" for name in (*BANKS, "override") for file in
                        ("matched-audio.json", "unreal.log", "speaker-loopback.wav", "gameplay-audio.mp4",
                         "av-capture.json", "waveform.png"))
        profiles = results["audible"].get("details", {}).get("profiles")
        if (not required <= evidence.keys() or not multi.get("education", {}).get("peak_trajectory_points")
                or any(float(multi.get(field, 0)) < 1800 for field in ("wall_seconds", "simulated_seconds"))
                or any(multi.get(key) != 0 for key in ("rejected_steps", "rejected_frames", "overlaps",
                       "out_of_bounds", "dropped_seconds")) or multi.get("audio_buffer_warnings") != []
                or len(multi.get("impacts", {})) != 6 or multi.get("pair_impacts", 0) <= 0
                or multi.get("balls") != 4 or multi.get("maximum_observed_active_voices", 0) not in range(1, 7)
                or results["visual"].get("details", {}).get("education", {}).get("native_captures") != 10
                or len(results["performance"].get("details", {}).get("education", {})) != 6
                or not profiles or profiles != verify_evidence(path.parent / "alpha6-audio")):
            raise ValueError("Alpha.6 Release lacks qualified education, customized soak or audible profile evidence")
    if includes_v110_milestone(version, "alpha.7"):
        graphics = results["performance"].get("details", {}).get("graphics_quality", {})
        groups = {f"{scene}-{size}" for scene in ("modern", "metallic") for size in ("1080p", "2160p")}
        if (set(graphics) != groups or not {"performance/alpha7-quality.json"} <= evidence.keys()
                or any(set(group) != {"Low", "Medium", "High", "Ultra"}
                       or any(len(record["trials"]) != 2 for record in group.values())
                       for group in graphics.values())):
            raise ValueError("Alpha.7 Release lacks repeated native graphics quality comparisons")
    if includes_v110_milestone(version, "beta.1"):
        from tools.boing_qualification_soak import verify_screensaver_evidence

        names = {f"screensaver-soak/{name}" for name in ("unreal.log", "resources.csv", "soak.json", "launch.json")}
        if (not names <= evidence.keys()
                or soak.get("screensaver") != verify_screensaver_evidence(path.parent / "screensaver-soak", 1800, version)):
            raise ValueError("Beta.1 Release lacks a verified 30-minute live screensaver soak")
    return report


def exit_code(run):
    """Return zero for passing checks, one for failures and two for unmet prerequisites."""
    statuses = {item["status"] for item in run.results.values()}
    if "FAIL" in statuses or run.report.get("integrity_error") or run.report.get("cleanup_errors"):
        return 1
    if statuses - {"PASS"} or (run.report.get("profile") == "release" and not run.report["qualified"]):
        return 2
    return 0


def main(argv=None):
    """Parse a reproducible qualification invocation and produce its reports."""
    from tools.boing_qualification_checks import definitions

    registry = definitions()
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--profile", type=str.lower, choices=tuple(PROFILES))
    group.add_argument("--test", action="append")
    group.add_argument("--list", action="store_true")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--timeout", type=float, default=120)
    parser.add_argument("--soak-seconds", type=int, default=1800)
    existing_soak = parser.add_mutually_exclusive_group()
    existing_soak.add_argument("--soak-evidence", type=Path)
    existing_soak.add_argument("--adopt-soaks-from", type=Path,
        help="Use hash-verified paired soak data from the same compiled runtime")
    parser.add_argument("--engine", type=Path)
    parser.add_argument("--start-editor", action="store_true",
                        help="Launch and later close an owned editor when none is running")
    parser.add_argument("--cxx", action="append", help="Select a C++ compiler. Repeat to test multiple toolchains")
    parser.add_argument("--remote-cli", type=Path, default=ROOT / "Unreal-Remote-CLI-v1.0.0/ue_remote.py")
    args = parser.parse_args(argv)
    if args.list:
        for name, tests in PROFILES.items():
            print(f"{name}: {', '.join(order(registry, tests))}")
        for name, test in registry.items():
            print(f"{name}: {test.description}")
        return 0
    if not math.isfinite(args.timeout) or args.timeout <= 0 or args.soak_seconds <= 0:
        parser.error("Timeout and soak duration must be positive and finite")
    if not args.test:
        args.profile = args.profile or "quick"
    if args.profile == "release" and args.soak_seconds < 1800:
        parser.error("Release qualification requires at least 1800 seconds of live gameplay")
    if args.profile == "release" and includes_v110_milestone(project_version(), "alpha.6"):
        # Begin the mandatory live sessions only after the release preflight passes.
        soak = registry["soak"]
        registry["soak"] = Test(soak.description, soak.action,
                                tuple(name for name in PROFILES["release"] if name != "soak"))
    try:
        selected = order(registry, args.test or PROFILES[args.profile])
        output = args.output or ROOT / "Saved/Qualification" / (
            datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ") + "-" + uuid4().hex[:10])
        run = Run(output, project_version(), args.timeout, args)
    except (ValueError, FileExistsError) as error:
        parser.error(str(error))
    print(f"Qualification evidence: {run.path}", flush=True)
    try:
        execute(run, registry, selected)
    except KeyboardInterrupt:
        return 130
    return exit_code(run)


if __name__ == "__main__":
    raise SystemExit(main())
