# Sound synthesis and provenance

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

All three samples were generated from original project code. They contain no recordings, music, libraries of effects, or sample from the historical Amiga demonstration. The project author supplies the waveforms and source for redistribution with Amiga Boing. No separate permission for third-party recordings or samples is needed. The project copyright notice applies to the generated material.

| Asset | Duration | Modal frequencies | Noise low-pass cutoff | PCM peak |
| --- | ---: | --- | ---: | ---: |
| `SW_BoingFloor` | 380 ms | 54, 86, 154, 281 Hz | 1,050 Hz | 0.68 |
| `SW_BoingWall` | 240 ms | 91, 143, 219, 373 Hz | 1,550 Hz | 0.54 |
| `SW_BoingCeiling` | 200 ms | 124, 186, 273, 446 Hz | 1,850 Hz | 0.48 |

The waveform sums four exponentially decaying sine modes with a brief downward onset chirp. A seeded noise burst passes through a first-order low-pass filter and decays with a 14 ms time constant. A 3 ms attack and 28 ms tail fade prevent clicks. A windowed mean correction and per-asset peak scaling preserve headroom. The floor carries the longest low-frequency resonance. Walls use a shorter higher knock, and the ceiling is lighter and shorter. The front boundary uses the wall variant when enabled.

Run `python tools/generate_boing_audio.py` from the project root. The [generator](../tools/generate_boing_audio.py) writes reproducible mono, 48 kHz, little-endian signed 16-bit PCM WAVs under `Audio/Source`. Run [the editor importer](../tools/import_boing_audio.py) through the local Unreal Remote CLI to update `/Game/Boing/Audio`. It saves engine-native SoundWaves in PCM mode. The authoring step leaves the map and materials untouched.
