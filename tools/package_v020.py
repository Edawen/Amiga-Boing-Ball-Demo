# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Stage and verify Edward Teach Computing Amiga Boing source releases.

Explicit evidence paths keep draft captures out of the candidate. The current
candidate survives validation errors because promotion is the last operation.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import struct
import sys
import tempfile
import zipfile
import zlib


ROOT = Path(__file__).resolve().parents[1]
if __package__ in (None, ""):
    sys.path.insert(0, str(ROOT))
RELEASE = "Amiga-Boing-v0.2.0"
MAP = "/Game/Boing/Maps/L_Boing"
MANIFEST = "RELEASE_MANIFEST.json"
ALPHA1 = "1.1.0-alpha.1"
ALPHA2 = "1.1.0-alpha.2"
ALPHA3 = "1.1.0-alpha.3"
ALPHA4 = "1.1.0-alpha.4"
ALPHA5 = "1.1.0-alpha.5"
ALPHA6 = "1.1.0-alpha.6"
ALPHA7 = "1.1.0-alpha.7"
BETA1 = "1.1.0-beta.1"
BETA2 = "1.1.0-beta.2"
RC1 = "1.1.0-rc.1"
RC2 = "1.1.0-rc.2"
STABLE = "1.1.0"
RC2_DOCS = ("docs/V110_RC2_ACCEPTANCE_CHECKLIST.md", "docs/MAINTENANCE_POLICY.md",
            "docs/V110_STABLE_RELEASE_PLAN.md")
RELEASE_VERSIONS = ("0.2.0", "0.3.0", "0.4.0", "0.5.0", "0.6.0", "0.7.0", "0.8.0", "0.9.0", "1.0.0",
                    ALPHA1, ALPHA2, ALPHA3, ALPHA4, ALPHA5, ALPHA6, ALPHA7, BETA1, BETA2, RC1, RC2, STABLE)
PAIR_VERSIONS = {"0.9.0", "1.0.0"}
PORTABLE_VERSIONS = {*PAIR_VERSIONS, ALPHA1, ALPHA2, ALPHA3, ALPHA4, ALPHA5, ALPHA6, ALPHA7, BETA1, BETA2, RC1, RC2, STABLE}
QUALIFIED_VERSIONS = {"0.8.0", *PORTABLE_VERSIONS}
ALPHA6_AUDIO_SOURCES = ("Audio/Source/impact_profiles.json",) + tuple(
    f"Audio/Source/SW_Boing{bank}{kind}.wav" for bank in ("Retro", "Soft", "Metallic", "Bells")
    for kind in ("Floor", "Wall", "Ceiling", "Pair", "Front"))
ALPHA6_REVIEW_FILES = {
    "cooked-build.txt", "cooked-runtime.json", "visualization-ui-1080p.png", "visualization-ui-2160p.png",
    "audio-ui-1080p.png", "audio-ui-2160p.png", "cooked-laboratory-1080p.png", "cooked-laboratory-2160p.png",
}
ALPHA7_REVIEW_FILES = {
    "cooked-build.txt", "cooked-runtime.json", "benchmark-example.json", "benchmark-example.csv",
    *(f"{category}-{size}.png" for category in ("clean", "interface", "benchmarks", "display")
      for size in ("1080p", "2160p")),
}
BETA1_REVIEW_FILES = {
    "cooked-build.txt", "cooked-runtime.json", "playlist.json", "playlist-transitions.mp4",
    *(f"{category}-{size}.png" for category in ("screensaver", "playlist") for size in ("1080p", "2160p")),
}
BETA1_COOKED_CHECKS = {
    "manual_activation", "idle_activation", "input_dismissal", "hidden_interface_and_cursor",
    "temporary_audio", "temporary_display", "fps_limit", "sequential", "randomized", "entry_durations",
    "missing_reference", "runtime_restoration", "persistence", "playlist_transfer",
}
BETA2_USABILITY_CAPTURES = {
    f"{view}-{label}.png": size
    for view in ("categories", "benchmarks", "trajectories", "telemetry")
    for label, size in (("1080p", (1920, 1080)), ("2160p", (3840, 2160)))
}
BETA2_DISTRIBUTION_DOCS = (
    "LICENSE", "NOTICE", "THIRD_PARTY_NOTICES.md", "ASSET_PROVENANCE.md", "EULA.txt",
    "RESUME_DEVELOPMENT.md", "TRADEMARKS.md", "installer/README.md",
    "installer/Amiga-Boing.iss", "installer/Build-Installer.ps1",
    *(f"docs/gallery/{demo}.png" for demo in ("christmas-ornaments", "classic-amiga", "color-spectrum",
                                              "metallic-showcase", "modern-original", "physics-laboratory")),
)
STANDALONE_EVIDENCE = ("development.json", "shipping-1080p.json", "shipping-2160p.json",
                       "shipping-audio.json", "shipping-soak.json", "shipping-controls.json",
                       "development-build.txt", "shipping-build.txt", "shipping-1080p.png", "shipping-2160p.png",
                       "shipping-loopback.wav")
DOCUMENTS = (
    "DESIGN", "ARCHITECTURE", "SCENE_CONSTRUCTION", "DEVELOPER_GUIDE", "TEST_PLAN",
    "TEST_RESULTS", "KNOWN_ISSUES", "RELEASE_PACKAGING", "BALL_GEOMETRY",
    "CHECKERBOARD_MATERIAL", "LIGHTING", "VISUAL_COMPARISON", "V020_ACCEPTANCE_CHECKLIST",
)
REQUIRED = (
    "Demo_Amiga_Boing.uproject", "Config/DefaultEngine.ini",
    "README.md", "AGENTS.md", "CHANGELOG.md", "HANDOFF.md", "TODO.md", "tools/boing_scene.py",
    "tools/test_boing_scene_source.py", "tools/test_package_v020.py", "tools/package_v020.py",
    "Content/Boing/Maps/L_Boing.umap", "Content/Boing/Meshes/SM_BoingBall_UV128.uasset",
    "tools/boing_uv_sphere.py", "tools/import_boing_sphere.py",
    "Content/Boing/Materials/M_RoomGrid.uasset",
    "Content/Boing/Materials/M_BoingBall_Checkerboard.uasset",
    *(f"docs/{name}.md" for name in DOCUMENTS),
)
SCREENSHOTS = {
    "editor": (1920, 1080), "gameplay": (1920, 1080),
    "gameplay-4k": (3840, 2160), "rotation": (1920, 1080),
    "north": (1920, 1080), "south": (1920, 1080), "seam": (1920, 1080),
    "grain-baseline-a": (1920, 1080), "grain-baseline-b": (1920, 1080),
    "grain-release-a": (1920, 1080), "grain-release-b": (1920, 1080),
}
ANIMATION_SCREENSHOTS = {name: SCREENSHOTS[name] for name in ("editor", "gameplay", "gameplay-4k", "rotation")}
CONTROLS_SCREENSHOTS = {
    **ANIMATION_SCREENSHOTS, "controls": (1920, 1080), "controls-4k": (3840, 2160),
    "diagnostics": (1920, 1080),
}
CONTROLS_REPORTS = (
    "playback.txt", "automation.txt", "controls.json", "performance.json", "soak.json",
    "startup-observed.json", "envelope.json", "preservation.json",
    "visible-1080.csv", "hidden-1080.csv", "visible-4k.csv", "hidden-4k.csv",
    "matched-visible-4k.csv", "matched-hidden-4k.csv", "matched-diagnostics-4k.csv",
)
CONTROLS_DOCS = tuple(f"docs/{name}.md" for name in (
    "V050_ACCEPTANCE_CHECKLIST", "USER_INTERFACE", "DEMONSTRATION_CONTROLS", "INPUT_BINDINGS", "SETTINGS", "DIAGNOSTICS"))
AUDIO_DOCS = tuple(f"docs/{name}.md" for name in (
    "V060_ACCEPTANCE_CHECKLIST", "AUDIO_ARCHITECTURE", "SOUND_SYNTHESIS", "COLLISION_AUDIO_EVENTS", "AUDIO_CONTROLS"))
