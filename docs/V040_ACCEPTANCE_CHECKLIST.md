# v0.4.0 acceptance checklist

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

PASS means supported by observed evidence. WAIVED means a requirement was not satisfied and the release authority explicitly accepted the measured deficiency. FAIL means an executed check failed. BLOCKED means an identified dependency prevents the check. NOT TESTED means verification is pending.

Final tally **116 PASS, 2 WAIVED, 0 FAIL, 0 BLOCKED, 0 NOT TESTED**.

The release authority independently accepted v0.4.0 on 2026-12-08 and explicitly waived L03 and L04. The waivers record the release decision. The original failed measurements and supporting evidence retain their original results.

The user independently accepted v0.3.0 and authorized v0.4.0. The accepted rendering, animation and pawn-free runtime are the baseline.

| ID | Requirement | Status | Evidence or remaining work |
| --- | --- | --- | --- |
| A01 | Record independent v0.3.0 acceptance and v0.4.0 authorization | PASS | User confirmed independent acceptance and authorized this release. |
| A02 | Preserve v0.1.0, v0.2.0 and v0.3.0 archives byte-for-byte | PASS | All three SHA-256 digests match the accepted release records before work. |
| A03 | Read global, shared Unreal and project instructions | PASS | Read the global, parent Unreal and project instructions from disk. |
| A04 | Read HANDOFF, TODO and applicable architecture | PASS | Read HANDOFF, TODO, architecture, physics design, lighting and visual comparison. |
| A05 | Create and maintain checklist before implementation | PASS | Created this checklist ahead of implementation. |
| A06 | Reread checklist and instructions after compaction | PASS | Checklist and instructions were reviewed for the active work and release. The post-compaction reread condition was not triggered. |
| A07 | Use narrowly scoped permission escalation | PASS | Approved escalation used for required workspace and shared instruction reads. |
| B01 | Record renderer and RHI state | PASS | Saved/v040/baseline-renderer.json records the unchanged DX12, SM6 and UE 5.8.4 baseline. |
| B02 | Record Lumen GI and reflection settings | PASS | Recorded Lumen GI and reflections, hardware tracing, temporal accumulation, screen traces and volume overrides. |
| B03 | Record shadow settings | PASS | Recorded VSM enablement, eight local rays, four samples per ray and authored key/fill shadow flags. |
| B04 | Record anti-aliasing and temporal accumulation | PASS | Recorded TSR, 200 percent TSR history resolution and shadow/GI/reflection scalability levels. |
| B05 | Record exposure and tone mapping | PASS | Recorded auto exposure, film curve values and post-process override flags. |
| B06 | Record material parameters | PASS | Read actual scalar parameters for the floor, back wall and checkerboard materials from PIE. |
| B07 | Record camera position, rotation and focal length | PASS | Recorded live camera at approximately (0, -2316.247, 756.812) cm, pitch -6 degrees, yaw 90 degrees, 18 mm focal length and 16:9 filmback. |
| B08 | Record active GPU and rendering capabilities | PASS | RTX 4090, 24,564 MiB reported VRAM, driver 610.88, DX12 SM6 and ray tracing tier 1.1 observed. |
| B09 | Capture baseline at 1920 x 1080 | PASS | Four direct fixed-pose gameplay baselines recorded at exact 1920 x 1080. |
| B10 | Capture baseline at 3840 x 2160 | PASS | Four direct fixed-pose baseline PNGs recorded at exact 3840 x 2160. |
| B11 | Measure preliminary baseline rendering performance | PASS | Captured 300-frame Unreal CSV profiles at both measured viewport resolutions with 100 percent internal scale. |
| B12 | Provide repeatable comparison pose without changing normal gameplay | PASS | Paused the PIE copy and applied (110, -140, 285) cm / (19, 31, 17) degrees. Direct PIE captures verified that pose. No saved-level or normal gameplay override is involved. |
| C01 | Investigate camera position | PASS | Calculated fitted standing camera poses and compared frustum clearance and opening width. |
| C02 | Investigate focal length and FOV | PASS | Evaluated focal lengths of 18, 15, 12 and 10 mm against the same limits. |
| C03 | Investigate filmback and aspect ratio | PASS | Compared composition in the native 16:9 filmback. Width is constrained by the square motion envelope and required vertical fit. |
| C04 | Improve camera framing and screen utilization | PASS | Implemented centered geometry and a visible neutral surround. Live v0.4.0 images match the new composition study. |
| C05 | Investigate room opening and background treatment | PASS | Compared different opening projections and added a matte, non-colliding surround behind the room. |
| C06 | Keep the complete ball visible throughout its movement envelope | PASS | Live camera probe verified positive full-sphere clearances of 390.781 cm horizontal and 2.000 cm vertical. |
| C07 | Preserve fixed-camera demonstration | PASS | BoingCamera remains the fixed PlayerController view; the simulation still computes the retreat once. |
| C08 | Verify analytically and with actual gameplay screenshots | PASS | Frustum probe and distinct live 1080p and 4K gameplay images passed inspection. |
| C09 | Document composition and movement-envelope tradeoffs | PASS | CAMERA_COMPOSITION.md documents the 53.9 to 59.7 percent opening-width change and full-envelope constraint. |
| C10 | Preserve room dimensions and physics boundaries | PASS | The saved surfaces and physics boundaries did not move; the room geometry and native solver remain accepted. |
| L01 | Improve soft-shadow visibility | PASS | The key-shadow deficit in matched 4K captures increased from 8.64 to 10.78 luma codes. The broad floor mean remained near 213. Native images show an easier-to-read soft edge. |
| L02 | Improve shadow contact definition | PASS | The authored 430 × 350 cm key and 28 cm world-space contact reach produce visible contact and continuous separation from the floor through the measured bounce. |
| L03 | Improve moving shadow stability | WAIVED | Original test result FAIL. The shadow follows the ball continuously, but repeat-to-repeat residual increased by 0.02708 codes airborne and 0.03228 near contact. The increase was below ordinary visibility. The release authority accepted this measured deficiency on 2026-12-08. |
| L04 | Reduce temporal noise | WAIVED | Original test result FAIL. Adjacent fixed-pose floor-shadow change improved by 0.00505 codes at 4K, while temporal standard deviation rose by 0.00158 codes and the moving residual rose. The release authority accepted these mixed results on 2026-12-08. |
| L05 | Improve indirect illumination | PASS | Controlled diffuse Lumen on/off comparisons reduced the sampled side/back indirect-lift gap from 10.69 to 9.24 codes and the mirrored wall gap from 1.81 to 0.91. Color bleed remained below ordinary visibility. This is a display-output measurement. |
| L06 | Improve room illumination uniformity | PASS | The corrected 4K real-time side/back gap decreased from 1.98 to 1.70 luma codes with diffuse Lumen enabled. |
| L07 | Improve sphere shading | PASS | Actual gameplay shows a readable sphere silhouette and radial shading. The checkerboard material asset remains identical. |
| L08 | Evaluate Lumen settings and virtual shadow maps | PASS | Measured and captured software or hardware Lumen, VSM and hardware ray-traced shadow profiles. |
| L09 | Evaluate light source dimensions, placement and temporal accumulation | PASS | Compared 32 consecutive fixed frames per 1080p profile, two 120-frame 4K moving replays per primary profile, and the additional 48-frame AA, shadow and contact trials. |
| L10 | Preserve neutral room illumination and saturated red | PASS | The final images preserve the neutral room and visibly distinct red checkerboard cells. |
| L11 | Avoid clipped highlights, crushed shadows and washed colors | PASS | Fixed EV100 6.25 reduced the overbright EV100 5 trial. Final inspected gameplay retained walls, shadow detail and red cells. |
| F01 | Introduce subtle plausible floor reflection | PASS | Floor-only rough reflected-ray approximation is visible as a small signal in paired low poses. |
| F02 | Keep floor predominantly white with readable grid | PASS | Live captures show a primarily white floor and the continuous measurement grid. |
| F03 | Keep reflections subordinate to the ball | PASS | The reflected contribution stays faint relative to the ball and floor grid. |
| F04 | Verify reflections follow the animated ball | PASS | Paired floor red excess followed the ball to each side by 0.318 and 0.506 code values. Distinct unpaused input samples tracked the actual mesh. |
| F05 | Preserve 60.96 cm grid spacing | PASS | The floor instance inherits the byte-identical world-space parent grid at 60.96 cm spacing. |
| F06 | Make floor roughness and specular configurable | PASS | MI_BoingFloor retains editable Roughness 0.24 and Specular 0.40 parameter values. |
| F07 | Avoid mirror-like shipping floor | PASS | Only a rough reflected patch is visible near the floor. Grid contrast and predominantly white finish remain. |
| F08 | Preserve checkerboard geometry and pattern | PASS | The sphere asset and checkerboard material match the accepted v0.3.0 ZIP byte-for-byte. |
| E01 | Evaluate software Lumen | PASS | Captured software Lumen under the common comparison camera, pose, output and EV100. |
| E02 | Evaluate hardware Lumen where supported | PASS | Captured hardware Lumen under the same comparison conditions on the supported RTX 4090. |
| E03 | Evaluate Lumen reflections | PASS | Captured hardware Lumen reflections and a screen-space reflection alternative. |
| E04 | Evaluate virtual shadow maps | PASS | VSM direct-shadow trial used the same hardware Lumen, geometry, pose and image dimensions. |
| E05 | Evaluate hardware ray-traced shadows where supported | PASS | Captured a supported hardware ray-traced shadow trial, with console state confirmed. |
| E06 | Evaluate Temporal Super Resolution | PASS | TSR was active in the original and captured throughout the matched renderer trials. |
| E07 | Evaluate temporal anti-aliasing | PASS | Captured and profiled temporal AA as a separate trial. |
| E08 | Evaluate Path Tracer as static reference where supported | PASS | Captured the frozen 1080p view after both 512 and 1,024 samples per pixel finished with denoising disabled. Regional means changed by less than 0.03 codes between caps. Timings remain separate. |
| E09 | Enable only supported rendering features | PASS | Confirmed DX12, SM6, and DXR tier 1.1; final renderer uses established supported modes. |
| E10 | Hold scene pose, camera, exposure, resolution and settling constant | PASS | Measured 4K comparisons at a common camera and deterministic poses, EV100 6.25, 100% primary and secondary scales, and matched engine-frame settling. Replays vary the sampling phase by seven settling frames. |
| E11 | Choose real-time mode using measured quality and performance | PASS | The stronger area key improves shadow contrast. Hardware Lumen, eight local VSM rays and TSR preserve moving checker detail at 92.84 FPS in live 4K gameplay. |
| Q01 | Capture comparable baseline and candidate images | PASS | Verified matched camera and pose at 1080p and 4K and compared separate final compositions. |
| Q02 | Measure floor shadow temporal variation | PASS | Measured the stated floor-shadow rectangle in both resolution sequences. |
| Q03 | Measure back-wall temporal variation | PASS | Measured the stated back-wall rectangle in both resolution sequences. |
| Q04 | Measure side-wall temporal variation | PASS | Measured the stated side-wall rectangle in both resolution sequences. |
| Q05 | Measure sphere temporal variation | PASS | Measured the stated sphere rectangle in both resolution sequences. |
| Q06 | Measure floor reflection region temporal variation | PASS | Measured the floor-reflection region in both resolution sequences and paired low-ball positions. |
| Q07 | Use multiple pairs or a sequence | PASS | Each primary 4K fixed run contains 120 consecutive frames. Each primary moving profile has two 120-frame pose-matched renders. Alternative profiles use 32–48 consecutive frames. |
| Q08 | Document regions, frame count, settling, settings, resolution and method | PASS | The benchmarks and machine-readable evidence record exact regions, frame IDs, poses, rendering settings, settling, and resolution. |
| Q09 | Document limitations of local temporal measurements | PASS | Repeat residuals exclude intended pose changes, and motion-versus-settled comparisons include motion blur and reconstruction history. Measurements are display-referred and region-specific. |
| P01 | Measure performance at 1920 x 1080 | PASS | Captured 300 live frames at 1920 × 1080 and 100% internal scale after the lighting correction. |
| P02 | Measure performance at 3840 x 2160 | PASS | Captured 300 live frames at 3840 × 2160 and 100% internal scale after the lighting correction. |
| P03 | Report average frame rate | PASS | Corrected gameplay averaged 119.95 FPS at 1080p and 92.84 FPS at 4K. |
| P04 | Report median frame time | PASS | Corrected medians were 8.334 ms at 1080p and 10.866 ms at 4K. |
| P05 | Report 95th-percentile frame time | PASS | Corrected P95 values were 8.338 ms at 1080p and 11.413 ms at 4K. |
| P06 | Report GPU frame time where available | PASS | Corrected GPU medians were 3.766 ms at 1080p and 9.888 ms at 4K. |
| P07 | Report CPU frame time where available | PASS | Corrected game-thread medians were 6.135 ms at 1080p and 6.232 ms at 4K. |
| P08 | Report GPU memory usage where available | PASS | Final NVIDIA board-level samples were 12,258 MiB and 14,449 MiB. No per-process GPU allocation is inferred. |
| P09 | Record exact renderer configuration and distinguish measurements from estimates | PASS | Benchmarks identify measured renderer configurations, viewport sizes, and estimates or unavailable attribution. |
| P10 | Reserve full performance optimization for v0.7.0 | PASS | Current scope is preliminary rendering measurement only. |
| R01 | Preserve qualified solver, geometry, checkerboard and physics parameters | PASS | All 19 checked source and non-map Boing asset files match the original v0.4.0 manifest. This covers the native solver, checkerboard, room grid, sphere mesh, and floor reflection implementation. |
| R02 | Preserve animation behavior and pawn-free architecture | PASS | Final PIE preserves a moving and rotating BoingBall, simulation reset and a zero-pawn BoingGameMode. |
| R03 | Exclude audio and user-facing controls | PASS | The candidate adds authoring and diagnostic scripts only, with no audio or user-facing controls. |
| R04 | Rerun all native solver suites | PASS | Fresh GCC and MSVC builds each passed all five suites. Each standalone run reached 600 seconds, 72,000 samples and maximum relative energy error 2.71741e-14. |
| R05 | Rerun all Python regressions | PASS | All 14 standard-library regression tests passed after the corrective changes. The four changed Python tools compiled successfully. |
| R06 | Compile Unreal Editor if C++ changes | PASS | Reran UBT for Demo_Amiga_BoingEditor Win64 Development. Target up to date, exit 0, zero compilation actions. The installed compiler is newer than Unreal's preferred version. |
| R07 | Verify PIE startup and termination | PASS | After editor restart, L_Boing opened with 13 actors and no dirty packages. Native MCP started and stopped two gameplay sessions. |
| R08 | Verify simulation reset | PASS | The second PIE session logged timer zero, position (0, 0, 400) cm, identity quaternion, zero contacts and one initial presentation. |
| R09 | Verify camera envelope | PASS | The gameplay probe verified 390.781201 cm horizontal and 2.000002 cm vertical minimum clearance over the full motion envelope. |
| R10 | Verify all six collision boundaries | PASS | Current uninterrupted run hit −X, +X, −Y, +Y, floor and ceiling 128, 129, 70, 71, 269 and 270 times. |
| R11 | Run ten uninterrupted minutes in PIE | PASS | Live PIE ran uninterrupted for 627.837 wall seconds and 625.969235 simulated seconds. |
| R12 | Verify zero out-of-bounds poses | PASS | All 73,898 presentations in the long run stayed in bounds. Maximum position error was 0 cm. |
| R13 | Verify pawn-free Boing gameplay | PASS | Current gameplay used BoingGameMode, PlayerController_0 and the BoingCamera view with zero pawns. |
| R14 | Verify MCP fixture hashes | PASS | All 440 MCP fixture file digests matched before the correction and after the final soak. |
| R15 | Run strict qualification | PASS | Current strict qualification returned six passes, zero failures/skips and qualified=true. PIE was stopped and the 1080p editor screenshot was captured. |
| R16 | Verify simulation timing and stability | PASS | The continuous solver reported 0.469491 seconds of dropped time with resolution switches and capture overhead. Current soak and reset transcripts are packaged. |
| D01 | Maintain educational source documentation | PASS | Documented floor shader inputs and math, C++ presentation bridge, editor authoring and measurement tools. |
| D02 | Update applicable project docs | PASS | Architecture, development guide, packaging procedure, release history and rendering documents were updated. |
| D03 | Add RENDERING_ARCHITECTURE.md | PASS | The ownership and separation of rendering, gameplay and diagnostics are documented. |
| D04 | Add GLOBAL_ILLUMINATION.md | PASS | Hardware and software Lumen, managed exposure and the offline reference are documented. |
| D05 | Add SHADOWS_AND_REFLECTIONS.md | PASS | Documented VSM shadows and the ball-only reflected-ray approximation, including its scene contribution limits. |
| D06 | Add CAMERA_COMPOSITION.md | PASS | Camera math, five composition studies and tradeoffs are documented. |
| D07 | Add RENDERING_BENCHMARKS.md | PASS | The benchmark method, original baseline and measurement limitations are documented. |
| D08 | Maintain V040_ACCEPTANCE_CHECKLIST.md | PASS | The checklist lives in docs and tracks each requirement individually. |
| D09 | Explain renderer choices, materials, lighting, camera mathematics and comparisons | PASS | Documents explain the candidate's rendering choices, floor material, light tuning, camera mathematics and quantitative comparisons. |
| D10 | Distinguish real-time and offline reference rendering | PASS | GLOBAL_ILLUMINATION.md and RENDERING_BENCHMARKS.md distinguish offline reference rendering from realtime data. |
| Z01 | Package complete project source, Unreal content and config | PASS | Verify-only archive included the project source, Boing assets and sanitized config. |
| Z02 | Include documentation and regression results | PASS | Verify-only staging included developer documentation, native and Python transcripts, and final UBT evidence. |
| Z03 | Include current strict qualification | PASS | The corrected candidate includes the current six-pass strict qualification report. |
| Z04 | Include live simulation evidence | PASS | The corrected candidate includes the 625.969235-second live run and the independent PIE restart/reset transcript. |
| Z05 | Include controlled render comparisons and baseline/final captures | PASS | The corrective evidence includes matched 120-frame 4K sequences, comparison video, trace, Lumen on/off stills and converged Path Tracer references. |
| Z06 | Include distinct 1080p and 4K gameplay captures | PASS | Inspected live 1080p, 4K near-floor and distinct rotation captures from the corrected gameplay sessions. |
| Z07 | Include performance measurements | PASS | The corrected candidate includes current 300-frame timing CSVs for both resolutions and absolute and relative rendering comparison results. |
| Z08 | Generate RELEASE_MANIFEST.json | PASS | The verify-only ZIP validated a regenerated manifest covering each recorded file size and SHA-256 digest. |
| Z09 | Verify temporary archive before promotion | PASS | The verify-only and promotion ZIPs both passed CRC, member path, manifest and fresh-extraction checks. A separate post-promotion read verified all manifest digests and 45 PNGs. |
| Z10 | Report v0.4.0 archive path, file count, size and SHA-256 | PASS | The final archive at releases/Amiga-Boing-v0.4.0.zip contains 158 members and is 174,580,070 bytes. SHA-256 1b36c6c55fce4177cd3030e8b35aa2a42e8e1d5df0720e7045b31723180cb5dd. The exact metrics are in Saved/v040/corrections/final-packaging-verification.json. |
| Z11 | Reverify all prior accepted archives | PASS | All three older accepted archives match their recorded SHA-256. Both previous v0.4.0 candidate ZIPs are preserved under Saved/v040/corrections. |
| Z12 | Review every checklist item and explain non-PASS results | PASS | The release authority independently reviewed the corrected candidate and explicitly waived L03 and L04. Their measured deficiencies are retained in the benchmarks and original evidence. |
| Z13 | Report significant improvements and costs | PASS | Measured a 24.7% stronger shadow deficit and a 0.065 ms (+0.66%) 4K median GPU cost versus the original v0.4.0 candidate. |
| Z14 | Pause for independent review before v0.5.0 | PASS | Independent acceptance was recorded on 2026-12-08. Work pauses for confirmation of final v0.4.0 packaging. No v0.5.0 work began. |


