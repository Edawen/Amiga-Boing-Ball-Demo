# Amiga Boing test results

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

## v1.0.0 production review

The Win64 Shipping target compiled with UE 5.8.4 from clean portable source inputs. UAT completed the Win64 cook, stage, Pak and IoStore archive. The extracted Shipping game ran from a separate install directory at native 1920 × 1080 windowed and 3840 × 2160 fullscreen on Windows 11 Pro x64 build 26200, using an RTX 4090 and driver 610.88. The native game reported 192 Windows DPI. The reviewed viewport remained usable with the panel visible and hidden, and the walkthrough resized it to 1600 × 900. About showed version 1.0.0 and the Edward Teach Computing copyright.

The Shipping walkthrough exercised single-step, four playback rates, changed gravity, switched camera, applied all four rendering presets and toggled dynamic shadows and reflections. It remapped reset to F5, changed UI scale and opacity, verified first startup, legacy migration, malformed preference recovery, restart persistence and Restore Defaults, and exited through the interface with code 0. During the five-minute standalone desktop run, a diagnostic sample showed all six boundaries exercised and zero out-of-bounds samples. The default speaker capture recorded nonzero signed 16-bit stereo PCM at 48 kHz.

The exact Shipping process had no listening TCP sockets or UDP endpoints at the sampled inspection. UnrealPak inspection confirmed the Boing startup map, game DPI flag, disabled remote Python settings, absence of the Android File Server credential, version 1.0.0 and the 512-frame audio callback. See the [security scope](SECURITY.md).

The current Release profile passed 35 Python regressions, five native simulation suites, fixed-step playback and collision-audio tests with GCC and MSVC. Both compilers matched all 72,000 states and 897 ordered collisions against the accepted v0.6.0 numerical reference. The profile passed all six strict checks, Unreal automation and live control checks. The default and Wide camera views cleared the movement envelope by 2.00 cm and 167.32 cm, respectively. Live checks observed mute persistence, a guarded test preview and a voice for the front boundary when explicitly enabled.

At native 1080p and 4K, the fixed-pose captures differed from the accepted reference by 0.337 and 0.274 mean RGB codes, respectively. All reported region P99 differences were two codes. Manual review of the matched captures and amplified differences confirmed the room framing, grid, checkerboard and floor shadow. The real-time loopback matched 16 analytical impacts with submission-to-recording offsets of 48.33–63.99 ms and a 54.99 ms median. It confirmed default front-impact suppression. The measured offset includes the Windows output and recording path.

Fixed 4K frame time measured 10.647 ms median and 11.539 ms P99. Median GPU time was 9.754 ms. Fixed 1080p measured 8.334 ms median and 9.877 ms P99. The latter was 18.2% above the reference and 0.372 ms above the later v0.9.0 observation. The qualification warning persisted and the performance gate passed. The historical moving 1080p limitation remains documented.

The fresh `v100-release` run passed all 13 checks. Its continuous Unreal game soak measured 1,838.210 wall seconds and 1,804.892 simulated seconds. Boundary totals were 370, 370, 203, 204, 777 and 777 in −X, +X, −Y, +Y, floor and ceiling order. It recorded zero out-of-bounds samples, zero dropped simulation time and no audio-buffer warnings. The 31 resource samples included settled working set of 3.41–3.43 GiB and process-specific WDDM dedicated allocations of 2.32 GiB. The Release run did not adopt a historical soak.

## v0.9.0 release preparation

The accepted v0.8.0 archive matched its published SHA-256 and compiled as a fresh Development Editor project using UE 5.8.4, MSVC 14.51.36260 and Windows SDK 10.0.28000.0. Build Tool generated its intermediate data locally without using the original workspace's `Binaries` or `Intermediate`. The first live attempt exposed an MCP server auto-start preference normally supplied by the development workspace. The second reached strict and UE automation checks and identified the external v0.7.0 settings fixture dependency. After supplying both, the extracted project passed strict, runtime, Unreal automation, WAV, audible output and Python checks. Follow the [source build instructions](BUILD_FROM_SOURCE.md) to reconstruct these inputs.

