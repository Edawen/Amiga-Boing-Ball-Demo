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

from tools.package_boing_win64 import SHIPPING, runtime_inventory, verify_binary
from tools.package_v020 import verify_archive, verify_extracted_project
from tools.qualify_boing import ROOT, digest, fingerprint, project_version


CHECKS = {"source_build_and_editor", "development_gameplay", "shipping_startup_and_exit", "shipping_controls",
          "shipping_displays_and_visuals", "shipping_audible_output", "shipping_extended_gameplay",
          "settings_and_portability", "distribution_security", "distribution_licensing"}
PRODUCTION_CHECKS = CHECKS - {"development_gameplay"} | {"public_evidence"}


def validate_review(review, source, binary, *, version="0.9.0"):
    """Require evidence for both unchanged review ZIPs and every distribution gate."""
    if (review.get("version") != version or review.get("project_fingerprint") != fingerprint()
            or review.get("source_sha256") != digest(source) or review.get("binary_sha256") != digest(binary)):
        raise ValueError("The distribution review belongs to different archive bytes or project sources")
    results = review.get("results", {})
    required = PRODUCTION_CHECKS if version == "1.0.0" else CHECKS
    if set(results) != required:
        raise ValueError("The distribution review is incomplete")
    for name, result in results.items():
        if result.get("status") != "PASS" or not result.get("observations", "").strip() or not result.get("evidence"):
            raise ValueError(f"Distribution gate is unresolved: {name}")
        for record in result["evidence"]:
            path = Path(record["path"])
            if not path.is_absolute() or not path.is_file() or digest(path) != record["sha256"]:
                raise ValueError(f"Distribution verification evidence changed: {name}")


def promote(source, binary, review, *, verify_only=False, version="0.9.0"):
    """Verify both temporary copies before moving either archive into the release folder."""
    if project_version() != version or version not in {"0.9.0", "1.0.0"}:
        raise ValueError("The review version must match the development workspace")
    if version == "1.0.0" and review.get("scope") != "internal-production-review":
        raise ValueError("The production pair can only be frozen for internal review")
    releases = ROOT / "releases"
    payloads = {f"Amiga-Boing-v{version}": source, f"Amiga-Boing-v{version}-Win64": binary}
    targets = {name: releases / (name + ".zip") for name in payloads}
    if not verify_only and any(path.exists() for path in targets.values()):
        raise FileExistsError("A release archive already exists for this version")
    receipts = []
    with TemporaryDirectory(prefix=".boing-review-", dir=releases) as directory:
        work = Path(directory)
        staged = {}
        for name, original in payloads.items():
            path = work / f"{name}.zip"
            shutil.copyfile(original, path)
            count = verify_archive(path, version, archive_name=name)
            with zipfile.ZipFile(path) as archive:
                archive.extractall(work)
            if name.endswith("-Win64"):
                verify_binary(work / name)
            else:
                verify_extracted_project(work / name, version, workspace=ROOT)
            staged[name] = path
            receipts.append({"archive": str(targets[name]), "files": count, "size": path.stat().st_size, "sha256": digest(path)})
        if version == "1.0.0":
            source_name, binary_name = payloads
            files = runtime_inventory(json.loads((work / binary_name / "RELEASE_MANIFEST.json").read_text(encoding="utf-8")))
            evidence = work / source_name / "docs/evidence/standalone"
            for result_name in ("shipping-1080p.json", "shipping-2160p.json", "shipping-soak.json"):
                result = json.loads((evidence / result_name).read_text(encoding="utf-8"))
                if (result.get("status") != "PASS" or result.get("runtime_files") != files
                        or result.get("executable_sha256") != files.get(SHIPPING)):
                    raise ValueError(f"Shipping evidence does not match the binary manifest: {result_name}")
        validate_review(review, *staged.values(), version=version)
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
    parser.add_argument("--version", choices=("0.9.0", "1.0.0"), default="0.9.0",
                        help="1.0.0 freezes internal review candidates")
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("Promotion requires Windows no-replacement rename semantics")
    print(json.dumps(promote(args.source, args.binary, json.loads(args.review.read_text(encoding="utf-8-sig")),
                             verify_only=args.verify_only, version=args.version), indent=2))


if __name__ == "__main__":
    main()
