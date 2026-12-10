# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Cover audio timing checks that distinguish real playback from silent capture."""

import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.compare_boing_latency import measurements, read_delivery


class CompareBoingLatencyTests(unittest.TestCase):
    """Exercise the production dispatch and waveform acceptance rules."""

    def test_dither_only_capture_has_no_valid_latency(self):
        """Reject offsets guessed from a quiet capture without a waveform match."""
        with TemporaryDirectory() as directory:
            folder = Path(directory)
            (folder / "audio-verification.json").write_text(json.dumps({
                "events": [
                    {"sample_correlation": 0.03, "variant": variant}
                    for variant in ("Floor", "Wall", "Ceiling") * 4
                ],
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "insufficient correlated gameplay audio"):
                measurements(folder)

    def test_collision_observation_is_distinct_from_submission(self):
        """Account for a submitted collision and intentional front-boundary suppression."""
        with TemporaryDirectory() as directory:
            trace = Path(directory) / "unreal.log"
            trace.write_text(
                "[2026.12.08-11.01.35:005][377]LogBoingAudio: Display: impact id=1 sim=0.948 face=5\n"
                "[2026.12.08-11.01.35:006][377]LogBoingAudio: Display: voice id=1 sim=0.948 face=5 preview=0 active=1\n"
                "[2026.12.08-11.01.35:105][388]LogBoingAudio: Display: impact id=2 sim=1.048 face=2\n",
                encoding="utf-8",
            )
            result = read_delivery(trace)
            self.assertEqual(result["same_frame_submissions"], 1)
            self.assertEqual(result["observation_to_submission_ms"], [1.0])
            self.assertEqual(result["suppressed_front"], 1)
            self.assertEqual(result["other_unsubmitted_impact_records"], 0)


if __name__ == "__main__":
    unittest.main()
