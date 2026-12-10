# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Stage and verify the Edward Teach Computing Amiga Boing v0.2.0 source release.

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
SENSITIVE = re.compile(
    r"(?im)^\s*(?:securitytoken|password|secret|apikey|access_token)\s*="
    r"|-----BEGIN [A-Z ]*PRIVATE KEY-----"
)


def file_record(path, data):
    """Describe a manifest member using its canonical POSIX path and bytes."""
    return {"path": path, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def verify_archive(archive):
    """Verify ZIP CRC, canonical member names, manifest coverage and each digest."""
    with zipfile.ZipFile(archive) as zipped:
        if zipped.testzip() is not None:
            raise ValueError("ZIP integrity check failed")
        prefix = RELEASE + "/"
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
        if (manifest["version"] != "0.2.0" or MANIFEST in paths
                or len(set(paths)) != len(paths)
                or {prefix + path for path in paths} != set(names) - {prefix + MANIFEST}):
            raise ValueError("Manifest coverage mismatch")
        for entry in entries:
            path = entry["path"]
            if entry != file_record(path, zipped.read(prefix + path)):
                raise ValueError(f"Manifest mismatch: {path}")
        return len(names)


def stage_project(root, stage, args):
    """Copy allowlisted project files and validate explicitly selected evidence."""
    inputs = {name: root / name for name in REQUIRED}
    sources = list((root / "Source").rglob("*.cpp"))
    if not sources:
        raise ValueError("Missing project C++ source")
    for folder, suffixes in (
        ("Config", {".ini"}), ("Source", {".cs", ".h", ".cpp", ".hpp"}),
        ("tools", {".py"}), ("docs", {".md"}),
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
    for name, size in SCREENSHOTS.items():
        shot = getattr(args, name.replace("-", "_"))
        with shot.open("rb") as stream:
            header = stream.read(24)
        if (len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n"
                or header[12:16] != b"IHDR" or struct.unpack(">II", header[16:24]) != size):
            raise ValueError(f"Invalid PNG dimensions for {name}")
        inputs[f"docs/screenshots/{name}.png"] = shot
    if len({inputs[f"docs/screenshots/{name}.png"].resolve() for name in SCREENSHOTS}) != len(SCREENSHOTS):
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
        raise ValueError("Supply a passing strict qualification report for the v0.2.0 scene")
    inputs["docs/evidence/qualification.json"] = args.qualification
    for rel, source in sorted(inputs.items()):
        if not source.is_file():
            raise FileNotFoundError(source)
        target = stage / rel
        target.parent.mkdir(parents=True, exist_ok=True)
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


def verify_extracted_project(stage):
    """Check the extracted candidate's required files, config and local links."""
    required = (
        *REQUIRED, MANIFEST, "docs/evidence/qualification.json",
        *(f"docs/screenshots/{name}.png" for name in SCREENSHOTS),
    )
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
        if path.suffix in {".ini", ".md", ".py", ".json", ".cs", ".h", ".cpp"}:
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
    for name in (*SCREENSHOTS, "qualification"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--verify-only", action="store_true", help="verify without replacing the candidate")
    args = parser.parse_args()
    releases = ROOT / "releases"
    releases.mkdir(exist_ok=True)
    output = releases / (RELEASE + ".zip")
    # TemporaryDirectory owns precisely this newly created child.
    with tempfile.TemporaryDirectory(prefix=".boing-v020-", dir=releases) as directory:
        work = Path(directory)
        stage = work / RELEASE
        stage_project(ROOT, stage, args)
        entries = [file_record(p.relative_to(stage).as_posix(), p.read_bytes())
                   for p in sorted(stage.rglob("*")) if p.is_file()]
        (stage / MANIFEST).write_text(
            json.dumps({"version": "0.2.0", "files": entries}, indent=2) + "\n",
            encoding="utf-8",
        )
        temporary_archive = work / output.name
        with zipfile.ZipFile(temporary_archive, "w", zipfile.ZIP_DEFLATED) as archive:
            for path in sorted(stage.rglob("*")):
                if path.is_file():
                    archive.write(path, path.relative_to(work).as_posix())
        count = verify_archive(temporary_archive)
        extraction = work / "verification"
        with zipfile.ZipFile(temporary_archive) as archive:
            archive.extractall(extraction)
        verify_extracted_project(extraction / RELEASE)
        digest = hashlib.sha256(temporary_archive.read_bytes()).hexdigest()
        size = temporary_archive.stat().st_size
        if not args.verify_only:
            temporary_archive.replace(output)
    print(json.dumps({"archive": str(output), "files": count, "bytes": size,
                      "sha256": digest, "promoted": not args.verify_only}))


if __name__ == "__main__":
    main()
