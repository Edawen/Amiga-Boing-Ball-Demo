# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Capture protected demonstrations at native resolution and configure the advanced soak."""

from copy import deepcopy
import json


CAMERA_DEFAULTS = {
    "mode": 0, "projection": 0, "inspection": False, "four_three": False,
    "position_cm": [0, -1400, 600], "angles_deg": [-12, 90, 0],
    "target_cm": [0, 0, 0], "pan_cm": [0, 0, 0], "distance_cm": 1600,
    "fov_deg": 55, "ortho_width_cm": 1800, "near_clip_cm": 10,
    "sensitivity": 1, "follow_id": "0",
}

DEMONSTRATIONS = {
    "modern-original": ("factory:demonstration", 1),
    "classic-amiga": ("factory:classic-amiga", 1),
    "color-spectrum": ("factory:color-spectrum", 6),
    "christmas-ornaments": ("factory:christmas-ornaments", 6),
    "metallic-showcase": ("factory:metallic-showcase", 3),
    "physics-laboratory": ("factory:physics-laboratory", 3),
}


def with_advanced_camera(fixture):
    """Upgrade only the isolated v4 soak fixture, following a real Ball Set instance."""
    result = deepcopy(fixture)
    result["version"] = 5
    working = result["working"]
    working["wide"] = False
    working["camera"] = CAMERA_DEFAULTS | {
        "mode": 8, "inspection": True,
        "distance_cm": 1350, "follow_id": working["resolved_balls"][0]["id"],
    }
    return result


def verify_classic_presentation(path, constrained):
    """Measure rendered matte pixels independently of the camera profile or window size."""
    from PIL import Image
    import numpy as np

    with Image.open(path) as image:
        width, height = image.size
        active_width = round(height * 4 / 3)
        side = (width - active_width) // 2
        if side < 8:
            raise ValueError("The Classic matte probe needs a widescreen image")
        pixels = np.asarray(image.convert("RGB"))
    # Ignore the output edge and a few pixels at the compositing boundary.
    band = pixels[height // 4:3 * height // 4]
    dark = np.max(band, axis=2) <= 3
    left, right = float(dark[:, 4:side - 4].mean()), float(dark[:, width-side+4:width - 4].mean())
    interior = float(dark[:, side + 8:width - side - 8].mean())
    if constrained:
        inner_edge_left = float(dark[:, side + 4:side + 12].mean())
        inner_edge_right = float(dark[:, width - side - 12:width - side - 4].mean())
        if min(left, right) < 0.995 or max(interior, inner_edge_left, inner_edge_right) > 0.15:
            raise ValueError(f"Expected a centered 4:3 active image in {path.name}: {(left, right, interior)}")
    elif max(left, right) > 0.10:
        raise ValueError(f"Widescreen should fill the viewport in {path.name}: {(left, right)}")
    return {"viewport": [width, height], "expected_active_width": active_width if constrained else width,
            "left_matte_fraction": left, "right_matte_fraction": right, "center_black_fraction": interior}


def demonstration_matrix(run, output, trials, legacy_diagnostics=True):
    """Capture protected records through the live production preset transaction."""
    from PIL import Image

    root = output / "demonstrations"
    root.mkdir()
    sizes = {"1080p": (1920, 1080), "2160p": (3840, 2160)}
    request = [
        {"name": f"{name}-{resolution}", "size": size, "cap": 0, "frames": 60,
         "scene": scene, "expected_balls": count, "factory_diagnostics": legacy_diagnostics and name == "physics-laboratory", "screenshot": f"{name}-{resolution}"}
        for name, (scene, count) in DEMONSTRATIONS.items() for resolution, size in sizes.items()
    ]
    for view, camera in (
        ("front", "factory:front-camera"), ("side", "factory:left-camera"),
        ("overhead", "factory:overhead-camera"), ("orbit", "factory:orbit-camera"),
        ("automatic-fit", "factory:auto-camera"), ("return-original", "factory:camera"),
    ):
        request.append({"name": view, "size": sizes["1080p"], "cap": 0, "frames": 60,
                        "scene": "factory:demonstration", "camera": camera,
                        "expected_balls": 1, "screenshot": view})
    for resolution, size in sizes.items():
        name = f"classic-widescreen-{resolution}"
        request.append({"name": name, "size": size, "cap": 0, "frames": 60,
                        "scene": "factory:classic-amiga", "camera": "factory:front-camera",
                        "expected_balls": 1, "screenshot": name})
    captures = trials(run, "visual-demonstrations", request)
    for trial in request:
        name, (width, height) = trial["name"], trial["size"]
        with Image.open(captures / f"{name}.png") as raw:
            frame = raw.crop((6, 70, 6 + width, 70 + height)) if raw.size == (width + 12, height + 76) else raw.copy()
            if frame.size != (width, height):
                raise ValueError(f"{name}: actual capture {frame.size} differs from the required native resolution")
            frame.convert("RGB").save(root / f"{name}.png")
    observations = json.loads((captures / "trials.json").read_text(encoding="utf-8"))
    (root / "trials.json").write_text(json.dumps(observations, indent=2) + "\n", encoding="utf-8")
    classic = {f"{mode}-{res}": verify_classic_presentation(root / f"classic-{mode}-{res}.png", mode == "amiga")
               for mode in ("amiga", "widescreen") for res in sizes}
    (root / "classic-aspect.json").write_text(json.dumps(classic, indent=2) + "\n", encoding="utf-8")
    return {"factory_demonstrations": len(DEMONSTRATIONS), "native_resolution_captures": 12,
            "additional_camera_captures": len(request) - 12, "evidence": "visual/demonstrations/trials.json"}
