# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Measure renderer variation in verified native-resolution Boing captures.

Requires NumPy and Pillow. Values are display-referred Rec.709 luma on an
8-bit scale. Pixels in moving comparisons come from the same indexed pose
across two replays, so the residual excludes intended pose-to-pose changes.
The moving floor strip excludes the sphere during the airborne part only.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image


REGIONS = {
    "shadow": (804, 909, 942, 1002),
    "floor": (644, 949, 1275, 1037),
    "reflection": (867, 1003, 939, 1056),
    "back_wall": (1020, 547, 1160, 620),
    "side_wall": (1302, 547, 1382, 620),
    "sphere": (838, 739, 918, 807),
    "gi_near_ball": (747, 750, 780, 816),
    "gi_opposite": (1140, 750, 1173, 816),
}
WEIGHTS = np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)


class Capture:
    """Read capture metadata and verify its frame and pixel coverage."""

    def __init__(self, folder):
        """Validate the sequence indexes before decoding screenshots."""
        self.folder = folder
        self.data = json.loads((folder / "capture.json").read_text(encoding="utf-8"))
        self.frames = self.data["shots"]
        self.size = tuple(self.data["viewport"])
        self.scale = self.size[0] // 1920
        assert self.size == (1920 * self.scale, 1080 * self.scale)
        frames = [shot["engine_frame"] for shot in self.frames]
        assert len(frames) == self.data["profile"]["frames"]
        assert frames == list(range(frames[0], frames[0] + len(frames)))
        assert len({shot["file"] for shot in self.frames}) == len(frames)

    def images(self, regions):
        """Decode each PNG once and return its selected RGB rectangles."""
        boxes = {name: tuple(value * self.scale for value in REGIONS[name]) for name in regions}
        for shot in self.frames:
            with Image.open(self.folder / shot["file"]) as image:
                assert image.size == self.size
                yield {name: np.asarray(image.crop(box).convert("RGB"), dtype=np.float32)
                       for name, box in boxes.items()}


def describe_difference(measurements):
    """Summarize absolute luma change and quantify larger per-pixel differences."""
    values = np.asarray(measurements)
    return {
        "mae": float(np.mean(values)),
        "p95_frame_mae": float(np.percentile(np.mean(values, axis=(1, 2)), 95)),
        "pixels_over_1_percent": float(np.mean(values > 1) * 100),
        "pixels_over_3_percent": float(np.mean(values > 3) * 100),
    }


def fixed(capture):
    """Measure per-pixel temporal differences in a fixed camera and pose."""
    assert len(capture.frames) >= 30
    assert len({tuple(shot["pose"]) for shot in capture.frames}) == 1
    frames = list(capture.images(REGIONS))
    report = {}
    for name in REGIONS:
        rgb = np.stack([frame.pop(name) for frame in frames])
        luma = rgb @ WEIGHTS
        report[name] = describe_difference(np.abs(np.diff(luma, axis=0)))
        report[name]["mean_temporal_std"] = float(luma.std(axis=0).mean())
        report[name]["mean_luma"] = float(luma.mean())
        report[name]["mean_red_excess"] = float((rgb[..., 0] - rgb[..., 1:].mean(axis=-1)).mean())
    return report


def replay(first, second, limit=None):
    """Measure same-pose residuals between controlled repeats of a moving sequence."""
    assert first.size == second.size and first.data["camera"] == second.data["camera"]
    first_frames, second_frames = first.frames[:limit], second.frames[:limit]
    assert len(first_frames) == len(second_frames) >= 30
    assert [shot["pose"] for shot in first_frames] == [shot["pose"] for shot in second_frames]
    for key in ("post", "lights", "cvars"):
        assert first.data[key] == second.data[key]
    residuals = []
    contact_residuals = []
    per_frame = []
    for shot, a, b in zip(first_frames, first.images(("floor",)), second.images(("floor",))):
        difference = np.abs((a["floor"] - b["floor"]) @ WEIGHTS)
        height = shot["pose"][2]
        per_frame.append({"pose": shot["pose"], "mae": float(difference.mean())})
        if height >= 255:
            residuals.append(difference)
        if height <= 165:
            contact_residuals.append(difference)
    return {"total_frames": len(first_frames),
            "airborne_frames": len(residuals), "floor": describe_difference(residuals),
            "near_contact_frames": len(contact_residuals),
            "near_contact_floor_and_sphere_edge": describe_difference(contact_residuals),
            "per_frame_floor": per_frame}