AUDIO_SOURCES = tuple(f"Audio/Source/SW_Boing{name}.wav" for name in ("Floor", "Wall", "Ceiling"))
AUDIO_REPORTS = (
    "collision.txt", "solver-equivalence.txt", "playback.txt", "automation.txt", "audio-verification.json",
    "audio-live.json", "performance.json", "soak.json", "preservation.json", "audio-enabled.csv", "audio-muted.csv",
    "speaker-loopback.wav", "demo.mp4", "waveform.png", "av-capture.json", "collision-trace.txt", "envelope.json",
)
PERFORMANCE_DOCS = tuple(f"docs/{name}.md" for name in (
    "V070_ACCEPTANCE_CHECKLIST", "PERFORMANCE_ARCHITECTURE", "PROFILING_METHODS",
    "PERFORMANCE_BASELINE", "OPTIMIZATION_RESULTS", "AUDIO_LATENCY", "MEMORY_AND_RESOURCES",
))
PERFORMANCE_REPORTS = (
    "environment.json", "benchmark-summary.json", "accepted-stats.csv", "accepted-threads.csv",
    "candidate-stats.csv", "candidate-threads.csv", "audio-latency.json", "mixer-accepted.txt",
    "mixer-final.txt", "soak.json", "soak-memory.csv", "resource-cycles.csv",
    "solver-equivalence.txt", "solver-performance.txt", "playback.txt", "collision.txt",
    "automation.txt", "preservation.json", "external-evidence.json", "visual-comparison.json",
    "accepted-gpu-graphics.csv", "candidate-gpu-graphics.csv", "candidate-boing-timing.csv",
    "candidate-audiomixer-timing.csv", "profile-summary.json", "visual-comparison.png",
    "current-waveform.png", "current-gameplay.mp4",
    "current-speaker-loopback.wav", "accepted-speaker-loopback.wav",
    "accepted-av-capture.json", "current-av-capture.json", "audio-enabled.json", "envelope.json",
    "startup.json", "runtime-controls.json", "first-audio-assets.json", "resource-breakdown.txt",
)
PERFORMANCE_IMAGES = {
    "ultra-baseline-fixed.png": (3840, 2160),
    "ultra-candidate-fixed.png": (3840, 2160),
    "low-candidate-fixed.png": (3840, 2160),
    "audio-section-4k.png": (3840, 2160),
}
PERFORMANCE_TRIAL_FOLDERS = (
    "baseline-fixed", "final-fixed", "reference-1024", "moving", "moving-retest",
    "presets", "ui", "audio-overhead", "gpu-screening",
)
AUTOMATION_DOCS = tuple(f"docs/{name}.md" for name in (
    "TESTING_ARCHITECTURE", "QUALIFICATION_PROFILES", "AUTOMATED_TESTING",
    "VISUAL_REGRESSION_TESTING", "PERFORMANCE_REGRESSION_TESTING", "TEST_REPORT_FORMAT",
    "RELEASE_ACCEPTANCE_GATE", "V080_ACCEPTANCE_CHECKLIST",
))
ANIMATION_FILES = (
    "Source/Demo_Amiga_Boing/BoingSimulation.h", "Source/Demo_Amiga_Boing/BoingSimulation.cpp",
    "Source/Demo_Amiga_Boing/BoingWorldSubsystem.h", "Source/Demo_Amiga_Boing/BoingWorldSubsystem.cpp",
    "Source/Demo_Amiga_Boing/BoingGameMode.h", "Source/Demo_Amiga_Boing/BoingGameMode.cpp",
    "tools/test_boing_simulation.cpp", "tools/verify_boing_pie.py",
    *(f"docs/{name}.md" for name in ("V030_ACCEPTANCE_CHECKLIST", "PHYSICS_DESIGN", "COLLISION_DETECTION",
                                     "SIMULATION_TIMING", "BALL_ROTATION")),
)
ANIMATION_EVIDENCE = {
    "build": "build.json", "build_log": "build.log", "simulation": "simulation.txt",
    "python_tests": "python-tests.txt", "pie_log": "pie.txt",
}
ANIMATION_TRANSCRIPTS = {"build.log", "simulation.txt", "python-tests.txt", "pie.txt"}
RENDERING_FILES = (
    "Content/Boing/Materials/M_BoingFloor.uasset", "Content/Boing/Materials/MI_BoingFloor.uasset",
    "Content/Boing/Materials/M_BoingSurround.uasset",
    "tools/boing_advanced_rendering.py", "tools/boing_render_capture.py", "tools/boing_floor_reflection.py",
    "tools/boing_render_pose.py", "tools/measure_boing_rendering.py", "tools/measure_boing_temporal.ps1",
    "tools/boing_render_sequence.py", "tools/measure_boing_sequences.py",
    *(f"docs/{name}.md" for name in ("V040_ACCEPTANCE_CHECKLIST", "RENDERING_ARCHITECTURE",
                                     "GLOBAL_ILLUMINATION", "SHADOWS_AND_REFLECTIONS",
                                     "CAMERA_COMPOSITION", "RENDERING_BENCHMARKS")),
)
RENDERING_IMAGES = {
    **{f"{label}-{width}x{height}-{frame:02}.png": (width, height)
       for label in ("baseline", "comparison-baseline", "comparison-candidate")
       for width, height in ((1920, 1080), (3840, 2160))
       for frame in range(1, 5)},
    **{f"{label}-1920x1080-02.png": (1920, 1080)
       for label in ("hardware-lumen", "software-lumen", "raytraced-shadows",
                     "temporal-aa", "screen-space-reflections", "path-tracer")},
    "reflection-left.png": (1920, 1080),
    "reflection-right.png": (1920, 1080),
}
RENDERING_REPORTS = (
    "baseline-renderer.json", "final-renderer.json", "camera-result.json", "performance.json", "temporal.json",
    "hardware.json", "source-preservation.json", "reflection-measurement.json",
    "release-pose-a.json", "release-pose-b.json", "matched-candidate-pose.json",
    "soak-result.json", "baseline-1920x1080.csv", "baseline-3840x2160.csv",
    "comparison-baseline-1920x1080.csv", "comparison-baseline-3840x2160.csv",
    "comparison-candidate-1920x1080.csv", "comparison-candidate-3840x2160.csv",
    "final-1920x1080.csv", "final-3840x2160.csv",
)
CORRECTION_IMAGES = {
    "original-fixed.png": (3840, 2160),
    "corrected-fixed.png": (3840, 2160),
    "moving-shadow-contact.png": (3840, 2160),
    "moving-shadow-trace.png": (1600, 480),
    "original-gi-off.png": (3840, 2160),
    "corrected-gi-off.png": (3840, 2160),
    "taa-review.png": (1440, 670),
    "path-tracer-512.png": (1920, 1080),
    "path-tracer-1024.png": (1920, 1080),
}
CORRECTION_REPORTS = (
    "capture-settings.json", "trial-metrics.json", "sequence-metrics.json",
    "motion-trials-1080.json", "taa-4k-screening.json", "preservation-after.json",
    "renderer-state.json", "startup.json", "envelope.json",
    "performance.json", "renderer-1920x1080.csv", "renderer-3840x2160.csv", "soak-result.json",
)
CORRECTION_VIDEO = "moving-shadow-comparison.mp4"
SENSITIVE = re.compile(
    r"(?im)^\s*(?:securitytoken|password|secret|apikey|access_token)\s*="
    r"|-----BEGIN [A-Z ]*PRIVATE KEY-----"
)


def file_record(path, data):
    """Describe a manifest member using its canonical POSIX path and bytes."""
    return {"path": path, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def verify_archive(archive, version="0.2.0", *, archive_name=None):
    """Verify ZIP CRC, canonical member names, manifest coverage and each digest."""
    with zipfile.ZipFile(archive) as zipped:
        if zipped.testzip() is not None:
            raise ValueError("ZIP integrity check failed")
        prefix = (archive_name or f"Amiga-Boing-v{version}") + "/"
        names = zipped.namelist()
        if len({name.casefold() for name in names}) != len(names):
            raise ValueError("Duplicate ZIP members")
        for member in zipped.infolist():
            name = member.orig_filename
            path = PurePosixPath(name)
            if ("\\" in name or not name.startswith(prefix) or name != path.as_posix()
                    or ".." in path.parts or ":" in name):
                raise ValueError(f"Invalid archive path: {name}")
        manifest = json.loads(zipped.read(prefix + MANIFEST))
        entries = manifest["files"]
        paths = [entry["path"] for entry in entries]
        if (manifest["version"] != version or MANIFEST in paths
                or len(set(paths)) != len(paths)
                or {prefix + path for path in paths} != set(names) - {prefix + MANIFEST}):
            raise ValueError("Manifest coverage mismatch")
        for entry in entries:
            path = entry["path"]
            if entry != file_record(path, zipped.read(prefix + path)):
                raise ValueError(f"Manifest mismatch: {path}")
        return len(names)


def verify_png(shot, size):
    """Check PNG signature, expected dimensions, chunk bounds, CRCs and terminator."""
    data = shot.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"Invalid PNG signature: {shot}")
    offset = 8
    has_pixels = False
    while offset + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, offset)
        end = offset + 12 + length
        if end > len(data):
            break
        payload = data[offset + 8:end - 4]
        crc, = struct.unpack_from(">I", data, end - 4)
        if crc != zlib.crc32(kind + payload):
            raise ValueError(f"Invalid PNG chunk CRC: {shot}")
        if offset == 8 and (kind != b"IHDR" or length != 13 or struct.unpack_from(">II", payload) != size):
            raise ValueError(f"Invalid PNG dimensions: {shot}")
        if kind == b"IDAT" and length:
            has_pixels = True
        if kind == b"IEND" and length == 0 and has_pixels and end == len(data):
            return
        offset = end
    raise ValueError(f"Incomplete PNG: {shot}")


