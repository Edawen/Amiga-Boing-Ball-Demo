# Amiga Boing test results

## Stable v1.1.0 qualification

The actual Shipping application displayed the approved About identity and version at 1080p in the control run and with loose DefaultGame.ini, isolated generated Game.ini and command-line override attempts. Every process exited with code zero. The loose configuration was restored. Unreal automation also changed the loaded General Project Settings object in memory and verified the production About formatter remained unchanged. Windows VERSIONINFO and Setup resources were checked separately. Packaged executable sections outside the resource section and every cooked container matched the fresh stable build.

The completed Python suite passed 55 tests. Both native compilers passed all five production standalone programs and the 72,000-state, 897-event comparison. All 39 Unreal automation tests and strict Editor checks passed. Stable fixed-1080p P95 measured 9.1488 ms and P99 measured 9.6696 ms against the unchanged P99 limit of 10.8663 ms. The stable run issued the P99 warning. RC.2 issued both P95 and P99 warnings, which remain recorded with its historical evidence. All 13 stable Release groups passed. Default gameplay completed 1833.764 wall-clock seconds, 1803.025 simulated seconds. Customized four-ball gameplay completed 1834.768 wall-clock seconds, 1802.550 simulated seconds, 929 pair collisions. Screensaver playlist completed 1805.925 wall-clock seconds, 1805.667 simulated seconds, 91 playlist transitions. Windows and installer results are in the [stable checklist](V110_STABLE_ACCEPTANCE_CHECKLIST.md). RC.2 measurements remain available below.

## v1.1.0-rc.2 corrective verification

<!-- RC.2 final measurements -->
All 13 Release groups passed, including three live 30-minute sessions. 9.8386 ms fixed-1080p P99 against 10.8663 ms. PASS with a warning. The missing historical checklist was restored byte-for-byte in the isolated Editor copy. The separate failed report, resumption ledger and retained valid preflight evidence remain preserved.

The Release and extended live sessions used the exact qualifying Win64 Development runtime, with the approved 512-frame Windows audio callback. The fresh Win64 Shipping and both installer scopes were verified separately.

**Extended default gameplay.** 7,233.0 wall-clock and 7,205.6 simulated seconds. 10,784 boundary impacts and 0 pair impacts. Peak audio concurrency 3. Zero bounds, dropped time and audio-buffer faults. Boundary counts were -X 1,477, +X 1,478, -Y 812, +Y 813, floor 3,102, ceiling 3,102. Visualization observations were `"Off in the default profile"` and observed scene counts were `{"balls": 1, "custom_room_meshes": 0, "custom_lights": 0}`.

Settled resource medians had working set 3426.7 to 3501.4 MiB across the first and last settled windows, private commit 5674.0 to 5739.8 MiB across the first and last settled windows, process GPU dedicated memory 2368.5 to 2371.3 MiB across the first and last settled windows, process GPU commit 2693.7 to 2696.9 MiB across the first and last settled windows. See the time-series CSV for each sampled interval and its six-window analysis.

**Extended customized multi-ball gameplay.** 7,236.6 wall-clock and 7,202.7 simulated seconds. 49,303 boundary impacts and 3,909 pair impacts. Peak audio concurrency 6. Zero bounds, dropped time and audio-buffer faults. Boundary counts were -X 7,214, +X 7,226, -Y 7,575, +Y 7,567, floor 16,655, ceiling 3,066. Visualization observations were `{"peak_points": 204, "peak_bytes": 20864, "peak_contact_markers": 12}` and observed scene counts were `{"balls": 4, "custom_room_meshes": 6, "custom_lights": 3}`.

Settled resource medians had working set 3617.2 to 3710.7 MiB across the first and last settled windows, private commit 6062.0 to 6173.2 MiB across the first and last settled windows, process GPU dedicated memory 2580.2 to 2583.8 MiB across the first and last settled windows, process GPU commit 2902.0 to 2911.4 MiB across the first and last settled windows. See the time-series CSV for each sampled interval and its six-window analysis.

**Extended screensaver playlist.** 14,405.7 wall-clock and 14,403.7 simulated seconds. 131,189 boundary impacts and 10,656 pair impacts. Peak audio concurrency 6. Zero bounds, dropped time and audio-buffer faults. 721 transitions. Boundary counts were -X 6,480, +X 6,193, -Y 7,200, +Y 6,769, floor 102,385, ceiling 2,162. Visualization observations were `{"trajectory_points": 0, "history_bytes": 0, "contact_markers": 0}` and observed scene counts were `{"factory:christmas-ornaments": {"balls": 6, "surfaces": 6, "lights": 3}, "factory:classic-amiga": {"balls": 1, "surfaces": 6, "lights": 0}, "factory:color-spectrum": {"balls": 6, "surfaces": 6, "lights": 3}, "factory:demonstration": {"balls": 1, "surfaces": 0, "lights": 0}, "factory:metallic-showcase": {"balls": 3, "surfaces": 6, "lights": 3}}`.

Settled resource medians had working set 3556.9 to 3810.2 MiB across the first and last settled windows, private commit 5938.0 to 6219.6 MiB across the first and last settled windows, process GPU dedicated memory 2507.7 to 2515.1 MiB across the first and last settled windows, process GPU commit 2830.4 to 2843.2 MiB across the first and last settled windows. See the time-series CSV for each sampled interval and its six-window analysis.

The benchmark and screenshot interruption status is recorded individually in the RC.2 checklist. The clean-machine listening result remains BLOCKED with the owner's deferral.
<!-- End RC.2 final measurements -->

The first extended screensaver attempt ended after 1,132.969 seconds and 57 transitions. Its second attempt logged a 0.359-second dismissal at 08:08:09.683 UTC and observed pointer movement with Boing in the foreground at 08:08:09.864 UTC. The separate-desktop run dismissed after 465.596 seconds and 24 transitions. No completed observation reported bounds violations, unresolved overlaps, dropped time, transition faults or audio-buffer warnings. Windows returned WinError 5 for the separate window station. The four-hour test remains BLOCKED. Keep all three attempts and the clean 145.237-second separate-desktop diagnostic.

The isolated final Release report passed all 13 groups with the unchanged gates. Default gameplay reached 1,803.933 simulated seconds, four-ball gameplay reached 1,802.675 simulated seconds and recorded 929 pair impacts, and screensaver operation reached 1,805.460 wall-clock seconds with 91 transitions. None of the completed runs recorded bounds violations, dropped time or audio-buffer warnings. The remaining extended and interrupted-operation checks are tracked separately.

The extended default session passed. Over six settled windows its working set and private commit rose by 74.7 and 65.7 MiB, respectively. The comparable 4?11 and 22?29 minute windows showed 19.6 MiB private-commit growth on frozen RC.1, 22.5 MiB on RC.2's Release pass and 25.0 MiB in the early extended run. Process GPU dedicated memory rose 2.8 MiB over two hours. Live voices peaked at three. The accepted growth gate passed. The process counters do not identify an allocation site. The comparison and source review remain recorded in Saved/RC2/extended/resource-investigation-default.json.

All 12 checks preceding the Release soak passed across the corrected run and exact historical-file resumption. Fixed-1080p P99 was 9.8386 ms against the unchanged 10.8663 ms failure limit. Its existing P99 and P95 warning conditions were observed. Against the frozen RC.1 matched run, fixed-1080p median remained effectively flat (8.3336 to 8.3341 ms), P95 rose from 8.7528 to 9.2572 ms and P99 rose from 9.6875 to 9.8386 ms. Fixed-4K P99 fell from 11.8566 to 11.7647 ms. Moving-1080p P99 rose from 9.1769 to 9.9232 ms and remained within its established criterion. These observations identify fixed-1080p tail warnings, with no established failure threshold exceeded. The captures do not isolate a cause for the differences. Audible collision qualification passed. The first default soak failed on 0.006665 seconds of dropped time at 30.650 simulated seconds. Every room boundary had recorded at least three impacts, with zero bounds or precision errors. An uncached asset scan took 35.1495 seconds before the engine exited initialization. Editor-only Python scripts ran on frame zero for 139.412 ms and emitted missing editor-API errors. The first game frame appeared about 260 ms after engine initialization. This supports a launch-environment contribution to the unchanged 250 ms simulation cap. The isolated diagnostic uses the existing screensaver -DisablePython option and records the same timing and bounds gates.

The corrected unsigned Setup verified 84 installed payload files in both scopes and passed the guest upgrade, downgrade rejection and data-retention checks. Portable and installed native output passed at 1080p and 4K. Their 1080p About captures display the correct release version, publisher and copyright. The corrected exact Shipping process also launched and exited 0 in the endpoint-free guest.


On the exact published beta.2 Shipping binary, ordinary Escape left the process running, while F1 dismissal and native close worked. The corrected RC.2 Editor and Shipping targets compiled. The final Shipping build passed seven scope-specific tests at 1920 × 1080 with exit code 0 and unchanged persistent file hashes. Escape restored the display from 3840 × 2160 to 1920 × 1080, cancelled the benchmark, restored the paused scene after screensaver operation and dismissed the draft confirmation without exiting. The fresh floating Editor passed dropdown, benchmark, F1 and Escape routing, Alt+F4 preview close and 38 Unreal automation tests. The first PIE keyboard probe lacked game focus. The final probe enabled the ordinary per-project game-focus preference in the isolated Editor clone. Neither the earlier UI probe nor the incomplete first Release contributes passing performance evidence.


