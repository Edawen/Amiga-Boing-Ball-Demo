# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Synthesize Amiga Boing's twenty alpha.6 impact sounds without external samples."""

import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import random
import struct
import wave

RATE = 48000

# Timbre defines a base pitch, modal ratios, relative amplitudes, decay
# constants, noise cutoff and gain, then a transient pitch drop.
PROFILES = {
    "Retro": (170, ((1, 1.0, .041), (3, .24, .027), (5, .11, .017), (7, .06, .010)),
              2400, .13, .18),
    "Soft": (108, ((1, 1.0, .061), (1.62, .24, .036), (2.43, .10, .023)),
             760, .21, .07),
    "Metallic": (211, ((1, .70, .050), (1.51, .42, .046), (2.37, .39, .034),
                        (3.79, .23, .022), (5.07, .12, .016)), 3600, .16, .025),
    "Bells": (330, ((1, 1.0, .079), (2.01, .31, .061), (2.76, .24, .055),
                     (4.08, .12, .039), (5.44, .06, .025)), 2100, .035, .008),
}

# A shared semantic map gives each surface a distinct pitch, envelope length,
# peak headroom and click character across all four profiles.
IMPACTS = {
    "Floor": (.82, 1.0, .60, .95),
    "Wall": (1.00, .72, .46, 1.15),
    "Ceiling": (1.26, .62, .39, .78),
    "Pair": (1.50, .69, .48, 1.20),
    "Front": (1.12, .57, .35, 1.03),
}

DURATIONS = {"Retro": .195, "Soft": .275, "Metallic": .260, "Bells": .335}
PROFILE_LEVELS = {"Retro": .84, "Soft": .69, "Metallic": .80, "Bells": .73}


def synthesize(profile, impact):
    """Return one deterministic, DC-corrected 16-bit one-shot and its synthesis metadata."""
    base, partials, cutoff, noise_gain, bend = PROFILES[profile]
    pitch, dilation, peak_level, impact_noise = IMPACTS[impact]
    frame_count = round(DURATIONS[profile] * dilation * RATE)
    seed = f"Edward Teach Computing/Amiga Boing/alpha.6/{profile}/{impact}"
    rng = random.Random(seed)
    frequencies = [base * pitch * ratio for ratio, _, _ in partials]
    decays = [decay * dilation for _, _, decay in partials]
    gains = [gain for _, gain, _ in partials]
    lowpass = min(6000, cutoff * pitch)
    noise_step = 1 - math.exp(-math.tau * lowpass / RATE)
    filtered = 0.0
    raw = []
    window = []
    for index in range(frame_count):
        t = index / RATE
        filtered += noise_step * (rng.uniform(-1, 1) - filtered)
        phase_time = t + bend * .011 * (1 - math.exp(-t / .011))
        modes = sum(gain * math.exp(-t / decay) * math.sin(math.tau * frequency * phase_time)
                    for frequency, decay, gain in zip(frequencies, decays, gains))
        tap = noise_gain * impact_noise * filtered * math.exp(-t / .008)
        attack = min(t / .0035, 1)
        release = min((frame_count - 1 - index) / (RATE * .025), 1)
        window.append(attack * release)
        raw.append((modes + tap) * window[-1])

    # Subtract using the same envelope so the PCM mean approaches zero without
    # introducing a discontinuity at the endpoints.
    correction = math.fsum(raw) / math.fsum(window)
    centered = [sample - correction * weight for sample, weight in zip(raw, window)]
    peak = max(map(abs, centered))
    target = peak_level * PROFILE_LEVELS[profile]
    pcm = [round(32767 * sample * target / peak) for sample in centered]
    metadata = {
        "profile": profile, "impact": impact, "frames": frame_count,
        "duration_seconds": round(frame_count / RATE, 8),
        "modal_frequencies_hz": [round(frequency, 3) for frequency in frequencies],
        "lowpass_cutoff_hz": round(lowpass, 3), "peak_pcm": max(map(abs, pcm)),
        "rms_pcm": round(math.sqrt(sum(sample * sample for sample in pcm) / frame_count), 3),
        "mean_pcm": round(sum(pcm) / frame_count, 6),
    }
    return pcm, metadata


def write_bank(output):
    """Write the new profiles and a hash-bound provenance manifest beside the WAVs."""
    output.mkdir(parents=True, exist_ok=True)
    records = {}
    for profile in PROFILES:
        for impact in IMPACTS:
            name = f"SW_Boing{profile}{impact}.wav"
            samples, metadata = synthesize(profile, impact)
            path = output / name
            with wave.open(str(path), "wb") as stream:
                stream.setparams((1, 2, RATE, len(samples), "NONE", "not compressed"))
                stream.writeframes(struct.pack(f"<{len(samples)}h", *samples))
            payload = path.read_bytes()
            records[name] = {**metadata, "bytes": len(payload), "sha256": sha256(payload).hexdigest()}
    manifest = {
        "generator": "tools/generate_boing_audio_profiles.py",
        "source": "Original procedural waveforms generated for Amiga Boing. Copyright 2026 Edward Teach Computing.",
        "sample_reuse": "None. No recordings, sample libraries or historical Amiga audio.",
        "format": {"encoding": "PCM signed 16-bit little-endian", "sample_rate_hz": RATE, "channels": 1},
        "files": records,
    }
    with (output / "impact_profiles.json").open("w", encoding="utf-8", newline="\n") as stream:
        json.dump(manifest, stream, sort_keys=True, indent=2)
        stream.write("\n")


def main():
    """Generate the twenty alpha.6 source files in Audio/Source or an explicit folder."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("Audio/Source"))
    write_bank(parser.parse_args().output)


if __name__ == "__main__":
    main()