def read_transcript(path):
    """Read UTF-8 logs and the BOM-marked UTF-16 emitted by Windows PowerShell."""
    data = path.read_bytes()
    return data.decode("utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig")


def add_animation_evidence(args, inputs):
    """Require successful Unreal compilation and separate native and live test evidence."""
    report = json.loads(args.build.read_text(encoding="utf-8-sig"))
    build = report.get("result", {})
    if report.get("success") is not True or build.get("build_succeeded") is not True or build.get("exit_code") != 0:
        raise ValueError("Supply a successful Unreal Remote CLI build report")
    if not re.search(r"(?m)^Result: Succeeded\s*$", read_transcript(args.build_log)):
        raise ValueError("Supply the successful Unreal Build Tool transcript")
    python_tests = read_transcript(args.python_tests)
    if not re.search(r"(?m)^Ran [1-9]\d* tests? in .+\n\s*OK\s*$", python_tests):
        raise ValueError("Supply the successful Python regression transcript")
    simulation = read_transcript(args.simulation)
    if "samples=72000" not in simulation or "5 native simulation suites passed" not in simulation:
        raise ValueError("Supply the successful native simulation runner output")
    pie = read_transcript(args.pie_log)
    sessions = re.findall(r"phase=(begin|end) simulated_s=(\d+(?:\.\d+)?)", pie)
    ended = re.findall(
        r"phase=end simulated_s=(\d+(?:\.\d+)?)[^\n]* "
        r"impacts=\(-X:(\d+),\+X:(\d+),-Y:(\d+),\+Y:(\d+),floor:(\d+),ceiling:(\d+)\) "
        r"presented=(\d+) out_of_bounds=(\d+) max_position_error_cm=(\d+(?:\.\d+)?)", pie,
    )
    if (sum(phase == "begin" and float(elapsed) == 0 for phase, elapsed in sessions) < 2
            or not any(float(row[0]) >= 600 and all(int(hit) > 0 for hit in row[1:7])
                       and int(row[7]) > 1 and int(row[8]) == 0 and float(row[9]) <= 1e-4 for row in ended)
            or "phase=error" in pie):
        raise ValueError("Supply the successful 10-minute PIE run and subsequent reset log")
    for field, name in ANIMATION_EVIDENCE.items():
        inputs[f"docs/evidence/{name}"] = getattr(args, field)


def add_rendering_evidence(folder, inputs):
    """Stage known renderer evidence and require the controlled comparison dimensions."""
    for name, size in RENDERING_IMAGES.items():
        image = folder / name
        verify_png(image, size)
        inputs[f"docs/evidence/rendering/{name}"] = image
    performance = json.loads((folder / "performance.json").read_text(encoding="utf-8-sig"))
    for resolution in ("1920x1080", "3840x2160"):
        for label in ("baseline", "comparison-baseline", "comparison-candidate", "final"):
            result = performance[f"{label}-{resolution}"]
            if result["frames"] < 250 or result["average_fps"] <= 0 or result["p95_frame_ms"] <= 0:
                raise ValueError(f"Missing valid {label} timing at {resolution}")
    for name in RENDERING_REPORTS:
        inputs[f"docs/evidence/rendering/{name}"] = folder / name
    corrections = folder / "corrections"
    prefix = "docs/evidence/rendering/corrections/"
    reports = json.loads((corrections / "capture-settings.json").read_text(encoding="utf-8"))
    for label in ("original", "corrected"):
        for sequence in ("fixed", "motion-a", "motion-b"):
            name = f"{label}-4k-{sequence}"
            capture = reports["capture"][name]
            frames = [shot["engine_frame"] for shot in capture["shots"]]
            if (capture["viewport"] != [3840, 2160] or len(frames) < 30
                    or frames != list(range(frames[0], frames[0] + len(frames)))):
                raise ValueError(f"Missing consecutive native 4K evidence for {name}")
    if reports["video"]["nb_read_frames"] != "120":
        raise ValueError("The matched motion reel must carry all 120 frames")
    for name, size in CORRECTION_IMAGES.items():
        image = corrections / name
        verify_png(image, size)
        inputs[prefix + name] = image
    timing = json.loads((corrections / "performance.json").read_text(encoding="utf-8-sig"))
    for resolution in ("1920x1080", "3840x2160"):
        result = timing[f"renderer-{resolution}"]
        if result["frames"] < 250 or result["average_fps"] <= 0 or result["median_gpu_frame_ms"] <= 0:
            raise ValueError(f"Missing corrective gameplay timing at {resolution}")
    for name in CORRECTION_REPORTS:
        inputs[prefix + name] = corrections / name
    video = corrections / CORRECTION_VIDEO
    with video.open("rb") as stream:
        if stream.read(8)[4:] != b"ftyp":
            raise ValueError("Missing MP4 signature in moving-shadow evidence")
    inputs[prefix + CORRECTION_VIDEO] = video


def add_controls_evidence(folder, inputs):
    """Require live control samples and successful regressions for v0.5.0."""
    playback = read_transcript(folder / "playback.txt")
    automation = read_transcript(folder / "automation.txt")
    if ("Boing playback behavioral tests passed" not in playback
            or any(not re.search(r"Result=\{Success\}.*Path=\{Boing\.Controls\." + test + r"\}", automation)
                   for test in ("Preferences", "PresentationPolicy"))):
        raise ValueError("Supply successful playback and Unreal controls automation transcripts")
    performance = json.loads((folder / "performance.json").read_text(encoding="utf-8-sig"))
    for mode in ("visible-1080", "hidden-1080", "visible-4k", "hidden-4k",
                 "matched-visible-4k", "matched-hidden-4k", "matched-diagnostics-4k"):
        sample = performance[mode]
        if sample["frames"] < 250 or sample["average_fps"] <= 0:
            raise ValueError(f"Missing valid control timing sample for {mode}")
    soak = json.loads((folder / "soak.json").read_text(encoding="utf-8-sig"))
    if soak["simulated_seconds"] < 600 or soak["out_of_bounds"] != 0 or not soak["reset_on_restart"]:
        raise ValueError("Supply a passing ten-minute controls-build soak and reset")
    for name in CONTROLS_REPORTS:
        inputs[f"docs/evidence/controls/{name}"] = folder / name


def add_audio_evidence(folder, inputs):
    """Verify that the v0.6.0 evidence contains recorded audio and current native checks."""
    import wave

    if "Boing collision audio behavioral tests passed" not in read_transcript(folder / "collision.txt"):
        raise ValueError("Supply successful collision audio regression output")
    if "72000 accepted v0.5.0 states matched exactly" not in read_transcript(folder / "solver-equivalence.txt"):
        raise ValueError("Supply the accepted solver equivalence transcript")
    automation = read_transcript(folder / "automation.txt")
    if not re.search(r"Result=\{Success\}.*Path=\{Boing\.Controls\.AudioSettings\}", automation):
        raise ValueError("Supply successful audio settings automation output")
    comparison = json.loads((folder / "audio-verification.json").read_text(encoding="utf-8-sig"))
    if not {"Floor", "Wall", "Ceiling"} <= set(comparison["submitted_by_variant"]):
        raise ValueError("Supply recorded floor, wall and ceiling playback evidence")
    with wave.open(str(folder / "speaker-loopback.wav")) as recording:
        if recording.getnchannels() != 2 or recording.getsampwidth() != 2 or recording.getnframes() < 48000:
            raise ValueError("Invalid recorded speaker output")
    with (folder / "demo.mp4").open("rb") as stream:
        if stream.read(8)[4:] != b"ftyp":
            raise ValueError("Invalid gameplay video")
    verify_png(folder / "waveform.png", (1600, 560))
    for name in AUDIO_REPORTS:
        inputs[f"docs/evidence/audio/{name}"] = folder / name


def add_performance_evidence(folder, inputs):
    """Require current performance data and a continuous 30-minute live gameplay record."""
    soak = json.loads((folder / "soak.json").read_text(encoding="utf-8-sig"))
    if (soak["wall_seconds"] < 1800 or soak["simulated_seconds"] < 1800
            or soak["out_of_bounds"] != 0 or len(soak["impacts"]) != 6
            or min(soak["impacts"].values()) <= 0):
        raise ValueError("Supply a successful continuous 30-minute default gameplay run")
    if "72000 accepted v0.6.0 states matched exactly" not in read_transcript(folder / "solver-equivalence.txt"):
        raise ValueError("Supply a current v0.6.0 state-equivalence transcript")
    verify_png(folder / "current-waveform.png", (1600, 560))
    verify_png(folder / "visual-comparison.png", (1920, 1160))
    with (folder / "current-gameplay.mp4").open("rb") as video:
        if video.read(8)[4:] != b"ftyp":
            raise ValueError("Invalid current gameplay video")
    destination = "docs/evidence/performance"
    for name, size in PERFORMANCE_IMAGES.items():
        verify_png(folder / name, size)
        inputs[f"{destination}/{name}"] = folder / name
    for name in PERFORMANCE_REPORTS:
        inputs[f"{destination}/{name}"] = folder / name
    for group in PERFORMANCE_TRIAL_FOLDERS:
        reference = folder / group
        trials = json.loads((reference / "trials.json").read_text(encoding="utf-8"))
        if not trials:
            raise ValueError(f"Missing performance trials in {group}")
        names = tuple(f"{trial['name']}.csv" for trial in trials)
        if len(set(names)) != len(names):
            raise ValueError(f"Duplicate performance trial name in {group}")
        for name in ("initial.json", "trials.json", *names):
            if not re.fullmatch(r"[A-Za-z0-9_.-]+\.(json|csv)", name):
                raise ValueError(f"Unexpected performance evidence name: {name}")
            inputs[f"{destination}/{group}/{name}"] = reference / name