The UE 5.8.4 Win64 Shipping executable compiled from a fresh source extraction and the isolated cook completed after closing the hot-reload mode for that build. The extracted portable ZIP passed its 85-entry manifest and both executable metadata checks. The 157-entry documentation ZIP passed fresh extraction, local links and approved license verification. Inno Setup read the EULA and compiled the unsigned installer with the fixed publisher and copyright.

The disposable guest passed elevated all-users installation, payload verification, uninstall, downgrade rejection and upgrade from the frozen RC.1 Setup, with user presets and backup preserved. The fresh standard-user portable process opened and rendered with no audio endpoint, then the close probe failed within its 20-second gate. Keep both results and the comparative follow-up as distinct from listening verification.


The initial Python run exposed seven test fixtures that copied the removed identity file. The corrected suite passed all 54 tests, including the new fixed-identity source sanitization check. The full Release run, final Win64 distribution checks and extended measurements are tracked in the [RC.2 checklist](V110_RC2_ACCEPTANCE_CHECKLIST.md).


## v1.1.0-beta.2 development verification

The frozen beta.1 Windows build reproduced the narrow F1 panel, scroll-only category navigation and dense benchmark note. The accepted Physics Laboratory captures showed slim trajectories blending with the grid and dense lower-right telemetry. Beta.2 PIE screenshots at 1920 × 1080 and 3840 × 2160 show direct category navigation, a readable benchmark description, outlined history and forecast, and grouped physics telemetry. The eight reviewed originals and hashes are under `Saved/Qualification/v110-beta2-usability-review-final` in the development workspace.

The UE 5.8.4 Development Editor target compiled and linked with MSVC 14.51 and Windows SDK 10.0.28000.0. The successful retry used `-NoUBA` following a stalled first attempt. The first complete Release preflight passed 12 checks, including the 53 Python and 38 Unreal automation tests, GCC and MSVC native suites, exact 72,000-state and 897-contact equivalence, preserved input checks, strict editor qualification, live PIE runtime checks, native visual comparison, the matched performance gate, and audible collision checks. Its fixed-1080p P99 was 8.8295 ms against the unchanged 10.8663 ms limit. The soak failed before launch because automatic engine discovery tried to recreate an existing report. The retry supplies the verified executable explicitly. See the [beta.2 checklist](V110_BETA2_ACCEPTANCE_CHECKLIST.md).

The explicit-engine Release retry passed the 12 pre-soak checks. Its default standalone session ended at 34.7 simulated seconds when the unchanged gate detected 0.109850 seconds of dropped time. Its final sample recorded zero out-of-bounds observations. The failed report and raw log remain under `Saved/Qualification/v110-beta2-release-explicit-engine`.

The isolated default soak retry passed at 1,830.888 wall seconds and 1,801.875 simulated seconds. It recorded all six faces, 31 resource samples, zero dropped time, zero out-of-bounds observations, and no audio-buffer warnings. The follow-up Release run uses the approved `--soak-evidence` path to revalidate these raw files and runs the customized and screensaver sessions fresh.

The follow-up run passed all 13 Release checks. Fixed-1080p P99 was 8.8713 ms against the unchanged 10.8663 ms gate. The customized run completed 1,832.942 wall seconds and 1,801.683 simulated seconds. It recorded 927 pair impacts and zero dropped time, rejected frames or steps, overlaps, out-of-bounds samples and audio-buffer warnings. The screensaver completed 1,803.086 wall seconds, 1,802.825 simulated seconds and 91 transitions. It recorded no failed transitions, dropped time, bounds violations, overlaps, collision-limit events or audio-buffer warnings.

The final source review ZIP passed temporary verification, fresh extraction and independent rechecking of all 1,157 manifest entries. Its receipt documents the one audited staging correction for a false positive in the credential scan. The qualified project source and historical receipt evidence were preserved.

## v1.1.0-beta.1 development verification

The offline profile passed Python, WAV, native, numerical equivalence and preservation checks. All 49 Python tests passed. GCC ran all six registered native workloads, including the multi-ball stress workload. The comparison against accepted v0.6.0 matched 72,000 simulation states and 897 collision events exactly. Preservation verified 21 previous archive and candidate payloads, all 440 MCP fixtures and 136 accepted runtime inputs.

The workspace editor compiled successfully using Unreal Engine 5.8.4. An independently staged Win64 Development build cooked and packaged successfully. The first Integration invocation overlapped the isolated cook and was rejected by the build prerequisite. The strict editor probe in that invocation also found no matching remote endpoint. Both failures remain in the original run report. The locally built cooked client independently verified 1080p manual activation, hidden controls, keyboard dismissal, paused scene restoration, five-second sequential transitions, a seven-second first-entry override, and the export of a custom playlist through the native F1 editor.

The first Release run passed strict editor qualification, all 38 Unreal automation tests, PIE, visual comparison, performance and audible collision checks before live stability testing. Fixed 1080p P99 was 9.1310 ms against the unchanged 10.8663 ms gate. The Release report recorded zero performance warnings or failures. Its separately owned default soak completed 1,833.447 wall seconds and 1,804.050 simulated seconds, with all six boundaries and zero dropped time, out-of-bounds samples and audio-buffer warnings. The parent Release run was stopped after review identified a gap in idle protection for focused Slate text. This evidence stays with the earlier revision. The corrected source requires its own Release result.

In the cooked client, the matched first ceiling event used 0.273843 gain during ordinary playback and 0.068461 in the 25% policy. Consecutive temporary 60 FPS intervals measured approximately 60.04 and 59.47 FPS using the log frame counters and wall timestamps. The configured idle and randomized playlist ran at 4K. Matching the paused original before and after dismissal found identical red-sphere image bounds at both resolutions.

The corrected Release passed its twelve pre-soak checks. Fixed 1080p P99 was 9.2255 ms, triggering the existing warning beneath the unchanged 10.8663 ms failure threshold. Fixed 4K P99 was 11.7531 ms and moving 1080p P99 was 9.4025 ms. The original measurement-window isolation remained enabled.

The corrected cooked client held a focused numeric edit and an unapplied draft beyond the five-second idle threshold at native 4K. It exercised a complete playlist round trip, including a duplicate with a fresh entry ID, reordering, deletion and a rejected missing reference that left the existing library byte-identical. Its Win64 executable SHA-256 was `a1a610a55cb6fd0169c0ebadd1890dc0ebb51bbfccbeaeaa023e571f7371b194`.

Windows reported the cursor hidden during the session and visible after dismissal. Twenty impacts submitted no voice in the muted run. The monitor test moved the game from the primary to an HP LP3065, then restored the primary at 1920 ? 1080. With a missing monitor, the 1920 ? 1080 fallback remained on the primary. In a separate test, an unconfirmed 1280 ? 720 preview reverted after its deadline. A confirmed 1280 ? 720 preview stayed active during the screensaver and restored 1920 ? 1080 after Escape. Neither temporary test changed the library. The transition MP4 decoded and visibly showed Modern Original, Color Spectrum and Metallic Showcase.

### Standalone startup isolation

The first full screensaver attempt recorded 0.019051 seconds of dropped time on the initial scene. Its startup log showed editor Python initialization scripts running after screensaver activation on frame zero. The standalone screensaver runner now uses Unreal's supported -DisablePython flag and verifies the engine's confirmation in the raw log. Normal project editor automation retains Python. The zero-drop acceptance criterion is unchanged. The parser also distinguishes runtime telemetry from the echoed startup flags.

The isolated screensaver smoke run passed at 143.523 seconds wall and 143.517 seconds simulated, with eight committed scenes and zero dropped time or audio-buffer warnings. The next Release attempt passed preflight, then stopped when the owned editor did not exit after the Windows close request. A scoped Slate close recovered that instance after confirming its PID, clean package state and stopped PIE. The harness now uses that close route and rechecks editor state on the execution tick. Both unsuccessful reports and raw evidence are retained.

### Verified beta.1 Release

The final Release run passed all 13 checks, including 50 Python tests, 38 Unreal automation cases and the compiled GCC and MSVC native suites. It verified exact agreement across 72,000 qualified original states and 897 collision events. Fixed 1080p P99 was 10.1128 ms against the unchanged 10.8663 ms failure threshold. Moving 1080p P99 was 10.0124 ms and fixed 4K P99 was 12.0074 ms. Performance warnings were recorded as 1080p-fixed FrameTime/p95_ms exceeds warning margin | 1080p-fixed FrameTime/p99_ms exceeds warning margin.

