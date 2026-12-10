# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Generate original floor, wall and ceiling PCM source assets for Amiga Boing."""
import argparse
import math
from pathlib import Path
import random
import struct
import wave

RATE = 48000
# Each partial supplies frequency (Hz), amplitude and exponential decay (seconds).
SOUNDS = {
    "Floor": (0.38, ((54, .78, .095), (86, .31, .065), (154, .22, .047), (281, .12, .027)), 1050, 0.16),
    "Wall": (0.24, ((91, .55, .056), (143, .36, .040), (219, .24, .028), (373, .13, .017)), 1550, 0.19),
    "Ceiling": (0.20, ((124, .48, .045), (186, .35, .032), (273, .21, .024), (446, .12, .016)), 1850, 0.18),
}


def synthesize(kind):
    """Return a reproducible one-shot waveform using damped partials and low-pass noise."""
    duration, modes, cutoff, noise_gain = SOUNDS[kind]
    rng = random.Random(62016)
    weight = 1 - math.exp(-math.tau * cutoff / RATE)
    filtered = 0.0
    values = []
    count = round(RATE * duration)
    for index in range(count):
        t = index / RATE
        filtered += weight * (rng.uniform(-1, 1) - filtered)
        # A brief downward chirp gives the resonator a soft, struck onset.
        phase_time = t + 0.12 * 0.016 * (1 - math.exp(-t / 0.016))
        partials = sum(amp * math.exp(-t / decay) * math.sin(math.tau * frequency * phase_time)
                       for frequency, amp, decay in modes)
        attack = min(t / 0.003, 1.0)
        tail = min((count - index - 1) / (RATE * 0.028), 1.0)
        values.append(attack * tail * (partials + noise_gain * filtered * math.exp(-t / 0.014)))
    # Give the wall and ceiling separate peak headroom and avoid an audible DC offset.
    mean = sum(values) / len(values)
    centered = [(value - mean * min(i / 144, 1, (count - i - 1) / 1344))
                for i, value in enumerate(values)]
    peak = max(map(abs, centered))
    target = {"Floor": .68, "Wall": .54, "Ceiling": .48}[kind]
    return [round(32767 * value * target / peak) for value in centered]


def main():
    """Write mono little-endian 16-bit PCM source files."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("Audio/Source"))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for kind in SOUNDS:
        samples = synthesize(kind)
        with wave.open(str(args.output / f"SW_Boing{kind}.wav"), "wb") as output:
            output.setparams((1, 2, RATE, len(samples), "NONE", "not compressed"))
            output.writeframes(struct.pack(f"<{len(samples)}h", *samples))


if __name__ == "__main__":
    main()
