# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Compare approved waveform matches and Unreal dispatch records across audio trials."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
from statistics import median


RECORD = re.compile(
    r"^\[([^]]+)\]\[\s*(\d+)\]LogBoingAudio: Display: (impact|voice) id=(\d+) "
    r"sim=[\d.]+ face=(\d+)"
)
MINIMUM_CORRELATION = 0.90


def read_delivery(path, reset_time=None):
    """Pair impact observation and voice submission for one reset-bounded gameplay run."""
    impacts, voices = {}, {}
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if not (match := RECORD.match(line)):
            continue
        stamp, frame, kind, sequence, face = match.groups()
        wall = datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f")
        if reset_time is not None and wall < reset_time:
            continue
        entry = (wall, int(frame), int(face))
        sequence = int(sequence)
        if kind == "impact":
            if sequence in impacts:
                raise ValueError(f"{path} contains multiple gameplay runs")
            impacts[sequence] = entry
        elif "preview=0" in line:
            if sequence in voices or sequence not in impacts:
                raise ValueError(f"{path} has a duplicate or unmatched voice {sequence}")
            active = int(re.search(r"\bactive=(\d+)", line)[1])
            voices[sequence] = (*entry, active)
    if not impacts or not voices:
        raise ValueError(f"{path} contains no matching gameplay submissions")
    matched = [(impacts[i], voice) for i, voice in voices.items()]
    if any(impact[2] != voice[2] for impact, voice in matched):
        raise ValueError("A submitted audio variant does not match its analytical collision")
    return {
        "impact_log_records": len(impacts),
        "voice_log_records": len(voices),
        "same_frame_submissions": sum(a[1] == b[1] for a, b in matched),
        "observation_to_submission_ms": [
            (b[0] - a[0]).total_seconds() * 1000 for a, b in matched
        ],
        "max_voices_observed_at_submission": max(voice[3] for voice in voices.values()),
        "suppressed_front": sum(entry[2] == 2 for i, entry in impacts.items() if i not in voices),
        "other_unsubmitted_impact_records": sum(entry[2] != 2 for i, entry in impacts.items() if i not in voices),
    }


def measurements(trial):
    """Apply the identical correlation gate to every trial before comparing offsets."""
    raw = json.loads((trial / "audio-verification.json").read_text(encoding="utf-8"))
    hits = [event for event in raw["events"] if event["sample_correlation"] >= MINIMUM_CORRELATION]
    if len(hits) < 9 or {event["variant"] for event in hits} != {"Ceiling", "Floor", "Wall"}:
        raise ValueError(f"{trial} has insufficient correlated gameplay audio")
    offsets = [event["estimated_loopback_offset_ms"] for event in hits]
    cutoff = datetime.fromtimestamp(raw["clocks"]["video_start_utc_epoch"] - 5,
                                    tz=timezone.utc).replace(tzinfo=None)
    return {
        "matched": len(hits),
        "excluded": len(raw["events"]) - len(hits),
        "min_ms": min(offsets),
        "median_ms": median(offsets),
        "max_ms": max(offsets),
        "peak_pcm": raw["stereo_peak"],
        "clocks": raw["clocks"],
        "events": hits,
        "dispatch": read_delivery(trial / "unreal.log", cutoff),
    }


def main():
    """Write a comparison with absolute latency and like-for-like median differences."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accepted", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    accepted, candidate = measurements(args.accepted), measurements(args.candidate)
    delta = candidate["median_ms"] - accepted["median_ms"]
    result = {
        "minimum_waveform_correlation": MINIMUM_CORRELATION,
        "accepted": accepted, "candidate": candidate,
        "median_change_ms": delta,
        "median_change_percent": 100 * delta / accepted["median_ms"],
    }
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"{accepted['median_ms']:.2f} ms -> {candidate['median_ms']:.2f} ms, {delta:+.2f} ms")


if __name__ == "__main__":
    main()
