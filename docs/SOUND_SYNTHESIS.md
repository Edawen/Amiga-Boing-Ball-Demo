# Sound synthesis and provenance

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

The three Original samples were generated from original project code. They contain no recordings, music, sample libraries or audio from the historical Amiga demonstration. The project author supplies the waveforms and source for redistribution with Amiga Boing. No separate permission for third-party recordings or samples is needed. The project copyright notice applies to the generated material and the alpha.6 impact bank.

| Asset | Duration | Modal frequencies | Noise low-pass cutoff | PCM peak |
| --- | ---: | --- | ---: | ---: |
| `SW_BoingFloor` | 380 ms | 54, 86, 154, 281 Hz | 1,050 Hz | 0.68 |
| `SW_BoingWall` | 240 ms | 91, 143, 219, 373 Hz | 1,550 Hz | 0.54 |
| `SW_BoingCeiling` | 200 ms | 124, 186, 273, 446 Hz | 1,850 Hz | 0.48 |

The waveform sums four exponentially decaying sine modes with a brief downward onset chirp. A seeded noise burst passes through a first-order low-pass filter and decays with a 14 ms time constant. A 3 ms attack and 28 ms tail fade prevent clicks. A windowed mean correction and per-asset peak scaling preserve headroom. The floor carries the longest low-frequency resonance. Walls use a shorter higher knock, and the ceiling is lighter and shorter. The front boundary uses the wall variant when enabled.

Run `python tools/generate_boing_audio.py` from the project root. The [generator](../tools/generate_boing_audio.py) writes reproducible mono, 48 kHz, little-endian signed 16-bit PCM WAVs under `Audio/Source`. Run [the editor importer](../tools/import_boing_audio.py) through the local Unreal Remote CLI to update `/Game/Boing/Audio`. It saves engine-native SoundWaves in PCM mode. The authoring step leaves the map and materials untouched.

## Alpha.6 profile bank

Each of the four added timbres supplies a separate floor, wall, ceiling, ball-to-ball and front-boundary clip. A shorter envelope and lower peak help the ceiling and front sounds sit below the floor impact. Ball-to-ball contacts have a brighter attack and a distinct pitch. Silent uses the playback profile's mute policy and needs no audio asset.

| Profile | Synthesis | Base pitch | Maximum duration |
| --- | --- | ---: | ---: |
| Classic Retro | Odd harmonics with a short downward pitch bend | 170 Hz | 195 ms |
| Soft | Warm low partials and a lightly filtered noise tap | 108 Hz | 275 ms |
| Metallic | Inharmonic resonances and a brighter onset | 211 Hz | 260 ms |
| Bells | Chime-like fundamental, octave and inharmonic partials | 330 Hz | 335 ms |

Use `python tools/generate_boing_audio_profiles.py` to reproduce the twenty WAVs and the `Audio/Source/impact_profiles.json` provenance inventory. Sources are mono, little-endian signed 16-bit PCM at 48 kHz. The [generator](../tools/generate_boing_audio_profiles.py) combines damped sinusoids and a separately seeded one-pole low-pass noise burst. Each impact scales the base pitch and decay constants. An attack of 3.5 ms, a 25 ms fade to a zero endpoint, and envelope-weighted DC correction avoid discontinuities. Per-profile and per-impact peak targets cap the loudest sample at about 50% of full scale. The inventory records duration, frequencies, cutoff, peak, RMS, mean, size and SHA-256 for each source.

Run [the profile importer](../tools/import_boing_audio_profiles.py) using the installed Unreal Editor's Python Script commandlet. For example, from the project root with `$unrealEditorCmd` set to the installed `UnrealEditor-Cmd.exe`:

```powershell
$project = (Resolve-Path -LiteralPath 'Demo_Amiga_Boing.uproject').Path.Replace('\', '/')
$script = (Resolve-Path -LiteralPath 'tools/import_boing_audio_profiles.py').Path.Replace('\', '/')
& $unrealEditorCmd $project -run=pythonscript "-script=$script" -unattended -NullRHI -NoSound -NoSourceControl
```

The importer verifies all source hashes before authoring `/Game/Boing/Audio/SW_Boing{Retro,Soft,Metallic,Bells}{Floor,Wall,Ceiling,Pair,Front}`. It checks the saved asset type, channel count and duration, sets PCM compression and records the UAsset checksums under `Saved/AudioProfileAuthoring/import.json`. The development commandlet reported all twenty saves and a successful Python result. Its overall process returned 1 because the configured GameFeatures plugin logged a missing `GameFeatureData` rule at startup. Device playback, selection and timing require the live and loopback checks.

## Check the recorded output

The [profile evidence tool](../tools/boing_alpha6_audio.py) records the floating PIE window with the existing WASAPI loopback recorder. It joins submitted voices to solver impact IDs, derives the expected sound from the participant overrides and checks the first 65 ms of the source at the actual submitted pitch. The correlation search uses a 30–150 ms window from voice submission, with a minimum correlation of 0.90. Its timing includes the device and recording clock. Silent still requires actual solver contacts, a quiet capture and zero voice submissions.

Run `python -m tools.boing_alpha6_audio <run-directory>/alpha6-audio` to check retained trace attribution, WAV parameters, evidence checksums and correlation result metadata without opening Unreal. The override fixture uses different ball materials and two distinct inherited or explicit Audio profiles. The first two balls collide with different profiles, and their lower stable ID supplies the pair sound.