## Protected release digests

- releases/Amiga-Boing-v0.1.0.zip SHA-256 d4a52cf931da0c29a6eb0a4511dafcafb05b6218baaaf904e76cb847c77588e4
- releases/Amiga-Boing-v0.2.0.zip SHA-256 75113bdf4e4d3a33eee361687baae12a03430c360c8272a06e5b71cc6b149475
- releases/Amiga-Boing-v0.3.0.zip SHA-256 5ad7a7e0863f4478d51281def2aaa697bf3e68eedeaaa673d1fd92aec199faa5

## Baseline checkpoint

The trial renderer state is confined to the current PIE session and temporary console variables. Baseline inventory, PNGs, and CSVs are under Saved/v040. Direct PIE capture is required to reproduce the frozen comparison pose. The CLI runtime screenshot captures from a floating window showed a different pose in initial setup and are exploratory only.

## Reflected floor correction

The first render-only candidate completed a 619.466824-second simulation with 74,124 poses in bounds. Its Lumen-only floor did not produce a dependable moving reflected ball in the paired test. That evidence is retained under Saved/v040/pre-projection. The floor-only reflected-ray pass required recompiling the native presentation adapter and repeating live acceptance on the final implementation.

## Final evidence

- Independent review verified the corrected candidate at 174,579,374 bytes and 158 members, with SHA-256 `898da45aeaf8558b62224799fad7f6f1ee505b44e20aa4a3b96d87a2056a71aa`. ZIP integrity passed, all 157 manifest entries and 45 PNGs verified, all 14 Python tests and five GCC suites passed, archived strict qualification passed all six checks, and the final 4K gameplay screenshot was accepted.
- Final packaging updates release documentation and regenerates the manifest. The reviewed configuration, code, assets, screenshots and original evidence carry forward byte-for-byte.

- The corrective pass records its current evidence under `Saved/v040/corrections`. This includes the native and Python transcripts, correct engine build, startup and pawn-free envelope checks, 625.969235-second live soak and reset, final strict qualification, comparison frames, and renderer timings.
- The original archived Z10 and Z14 rows were pending before publication. The original archive metrics were verified from the ZIP, and the user's independent review was completed before this correction. The publication receipt stores the corrected archive's own digest outside the ZIP.

- Saved/v040/build.json, rebuilt-startup.json and qualification.json identify the final rebuilt editor and build/qualification evidence.
- Saved/v040/pie.txt and soak-result.json are the uninterrupted final simulation and reset evidence.
- Saved/v040/release-gameplay.json, release-gameplay-4k.json and release-rotation.json resolve the final gameplay PNGs.
- Saved/v040/performance.json, temporal.json, final-renderer.json and reflection-measurement.json hold the final measured evidence.
- The [known issues](KNOWN_ISSUES.md) retain the two waived findings and workstation limitations.
