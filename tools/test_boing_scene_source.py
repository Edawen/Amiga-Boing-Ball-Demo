# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Small source regression checks for the v0.2.0 scene constructor."""

import ast
import unittest
from pathlib import Path
from tools.boing_scene import checker_parity, grid_boundary_distance, grid_spacing, validate_divisions
from tools.boing_uv_sphere import sphere_obj


SOURCE = Path(__file__).with_name("boing_scene.py")


class BoingSceneSourceTests(unittest.TestCase):
    """Regression checks that run with Python's standard library only."""

    def test_source_parses(self):
        """The construction script must remain valid Python."""
        ast.parse(SOURCE.read_text(encoding="utf-8"))

    def test_constructor_is_guarded_and_scoped(self):
        """The script must guard execution and refuse unrelated levels."""
        text = SOURCE.read_text(encoding="utf-8")
        self.assertIn('if __name__ == "__main__":', text)
        self.assertIn("Refusing to edit another level", text)
        self.assertIn("Duplicate actor labels", text)

    def test_material_and_asset_checks_exist(self):
        """Material connections and asset saves must have explicit checks."""
        text = SOURCE.read_text(encoding="utf-8")
        self.assertIn("connect_or_fail", text)
        self.assertIn("save_or_fail", text)
        self.assertIn("require_component", text)

    def test_checkerboard_and_division_invariants(self):
        divisions = validate_divisions(12)
        for band in range(divisions // 2):
            self.assertEqual(checker_parity(0, band), checker_parity(divisions, band))
            self.assertNotEqual(checker_parity(0, band), checker_parity(1, band))
        for invalid in (0, 11, 12.5, -2):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                validate_divisions(invalid)

    def test_grid_geometry_invariants(self):
        self.assertAlmostEqual(grid_spacing(), 60.96)
        self.assertAlmostEqual(grid_boundary_distance((0.025, 0.025)), 0.5)
        self.assertAlmostEqual(grid_boundary_distance((0.05, 0.025)), 0.0)

    def test_uv_sphere_topology_and_seam(self):
        """Check the production export's counts, seam indices and pole faces."""
        lines = sphere_obj().splitlines()
        positions = [line for line in lines if line.startswith("v ")]
        normals = [line for line in lines if line.startswith("vn ")]
        uvs = [line for line in lines if line.startswith("vt ")]
        faces = [line.split()[1:] for line in lines if line.startswith("f ")]
        self.assertEqual(len(positions), 2 + 128 * 63)
        self.assertEqual(len(normals), len(positions))
        self.assertEqual(len(faces), 16128)
        self.assertEqual(uvs[0].split()[1], "0.000000000")
        self.assertEqual(uvs[128].split()[1], "1.000000000")
        corners = [tuple(map(int, corner.split("/"))) for face in faces for corner in face]
        self.assertIn((2, 1, 2), corners)
        self.assertIn((2, 129, 2), corners)
        for face in faces:
            self.assertEqual(len({corner.split("/")[0] for corner in face}), 3)
