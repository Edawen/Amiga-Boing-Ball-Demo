# Optimization results

The release candidate reduces the Windows audio callback buffer to 512 frames. In focused, matched captures the median submission-to-loopback time fell from 98.38 ms to 58.82 ms. See [audio latency](AUDIO_LATENCY.md) for the range, sample-selection rules, clock interpretation and excluded runs.

The 4K baseline indicated a GPU bottleneck. Lumen gathering and reflections, virtual shadow maps and temporal upscaling were evaluated using matched frame timing and pass measurements. The existing Ultra renderer remains the default. The lower quality profiles remain available as explicit user selections.

## Matched default performance

The table uses medians across three independent 300-frame trials per condition. For each trial, frame percentiles are computed from its native CSV samples. The 1080p floating editor preview still approached 120 FPS with the explicit cap set to zero. The 4K tests ran with the same resolution, internal scale, pose and exposure across both builds.

| Viewport and cap | FPS, accepted → candidate | Frame median ms | Frame P95 ms | Frame P99 ms | GPU median ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1080p, 120 | 119.88 → 119.68 | 8.3335 → 8.3336 | 8.3379 → 8.3368 | 8.4241 → 8.5987 | 3.677 → 3.608 |
| 1080p, 0 | 119.41 → 119.93 | 8.3334 → 8.3335 | 8.3366 → 8.3364 | 8.3584 → 8.3587 | 3.672 → 3.629 |
| 4K, 120 | 93.90 → 94.29 | 10.6856 → 10.5855 | 11.2627 → 11.1942 | 11.4905 → 11.4368 | 9.756 → 9.751 |
| 4K, 0 | 94.64 → 94.42 | 10.5871 → 10.6176 | 11.1408 → 11.1422 | 11.3250 → 11.4148 | 9.720 → 9.755 |

At 4K with no explicit cap, the frame median increased by 0.031 ms (+0.29%), GPU median by 0.036 ms (+0.37%) and P99 by 0.090 ms (+0.79%). FPS decreased by 0.22 (−0.24%). The trial-to-trial frame median spread in the accepted condition was approximately 0.12 ms. The frame measurements show ordinary variation with the accepted Ultra render workload.

### Moving and high-cap checks

The supplementary control used the release runtime with a 1,024-frame command-line audio override, retaining the same renderer and solver. The moving tests started spinning playback at about 0.5 simulated seconds. Each series used three 300-frame trials. The release configuration was measured twice, including after a fresh editor launch.

| Viewport | 1,024-frame FPS / P99 ms | 512-frame initial FPS / P99 ms | 512-frame fresh FPS / P99 ms |
| --- | ---: | ---: | ---: |
| 1080p moving | 119.54 / 9.258 | 115.77 / 10.014 | 117.04 / 9.941 |
| 4K moving | 93.55 / 11.503 | 93.95 / 11.385 | 91.50 / 11.721 |

At 1080p, the fresh frame median returned to 8.334 ms. The fresh P99 remained 0.683 ms higher (+7.38%), with 2.51 fewer FPS (−2.10%). At 4K, the two 512-frame runs straddled the 1,024-frame reference FPS and tail measurements. The motion results establish the observed spread and the 1080p tail difference. They do not isolate mixer scheduling as its cause.

With a nonbinding explicit 1,000 FPS cap at 1080p, the stationary reference reached 138.29 FPS (7.153 ms frame median) and the candidate reached 142.68 FPS (6.885 ms). GPU time was approximately 3.68 ms in both. This check bypasses the roughly 120 FPS preview ceiling of the zero-cap condition and shows headroom outside the GPU.

The solver remains the qualified analytical implementation. The added runtime trace scopes make it possible to distinguish playback and collision collection, pose presentation, diagnostic updates, event selection and audio submission. The standalone equivalence run matched all 72,000 fixed-step states and 897 event records against the accepted v0.6.0 implementation. See [performance architecture](PERFORMANCE_ARCHITECTURE.md) and [profiling methods](PROFILING_METHODS.md).

## What executes on the game thread

The candidate mixed gameplay and AV trace reported the following inclusive durations. It includes Insights and logging overhead. Use the repeated CSV trials for frame throughput.

| Scope | Samples | Median µs | P95 µs |
| --- | ---: | ---: | ---: |
| World tick | 3,209 | 49.1 | 71.5 |
| Playback and collision collection | 3,209 | 3.4 | 5.0 |
| Pose presentation and bounds verification | 3,211 | 44.7 | 62.4 |
| Simulation log sample | 2 | 12.4 | 13.1 |
| Audio event selection | 42 | 0.4 | 0.8 |
| Audio submission game-thread call | 39 | 177.4 | 252.1 |
| WASAPI output buffer submission, PIE audio device | 2,704 | 0.6 | 1.7 |
| Mixer command queue, PIE mixer render thread | 2,706 | 7.7 | 22.9 |

The standalone observer benchmark measured median totals of 4.5495 ms without observation and 4.8916 ms with observation for 72,000 steps over nine runs per condition. Collection added 0.3421 ms per run, or 4.75 ns per step. The live game-thread playback scope includes its clock management and tracing. The platform submission and mixer command timers cover specific stages. The available CSV and trace data do not quantify all mixer DSP work.

