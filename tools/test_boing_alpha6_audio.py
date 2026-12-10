# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Check alpha.6 audible evidence attribution and fixture construction."""

import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import wave

from tools.boing_alpha6_audio import (
    QUALIFICATION_FILES, content_digest, expected_voice, override_library, parse_contact_trace, verify_case,
)


class ProfileEvidenceTests(unittest.TestCase):
    """Exercise the same dispatch attribution used for Windows recordings."""

    def test_pair_trace_joins_participants_and_voice(self):
        """The lower stable ID override wins only once despite participant order."""
        impact = "multi_impact id=7 sim=0.400000 ball_a=2 ball_b=1 face=0"
        voice = ("voice id=7 sim=0.400000 face=0 gain=0.150000 preview=0 bank=soft "
                 "kind=3 owner=1 pitch=0.900000 sample=SW_BoingSoftPair")
        lines = [
            f"[2026.12.09-16.00.00:000][ 20]LogBoingAudio: Display: {impact}",
            f"[2026.12.09-16.00.00:002][ 20]LogBoingAudio: Display: {voice}",
        ]
        contacts, voices = parse_contact_trace(lines, 1796831999.0)
        self.assertEqual(contacts[7].participants, (2, 1))
        self.assertEqual(expected_voice(contacts[7], 3, "bells", {1: "soft", 2: "metallic"}),
                         ("soft", 1, "SW_BoingSoftPair"))
        self.assertEqual(voices[0].pitch, .9)
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            parse_contact_trace(lines + [lines[-1]], 1796831999.0)

    def test_release_selects_the_educational_fixture(self):
        """Require the active Release milestone to exercise its new runtime paths."""
        from tools.boing_qualification_editor import configured_multi_soak_fixture, unchanged_defaults

        fixture = configured_multi_soak_fixture("1.1.0-alpha.6", unchanged_defaults())
        working = fixture["working"]
        self.assertEqual(fixture["version"], 6)
        self.assertEqual(len(working["resolved_balls"]), 4)
        self.assertTrue(working["visualization"]["history"] and working["visualization"]["prediction"])
        self.assertTrue(working["visualization"]["contacts"] and working["visualization"]["energy"])
        self.assertEqual(working["audio_profile"]["sounds"], ["bells"] * 5)
        self.assertEqual(working["camera"]["mode"], 8)
        legacy = configured_multi_soak_fixture("1.1.0-alpha.5", unchanged_defaults())
        self.assertEqual(legacy["version"], 5)
        self.assertNotIn("visualization", legacy["working"])

    def test_fixture_assigns_two_distinct_overrides(self):
        """One ball inherits through its definition and one uses an instance override."""
        fixture = override_library({})
        rows = fixture["records"][0]["value"]["ball_set"]["instances"]
        self.assertEqual(rows[0]["ball"]["audio_id"], "factory:audio-soft")
        self.assertEqual(rows[1]["audio_id"], "factory:audio-metallic")
        self.assertNotIn("audio_id", rows[2]["ball"])

    def test_silent_case_requires_real_pcm_integrity_and_contact_trace(self):
        """Exercise evidence verification with a deliberately synthetic no-output trace."""
        with TemporaryDirectory() as location:
            folder = Path(location)
            (folder / "av-capture.json").write_text(json.dumps({
                "source": "Windows WASAPI speaker loopback", "sample_rate": 48000, "channels": 2,
                "untrimmed_audio_seconds": 11, "video_start_utc_epoch": 1796832000.0,
            }), encoding="utf-8")
            with wave.open(str(folder / "speaker-loopback.wav"), "wb") as output:
                output.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
                output.writeframes(bytes(48000 * 11 * 4))
            trace = folder / "unreal.log"
            trace.write_text("".join(
                f"[2026.12.09-16.00.0{i}:000][ 20]LogBoingAudio: Display: impact id={i} sim={i}.1 face=4\n"
                for i in range(1, 5)), encoding="utf-8")
            for name in ("gameplay-audio.mp4", "waveform.png"):
                (folder / name).write_bytes(b"metadata test placeholder")
            summary = {"bank": "silent", "overrides": {}, "submitted_voices": 0, "matched_voices": 0,
                       "observed_contacts": 4, "peak": 0, "events": [],
                       "files": {name: content_digest(folder / name) for name in QUALIFICATION_FILES}}
            verify_case(folder, summary, "silent", {})
            summary["peak"] = .1
            with self.assertRaisesRegex(ValueError, "peak"):
                verify_case(folder, summary, "silent", {})
            trace.write_text("", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "hash mismatch"):
                verify_case(folder, summary, "silent", {})
