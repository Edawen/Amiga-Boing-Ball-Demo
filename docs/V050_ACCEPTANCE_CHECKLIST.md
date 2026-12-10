# v0.5.0 acceptance checklist

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

PASS requires observed evidence. FAIL records an executed check that failed. BLOCKED identifies an external dependency preventing verification. NOT TESTED marks pending verification. WAIVED requires explicit release authority approval for an unmet requirement.

The release authority independently accepted v0.4.0 and authorized v0.5.0. The accepted baseline archive SHA-256 is `1b36c6c55fce4177cd3030e8b35aa2a42e8e1d5df0720e7045b31723180cb5dd`.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Read global, shared Unreal, and project instructions | PASS | Read global Codex AGENTS.md, shared Unreal AGENTS.md and project AGENTS.md. |
| A02 | Read handoff, roadmap and architecture | PASS | Read HANDOFF, TODO, gameplay and rendering architecture. |
| A03 | Verify and preserve four accepted ZIPs | PASS | Verified all four published digests before edits and before packaging. |
| A04 | Create checklist before implementation and reread after compaction | PASS | This checklist precedes source changes. |
| P01 | Pause without elapsed-time accumulation | PASS | Native test discarded 30 seconds of paused wall time. Live Slate Pause held the displayed clock across repeated reads. |
| P02 | Resume and retain the fixed-step remainder | PASS | The native test resumes a half-step remainder exactly. Live playback resumed through the Space binding. |
| P03 | Reset configured position, velocity, orientation, timer and impacts | PASS | The playback test restored initial position, configured velocity, orientation, time and impacts. Live Reset logged the initial state. |
| P04 | Advance one fixed step while paused | PASS | Live Step advanced from 183.016667 to 183.025000 seconds while paused. The native test rejects step while playing. |
| P05 | Support four playback speeds and fixed-step collision timing | PASS | The native test verified each rate over the same real-time input. A live 2× selection persisted and ran on the next PIE start. |
| S01 | Configure and validate gravity | PASS | Live zero gravity applied and reset the clock. A malformed entry retained the earlier preferences and run. |
| S02 | Configure and validate restitution | PASS | Live entered restitution 0.6 and reset. Native tests cover zero restitution and reject 1.01. |
| S03 | Configure and validate initial linear velocity | PASS | Live applied initial velocity (100, 200, 300) cm/s. Native validation rejected a component above 5000 cm/s. |
| S04 | Configure and validate angular velocity and rotation | PASS | Live applied angular velocity (0.1, 0.2, 0.3) rad/s, separately disabled rotation, and rejected non-finite spin in native tests. |
| S05 | Define reset requirements and boundary behavior | PASS | Documented zero gravity, zero restitution, disabled rotation, finite ranges and atomic apply/reset behavior. |
| S06 | Preserve default solver parameters and solver source | PASS | Both solver files, the accepted map and sanitized renderer configuration match the v0.4.0 archive. |
| C01 | Preserve accepted default camera | PASS | Live frustum probe preserved the authored centered view and measured 390.781201 cm horizontal and 2.000002 cm vertical clearance. |
| C02 | Provide useful envelope-safe alternate camera | PASS | The Wide button moved the fitted camera from Y −2157.348 to −2632.348 cm on the same optical axis. Axial retreat increases clearance on every frustum side. |
| C03 | Preserve pawn-free gameplay | PASS | Live gameplay probe found BoingGameMode, PlayerController_0, BoingCamera and zero Pawns. |
| R01 | Toggle dynamic shadows | PASS | The live control switched the key's shadow flag to false. Restore Defaults returned the authored flag. |
| R02 | Toggle floor reflection contribution | PASS | The live control changed the dynamic floor radiance from 38 to 0. Restore Defaults returned 38. |
| R03 | Map Low, Medium, High and Ultra presets | PASS | Live volume readings verified Low 0.5/0.5, Medium 1/0.75, High 2/1, Ultra 4/2, supported by native automation. |
| R04 | Restore accepted rendering as default and document restart behavior | PASS | Fresh default PIE matched authored shadows, reflection strength, 4/2 Lumen overrides and camera. All menu options apply live. |
| R05 | Provide performance statistics visibility | PASS | F2 showed and hid the live overlay. Captured a native-resolution diagnostic frame. |
| R06 | Carry forward v0.4.0 rendering waivers | PASS | The v0.4.0 checklist and benchmarks retain L03/L04 waivers. Optional future optimization remains scheduled for v0.7.0. |
| D01 | Measure FPS and frame time | PASS | The live overlay measured approximately 120.0 FPS and 8.34 ms mean frame time at the frozen 1080p pose. |
| D02 | Report available measured GPU time | PASS | The live RHI reported about 3.63 ms GPU frame time at 1080p. Zero or unavailable RHI timing is explicitly labeled unavailable. |
| D03 | Display simulation time, position and velocities | PASS | The diagnostic display at reset reported 0.000 s, position (0, 0, 400), velocity (400, 220, 1200) and spin (0.9, 1.7, 0.45) in their stated units. |
| D04 | Report six contacts and out-of-bounds samples | PASS | The frozen reset overlay displayed all six zeroed impact counters and zero outside. The ten-minute log independently recorded hits at all six boundaries. |
| D05 | Display preset and limit update frequency | PASS | The cached diagnostics display Ultra and refreshes only while enabled, at a quarter-second interval. |
| U01 | Provide hideable grouped native interface | PASS | Slate UI tree and exact 1080p/4K visible and hidden captures show the five control groups, About and the close button. |
| U02 | Label fields, units and current values | PASS | Inspected Unreal Slate labels and current values, including physics units and current camera, speed and preset. |
| U03 | Provide sliders, numeric entry and validation feedback | PASS | Native editable numeric fields, manual scale and opacity sliders, and invalid-number feedback exercised in PIE. |
| U04 | Provide automatic DPI and manual scale | PASS | Exact 1080p/4K final captures show the corrected inherited automatic DPI. Live manual scaling was saved at 1.125. |
| U05 | Provide opacity and accessible scrolling | PASS | The final panel has an opacity-controlled backing. Live scrolled to About and clicked Restore Defaults. The opacity slider saved approximately 0.825. |
| U06 | Verify hidden simulation behavior | PASS | Hidden live screenshots show no overlay. The solver advanced past 148 seconds after hiding the panel. |
| U07 | Read identity manifest and display About version and copyright | PASS | Live Slate exposed Amiga Boing 0.5.0, Edward Teach Computing and Copyright © 2026 Edward Teach Computing. All rights reserved. |
| I01 | Support configurable F1, Space, R, F2 and Escape | PASS | Live F1, Space, R, F2 and Escape worked. Remapped Show/Hide to F3 and operated it in both directions before restoring defaults. |
| I02 | Check existing editor and Unreal shortcuts | PASS | Checked DefaultInput and scoped unmodified shortcuts to the focused PIE viewport. Escape closed the panel. F11 remains a project binding. |
| I03 | Suppress shortcuts during text entry | PASS | Sent R with the gravity textbox focused. Paused clock and position were unchanged. |
| F01 | Persist versioned settings and bindings | PASS | Saved version 1 JSON, restarted PIE and observed custom gravity, rotation, 2× speed, Low profile, shadow/reflection flags, appearance and diagnostics. |
| F02 | Validate loaded settings and handle missing, malformed and unsupported values | PASS | Unreal automation verified missing file, malformed JSON, unknown version, invalid shortcut rejection and factory fallback. |
| F03 | Provide Restore Defaults | PASS | Live Restore Defaults persisted the factory snapshot, reset the run, and restored the default camera and renderer. |
| F04 | Exclude transient simulation state | PASS | The codec contains preferences only. PIE restart restored the initial run and kept saved controls. |
| T01 | Retain existing regression suites | PASS | All 14 existing Python tests and five native GCC simulation suites passed. The standalone run reproduced 600 seconds and 72,000 samples. |
| T02 | Test playback and reset behavior | PASS | The standalone Boing playback regression executable passed all timing, pause, step, reset and boundary assertions. |
| T03 | Test validation, settings round-trip and fallback | PASS | Boing.Controls.Preferences passed actual codec, file I/O, validation and recovery tests. |
| T04 | Test Restore Defaults, presets and input handling | PASS | Both Boing.Controls editor automation cases passed. Input lookup, preset mapping, default restoration and save/reload exercised production code. |
| V01 | Compile Unreal Win64 Development Editor | PASS | Unreal Build Tool compiled and linked the Win64 Development Editor target successfully on the release build. |
| V02 | Verify automatic startup and pawn-free gameplay | PASS | Fresh UE 5.8.4 startup loaded the clean 13-actor Boing map. Live probe verified zero Pawns. |
| V03 | Inspect visible and hidden 1080p and 4K interface | PASS | Inspected paired screenshots of visible and hidden live gameplay at native 1920 × 1080 and 3840 × 2160. |
| V04 | Exercise playback, parameter, camera and renderer controls | PASS | PIE verified live Pause, Step, Reset, rate selection, all parameter fields, both cameras, all presets and both renderer switches. Native timing tests exercised all four rates. |
| V05 | Verify diagnostics, input, visibility and DPI | PASS | Inspected the exact-resolution visible, hidden and diagnostic frames. Verified shortcut focus suppression, live F3 remapping, manual settings and native 4K DPI. |
| V06 | Verify session persistence and Restore Defaults | PASS | Changed settings survived a clean PIE restart. Restore Defaults recovered the authored renderer and initial parameters. |
| V07 | Verify ten-minute default run, six boundaries and zero out of bounds | PASS | Release build ran continuously for 623.35 simulated seconds and 625.103 wall seconds. All six impacts were positive, with zero out of bounds and 0 cm maximum error in 74,066 presentations. |
| V08 | Verify MCP fixtures and strict qualification | PASS | All 440 MCP fixture digests matched. Strict UE Remote CLI qualification passed 6/6 with PIE stopped. |
| V09 | Measure interface overhead and capture screenshots | PASS | Each performance condition sampled 300 frames. At the same 4K pose, the panel added 0.053 ms median GPU time and 0.030 ms median total frame time. Captured and inspected both resolutions. |
| Z01 | Complete source, configuration, content, documentation and evidence | PASS | The verify-only archive included current source, config, content, documentation, build and qualification evidence, and visible/hidden gameplay plus diagnostics captures. |
| Z02 | Verify temporary archive, extraction and regenerated manifest | PASS | Temporary dry run and promotion both verified CRC, manifest and fresh extraction. Post-promotion verification checked all 191 manifest entries and 48 PNGs. |
| Z03 | Report archive identity and all outstanding checklist items | PASS | Published releases/Amiga-Boing-v0.5.0.zip with 192 members and 183,601,777 bytes. SHA-256 718e84d3aabe178bd102cdc3c0ed5428a06ae327399409ea0ff83838a04e1541. The post-promotion receipt confirmed all 60 checklist rows are PASS. |
| Z04 | Preserve releases and pause before v0.6.0 | PASS | All four accepted SHA-256 digests were verified. Work pauses for independent v0.5.0 review before any audio or v0.6.0 activity. |

## Implementation and verification order

1. Exercise the new fixed-step playback and validation API in a native test before connecting it to the world.
2. Add versioned settings, rendering profiles and their behavioral tests.
3. Connect the Boing-only runtime adapter, view selection, input, telemetry and native Slate panel.
4. Compile, verify the real gameplay paths, capture both resolutions, complete the long run and qualify.
5. Package and verify a temporary archive, record its identity and pause for independent review.
