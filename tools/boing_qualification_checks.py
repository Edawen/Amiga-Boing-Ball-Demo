# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Define Boing qualification probes and their required archive evidence."""

import json
import os
from pathlib import Path
import re
import shutil
import sys
import wave
import zipfile

from tools.qualify_boing import Blocked, ROOT, Test, digest, json_write, project_version


ACCEPTED = {
    "0.1.0": "d4a52cf931da0c29a6eb0a4511dafcafb05b6218baaaf904e76cb847c77588e4",
    "0.2.0": "75113bdf4e4d3a33eee361687baae12a03430c360c8272a06e5b71cc6b149475",
    "0.3.0": "5ad7a7e0863f4478d51281def2aaa697bf3e68eedeaaa673d1fd92aec199faa5",
    "0.4.0": "1b36c6c55fce4177cd3030e8b35aa2a42e8e1d5df0720e7045b31723180cb5dd",
    "0.5.0": "718e84d3aabe178bd102cdc3c0ed5428a06ae327399409ea0ff83838a04e1541",
    "0.6.0": "529002da94664342944c634d0aaab8c9c8cb7d4871c8df2e289b0bd1587c0efd",
    "0.7.0": "906829b70f8bc13d214f935f72802c2e05811c7c37ed75b8089fc168970eda3a",
    "0.8.0": "571790c90e34866e4f45fe08eed2abd3cb5dd0c1d0bad8833c2db643bfdf8a81",
    "0.9.0": "59d3c6038827dce3cd89095c9a54ef703e8dee9f62d1adbdad070a41e6f75dd5",
}
ACCEPTED_WIN64 = {"Amiga-Boing-v0.9.0-Win64.zip": "1daea05c0b5d820130f23e61f25b036ef3562035f42b2677560e6b0b3599fbe6"}
HISTORICAL_CANDIDATE = "Amiga-Boing-v0.8.0-candidate-80335315.zip"
HISTORICAL_SHA256 = "80335315b756aa23ce0ab9bee043c49b42997f9e819a3da6b19127a46aa8e0d4"
FIXTURE_DIGEST = "6479e5adc03801738a3e4240adc0f347554633b1e8a5cb42a7789e9f05d99358"
RELEASE_ARTIFACTS = {
    "wav.json", "preservation.json", "build.json", "build-ubt.txt", "editor.png", "strict.json", "automation.json",
    "runtime/result.json", "visual/visual.json", "visual/1080p.png", "visual/2160p.png",
    "visual/1080p-reference.png", "visual/2160p-reference.png",
    "visual/1080p-difference.png", "visual/2160p-difference.png",
    "runtime/rate-3/front-audio.log",
    "performance/summary.json", "performance/comparison.json",
    "audible/audio-verification.json", "audible/gameplay-audio.mp4", "audible/av-capture.json",
    "audible/speaker-loopback.wav", "audible/waveform.png",
    "soak/soak.json", "soak/unreal.log", "soak/resources.csv", "soak/launch.json",
} | {f"runtime/rate-{index}/result.json" for index in range(4)}


def verified_archive(version):
    """Return the accepted read-only archive only after checking the published digest."""
    path = ROOT / "releases" / f"Amiga-Boing-v{version}.zip"
    if not path.is_file():
        raise Blocked(f"Accepted archive v{version} is unavailable")
    if digest(path) != ACCEPTED[version]:
        raise ValueError(f"Accepted archive v{version} differs from its published SHA-256")
    return path


def reference_members(version, members):
    """Load explicitly named reference evidence from a verified archive."""
    with zipfile.ZipFile(verified_archive(version)) as archive:
        return {name: archive.read(f"Amiga-Boing-v{version}/{name}") for name in members}


def python_tests(run):
    """Run all existing Python regressions, including sphere and material checks."""
    run.command("python-tests", [sys.executable, "-m", "unittest", "discover", "-s", "tools", "-p", "test_*.py", "-v"])


