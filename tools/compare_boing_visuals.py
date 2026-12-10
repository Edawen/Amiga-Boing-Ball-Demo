# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Compare matching fixed-pose captures and produce a review contact sheet."""

import argparse
import json
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


RESOLUTION = (3840, 2160)


def open_capture(path):
    """Read a full-size RGB viewport crop produced using the same window geometry."""
    with Image.open(path) as captured:
        if captured.size != RESOLUTION:
            raise ValueError(f"{path} is {captured.size} rather than {RESOLUTION}")
        return captured.convert("RGB")


def compare(reference, other):
    """Return channel-code differences and the count of pixels above eight codes."""
    delta = np.abs(np.asarray(reference, dtype=np.int16) - np.asarray(other, dtype=np.int16))
    metrics = {
        "mean_absolute_rgb_codes": float(delta.mean()),
        "p95_absolute_rgb_codes": float(np.percentile(delta, 95)),
        "p99_absolute_rgb_codes": float(np.percentile(delta, 99)),
        "pixels_over_8_codes_percent": float((delta.max(axis=2) > 8).mean() * 100),
    }
    return metrics, Image.fromarray(np.minimum(delta * 4, 255).astype(np.uint8))


def contact_sheet(path, panes):
    """Place three matched results and a four-times amplified difference in a single PNG."""
    image = Image.new("RGB", (1920, 1160), (24, 27, 34))
    draw = ImageDraw.Draw(image)
    font_path = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts/segoeui.ttf"
    font = ImageFont.truetype(str(font_path), 22) if font_path.exists() else ImageFont.load_default()
    for index, (label, pane) in enumerate(panes):
        x, y = 960 * (index % 2), 580 * (index // 2)
        draw.text((x + 15, y + 8), label, font=font, fill="white")
        image.paste(pane.resize((960, 540), Image.Resampling.LANCZOS), (x, y + 40))
    image.save(path)


def main():
    """Write scoped evidence for the unchanged default and the existing lower preset."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accepted", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    accepted, candidate, low = map(open_capture, (args.accepted, args.candidate, args.low))
    default_metrics, _ = compare(accepted, candidate)
    preset_metrics, preset_difference = compare(candidate, low)
    output = {"resolution": RESOLUTION, "ultra_comparison": default_metrics, "preset_comparison": preset_metrics}
    args.output.with_suffix(".json").write_text(json.dumps(output, indent=2) + "\n", encoding="utf-8")
    contact_sheet(args.output.with_suffix(".png"), (
        ("Accepted Ultra", accepted), ("v0.7.0 Ultra", candidate),
        ("v0.7.0 Low", low), ("Low / Ultra absolute RGB difference, amplified 4×", preset_difference),
    ))


if __name__ == "__main__":
    main()
