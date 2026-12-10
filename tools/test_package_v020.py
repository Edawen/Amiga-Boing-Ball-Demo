# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise the production ZIP verifier with isolated fixture archives."""

import json
from pathlib import Path
import tempfile
import unittest
import zipfile

from tools.package_v020 import MANIFEST, RELEASE, file_record, verify_archive


class PackagingTests(unittest.TestCase):
    """Check manifest coverage, hashes, and archive path validation."""

    def verify_fixture(self, name="docs/example.md", data=b"actual", recorded=b"actual", extra=False):
        """Create one fixture and return the production verifier's count."""
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / "fixture.zip"
            with zipfile.ZipFile(archive, "w") as zipped:
                member = zipfile.ZipInfo(f"{RELEASE}/{name}")
                member.filename = f"{RELEASE}/{name}"
                zipped.writestr(member, data)
                if extra:
                    zipped.writestr(f"{RELEASE}/unexpected", b"extra")
                zipped.writestr(f"{RELEASE}/{MANIFEST}", json.dumps({
                    "version": "0.2.0", "files": [file_record(name, recorded)],
                }))
            return verify_archive(archive)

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
