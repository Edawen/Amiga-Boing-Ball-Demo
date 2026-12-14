# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Stage a Win64 Shipping ZIP and verify a fresh extraction before promotion."""

import argparse
import json
from pathlib import Path
import re
import shutil
import sys
from tempfile import TemporaryDirectory
import zipfile

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.boing_identity import uses_legacy_identity
from tools.package_v020 import MANIFEST, verify_archive
from tools.qualify_boing import ROOT, digest, json_write, project_version


PROJECT = "Demo_Amiga_Boing"
SHIPPING = f"{PROJECT}/Binaries/Win64/{PROJECT}-Win64-Shipping.exe"
DOCS = ("INSTALLATION.md", "QUICK_START.md", "USER_GUIDE.md", "THIRD_PARTY_NOTICES.md", "LICENSE.md")
USER_DOCS = (*DOCS, "AUDIO_CONTROLS.md", "DEMONSTRATION_CONTROLS.md", "INPUT_BINDINGS.md", "SETTINGS.md")
EXCLUDED = {"remotecontrol", "modelcontextprotocol", "androidfileserver", "pythonscriptplugin", "unrealeditor",
            "remote_execution", "unreal-remote-cli", "mcptests", "intermediate", "saved", "crashreportclient",
            "d3d12sdklayers.dll", "dbghelp.dll"}
RUNTIME_SUFFIXES = {".exe", ".dll", ".json", ".pak", ".utoc", ".ucas", ".bin", ".ini", ".txt"}
COMPONENT_NOTICES = {
    "tbb12.dll": "oneTBB_LICENSE.txt",
    "d3d12core.dll": "AgilitySDK_v1.618.5.license",
    "directml.dll": "DirectML_v1.15.4.license",
    "msquic.dll": "MsQuic_License.txt",
    "gfsdk_aftermath_lib.x64.dll": "NVIDIA Aftermath SDK_v2025.5.0.251114 (a5c10ac5-23d6-4a87-9630-a522f9e02023).license",
    "libogg_64.dll": "libOgg_v1.3.5.LICENSE.txt",
    "libvorbis_64.dll": "libvorbis_v1.3.7.LICENSE.txt",
    "onnxruntime.dll": "Onnxruntime_v1.24.1.license",
}


def runtime_files(root):
    """Select UAT's packaged runtime without logs, debug payloads or developer tools."""
    for path in sorted(root.rglob("*")):
        rel = path.relative_to(root)
        name = rel.as_posix().casefold()
        if (not path.is_file() or path.is_symlink() or path.suffix.lower() not in RUNTIME_SUFFIXES
                or name.startswith("engine/extras/") or any(fragment in name for fragment in EXCLUDED)):
            continue
        if path.suffix.lower() == ".exe" and rel.as_posix() not in {PROJECT + ".exe", SHIPPING}:
            continue
        if rel.parts[0] in {"Engine", PROJECT} or rel.as_posix() in {PROJECT + ".exe", "NOTICES.txt"}:
            yield rel.as_posix(), path


def verify_binary(stage, version=None):
    """Require only supported runtime layout, documentation and the Shipping payload."""
    for name in (f"{PROJECT}.exe", SHIPPING, "README.md", "NOTICES.txt", *USER_DOCS):
        if not (stage / name).is_file():
            raise ValueError(f"Missing Win64 runtime member: {name}")
    manifest_path = stage / MANIFEST
    if version is None:
        version = json.loads(manifest_path.read_bytes())["version"] if manifest_path.is_file() else project_version()
    if (stage / f"{PROJECT}/etc-identity.json").is_file() != uses_legacy_identity(version):
        raise ValueError("Staged identity file does not match the distribution version")
    if not uses_legacy_identity(version):
        from tools.boing_windows_identity import verify

        for name in (f"{PROJECT}.exe", SHIPPING):
            verify((stage / name).resolve(), version)
    paks = stage / PROJECT / "Content/Paks"
    if any(not list(paks.glob(f"*{extension}")) for extension in (".pak", ".utoc", ".ucas")):
        raise ValueError("Incomplete Unreal Win64 cooked content")
    runtime = dict(runtime_files(stage))
    notices = {f"ThirdPartyLicenses/{COMPONENT_NOTICES[Path(name).name.lower()]}" for name in runtime
               if Path(name).name.lower() in COMPONENT_NOTICES}
    allowed = set(runtime) | set(USER_DOCS) | notices | {"README.md", MANIFEST}
    observed = {path.relative_to(stage).as_posix() for path in stage.rglob("*") if path.is_file()}
    if observed - allowed or notices - observed:
        raise ValueError(f"Unexpected payload or missing component notice: {sorted((observed - allowed) | (notices - observed))}")
    for name in ("README.md", *USER_DOCS):
        for link in re.findall(r"\]\(([^)]+)\)", (stage / name).read_text(encoding="utf-8")):
            link = link.split("#", 1)[0]
            if link and ":" not in link and not (stage / link).is_file():
                raise ValueError(f"Unresolved binary documentation link in {name}: {link}")


