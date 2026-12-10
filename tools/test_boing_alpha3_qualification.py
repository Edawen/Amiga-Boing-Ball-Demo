# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Regression tests for the observed live multi-ball evidence gate."""
from copy import deepcopy
import unittest

from tools.boing_qualification_soak import verify


class MultiSoakEvidenceTests(unittest.TestCase):
    """Exercise measured duration, containment and physical activity requirements."""

    def setUp(self):
        """Provide a representative complete start and shutdown record."""
        start = {"timestamp": "2026.12.10-00.00.00:000", "phase": "begin", "balls": "4",
                 "simulated_s": "0", "out_of_bounds": "0", "dropped_s": "0", "pending_s": "0",
                 "overlaps": "0", "rejected_steps": "0", "rejected_frames": "0"}
        end = dict(start, timestamp="2026.12.10-00.30.04:000", phase="end", simulated_s="1800",
                   impacts="(-X:1,+X:1,-Y:1,+Y:1,floor:7,ceiling:6)", pair_impacts="9", pair_tests="100")
        self.samples = [start, end]

    def test_complete_multi_soak(self):
        """Require four active spheres, six boundaries and actual pair impacts."""
        result = verify(self.samples, [], 1800, multi=True)
        self.assertEqual(result["balls"], 4)
        self.assertEqual(result["pair_impacts"], 9)

    def test_rejection_and_nonactivity_fail(self):
        """A source line with missing impacts or a physical error prevents qualification."""
        for field, value in (("rejected_steps", "1"), ("rejected_frames", "1"), ("overlaps", "1"),
                             ("pair_impacts", "0"), ("pending_s", "0.02"), ("balls", "1")):
            with self.subTest(field=field):
                changed = deepcopy(self.samples)
                changed[-1][field] = value
                with self.assertRaises(ValueError):
                    verify(changed, [], 1800, multi=True)
