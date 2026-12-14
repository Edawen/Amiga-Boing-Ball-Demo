# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise the qualification-to-distribution integrity checks with isolated fixtures."""

from pathlib import Path
import json
import shutil
import tempfile
import unittest

from tools import boing_distribution as distribution
from tools import promote_boing_v090 as promotion
from tools.package_v020 import embed_qualification_evidence
from tools.qualify_boing import ROOT, fingerprint


class DistributionTests(unittest.TestCase):
    """Verify approved changes and reject incidental or forged changes."""

    def setUp(self):
        """Copy a minimal project inventory which retains the real production configuration."""
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name) / "workspace"
        self.stage = Path(temp.name) / "stage"
        for name in (*distribution.TRANSFORMS, "Config/DefaultGame.ini", "Source/Demo_Amiga_Boing.Target.cs"):
            target = self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / name, target)
        # The tests must also run on the source distribution, where these flags start disabled.
        engine = self.root / "Config/DefaultEngine.ini"
        text = engine.read_text(encoding="utf-8-sig").replace("bRemoteExecution=False", "bRemoteExecution=True")
        engine.write_text(text, encoding="utf-8")
        descriptor = self.root / "Demo_Amiga_Boing.uproject"
        project = json.loads(descriptor.read_text(encoding="utf-8-sig"))
        for plugin in project["Plugins"]:
            if plugin["Name"] in distribution.EDITOR_AUTOMATION:
                plugin["Enabled"] = True
        descriptor.write_text(json.dumps(project), encoding="utf-8")
        shutil.copytree(self.root, self.stage)
        self.qualification = {"project_fingerprint": fingerprint(self.root)}
        (self.stage / distribution.INVENTORY).parent.mkdir(parents=True)

    def prepare(self):
        """Apply the production transformation and load the generated inventory."""
        distribution.prepare_source(self.root, self.stage, self.qualification)
        return json.loads((self.stage / distribution.INVENTORY).read_text(encoding="utf-8"))

    def test_fixed_identity_survives_sanitizing_without_legacy_file(self):
        """Verify current identity fields on both sides of source sanitization."""
        from tools.boing_identity import uses_legacy_identity, verify_project_identity

        inventory = self.prepare()
        self.assertFalse((self.stage / "etc-identity.json").exists())
        self.assertTrue(uses_legacy_identity("1.1.0-rc.1"))
        self.assertFalse(uses_legacy_identity("1.1.0-rc.2"))
        self.assertFalse(uses_legacy_identity("1.1.0"))
        verify_project_identity(self.stage / "Config/DefaultGame.ini")
        distribution.verify_source(self.stage, self.qualification, inventory)

    def test_fingerprints_bind_both_sides(self):
        """Reject a forged distribution fingerprint or forged prior-file hash."""
        inventory = self.prepare()
        self.assertNotEqual(inventory["workspace_fingerprint"], inventory["distribution_fingerprint"])
        distribution.verify_source(self.stage, self.qualification, inventory)
        for field in ("distribution_fingerprint", "workspace_fingerprint"):
            with self.subTest(field=field), self.assertRaises(ValueError):
                distribution.verify_source(self.stage, self.qualification, {**inventory, field: "0" * 64})
        inventory["transforms"]["Config/DefaultEngine.ini"]["before"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "reconstruct"):
            distribution.verify_source(self.stage, self.qualification, inventory)

    def test_rejects_unapproved_changes(self):
        """Reject differences in covered source and tampering with transformation inputs."""
        for name in ("Demo_Amiga_Boing.uproject", "Source/Demo_Amiga_Boing.Target.cs"):
            with self.subTest(name=name):
                path = self.stage / name
                original = path.read_bytes()
                path.write_bytes(original + b"\n")
                with self.assertRaises(ValueError):
                    self.prepare()
                shutil.rmtree(self.stage)
                shutil.copytree(self.root, self.stage)
                (self.stage / distribution.INVENTORY).parent.mkdir(parents=True)

    def test_rejects_reenabled_remote_execution(self):
        """Reject a matching final hash when the staged settings enable remoting."""
        inventory = self.prepare()
        path = self.stage / "Config/DefaultEngine.ini"
        original = path.read_bytes()
        self.assertIn(b"bRemoteExecution=False", original)
        path.write_bytes(original.replace(b"bRemoteExecution=False", b"bRemoteExecution=True"))
        inventory["transforms"]["Config/DefaultEngine.ini"]["after"] = distribution.digest(path)
        inventory["distribution_fingerprint"] = fingerprint(self.stage)
        with self.assertRaisesRegex(ValueError, "Invalid staged transformation"):
            distribution.verify_source(self.stage, self.qualification, inventory)

    def test_rejects_extra_changes_in_a_transformed_file(self):
        """Compare the promoted engine settings with the exact sanctioned workspace edit."""
        inventory = self.prepare()
        path = self.stage / "Config/DefaultEngine.ini"
        path.write_bytes(path.read_bytes() + b"\n[Unapproved.Rendering]\nSetting=True\n")
        inventory["transforms"]["Config/DefaultEngine.ini"]["after"] = distribution.digest(path)
        inventory["distribution_fingerprint"] = fingerprint(self.stage)
        with self.assertRaisesRegex(ValueError, "differs from qualified workspace"):
            distribution.verify_source(self.stage, self.qualification, inventory, workspace=self.root)

    def test_only_authorized_backups_can_be_omitted(self):
        """Retain a digest of an omitted local backup and refuse to omit production source."""
        name = "Config/DefaultEngine.ini." + "a" * 32 + ".bak"
        backup = self.root / name
        backup.write_bytes(b"local backup fixture")
        self.qualification["project_fingerprint"] = fingerprint(self.root)
        inventory = self.prepare()
        self.assertEqual(inventory["excluded_workspace_files"], {name: distribution.digest(backup)})
        distribution.verify_source(self.stage, self.qualification, inventory, workspace=self.root)
        inventory["excluded_workspace_files"]["Source/private.cpp"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "Invalid fingerprinted workspace exclusions"):
            distribution.verify_source(self.stage, self.qualification, inventory)

    def test_promotion_gate_requires_review_for_both_archives(self):
        """Reject missing delivery checks, failed outcomes and modified review artifacts."""
        source = self.root / "source.zip"
        binary = self.root / "binary.zip"
        evidence = self.root / "run.json"
        for path in (source, binary, evidence):
            path.write_bytes(path.name.encode("utf-8"))
        review = {"version": "0.9.0", "project_fingerprint": fingerprint(), "source_sha256": distribution.digest(source),
                  "binary_sha256": distribution.digest(binary), "results": {}}
        with self.assertRaisesRegex(ValueError, "incomplete"):
            promotion.validate_review(review, source, binary)
        review["results"] = {name: {"status": "PASS", "observations": "synthetic review",
                                   "evidence": [{"path": str(evidence), "sha256": distribution.digest(evidence)}]}
                             for name in promotion.CHECKS}
        promotion.validate_review(review, source, binary)
        result = review["results"]["shipping_startup_and_exit"]
        result["status"] = "BLOCKED"
        with self.assertRaisesRegex(ValueError, "unresolved"):
            promotion.validate_review(review, source, binary)
        result["status"] = "PASS"
        evidence.write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError, "evidence changed"):
            promotion.validate_review(review, source, binary)

    def test_live_soak_embeds_observations_without_the_temporary_profile(self):
        """Retain actual measurements and exclude generated user and editor state."""
        for name in ("soak/soak.json", "soak/unreal.log", "soak/resources.csv", "soak/launch.json"):
            self.assertTrue(embed_qualification_evidence(name))
        for name in ("soak/user/Intermediate/PipInstall/extra_urls.txt", "soak/user/Saved/Logs/AutoSDKInfo.json",
                     "runtime-controls-preferences-before.json", "audible/recording-video.mp4"):
            self.assertFalse(embed_qualification_evidence(name))