| Live case | Time | Outcome |
| --- | --- | --- |
| Modern Original | 1,834.480 s wall and 1,801.617 s simulated | The completed run from the same runtime was supplied through the existing default-soak evidence option. All six boundaries. No bounds violations, dropped time or audio-buffer warnings. |
| Customized four-ball | 1,833.086 s wall and 1,804.200 s simulated | Fresh. 930 pair impacts. All six boundaries. No bounds violations, rejected steps, overlaps, dropped time or audio-buffer warnings. |
| Factory Showcase screensaver | 1,801.605 s wall and 1,801.333 s simulated | Fresh. 91 committed scenes including the initial scene. All six boundaries. No failed transitions, bounds violations, overlaps, dropped time, collision limits or audio-buffer warnings. |

The screensaver recorded 31 process resource samples and 153 runtime observations. Its settled working set ranged from 3,533.9–3,594.5 MiB. Private commit ranged from 5,903.7–5,986.8 MiB. Process WDDM dedicated memory ranged from 2,483.6–2,510.5 MiB. The report recorded a peak of 6 voices at observation points and the same resource counts each time a scene returned.

## v1.1.0-alpha.7 development verification

The first offline profile passed all five checks, including preservation of 20 earlier archives and candidates and 440 MCP fixtures. GCC reproduced all 72,000 states and 897 collisions exactly. The current Python suite passed 47 tests. Independent alpha.6 acceptance is recorded separately without rewriting the accepted ZIP.

The initial Unreal compile found a pointer argument mismatch in the PNG writer. The corrected Editor and isolated cooked Win64 Development builds compiled. The first Unreal automation run then found three older test fixtures were still serializing current fields into historical library shapes, and a viewport fixture had the wrong Unreal object outer. Correcting those fixtures preserved strict historical validation; the next Unreal automation run passed all 32 cases. That run was marked stale at finalization because qualification source files changed during it. Its results and the initial failures remain in their separate run reports.

The first cooked F12 request exposed that the native game viewport broadcasts pixel data on the UGameViewportClient delegate. After correcting the subscription and rebuilding, the cooked Windows game produced a 1920 x 1080 clean PNG through F12. Desktop focus interruptions stopped two local scripted UI passes, and their partial observations do not establish the complete standalone review.

The first alpha.7 Release report completed with 11 PASS, one FAIL and one BLOCKED. The retained internal report is `Saved/Qualification/v110-alpha7-release/report.json` with SHA-256 `4ac9c281325daf2bd230ea7ff263adcbc43e34c9aea80e2495e8012569704946`. Its quality summary SHA-256 is `949631e36304f3ef82991c8597a135b2d997b74f9793dc084305032cab67da29`. Strict editor checks and all 32 Unreal automation cases passed. The live runtime test still expected legacy preference format 2 after migration, while alpha.7 writes format 3 with the new screenshot shortcut. The two required soaks were blocked at preflight. The packager rejected this report, and no candidate was promoted.

Visual comparison passed at both resolutions. Mean RGB scene distances were 0.3254 code values at 1080p and 0.2630 at 4K, with a P99 of two codes in both. The unchanged performance gate passed and reported a fixed-1080p P99 warning at 9.4105 ms. The complete 32-trial optional quality matrix and native captures are summarized in [Graphics Quality](GRAPHICS_QUALITY_PRESETS.md). Actual speaker-output verification passed, including the inherited synthesized profiles.

The corrected full PIE runtime profile passed on its own, including version-3 migration, legacy Christmas snapshot preservation and subsequent startup. Standalone evidence confirmed a clean F12 PNG, a native interface-inclusive PNG and JSON sidecar, a 15-second Quick benchmark and completed standard, multi-ball, audio, current-demo and graphics trial paths. JSON and CSV export succeeded. A later live display preview exposed an early-startup window baseline: timeout showed recovery feedback but left the preview size active. The corrective build re-reads the inherited native viewport before staging a preview and reports automatic render scale explicitly instead of 0%. The first observed behavior remains recorded in the review evidence.

A corrected cooked run held the 1280 x 720 preview for the confirmation window and recovered the prior 1920 x 1080 viewport. The explicit Revert action achieved the same output dimensions, and the working library was unchanged. The recovered window was repositioned within the selected monitor. The complete Extended benchmark option used a one-second custom interval and recorded 292 frames in 1.0031 seconds. Its JSON and CSV share a run identifier, agree on the frame count, and leave automatic internal scale unavailable numerically. The visible Cancel action returned to the same paused initial pose, simulation time zero and unchanged settings. The 15-second Quick run and the configured one-second paths exercised all seven profile choices.

The 4K cooked check saved clean and interface-inclusive native PNGs and rejected an output location that named an existing file. A captured sidecar recorded 3840 ? 2160 and interface inclusion. An initial attempt to apply render scale had been refused by Unreal's constructor-priority rules. After correction, 33 current Unreal automation cases passed, including a real registered CVar priority test. The final 1080p cooked benchmark measured 900 frames with the configured 60 FPS limit, VSync on and 75% internal scale. Native Keep Changes persisted the 1280 ? 720 window, and a secondary-monitor preview moved the window and automatically returned it to the primary monitor. The Windows close dialog preserved the unsaved Display draft on Cancel and allowed a deliberate Discard.

### Final Release qualification

The final current-revision Release passed all 13 checks. Its JSON report SHA-256 is `3d44674b54cf105dbe48d6c2b0b84390adfbf65dc80e3defffb6728673814e27`. Native tests ran with GCC and MSVC. Numerical comparison retained all 72,000 sampled states and 897 collision events exactly.

| Condition | Median frame | P95 frame | P99 frame | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1080p fixed | 8.3336 ms | 8.7151 ms | 9.4176 ms | 3.8384 ms |
| 1080p moving | 8.3336 ms | 9.0060 ms | 9.4820 ms | 3.9783 ms |
| 4K fixed | 10.9329 ms | 11.3903 ms | 11.6647 ms | 10.0305 ms |

The unchanged performance gate recorded one warning and no failures.

- 1080p-fixed FrameTime/p99_ms exceeds warning margin.

| Live soak | Wall-clock seconds | Simulated seconds | Bounds violations | Dropped seconds |
| --- | ---: | ---: | ---: | ---: |
| Modern Original | 1834.179 | 1801.250000 | 0 | 0 |
| Custom four-ball Follow Ball | 1835.325 | 1802.175000 | 0 | 0 |

Both live sessions registered all six boundaries and no audio-buffer warnings. The customized run recorded 928 sphere-pair impacts and 0 unresolved overlaps. It retained at most 204 trajectory samples, 20,864 bytes of history and 12 contact markers during the sampled windows. Its peak was 6 tracked audio voices.

The final 4K quality comparison produced the following frame medians from two 240-frame trials per cell at native internal scale.

| Scene | Low | Medium | High | Ultra |
| --- | ---: | ---: | ---: | ---: |
| Modern Original | 8.8433 ms | 9.2857 ms | 10.9664 ms | 11.0314 ms |
| Metallic Showcase | 9.0011 ms | 11.0923 ms | 12.4328 ms | 12.6845 ms |

## v1.1.0-alpha.6 development verification

The accepted alpha.5 archive matched its reviewed SHA-256 and has a separate technical acceptance receipt. Final alpha.6 verification passed 46 Python tests, authored WAV format checks, five native C++ programs under GCC, the exact 72,000-state and 897-collision comparison, and preservation of 19 historical archives and 440 MCP fixtures. Native audio policy also passed the targeted MSVC C++17 warnings-as-errors check. The current Editor target compiled and linked. A development editor run loaded a previous binary and timed out waiting for the new test. After rebuilding, the current editor passed 24 production automation cases, including the typed presentation preset, audio codec and visualization suites.

All 20 newly synthesized WAVs were validated and all matching cooked SoundWave assets saved using supported UE import. The import script completed successfully. The Editor commandlet process returned an error after reporting two unrelated GameFeatureData startup validation errors. The imported packages and original sound files were verified independently. The isolated Win64 Development cook later completed successfully.

Cooked tests used the same revised executable at 1920 x 1080 and 3840 x 2160. Both sessions loaded the three-ball laboratory, showed native trails and numerical telemetry, hit all six boundaries, submitted actual Bells pair voices and exited normally. Preview regression checking verified sequence zero and simulated time zero. Both sessions restored their exact initial local preferences. The 4K startup used manual scale 1.25 before loading the factory's scale 1.0.

Live preflight loaded the exact independently accepted v5 Christmas snapshot and kept the historical Original bank, scene, camera and settings. It advanced 84 single steps while paused, verified actual history and telemetry, then verified clear, reset and zero retained history after switching to Modern Original.

The initial per-ball recording logged the correct lower-ID Soft submission, but its only such pair impact did not match the recording. A repeated symmetric pair subsequently produced matched Soft but reached the walls simultaneously, so the audio grouping rule left the Metallic override without independent wall samples. The final fixture offsets the two head-on spheres together to separate wall contact times while retaining repeated pair impacts. The corrected preflight matched 8 of 12 Bells voices and 15 of 24 mixed voices, including four lower-ID Soft pair impacts. Median submission-to-recorded-output offsets were 60.15 ms and 57.06 ms. The waveform correlation threshold stayed at 0.90. Earlier observations remain in their separate qualification run folders; the production mixer and physical model were unchanged during the fixture corrections.

