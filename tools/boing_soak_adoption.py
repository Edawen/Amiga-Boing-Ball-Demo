# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Adopt completed paired soaks only when the exact measured runtime is still current."""

import json
from pathlib import Path
from shutil import copy2

from tools.qualify_boing import ROOT, digest, fingerprint_files, inventory_fingerprint, json_write


# These qualification and test modules know how to revalidate old evidence.
# Everything else, including the original measurement runner and scene inputs, must match.
ADOPTION_TOOL_FILES = {
    "tools/boing_soak_adoption.py",
    "tools/boing_qualification_editor.py",
    "tools/qualify_boing.py",
    "tools/test_boing_soak_adoption.py",
}
REQUIRED = (
    "soak/launch.json", "soak/resources.csv", "soak/soak.json", "soak/unreal.log",
    "multi-soak/launch.json", "multi-soak/resources.csv", "multi-soak/soak.json", "multi-soak/unreal.log",
    "multi-soak/input-library.json",
)
OPTIONAL = (
    "multi-soak/moving-shadows-1.png", "multi-soak/moving-shadows-2.png", "multi-soak/moving-shadows-3.png",
    "multi-soak/moving-shadows.json",
)


def verify_identity(previous, current, editor_sha256, expected):
    """Reject altered provenance, any runtime source drift, or a different compiled module."""
    saved = previous["files"]
    if inventory_fingerprint(saved) != expected or previous["project_fingerprint"] != expected:
        raise ValueError("Paired soak source inventory is incomplete or has an incorrect fingerprint")
    changed = {key for key in saved.keys() | current.keys() if saved.get(key) != current.get(key)}
    if changed - ADOPTION_TOOL_FILES or previous["editor_module_sha256"] != editor_sha256:
        raise ValueError("Paired soak runtime files or compiled module changed")
    return sorted(changed)


def checked_evidence(source, inventory, relative):
    """Read an exact hash-bound file inside the prior run's folder."""
    path = (source / relative).resolve()
    record = inventory.get(relative, {})
    if (not path.is_relative_to(source) or not path.is_file()
            or path.stat().st_size != record.get("size") or digest(path) != record.get("sha256")):
        raise ValueError(f"Paired soak evidence changed or is missing: {relative}")
    return path


def adopt(run, report_path):
    """Copy both genuine sessions and retain the original report and measured identity."""
    report_path = report_path.resolve()
    with report_path.open(encoding="utf-8-sig") as stream:
        previous = json.load(stream)
    if (previous.get("application_version") != run.report["application_version"]
            or previous.get("results", {}).get("soak", {}).get("status") != "PASS"
            or previous.get("integrity_error") or previous.get("cleanup_errors")
            or not previous.get("finished_utc")):
        raise ValueError("Paired soak evidence requires a completed intact soak from this application version")
    source = report_path.parent
    inventory = previous["evidence"]
    identity = checked_evidence(source, inventory, "soak-source-identity.json")
    original = json.loads(identity.read_bytes())
    module = ROOT / "Binaries/Win64/UnrealEditor-Demo_Amiga_Boing.dll"
    changed = verify_identity(original, fingerprint_files(), digest(module), previous["project_fingerprint"])
    names = REQUIRED + tuple(name for name in OPTIONAL if name in inventory)
    files = {name: checked_evidence(source, inventory, name) for name in names}
    measured_engine = Path(original["engine_file"]).resolve()
    if (getattr(run.args, "engine", None) and run.args.engine.resolve() != measured_engine
            or digest(measured_engine) != original["engine_sha256"]):
        raise ValueError("Paired soak used a different Unreal executable")
    for session in ("soak", "multi-soak"):
        launch = json.loads(files[f"{session}/launch.json"].read_bytes())
        if Path(launch[0]).resolve() != measured_engine or Path(launch[1]).resolve() != ROOT/"Demo_Amiga_Boing.uproject":
            raise ValueError(f"Paired soak launch identity changed: {session}")
    provenance = run.path / "adopted-soak-source"
    provenance.mkdir()
    copy2(report_path, provenance / "source-qualification.json")
    copy2(identity, provenance / identity.name)
    if previous["results"].get("performance", {}).get("status") == "FAIL":
        comparison = provenance / "performance-failure"
        comparison.mkdir()
        measurements = ("performance/comparison.json", "performance/summary.json",
            *(f"performance-request/captures/1080p-fixed-{i}.csv" for i in range(1, 4)))
        for name in measurements:
            path = checked_evidence(source, inventory, name)
            copy2(path, comparison / path.name)
    for name, path in files.items():
        target = run.path / name
        target.parent.mkdir(exist_ok=True)
        copy2(path, target)
    metadata = {"source_run_id": previous["run_id"], "source_report_sha256": digest(report_path),
                "source_project_fingerprint": previous["project_fingerprint"], "qualification_tool_changes": changed,
                "editor_module_sha256": original["editor_module_sha256"], "engine_sha256": original["engine_sha256"]}
    json_write(provenance / "adoption.json", metadata)
    return metadata