def project_inputs(root, animation, rendering, version):
    """Enumerate release source, docs, approved assets and configuration."""
    inputs = {name: root / name for name in (*REQUIRED, *(ANIMATION_FILES if animation else ()),
                                            *(RENDERING_FILES if rendering else ()))}
    from tools.boing_identity import uses_legacy_identity

    if uses_legacy_identity(version):
        inputs["etc-identity.json"] = root / "etc-identity.json"
    sources = list((root / "Source").rglob("*.cpp"))
    if not sources:
        raise ValueError("Missing project C++ source")
    for folder, suffixes in (
        ("Config", {".ini"}), ("Source", {".cs", ".h", ".cpp", ".hpp"}),
        ("tools", {".py", ".cpp"}), ("docs", {".md"}),
        ("Content/Boing", {".uasset", ".umap", ".uexp", ".ubulk", ".uptnl"}),
        ("Content/__ExternalActors__/Boing", {".uasset", ".uexp", ".ubulk"}),
        ("Content/__ExternalObjects__/Boing", {".uasset", ".uexp", ".ubulk"}),
    ):
        for source in (root / folder).rglob("*"):
            rel = source.relative_to(root).as_posix()
            if source.is_file() and source.suffix.lower() in suffixes and not (
                rel.startswith(("docs/docs/", "tools/tools/", "tools/unreal/"))
                or source.name == "remote_execution.py"
            ):
                inputs[rel] = source
    return inputs


def stage_project(root, stage, args):
    """Copy allowlisted project files and validate explicitly selected evidence."""
    if args.version in QUALIFIED_VERSIONS:
        stage_qualified_project(root, stage, args)
        return
    animation = args.version in RELEASE_VERSIONS[1:]
    rendering = args.version in RELEASE_VERSIONS[2:]
    controls = args.version in RELEASE_VERSIONS[3:]
    audio = args.version in RELEASE_VERSIONS[4:]
    screenshots = CONTROLS_SCREENSHOTS if controls else ANIMATION_SCREENSHOTS if animation else SCREENSHOTS
    inputs = project_inputs(root, animation, rendering, args.version)
    for name, size in screenshots.items():
        shot = getattr(args, name.replace("-", "_"))
        verify_png(shot, size)
        inputs[f"docs/screenshots/{name}.png"] = shot
    if len({inputs[f"docs/screenshots/{name}.png"].resolve() for name in screenshots}) != len(screenshots):
        raise ValueError("Provide a distinct capture for each evidence role")
    report = json.loads(args.qualification.read_text(encoding="utf-8-sig"))
    result = report.get("result", {})
    checks = {check["name"]: check for check in result.get("checks", [])}
    required_checks = {"editor_connection", "active_level", "startup_maps", "pie_status",
                       "build_environment", "editor_screenshot"}
    if (report.get("success") is not True or result.get("qualified") is not True
            or result.get("counts") != {"pass": 6, "fail": 0, "skip": 0}
            or checks.keys() != required_checks
            or len(result.get("checks", [])) != 6
            or any(check["status"] != "pass" for check in checks.values())
            or checks["active_level"]["detail"].get("level") != MAP
            or checks["active_level"]["detail"].get("dirty_packages") != []
            or checks["active_level"]["detail"].get("actor_count") != (13 if rendering else 12)
            or "BoingBall" not in checks["active_level"]["detail"].get("actors", [])):
        raise ValueError("Supply a passing strict qualification report for the Boing scene")
    inputs["docs/evidence/qualification.json"] = args.qualification
    if animation:
        add_animation_evidence(args, inputs)
    if rendering:
        add_rendering_evidence(args.render_evidence, inputs)
    if controls:
        add_controls_evidence(args.controls_evidence, inputs)
    if audio:
        for name in AUDIO_SOURCES:
            inputs[name] = root / name
        add_audio_evidence(args.audio_evidence, inputs)
    if args.version == "0.7.0":
        inputs["tools/boing_resource_monitor.ps1"] = root / "tools/boing_resource_monitor.ps1"
        add_performance_evidence(args.performance_evidence, inputs)
    copy_inputs(stage, inputs, animation)
    sanitize_configuration(stage)


def copy_inputs(stage, inputs, animation):
    """Copy verified inputs into an owned staging directory."""
    for rel, source in sorted(inputs.items()):
        if not source.is_file():
            raise FileNotFoundError(source)
        target = stage / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        animation_log = animation and Path(rel).parent.as_posix() == "docs/evidence" and Path(rel).name in ANIMATION_TRANSCRIPTS
        performance_log = rel.startswith("docs/evidence/performance/") and Path(rel).suffix == ".txt"
        if animation_log or performance_log:
            target.write_text(read_transcript(source), encoding="utf-8")
        else:
            shutil.copyfile(source, target)


def sanitize_configuration(stage):
    """Preserve the approved startup map and strip local credentials from the copy."""
    engine = stage / "Config/DefaultEngine.ini"
    config = normalized_engine_config(engine.read_text(encoding="utf-8-sig"))
    engine.write_text(config, encoding="utf-8")


def normalized_engine_config(config):
    """Canonicalize the few workstation-only settings excluded from source releases."""
    config = re.sub(r"(?im)^\s*SecurityToken=.*$", "", config)
    config = re.sub(r"(?m)^EditorStartupMap=.*$", f"EditorStartupMap={MAP}.L_Boing", config)
    if f"EditorStartupMap={MAP}.L_Boing" not in config or "GameDefaultMap=None" not in config:
        raise ValueError("Unexpected startup map configuration")
    afs = config.split("[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]", 1)
    if len(afs) == 2:
        section, separator, rest = afs[1].partition("\n[")
        section = re.sub(r"(?m)^(bEnablePlugin|bAllowNetworkConnection)=.*$", r"\1=False", section)
        config = afs[0] + "[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]" + section + separator + rest
    return config


def embed_qualification_evidence(path):
    """Keep portable evidence and inventory generated run data outside the release."""
    relative = PurePosixPath(path)
    return (relative.parts[:2] not in {("soak", "user"), ("multi-soak", "user"), ("screensaver-soak", "user")}
            and relative.suffix.lower() in {".json", ".txt", ".log", ".png", ".csv", ".wav", ".mp4"}
            and not relative.name.endswith("-preferences-before.json")
            and relative.name != "recording-video.mp4")