The first Release run passed its twelve pre-soak checks and completed the live Modern Original soak at 1,834.207 wall seconds and 1,804.850 simulated seconds. The following customized process loaded the legacy version-5 Follow Ball fixture. It was closed when live telemetry showed the educational history line was absent. The stopped run and its twelve passing checks are retained. The fixture-selection function now selects the version-6 educational/Bells configuration for alpha.6, with a regression checking both the alpha.5 and alpha.6 mappings. Only qualification and test tooling changed. The final Release uses the documented `--soak-evidence` path to revalidate the unchanged default runtime and records a fresh customized run. The first run measured fixed-1080p P99 at 9.0500 ms without performance warnings or failures. The corrected preflight passed 46 Python tests, five native programs under GCC and MSVC, and 24 Unreal tests. Its exact comparison again matched 72,000 original states and 897 analytical contacts. The per-profile loopback evidence and educational captures were recorded again for the corrected report.

The established Release profile passed all 13 checks. The unchanged performance gate recorded 0 warnings and 0 failures.

| Scenario | Median frame | P95 | P99 | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1080p fixed | 8.3335 ms | 8.7475 ms | 9.2288 ms | 3.8298 ms |
| 1080p moving | 8.3336 ms | 8.7987 ms | 9.2667 ms | 3.9486 ms |
| 4K fixed | 10.8376 ms | 11.3655 ms | 11.6880 ms | 9.9520 ms |

The optional configurations ran three matched 300-frame trials each on a four-ball room.

| Four-ball configuration | Median frame | P95 | P99 | Peak trajectory bytes |
| --- | ---: | ---: | ---: | ---: |
| disabled | 8.3336 ms | 8.5737 ms | 9.3710 ms | 0 |
| vectors | 8.3336 ms | 8.5762 ms | 9.2232 ms | 0 |
| trajectories | 8.3336 ms | 8.7415 ms | 9.4481 ms | 12,416 |
| laboratory | 8.3335 ms | 8.6533 ms | 9.5296 ms | 22,144 |
| laboratory-bells | 8.3336 ms | 8.8994 ms | 9.4428 ms | 22,144 |
| disabled-bells | 8.3335 ms | 8.6209 ms | 9.0416 ms | 0 |

Windows loopback timings include output and recording alignment.

| Audio scene | Matched audible voices | Submitted voices | Median output offset |
| --- | ---: | ---: | ---: |
| retro | 8 | 12 | 56.51 ms |
| soft | 8 | 12 | 58.54 ms |
| metallic | 8 | 12 | 54.87 ms |
| bells | 11 | 12 | 57.53 ms |
| silent | 0 | 0 | No submitted audio |
| override | 16 | 24 | 58.91 ms |

The revalidated default live run completed 1,834.207 wall seconds and 1,804.850000 simulated seconds. The customized four-ball run completed 1,830.185 wall seconds and 1,800.458333 simulated seconds with 925 pair impacts. Each run hit all six room boundaries and recorded zero bounds violations, dropped time or audio-buffer warnings. The customized run recorded zero overlaps or rejected steps and peaked at 6 observed voices. Peak sustained history was 204 sampled trajectory points, 20,864 allocated history bytes and 12 sampled markers.

Final Release, cooked desktop evidence and paired live soaks are tracked by the [alpha.6 checklist](V110_ALPHA6_ACCEPTANCE_CHECKLIST.md).

## v1.1.0-alpha.5 development verification

The candidate's first Release run uses the same matched comparison thresholds as alpha.4. The initial alpha.4 fixed-1080p P99 measured 10.8877 ms and crossed the existing threshold. The unchanged retry measured 10.8242 ms against the 8.3587 ms reference. Both historical measurements remain in the accepted evidence.

The alpha.5 run passed 41 Python tests, the five native programs under both GCC and MSVC, and 20 Unreal automation cases. Both native compilers reproduced all 72,000 original fixed-step states and all 897 contacts exactly. The Development Editor target compiled and the strict editor qualification passed 6 of 6 checks. The preservation probe verified 18 archives and historical candidates, 440 MCP fixtures and 65 accepted runtime inputs. The first alpha.5 comparison recorded fixed 1080p P99 values of 10.7427, 10.9560 and 11.1741 ms. The median of 10.9560 ms exceeded the unchanged gate. The corresponding median game-thread time was 9.43975 ms. Compared with the first retained alpha.4 run, median UI game-thread time rose from 5.48295 to 5.79155 ms, while the median GPU time rose from 3.80735 to 3.82545 ms. These counters identify UI as the largest observed increase. They do not isolate how much came from the new widget tree. The revised build defers camera widget construction until the first F1 open and detaches its tree while the panel is hidden without dropping edits.

The initial camera runtime probe compared Unreal Python transform strings. The revised probe directly measures location in centimeters and quaternion agreement. The initial visual probe encountered an unavailable PlayerController Python method. The revised probe enumerates actual Pawn actors through the engine's supported API. The fixed Modern Original images in the initial run were within the existing threshold at both resolutions, with a whole-scene P99 of 2 RGB codes at each resolution. The partial run recorded a fingerprint mismatch because source edits started before the stopped run finalized. Its measured first-build performance is retained as diagnostic evidence. The run is ineligible for release qualification or soak adoption.

The initial default soak was stopped by closing its owned game window after the performance gate failed. Both full stability tests are required on the revised candidate.

The revised portable Win64 Development client cooked successfully. Its verified runtime SHA-256 is 5cb7616d047345e649aaa1fa2c8321e467cd4c274b04448f3cb5caa6e9af3295. The native desktop tests covered 1920 x 1080 at scale 1.0 and 3840 x 2160 at scale 1.5. The 1080p Follow Ball session simulated 91.966667 seconds, recorded 38 sphere-pair impacts and hit all six room boundaries. The 4K Inspection session simulated 4.433333 seconds and recorded 3 pair impacts. Both ended normally with zero rejected steps, rejected frames, overlaps, bounds violations and dropped simulation time.

At a paused pose, orbit, pan and dolly changed the desktop captures by mean absolute RGB differences of 19.06, 18.52 and 12.18 codes. The 24-second 1080p video decoded with H.264 video and AAC loopback audio. Seven recorded sphere-pair contacts fell inside its captured wall-clock interval. The 4K inspection original is recorded by hash in the cooked runtime report, with a downsampled inspection view for compact review.
 See the [alpha.5 checklist](V110_ALPHA5_ACCEPTANCE_CHECKLIST.md).

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.


The revised runtime probe changed seven cameras without advancing the paused simulation. Returning to Original gave 0.0 cm position error and a quaternion dot product of 1.0. Actual PIE switched from Christmas Ornaments (six balls) to Metallic Showcase (three) and Modern Original (one), with no Pawn actors. The live Christmas export passed JSON schema version 5 validation.

The cooked client imported and loaded the portable Christmas snapshot. Its persisted record matched the export, and each of the six resolved spheres matched its embedded ball and material. The room, surface values, lighting, camera and settings also matched. Gameplay ran for 7.441667 simulated seconds after load with 11 pair impacts and all six boundaries. A live PIE probe completed twelve successive Christmas, Metallic and Modern Original switches with expected transient sphere, room and light counts at each switch. It preserved a Studio lighting snapshot while verifying the protected Christmas record still resolves to its original configuration. The probe also verified Follow Ball movement, settling into a paused view, a one-step target change and stationary envelope fallback after the tracked instance disappeared.


### Pre-correction performance disposition

The unchanged gate failed again. The three fixed-1080p trials measured P99 of 11.0056, 10.9793 and 11.7459 ms. Their median trial P99 of 11.0056 ms was 31.666% above the 8.3587 ms reference and 0.1393 ms above the approximately 10.8663 ms failure threshold. The accepted alpha.4 retry measured 10.8242 ms.

| Matched view | Median frame time | P95 | P99 | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1080p fixed | 9.5854 ms | 10.4302 ms | 11.0056 ms | 3.8084 ms |
| 1080p moving | 9.8456 ms | 10.5041 ms | 11.8831 ms | 3.9356 ms |
| 4K fixed | 10.8531 ms | 11.4884 ms | 12.0784 ms | 10.0023 ms |

Each view used three 300-frame trials. The revised Slate prepass median was 1.7393 ms versus 1.7965 ms in the first alpha.5 run. Game-thread UI time nevertheless increased from 5.7916 to 5.8402 ms and fixed-1080p P99 rose by 0.0496 ms. Against the accepted alpha.4 retry, the revised alpha.5 median fixed camera scope differed by 0.0002 ms and the aggregate tickables scope by 0.0016 ms. The available counters do not attribute the broader increase to advanced camera calculation. The lazy Slate tree reduced prepass time in this comparison and did not clear the gate. Raw comparison files from both runs are retained.

An independent workspace comparison against the frozen alpha.4 ZIP confirmed that the performance verdict and benchmark functions are unchanged. The soak runner, audio playback source and both mathematical solvers match the accepted files byte-for-byte.

That pre-correction revision did not qualify. No waiver was granted.

### Original live stability