The initial v0.9.0 cook failed because an unused asset scan referenced `GameFeatureData` with its owning plugin unavailable in the sanitized project. Removing that configuration entry allowed Development and Shipping builds to cook. Native display checks at 200% Windows DPI exposed scaling of a nominal 1920 × 1080 window to 3840 × 2160 physical pixels. Enabling Unreal's high-DPI game mode restored a native 1920 × 1080 client while retaining the native 4K client. Scrolling to the About panel also exposed a clipped copyright line, leading to an explicit wrapping width and height based on the text.

The final independently extracted Shipping game passed 1920 × 1080 windowed and 3840 × 2160 fullscreen startup, animation, pause and reset. The walkthrough applied and measured single-step, four playback speeds, all four rendering presets, gravity, shadow and reflection switches, mute, volume, camera changes and diagnostics. It remapped Reset to F5, resized the client to 1600 × 900, applied display scale and opacity, verified the full About notice and exited through the UI with code 0. First run, restart persistence, version-1 preference migration, malformed recovery and Restore Defaults passed. The WASAPI recording contained 12.26 seconds of signed 16-bit stereo PCM at 48 kHz, with peak absolute sample 4,216 and no flagged callbacks.

The Windows 11 Pro x64 build 26200 workstation used an RTX 4090 with NVIDIA driver 610.88. The Shipping process reported 192 Windows DPI. The same extracted payload ran from a read-only UDF CD-ROM image under a medium-integrity Windows account. A write probe to the volume failed, and the preference-backed diagnostics toggle worked. The signed Microsoft XAudio redistributable validated, and the Shipping executable's dependency list contained the documented Microsoft Visual C++ runtime imports. The exact extracted Shipping process had no TCP listener or UDP endpoints during the runtime spot check.

The independently extracted Shipping executable then ran with default preferences for 600.0 wall-clock seconds after the Boing scene began rendering. The desktop probe made 20 periodic process and window checks with game screenshots and observed a clean exit. This Shipping check uses visible game behavior rather than enabling development telemetry in the production executable. The Release profile separately measures simulation time, collision counts, bounds, discarded time, voices and resources on the development revision.

Release qualification ran 34 Python regressions and the native simulation, fixed-step playback and collision-audio suites under GCC and MSVC. Both compilers matched all 72,000 states and 897 analytical collision events against the accepted v0.6.0 reference. The native 1080p and 4K fixed views passed the visual thresholds and manual review. The whole-frame mean differences were 0.337 and 0.274 RGB codes, respectively. Every reported region P99 was two codes.

The pawn-free Release PIE test reported minimum camera envelope clearance of 2.00 cm for the default view and 167.32 cm for Wide. It observed the unchanged 1/120-second step, reset while paused, resumed playback, ready impact SoundWaves and a live enabled front-boundary voice. The recorded default loopback included floor, wall and ceiling voices and the expected front-boundary suppression.

The matched performance gate passed. Fixed 4K frame time measured 10.780 ms median and 11.642 ms P99. Fixed 1080p P99 measured 9.288 ms against 8.359 ms in the reference, an 11.1% increase that triggered the warning band. No failure threshold was reached. The original v0.7.0 moving 1080p P99 limitation remains part of the accepted moving reference.

All 13 checks in `v090-release-final` passed. The new live soak recorded 1,831.366 wall seconds and 1,801.833 simulated seconds. The six counters ended at 369, 370, 203, 203, 775 and 776 for −X, +X, −Y, +Y, floor and ceiling. There were zero out-of-bounds samples, zero unexplained dropped simulation time, no audio-buffer warnings and 31 resource samples. This report contains current observations and references the historical L03 and L04 waiver evidence without changing the original outcomes.

