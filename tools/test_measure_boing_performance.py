# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Cover the Unreal CSV schema behaviors that affect reproducible comparisons."""

from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.measure_boing_performance import read_timings


class MeasureBoingPerformanceTests(unittest.TestCase):
    """Verify production timing analysis against compact Unreal-style captures."""

    def test_columns_appended_mid_capture_remain_sparse(self):
        """Use the final header and measure a late timer using its available samples."""
        with TemporaryDirectory() as folder:
            path = Path(folder) / "profile.csv"
            path.write_text(
                "EVENTS,FrameTime,GPUTime\n,8,3\n,10,5,2\n,12,7,4\n"
                "EVENTS,FrameTime,GPUTime,GPU/LumenReflections\n[HasHeaderRowAtEnd],1\n",
                encoding="utf-8",
            )
            result = read_timings(path)
            self.assertEqual(result["frames"], 3)
            self.assertEqual(result["fps"], 100)
            self.assertEqual(result["timings"]["FrameTime"]["p99_ms"], 12)
            reflections = result["timings"]["GPU/LumenReflections"]
            self.assertEqual(reflections["samples"], 2)
            self.assertEqual(reflections["median_ms"], 3)

    def test_incomplete_capture_is_rejected(self):
        """Reject a CSV that the Unreal writer has yet to finish."""
        with TemporaryDirectory() as folder:
            path = Path(folder) / "profile.csv"
            path.write_text("EVENTS,FrameTime\n,8\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "capture metadata"):
                read_timings(path)


if __name__ == "__main__":
    unittest.main()
