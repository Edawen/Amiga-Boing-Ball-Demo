# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Generate a seam-split UV sphere for Unreal's static mesh importer.

The OBJ uses centimetres, an origin pivot, Z-up positions, and explicit
radial normals. Distinct texture coordinates at the seam keep U continuous
inside each triangle. A separate pole UV for each fan triangle centers its U.
"""

from math import cos, pi, sin
from pathlib import Path


def sphere_obj(longitude=128, latitude=64, radius=50.0):
    """Return an OBJ with outward triangles and no degenerate pole faces."""
    if longitude < 4 or latitude < 2 or radius <= 0:
        raise ValueError("Sphere requires at least four longitudes, two latitudes and a positive radius")
    points = [(0.0, 0.0, 1.0)]
    for row in range(1, latitude):
        theta = pi * row / latitude
        for column in range(longitude):
            phi = 2 * pi * column / longitude
            points.append((sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta)))
    points.append((0.0, 0.0, -1.0))
    result = ["o BoingUVSphere"]
    for point in points:
        result.append("v " + " ".join(f"{radius * coordinate:.9f}" for coordinate in point))
    for point in points:
        result.append("vn " + " ".join(f"{coordinate:.9f}" for coordinate in point))
    for row in range(1, latitude):
        for column in range(longitude + 1):
            result.append(f"vt {column / longitude:.9f} {1 - row / latitude:.9f}")
    pole_uv = (latitude - 1) * (longitude + 1)
    for v in (1, 0):
        for column in range(longitude):
            result.append(f"vt {(column + 0.5) / longitude:.9f} {v}")
    result.append("s 1")

    def corner(row, column):
        """Wrap position indices while keeping adjacent seam UVs distinct."""
        position = 2 + (row - 1) * longitude + column % longitude
        uv = 1 + (row - 1) * (longitude + 1) + column
        return f"{position}/{uv}/{position}"

    for column in range(longitude):
        first, second = corner(1, column), corner(1, column + 1)
        result.append(f"f 1/{pole_uv + 1 + column}/1 {first} {second}")
        for row in range(1, latitude - 1):
            a, b = corner(row, column), corner(row, column + 1)
            c, d = corner(row + 1, column), corner(row + 1, column + 1)
            result.extend((f"f {a} {c} {d}", f"f {a} {d} {b}"))
        bottom = len(points)
        first, second = corner(latitude - 1, column), corner(latitude - 1, column + 1)
        result.append(f"f {first} {bottom}/{pole_uv + longitude + 1 + column}/{bottom} {second}")
    return "\n".join(result) + "\n"


def write_sphere_obj(destination):
    """Export the release mesh source to a caller-owned temporary path."""
    Path(destination).write_text(sphere_obj(), encoding="ascii")