The revised original demonstration ran continuously for 1,833.973 wall seconds and 1,804.375 simulated seconds. The first stable interval followed a startup wall-clock gap of approximately 29.5 seconds. Subsequent 30-second simulation samples stayed close to wall time. The final boundary totals were 370 left, 370 right, 203 front, 204 back, 776 floor and 777 ceiling. There were zero out-of-bounds samples, zero presentation error, zero dropped simulation seconds and no audio-buffer warnings. The run recorded 31 resource samples and reached a maximum of two simultaneously active voices.

The pre-correction Windows loopback matched 16 original impacts at median 55.159 ms and three sphere-pair impacts at median 60.469 ms. Timing includes audio output and recording. The Release four-ball Follow Ball session stopped after 1,417.369 wall seconds and 1,387.367 simulated seconds. It logged one mixer underrun at 06:24:04 local time on the accepted 512-frame Windows configuration. The release owner reported YouTube playing at the time. The log establishes concurrent timing and does not identify the cause of the underrun. The partial run had all six boundaries, 720 pair impacts, a valid advanced camera, zero overlaps, rejected steps or dropped simulation time, and zero bounds violations. The original failing evidence is retained.

### Same-fingerprint four-ball stability repeat

The separate repeat ran 1,837.420 wall seconds and 1,804.208333 simulated seconds. It used the identical room and Ball Set fixture, compiled runtime, Unreal executable and 512-frame callback setting. It hit all six boundaries and recorded 930 sphere-pair impacts, zero bounds violations, zero overlaps, zero rejected steps or frames, zero dropped time and zero audio-buffer warnings. The voice observation ranged from one to six. All 62 sampled camera states were valid. Positive camera update samples had a median of 20.1 microseconds and maximum of 122.7 microseconds. These are sampled costs.

The 31 resource observations gave settled working set from 3,816,030,208 to 3,845,275,648 bytes, private commit from 6,330,232,832 to 6,375,583,744 bytes, and WDDM process dedicated memory from 2,631,778,304 to 2,635,603,968 bytes. The repeat's hash-bound report is in Saved/Qualification/v110-alpha5-multi-soak-repeat/repeat-verification.json. The pre-correction Release report records 11 PASS and two FAIL. The repeat remains separate from that report. That revision was ineligible for packaging.



### Alpha.5 performance corrective pass

The preserved original reference is 8.3587 ms fixed-1080p P99. The unchanged gate is approximately 10.8663 ms. Alpha.4 initially measured 10.8877 ms and passed its retry at 10.8242 ms. The first two alpha.5 builds measured 10.9560 and 11.0056 ms. Their original reports and the prior interrupted and successful Follow Ball evidence are retained.

| Controlled fixed-1080p condition | P99 of each trial in ms | Median P99 |
| --- | --- | ---: |
| Alpha.4 matched, F1 hidden | 8.3451, 8.4079, 8.7612, 8.3578, 8.3743, 8.7685 | 8.3911 ms |
| Alpha.5 matched, F1 hidden | 8.5340, 8.6471, 8.4942, 8.3519, 8.3618, 8.5396 | 8.5141 ms |
| Alpha.4 matched, F1 open | 8.4587, 8.7177, 8.5493, 8.5654, 8.3775, 8.6488 | 8.5574 ms |
| Alpha.5 matched, F1 open | 8.3950, 8.4597, 9.0332, 9.0271, 8.7332, 8.5482 | 8.6407 ms |
| Alpha.4 matched, F1 reclosed | 8.3850, 8.3889, 8.3558, 8.3434, 8.6272, 8.8792 | 8.3870 ms |
| Alpha.5 matched, F1 reclosed | 8.5685, 8.8647, 8.9013, 8.7925, 8.4730, 8.7211 | 8.7568 ms |
| Alpha.5, 538 items, scan during capture | 12.3895, 11.1478, 12.6120 | 12.3895 ms |
| Same diagnostic, scan after capture | 9.2140, 9.3232, 8.9664 | 9.2140 ms |

The matched hidden trial ranges overlap, and their median frames both remained 8.3335 ms. The median of the six game-thread UI medians for hidden, open and reclosed F1 was 3.8753, 4.0705 and 3.9049 ms in alpha.4 and 3.8561, 4.0600 and 3.9412 ms in alpha.5. Alpha.5 had a higher reclosed P99, with overlap between the version ranges and a 0.0364 ms difference in that UI median. The broader historical gap did not reproduce in isolated copies. The supplemental corrective-performance.json records all matched and dense trials, scope measurements, the prior failure hashes and the complete final performance matrix. The dense-directory diagnostic isolated 302 discovery calls per trial, costing about 1.91 to 1.95 ms per frame. Post-capture discovery ran once. The traced Slate widget tick accounted for 2.204 ms of the difference, while the Boing world scope remained effectively unchanged. No additional application UI or camera optimization was justified by these results. Preset traversal, validation and serialization were reviewed at their explicit load, save and apply call sites. Fixed cameras do not run the advanced update, masks are installed only on a changed cutaway, and disabled diagnostics avoid formatting the statistics. The profiling did not isolate every submillisecond Slate attribute evaluation.

The old Classic footage failed the new pixel test with zero black matte coverage. The Cine Camera recomputed the generic aspect value from its filmback on every view. The corrected path uses the actual crop before field-of-view calculation and restores the original crop and focal length when returning to Original or Wide. The corrected native PIE captures passed at 1920 x 1080 and 3840 x 2160, and the Classic scene also passed with its native widescreen option. The cooked Win64 Development client independently reproduced both modes at 1920 x 1080. The 4:3 output had complete black coverage in both side samples. Native widescreen had none.

The first corrected Release performance probe passed on the matching hardware with no warnings. The three fixed-1080p trial P99 results were 8.4772, 8.7741 and 9.8169 ms. The median trial P99 was 20.3% lower than the pre-correction 11.0056 ms measurement and 4.97% above the unchanged reference.

| Current Release scenario | Median frame time | P95 | P99 | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1080p fixed | 8.3335 ms | 8.3481 ms | 8.7741 ms | 3.8341 ms |
| 1080p moving | 8.3337 ms | 8.9007 ms | 9.2568 ms | 3.9448 ms |
| 4K fixed | 10.9692 ms | 11.5746 ms | 11.7961 ms | 10.0871 ms |

The corrected revision passed all 13 Release checks. Both live sessions were fresh because the compiled camera change invalidated adoption of the earlier soaks. The Modern Original session ran 1,833.761 wall seconds and 1,804.566667 simulated seconds, with 31 resource samples and boundary counts of -X 370, +X 370, -Y 203, +Y 204, floor 777, ceiling 777. The four-ball Follow Ball session ran 1,832.983 wall seconds and 1,804.025000 simulated seconds. It recorded 930 ball-pair contacts and boundary counts of -X 1829, +X 1792, -Y 1847, +Y 1856, floor 4211, ceiling 762. Both sessions completed with zero bounds violations or dropped simulation time and no audio-buffer warnings. The four-ball run had zero rejected frames, rejected steps or overlaps. Its observed voice count reached 6.

The four-ball run collected 31 resource observations and 62 valid camera samples. The sampled camera median was 20.3 microseconds and the maximum was 165.8 microseconds. Settled process ranges were working set 3,820,126,208 to 3,849,363,456 bytes, private commit 6,322,122,752 to 6,350,540,800 bytes, wddm dedicated 2,632,478,720 to 2,633,674,752 bytes. Camera update costs were sampled at telemetry intervals. Fresh Windows loopback matched 16 original impacts and three pair impacts with respective medians of 57.7167 and 56.2558 ms for the full playback and recording path. The earlier Follow Ball underrun and the separate same-fingerprint successful repeat remain in their historical evidence.

The corrected Win64 Development runtime was checked at native 1080p and 4K with manual scales 1.0 and 1.5. The linked composition dialog and the exact six-ball Christmas snapshot import were reverified. The current 15-second native gameplay segment shows orbit, pan and dolly and contains stereo loopback plus six logged sphere-pair contacts. The later part of the raw recording contains a desktop overlay and stays outside the ZIP. The archived composition detail shows the full native dialog in a standard-size image.

An initial temporary source archive was rejected when its verifier encountered an encoding-corrupted copyright literal. The identity manifest retained its accepted value. The only fingerprinted change after the completed corrective Release run was restoring that literal in the packager. The original 13-pass report and its 611 evidence hashes are retained. The new Release report uses the existing single-soak adoption path for the hash-verified Modern Original run and measures another customized session. The original four-ball result remains independent historical evidence.

The final packaging-revision Release passed 13 of 13, with fresh compilation and gameplay, visual, audible and performance checks. The previous successful performance measurements remain part of the corrective history.

| Final source scenario | Median frame time | P95 | P99 | Median GPU |
| --- | ---: | ---: | ---: | ---: |
| 1080p fixed | 8.3335 ms | 8.3374 ms | 8.6728 ms | 3.8274 ms |
| 1080p moving | 8.3335 ms | 8.6009 ms | 9.0404 ms | 3.9748 ms |
| 4K fixed | 10.6267 ms | 11.2247 ms | 11.5437 ms | 9.7555 ms |

The three fixed-1080p trial P99 measurements were 8.6510, 8.7363, 8.6728 ms. Their median was 3.76% above the accepted 8.3587 ms reference. The threshold and matching-hardware comparison are unchanged. The report recorded 0 performance warnings.