def wav_formats(run):
    """Check the original signed 16-bit mono assets and the accepted Windows callback."""
    results = {}
    for name in ("Floor", "Wall", "Ceiling"):
        path = ROOT / f"Audio/Source/SW_Boing{name}.wav"
        with wave.open(str(path), "rb") as source:
            if (source.getnchannels(), source.getsampwidth(), source.getframerate(), source.getcomptype()) != (
                    1, 2, 48000, "NONE") or source.getnframes() <= 0:
                raise ValueError(f"Unexpected WAV format: {path.name}")
            results[name] = {"frames": source.getnframes(), "sha256": digest(path)}
    engine = (ROOT / "Config/DefaultEngine.ini").read_text(encoding="utf-8-sig")
    if re.findall(r"(?m)^AudioCallbackBufferFrameSize=(\d+)", engine) != ["512"]:
        raise ValueError("The accepted 512-frame audio callback setting changed")
    json_write(run.path / "wav.json", results)
    return results


def compilers(run):
    """Locate the explicitly requested compilers or the default available C++ toolchain."""
    selected = run.args.cxx or [shutil.which("g++") or shutil.which("cl")]
    if not selected[0]:
        raise Blocked("Install GCC or use a VS developer shell. A compiler can be selected with --cxx")
    result = {}
    for item in selected:
        path = shutil.which(item) or str(Path(item).resolve())
        if not Path(path).is_file():
            raise Blocked(f"Compiler unavailable: {item}")
        result[path] = Path(path).stem.lower() == "cl"
    return tuple(result.items())


def compiler_environment(executable):
    """Make the selected toolchain's support DLLs available to its test programs."""
    env = dict(os.environ)
    env["PATH"] = str(Path(executable).parent) + os.pathsep + env.get("PATH", "")
    return env


def native(run):
    """Build and run the three standalone C++ behavioral programs."""
    source = ROOT / "Source/Demo_Amiga_Boing"
    groups = {"simulation": ("BoingSimulation",), "playback": ("BoingSimulation", "BoingPlayback"),
              "collision_audio": ("BoingSimulation", "BoingPlayback", "BoingAudioPolicy")}
    results = []
    for index, (executable, msvc) in enumerate(compilers(run), 1):
        env = compiler_environment(executable)
        work = run.path / f"native-build-{index}"
        work.mkdir()
        if not msvc:
            run.command("compiler-version", [executable, "--version"], env=env)
        for name, implementations in groups.items():
            target = work / f"{name}.exe"
            flags = ["/std:c++17", "/EHsc", "/O2", f"/I{source}", f"/Fe:{target}"] if msvc else [
                "-std=c++17", "-O2", f"-I{source}", "-o", str(target)]
            run.command(name + "-compile", [executable, *flags, ROOT / f"tools/test_boing_{name}.cpp",
                        *(source / f"{item}.cpp" for item in implementations)], cwd=work, env=env)
            run.command(name, [target], env=env)
        results.append({"compiler": executable, "toolchain": "MSVC" if msvc else "GCC"})
    return {"compilers": results}


def equivalence(run):
    """Run exact production state and collision comparisons against the v0.6.0 source."""
    verified_archive("0.6.0")
    verified = []
    for index, (executable, _) in enumerate(compilers(run), 1):
        log = run.command("equivalence", [sys.executable, ROOT / "tools/verify_boing_v060_equivalence.py",
               "--cxx", executable, "--output-dir", run.path / f"equivalence-build-{index}"],
               env=compiler_environment(executable))
        results = log.read_text(encoding="utf-8", errors="replace")
        if "72000 accepted v0.6.0 states matched exactly" not in results or not re.search(r"Events 897\b", results):
            raise ValueError("Missing exact v0.6.0 solver equivalence evidence")
        verified.append(executable)
    return {"reference": ACCEPTED["0.6.0"], "states": 72000, "collisions": 897, "compilers": verified}


