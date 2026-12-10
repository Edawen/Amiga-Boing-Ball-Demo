# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Analyze Unreal CSV frame traces without treating missing timing values as zero."""

import argparse
import csv
import json
import math
from pathlib import Path
from statistics import mean, median


TIMINGS = (
    "FrameTime", "GameThreadTime", "RenderThreadTime", "RHIThreadTime", "GPUTime",
    "Slate/GameThread/DrawWindows_Private", "Slate/GameThread/PaintFastPath",
    "Exclusive/GameThread/Audio", "Exclusive/GameThread/UI",
    "GPU/LumenScreenProbeGather", "GPU/LumenReflections", "GPU/LumenSceneUpdate",
    "GPU/ShadowDepths", "GPU/TemporalSuperResolution", "GPU/PostProcessing", "GPU/SlateUI",
)


def statistics(samples):
    """Return observed duration, median and nearest-rank tails for nonempty timings."""
    ordered = sorted(samples)
    size = len(ordered)
    return {
        "samples": size,
        "sum_ms": sum(ordered),
        "mean_ms": mean(ordered),
        "median_ms": median(ordered),
        "p95_ms": ordered[math.ceil(0.95 * size) - 1],
        "p99_ms": ordered[math.ceil(0.99 * size) - 1],
    }


def read_timings(path):
    """Use the final header when Unreal appends columns during capture."""
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.reader(stream))
    if not rows or rows[-1][:1] != ["[HasHeaderRowAtEnd]"]:
        raise ValueError(f"{path} is missing complete Unreal CSV capture metadata")
    end_header = rows[-1][1] == "1"
    header = rows[-2] if end_header else rows[0]
    frames = rows[1:-2] if end_header else rows[1:-1]
    columns = {key: header.index(key) for key in TIMINGS if key in header}
    result = {}
    for key, index in columns.items():
        samples = [float(row[index]) for row in frames if index < len(row) and row[index]]
        if samples:
            if any(not math.isfinite(sample) or sample < 0 for sample in samples):
                raise ValueError(f"{path} contains invalid {key} timing")
            result[key] = statistics(samples)
    frame = result.get("FrameTime")
    if not frame or frame["samples"] != len(frames) or frame["sum_ms"] <= 0:
        raise ValueError(f"{path} is missing valid frame durations")
    return {"frames": len(frames), "fps": 1000 / frame["mean_ms"], "timings": result}


def summarize(folder):
    """Pair each complete capture with its observed viewport and pre-trial state."""
    trials = json.loads((folder / "trials.json").read_text(encoding="utf-8"))
    result = {}
    for trial in trials:
        name = trial["name"]
        measurement = read_timings(folder / f"{name}.csv")
        if measurement["frames"] != trial["frames"] or name in result:
            raise ValueError(f"Unexpected frame count or repeated trial name {name!r}")
        result[name] = {"trial": trial, **measurement}
    return result


def main():
    """Emit per-trial JSON for evidence archiving and independent comparison."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    result = {folder.name: summarize(folder) for folder in args.folders}
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