The final report revalidated the original soak at 1,833.761 wall seconds and 1,804.566667 simulated seconds, preserving each of its four evidence hashes. The new Follow Ball session ran 1,839.551 wall seconds and 1,805.458333 simulated seconds, with 931 unique pair impacts and boundary counts of -X 1833, +X 1793, -Y 1848, +Y 1856, floor 4217, ceiling 764. There were zero bounds violations, rejected frames, rejected steps, overlaps, dropped time or audio-buffer warnings. The sampled active voice count peaked at 6.

The new Follow Ball run had 31 resource observations and 62 valid camera samples. Camera cost was 18.8 microseconds median and 97 maximum sampled. Settled process ranges were working set 3,798,503,424 to 3,831,930,880 bytes, private commit 6,312,419,328 to 6,351,405,056 bytes, wddm dedicated 2,630,672,384 to 2,632,925,184 bytes.

## v1.1.0-alpha.4 development verification

The alpha.3 archive matched the independently accepted SHA-256. Its workspace checklist records 27 PASS. A separate receipt records the extended four-ball live coverage and the 34.614 ms maximum native step in the archived 64-ball test.

The isolated offline profile passed Python, WAV, native GCC, exact 72,000-state and 897-event legacy comparison and preservation. Preservation covered 17 earlier ZIPs, all 440 MCP files and 57 protected runtime inputs. The initial integration probes reached all four stages, including Unreal automation and one-, four- and eight-ball custom geometry tests. That development run preceded the final Slate revision and recorded a fingerprint change. The current Release report provides the final evidence.

The actual 1080p input test used interface scale 0.75 with a four-ball 1,500 x 1,300 x 1,420 cm room. Changing width to 400 cm displayed a fit error and kept the original room. Cancel cleared the reset confirmation. Applying width 1,800 cm after confirmation changed the committed geometry and restarted playback. The 4K editor evidence uses the isolated Win64 Development cook and a 1.5 interface scale.

UE BuildCookRun compiled, cooked, staged and archived the portable Win64 Development project in 179.04 seconds. The actual cooked 4K client ran six colored ornaments and three festive lights. In 13.425 simulated seconds it recorded five pair impacts and zero bounds violations, overlaps, dropped time, or rejected work. That short check hit five room boundaries. The separate Release soak measures all six boundaries.

The final runtime matrix passed for actual 1, 4 and 8-ball gameplay in a 1,500 x 1,450 x 1,320 cm reflective room with three custom lights at 1080p. Each trial captured roughly 700 settled Slate frames under the existing cap and measured fixed-step scheduling and advancement through the native production Tick. Per-process memory includes the Unreal Editor and should not be read as a shipping-client footprint.

| Balls | Frame median (ms) | Frame P95 (ms) | Playback median (us) | Working set (GiB) | Private commit (GiB) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8.3231 | 9.0694 | 3.40 | 4.661 | 9.363 |
| 4 | 8.3291 | 9.0662 | 6.40 | 4.651 | 9.343 |
| 8 | 8.3274 | 9.0741 | 8.30 | 4.657 | 9.346 |

Normal/Wide complete-envelope clearances were 2.00/167.32 cm, 26.00/191.32 cm and 8.00/173.32 cm in count order. A seven-transition live matrix applied checkerboards, festive lighting, Metallic Ball Set, Reflective Studio, Original Room, Original Lighting and Modern Original. Applying a room retained the active balls. Returning to the original demonstration left zero custom room or lighting actors. The renderer reported Lumen hardware ray tracing enabled in all three short custom trials.

The final native 1080p Slate test moved the floor slider from 0.85 to 0.194268. Preview left the saved fraction at 0.85. Apply committed the new fraction. A subsequent red swatch applied the sRGB value #CA162F to the floor, with the other four surface values unchanged.

The visual matrix passed and was reviewed at native 1080p and 4K. It shows Modern Original, both checkerboard rooms, separately assigned faces, Solid Color, Chrome/Gold/Silver with Original Checkerboard in a reflective room, and six ornament colors under the festive lighting. Modern Original fixed-view mean RGB differences against the accepted reference were 0.291 at 1080p and 0.281 at 4K, with P99 of two RGB codes for both.

At a matched 1080p reflective-room pose, disabling Lumen scene reflections changed the sampled floor by 2.958 mean RGB codes and 14 at P99. Disabling hardware reflection rays changed it by 0.614 mean codes and 3 at P99. The shadow and reflection shapes are pose dependent. The sample includes all changes in the floor region. Median GPU time for the four-ball room was 4.426 ms at 1080p with the default reflections, 4.373 ms with hardware reflection rays disabled and 3.840 ms with scene reflections disabled. Those diagnostic timings are from 60, 150 and 150 frames respectively. The matched default 4K custom-room trial yielded a 13.030 ms frame median and 12.107 ms median GPU time.

The Modern Original standalone Unreal soak recorded 1,833.554 wall seconds and 1,802.325 simulated seconds. Counts in -X, +X, -Y, +Y, floor and ceiling order were 369, 370, 203, 204, 776 and 776. There were zero dropped seconds, bounds violations or audio buffer warnings. Live audio submissions ranged from one to two active voices and the run recorded 31 process samples.

The first current-runtime Release performance comparison retained a failure for fixed-1080p P99. Its three 300-frame trials recorded P99 of 10.5926, 10.8877 and 11.7301 ms. The median of those results was 30.256% above the 8.3587 ms reference and 0.021 ms above the existing 30% numerical threshold. All original performance evidence was preserved. The qualification kept both live soaks running so their evidence could be evaluated independently from the benchmark comparison.

Three native 1080p images captured about 0.89 seconds apart during the warm customized soak show the changing sphere positions, their wall and floor shadows, and the floor reflection of the near-floor checkerboard sphere. The capture wrote no temporary render or gameplay settings. These files and capture hashes are in the paired-soak evidence. The motion evidence is separate from the matched static Lumen comparison.

The separate customized standalone Unreal soak ran for 1,840.987 wall seconds and 1,805.483333 simulated seconds. It committed the 1,500 x 1,450 x 1,320 cm room at startup with six transient visual actors and three live lights. Four spheres produced 931 pair impacts in 1,379,400 candidate pair tests. Boundary hits in -X, +X, -Y, +Y, floor and ceiling order were 1,833, 1,793, 1,848, 1,856, 4,217 and 764. It recorded zero dropped time, out-of-bounds samples, unresolved overlaps, rejected frames, rejected steps and audio buffer warnings. The 31 process samples put settled working set at 3.538-3.568 GiB, private commit at 5.894-5.922 GiB and WDDM dedicated allocation at 2.450-2.451 GiB. The observed audio voice range was one to six at submission.

The paired-soak adoption check independently read both sessions' original logs and resource data. It verified the complete prior source inventory, exact editor module and Unreal executable hashes, and original report evidence. Two new Python regression cases reject changed runtime inputs and replaced evidence. The subsequent Release profile still evaluates visual quality, performance and all the other required checks independently.

The latest isolated cooked Win64 payload completed a 4K run after the slider and swatch changes. The room started with six ornaments, six custom visual actors and three lights. The native editor exercised light add, duplicate and remove, then changed the key light color in a draft. Its Preview changed the inspected room region by 30.248 mean RGB codes. Discard restored the lighting to within 0.400 mean codes at the same paused pose. The persisted arrangement contained the same three lights and original warm key before preview, during preview and after discard. Clean exit recorded 17.575 simulated seconds, five pair impacts and zero bounds violations, overlaps, dropped time or rejected work. The raw runtime log and executable checksum accompany the source candidate.

The final Release retry passed all 13 checks, including all 41 Python tests, both GCC and MSVC native suites, exact 72,000-state and 897-contact equivalence, Unreal compilation, automation, actual PIE and loopback audio. The runtime and asset fingerprints and compiled Unreal module/executable hashes matched the original paired-soak run. The unchanged gate passed with fixed-1080p P99 of 10.8242 ms, 29.496% above the reference and still a warning. Fixed 1080p median and P95 were 9.2912 and 10.2196 ms. Fixed 4K measured 10.7907 ms median, 11.8432 ms P99 and 9.958 ms median GPU time. The first failed comparison and its three raw fixed-1080p trials are retained in the adopted evidence. The final visual run measured Modern Original mean RGB differences of 0.300 and 0.263 at 1080p and 4K, with two codes at P99 for each. The final audible run matched 16 original submissions and three pair contacts, whose median submission-to-loopback offset was 60.200 ms.

## v1.1.0-alpha.3 development verification

The alpha.2 ZIP matched its independently accepted SHA-256 and remains frozen. The separate alpha.2 receipt records the external verification. The alpha.2 workspace checklist has 21 passing requirements.

Development Editor compiled. The isolated integration retry passed strict qualification, the existing control and preset suites, both Ball Set suites and real PIE fixture tests with independently assigned materials and both camera modes. A first integration attempt was interrupted when a second owned editor briefly became discoverable. Cleanup verified the original managed process was idle and closed only the owned editor.

