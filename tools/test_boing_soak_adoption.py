# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Test paired-soak evidence identity without an Unreal process."""

from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.boing_soak_adoption import checked_evidence, verify_identity
from tools.qualify_boing import digest, inventory_fingerprint


class PairedSoakAdoptionTest(unittest.TestCase):
    """Runtime identity and immutable evidence are distinct adoption prerequisites."""

    def test_only_adoption_tools_can_change(self):
        old = {"Source/Boing.cpp": "aa"*32, "tools/qualify_boing.py": "bb"*32}
        before = inventory_fingerprint(old)
        record = {"files": old, "project_fingerprint": before, "editor_module_sha256": "cc"*32}
        new = dict(old)
        new["tools/qualify_boing.py"] = "dd"*32
        new["tools/boing_soak_adoption.py"] = "ee"*32
        self.assertEqual(verify_identity(record,new,"cc"*32,before),
                         ["tools/boing_soak_adoption.py","tools/qualify_boing.py"])
        new["Source/Boing.cpp"] = "ff"*32
        with self.assertRaisesRegex(ValueError,"runtime"):
            verify_identity(record,new,"cc"*32,before)
        new["Source/Boing.cpp"] = old["Source/Boing.cpp"]
        with self.assertRaisesRegex(ValueError,"compiled module"):
            verify_identity(record,new,"ff"*32,before)

    def test_rehashed_evidence_must_preserve_qualified_bytes(self):
        with TemporaryDirectory() as work:
            source=Path(work).resolve()
            log=source/"runtime.log"
            log.write_bytes(b"observed")
            inventory={log.name:{"size":8,"sha256":digest(log)}}
            self.assertEqual(checked_evidence(source,inventory,log.name),log)
            log.write_bytes(b"replaced")
            with self.assertRaisesRegex(ValueError,"evidence changed"):
                checked_evidence(source,inventory,log.name)