The documented root executable launched the extracted Shipping game. The measured Shipping pause drift was 0.02 pixels and resume moved the sphere centroid by 407.98 pixels between captures. Its on-screen diagnostics showed 13, 13, seven, eight, 27 and 28 impacts across the same six boundaries with zero outside samples after 64.467 simulated seconds.

The first source packaging verification rejected generated files under `soak/user/` in the live report's evidence inventory. The packager now keeps hashes for those files in the external inventory and embeds the actual soak log, resource readings, launch record and summary. A regression checks both behaviors. No candidate was promoted from the rejected stage. The application was unchanged by this packaging correction.

The `v090-release-staging-fix` rerun passed all 13 checks and validated the recorded 1,801.833 simulated-second soak through `--soak-evidence`. All 35 Python regressions passed on Windows and Ubuntu under WSL. The rerun used fresh matching visual captures and speaker loopback. Fixed 4K measured 10.808 ms median and 11.644 ms P99. Fixed 1080p P99 measured 9.505 ms, 13.7% above the 8.359 ms reference and within the warning band. The earlier live report remains available with its original fingerprint and unmodified evidence.

After the source ZIP passed staging verification, a separate clean extraction compiled the Development Editor target in 54.15 seconds. The extracted editor loaded L_Boing on startup, ran PIE and stopped cleanly. Ubuntu independently recomputed the portable source fingerprint. Both verified review ZIPs were promoted byte-for-byte. Post-promotion verification confirmed 366 source and 40 binary manifest records. The source verification also checked 15 PNGs, five WAVs, one decoded video and the binding between the source report's Shipping executable digest and the binary manifest.

## v0.8.0 independent regression correction

The review of the first candidate found TEST-080-001 in `test_failure_timeout_missing_and_cleanup`. Two independent Linux runs passed 27 of 28 tests. The ordinary child was expected to exit with code 7, but its 0.3-second deadline expired and termination returned −9. A separate Python startup measurement took about 0.67 seconds.

The fixture now gives ordinary children 10 seconds and explicitly gives the deliberately delayed child 0.3 seconds. Exit handling, dependency blocking, timeout detection, cleanup, report generation and duplicate report protection retain their original assertions. Production timeout handling is unchanged.

Six consecutive Windows runs and three Ubuntu runs under WSL with Python 3.14.4 passed all 28 tests. The sixth Windows run added a 0.75-second startup delay to Python `-c` children, exercising the timing condition reported by the independent reviewer. Per-run logs are in `Saved/Qualification/v080-test-080-001-regressions/`.

The release gate rejected the original qualification report because its project fingerprint differed from the corrected revision. The original archive still matched its published SHA-256 after the rejection.

The new `v080-test-080-001-release` report passed all 13 Release checks for the corrected fingerprint. It includes fresh Python, GCC, MSVC, exact simulation comparison, Unreal build and live PIE, visual, performance and recorded audio evidence. It used `--soak-evidence` to revalidate the existing 1,803.536-second live soak for the exact preserved runtime. The fresh fixed-pose captures passed their regional thresholds and were inspected against the references. The manual review records the current image hashes.

## v0.8.0 original automated qualification

The qualification infrastructure verifies dependency ordering, missing compiler classification, child exit failures, timeouts, cleanup, duplicated report protection, stale or invalid evidence, unauthorized waivers and manual image review binding. An actual promotion invocation using a deliberately failed qualification report returned a failure and left the release path untouched.

The standalone suites and exact v0.6.0 comparison ran under GCC and MSVC. The comparison retained all 72,000 states and 897 analytical collision records. Unreal Build Tool freshly compiled the unchanged v0.8.0 Development Editor sources using the installed Windows toolchain.