The Release runtime matrix loaded four representative sets and a 64-ball stress scene. The stress scene measured 8.0 cm minimum normal camera clearance and 173.3 cm in Wide. Its short Slate tick sample measured 8.313 ms median on the qualification workstation. This sample includes the live editor workload and uses the existing frame cap. Repeated native factory changes presented 3 Metallic, 3 Checkerboard, 6 Ornaments, 3 Beach, 3 Metallic and finally zero transient actors for Factory Original. No previous actor remained tagged or visible after a switch. Each customized sphere had a private material instance.

A short live four-ball diagnostic recorded 30.633 simulated seconds, 17 sphere-pair contacts, all six boundaries and zero rejected steps, overlaps or out-of-bounds samples. It included first-run renderer warm-up and is not the timed Release soak. The first head-on contact in that fixture was logged at 0.345631068 s, consistent with a 356 cm initial gap and 1,030 cm/s closing speed. Native captures at 1080p and 4K confirm separate chrome, gold, silver and checkerboard surfaces and the Ball Set controls.

Matched Modern Original render differences averaged 0.334 RGB codes at 1080p and 0.263 at 4K, with two codes at P99 at both resolutions. On the RTX 4090 with driver 610.88, the fixed 4K trial measured 10.794 ms median, 11.370 ms P95 and 11.668 ms P99 frame time, with 9.892 ms median GPU time. The default performance gate passed and retained fixed-1080p P95 and P99 warnings at 9.862 and 10.191 ms. Those were 18.305% and 21.922% above the reference. The 4K frame median was 1.66% above its reference.

Windows WASAPI loopback matched 16 default boundary submissions and three pair event submissions. Median offsets from the Unreal voice submission to the recording were 56.746 ms for the default run and 60.169 ms for the joined pair events. Closely spaced pair submissions can overlap in the endpoint waveform. The original window-hook video produced an unchanged picture during the pair recording. It remains useful for its audio and timebase evidence. The separate 18-second 1080p desktop capture shows the four independently moving spheres and uses stereo 48 kHz WASAPI loopback. It contains 993 decoded video frames and 13 logged sphere-pair contacts, whose event IDs and positions on the video timeline are recorded. See `docs/evidence/run/multi-audible/gameplay-motion.mp4` and its sibling JSON in the source candidate.

UE BuildCookRun compiled and cooked a standalone Win64 Development application from an isolated copy using the established distribution transformation. A native startup and clean exit produced four sphere-pair contacts in 9.175 simulated seconds with all six boundaries hit, zero overlaps, zero dropped time and zero rejected work. The same cooked payload also ran Modern Original at native 4K with interface scale 1.5. It exited normally after 9.442 simulated seconds, all six boundaries hit and no dropped time or bounds violations. Original local preferences were restored. The separate 1080p native interface check opened via remapped F5 at 0.75 opacity and displayed the Windows unsaved-draft prompt. Applying an overlapping duplicate displayed a rejection and preserved the four applied IDs. Cancel returned to the running session. Discard cleared the draft, and the game then closed normally.

The fresh Modern Original live soak recorded 1,833.665 wall seconds and 1,804.308 simulated seconds. Hits in -X, +X, -Y, +Y, floor and ceiling order were 370, 370, 203, 204, 776 and 777. It recorded no dropped time, bounds violations or mixer buffer warnings. The run collected 31 process samples and observed a maximum of two active audio voices.

Fresh Release qualification passed 13 of 13 checks. Its separate four-ball live run measured 1,832.162 wall seconds and 1,802.592 simulated seconds. It performed 1,395,888 candidate pair tests and emitted 1,578 sphere-pair impacts. Hits in -X, +X, -Y, +Y, floor and ceiling order were 2,417, 2,406, 2,275, 2,271, 4,377 and 1,013. It recorded zero bounds violations, overlaps, dropped time, rejected steps, rejected frames and audio buffer warnings. There were 31 process samples and observed concurrency ranged from one to six voices at submission. The working set settled at 3.505-3.542 GiB, private commit at 5.862-5.902 GiB and per-process WDDM dedicated allocation at 2.450-2.451 GiB. See the [performance measurements](MULTI_BALL_PERFORMANCE.md) for comparison with Modern Original.

The native solver completed 216,000 steps each at 16, 32 and 64 balls on both GCC and MSVC. See the [simultaneous-contact results](SIMULTANEOUS_CONTACTS.md) for the native timing distribution, including a 64-ball 34.614 ms maximum host sample. That timing does not describe the Unreal render or audio workload.

## v1.1.0-alpha.2 development verification

The initial Integration profile completed editor compilation, the six strict checks, all seven Unreal automation groups and live PIE. PIE loaded all seven material paths and observed two analytical radius settings. The measured mesh radii were 121.919996 cm and 79.999998 cm. The analytical floor radiance parameter remained 38 for the original checkerboard and was zero for all six custom materials.

Matched factory comparisons were captured at 1920 ? 1080 with the authored pose and at 3840 ? 2160 with a translated, rotated 190 cm sphere. The 1080p median sampled RGB values for Chrome, Gold and Silver were (204, 204, 204), (215, 199, 151) and (210, 209, 207). Chrome's rectangular room-light edges were sharper than Silver's. The Beach Ball comparison showed three distinct colors at 1080p and four at the alternate pose, with the circular white cap visible at 4K. These metrics characterize those two scenes and hardware. The captures also show full descenders at native resolution and manual scales 0.75, 1.0 and 1.5.

The matched Modern Original comparison passed. Mean whole-frame differences were 0.300 and 0.269 RGB codes at 1080p and 4K, respectively. Whole-frame and floor P99 stayed at two codes at both resolutions. The Draft 2020-12 schema and six observed v1/v2 library, bundle or example documents also passed validation.

The native structural test rejected a 180 cm sphere with its center 50 cm above the floor. It accepted that diameter with the center at (?170, 0, 90) cm and reset to floor tangency. The following 5.217 simulated seconds recorded two floor hits, three side-wall hits and zero dropped time or out-of-bounds samples. Applying the seven material choices at a fixed pose did not record extra resets.

A Win64 Development cook from the active development workspace failed on the editor-plugin GameFeatureData Asset Manager rule. The established portable-source transformation disables the editor automation plugins. An isolated copy prepared with those transformations compiled, cooked, staged and archived in 124.51 seconds. The original workspace configuration remained intact. The actual cooked Development executable loaded all seven presets, saved and reloaded an independent matte snapshot, duplicated it and exported a portable bundle. A second cooked session imported the four ornament materials and exited normally. Both sessions used temporary preferences with byte-for-byte restoration afterward. The cooked Beach Ball screenshot at yaw ?90? shows the wrapped longitude boundary across the visible face. A separate cooked session previewed a red surface while the saved value remained blue. Apply saved red and Discard left that applied value intact after a second edit.

The current Release revision passed 37 Python tests, all native regression suites under GCC and MSVC, and the seven Unreal automation groups. GCC and MSVC matched all 72,000 states and 897 collision events against the accepted v0.6.0 reference. The preservation run verified 15 prior ZIP files, the three v1.0.0 records, 43 protected runtime inputs and all 440 MCP fixtures.

At fixed 4K the RTX 4090 measured 10.678 ms median frame time, 11.795 ms P99 and 9.823 ms median GPU time. The performance gate passed with fixed-1080p warnings at 9.706 ms P95 and 10.367 ms P99. Those are default-scene trials. Polished-metal runtime comparisons are visual. Windows loopback matched 16 collision sounds with a 57.61 ms median submission-to-recording offset, including the output and recording path.

The fresh Release profile passed 13 of 13 checks. Its continuous game soak ran for 1,832.965 wall seconds and 1,803.508 simulated seconds. Boundary hits were 370, 370, 203, 204, 776, 777 in negative X, positive X, negative Y, positive Y, floor and ceiling order. No dropped time, out-of-bounds samples or audio buffer warnings were recorded. The monitor collected 31 process samples. The settled working set was 3.413–3.434 GiB, private commit was 5.661–5.690 GiB and dedicated WDDM allocation was 2.317–2.318 GiB.

## v1.1.0-alpha.1 independent review corrections

The corrected Integration profile passed Unreal compilation, strict qualification, all five automation groups and live PIE. PresetReview exercised full-library and working exports, protected IDs, non-default links, dependent naming, Keep Existing, Replace, Import as New, cancellation, default remapping, stale previews and restore. Independent snapshots retained their previous gravity after an edit to the shared component.

In the native game, Export Library produced four named records and the selected physics default. Export Working Configuration produced one independent demonstration. Merge preview named the dependent Linked Review demonstration. The selected decisions added one copied record and retained four records on full restore. The linked editor changed Stage Physics to Alternate Physics and the loaded demonstration used 700 cm/s², while User Default Physics remained assigned.

Native Windows Close and Alt+F4 opened the same confirmation; Cancel left the pending field and current simulation active. Applying at the demonstration load prompt saved the 707 cm/s² working value and kept that configuration open. Discard Changes on a component load produced 360 cm/s². Cancel preserved the current values at the factory confirmation, and Discard Changes restored the 980 cm/s² factory state. Exit cancelled once, then discarded an unapplied edit and closed with 980 cm/s² still saved. Native Windows Close at 4K applied 900 cm/s² and exited with code zero.

