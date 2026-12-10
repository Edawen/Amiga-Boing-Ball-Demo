# Known issues - Amiga Boing v0.4.0

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

- **L03 — WAIVED.** Repeat-to-repeat moving floor variation increased by 0.02708 luma codes airborne and 0.03228 near contact. Both profiles showed continuous motion in the inspected bounce.
- **L04 — WAIVED.** At 4K, adjacent fixed-pose floor-shadow variation dropped by 0.00505 codes while pixel-wise temporal standard deviation rose by 0.00158 codes. Those changes were below ordinary visibility in the reviewed samples, and the moving residual increased.
- The release authority accepted the measured L03 and L04 deficiencies on 2026-12-08. Further moving-shadow and temporal-noise optimization is optional for v0.7.0.
- The floor uses a local reflected-ray sphere approximation. Its visible area is limited by the room aperture at some heights. Full-scene reflection and secondary occlusion remain outside this pass.
- The static Path Tracer reference reached 1,024 samples per pixel at 1080p with denoising disabled. Some residual grain remains.
- The workstation reports a preferred-toolchain warning. Unreal Build Tool validated the up-to-date target, and fresh standalone native compilations passed. Package extraction verifies files and metadata. The independent review recorded archive, test and screenshot verification.
