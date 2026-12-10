# Known issues - Amiga Boing

- The Visual and Performance profiles need a Windows desktop for native floating PIE. The audible evidence also requires WASAPI loopback and FFmpeg. A missing prerequisite appears in the qualification report and prevents a fully qualified Release run.
- The published performance margins apply to the matching hardware and Unreal build. The v0.7.0 1080p moving P99 limitation remains part of the accepted baseline. See [performance regression testing](PERFORMANCE_REGRESSION_TESTING.md).

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

- **L03 — WAIVED.** Repeat-to-repeat moving floor variation increased by 0.02708 luma codes airborne and 0.03228 near contact. Both profiles showed continuous motion in the inspected bounce.
- **L04 — WAIVED.** At 4K, adjacent fixed-pose floor-shadow variation dropped by 0.00505 codes while pixel-wise temporal standard deviation rose by 0.00158 codes. Those changes were below ordinary visibility in the reviewed samples, and the moving residual increased.
- The release authority accepted the measured L03 and L04 deficiencies on 2026-12-08. v0.7.0 retains these waivers and the original visual evidence.
- The floor uses a local reflected-ray sphere approximation. Its visible area is limited by the room aperture at some heights. Full-scene reflection and secondary occlusion remain outside this pass.
- The static Path Tracer reference reached 1,024 samples per pixel at 1080p with denoising disabled. Some residual grain remains.
- The workstation’s MSVC version is newer than the one preferred by Unreal Build Tool. The candidate Development Editor target compiled and linked, and the standalone GCC suites passed.
- Collision submissions occur on the gameplay update that consumes the analytical event. On the test workstation, v0.7.0 speaker-loopback offsets were 50.15–64.15 ms in the focused comparison. Audio device buffering and clock alignment affect the measurement. See [audio latency](AUDIO_LATENCY.md).
