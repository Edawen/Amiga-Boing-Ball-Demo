# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Stage and verify Edward Teach Computing Amiga Boing source releases.

Explicit evidence paths keep draft captures out of the candidate. The current
candidate survives validation errors because promotion is the last operation.
"""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import struct
import tempfile
import zipfile
import zlib


ROOT = Path(__file__).resolve().parents[1]
RELEASE = "Amiga-Boing-v0.2.0"
MAP = "/Game/Boing/Maps/L_Boing"
MANIFEST = "RELEASE_MANIFEST.json"
DOCUMENTS = (
    "DESIGN", "ARCHITECTURE", "SCENE_CONSTRUCTION", "DEVELOPER_GUIDE", "TEST_PLAN",
    "TEST_RESULTS", "KNOWN_ISSUES", "RELEASE_PACKAGING", "BALL_GEOMETRY",
    "CHECKERBOARD_MATERIAL", "LIGHTING", "VISUAL_COMPARISON", "V020_ACCEPTANCE_CHECKLIST",
)
REQUIRED = (
    "Demo_Amiga_Boing.uproject", "etc-identity.json", "Config/DefaultEngine.ini",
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
SENSITIVE = re.compile(
    r"(?im)^\s*(?:securitytoken|password|secret|apikey|access_token)\s*="
    r"|-----BEGIN [A-Z ]*PRIVATE KEY-----"
)


def file_record(path, data):
    """Describe a manifest member using its canonical POSIX path and bytes."""
    return {"path": path, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def verify_archive(archive, version="0.2.0"):
    """Verify ZIP CRC, canonical member names, manifest coverage and each digest."""
    with zipfile.ZipFile(archive) as zipped:
        if zipped.testzip() is not None:
            raise ValueError("ZIP integrity check failed")
        prefix = f"Amiga-Boing-v{version}/"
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


def stage_project(root, stage, args):
    """Copy allowlisted project files and validate explicitly selected evidence."""
    animation = args.version == "0.3.0"
    screenshots = ANIMATION_SCREENSHOTS if animation else SCREENSHOTS
    inputs = {name: root / name for name in (*REQUIRED, *(ANIMATION_FILES if animation else ()))}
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
            or checks["active_level"]["detail"].get("actor_count") != 12
            or "BoingBall" not in checks["active_level"]["detail"].get("actors", [])):
        raise ValueError("Supply a passing strict qualification report for the Boing scene")
    inputs["docs/evidence/qualification.json"] = args.qualification
    if animation:
        add_animation_evidence(args, inputs)
    for rel, source in sorted(inputs.items()):
        if not source.is_file():
            raise FileNotFoundError(source)
        target = stage / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        if animation and Path(rel).parent.as_posix() == "docs/evidence" and Path(rel).name in ANIMATION_TRANSCRIPTS:
            target.write_text(read_transcript(source), encoding="utf-8")
        else:
            shutil.copyfile(source, target)
    engine = stage / "Config/DefaultEngine.ini"
    config = engine.read_text(encoding="utf-8-sig")
    config = re.sub(r"(?im)^\s*SecurityToken=.*$", "", config)
    config = re.sub(r"(?m)^EditorStartupMap=.*$", f"EditorStartupMap={MAP}.L_Boing", config)
    if f"EditorStartupMap={MAP}.L_Boing" not in config or "GameDefaultMap=None" not in config:
        raise ValueError("Unexpected startup map configuration")
    afs = config.split("[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]", 1)
    if len(afs) == 2:
        section, separator, rest = afs[1].partition("\n[")
        section = re.sub(r"(?m)^(bEnablePlugin|bAllowNetworkConnection)=.*$", r"\1=False", section)
        config = afs[0] + "[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]" + section + separator + rest
    engine.write_text(config, encoding="utf-8")


def verify_extracted_project(stage, version="0.2.0"):
    """Check the extracted candidate's required files, config and local links."""
    animation = version == "0.3.0"
    screenshots = ANIMATION_SCREENSHOTS if animation else SCREENSHOTS
    required = [
        *REQUIRED, MANIFEST, "docs/evidence/qualification.json",
        *(f"docs/screenshots/{name}.png" for name in screenshots),
    ]
    if animation:
        required.extend(ANIMATION_FILES)
        required.extend(f"docs/evidence/{name}" for name in ANIMATION_EVIDENCE.values())
    for rel in required:
        if not (stage / rel).is_file():
            raise FileNotFoundError(f"Missing extracted release file: {rel}")
    config = (stage / "Config/DefaultEngine.ini").read_text(encoding="utf-8")
    if (f"EditorStartupMap={MAP}.L_Boing" not in config
            or "GameDefaultMap=None" not in config):
        raise ValueError("Extracted project has invalid startup map settings")
    identity = json.loads((stage / "etc-identity.json").read_text(encoding="utf-8-sig"))
    if identity != {
        "ETC_ORGANIZATION_NAME": "Edward Teach Computing",
        "ETC_COPYRIGHT_NOTICE": "Copyright © 2026 Edward Teach Computing. All rights reserved.",
    }:
        raise ValueError("Extracted organizational identity differs from the accepted release")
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
        if path.suffix in {".ini", ".md", ".py", ".json", ".cs", ".h", ".cpp", ".txt", ".log"}:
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
    parser.add_argument("--version", choices=("0.2.0", "0.3.0"), default="0.2.0")
    animation_flags = tuple(field.replace("_", "-") for field in ANIMATION_EVIDENCE)
    for name in (*SCREENSHOTS, "qualification", *animation_flags):
        parser.add_argument("--" + name, type=Path)
    parser.add_argument("--verify-only", action="store_true", help="verify without replacing the candidate")
    args = parser.parse_args()
    animation = args.version == "0.3.0"
    evidence = (*ANIMATION_SCREENSHOTS, *animation_flags) if animation else SCREENSHOTS
    for name in (*evidence, "qualification"):
        if getattr(args, name.replace("-", "_")) is None:
            parser.error(f"--{name} is required for v{args.version}")
    releases = ROOT / "releases"
    releases.mkdir(exist_ok=True)
    release = f"Amiga-Boing-v{args.version}"
    output = releases / (release + ".zip")
    if not animation and not args.verify_only and output.exists():
        parser.error("The accepted v0.2.0 archive is protected. Use --verify-only.")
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
        verify_extracted_project(extraction / release, args.version)
        digest = hashlib.sha256(temporary_archive.read_bytes()).hexdigest()
        size = temporary_archive.stat().st_size
        if not args.verify_only:
            temporary_archive.replace(output)
    print(json.dumps({"archive": str(output), "files": count, "bytes": size,
                      "sha256": digest, "promoted": not args.verify_only}))


if __name__ == "__main__":
    main()
