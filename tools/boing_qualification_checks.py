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

from tools.qualify_boing import Blocked, ROOT, Test, digest, json_write, includes_v110_milestone, project_version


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
    "1.0.0": "d721174e8ec5ad865f7434627edd99a48faa1a4e9632f38fe558f1107e5356ed",
    "1.1.0-alpha.1": "02d41d4f01c4414dee1f46692141b40af2fdd7f470578033cef3f080758b465c",
    "1.1.0-alpha.2": "4b8981e226e076263399a1b50a44e624fd9168c19ce154be01a250c11d6babb3",
    "1.1.0-alpha.3": "de4e55b97d388b4122f6652dc575fcd90b2a25939c7132b3f46b458b10c28b9c",
    "1.1.0-alpha.4": "26d65a21f4e60b2ec9093394f930cc856aa298bcdd65dbebd4cbee560a032dfe",
    "1.1.0-alpha.5": "8d6c195b6fe897694cb8248ad70c419d2e780f65d521150c8a37669e67bfe026",
    "1.1.0-alpha.6": "2491eee5453ed16a99416eabd5a30b018c753350d23b556ef9fe567d39f6cd47",
    "1.1.0-alpha.7": "5159a2ec1e262a91de4f0764197652f898b239f2401f0edce14033e1549b724f",
    "1.1.0-beta.1": "8b2e356b7cc2277e4dc7c086d713e90f8009a270cdc766c745116732fc004e3e",
    "1.1.0-beta.2": "71b7c399a5885f4a97bb48d06b420eff9a3cf8f01f4fb1fa7a9255636f32e6a3",
}
FROZEN_RC2 = {
    "name": "Amiga-Boing-v1.1.0-rc.2.zip", "bytes": 538151131,
    "sha256": "6c4aaa62f0476b37e0714be5d860166869960ee1ad6b6cada8383262a4b4b225",
    "sha512": "3086fd6a4aad41dafe4cd1e26238af0fd25edd90b1739fec2774c91682880644b075e428211a696a8e19440b28318e26bf7a022997831e745b6da46fc0c648a4",
}
FROZEN_RC1_SHA256 = "5610606b2d76627c0943b62f0bd8112b498ec2e3bddfafe95f7d267ddc4d198c"
ACCEPTED_WIN64 = {
    "Amiga-Boing-v0.9.0-Win64.zip": "1daea05c0b5d820130f23e61f25b036ef3562035f42b2677560e6b0b3599fbe6",
    "Amiga-Boing-v1.0.0-Win64.zip": "e66934244d9955b7538939529820e48f6777f9681fd82e169b2c4ed5a8bc74f0",
}
V100_RECEIPTS = {
    "public-evidence": "38ab96f19892a811fabd7caabb5cd6d3ec783fd1a1302b67ddd7e7ee43108977",
    "publication-receipt": "1c366faf5df428e0dad5ad5ddf94e8296f3c6770ba5e6dc1e5f704e8056cd97e",
    "technical-acceptance-receipt": "d79e1285bf64d93e0f4ae8a9a224bf5088f00950b53aadb46ba85e03acfc2349",
}
HISTORICAL_CANDIDATE = "Amiga-Boing-v0.8.0-candidate-80335315.zip"
HISTORICAL_SHA256 = "80335315b756aa23ce0ab9bee043c49b42997f9e819a3da6b19127a46aa8e0d4"
ALPHA1_HISTORY = "Amiga-Boing-v1.1.0-alpha.1-candidate-dceb8fc8.zip"
ALPHA1_HISTORY_SHA256 = "dceb8fc8a721c681cfa1476e6a0e27d0a710d93c1fb48d16ac1808edf71788e0"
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
    if includes_v110_milestone(project_version(), "alpha.6"):
        for bank in ("Retro", "Soft", "Metallic", "Bells"):
            for kind in ("Floor", "Wall", "Ceiling", "Pair", "Front"):
                name = f"SW_Boing{bank}{kind}"
                path = ROOT / "Audio/Source" / f"{name}.wav"
                with wave.open(str(path), "rb") as source:
                    if source.getparams()[:3] != (1, 2, 48000) or not source.getnframes():
                        raise ValueError(f"Invalid authored WAV format: {name}")
                    results[name] = {"frames": source.getnframes(), "sha256": digest(path)}
        results["profiles_provenance_sha256"] = digest(ROOT / "Audio/Source/impact_profiles.json")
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
    """Build and run the production standalone C++ behavioral programs."""
    source = ROOT / "Source/Demo_Amiga_Boing"
    groups = {"simulation": ("BoingSimulation",), "playback": ("BoingSimulation", "BoingPlayback"),
              "collision_audio": ("BoingSimulation", "BoingPlayback", "BoingAudioPolicy")}
    alpha3 = includes_v110_milestone(project_version(), "alpha.3")
    if alpha3:
        groups["multi_simulation"] = ("BoingSimulation", "BoingMultiSimulation")
        groups["multi_playback"] = ("BoingSimulation", "BoingMultiSimulation", "BoingMultiPlayback")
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
            if name == "multi_simulation" and run.args.profile == "release":
                extended = run.command("multi-extended", [target, "--soak"], env=env)
                (run.path / f"multi-extended-{index}.txt").write_bytes(extended.read_bytes())
        if alpha3:
            target = work / "multi_performance.exe"
            flags = ["/std:c++17", "/EHsc", "/O2", f"/I{source}", f"/Fe:{target}"] if msvc else [
                "-std=c++17", "-O2", f"-I{source}", "-o", str(target)]
            run.command("multi-performance-compile", [executable, *flags, ROOT / "tools/measure_boing_multi.cpp",
                source / "BoingSimulation.cpp", source / "BoingMultiSimulation.cpp"], cwd=work, env=env)
            log = run.command("multi-performance", [target], env=env)
            (run.path / f"multi-performance-{index}.csv").write_bytes(log.read_bytes())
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
    if includes_v110_milestone(version, "alpha.1"):
        return alpha1_preservation(run, fixtures, version)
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


