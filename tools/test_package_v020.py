# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise the production ZIP verifier with isolated fixture archives."""

import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zipfile

from tools.package_v020 import (BETA1, BETA1_REVIEW_FILES, BETA2_USABILITY_CAPTURES, MANIFEST, add_animation_evidence,
                                add_performance_evidence, alpha2_material_evidence, beta1_runtime_evidence,
                                beta2_usability_evidence, file_record, verify_archive, verify_png)


class PackagingTests(unittest.TestCase):
    """Check manifest coverage, hashes, and archive path validation."""

    def test_beta2_binds_native_usability_inventory_to_current_run(self):
        """Require matching current capture hashes and pass the expected sizes to PNG verification."""
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            images = {}
            for name in BETA2_USABILITY_CAPTURES:
                data = name.encode()
                (folder / name).write_bytes(data)
                images[name] = file_record(name, data)["sha256"]
            review = {"run_id": "current", "status": "PASS", "reviewer": "Fixture", "observations": "Test",
                      "images": images}
            (folder / "review.json").write_text(json.dumps(review), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "current Release run"):
                beta2_usability_evidence(folder, {"run_id": "previous"})
            with patch("tools.package_v020.verify_png") as verify:
                paths = beta2_usability_evidence(folder, {"run_id": "current"})
                self.assertEqual(set(paths), {"review.json", *images})
                for name, size in BETA2_USABILITY_CAPTURES.items():
                    verify.assert_any_call(folder / name, size)
                (folder / "telemetry-1080p.png").write_bytes(b"changed")
                with self.assertRaisesRegex(ValueError, "changed after review"):
                    beta2_usability_evidence(folder, {"run_id": "current"})

    def test_beta1_requires_current_hashed_cooked_evidence(self):
        """Reject stale fingerprints, missing native evidence and changed file contents."""
        report = {"project_fingerprint": "current"}
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            review = root / "review.json"
            files = dict.fromkeys(BETA1_REVIEW_FILES, "0" * 64)
            details = dict(version=BETA1, status="PASS", reviewer="Fixture", project_fingerprint="stale", files=files)
            review.write_text(json.dumps(details), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "stale"):
                beta1_runtime_evidence(root, report)
            details["project_fingerprint"] = "current"
            review.write_text(json.dumps(dict(details, files={})), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Incomplete"):
                beta1_runtime_evidence(root, report)
            review.write_text(json.dumps(details), encoding="utf-8")
            for name in files:
                (root / name).write_bytes(b"Changed content")
            with self.assertRaisesRegex(ValueError, "evidence hash mismatch"):
                beta1_runtime_evidence(root, report)

    def test_alpha2_evidence_rejects_wrong_revision(self):
        """Material evidence from a different project revision cannot qualify an archive."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "review.json").write_text(json.dumps({
                "status": "PASS", "reviewer": "Test fixture", "project_fingerprint": "previous",
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "qualified project"):
                alpha2_material_evidence(root, {"project_fingerprint": "current"})

    def test_alpha2_evidence_rejects_missing_materials(self):
        """A review without the required images fails before archive promotion."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "review.json").write_text(json.dumps({
                "status": "PASS", "reviewer": "Test fixture", "project_fingerprint": "current", "images": {},
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "inventory is incomplete"):
                alpha2_material_evidence(root, {"project_fingerprint": "current"})

    def test_performance_archive_rejects_short_wall_time(self):
        """Real time and simulated time must both cover the full continuous run."""
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            (work / "soak.json").write_text(json.dumps({
                "wall_seconds": 1799.9,
                "simulated_seconds": 1800,
                "out_of_bounds": 0,
                "impacts": dict.fromkeys(("left", "right", "front", "back", "floor", "ceiling"), 1),
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "30-minute"):
                add_performance_evidence(work, {})

    def verify_fixture(self, name="docs/example.md", data=b"actual", recorded=b"actual", extra=False, version="0.2.0"):
        """Create one fixture and return the production verifier's count."""
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / "fixture.zip"
            release = f"Amiga-Boing-v{version}"
            with zipfile.ZipFile(archive, "w") as zipped:
                member = zipfile.ZipInfo(f"{release}/{name}")
                member.filename = f"{release}/{name}"
                zipped.writestr(member, data)
                if extra:
                    zipped.writestr(f"{release}/unexpected", b"extra")
                zipped.writestr(f"{release}/{MANIFEST}", json.dumps({
                    "version": version, "files": [file_record(name, recorded)],
                }))
            return verify_archive(archive, version)

    def test_valid_archive(self):
        """A canonical archive with complete manifest coverage passes."""
        self.assertEqual(self.verify_fixture(), 2)

    def test_unlisted_member(self):
        """An extra archive member fails coverage verification."""
        with self.assertRaisesRegex(ValueError, "coverage"):
            self.verify_fixture(extra=True)

    def test_wrong_checksum(self):
        """A same-size payload alteration fails checksum verification."""
        with self.assertRaisesRegex(ValueError, "mismatch"):
            self.verify_fixture(recorded=b"wrong!")

    def test_backslash_rejected(self):
        """Windows separators are invalid inside the distributable."""
        with self.assertRaisesRegex(ValueError, "Invalid archive path"):
            self.verify_fixture(name=r"docs\example.md")

    def test_animation_manifest(self):
        """Verify the production manifest reader with a v0.3.0 root and version."""
        self.assertEqual(self.verify_fixture(version="0.3.0"), 2)

    def test_rendering_manifest(self):
        """Verify the established manifest verifier on a v0.4.0 archive root."""
        self.assertEqual(self.verify_fixture(version="0.4.0"), 2)

    def test_truncated_png_rejected(self):
        """Reject a screenshot fragment before staging a release."""
        with tempfile.TemporaryDirectory() as directory:
            shot = Path(directory) / "truncated.png"
            shot.write_bytes(b"\x89PNG\r\n\x1a\n")
            with self.assertRaisesRegex(ValueError, "Incomplete PNG"):
                verify_png(shot, (1920, 1080))

    def test_animation_requires_in_bounds_live_run_and_reset(self):
        """Exercise the live evidence gate without creating or promoting an archive."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            args = SimpleNamespace(
                build=root / "build.json",
                build_log=root / "build.log",
                simulation=root / "simulation.txt",
                python_tests=root / "python-tests.txt",
                pie_log=root / "pie.txt",
            )
            args.build_log.write_text("Result: Succeeded\n", encoding="utf-8")
            args.python_tests.write_text("Ran 13 tests in 0.100s\n\nOK\n", encoding="utf-8")
            args.build.write_text('{"success":true,"result":{"build_succeeded":true,"exit_code":0}}')
            args.simulation.write_text("samples=72000\n5 native simulation suites passed\n", encoding="utf-16")
            pie = (
                "phase=begin simulated_s=0.0\n"
                "phase=end simulated_s=603.0 impacts=(-X:1,+X:1,-Y:1,+Y:1,floor:1,ceiling:1) "
                "presented=36000 out_of_bounds=0 max_position_error_cm=0.0\n"
                "phase=begin simulated_s=0.0\n"
            )
            args.pie_log.write_text(pie)
            inputs = {}
            add_animation_evidence(args, inputs)
            self.assertEqual(inputs["docs/evidence/build.log"], args.build_log)
            self.assertEqual(inputs["docs/evidence/python-tests.txt"], args.python_tests)
            self.assertEqual(len(inputs), 5)
            args.python_tests.write_text("FAILED (failures=1)\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Python regression"):
                add_animation_evidence(args, {})
            args.python_tests.write_text("Ran 13 tests in 0.100s\n\nOK\n", encoding="utf-8")
            args.pie_log.write_text(pie.replace("out_of_bounds=0", "out_of_bounds=1"))
            with self.assertRaisesRegex(ValueError, "10-minute PIE run"):
                add_animation_evidence(args, {})