def preservation(run):
    """Verify all earlier releases, the external actor fixtures and the runtime baseline."""
    for version in ACCEPTED:
        verified_archive(version)
    for name, expected in ACCEPTED_WIN64.items():
        binary = ROOT / "releases" / name
        if not binary.is_file():
            raise Blocked(f"Accepted Win64 archive is unavailable: {name}")
        if digest(binary) != expected:
            raise ValueError(f"Accepted Win64 archive changed: {name}")
    candidate = ROOT / "releases" / HISTORICAL_CANDIDATE
    if not candidate.is_file():
        raise Blocked("Preserved v0.8.0 historical candidate is unavailable")
    if digest(candidate) != HISTORICAL_SHA256:
        raise ValueError("Preserved v0.8.0 historical candidate changed")
    fixtures = {p.relative_to(ROOT).as_posix(): digest(p) for folder in (
        "MCPTests", "__ExternalActors__/MCPTests", "__ExternalObjects__/MCPTests")
        for p in (ROOT / "Content" / folder).rglob("*") if p.is_file()}
    import hashlib
    observed = hashlib.sha256(json.dumps(fixtures, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
    if len(fixtures) != 440 or observed != FIXTURE_DIGEST:
        raise ValueError("An MCP fixture changed")
    archive = ROOT / "releases/Amiga-Boing-v0.7.0.zip"
    from tools.package_v020 import normalized_engine_config
    from tools.boing_distribution import START_MAP

    version = project_version()
    if version == "1.0.0":
        from tools.boing_distribution import TRANSFORMS, transformed_file

        with zipfile.ZipFile(verified_archive("0.9.0")) as zipped:
            prefix = "Amiga-Boing-v0.9.0/"
            manifest = json.loads(zipped.read(prefix + "RELEASE_MANIFEST.json"))
            sources = {item["path"]: item["sha256"] for item in manifest["files"]
                       if item["path"].startswith(("Content/", "Source/", "Audio/Source/", "Config/"))
                       or item["path"] in {"Demo_Amiga_Boing.uproject", "etc-identity.json",
                                           "docs/V040_ACCEPTANCE_CHECKLIST.md"}}
            for name, expected in sources.items():
                path = ROOT / name
                if name in TRANSFORMS:
                    match = transformed_file(path, name) == zipped.read(prefix + name)
                elif name == "Config/DefaultGame.ini":
                    old = zipped.read(prefix + name).decode("utf-8-sig").replace("\r\n", "\n")
                    match = path.read_text(encoding="utf-8-sig") == old.replace("ProjectVersion=0.9.0", "ProjectVersion=1.0.0")
                else:
                    match = digest(path) == expected
                if not match:
                    raise ValueError(f"Accepted v0.9.0 runtime input changed: {name}")
        json_write(run.path / "preservation.json", {
            "archives": ACCEPTED, "binary_archives": ACCEPTED_WIN64, "fixture_files": fixtures,
            "historical_candidate": {HISTORICAL_CANDIDATE: HISTORICAL_SHA256},
            "accepted_runtime_files": sources, "intentional_change": "ProjectVersion=1.0.0",
        })
        return {"archives": len(ACCEPTED) + len(ACCEPTED_WIN64), "fixtures": len(fixtures), "runtime_files": len(sources)}
    standalone_config = version == "0.9.0"

    with zipfile.ZipFile(archive) as zipped:
        prefix = "Amiga-Boing-v0.7.0/"
        manifest = json.loads(zipped.read(prefix + "RELEASE_MANIFEST.json"))
        configurations = [item["path"] for item in manifest["files"] if item["path"].startswith("Config/")]
        for name in configurations:
            current = (ROOT / name).read_text(encoding="utf-8-sig")
            if name.endswith("/DefaultEngine.ini"):
                if standalone_config:
                    current = current.replace(f"GameDefaultMap={START_MAP}", "GameDefaultMap=None")
                    current = current.replace("bAllowHighDPIInGameMode=True\n", "", 1)
                current = normalized_engine_config(current)
            if name.endswith("/DefaultGame.ini"):
                current = current.replace(f"ProjectVersion={version}", "ProjectVersion=0.7.0")
                if standalone_config:
                    for setting in ('+MapsToCook=(FilePath="/Game/Boing/Maps/L_Boing")',
                                    '+DirectoriesToNeverCook=(Path="/Game/MCPTests")'):
                        if current.splitlines().count(setting) != 1:
                            raise ValueError(f"Missing reviewed standalone cooking setting: {setting}")
                        current = current.replace(f"{setting}\n", "", 1)
                    retired = ('+PrimaryAssetTypesToScan=(PrimaryAssetType="GameFeatureData",'
                               'AssetBaseClass="/Script/GameFeatures.GameFeatureData",bHasBlueprintClasses=False,'
                               'bIsEditorOnly=False,Directories=,SpecificAssets=,Rules=(Priority=-1,ChunkId=-1,'
                               'bApplyRecursively=True,CookRule=AlwaysCook))\n')
                    approved = zipped.read(prefix + name).decode("utf-8-sig").replace("\r\n", "\n")
                    if current != approved.replace(retired, ""):
                        raise ValueError(f"Unapproved runtime configuration change: {name}")
                    continue
            approved = zipped.read(prefix + name).decode("utf-8-sig").replace("\r\n", "\n")
            if current != approved:
                raise ValueError(f"Unapproved runtime configuration change: {name}")
    sources = {item["path"]: item["sha256"] for item in manifest["files"]
               if item["path"].startswith(("Content/", "Source/", "Audio/Source/"))
               or item["path"] == "docs/V040_ACCEPTANCE_CHECKLIST.md"}
    standalone_files = {"Source/Demo_Amiga_Boing/BoingControls.cpp", "Source/Demo_Amiga_Boing/BoingDemoSettings.cpp"}
    permitted = sorted(standalone_files if standalone_config else ())
    for name, checksum in sources.items():
        if name in permitted:
            continue
        if digest(ROOT / name) != checksum:
            raise ValueError(f"Accepted runtime or asset changed: {name}")
    report = {"archives": ACCEPTED, "historical_candidate": {HISTORICAL_CANDIDATE: HISTORICAL_SHA256},
              "fixture_files": fixtures, "accepted_runtime_files": {p: d for p, d in sources.items() if p not in permitted},
              "allowed_presentation_changes": permitted,
              "validated_configuration": configurations}
    json_write(run.path / "preservation.json", report)
    return {"archives": len(ACCEPTED), "fixtures": len(fixtures), "runtime_files": len(sources)}


def definitions():
    """Return the single registry used by selection, reports and documentation."""
    from tools import boing_qualification_editor as editor

    return {
        "python": Test("Discover Python regression suites", python_tests),
        "wav": Test("Check original WAV formats and callback configuration", wav_formats),
        "native": Test("Compile and execute standalone C++ suites", native),
        "equivalence": Test("Compare exact v0.6.0 fixed-step states and collisions", equivalence, ("native",)),
        "preservation": Test("Check accepted archives, runtime files and MCP fixtures", preservation),
        "build": Test("Validate UE editor target compilation", editor.build),
        "editor": Test("Run strict UE Remote CLI qualification", editor.strict),
        "automation": Test("Run the Unreal settings and policy automation tests", editor.automation, ("editor",)),
        "runtime": Test("Verify owned PIE startup, controls and gameplay", editor.runtime, ("editor",)),
        "visual": Test("Compare two native-resolution fixed views", editor.visual, ("editor",)),
        "performance": Test("Capture repeated matched frame and interface timings", editor.performance, ("editor",)),
        "audible": Test("Record and compare audible collision output", editor.audible, ("editor", "wav")),
        "soak": Test("Verify continuous standalone gameplay and resources", editor.soak),
    }