def alpha1_preservation(run, fixtures, version):
    """Bind alpha.1 to the accepted archives while allowing only the approved runtime bridge edits."""
    from tools.boing_distribution import TRANSFORMS, transformed_file

    history = ROOT / "releases" / ALPHA1_HISTORY
    if not history.is_file() or digest(history) != ALPHA1_HISTORY_SHA256:
        raise ValueError("The independently reviewed alpha.1 candidate changed")
    for suffix, expected in V100_RECEIPTS.items():
        path = ROOT / "releases" / f"Amiga-Boing-v1.0.0-{suffix}.json"
        if not path.is_file() or digest(path) != expected:
            raise ValueError(f"Historical v1.0.0 receipt or summary changed: {suffix}")
    local_evidence = ROOT / "Saved/Qualification/v100-release/report.json"
    if local_evidence.is_file() and digest(local_evidence) != "84b31d7a2491886b1ea95ee3cb092c0d83c0e7fcce94c82820f0ad0e54610a57":
        raise ValueError("Original v1.0.0 qualification report changed")
    # The native close guard adds a viewport delegate reference to BoingControls.h.
    edits = {"BoingControls.cpp", "BoingControls.h", "BoingWorldSubsystem.cpp", "BoingWorldSubsystem.h"}
    alpha2 = version == "1.1.0-alpha.2"
    alpha3 = version == "1.1.0-alpha.3"
    alpha4 = version == "1.1.0-alpha.4"
    alpha5 = version == "1.1.0-alpha.5"
    alpha6 = version == "1.1.0-alpha.6"
    beta1 = version == "1.1.0-beta.1"
    beta2 = version == "1.1.0-beta.2"
    alpha7 = version == "1.1.0-alpha.7"
    baseline = "1.1.0-beta.1" if beta2 else "1.1.0-alpha.7" if beta1 else "1.1.0-alpha.6" if alpha7 else "1.1.0-alpha.5" if alpha6 else "1.1.0-alpha.4" if alpha5 else "1.1.0-alpha.3" if alpha4 else "1.1.0-alpha.2" if alpha3 else "1.1.0-alpha.1" if alpha2 else "1.0.0"
    if version == "1.1.0-rc.1":
        baseline = "1.1.0-beta.2"
        edits = set()
    rc2 = version == "1.1.0-rc.2"
    if rc2:
        baseline = "1.1.0-rc.1"
        edits = {"BoingControls.cpp", "BoingControls.h", "BoingControlsTests.cpp", "BoingDemoSettings.cpp",
                 "BoingPresetDialogs.cpp", "BoingScreensaverRuntime.cpp", "BoingWorldSubsystem.h",
                 "Demo_Amiga_Boing.Build.cs"}
    stable = version == "1.1.0"
    if stable:
        baseline = "1.1.0-rc.2"
        edits = {"BoingControls.cpp", "BoingControlsTests.cpp", "BoingBenchmark.cpp", "BoingScreenshot.cpp"}
    if beta2:
        edits = {"BoingControls.cpp", "BoingVisualization.cpp"}
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-beta.1-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8-sig"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Beta.1 technical acceptance is missing or inconsistent")
    if beta1:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingRuntimeTools.cpp",
                      "BoingDisplayTests.cpp", "BoingBallSetTests.cpp", "BoingRoomLibraryTests.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.7-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.7 technical acceptance is missing or inconsistent")
    if alpha7:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingDemoSettings.h",
                      "BoingDemoSettings.cpp", "BoingControlsTests.cpp", "BoingRendering.h",
                      "BoingRendering.cpp", "BoingAudioPlayback.h", "BoingAudioPlayback.cpp",
                      "BoingVisualization.h", "BoingVisualization.cpp", "BoingPresentationPresetTests.cpp",
                      "BoingBallTests.cpp", "BoingBallSetTests.cpp", "BoingRoomLibraryTests.cpp",
                      "Demo_Amiga_Boing.Build.cs"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.6-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.6 technical acceptance is missing or inconsistent")
        report = ROOT / "Saved/Qualification/v110-alpha6-fixture-release/report.json"
        if report.is_file() and digest(report) != "3e4101c1fce72a5621e8159d921de983ba24c10d1211855aea1d192fd4d78c02":
            raise ValueError("Alpha.6 final qualification report changed")
    if alpha6:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingBallDefinition.h",
                      "BoingBallJson.cpp", "BoingBallSet.h", "BoingBallSet.cpp", "BoingBallSetTests.cpp",
                      "BoingRoomLibraryTests.cpp", "BoingFactoryDemonstrations.cpp",
                      "BoingFactoryDemonstrationTests.cpp", "BoingAudioPolicy.h", "BoingAudioPolicy.cpp",
                      "BoingAudioPlayback.h", "BoingAudioPlayback.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.5-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.5 technical acceptance is missing or inconsistent")
        # Keep the baseline raw trial and corrected outcome unchanged.
        report = ROOT / "Saved/Qualification/v110-alpha5-packaging-verified/report.json"
        if report.is_file() and digest(report) != "4ef0e64e1b9ac658225a24c88eb0a203e39485fb266f5c111f5760222a7581c5":
            raise ValueError("Alpha.5 final qualification report changed")
    if alpha5:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingCustomScene.h", "BoingCustomScene.cpp",
                      "BoingBallSetTests.cpp", "BoingRoomLibraryTests.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.4-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.4 technical acceptance is missing or inconsistent")
    if alpha4:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingBallJson.cpp", "BoingBallSetTests.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.3-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.3 technical acceptance is missing or inconsistent")
    if alpha3:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingPresetDialogs.cpp",
                      "BoingAudioPlayback.h", "BoingAudioPlayback.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.2-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.2 technical acceptance is missing or inconsistent")
    if alpha2:
        edits.update(("BoingPresetLibrary.h", "BoingPresetLibrary.cpp", "BoingPresetDialogs.cpp",
                      "BoingRendering.h", "BoingRendering.cpp"))
        receipt = ROOT / "releases/Amiga-Boing-v1.1.0-alpha.1-technical-acceptance-receipt.json"
        if json.loads(receipt.read_text(encoding="utf-8"))["accepted_archive"]["sha256"] != ACCEPTED[baseline]:
            raise ValueError("Alpha.1 technical acceptance is missing or inconsistent")
    preserved = {}
    if rc2:
        baseline_path = ROOT / "releases/Amiga-Boing-v1.1.0-rc.1.zip"
        if digest(baseline_path) != FROZEN_RC1_SHA256 or (ROOT / "etc-identity.json").exists():
            raise ValueError("Frozen RC.1 source changed or the RC.2 legacy identity file remains")
    elif stable:
        from tools.public_release_checksums import digest_file

        baseline_path = ROOT / "releases" / FROZEN_RC2["name"]
        receipt = baseline_path.with_name(baseline_path.stem + "-technical-acceptance-receipt.json")
        if (json.loads(receipt.read_bytes())["accepted_archive"] != FROZEN_RC2
                or baseline_path.stat().st_size != FROZEN_RC2["bytes"]
                or digest_file(baseline_path, "sha256", "sha512") != {
                    name: FROZEN_RC2[name] for name in ("sha256", "sha512")}
                or (ROOT / "etc-identity.json").exists()):
            raise ValueError("Stable baseline source or acceptance receipt does not match frozen RC.2")
    else:
        baseline_path = verified_archive(baseline)
    with zipfile.ZipFile(baseline_path) as archive:
        prefix = f"Amiga-Boing-v{baseline}/"
        manifest = json.loads(archive.read(prefix + "RELEASE_MANIFEST.json"))
        for row in manifest["files"]:
            name = row["path"]
            if rc2 and name == "etc-identity.json":
                continue
            if not (name.startswith(("Content/", "Source/", "Audio/Source/", "Config/")) or name in {
                "Demo_Amiga_Boing.uproject", "etc-identity.json", "docs/V040_ACCEPTANCE_CHECKLIST.md"}):
                continue
            if name.startswith("Source/Demo_Amiga_Boing/") and Path(name).name in edits:
                continue
            path = ROOT / name
            if name in TRANSFORMS:
                match = transformed_file(path, name) == archive.read(prefix + name)
            elif name == "Config/DefaultGame.ini":
                accepted = archive.read(prefix + name).decode("utf-8-sig").replace("\r\n", "\n")
                expected = accepted.replace(f"ProjectVersion={baseline}", f"ProjectVersion={version}")
                if rc2:
                    from tools.boing_identity import PROJECT_IDENTITY
                    fields = "".join(f"{name}={value}\n" for name, value in PROJECT_IDENTITY.items())
                    expected = expected.replace(f"ProjectVersion={version}\n", f"ProjectVersion={version}\n{fields}", 1)
                if alpha2:
                    expected = expected.replace('+MapsToCook=', '+DirectoriesToAlwaysCook=(Path="/Game/Boing/Materials/Ball")\n+MapsToCook=')
                if alpha4:
                    expected = expected.replace('+MapsToCook=', '+DirectoriesToAlwaysCook=(Path="/Game/Boing/Materials/Room")\n+MapsToCook=')
                match = path.read_text(encoding="utf-8-sig") == expected
            elif alpha5 and name == "Source/Demo_Amiga_Boing/Demo_Amiga_Boing.Build.cs":
                accepted = archive.read(prefix + name).decode("utf-8-sig").replace("\r\n", "\n")
                match = path.read_text(encoding="utf-8-sig") == accepted.replace(
                    '"Json", "RHI", "EngineSettings"', '"Json", "RHI", "EngineSettings", "CinematicCamera"')
            else:
                match = digest(path) == row["sha256"]
            if not match:
                raise ValueError(f"Accepted runtime input changed outside {version} scope: {name}")
            preserved[name] = row["sha256"]
    assets = {path.relative_to(ROOT).as_posix() for path in (ROOT / "Content/Boing").rglob("*") if path.is_file()}
    added = {"Content/Boing/Materials/Ball/M_BoingBallCustom.uasset"} if alpha2 else set()
    if alpha4:
        added.add("Content/Boing/Materials/Room/M_BoingRoomSurface.uasset")
    if alpha6:
        added.update(f"Content/Boing/Audio/SW_Boing{bank}{kind}.uasset"
                     for bank in ("Retro", "Soft", "Metallic", "Bells")
                     for kind in ("Floor", "Wall", "Ceiling", "Pair", "Front"))
    if assets != {name for name in preserved if name.startswith("Content/Boing/")} | added:
        raise ValueError("The Boing asset inventory changed outside the permitted additions")
    details = {"archives": len(ACCEPTED) + len(ACCEPTED_WIN64) + 2, "fixtures": len(fixtures),
               "runtime_files": len(preserved), "prior_receipts": len(V100_RECEIPTS)}
    if rc2:
        details["frozen_rc1_source_sha256"] = FROZEN_RC1_SHA256
    if stable:
        from tools.boing_identity import verify_compiled_identity

        verify_compiled_identity(ROOT / "Source/Demo_Amiga_Boing/BoingApplicationIdentity.h", version)
        details["frozen_rc2_source"] = FROZEN_RC2
    json_write(run.path / "preservation.json", {**details, "fixture_files": fixtures, "accepted_runtime_files": preserved,
        "source_archives": ACCEPTED, "binary_archives": ACCEPTED_WIN64, "prior_receipt_hashes": V100_RECEIPTS,
        "alpha1_historical_candidate": {ALPHA1_HISTORY: ALPHA1_HISTORY_SHA256},
        "historical_candidate": {HISTORICAL_CANDIDATE: HISTORICAL_SHA256}})
    return details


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
