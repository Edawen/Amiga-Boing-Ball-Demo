# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Match recorded Unreal audio to logged impact submissions and plot the stereo waveform."""
import argparse
from collections import Counter
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import wave

import numpy as np
from PIL import Image, ImageDraw

FACE_NAMES = ("-X wall", "+X wall", "Front", "Back", "Floor", "Ceiling")
COLORS = {"Floor": (241, 155, 73), "Ceiling": (125, 187, 248), "Wall": (125, 217, 166)}


def pcm(path):
    """Decode a signed 16-bit PCM WAV into floating samples."""
    with wave.open(str(path), "rb") as recording:
        assert recording.getsampwidth() == 2
        rate = recording.getframerate()
        channels = recording.getnchannels()
        return rate, np.frombuffer(recording.readframes(recording.getnframes()),
                                   dtype="<i2").reshape(-1, channels).astype(float) / 32768


def load_events(log, start):
    """Read the actual gameplay impact and voice records around the video interval."""
    impacts, voices = {}, []
    for line in log.read_text(encoding="utf-8", errors="replace").splitlines():
        if "LogBoingAudio: Display:" not in line:
            continue
        wall = datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=timezone.utc).timestamp()
        if not start + 0.05 < wall < start + 11.85:
            continue
        m = re.search(r"(impact|voice) id=(\d+) sim=([\d.]+) face=(\d+)", line)
        if not m:
            continue
        kind, seq, seconds, face = m.groups()
        if kind == "impact":
            impacts[int(seq)] = (int(face), float(seconds))
        elif "preview=0" in line:
            gain = float(re.search(r"gain=([\d.]+)", line)[1])
            assert impacts[int(seq)] == (int(face), float(seconds))
            voices.append((int(seq), float(seconds), int(face), wall, gain))
    assert len({seq for seq, *_ in voices}) == len(voices)
    return impacts, voices


def match(recording, template, near):
    """Locate the source's early 65 ms by normalized waveform correlation."""
    # The speaker buffer follows the submitted event. Exclude previous strikes
    # of the same sample while allowing the endpoint's measured buffering.
    beginning = max(0, near + 1440)
    ending = min(len(recording), near + 7200 + len(template))
    region = recording[beginning:ending]
    dots = np.correlate(region, template, mode="valid")
    energy = np.convolve(region * region, np.ones(len(template)), mode="valid")
    norms = np.sqrt(np.maximum(energy, 1e-16) * np.dot(template, template))
    normalized = dots / norms
    best = int(np.argmax(normalized))
    return beginning + best, float(normalized[best])


def plot(path, stereo, rate, video_offset, events):
    """Draw real speaker waveforms with impact submissions on the video timeline."""
    image = Image.new("RGB", (1600, 560), (19, 26, 36))
    draw = ImageDraw.Draw(image)
    draw.text((30, 20), "Amiga Boing gameplay | actual Windows speaker loopback", fill="white")
    draw.text((30, 44), "Vertical markers are Unreal voice submissions. Time is relative to the video.", fill="white")
    points = 1510
    x0 = 68
    centers = [195, 386]
    for second in range(13):
        x = x0 + second * (points - 1) / 12
        draw.line((x, 80, x, 490), fill=(52, 64, 80))
        draw.text((x - 4, 505), str(second), fill="white")
    for event in events:
        x = x0 + event["video_seconds"] * (points - 1) / 12
        draw.line((x, 82, x, 487), fill=COLORS[event["variant"]])
    for channel, center in enumerate(centers):
        draw.text((24, center - 7), "L" if channel == 0 else "R", fill="white")
        draw.line((x0, center, x0 + points - 1, center), fill=(72, 85, 105))
        for x in range(points):
            i = max(0, int((video_offset + x * 12 / points) * rate))
            j = min(len(stereo), int((video_offset + (x + 1) * 12 / points) * rate))
            if j > i:
                wave_part = stereo[i:j, channel]
                draw.line((x0+x, center - 610*wave_part.max(), x0+x, center - 610*wave_part.min()),
                          fill=(222, 230, 243))
    for index, (kind, color) in enumerate(COLORS.items()):
        x = 620 + 150 * index
        draw.line((x, 538, x + 22, 538), fill=color, width=2)
        draw.text((x + 30, 531), kind, fill="white")
    image.save(path)


def main():
    """Validate the capture and write machine-readable timing and visual evidence."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, required=True)
    parser.add_argument("--log", type=Path, required=True)
    parser.add_argument("--source", type=Path, default=Path("Audio/Source"))
    args = parser.parse_args()
    folder = args.evidence
    clocks = json.loads((folder / "av-capture.json").read_text())
    rate, stereo = pcm(folder / "speaker-loopback.wav")
    assert rate == 48000 and stereo.shape[1] == 2
    aud, vid = clocks["audio_start_utc_epoch"], clocks["video_start_utc_epoch"]
    impacts, voices = load_events(args.log, vid)
    mono = stereo.mean(axis=1)
    events = []
    for seq, sim, face, time, gain in voices:
        variant = "Floor" if face == 4 else "Ceiling" if face == 5 else "Wall"
        source_rate, template = pcm(args.source / f"SW_Boing{variant}.wav")
        assert source_rate == rate
        i, correlation = match(mono, template[:3120, 0], round((time - aud) * rate))
        peaks = np.max(np.abs(stereo[i:i + 3120]), axis=0).tolist()
        events.append({"sequence": seq, "face": FACE_NAMES[face], "variant": variant,
                       "video_seconds": time - vid, "simulation_seconds": sim, "gain": gain,
                       "estimated_loopback_offset_ms": (aud + i/rate - time)*1000,
                       "sample_correlation": correlation, "channel_peaks": peaks})
    assert len(events) > 8 and {event["variant"] for event in events} == set(COLORS)
    assert max(abs(stereo.ravel())) < 1
    stats = {"clocks": clocks, "registered_impacts": len(impacts),
             "correlation_search_offset_ms": [30, 150],
             "unsounded_front_events": sum(1 for seq, pair in impacts.items()
                                          if pair[0] == 2 and seq not in {v[0] for v in voices}),
             "submitted_by_variant": dict(Counter(e["variant"] for e in events)),
             "stereo_peak": np.max(np.abs(stereo), axis=0).tolist(),
             "events": events}
    (folder / "audio-verification.json").write_text(json.dumps(stats, indent=2) + "\n")
    plot(folder / "waveform.png", stereo, rate, vid - aud, events)
    print([(e["face"], round(e["sample_correlation"], 3), round(e["estimated_loopback_offset_ms"], 1))
           for e in events])


if __name__ == "__main__":
    main()