An initial live soak shared the workstation with a second Unreal instance and logged 0.103483 seconds of dropped simulation time. The failed evidence remains in `Saved/Qualification/early-live-v080`. The repeated soak used an exclusive standalone game process. A first live Integration attempt exposed the editor console's single-statement script transport. Cleanup stopped its PIE session and closed its owned editor. The retained report is under `Saved/Qualification/v080-integration-observed`.

The exclusive run lasted 1,803.536 wall seconds and 1,802.858333 simulated seconds. It exercised all six boundaries with zero out-of-bounds samples, zero dropped time and no recorded audio-buffer warnings. It submitted 2,495 voices. The logged active count at submission ranged from one to two, showing earlier voices cleared. The 31 resource samples showed settled private commit of approximately 5.49–5.54 GiB and per-process WDDM dedicated allocation of approximately 2.31–2.32 GiB. The Soak profile independently evaluated the retained raw log and resource CSV.

A cross-check of the live collision and voice identifiers found 2,698 unique analytical impacts and 2,495 unique voice submissions. The 203 omitted submissions were the default-suppressed front contacts.

Integration passed the six strict editor checks, three Unreal automation cases and the owned PIE runtime checks. The live rate observations were 0.2494×, 0.4988×, 0.9898× and 1.9963× for the four configured rates. With front sound enabled, the trace recorded a front voice at 6.6502 simulated seconds. Legacy preferences migrated, mute survived a fresh PIE session, and the original preference bytes were restored.

The Visual profile passed at both native resolutions. The whole-frame mean differences were 0.312 RGB codes at 1080p and 0.258 at 4K. All measured region P99 values were at most two codes. The Release run captures its own matched images for the promotion review.

The Performance profile collected 21 complete native timing trials on the matching RTX 4090 workstation. Median/P99 frame times were 8.334/8.682 ms at fixed 1080p, 10.529/11.366 ms at fixed 4K and 8.334/8.830 ms at moving 1080p. All repeatable threshold checks passed. The accepted v0.7.0 moving P99 limitation remains recorded as its reference.

All seven profiles were exercised. The final Release profile completed 13 checks, including all 28 Python tests, the standalone suites and equivalence checks under GCC and MSVC, a fresh Win64 editor compilation and actual Unreal integration. Its 21 current performance trials produced no threshold warnings. Current fixed 4K median/P99 was 10.734/11.465 ms.

The Release loopback matched 16 floor, wall and ceiling impacts. Submission-to-recorded-output offsets ranged from 49.80 to 64.55 ms with a 56.97 ms median. The recording verified default front suppression and used the accepted 512-frame callback. The manual fixed-pose review covered the exact Release image hashes. The release archive includes the qualification report, its evidence and the review record.

## v0.7.0 performance

Unreal Engine 5.8.4 compiled and linked the Win64 Development Editor target, including the new trace scopes. The five GCC simulation suites, standalone playback and collision-audio tests passed. The v0.6.0 equivalence check matched all 72,000 states and 897 collision records exactly. The original 14 Python tests and the new profiling tests exercise the release and timing tools.

The matched WASAPI loopback comparison measured 98.38 ms median at 1,024 frames and 58.82 ms at 512 frames, with the same recorded peak level. All 27 submitted voices in the candidate dispatch sample corresponded to an observed collision in the same gameplay frame. See [audio latency](AUDIO_LATENCY.md).

The uninterrupted default run lasted 1,851.32 wall seconds and 1,851.383 simulated seconds. It presented 221,993 poses with zero dropped time, zero out-of-bounds samples, zero maximum presentation error and no logged audio-buffer warnings. Collision counts in −X, +X, −Y, +Y, floor and ceiling order were 379, 380, 209, 209, 797 and 797. The next PIE session began at the configured initial state.

In the next PIE start, all three SoundWave objects were resident at 0.00833 simulated seconds, before the first default collision at about 0.94817 seconds. During the extended run, 23 of 37 sparse voice checks found zero active project voices, 12 found one and two found two. The event records reported no eligible drops in the matched dispatch window. See [memory and resources](MEMORY_AND_RESOURCES.md).

