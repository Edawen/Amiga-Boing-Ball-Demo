# Known issues - Amiga Boing

## Stable v1.1.0 scope

- The Windows executable and installer are unsigned. Compiled identity prevents ordinary configuration-based changes to the displayed fields. A modified or rebuilt executable can show different values, and the identity is not cryptographic publisher authentication.
- The clean Windows guest had no audio endpoint. The owner deferred clean-machine listening. The earlier slow application close and the subsequent successful no-endpoint launch and shutdown are separate developer observations.
- The guest OS shutdown request timed out before clean process exit could be verified. This result is separate from normal application shutdown. Exact interruption during atomic benchmark publication remains untested.
- RC.2 extended resource growth passed the established gate. The source of the growth remains unknown. See the [maintenance investigation](MAINTENANCE_POLICY.md#resource-investigation).

## v1.1.0-rc.2 qualification

- The earlier no-endpoint close exceeded the 20-second probe. A controlled comparison reproduced that timing on frozen RC.1, which exited 0 after 20.038 seconds. RC.2 closed in 1.549 seconds with exit code 0. The final corrected Shipping build also launched and exited successfully in the standard-user clean guest without an audio endpoint. The original failure and both follow-ups remain in the qualification evidence.
- Fixed-1080p P99 measured 9.8386 ms against the unchanged 10.8663 ms failure limit. The existing P95 and P99 warnings remain in the performance report.
- The first standalone stability attempt failed on 0.006665 seconds of dropped simulation time. Editor-only Python ran on frame zero. The isolated startup diagnostic and production retry use the established screensaver Python exclusion. See the [RC.2 checklist](V110_RC2_ACCEPTANCE_CHECKLIST.md).

- The four-hour screensaver passed on the reserved desktop after earlier input-session dismissals. Its settled private commit rose 281.7 MiB and dedicated GPU memory rose 7.4 MiB. The established gate passed. The allocation source remains unmeasured. Earlier dismissal evidence is retained.
- Clean-machine audio remains BLOCKED because the available guest did not expose an endpoint. The release owner confirmed ordinary use with multiple sounds and deferred verification in a clean system with an endpoint to maintenance if no defect is discovered. No-endpoint launch and shutdown are a separate qualification item.
- Windows executable and Setup signing remain outside this release. Qualify the actual unsigned deliverables and disclose the signature status before distribution.
- Forced termination can bypass the unsaved-edits prompt. The [RC.2 checklist](V110_RC2_ACCEPTANCE_CHECKLIST.md) tracks isolated recovery evidence.


- Alpha.7 PNG capture uses the native SDR viewport. HDR capture and custom-size screenshots are outside this release path.
- Display presets retain requested monitor and mode values when the local machine applies a safe fallback. PIE keeps its editor-owned physical window.
- Integrated benchmarks report unavailable engine timings explicitly and abort a trial on viewport resize. Compare runs with matched window, graphics, audio, and interface state.

- Alpha.1 protects unsaved edits through ordinary Windows close requests. Forced process termination, application crashes and shutdown paths that bypass the viewport callback can close the game without a prompt.
- If a preset import matches one local record by ID and another by name, Import as New is the available merge choice. This avoids redirecting an existing record's dependents to an ambiguous target.

- The Visual and Performance profiles need a Windows desktop for native floating PIE. The audible evidence also requires WASAPI loopback and FFmpeg. A missing prerequisite appears in the qualification report and prevents a fully qualified Release run.
- The published performance margins apply to the matching hardware and Unreal build. The v0.7.0 1080p moving P99 limitation remains part of the accepted baseline. See [performance regression testing](PERFORMANCE_REGRESSION_TESTING.md).
- Both v0.9.0 Release runs passed the performance gate and logged a warning for fixed 1080p P99. The observed 9.288 ms and 9.505 ms were 11.1% and 13.7% above the 8.359 ms reference. See [test results](TEST_RESULTS.md).
- The v1.0.0 production run passed the performance gate with the same fixed 1080p P99 warning. The measured 9.877 ms was 18.2% over the reference. Fixed 4K measured 10.647 ms median and 11.539 ms P99. See [production results](TEST_RESULTS.md#v100-production-review).

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

- **L03 — WAIVED.** Repeat-to-repeat moving floor variation increased by 0.02708 luma codes airborne and 0.03228 near contact. Both profiles showed continuous motion in the inspected bounce.
- **L04 — WAIVED.** At 4K, adjacent fixed-pose floor-shadow variation dropped by 0.00505 codes while pixel-wise temporal standard deviation rose by 0.00158 codes. Those changes were below ordinary visibility in the reviewed samples, and the moving residual increased.
- The release authority accepted the measured L03 and L04 deficiencies on 2026-12-08. The current release retains these waivers and the original visual evidence.
- The floor uses a local reflected-ray sphere approximation. Its visible area is limited by the room aperture at some heights. Full-scene reflection and secondary occlusion remain outside this pass.
- The static Path Tracer reference reached 1,024 samples per pixel at 1080p with denoising disabled. Some residual grain remains.
- The workstation’s MSVC version is newer than the one preferred by Unreal Build Tool. The candidate Development Editor target compiled and linked, and the standalone GCC suites passed.
- Collision submissions occur on the gameplay update that consumes the analytical event. On the test workstation, v0.7.0 speaker-loopback offsets were 50.15–64.15 ms in the focused comparison. Audio device buffering and clock alignment affect the measurement. See [audio latency](AUDIO_LATENCY.md).

The alpha.2 custom materials use scene reflections. Only the exact authored checkerboard uses the analytical ball projection on the floor. Earlier clean-Windows and public licensing decisions remain separate.

The alpha.2 default-scene performance run retained warnings for fixed 1080p frame-time P95 and P99. Visual and functional gates passed. Polished-metal Lumen reflection quality and cost depend on hardware and capture conditions. The reflection benchmark still describes the original default scene. The Development cook requires the established portable-source transformation to disable development-only editor automation.

Alpha.3 models frictionless spherical contacts with fixed spin, a deterministic simultaneous-contact solve and explicit numerical limits. The analytical floor projection remains scoped to the original sphere. Multi-ball scenes use scene reflections.

## Alpha.4

- Custom surfaces use Unreal Lumen scene reflections. Reflected detail varies with roughness, the room aperture, view angle and hardware capabilities. The custom floor strength controls the additional clear coat. Ordinary material sheen remains after that coat is disabled.
- Room edits keep the accepted backdrop look. The background remains a fixed appearance in this milestone.
- The 64-ball implementation cap is inherited from alpha.3. Its archived native test recorded a 34.614 ms maximum step duration. The extended live custom-room qualification covers a four-ball configuration.
- The first alpha.4 Release performance run crossed the fixed-1080p P99 gate at 10.8877 ms. The unchanged retry gate passed at 10.8242 ms. The fixed and moving 1080p timing warnings remain. Raw timings and the failed comparison are retained. See [test results](TEST_RESULTS.md).

## Alpha.5

- The custom floor reflection switch toggles the additional clear-coat lobe. Ordinary PBR response can remain visible. Modern Original retains the analytical floor projection.
- Cutaways can change shadow occlusion and reflected detail. Their mathematical boundaries stay active.
- Perspective uses the engine-managed near plane. Orthographic views apply the profile's near distance.
- Classic Amiga is a retro-inspired interpretation with the Classic Retro synthesized audio profile. Alpha.5 used the Original profile. The initial alpha.5 captures lost the requested matte. The corrective builds apply the crop through the authored Cine Camera.
- Before correction, alpha.5 fixed-1080p P99 reached 11.0056 ms and failed its gate. Profiling isolated the benchmark's per-frame CSV discovery in a dense historical capture directory. The corrected capture runs discovery after the sample. Both historical reports are retained. The same threshold applies.

## Alpha.6

- Recorded trajectory cadence follows simulation time and the viewport sample cadence. Slow rendered frames or faster playback can reduce the number of observed points. The copied forecast shortens for large interacting sets to stay within its fixed computational budget.
- Collision contacts are analytical and displayed with bounded history. Angular motion is independent of tangential collision impulse. Rotational energy uses a homogeneous solid-sphere assumption.
- A named ball override can suppress one pair contact sound. The application does not play a fallback sound from the other participant. Audio previews respect global mute and voice limits.

## Beta.1 platform scope

Application screensaver idle detection is local to the game viewport. Native Windows screensaver launching, configuration and hosted preview are deferred. Windows remains responsible for workstation locking. See [Windows integration](SCREENSAVER_WINDOWS_INTEGRATION.md).

The Screensaver section can retain the last Start feedback after ordinary gameplay is restored. The panel and cursor show the current mode. Track this wording alongside the beta.2 navigation review.
