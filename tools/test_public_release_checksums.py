# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise the public checksum generator using small, independent fixtures."""

import hashlib
from pathlib import Path
import tempfile
import unittest

from tools import public_release_checksums as checksums


class PublicReleaseChecksumTests(unittest.TestCase):
    """Test byte-level hashes and protection of previously generated manifests."""

    def test_generation_verification_and_tampering(self):
        """Verify exact output and detect a modified artifact."""
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            first, second = root / "A Setup.exe", root / "z.zip"
            first.write_bytes(b"abc")
            second.write_bytes(b"")
            self.assertEqual(checksums.generate(root, [second.name, first.name]), 2)
            for algorithm, filename in checksums.ALGORITHMS.items():
                expected = "".join(
                    f"{hashlib.new(algorithm, data).hexdigest()}  {path.name}\n"
                    for path, data in ((first, b"abc"), (second, b""))
                ).encode()
                self.assertEqual((root / filename).read_bytes(), expected)
            self.assertEqual(checksums.generate(root, [first.name, second.name]), 2)
            first.write_bytes(b"altered")
            with self.assertRaisesRegex(ValueError, "sha256 mismatch"):
                checksums.verify(root)
            with self.assertRaisesRegex(ValueError, "Existing manifest differs"):
                checksums.generate(root, [first.name, second.name])

    def test_coverage_and_syntax(self):
        """Reject circular entries, unsafe names, and differing coverage."""
        for name in ("SHA256SUMS.txt", "sha512sums.txt", "../a.zip", "A\nB.zip"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                checksums.manifest_bytes({name: "0" * 128}, "sha512")
        for line in (b"A" * 128 + b"  file.zip\n", b"a" * 128 + b" file.zip\n",
                     b"a" * 128 + b"  file.zip\r\n", b"a" * 128 + b"  file.zip"):
            with self.subTest(line=line), self.assertRaises(ValueError):
                checksums.parse_manifest(line, "sha512")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "SHA256SUMS.txt").write_bytes(checksums.manifest_bytes({"a.zip": "0" * 64}, "sha256"))
            (root / "SHA512SUMS.txt").write_bytes(checksums.manifest_bytes({"b.zip": "0" * 128}, "sha512"))
            with self.assertRaisesRegex(ValueError, "coverage differs"):
                checksums.verify(root)
