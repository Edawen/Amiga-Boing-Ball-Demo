# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Summarize exact-resolution Unreal CSV timings without external dependencies."""
import argparse
import csv
import json
import math
from pathlib import Path
import statistics


def summarize_csv(path):
    """Read positive frame times and available CPU/GPU timer medians."""
    with path.open(newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream)
        rows = []
        for row in reader:
            try:
                value = float(row.get("FrameTime") or "nan")
            except ValueError:
                continue
            if math.isfinite(value) and value > 0:
                rows.append(row)
    if not rows:
        raise ValueError(f"No frame timings found: {path}")
    frame_times = sorted(float(row["FrameTime"]) for row in rows)
    summary = {
        "frames": len(frame_times),
        "average_fps": 1000 / statistics.mean(frame_times),
        "median_frame_ms": statistics.median(frame_times),
        "p95_frame_ms": frame_times[math.ceil(len(frame_times) * 0.95) - 1],
    }
    keys = {
        "median_cpu_game_thread_ms": "GameThreadTime",
        "median_cpu_render_thread_ms": "RenderThreadTime",
        "median_gpu_frame_ms": next(
            (key for key in ("GPUFrameTime", "GPUTime", "GPU/FrameTime", "GPU/Total") if key in rows[0]), ""
        ),
    }
    for name, field in keys.items():
        values = []
        for row in rows:
            try:
                number = float(row.get(field) or "nan")
            except ValueError:
                continue
            if math.isfinite(number) and number > 0:
                values.append(number)
        summary[name] = statistics.median(values) if values else None
    return summary


def main():
    """Generate JSON performance evidence from explicitly identified CSVs."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", nargs="+", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    report = {path.stem: summarize_csv(path) for path in args.inputs}
    payload = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.write_text(payload, encoding="utf-8")
    print(payload, end="")


if __name__ == "__main__":
    main()