The 19 Python checks include all 14 existing regressions. All three Unreal controls automation cases passed in the 512-frame configuration. Live PIE verified no pawn, both camera envelopes, a single 1/120-second paused step, a paused reset, the preview sound and its mute guard, the panel and diagnostic bindings, Escape and resumed playback. Native Slate actions switched Low/Ultra and audio enablement. A version-1 preferences file loaded with default audio, migrated to version 2 when saved, and retained its muted state after restart. Restore Defaults restored the original preferences.

Final strict qualification passed all six checks with PIE stopped and the clean 13-actor Boing level loaded. All 440 MCP fixture digests and all six previous release digests matched.

## v0.6.0 collision audio

UE 5.8.4 compiled the Win64 Development Editor build. The five native simulation suites, the standalone playback tests and collision-audio tests passed. A GCC comparison against the independently accepted v0.5.0 source matched all 72,000 solver states through 600 seconds with observation enabled and verified 897 ordered events. All 14 Python regressions and three Unreal automation cases passed.

The 12-second gameplay recording carries actual Windows 48 kHz stereo loopback audio. In its measured interior, 17 submitted floor, wall and ceiling voices matched the source waveform, and the default-silent front contact remained in the analytical trace. Stereo peaks were below 0.12 full scale. The 17 estimated submission-to-loopback offsets ranged from 79 to 102 ms. Overlapping strikes weakened two correlations, and the comparison estimates operating-system buffering and the recording clock together. The archive provides the video, uncompressed loopback, waveform annotations, source matches and original assets.

The uninterrupted default run lasted 611.383 simulated seconds and presented 72,300 poses with zero out-of-bounds samples and zero maximum position error. Impacts in −X, +X, −Y, +Y, floor and ceiling order were 125, 126, 69, 69, 263 and 263. A new PIE session began at the configured initial state. The camera probe verified the accepted framing and no pawns, and all 440 MCP fixture hashes matched. Strict qualification passed six of six with PIE stopped.

The live paused test crossed a wall and then an enabled front plane in two independent runs at 0.100 simulated seconds. Each produced one voice through 16 single steps, including the intervening nonimpact steps. The 2D preview emitted gain 0.25 using both sliders set to 0.50. Mute and disabling audio suppressed the preview. Preferences survived PIE restart, audio-only defaults kept the custom physics values, and full defaults restored the original demonstration. Live measurements returned approximately 0.249×, 0.498×, 0.996×, and 1.991×. Remapping mute to F6 worked in PIE and restoring defaults returned F4.

### Preliminary overhead

Two 300-frame 1080p samples on the same RTX 4090 project compared audio enabled and muted at 100% scale. Median total frame time was 8.3335 versus 8.3334 ms, median GPU time 3.877 versus 3.855 ms, and median game-thread time 7.569 versus 6.952 ms. These short moving-gameplay samples include frame-to-frame and run-order effects. The game-thread difference is an observed sample difference and does not isolate mixer cost.

Nine batches of 72,000 native steps per condition measured 4.679 ms median without event collection and 4.736 ms with it. This isolates observer cost from Unreal voice creation and rendering. Comprehensive profiling remains v0.7.0 work.

## v0.5.0 demonstration controls

The Win64 Development Editor target compiled and linked under UE 5.8.4. Automatic startup loaded the clean 13-actor Boing map. The live camera probe measured 390.781201 cm horizontal and 2.000002 cm vertical full-sphere clearance with BoingCamera and zero pawns.

The standalone fixed-step driver passed its playback and parameter tests. The five accepted GCC solver suites, including the 600-second standalone run, and the 14 existing Python regressions passed. Unreal automation exercised settings round-trip, invalid files, Restore Defaults, preset mapping and shortcut handling.

