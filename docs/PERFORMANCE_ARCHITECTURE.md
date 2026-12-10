# Performance architecture

The analytical solver and its fixed-step playback driver still run independently of Unreal. The gameplay world advances the driver once per rendered update. It presents the latest pose to the mesh, updates the reflected-ray sphere approximation and submits each eligible analytical impact once. Benchmarking work stays outside that runtime path.

The renderer retains the authored Ultra defaults from v0.4.0. DX12, hardware Lumen, virtual shadow maps, temporal super resolution and the material floor reflection can each contribute to frame time. Unreal’s GPU timeline contains nested and overlapping scopes. Use the GPU frame timer for throughput and compare pass timings individually.

The Windows audio engine uses a 512-frame callback request at 48 kHz. The callback interval is approximately 10.67 ms. Windows and the playback device can add further buffering. This setting changes how often Unreal mixes audio. Impact timing, source location, pitch, gains, limits and source assets use their accepted behavior. See [audio latency](AUDIO_LATENCY.md).

## Trace scopes

Enable the Unreal Insights CPU trace channel to observe the following scopes. These scopes use Unreal’s CPU trace macros and leave the standalone solver headers free of Unreal dependencies.

| Scope | Work included |
| --- | --- |
| `BoingWorldTick` | World subsystem tick, including the child scopes below |
| `BoingPlaybackAdvance` | Playback scheduling, fixed steps and analytical collision collection |
| `BoingApplyPose` | Mesh transform, material parameters and presentation checks |
| `BoingDiagnosticsUpdate` | Formatting the four-Hz diagnostic readout when visible |
| `BoingReportSample` | Writing the lifecycle or simulation sample to the log |
| `BoingAudioImpactBatch` | Event presentation for a nonempty batch |
| `BoingAudioSelect` | Event selection, eligibility and coalescing |
| `BoingAudioPlay` | Gain calculation, voice cleanup and voice creation |
| `BoingAudioSubmit` | Call into Unreal to spawn a spatial or 2D voice |

Compare inclusive times for the cost of an operation. A parent scope includes the work of its children. The axis and energy regressions still exercise the same production simulation and playback functions.