Simulation and audio event selection do not consume enough frame time to justify reworking their algorithms. The project creates SoundWave objects before playback and keeps strong references to all three while its world is active. The live asset and voice sample observed the three original waves resident and voices returning to zero between impacts.

## Existing quality presets

Three native 4K trials per preset used the fixed pose, 100% scale and no explicit cap. The preset switches affect Lumen final gather and reflection quality. VSM, TSR, exposure and the floor material retain their accepted settings for all four presets.

| Preset | Gather / reflection quality | FPS | Median frame ms | P95 ms | P99 ms | Median GPU ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Low | 0.50 / 0.50 | 113.66 | 8.7791 | 9.4491 | 9.8352 | 7.7242 |
| Medium | 1.00 / 0.75 | 112.80 | 8.8158 | 9.5185 | 9.8584 | 7.7008 |
| High | 2.00 / 1.00 | 94.66 | 10.5746 | 11.1650 | 11.4460 | 9.6801 |
| Ultra | 4.00 / 2.00 | 94.66 | 10.5772 | 11.1231 | 11.4551 | 9.7283 |

Low saved 2.004 ms of median GPU time (20.6%) compared with Ultra in this scene. High and Ultra clustered tightly, as did Low and Medium. These measurements describe the tested scene and GPU. The release keeps Ultra as the authored default and preserves the lower-quality choices.

The fixed 4K scene comparison used the accepted renderer at 1,024 audio frames and the release configuration at 512. The captures share the pose, camera, resolution and exposure. The Ultra mean absolute RGB difference was 0.273 of 255 code values. P95 and P99 absolute differences were 1 and 2 codes, and approximately 0.00065% of pixels exceeded eight codes. The two Ultra views appeared alike in the visual review. Low moved the mean absolute difference from the candidate Ultra image to 0.387 codes and was also visually close in this fixed pose. The evidence includes the original viewport crops and a comparison sheet. These single captures characterize static appearance.

## Renderer isolation trials

Each temporary diagnostic used the 4K fixed pose and three 300-frame captures. The reference recorded 9.6210 ms median GPU time. The in-project floor material remained enabled throughout these engine-pass diagnostics.

| Diagnostic change | Median GPU ms | Change from 4K control | Disposition |
| --- | ---: | ---: | --- |
| Disable Lumen diffuse indirect | 7.4275 | −2.1935 ms (−22.80%) | Rejected for the default because it removes the accepted indirect lighting. |
| Disable Lumen reflections | 9.2789 | −0.3421 ms (−3.56%) | Rejected for the default because it reduces scene reflection work and changes the lighting path. |
| Halve local VSM rays from 8 to 4 | 9.6146 | −0.0064 ms (−0.07%) | Rejected because the observed saving is below trial variability. |
| Reduce TSR history scale from 200% to 100% | 9.0391 | −0.5819 ms (−6.05%) | Rejected for the default. The fixed-pose screen establishes cost, while temporal equivalence needs motion-specific qualification. |

The GPU breakdown places Lumen and TSR ahead of the screened local-shadow sampling change. The Lumen reflection switch measures the engine pass. The reflected-ray sphere approximation remains part of the floor’s base-pass shader, and its individual GPU cost is unavailable from these aggregate pass timers.

## Interface cost

The fixed 4K Ultra scene used three 300-frame trials per interface state. The Slate draw metric includes the editor session’s window work.

| Interface state | Median frame ms | P95 ms | P99 ms | Median Slate draw ms |
| --- | ---: | ---: | ---: | ---: |
| Controls hidden, diagnostics off | 10.5141 | 11.1100 | 11.2623 | 0.1761 |
| Controls visible | 10.5240 | 11.1222 | 11.3155 | 0.2167 |
| Diagnostics visible, controls hidden | 10.4870 | 11.0091 | 11.2188 | 0.1887 |
| Audio section visible | 10.5125 | 11.1195 | 11.3545 | 0.2204 |

Showing the panel added about 0.041 ms of median Slate draw work, or 23.1% of the hidden Slate draw measurement. The median overall difference was 0.010 ms (+0.09%). Retaining the accepted panel avoided changes for a cost below the observed frame-time variability.

## Audio enablement cost

Three alternating 1,200-frame moving trials per state started at exactly 0.5 simulated seconds at 1080p. Both conditions kept the mixer and analytical collision collection active. Mute consumed the events without submitting voices. The floating preview ran near 120 FPS in both conditions.

| State | FPS | Median frame ms | P95 ms | P99 ms | Median game thread ms | Median GPU ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Audio enabled | 119.32 | 8.3335 | 8.5992 | 9.3044 | 7.7393 | 3.8209 |
| Muted | 119.41 | 8.3335 | 8.6231 | 9.1319 | 7.7041 | 3.8203 |

The enabled game-thread median was 0.035 ms higher (+0.46%) with the same total frame median. These per-frame counters include scheduling. The named Insights scopes above isolate the cost of event selection and Unreal voice submission.

The v0.4.0 L03 and L04 waivers and original measured deficiencies remain in the [v0.4.0 acceptance checklist](V040_ACCEPTANCE_CHECKLIST.md). This release retains the accepted shadow and temporal settings.