The [v0.5.0 checklist](V050_ACCEPTANCE_CHECKLIST.md) records live control readbacks and the native-resolution UI verification. The accepted Boing map, assets, mathematical solver, GameMode and renderer configuration matched the v0.4.0 baseline. All 440 MCP fixture file hashes matched the prior inventory.

The release build ran continuously for 623.350 simulated seconds over 625.103 wall seconds. It presented 74,066 poses with zero outside the envelope and zero maximum presentation error. Impact counts in −X, +X, −Y, +Y, floor and ceiling order were 128, 128, 70, 71, 268 and 268. A new PIE session reset the configured pose and counters. Strict qualification then passed all six checks with PIE stopped.

Final live checks exercised the controls, alternate camera, rendering presets, persisted settings, Restore Defaults and text-focus shortcut suppression. A live F3 remap opened and closed the panel, and Restore Defaults reinstated F1. The 1080p diagnostic capture showed simulation time 0, the default position and velocities, six zeroed counters and Ultra.

### Interface performance

Each RTX 4090 sample used 300 Unreal CSV frames at native output and 100% render scale. The matched 4K samples froze the default ball pose and held the camera, renderer and resolution constant.

| Mode | Average FPS | Median GPU ms | Median frame ms |
| --- | ---: | ---: | ---: |
| 1080p live, hidden | 119.29 | 4.025 | 8.334 |
| 1080p live, controls | 119.94 | 3.807 | 8.333 |
| 4K live, hidden | 86.67 | 10.397 | 11.429 |
| 4K live, controls | 94.31 | 9.751 | 10.852 |
| 4K matched, hidden | 91.65 | 9.764 | 10.832 |
| 4K matched, controls | 92.26 | 9.818 | 10.862 |
| 4K matched, diagnostics | 95.78 | 9.559 | 10.651 |

In the matched runs, the visible panel added about 0.053 ms median GPU time and 0.030 ms median frame time. The diagnostics-only observation was lower than the hidden sample. Short sequential samples include run-to-run variability, and live paired figures also reflect different ball poses. The raw timing CSVs are included in the candidate.

## v0.4.0 rendering acceptance corrections

Fresh GCC and MSVC builds each passed all five native simulation suites and independently reproduced a 600-second standalone run with 72,000 samples and a maximum relative energy error of 2.71741e-14. All 14 Python regressions passed. The capture, analysis, scene-authoring and packaging scripts passed Python compilation.

Unreal Build Tool returned exit code 0 for the Win64 Development Editor target and found it up to date. The restarted UE 5.8.4 editor loaded the clean 13-actor Boing map. The runtime probe confirmed zero pawns, BoingCamera as view target, and 390.781201 cm horizontal and 2.000002 cm vertical minimum clearance.

The uninterrupted PIE run lasted 627.837 wall seconds and 625.969235 simulated seconds. It presented 73,898 poses with zero out of bounds and 0 cm maximum position error. The six impact counts were 128, 129, 70, 71, 269 and 270. A new PIE session reproduced the exact initial position, orientation, timer and contact counts. The corrected map stayed byte-identical across gameplay and the 440 MCP fixtures retained their original digests.

Strict qualification passed all six checks with PIE stopped. The final live 1080p, 4K and rotation images were inspected. See the [rendering benchmarks](RENDERING_BENCHMARKS.md) for the matched motion and diffuse diagnostics, native-resolution timing and Path Tracer convergence.

On 2026-12-08, independent review verified ZIP integrity, 157 of 157 manifest entries, 14 of 14 Python tests, five of five GCC suites, 45 of 45 PNGs and six of six archived strict qualification checks. The reviewer accepted the final 4K gameplay screenshot. The release authority explicitly waived L03 and L04. Their original failed test results and evidence were retained.

## v0.4.0 rebuilt release candidate

