# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Promote the exact source and Shipping ZIPs from a completed distribution review."""

import argparse
import json
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory
import zipfile

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.package_boing_win64 import verify_binary
from tools.package_v020 import verify_archive, verify_extracted_project
from tools.qualify_boing import ROOT, digest, fingerprint, project_version


CHECKS = {"source_build_and_editor", "development_gameplay", "shipping_startup_and_exit", "shipping_controls",
          "shipping_displays_and_visuals", "shipping_audible_output", "shipping_extended_gameplay",
          "settings_and_portability", "distribution_security", "distribution_licensing"}


def validate_review(review, source, binary):
    """Require evidence for both unchanged review ZIPs and every distribution gate."""
    if (review.get("version") != "0.9.0" or review.get("project_fingerprint") != fingerprint()
            or review.get("source_sha256") != digest(source) or review.get("binary_sha256") != digest(binary)):
        raise ValueError("The distribution review belongs to different archive bytes or project sources")
    results = review.get("results", {})
    if set(results) != CHECKS:
        raise ValueError("The distribution review is incomplete")
    for name, result in results.items():
        if result.get("status") != "PASS" or not result.get("observations", "").strip() or not result.get("evidence"):
            raise ValueError(f"Distribution gate is unresolved: {name}")
        for record in result["evidence"]:
            path = Path(record["path"])
            if not path.is_absolute() or not path.is_file() or digest(path) != record["sha256"]:
                raise ValueError(f"Distribution verification evidence changed: {name}")


def promote(source, binary, review, *, verify_only=False):
    """Verify both temporary copies before moving either archive into the release folder."""
    if project_version() != "0.9.0":
        raise ValueError("Promotion requires the v0.9.0 development workspace")
    releases = ROOT / "releases"
    payloads = {"Amiga-Boing-v0.9.0": source, "Amiga-Boing-v0.9.0-Win64": binary}
    targets = {name: releases / (name + ".zip") for name in payloads}
    if not verify_only and any(path.exists() for path in targets.values()):
        raise FileExistsError("A v0.9.0 release archive already exists")
    receipts = []
    with TemporaryDirectory(prefix=".boing-review-", dir=releases) as directory:
        work = Path(directory)
        staged = {}
        for name, original in payloads.items():
            path = work / f"{name}.zip"
            shutil.copyfile(original, path)
            count = verify_archive(path, "0.9.0", archive_name=name)
            with zipfile.ZipFile(path) as archive:
                archive.extractall(work)
            if name.endswith("-Win64"):
                verify_binary(work / name)
            else:
                verify_extracted_project(work / name, "0.9.0", workspace=ROOT)
            staged[name] = path
            receipts.append({"archive": str(targets[name]), "files": count, "size": path.stat().st_size, "sha256": digest(path)})
        validate_review(review, *staged.values())
        if not verify_only:
            # Windows rename is same-volume and refuses to replace an existing name.
            moved = []
            try:
                for name, path in staged.items():
                    path.rename(targets[name])
                    moved.append(name)
            except OSError:
                for name in reversed(moved):
                    targets[name].rename(staged[name])
                raise
    return receipts


def main():
    """Read the evidence-backed review and report both archive identities."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("review", type=Path)
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("Promotion requires Windows no-replacement rename semantics")
    print(json.dumps(promote(args.source, args.binary, json.loads(args.review.read_text(encoding="utf-8-sig")),
                             verify_only=args.verify_only), indent=2))


if __name__ == "__main__":
    main()
