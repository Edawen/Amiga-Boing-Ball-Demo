# Audio profiles

An Audio preset combines overall levels and switches with a per-contact sound palette and acoustic response. It can be loaded on its own or selected as the Audio component of a demonstration. Factory profiles are protected. Duplicate a factory to make a named editable version. Independent demonstrations embed the resolved audio values. See [audio overrides](AUDIO_OVERRIDE_POLICY.md) for per-ball inheritance.

| Factory profile | Character |
| --- | --- |
| Original | The qualified synthesized impact recordings. Optional front and sphere-pair contacts reuse the wall timbre. The default limits playback to six voices and uses fixed pitch. |
| Classic Retro | Five compact, electronic timbres with modest deterministic pitch variation. |
| Soft | Five quieter, rounded transient timbres, played at a fixed 0.9 pitch ratio. |
| Metallic | Five damped resonant timbres with modest deterministic pitch variation. |
| Bells | Five concise tonal timbres with up to 0.11 pitch-ratio variation. |
| Silent | Every sound channel is silent. The simulation and collision counters continue. |

Each floor, wall, ceiling, pair or front channel independently selects Original, Retro, Soft, Metallic, Bells or Silent. The application maps this selection to a cooked asset. It accepts portable bank identifiers rather than paths to arbitrary files. The default front switch is off. Preview plays the chosen channel through the current volume, spatial and mute controls, even when gameplay front sounds are disabled. Muted profiles and silent banks yield a silent preview.

| Control | Meaning and supported values |
| --- | --- |
| Master and impact gain | Linear values from 0 to 1. The default values are 0.8 and 0.75. |
| Pitch ratio | 0.5 to 2.0. Variation is 0 to 0.5 as an additive ratio. The entire resulting pitch interval must lie in 0.5 to 2.0. |
| Spatial and distance | Spatial mode places the sound at the observed point of contact. The linear distance curve has an inner radius of 0 to 50,000 cm and a falloff of 1 to 50,000 cm. Original uses 1,350 cm and 2,600 cm. A centered voice plays when spatial audio is disabled. |
| Minimum audible incoming speed | 0 to 20,000 cm/s. Original uses 25 cm/s. |
| Full-gain incoming speed | At least the greater of the threshold or 1 cm/s, up to 50,000 cm/s. Original uses 1,300 cm/s. |
| Maximum voices | An integer from 1 to 12 across the scene. Original uses six. |

Between the audible threshold and the full-gain speed, gain scales by the square root of measured incoming speed divided by full-gain speed. It saturates at the configured master and impact gain product. Pitch is reproducible for a committed event because its variation is derived from the collision sequence number. Each preview uses the base pitch. Set selection prepares the necessary cooked waves outside collision processing. Audio resources are bounded by the authored sound inventory and live world lifetime.

The Windows output callback remains 512 frames. The software mixer still owns sound playback, and device latency is separate from the solver's event time. See [sound synthesis](SOUND_SYNTHESIS.md) and [audio latency](AUDIO_LATENCY.md).