Approved Unreal Build Tool compilation of the final reflected-floor presentation adapter passed for Win64 Development Editor. The restarted UE 5.8.4 editor opened clean L_Boing. All five native solver suites passed after fresh MSVC and GCC builds, and all 14 Python regressions passed. The pure solver and accepted sphere and checkerboard assets match v0.3.0.

The uninterrupted final run presented 73,901 poses in 617.825846 simulated seconds with zero out of bounds and 0.000000000 cm maximum position error. All six impact counts were positive, including 69 at the invisible front boundary. Reset reproduced the initial state. The authored map remained stable and all 440 MCP fixture hashes matched.

Strict qualification passed all six checks with PIE stopped. Final 1080p and 4K gameplay images, same-pose comparisons, floor reflection readback and measured renderer costs are linked from the [v0.4.0 checklist](V040_ACCEPTANCE_CHECKLIST.md) and [benchmarks](RENDERING_BENCHMARKS.md).

## v0.3.0 corrected release candidate

Approved Remote CLI compilation of the Win64 Development Editor target succeeded. Unreal Engine 5.8.4 started without a map override and opened the clean Boing map with 12 actors. In PIE, the local PlayerController selected BoingCamera and no pawn spawned. A representative MCP fixture session retained GameModeBase. The full movement envelope cleared the fixed camera planes by at least 453.188 cm horizontally and 2.000 cm vertically. Three distinct inspected gameplay frames show the unobscured rotating sphere and moving shadows.

The continuous first run reached 631.195903 simulated seconds in 631.780 wall seconds, presenting 75,498 poses with zero out-of-bounds samples and 0.000000000 cm maximum position error. Impact counts in -X, +X, -Y, +Y, floor, ceiling order were 129, 130, 71, 71, 271, 272. The second session reset to the initial pose, identity quaternion, zero timer and zero contact counts. The saved map, all six approved Boing assets, and the 440-file MCP inventory matched their baselines.

Fresh MSVC 14.51.36260 and GCC 16.2.0 builds passed the five standalone native suites on each compiler. Both logged 72,000 samples and a 2.71741e-14 maximum relative energy error. All 13 Python regressions and the two legacy remote smoke tests passed. The strict UE Remote CLI v1.0.0 qualification passed all six checks with PIE stopped. See the [v0.3.0 checklist](V030_ACCEPTANCE_CHECKLIST.md) for both runs and artifact paths.

## v0.2.0 accepted evidence

## Final corrective pass

- The existing gameplay camera and ball transform were preserved. Unreal loaded `SM_BoingBall_UV128` with 8,383 LOD0 render vertices and 16,128 triangles. The origin pivot and 50 cm local bounds yield a 243.84 cm diameter at scale 2.4384.
- The 1080p gameplay capture shows the entire ball, floor, back wall and both side walls. Dedicated upper, lower and +X views show orderly pole convergence and no visible gap at the longitude seam. A PIE-only rotation at pitch 24°, yaw 45°, roll 15° produced separate attachment evidence.
- Empty-map reconstruction and reload passed in `/Game/BoingAcceptanceV020`. All 12 actors were present after reload. The development Boing and MCP file SHA-256 inventories matched before and after reconstruction. The development level was reloaded afterward.
- Six scene tests and four packaging verifier tests passed. The new geometry test checks export counts, normals, the shared seam position with split UV indices, and distinct positions in every face.