def review_package(cooked, destination, engine):
    """Build and extract a temporary ZIP, then return its observed digest and metadata."""
    version = project_version()
    name = f"Amiga-Boing-v{version}-Win64"
    with TemporaryDirectory(prefix="boing-win64-", dir=destination.parent) as work:
        work = Path(work)
        stage = work / name
        stage.mkdir()
        runtime = dict(runtime_files(cooked))
        for rel, source in runtime.items():
            target = stage / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
        if not uses_legacy_identity(version):
            from tools.boing_windows_identity import stamp

            for executable_name in (f"{PROJECT}.exe", SHIPPING):
                stamp((stage / executable_name).resolve(), version)
        for doc in USER_DOCS:
            shutil.copyfile(ROOT / "docs" / doc, stage / doc)
        notices = stage / "ThirdPartyLicenses"
        notices.mkdir()
        for notice in sorted({COMPONENT_NOTICES[Path(path).name.lower()] for path in runtime
                              if Path(path).name.lower() in COMPONENT_NOTICES}):
            shutil.copyfile(engine / "Source/ThirdParty/Licenses" / notice, notices / notice)
        (stage / "README.md").write_text(f"# Amiga Boing {version} for Windows x64\n\n"
            "Open [Quick start](QUICK_START.md) or [Installation](INSTALLATION.md). See the "
            "[license](LICENSE.md) and [third-party notices](THIRD_PARTY_NOTICES.md).\n", encoding="utf-8")
        verify_binary(stage, version)
        files = [{"path": path.relative_to(stage).as_posix(), "size": path.stat().st_size, "sha256": digest(path)}
                 for path in sorted(stage.rglob("*")) if path.is_file()]
        json_write(stage / MANIFEST, {"version": version, "platform": "Win64", "configuration": "Shipping", "files": files})
        candidate = work / destination.name
        with zipfile.ZipFile(candidate, "w", zipfile.ZIP_DEFLATED) as archive:
            for path in sorted(stage.rglob("*")):
                if path.is_file():
                    archive.write(path, path.relative_to(work).as_posix())
        count = verify_archive(candidate, version, archive_name=name)
        extraction = work / "verification"
        with zipfile.ZipFile(candidate) as archive:
            archive.extractall(extraction)
        verify_binary(extraction / name)
        receipt = {"archive": str(destination), "files": count, "bytes": candidate.stat().st_size, "sha256": digest(candidate)}
        with destination.open("xb") as output, candidate.open("rb") as source:
            shutil.copyfileobj(source, output)
    return receipt


def runtime_inventory(manifest):
    """Read the exact executable, cooked data and runtime DLLs recorded by a manifest."""
    return {p["path"]: p["sha256"] for p in manifest["files"] if p["path"].startswith(("Engine/", PROJECT))}


def main():
    """Write a review archive or promote the same independently verified runtime."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cooked", type=Path, help="UAT's archived Win64 directory")
    parser.add_argument("output", type=Path, help="new review ZIP in an evidence directory")
    parser.add_argument("--engine", type=Path, required=True, help="matching Unreal Engine directory containing Source and Binaries")
    args = parser.parse_args()
    if args.output.resolve().parent == (ROOT / "releases").resolve():
        parser.error("Stage the review ZIP outside releases before independent qualification")
    print(json.dumps(review_package(args.cooked, args.output, args.engine)))


if __name__ == "__main__":
    main()