The new captures retain the 34-unit control layout at native 1080p and 4K and at manual scales 0.75, 1 and 1.5. Independent Floor Reflection toggling affected 1,676 floor pixels by over eight RGB codes, compared with five pixels in an enabled repeat.

The first Release attempt exposed a stale preservation allowlist for the control header that now holds the native close delegate. The failed report and interrupted soak are retained. The revised check allowed that header and verified 14 prior archives, three v1.0.0 receipt and summary files, protected runtime inputs and all 440 MCP fixtures. The replacement Release run matched 72,000 states and 897 ordered contacts under GCC and MSVC.

The corrected Release visual comparisons measured 0.312 and 0.274 mean RGB codes at 1080p and 4K, respectively. Both whole-frame P99 values were two codes. The performance check passed with fixed-1080p warning values of 9.319 ms P95 and 9.867 ms P99. Fixed 4K measured 10.692 ms median and 11.585 ms P99. Windows loopback matched 16 analytical contacts at a median submission-to-recording offset of 54.70 ms.

The fresh `v110-alpha1-corrected-release` profile passed 13 of 13 checks. Its soak covered 1,833.654 wall seconds and 1,803.892 simulated seconds. The six boundary counts were 370, 370, 203, 204, 776 and 777 in negative X, positive X, negative Y, positive Y, floor and ceiling order. The run recorded zero out-of-bounds samples, zero dropped simulation time and no audio buffer warnings. The 31 process samples measured a settled working set of 3.41–3.46 GiB, private commit of 5.64–5.68 GiB and dedicated WDDM allocations of 2.315–2.317 GiB.

## v1.1.0-alpha.1 first candidate

Offline qualification passed the 35 Python regressions, the GCC solver, playback and collision-audio suites, and exact comparison of 72,000 states and 897 collisions. The preservation gate checked all 13 prior archive files, three v1.0.0 receipt and summary files, the accepted runtime inputs outside the alpha.1 edit scope and all 440 MCP fixtures. Unreal 5.8.4 compiled the Development Editor target. Integration passed strict qualification, four native automation groups and live PIE covering camera fit, playback, pause, audio preview and settings migration.

On native 1080p and 4K Windows game clients, the 34-unit action and entry layout retained complete descenders at manual scales 0.75, 1 and 1.5. The first draft layout still clipped short buttons because several rows split available space. Switching those rows to content-driven height corrected the observed clipping. The native walkthrough applied opacity 0.825, remapped reset to F5, and returned the ball from 132.80 pixels away to within 0.011 pixels of its reference centroid. Creating a demonstration, setting it as default and confirming a later load worked through the live F1 panel. The first Load action retained the modified working quality and displayed the warning.

The rendering walkthrough observed independent shadow and reflection toggles and cycled Low, Medium, High and Ultra. At a paused near-floor pose, switching off Floor Reflection changed 1,643 measured floor pixels by more than eight RGB codes in at least one channel. Comparing the enabled frame with a re-enabled repeat gave five such pixels. The floor tooltip explains the reflected sphere image and its distinction from the cast shadow. The authored shadow, reflection and Lumen behavior remains the same as v1.0.0.

Release fixed-pose captures had full-scene mean differences of 0.300 and 0.261 RGB codes at 1080p and 4K, with no region over two codes at P99. The performance gate passed and retained the fixed-1080p P99 warning at 9.457 ms. Fixed 4K measured 10.671 ms median and 11.599 ms P99. Windows loopback matched 16 analytical contacts, with a median submission-to-capture offset of 54.36 ms and a range of 50.03–61.03 ms. The measurement includes the Windows output and recording path.

The fresh `v110-alpha1-release` report passed all 13 checks. The native suites and exact state and collision comparison passed with both GCC and MSVC. The standalone Unreal soak measured 1,833.378 wall seconds and 1,804.233 simulated seconds. All six boundaries registered impacts. It recorded zero out-of-bounds samples, zero dropped time and no audio-buffer warnings. The 31 resource samples included settled working sets of about 3.42–3.46 GiB and approximately 2.32 GiB of process-dedicated GPU memory.

## v1.0.0 production review

The Win64 Shipping target compiled with UE 5.8.4 from clean portable source inputs. UAT completed the Win64 cook, stage, Pak and IoStore archive. The extracted Shipping game ran from a separate install directory at native 1920 × 1080 windowed and 3840 × 2160 fullscreen on Windows 11 Pro x64 build 26200, using an RTX 4090 and driver 610.88. The native game reported 192 Windows DPI. The reviewed viewport remained usable with the panel visible and hidden, and the walkthrough resized it to 1600 × 900. About showed version 1.0.0 and the Edward Teach Computing copyright.

The Shipping walkthrough exercised single-step, four playback rates, changed gravity, switched camera, applied all four rendering presets and toggled dynamic shadows and reflections. It remapped reset to F5, changed UI scale and opacity, verified first startup, legacy migration, malformed preference recovery, restart persistence and Restore Defaults, and exited through the interface with code 0. During the five-minute standalone desktop run, a diagnostic sample showed all six boundaries exercised and zero out-of-bounds samples. The default speaker capture recorded nonzero signed 16-bit stereo PCM at 48 kHz.

The exact Shipping process had no listening TCP sockets or UDP endpoints at the sampled inspection. UnrealPak inspection confirmed the Boing startup map, game DPI flag, disabled remote Python settings, absence of the Android File Server credential, version 1.0.0 and the 512-frame audio callback. See the [security scope](SECURITY.md).

The current Release profile passed 35 Python regressions, five native simulation suites, fixed-step playback and collision-audio tests with GCC and MSVC. Both compilers matched all 72,000 states and 897 ordered collisions against the accepted v0.6.0 numerical reference. The profile passed all six strict checks, Unreal automation and live control checks. The default and Wide camera views cleared the movement envelope by 2.00 cm and 167.32 cm, respectively. Live checks observed mute persistence, a guarded test preview and a voice for the front boundary when explicitly enabled.

At native 1080p and 4K, the fixed-pose captures differed from the accepted reference by 0.337 and 0.274 mean RGB codes, respectively. All reported region P99 differences were two codes. Manual review of the matched captures and amplified differences confirmed the room framing, grid, checkerboard and floor shadow. The real-time loopback matched 16 analytical impacts with submission-to-recording offsets of 48.33–63.99 ms and a 54.99 ms median. It confirmed default front-impact suppression. The measured offset includes the Windows output and recording path.

Fixed 4K frame time measured 10.647 ms median and 11.539 ms P99. Median GPU time was 9.754 ms. Fixed 1080p measured 8.334 ms median and 9.877 ms P99. The latter was 18.2% above the reference and 0.372 ms above the later v0.9.0 observation. The qualification warning persisted and the performance gate passed. The historical moving 1080p limitation remains documented.

The fresh `v100-release` run passed all 13 checks. Its continuous Unreal game soak measured 1,838.210 wall seconds and 1,804.892 simulated seconds. Boundary totals were 370, 370, 203, 204, 777 and 777 in −X, +X, −Y, +Y, floor and ceiling order. It recorded zero out-of-bounds samples, zero dropped simulation time and no audio-buffer warnings. The 31 resource samples included settled working set of 3.41–3.43 GiB and process-specific WDDM dedicated allocations of 2.32 GiB. The Release run did not adopt a historical soak.

The verified Windows bootstrapper launched the exact extracted Shipping executable. On the completed desktop probe the checkerboard centroid moved 0.02 px while paused and 235.38 px after resume. Test Sound loopback peaks were 3,109 PCM counts at the default volume, one count while muted and 1,102 at a master-volume setting of 0.283. The game closed with exit code zero.

The Windows Sandbox guest identified Windows 11 Enterprise x64 build 26100, found no development tools, and reported a virtual RTX 4090 adapter (10.0.26100.1150) and a 3840 × 2160 Remote Display Adapter (10.0.26100.9711). CIM listed no audio endpoint. Two attempts returned `0x80370106`. In recovered sessions the signed Microsoft Visual C++ x64 14.52.37029 installer stalled, including from guest-local storage while applying `vcRuntimeMinimum_x64.msi`. The prerequisite failure prevented a clean standard-user Shipping launch, DirectX capability measurement and guest audio and DPI verification.

The exact source ZIP passed a separate Linux extraction, which reproduced the distribution fingerprint and reconstructed the development fingerprint. A fresh Windows extraction compiled the Development Editor target and passed both Quick checks. Unreal opened `L_Boing` by default. The owned PIE session displayed the F1 control panel, showed a 400.29 px checkerboard displacement in successive running captures, and recorded 48 kHz stereo loopback with a peak of 3,259 PCM counts. PIE stopped and the editor exited with code zero. In the Release audio evidence, matched +X wall events had left/right peak ratios of 1.34–1.53, while −X wall events measured 0.69–0.72.

In a separate Shipping run, switching the Windows default output from the Klipsch speakers to the NVIDIA monitor endpoint and back produced loopback peaks of 3,258, 3,232 and 4,172 PCM counts. The same game process stayed active, closed with exit code zero and left the original default output selected. This exercise covers that device pair on the workstation.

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