| Capture | Resolution | Current report in Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-final-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-final-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-final-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-final-rotation.json` |
| Both poles and seam | 1920 × 1080 | `boing-v020-final-north.json`, `boing-v020-final-south.json`, `boing-v020-final-seam.json` |
| Grain pairs | 1920 × 1080 | `boing-v020-grain-{baseline,release}-{a,b}.json` |

The grain comparison used two fresh PIE sessions, the same camera, identical 1920 × 1080 capture settings, fixed EV100 5, and an eight-second settling wait before each capture sequence. The baseline ran Lumen final-gather/scene-lighting quality 1/1. The release ran 3/2. Mean absolute frame-to-frame difference in the green channel, on a 0–255 scale, fell from 0.307 to 0.163 in the floor/shadow region (x 900–1019, y 970–1039) and from 0.291 to 0.124 on the back wall (x 775–814, y 320–359). This measures temporal variation in those regions for one pair per setting. The PIE overrides were discarded when the sessions ended.

Independent PowerShell qualification passed all six checks in 3.673 seconds, with zero failures, zero skips, and `qualified: true`. The verified report is `boing-v020-final-20261207-145542.json` in development and `docs/evidence/qualification.json` in the accepted v0.2.0 ZIP. It postdates the final map and mesh writes. It identifies UE 5.8.4, the project's descriptor, `/Game/Boing/Maps/L_Boing`, 12 actors, no dirty packages, stopped PIE, a build environment with no blockers, and a 1920 × 1080 screenshot.

The report validates the configured editor startup map `/Game/Boing/Maps/L_Boing.L_Boing`. The effective startup value in the current editor process remains `/Game/MCPTests/L_MCP_Original.L_MCP_Original`. Confirm startup behavior at the next editor restart. Compilation and opening the archive's extracted project in Unreal were not part of this pass.

The final local attempt returned 5 passes, 1 failure and 0 skips in 3.710 seconds. WinError 5 prevented local DotNet discovery. The independent passing report is the release evidence.

## Earlier v0.2.0 corrective pass

- PIE selected `CineCameraActor_0` at (0, −1300, 650) cm, pitch −6°, yaw 90°, roll 0°. The lens reported 18 mm and the camera manager reported 66.85° FOV. A default pawn spawned at the camera location, while the view target remained the camera.
- The editor and PIE both reported the ball centered at (0, 0, 0) cm before correction, level with the floor surface. Moving it to Z = 400 cm while retaining the same camera restored the composition. The final PIE scale was 2.4384 on each axis. At a measured 50 cm mesh radius this gives a 243.84 cm diameter.
- The LOD0 mesh reported 559 render vertices and 960 triangles via `StaticMesh.get_num_vertices(0)` and `get_num_triangles(0)`.
- The material-only 1080p PIE capture showed stronger matte grid lines and saturated red. The subsequent lighting capture showed reduced side-wall bands and visible soft floor shadow. The full ball, floor, back wall and both sides are visible.
- Current captures in development are recorded below. Archive filenames are assigned by the packager on a successful release run.

| Role | Resolution | CLI report under Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-pass2-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-pass2-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-pass2-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-pass2-rotation-verified.json` |

The first rotation attempt returned false because PIE treated the mesh as static. A second attempt changed mobility in the PIE copy, confirmed pitch 24°, yaw 45°, roll 15°, and showed the checkerboard turning with the mesh. Stopping PIE discarded the temporary pose.

Five scene tests and four packaging verifier tests passed. The packager rejected the failed qualification report and left the existing candidate intact.

Earlier strict qualification in `Saved/boing-v020-pass2-qualification.json` returned 5 passes, 1 failure, 0 skips and `qualified: false` in 3.717 seconds. Build-environment discovery failed with WinError 5 at the Unreal Engine DotNet directory.

Run from regular Windows PowerShell for independent qualification:

```powershell
$project = '[workstation path omitted] Projects\Demo_Amiga_Boing'
$report = Join-Path $project ('Saved\boing-v020-strict-independent-' + [guid]::NewGuid() + '.json')
python (Join-Path $project 'Unreal-Remote-CLI-v1.0.0\ue_remote.py') --project-root $project --qualify --qualification-screenshot --strict-qualification --progress --width 1920 --height 1080 --report $report
```

See the [acceptance checklist](V020_ACCEPTANCE_CHECKLIST.md) for remaining verification.

## Historical v0.1.0 only

The independently accepted v0.1.0 qualification passed six checks in 3.794 seconds. It applies to the initial scene release.
