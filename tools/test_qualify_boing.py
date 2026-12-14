# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Exercise qualification control flow with deliberately failing local fixtures."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from tools import qualify_boing as q
from tools.boing_qualification_checks import RELEASE_ARTIFACTS
from tools.boing_qualification_editor import performance_band
from tools.boing_qualification_soak import screensaver_telemetry, verify, verify_screensaver, verify_screensaver_evidence
from tools.package_v020 import validate_visual_review


class QualificationTests(unittest.TestCase):
    """Test the real scheduler and evidence boundary without an editor."""

    def test_stable_includes_current_qualification_milestones(self):
        """Stable and the previous candidate select the same cumulative gates."""
        from tools.package_v020 import PORTABLE_VERSIONS, QUALIFIED_VERSIONS

        for milestone in ("alpha.1", "alpha.3", "alpha.6", "alpha.7", "beta.1"):
            with self.subTest(milestone=milestone):
                self.assertTrue(q.includes_v110_milestone("1.1.0", milestone))
                self.assertTrue(q.includes_v110_milestone("1.1.0-rc.2", milestone))
                self.assertFalse(q.includes_v110_milestone("1.0.0", milestone))
        self.assertFalse(q.includes_v110_milestone("1.1.0-alpha.5", "alpha.6"))
        self.assertFalse(q.includes_v110_milestone("1.1.0-alpha.6", "alpha.7"))
        self.assertFalse(q.includes_v110_milestone("1.1.0-alpha.7", "beta.1"))
        self.assertIn("1.1.0", PORTABLE_VERSIONS)
        self.assertIn("1.1.0", QUALIFIED_VERSIONS)

    def test_screensaver_soak_rejects_lost_or_incomplete_transitions(self):
        """The screensaver gate rejects a truncated run, reset, skipped transition or mixer warning."""
        base = dict(wall_seconds=0, simulated_seconds=0, completed_transitions=0, failed_transitions=0,
                    bounds_violations=0, unresolved_overlaps=0, dropped_seconds=0, collision_limits=0,
                    balls=1, surfaces=5, lights=2, voices=0, demo_id="modern",
                    impacts=dict.fromkeys(("-X", "+X", "-Y", "+Y", "floor", "ceiling"), 4))
        observations = [
            dict(base, phase="begin"),
            dict(base, phase="transition", wall_seconds=30, simulated_seconds=30, completed_transitions=1,
                 demo_id="metallic", balls=4, voices=2),
            dict(base, phase="transition", wall_seconds=60, simulated_seconds=60, completed_transitions=2),
            *(dict(base, phase="interval", wall_seconds=t, simulated_seconds=t, completed_transitions=2)
              for t in range(90, 1800, 30)),
            dict(base, phase="end", wall_seconds=1800, simulated_seconds=1800, completed_transitions=2),
        ]
        result = verify_screensaver(observations, [], 1800)
        self.assertEqual(result["completed_transitions"], 2)
        self.assertEqual(result["peak_observed_voices"], 2)
        with self.assertRaisesRegex(ValueError, "activation, transition or shutdown"):
            verify_screensaver(observations[:-1], [], 1800)
        with self.assertRaisesRegex(ValueError, "duration|continuous"):
            verify_screensaver([*observations[:-1], dict(observations[-1], simulated_seconds=1799)], [], 1800)
        with self.assertRaisesRegex(ValueError, "repeated demonstration"):
            verify_screensaver([observations[0], *observations[2:]], [], 1800)
        with self.assertRaisesRegex(ValueError, "failure"):
            verify_screensaver(observations, ["audio buffer underrun"], 1800)

    def test_screensaver_logs_require_the_runtime_category_and_python_isolation(self):
        """Ignore startup command echo and require observed isolation before checking measurements."""
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            log = folder / "unreal.log"
            log.write_text(
                'LogCsvProfiler: -BoingScreensaverQualification -DisablePython\n'
                'LogBoingScreensaver: Display: BoingScreensaverQualification {"phase":"begin"}\n'
                'Set ProjectVersion to 1.1.0-beta.1.\nCallback Buffer Frame Size To Use: 512\n', encoding="utf-8")
            (folder / "launch.json").write_text(json.dumps(["-BoingScreensaverQualification", "-DisablePython"]),
                                                encoding="utf-8")
            self.assertEqual(screensaver_telemetry(log), ([{"phase": "begin"}], []))
            with self.assertRaisesRegex(ValueError, "standalone Python isolation"):
                verify_screensaver_evidence(folder, 1800, "1.1.0-beta.1")

    def test_release_order_and_selection(self):
        """Dependency expansion preserves order and removes duplicates."""
        definitions = {"a": q.Test("a", lambda run: None),
                       "b": q.Test("b", lambda run: None, ("a",))}
        self.assertEqual(q.order(definitions, ["b", "a"]), ["a", "b"])
        self.assertIn("soak", q.PROFILES["release"])
        with self.assertRaises(ValueError):
            q.order(definitions, ["unknown"])

    def test_failure_timeout_missing_and_cleanup(self):
        """A bad child command blocks dependants and still executes cleanup."""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "run"
            run = q.Run(path, "0.8.0", 10)
            cleaned = []
            run.cleanup.append(lambda: cleaned.append("run"))

            def fail(run):
                try:
                    run.command("fail", [sys.executable, "-c", "raise SystemExit(7)"])
                finally:
                    cleaned.append(True)

            def timeout(run):
                run.command("late", [sys.executable, "-c", "import time; time.sleep(8)"], timeout=0.3)

            def missing(run):
                raise q.Blocked("missing fixture")

            tests = {"fail": q.Test("bad child", fail), "dependent": q.Test("dep", fail, ("fail",)),
                     "timeout": q.Test("late child", timeout), "missing": q.Test("prerequisite", missing)}
            results = q.execute(run, tests, list(tests))
            self.assertEqual([r["status"] for r in results.values()], ["FAIL", "BLOCKED", "FAIL", "BLOCKED"])
            self.assertEqual(cleaned, [True, "run"])
            self.assertEqual(results["fail"]["commands"][0]["returncode"], 7)
            self.assertTrue(results["timeout"]["commands"][0]["timed_out"])
            self.assertTrue((path / "report.json").is_file())
            with self.assertRaises(FileExistsError):
                q.Run(path, "0.8.0", 1)
            with self.assertRaises(ValueError):
                q.validate_release(path / "report.json", "0.8.0")

    def test_waiver_does_not_replace_execution(self):
        """Unapproved waivers never satisfy a current failed requirement."""
        evidence = {"status": "FAIL", "waiver": {"approved": True, "authorization": "invented"}}
        self.assertFalse(q.satisfied("visual", evidence))
        self.assertTrue(q.satisfied("visual", {"status": "PASS"}))

    def test_cli_reports_blocked_and_refuses_reused_output(self):
        """Exercise the real CLI process and distinct prerequisite exit code."""
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "run"
            argv = [sys.executable, "tools/qualify_boing.py", "--test", "native", "--cxx",
                    str(Path(directory) / "missing-cxx"), "--output", str(path)]
            first = subprocess.run(argv, capture_output=True)
            self.assertEqual(first.returncode, 2, first.stdout)
            report = (path / "report.json").read_bytes()
            self.assertEqual(json.loads(report)["results"]["native"]["status"], "BLOCKED")
            second = subprocess.run(argv, capture_output=True)
            self.assertEqual(second.returncode, 2)
            self.assertEqual((path / "report.json").read_bytes(), report)

    def test_release_evidence_tampering_and_outcomes(self):
        """Reject one bad outcome, stale evidence or an altered current artifact."""
        with tempfile.TemporaryDirectory() as directory:
            fixture = Path(directory)
            for name, value in (("Demo_Amiga_Boing.uproject", "{}"), ("etc-identity.json", "{}"),
                                ("Config/DefaultGame.ini", "ProjectVersion=0.8.0\n")):
                path = fixture / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(value, encoding="utf-8")
            run = fixture / "run"
            for name in RELEASE_ARTIFACTS:
                path = run / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("synthetic regression fixture", encoding="utf-8")
            strict = {"success": True, "result": {"qualified": True, "counts": {"pass": 6, "fail": 0, "skip": 0}}}
            q.json_write(run / "strict.json", strict)
            evidence = {name: {"sha256": q.digest(run / name), "size": (run / name).stat().st_size}
                        for name in RELEASE_ARTIFACTS}
            results = {name: {"status": "PASS"} for name in q.PROFILES["release"]}
            results["soak"]["details"] = {"wall_seconds": 1801, "simulated_seconds": 1801,
                "out_of_bounds": 0, "dropped_seconds": 0, "audio_buffer_warnings": [],
                "impacts": {str(i): 3 for i in range(6)}}
            report = {"schema": 1, "profile": "release", "qualified": True, "application_version": "0.8.0",
                      "finished_utc": q.timestamp(), "run_id": "fixture", "project_fingerprint": q.fingerprint(fixture),
                      "historical_waivers": q.HISTORICAL_WAIVERS, "results": results, "evidence": evidence}
            path = run / "report.json"
            q.json_write(path, report)
            q.validate_release(path, "0.8.0", fixture)
            config = fixture / "Config/DefaultGame.ini"
            config.write_text("ProjectVersion=1.1.0\n", encoding="utf-8")
            report.update(application_version="1.1.0", project_fingerprint=q.fingerprint(fixture))
            q.json_write(path, report)
            with self.assertRaisesRegex(ValueError, "customized soak or audible profile evidence"):
                q.validate_release(path, "1.1.0", fixture)
            config.write_text("ProjectVersion=0.8.0\n", encoding="utf-8")
            report.update(application_version="0.8.0", project_fingerprint=q.fingerprint(fixture))
            for status in ("FAIL", "BLOCKED", "NOT TESTED", "WAIVED"):
                results["runtime"]["status"] = status
                q.json_write(path, report)
                with self.assertRaisesRegex(ValueError, "Incomplete or unsuccessful"):
                    q.validate_release(path, "0.8.0", fixture)
            results["runtime"]["status"] = "PASS"
            q.json_write(path, report)
            (run / "visual/1080p.png").write_bytes(b"tampered")
            with self.assertRaisesRegex(ValueError, "Invalid qualification evidence"):
                q.validate_release(path, "0.8.0", fixture)

    def test_manual_review_is_bound_to_the_images(self):
        """Reject an otherwise passing review of a different run or capture."""
        report = {"run_id": "fixture", "evidence": {"visual/1080p.png": {"sha256": "a"},
                                                   "visual/2160p.png": {"sha256": "b"}}}
        review = {"run_id": "fixture", "status": "PASS", "reviewer": "fixture",
                  "observations": "synthetic test record", "images": {"visual/1080p.png": "a",
                                                                    "visual/2160p.png": "b"}}
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "review.json"
            q.json_write(path, review)
            validate_visual_review(path, report)
            review["images"]["visual/2160p.png"] = "c"
            q.json_write(path, review)
            with self.assertRaisesRegex(ValueError, "Manual visual review"):
                validate_visual_review(path, report)

    def test_packager_rejects_a_failed_fixture_before_promotion(self):
        """Verify the production gate rejects failed evidence even during verification."""
        candidate = q.ROOT / "releases/Amiga-Boing-v0.8.0.zip"
        before = q.digest(candidate) if candidate.is_file() else None
        with tempfile.TemporaryDirectory() as directory:
            report = Path(directory) / "deliberately-failed.json"
            q.json_write(report, {"schema": 1, "profile": "release", "qualified": True,
                                  "application_version": "0.8.0", "results": {"runtime": {"status": "FAIL"}}})
            process = subprocess.run([sys.executable, "tools/package_v020.py", "--version", "0.8.0",
                                      "--qualification", str(report), "--verify-only"], capture_output=True, text=True)
            self.assertNotEqual(process.returncode, 0)
            self.assertIn("Incomplete or unsuccessful Release qualification", process.stderr)
            after = q.digest(candidate) if candidate.is_file() else None
            self.assertEqual(after, before)

    def test_soak_checks_the_wall_clock_and_dropped_time(self):
        """Reject a physically short run and any unexplained discarded simulation time."""
        begin = {"phase": "begin", "timestamp": "2026.12.08-10.00.00:000", "out_of_bounds": 0, "dropped_s": 0}
        end = {**begin, "phase": "end", "timestamp": "2026.12.08-10.30.01:000", "simulated_s": 1801,
               "impacts": "(-X:3,+X:3,-Y:3,+Y:3,floor:3,ceiling:3)"}
        self.assertEqual(verify([begin, end], [], 1800)["wall_seconds"], 1801)
        with self.assertRaisesRegex(ValueError, "dropped"):
            verify([begin, {**end, "dropped_s": 0.001}], [], 1800)
        with self.assertRaisesRegex(ValueError, "duration"):
            verify([begin, {**end, "timestamp": "2026.12.08-10.29.59:000"}], [], 1800)

    def test_benchmark_thresholds_require_comparable_repeats(self):
        """Separate outliers and incomparable hardware from repeatable slowdown."""
        accepted = [8, 8.1, 8.2]
        self.assertEqual(performance_band(accepted, [8.1, 11, 12], True)["disposition"], "measured")
        self.assertEqual(performance_band(accepted, [9, 9.1, 9.2], True)["disposition"], "warning")
        self.assertEqual(performance_band(accepted, [11, 11.1, 11.2], True)["disposition"], "failure")
        self.assertEqual(performance_band(accepted, [11, 11.1, 11.2], False)["disposition"], "measured")