def compare_static(first, second, regions):
    """Report signed luma/chroma changes between static diagnostic captures."""
    assert first.size == second.size and first.data["camera"] == second.data["camera"]
    assert first.frames[0]["pose"] == second.frames[0]["pose"]
    a, b = (list(capture.images(regions)) for capture in (first, second))
    result = {}
    for name in regions:
        difference = np.mean([frame[name] for frame in b], axis=0)
        difference -= np.mean([frame[name] for frame in a], axis=0)
        luma = difference @ WEIGHTS
        result[name] = {
            "mean_luma_delta": float(luma.mean()),
            "p95_luma_delta": float(np.percentile(luma, 95)),
            "mean_red_excess_delta": float((difference[..., 0] - difference[..., 1:].mean(axis=-1)).mean()),
            "mean_absolute_luma_delta": float(np.abs(luma).mean()),
            "first_luma_spatial_std": float((np.mean([frame[name] for frame in a], axis=0)
                                            @ WEIGHTS).std()),
            "second_luma_spatial_std": float((np.mean([frame[name] for frame in b], axis=0)
                                             @ WEIGHTS).std()),
        }
    return result


def check_motion_against_rest(motion, index, rest):
    """Measure history-dependent differences at an identical rendered pose."""
    assert motion.size == rest.size and motion.data["camera"] == rest.data["camera"]
    assert np.allclose(motion.frames[index]["pose"], rest.frames[0]["pose"], rtol=0, atol=1e-9)
    for name in ("lights", "post", "cvars"):
        assert motion.data[name] == rest.data[name]
    box = tuple(value * motion.scale for value in (640, 684, 1280, 1064))
    with Image.open(motion.folder / motion.frames[index]["file"]) as image:
        moving = np.asarray(image.crop(box).convert("RGB"), dtype=np.float32)
    settled = []
    for shot in rest.frames:
        with Image.open(rest.folder / shot["file"]) as image:
            settled.append(np.asarray(image.crop(box).convert("RGB"), dtype=np.float32))
    difference = np.abs((moving - np.mean(settled, axis=0)) @ WEIGHTS)
    return {"frame_index": index, "region_at_1080p": [640, 684, 1280, 1064],
            **describe_difference(difference[np.newaxis, ...])}


def main():
    """Write machine-readable metrics for explicitly selected inputs."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--fixed", nargs="+", type=Path, default=[])
    parser.add_argument("--replay", nargs=2, type=Path, action="append", default=[])
    parser.add_argument("--replay-limit", type=int, help="compare only the first N matched frames")
    parser.add_argument("--compare", nargs=2, type=Path, action="append", default=[])
    parser.add_argument("--motion-rest", nargs=3, action="append", default=[],
                        metavar=("MOTION", "INDEX", "REST"))
    args = parser.parse_args()
    result = {"regions_at_1080p": REGIONS, "fixed": {}, "replay": {}, "static_comparison": {},
              "motion_vs_rest": {}}
    for path in args.fixed:
        result["fixed"][path.name] = fixed(Capture(path))
    for first, second in args.replay:
        result["replay"][f"{first.name}/{second.name}"] = replay(
            Capture(first), Capture(second), args.replay_limit)
    for first, second in args.compare:
        result["static_comparison"][f"{first.name}/{second.name}"] = compare_static(
            Capture(first), Capture(second), ("shadow", "back_wall", "side_wall", "gi_near_ball", "gi_opposite"))
    for motion, index, rest in args.motion_rest:
        result["motion_vs_rest"][Path(rest).name] = check_motion_against_rest(
            Capture(Path(motion)), int(index), Capture(Path(rest)))
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