def stage_qualified_project(root, stage, args):
    """Protect current promotion with structured Release and staging evidence."""
    from tools.qualify_boing import validate_release

    if args.qualification is None:
        raise ValueError("Supply the completed Release profile report")
    report = validate_release(args.qualification, args.version, root)
    validate_visual_review(args.visual_review, report)
    source = args.qualification.resolve().parent
    inputs = project_inputs(root, True, True, args.version)
    for name in (*AUDIO_SOURCES, "tools/boing_resource_monitor.ps1", *AUTOMATION_DOCS):
        inputs[name] = root / name
    inputs["docs/evidence/qualification.json"] = args.qualification
    inputs["docs/evidence/visual-review.json"] = args.visual_review
    for name, rel, size in (
        ("editor", "editor.png", (1920, 1080)),
        ("gameplay", "visual/1080p.png", (1920, 1080)),
        ("gameplay-4k", "visual/2160p.png", (3840, 2160)),
    ):
        verify_png(source / rel, size)
        inputs[f"docs/screenshots/{name}.png"] = source / rel
    external = {}
    for rel, record in report["evidence"].items():
        path = source / rel
        if not embed_qualification_evidence(rel):
            external[rel] = record
            continue
        inputs[f"docs/evidence/run/{rel}"] = path
    if args.version in PAIR_VERSIONS:
        inputs["tools/measure_boing_temporal.ps1"] = root / "tools/measure_boing_temporal.ps1"
        if args.standalone_evidence is None:
            raise ValueError("Supply the current Win64 standalone evidence folder")
        evidence_names = STANDALONE_EVIDENCE if args.version == "0.9.0" else (
            name for name in STANDALONE_EVIDENCE if not name.startswith("development"))
        for name in evidence_names:
            inputs[f"docs/evidence/standalone/{name}"] = args.standalone_evidence / name
    if args.version == ALPHA1:
        inputs["tools/measure_boing_temporal.ps1"] = root / "tools/measure_boing_temporal.ps1"
        inputs["docs/preset-library.schema.json"] = root / "docs/preset-library.schema.json"
        for name, path in alpha1_interface_evidence(args.alpha1_evidence, report).items():
            inputs[f"docs/evidence/alpha1/{name}"] = path
    if args.version == ALPHA2:
        for name in ("docs/preset-library.schema.json", "docs/examples/ornament-materials.json"):
            inputs[name] = root / name
        for name, path in alpha2_material_evidence(args.alpha2_evidence, report).items():
            inputs[f"docs/evidence/alpha2/{name}"] = path
    if args.version == ALPHA3:
        inputs["docs/preset-library.schema.json"] = root / "docs/preset-library.schema.json"
        inputs["docs/examples/ornament-materials.json"] = root / "docs/examples/ornament-materials.json"
        for name, path in alpha3_visual_evidence(args.alpha3_evidence, report).items():
            inputs[f"docs/evidence/alpha3/{name}"] = path
    if args.version == ALPHA4:
        inputs["docs/preset-library.schema.json"] = root / "docs/preset-library.schema.json"
        inputs["docs/examples/ornament-materials.json"] = root / "docs/examples/ornament-materials.json"
        for name, path in alpha4_visual_evidence(args.alpha4_evidence, report).items():
            inputs[f"docs/evidence/alpha4/{name}"] = path
    if args.version == ALPHA5:
        for name in ("docs/preset-library.schema.json", "docs/examples/ornament-materials.json"):
            inputs[name] = root / name
        inputs["docs/examples/Christmas-Ornaments.json"] = source / "runtime/Christmas-Ornaments.json"
        for name, path in alpha5_camera_evidence(args.alpha5_evidence, report, source).items():
            inputs[f"docs/evidence/alpha5/{name}"] = path
    if args.version == ALPHA6:
        for name in (*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json", "docs/examples/ornament-materials.json"):
            inputs[name] = root / name
        inputs["docs/examples/Christmas-Ornaments.json"] = source / "runtime/Christmas-Ornaments.json"
        for name, path in alpha6_education_evidence(args.alpha6_evidence, report, source).items():
            inputs[f"docs/evidence/alpha6/{name}"] = path
    if args.version == ALPHA7:
        for name in (*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json", "docs/examples/ornament-materials.json"):
            inputs[name] = root / name
        inputs["docs/examples/Christmas-Ornaments.json"] = source / "runtime/Christmas-Ornaments.json"
        for name, path in alpha7_runtime_evidence(args.alpha7_evidence, report).items():
            inputs[f"docs/evidence/alpha7/{name}"] = path
    if args.version == BETA1:
        for name in (*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json", "docs/examples/ornament-materials.json"):
            inputs[name] = root / name
        inputs["docs/examples/Christmas-Ornaments.json"] = source / "runtime/Christmas-Ornaments.json"
        for name, path in beta1_runtime_evidence(args.beta1_evidence, report).items():
            inputs[f"docs/evidence/beta1/{name}"] = path
    if args.version in {RC2, STABLE}:
        inputs.update({name: root / name for name in RC2_DOCS})
    if args.version == STABLE:
        inputs["docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md"] = root / "docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md"
    if args.version == RC1:
        inputs["docs/V110_RC1_ACCEPTANCE_CHECKLIST.md"] = root / "docs/V110_RC1_ACCEPTANCE_CHECKLIST.md"
    if args.version in {BETA2, RC1, RC2, STABLE}:
        for name in (*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json", "docs/examples/ornament-materials.json",
                     *BETA2_DISTRIBUTION_DOCS):
            inputs[name] = root / name
        inputs["docs/examples/Christmas-Ornaments.json"] = source / "runtime/Christmas-Ornaments.json"
        for name, path in beta2_usability_evidence(args.beta2_evidence, report).items():
            inputs[f"docs/evidence/beta2/{name}"] = path
    copy_inputs(stage, inputs, False)
    if args.version in PORTABLE_VERSIONS:
        from tools.boing_distribution import prepare_source

        prepare_source(root, stage, report)
    else:
        sanitize_configuration(stage)
    from tools.boing_qualification_checks import ACCEPTED, verified_archive

    archive = verified_archive("0.4.0")
    with zipfile.ZipFile(archive) as original:
        prefix = "Amiga-Boing-v0.4.0/"
        manifest = json.loads(original.read(prefix + MANIFEST))
    waived_evidence = [item for item in manifest["files"]
                       if item["path"].startswith("docs/evidence/rendering/corrections/")]
    if not waived_evidence:
        raise ValueError("The accepted archive has no original rendering waiver evidence")
    (stage / "docs/evidence/external-evidence.json").write_text(
        json.dumps({"run_id": report["run_id"], "files": external,
                    "historical_waivers": {"archive": archive.name, "sha256": ACCEPTED["0.4.0"],
                                           "evidence": waived_evidence}}, indent=2) + "\n", encoding="utf-8")


def validate_visual_review(path, report):
    """Bind manual composition review to the two exact captured screenshots."""
    if path is None or not path.is_file():
        raise ValueError("A manual review of the two candidate captures is required")
    review = json.loads(path.read_text(encoding="utf-8-sig"))
    expected = {name: report["evidence"][name]["sha256"] for name in ("visual/1080p.png", "visual/2160p.png")}
    if (review.get("run_id") != report["run_id"] or review.get("status") != "PASS"
            or review.get("images") != expected or not str(review.get("reviewer", "")).strip()
            or not str(review.get("observations", "")).strip()):
        raise ValueError("Manual visual review does not cover the current candidate captures")


def alpha1_interface_evidence(folder, report):
    """Bind the operational F1 checks and native captures to the qualified revision."""
    if folder is None:
        raise ValueError("Supply alpha.1 interface evidence")
    supplied = folder / "review.json"
    review = json.loads(supplied.read_text(encoding="utf-8-sig"))
    if (review.get("project_fingerprint") != report["project_fingerprint"] or review.get("status") != "PASS"
            or sorted(review.get("scales", [])) != [0.75, 1, 1.5] or not review.get("observations")):
        raise ValueError("Incomplete or stale alpha.1 interface review")
    images = {"controls-1080p.png": (1920, 1080), "controls-4k.png": (3840, 2160),
              "scale-075.png": (1920, 1080), "scale-150.png": (3840, 2160), "rendering-tooltip.png": (1920, 1080),
              "reflection-on.png": (1920, 1080), "reflection-off.png": (1920, 1080),
              "working-load-confirmed.png": (1920, 1080)}
    if set(review.get("images", {})) != images.keys():
        raise ValueError("Incomplete alpha.1 native visual evidence")
    for name, size in images.items():
        image = folder / name
        verify_png(image, size)
        if hashlib.sha256(image.read_bytes()).hexdigest() != review["images"][name]:
            raise ValueError(f"Alpha.1 interface evidence hash changed: {name}")
    corrections = {"library-export.png", "library-import.png", "import-conflict.png", "linked-compose.png",
                   "linked-edit.png", "unsaved-confirmation.png"}
    if set(review.get("corrections", {})) != corrections:
        raise ValueError("Incomplete preset-review correction screenshots")
    for name in corrections:
        entry = review["corrections"][name]
        width, height = entry["size"]
        if not (300 <= width <= 4096 and 150 <= height <= 2160):
            raise ValueError(f"Unexpected preset-review window size: {name}")
        image = folder / name
        verify_png(image, (width, height))
        if hashlib.sha256(image.read_bytes()).hexdigest() != entry["sha256"]:
            raise ValueError(f"Preset-review screenshot hash changed: {name}")
    return {"review.json": supplied, **{name: folder / name for name in (*images, *sorted(corrections))}}


def alpha2_material_evidence(folder, report):
    """Require fingerprint-bound native material captures at both output resolutions."""
    if folder is None:
        raise ValueError("Supply current alpha.2 material evidence with --alpha2-evidence")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8"))
    if (review.get("project_fingerprint") != report["project_fingerprint"]
            or review.get("status") != "PASS" or not str(review.get("reviewer", "")).strip()):
        raise ValueError("Alpha.2 material review does not identify the qualified project")
    images = {f"{name}-{label}.png": size for label, size in (
        ("1080p", (1920, 1080)), ("2160p", (3840, 2160))) for name in (
        "original", "chrome", "gold", "silver", "beach-ball", "glossy-ornament", "matte-solid")}
    images.update({name: dimensions for name, dimensions in (
        ("material-controls-factory-1080.png", (1920, 1080)),
        ("ball-controls-factory-1080.png", (1920, 1080)),
        ("material-controls-factory-2160.png", (3840, 2160)),
        ("ball-controls-factory-2160.png", (3840, 2160)),
        ("material-controls-scale-075.png", (1920, 1080)),
        ("material-controls-scale-150.png", (3840, 2160)),
        ("accepted-placement.png", (1920, 1080)),
        ("rejected-placement.png", (1920, 1080)),
        ("floor-contact.png", (1920, 1080)),
        ("resized-moving.png", (1920, 1080)),
    )})
    if set(review.get("images", {})) != images.keys():
        raise ValueError("Alpha.2 material evidence inventory is incomplete")
    result = {"review.json": review_path}
    observed = set()
    for name, size in images.items():
        path = folder / name
        verify_png(path, size)
        checksum = file_record(name, path.read_bytes())["sha256"]
        if checksum != review["images"][name] or checksum in observed:
            raise ValueError(f"Alpha.2 screenshot changed or was reused: {name}")
        observed.add(checksum)
        result[name] = path
    return result


def alpha3_visual_evidence(folder, report):
    """Bind independently captured native Ball Set frames to the current source fingerprint."""
    if folder is None:
        raise ValueError("Supply the current native multi-ball screenshot evidence")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8"))
    if (review.get("project_fingerprint") != report["project_fingerprint"] or review.get("status") != "PASS"
            or not str(review.get("reviewer", "")).strip()):
        raise ValueError("Multi-ball visual review refers to a different project revision or is incomplete")
    names = {f"{kind}-{label}.png": size for kind in ("showcase", "ball-set-controls") for label, size in
             (("1080p", (1920, 1080)), ("2160p", (3840, 2160)))}
    if set(review.get("images", {})) != names.keys() or len(set(review["images"].values())) != len(names):
        raise ValueError("The multi-ball visual inventory must contain distinct native images")
    outputs = {"review.json": review_path}
    for name, size in names.items():
        path = folder / name
        verify_png(path, size)
        if file_record(name, path.read_bytes())["sha256"] != review["images"][name]:
            raise ValueError(f"Multi-ball screenshot changed: {name}")
        outputs[name] = path
    return outputs


def alpha4_visual_evidence(folder, report):
    """Bind the inspected custom-scene matrix to this qualified revision."""
    if folder is None:
        raise ValueError("Supply the current native custom-scene evidence")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8"))
    if (review.get("project_fingerprint") != report["project_fingerprint"]
            or review.get("status") != "PASS" or not str(review.get("reviewer", "")).strip()):
        raise ValueError("Custom-scene review refers to another revision or is incomplete")
    names = {f"{kind}-{label}.png": size
             for kind in ("red", "black", "independent", "solid", "metallic", "ornaments", "editors")
             for label, size in (("1080p", (1920, 1080)), ("2160p", (3840, 2160)))}
    if set(review.get("images", {})) != names.keys() or len(set(review["images"].values())) != len(names):
        raise ValueError("Custom-scene review requires distinct native screenshot pairs")
    outputs = {"review.json": review_path}
    for name, size in names.items():
        path = folder / name
        verify_png(path, size)
        if file_record(name, path.read_bytes())["sha256"] != review["images"][name]:
            raise ValueError(f"Custom-scene screenshot changed: {name}")
        outputs[name] = path
    return outputs


def alpha5_camera_evidence(folder, report, run):
    """Verify native captures, cooked proof and camera video against a qualified revision."""
    from tools.boing_alpha5_trials import DEMONSTRATIONS

    if folder is None:
        raise ValueError("Supply current cooked and camera-operation review evidence")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8"))
    if (review.get("project_fingerprint") != report["project_fingerprint"] or review.get("status") != "PASS"
            or not str(review.get("reviewer", "")).strip()):
        raise ValueError("Camera review is incomplete or describes a different project revision")
    required = {"camera-operation.mp4", "cooked-build.txt", "cooked-runtime.json", "camera-ui-1080p.png",
                "camera-ui-2160p.png", "follow-ball.png", "inspection.png", "composition.png", "christmas-import.png",
                "initial-performance-comparison.json", "initial-1080p-fixed-1.csv",
                "initial-1080p-fixed-2.csv", "initial-1080p-fixed-3.csv",
                "corrective-performance.json", "previous-release-report.json", "previous-soak-repeat.json",
                "classic-cooked-4x3-1080p.png", "classic-cooked-native-1080p.png", "classic-cooked-aspect.json"}
    if required != review.get("files", {}).keys():
        raise ValueError("Camera review must inventory every required media and cooked evidence file")
    verified = {"review.json": review_path}
    for name, expected in review["files"].items():
        path = folder / name
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Missing or revised camera review evidence: {name}")
        if name.endswith(".png"):
            verify_png(path, (3840, 2160) if name == "camera-ui-2160p.png" else (1920, 1080))
        verified[name] = path
    for name in DEMONSTRATIONS:
        for label, size in (("1080p", (1920, 1080)), ("2160p", (3840, 2160))):
            rel = f"visual/demonstrations/{name}-{label}.png"
            path = run / rel
            verify_png(path, size)
            if hashlib.sha256(path.read_bytes()).hexdigest() != report["evidence"][rel]["sha256"]:
                raise ValueError(f"Native factory screenshot changed: {rel}")
    for name in ("soak/soak.json", "multi-soak/soak.json", "runtime/Christmas-Ornaments.json",
                 "visual/demonstrations/classic-aspect.json"):
        if name not in report["evidence"] or not (run / name).is_file():
            raise ValueError(f"Required live qualification evidence is unavailable: {name}")
    return verified


def alpha6_education_evidence(folder, report, run):
    """Bind cooked review and production capture matrices to a complete alpha.6 Release run."""
    from tools.boing_alpha6_audio import verify_evidence

    if folder is None:
        raise ValueError("Supply the alpha.6 cooked and interface evidence folder")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8-sig"))
    if (review.get("status") != "PASS" or not review.get("reviewer")
            or review.get("project_fingerprint") != report["project_fingerprint"]
            or review.get("files", {}).keys() != ALPHA6_REVIEW_FILES):
        raise ValueError("Incomplete or stale alpha.6 cooked review")
    verified = {"review.json": review_path}
    for name, expected in review["files"].items():
        path = folder / name
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Cooked evidence hash mismatch: {name}")
        if path.suffix == ".png":
            verify_png(path, (3840, 2160) if "2160p" in name else (1920, 1080))
        verified[name] = path
    cooked = json.loads(verified["cooked-runtime.json"].read_bytes())
    if (cooked.get("status") != "PASS" or cooked.get("version") != ALPHA6
            or not re.fullmatch("[0-9a-f]{64}", cooked.get("runtime_sha256", ""))
            or "BUILD SUCCESSFUL" not in verified["cooked-build.txt"].read_text(encoding="utf-8-sig")
            or cooked.get("resolutions") != [[1920, 1080], [3840, 2160]]):
        raise ValueError("Alpha.6 cooked evidence lacks a verified Development runtime")
    for label in ("vectors", "trajectories", "collisions", "energy", "laboratory"):
        for size, resolution in (("1080p", (1920, 1080)), ("2160p", (3840, 2160))):
            relative = f"visual/education/{label}-{size}.png"
            png = run / relative
            verify_png(png, resolution)
            if hashlib.sha256(png.read_bytes()).hexdigest() != report["evidence"][relative]["sha256"]:
                raise ValueError(f"Native educational image hash mismatch: {relative}")
    verify_evidence(run / "alpha6-audio")
    return verified


def alpha7_runtime_evidence(folder, report):
    """Accept only a matching cooked review with native captures and production report samples."""
    if folder is None:
        raise ValueError("Supply the alpha.7 cooked benchmark, screenshot and display evidence folder")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_bytes())
    if (review.get("version") != ALPHA7 or review.get("status") != "PASS" or not review.get("reviewer")
            or review.get("project_fingerprint") != report["project_fingerprint"]
            or review.get("files", {}).keys() != ALPHA7_REVIEW_FILES):
        raise ValueError("Incomplete or stale alpha.7 cooked review")
    verified = {"review.json": review_path}
    for name, expected in review["files"].items():
        path = folder / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Cooked alpha.7 evidence hash mismatch: {name}")
        if path.suffix == ".png":
            verify_png(path, (3840, 2160) if "2160p" in name else (1920, 1080))
        verified[name] = path
    cooked = json.loads(verified["cooked-runtime.json"].read_bytes())
    if (cooked.get("version") != ALPHA7 or cooked.get("status") != "PASS"
            or cooked.get("resolutions") != [[1920, 1080], [3840, 2160]]
            or not re.fullmatch("[0-9a-f]{64}", cooked.get("runtime_sha256", ""))
            or "BUILD SUCCESSFUL" not in verified["cooked-build.txt"].read_text(encoding="utf-8-sig")
            or set(cooked.get("profiles", [])) != {"Quick", "Standard", "Extended", "Multi-ball scaling",
                "Graphics quality comparison", "Audio comparison", "Current demonstration"}
            or cooked.get("screenshot_shortcut") != "PASS" or cooked.get("display_rollback") != "PASS"
            or cooked.get("display_timeout") != "PASS" or cooked.get("benchmark_restoration") != "PASS"):
        raise ValueError("Missing verified standalone benchmark, screenshot or display behavior")
    return verified


def beta1_runtime_evidence(folder, report):
    """Verify current cooked invocation and independently hashed native-beta evidence."""
    from tools.qualify_boing import digest

    if folder is None:
        raise ValueError("Supply current beta.1 cooked screensaver and playlist evidence")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_bytes())
    if (review.get("version") != BETA1 or review.get("status") != "PASS" or not review.get("reviewer")
            or review.get("project_fingerprint") != report["project_fingerprint"]
            or review.get("files", {}).keys() != BETA1_REVIEW_FILES):
        raise ValueError("Incomplete or stale beta.1 cooked review")
    verified = {"review.json": review_path}
    for name, expected in review["files"].items():
        path = folder / name
        if digest(path) != expected:
            raise ValueError(f"Cooked beta.1 evidence hash mismatch: {name}")
        if path.suffix == ".png":
            verify_png(path, (3840, 2160) if "2160p" in name else (1920, 1080))
        verified[name] = path
    cooked = json.loads(verified["cooked-runtime.json"].read_bytes())
    if (cooked.get("version") != BETA1 or cooked.get("status") != "PASS"
            or cooked.get("resolutions") != [[1920, 1080], [3840, 2160]]
            or cooked.get("checks") != dict.fromkeys(BETA1_COOKED_CHECKS, "PASS")
            or not re.fullmatch("[0-9a-f]{64}", cooked.get("runtime_sha256", ""))
            or "BUILD SUCCESSFUL" not in verified["cooked-build.txt"].read_text(encoding="utf-8-sig")):
        raise ValueError("Missing verified cooked beta.1 screensaver behavior")
    bundle = json.loads(verified["playlist.json"].read_bytes())
    if (bundle.get("format") != "bundle" or bundle.get("version") != 8
            or not any(record.get("category") == "playlist" for record in bundle.get("records", []))):
        raise ValueError("Missing exported beta.1 playlist bundle")
    with verified["playlist-transitions.mp4"].open("rb") as clip:
        if clip.read(8)[4:] != b"ftyp":
            raise ValueError("Missing representative MP4 playlist transition evidence")
    return verified


def beta2_usability_evidence(folder, report):
    """Require the visual review of all native usability captures from the candidate."""
    if folder is None:
        raise ValueError("Supply the beta.2 usability capture folder")
    review_path = folder / "review.json"
    review = json.loads(review_path.read_text(encoding="utf-8-sig"))
    if (review.get("run_id") != report["run_id"] or review.get("status") != "PASS"
            or not str(review.get("reviewer", "")).strip() or not str(review.get("observations", "")).strip()
            or review.get("images", {}).keys() != BETA2_USABILITY_CAPTURES.keys()):
        raise ValueError("Beta.2 usability review must cover all eight captures and the current Release run")
    paths = {"review.json": review_path}
    for name, size in BETA2_USABILITY_CAPTURES.items():
        path = folder / name
        verify_png(path, size)
        if file_record(name, path.read_bytes())["sha256"] != review["images"][name]:
            raise ValueError(f"Beta.2 usability capture changed after review: {name}")
        paths[name] = path
    return paths


def verify_extracted_project(stage, version="0.2.0", *, workspace=None):
    """Check the extracted candidate's required files, config and local links."""
    animation = version in RELEASE_VERSIONS[1:]
    controls = version in RELEASE_VERSIONS[3:]
    screenshots = CONTROLS_SCREENSHOTS if controls else ANIMATION_SCREENSHOTS if animation else SCREENSHOTS
    required = [
        *REQUIRED, MANIFEST, "docs/evidence/qualification.json",
        *(f"docs/screenshots/{name}.png" for name in screenshots),
    ]
    if version in QUALIFIED_VERSIONS:
        from tools.boing_qualification_checks import RELEASE_ARTIFACTS

        required = [*REQUIRED, MANIFEST, "docs/evidence/qualification.json", "docs/evidence/visual-review.json",
                    "docs/evidence/external-evidence.json", *AUTOMATION_DOCS,
                    *AUDIO_SOURCES, "tools/boing_resource_monitor.ps1",
                    *(f"docs/screenshots/{name}.png" for name in ("editor", "gameplay", "gameplay-4k")),
                    *(f"docs/evidence/run/{name}" for name in RELEASE_ARTIFACTS)]
        qualification = json.loads((stage / "docs/evidence/qualification.json").read_text(encoding="utf-8"))
        validate_visual_review(stage / "docs/evidence/visual-review.json", qualification)
        if version in PORTABLE_VERSIONS:
            from tools.boing_distribution import INVENTORY, verify_source

            path = stage / INVENTORY
            verify_source(stage, qualification, json.loads(path.read_text(encoding="utf-8")), workspace=workspace)
            if version in PAIR_VERSIONS:
                required.extend(f"docs/evidence/standalone/{name}" for name in STANDALONE_EVIDENCE
                                if version == "0.9.0" or not name.startswith("development"))
            if version == ALPHA1:
                alpha1_interface_evidence(stage / "docs/evidence/alpha1", qualification)
                required.extend(("docs/preset-library.schema.json", "docs/V110_ALPHA1_ACCEPTANCE_CHECKLIST.md"))
        if version == ALPHA2:
            alpha2_material_evidence(stage / "docs/evidence/alpha2", qualification)
            required.extend(("docs/preset-library.schema.json", "docs/V110_ALPHA2_ACCEPTANCE_CHECKLIST.md",
                             "docs/examples/ornament-materials.json", "tools/boing_ball_material.py",
                             "Content/Boing/Materials/Ball/M_BoingBallCustom.uasset"))
        if version == ALPHA6:
            alpha6_education_evidence(stage / "docs/evidence/alpha6", qualification, stage / "docs/evidence/run")
            required.extend((*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json",
                             "docs/V110_ALPHA6_ACCEPTANCE_CHECKLIST.md", "docs/examples/Christmas-Ornaments.json"))
        if version == ALPHA7:
            alpha7_runtime_evidence(stage / "docs/evidence/alpha7", qualification)
            required.extend((*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json",
                             "docs/V110_ALPHA7_ACCEPTANCE_CHECKLIST.md", "docs/examples/Christmas-Ornaments.json"))
        if version == BETA1:
            beta1_runtime_evidence(stage / "docs/evidence/beta1", qualification)
            required.extend((*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json",
                             "docs/V110_BETA1_ACCEPTANCE_CHECKLIST.md", "docs/examples/Christmas-Ornaments.json"))
        if version in {RC2, STABLE}:
            required.extend(RC2_DOCS)
        if version == STABLE:
            required.append("docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md")
        if version == RC1:
            required.append("docs/V110_RC1_ACCEPTANCE_CHECKLIST.md")
        if version in {BETA2, RC1, RC2, STABLE}:
            beta2_usability_evidence(stage / "docs/evidence/beta2", qualification)
            required.extend((*ALPHA6_AUDIO_SOURCES, "docs/preset-library.schema.json",
                             "docs/V110_BETA2_ACCEPTANCE_CHECKLIST.md", "docs/examples/Christmas-Ornaments.json",
                             *BETA2_DISTRIBUTION_DOCS))
        if version == ALPHA5:
            alpha5_camera_evidence(stage / "docs/evidence/alpha5", qualification, stage / "docs/evidence/run")
            required.extend(("docs/preset-library.schema.json", "docs/V110_ALPHA5_ACCEPTANCE_CHECKLIST.md",
                             "docs/examples/Christmas-Ornaments.json", "Content/Boing/Materials/Room/M_BoingRoomSurface.uasset"))
        if version == ALPHA4:
            alpha4_visual_evidence(stage / "docs/evidence/alpha4", qualification)
            required.extend(("docs/preset-library.schema.json", "docs/V110_ALPHA4_ACCEPTANCE_CHECKLIST.md",
                             "Content/Boing/Materials/Room/M_BoingRoomSurface.uasset", "tools/boing_room_material.py"))
        if version == ALPHA3:
            alpha3_visual_evidence(stage / "docs/evidence/alpha3", qualification)
            required.extend(("docs/preset-library.schema.json", "docs/V110_ALPHA3_ACCEPTANCE_CHECKLIST.md",
                             "docs/examples/ornament-materials.json", "docs/evidence/run/multi-performance-1.csv",
                             "docs/evidence/run/multi-soak/soak.json", "docs/evidence/run/multi-soak/resources.csv",
                             "docs/evidence/run/multi-audible/gameplay-audio.mp4",
                             "docs/evidence/run/multi-audible/pair-audio.json"))
        external = json.loads((stage / "docs/evidence/external-evidence.json").read_text(encoding="utf-8"))
        for rel, record in qualification["evidence"].items():
            packaged = stage / "docs/evidence/run" / rel
            if packaged.is_file():
                if file_record(rel, packaged.read_bytes()) != {"path": rel, **record}:
                    raise ValueError(f"Extracted qualification evidence differs: {rel}")
            elif external["files"].get(rel) != record:
                raise ValueError(f"Qualification evidence missing from both archive and external inventory: {rel}")
    if animation and version not in QUALIFIED_VERSIONS:
        required.extend(ANIMATION_FILES)
        required.extend(f"docs/evidence/{name}" for name in ANIMATION_EVIDENCE.values())
    if version in RELEASE_VERSIONS[2:] and version not in QUALIFIED_VERSIONS:
        required.extend(RENDERING_FILES)
        required.extend(f"docs/evidence/rendering/{name}" for name in (*RENDERING_IMAGES, *RENDERING_REPORTS))
        required.extend(f"docs/evidence/rendering/corrections/{name}" for name in
                        (*CORRECTION_IMAGES, *CORRECTION_REPORTS, CORRECTION_VIDEO))
    if controls and version not in QUALIFIED_VERSIONS:
        required.extend(CONTROLS_DOCS)
        required.extend(f"docs/evidence/controls/{name}" for name in CONTROLS_REPORTS)
    if version in RELEASE_VERSIONS[4:] and version not in QUALIFIED_VERSIONS:
        required.extend((*AUDIO_DOCS, *AUDIO_SOURCES))
        required.extend(f"Content/Boing/Audio/SW_Boing{name}.uasset" for name in ("Floor", "Wall", "Ceiling"))
        required.extend(f"docs/evidence/audio/{name}" for name in AUDIO_REPORTS)
    if version == "0.7.0":
        required.extend((*PERFORMANCE_DOCS, "tools/boing_resource_monitor.ps1"))
        required.extend(f"docs/evidence/performance/{name}" for name in (*PERFORMANCE_REPORTS, *PERFORMANCE_IMAGES))
        for group in PERFORMANCE_TRIAL_FOLDERS:
            required.extend(f"docs/evidence/performance/{group}/{name}" for name in ("initial.json", "trials.json"))
    for rel in required:
        if not (stage / rel).is_file():
            raise FileNotFoundError(f"Missing extracted release file: {rel}")
    config = (stage / "Config/DefaultEngine.ini").read_text(encoding="utf-8")
    game_map = f"{MAP}.L_Boing" if version in PORTABLE_VERSIONS else "None"
    if (f"EditorStartupMap={MAP}.L_Boing" not in config
            or f"GameDefaultMap={game_map}" not in config):
        raise ValueError("Extracted project has invalid startup map settings")
    from tools.boing_identity import uses_legacy_identity, verify_project_identity

    if uses_legacy_identity(version):
        identity = json.loads((stage / "etc-identity.json").read_text(encoding="utf-8-sig"))
        if identity != {
            "ETC_ORGANIZATION_NAME": "Edward Teach Computing",
            "ETC_COPYRIGHT_NOTICE": "Copyright \u00a9 2026 Edward Teach Computing. All rights reserved.",
        }:
            raise ValueError("Extracted organizational identity differs from the accepted release")
    else:
        verify_project_identity(stage / "Config/DefaultGame.ini")
        if version == STABLE:
            from tools.boing_identity import verify_compiled_identity

            verify_compiled_identity(stage / "Source/Demo_Amiga_Boing/BoingApplicationIdentity.h", version)
        if (stage / "etc-identity.json").exists():
            raise ValueError("Unexpected legacy identity JSON in the staged source")
    excluded = {
        ".git", ".vs", "binaries", "deriveddatacache", "intermediate", "saved",
        "mcptests", "boingacceptancev020", "__pycache__", "remote_execution.py",
        "unreal-remote-cli-v1.0.0",
    }
    for path in stage.rglob("*"):
        rel = path.relative_to(stage)
        if (excluded.intersection(part.casefold() for part in rel.parts)
                or path.suffix in {".bak", ".pyc", ".zip"}
                or rel.as_posix().startswith(("docs/docs/", "tools/tools/"))):
            raise ValueError(f"Excluded release path: {rel}")
        if path.suffix in {".ini", ".md", ".py", ".json", ".cs", ".h", ".cpp", ".txt", ".log", ".ps1", ".csv"}:
            content = path.read_text(encoding="utf-8-sig")
            if SENSITIVE.search(content):
                raise ValueError(f"Potential credential in {rel}")
            if path.suffix == ".md":
                for link in re.findall(r"\]\(([^)]+)\)", content):
                    target = link.split("#", 1)[0].strip("<>")
                    if not target or re.match(r"^[a-zA-Z]+:", target):
                        continue
                    resolved = (path.parent / target).resolve()
                    if not resolved.is_relative_to(stage.resolve()) or not resolved.exists():
                        raise ValueError(f"Unresolved release link in {rel}: {target}")


def main():
    """Build in an owned temporary directory and promote only a verified ZIP."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", choices=RELEASE_VERSIONS, default="0.2.0")
    animation_flags = tuple(field.replace("_", "-") for field in ANIMATION_EVIDENCE)
    for name in (*SCREENSHOTS, "controls", "controls-4k", "diagnostics", "qualification", *animation_flags):
        parser.add_argument("--" + name, type=Path)
    parser.add_argument("--render-evidence", type=Path)
    parser.add_argument("--controls-evidence", type=Path)
    parser.add_argument("--audio-evidence", type=Path)
    parser.add_argument("--performance-evidence", type=Path)
    parser.add_argument("--visual-review", type=Path)
    parser.add_argument("--standalone-evidence", type=Path)
    parser.add_argument("--alpha1-evidence", type=Path)
    parser.add_argument("--alpha2-evidence", type=Path)
    parser.add_argument("--alpha3-evidence", type=Path)
    parser.add_argument("--alpha4-evidence", type=Path)
    parser.add_argument("--alpha5-evidence", type=Path)
    parser.add_argument("--alpha6-evidence", type=Path)
    parser.add_argument("--alpha7-evidence", type=Path)
    parser.add_argument("--beta1-evidence", type=Path)
    parser.add_argument("--beta2-evidence", type=Path)
    parser.add_argument("--verify-only", action="store_true", help="verify without replacing the candidate")
    parser.add_argument("--review-copy", type=Path, help="retain verified temporary ZIP outside releases")
    args = parser.parse_args()
    animation = args.version in RELEASE_VERSIONS[1:]
    rendering = args.version in RELEASE_VERSIONS[2:]
    controls = args.version in RELEASE_VERSIONS[3:]
    evidence = (*ANIMATION_SCREENSHOTS, *animation_flags) if animation else SCREENSHOTS
    if rendering:
        evidence = (*evidence, "render-evidence")
    if controls:
        evidence = (*evidence, "controls", "controls-4k", "diagnostics", "controls-evidence")
    if args.version in RELEASE_VERSIONS[4:]:
        evidence = (*evidence, "audio-evidence")
    if args.version == "0.7.0":
        evidence = (*evidence, "performance-evidence")
    if args.version in QUALIFIED_VERSIONS:
        evidence = ()
    for name in (*evidence, "qualification"):
        if getattr(args, name.replace("-", "_")) is None:
            parser.error(f"--{name} is required for v{args.version}")
    releases = ROOT / "releases"
    releases.mkdir(exist_ok=True)
    if args.review_copy and (not args.verify_only or args.review_copy.resolve().is_relative_to(releases.resolve())):
        parser.error("--review-copy requires --verify-only and a path outside releases")
    if args.version in PAIR_VERSIONS and not args.verify_only:
        parser.error("Stage the portable source with --verify-only --review-copy, then verify both distributions")
    release = f"Amiga-Boing-v{args.version}"
    output = releases / (release + ".zip")
    if not args.verify_only and output.exists():
        parser.error(f"The accepted v{args.version} archive is protected. Use --verify-only.")
    # TemporaryDirectory owns precisely this newly created child.
    with tempfile.TemporaryDirectory(prefix=f".boing-v{args.version}-", dir=releases) as directory:
        work = Path(directory)
        stage = work / release
        stage_project(ROOT, stage, args)
        entries = [file_record(p.relative_to(stage).as_posix(), p.read_bytes())
                   for p in sorted(stage.rglob("*")) if p.is_file()]
        (stage / MANIFEST).write_text(
            json.dumps({"version": args.version, "files": entries}, indent=2) + "\n",
            encoding="utf-8",
        )
        temporary_archive = work / output.name
        with zipfile.ZipFile(temporary_archive, "w", zipfile.ZIP_DEFLATED) as archive:
            for path in sorted(stage.rglob("*")):
                if path.is_file():
                    archive.write(path, path.relative_to(work).as_posix())
        count = verify_archive(temporary_archive, args.version)
        extraction = work / "verification"
        with zipfile.ZipFile(temporary_archive) as archive:
            archive.extractall(extraction)
        verify_extracted_project(extraction / release, args.version, workspace=ROOT)
        digest = hashlib.sha256(temporary_archive.read_bytes()).hexdigest()
        size = temporary_archive.stat().st_size
        if args.review_copy:
            with args.review_copy.open("xb") as retained, temporary_archive.open("rb") as verified:
                shutil.copyfileobj(verified, retained)
        if not args.verify_only:
            os.link(temporary_archive, output)
    print(json.dumps({"archive": str(output), "files": count, "bytes": size,
                      "sha256": digest, "promoted": not args.verify_only}))


if __name__ == "__main__":
    main()
