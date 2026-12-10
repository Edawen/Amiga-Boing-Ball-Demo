# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Protect the matched conditions and trial counts of alpha.7 quality evidence."""

from collections import Counter
import unittest

from tools.boing_alpha7_quality import matched_trials


class QualityMatrixTests(unittest.TestCase):
    """Check production requests before they reach the live qualification driver."""

    def test_repeated_quality_comparison_keeps_native_pose_and_cap(self):
        rows = list(matched_trials())
        groups = Counter((row["scene"], row["size"], row["quality_probe"]) for row in rows)
        self.assertEqual(len(groups), 16)
        self.assertEqual(set(groups.values()), {2})
        self.assertEqual(len({row["name"] for row in rows}), 32)
        self.assertEqual(sum("screenshot" in row for row in rows), 16)
        self.assertTrue(all(row["cap"] == 0 and row["frames"] == 240
                            and not row.get("moving") and not row.get("diagnostic_overrides") for row in rows))


if __name__ == "__main__":
    unittest.main()
