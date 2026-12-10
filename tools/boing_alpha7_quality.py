# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Measure actual runtime quality presets with matched poses and repeated native trials."""

from copy import deepcopy
import json
from statistics import median

from tools.boing_qualification_editor import json_write
from tools.measure_boing_performance import summarize


QUALITY = ("Low", "Medium", "High", "Ultra")
SIZES = {"1080p": (1920, 1080), "2160p": (3840, 2160)}


def comparison_fixture():
    """Create an owned historical-library fixture with four named production render profiles."""
    from tools.boing_qualification_editor import unchanged_defaults

    preferences = unchanged_defaults()
    records = []
    for quality, name in enumerate(QUALITY):
        records.append({"id": f"{quality + 1:032x}", "name": f"Measured {name}", "category": "rendering",
                        "value": {"settings": deepcopy(preferences) | {"quality": quality}, "wide": False},
                        "links": {}})
    return {"version": 1, "format": "library", "working": {"settings": preferences, "wide": False},
            "defaults": {}, "records": records}


def matched_trials():
    """Alternate order while keeping each scene, pose, cap, exposure and scale constant."""
    for scene, factory, count in (("modern", "factory:demonstration", 1),
                                  ("metallic", "factory:metallic-showcase", 3)):
        for resolution, pixels in SIZES.items():
            for repeat, indices in enumerate((range(4), range(3, -1, -1)), 1):
                for quality in indices:
                    base = f"{scene}-{resolution}-{QUALITY[quality].lower()}"
                    row = {"name": f"{base}-{repeat}", "size": pixels, "scene": factory,
                           "components": [f"{quality + 1:032x}"], "cap": 0, "frames": 240,
                           "quality_probe": quality, "expected_balls": count}
                    if repeat == 1:
                        row["screenshot"] = base
                    yield row


def measure(run, capture):
    """Capture through the established CSV window, then inspect and summarize outside it."""
    import numpy as np
    from PIL import Image

    request = list(matched_trials())
    captures = capture(run, "alpha7-graphics", request, preset_library=comparison_fixture())
    rows = json.loads((captures / "trials.json").read_bytes())
    if len(rows) != len(request):
        raise ValueError("The graphics quality comparison is incomplete")
    timing = summarize(captures)
    result = {}
    for scene in ("modern", "metallic"):
        for resolution, pixels in SIZES.items():
            group = f"{scene}-{resolution}"
            with Image.open(captures / f"{group}-ultra.png") as example:
                reference = np.asarray(native_image(example, pixels), dtype=np.int16)
            group_data = {}
            for name in QUALITY:
                prefix = f"{group}-{name.lower()}"
                with Image.open(captures / f"{prefix}.png") as image:
                    current = native_image(image, pixels)
                    current.save(captures / f"{prefix}-native.png")
                    delta = np.abs(np.asarray(current, dtype=np.int16) - reference)
                    if name != "Ultra":
                        Image.fromarray(np.minimum(delta * 6, 255).astype(np.uint8)).save(
                            captures / f"{prefix}-difference.png")
                trials = [timing[f"{prefix}-{repeat}"]["timings"] for repeat in (1, 2)]
                group_data[name] = {"native_resolution": list(pixels), "trials": trials,
                                    "mean_rgb_code_distance": float(delta.mean()),
                                    "p99_rgb_code_distance": float(np.percentile(delta, 99)),
                                    "frame_median_ms": median(t["FrameTime"]["median_ms"] for t in trials),
                                    "frame_p95_ms": median(t["FrameTime"]["p95_ms"] for t in trials),
                                    "frame_p99_ms": median(t["FrameTime"]["p99_ms"] for t in trials)}
            for record in group_data.values():
                ultra = group_data["Ultra"]["frame_median_ms"]
                record["median_change_percent_vs_ultra"] = 100 * (record["frame_median_ms"] / ultra - 1)
            result[group] = group_data
    json_write(run.path / "performance" / "alpha7-quality.json", result)
    return result


def native_image(image, pixels):
    """Remove only the known PIE window frame and require the requested viewport pixel size."""
    width, height = pixels
    if image.size == (width + 12, height + 76):
        image = image.crop((6, 70, 6 + width, 70 + height))
    if image.size != pixels:
        raise ValueError(f"Expected a native {pixels} capture, obtained {image.size}")
    return image.convert("RGB")
