# v1.1.0-alpha.6 acceptance checklist

Reread after context compaction. Statuses are PASS, FAIL, BLOCKED, NOT TESTED and WAIVED. WAIVED requires explicit release-owner authorization.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record independent alpha.5 technical acceptance and preserve the exact accepted archive. | PASS | Verified frozen alpha.5 SHA-256 and recorded the independent decision. |
| A02 | Preserve prior archives, 440 MCP fixtures, old performance results and unchanged gates. | PASS | Offline verified 19 accepted or historical archives and all 440 MCP fixtures. Alpha.5 benchmark thresholds and the post-window discovery block match the accepted archive. |
| A03 | Preserve solver numerical reference, geometry, cameras, rendering, preset behavior and Windows 512-frame callback. | PASS | Offline verified 65 protected inputs, unchanged mixer callback and exact 72,000 states plus 897 collision events under GCC. Modern Original defaults are also covered by Unreal automation. |
| V01 | Use actual simulation observations with no live-state mutations and no default Modern Original overhead. | PASS | Release verified the default visual comparison and zero disabled allocation. Mathematics matched the exact saved numerical reference. |
| V02 | Draw selected bounded actual history with configurable duration, frequency, color, width and reset. | PASS | Live native captures and controlled steps verified bounded actual history, separate trajectory controls and clear/reset. Both long runs retained the original solver. |
| V03 | Draw identifiable bounded single and multiple-ball predictions from copied states. | PASS | Production automation stepped copied solvers while preserving original state. Native captures show visually distinct dashed predictions. |
| V04 | Show velocity, angular velocity, gravity, collision normal and impulse vectors with configurable scales and colors. | PASS | Native 1080p and 4K vector captures and production unit/projection tests passed. |
| V05 | Show stable-identity contacts, boundaries, analytical velocities, impulse, bounded recent history and marker lifetime. | PASS | Production contact identity, contact conversion, lifetime and capacity checks passed. Native collision views and long-run marker measurements passed. |
| V06 | Compute SI translational, potential, mechanical, rotational and momentum telemetry per ball and aggregate. | PASS | Production SI conversion tests passed and native energy views show per-ball and aggregate results. |
| V07 | Expose usable 1080p and 4K categorized Visualization and Physics Telemetry controls. | PASS | Both cooked native viewports showed operational collapsible controls and optional physics telemetry. |
| V08 | Integrate protected Visualization presets, working edits, links, snapshots, defaults and portable transfer. | PASS | Production automation verified factory protection, independent defaults, linked values and portable snapshots. |
| S01 | Expose expanded protected Audio profiles and reusable per-impact gain, sound, pitch, distance, threshold and voice settings. | PASS | Production audio codec and policy tests passed. Actual Windows output verified all supported banks. |
| S02 | Generate original reproducible Classic Retro, Soft, Metallic and Bells sounds with established provenance and finite envelopes. | PASS | 20 original authored WAVs and SoundWaves. PCM format, envelope, normalization, source hashes and matching UE assets verified. Three original WAVs and SoundWaves preserved exactly. |
| S03 | Support ball definition and instance audio override inheritance, deterministic pairs and bounded deduplicated voices. | PASS | Standalone and actual loopback verified bounded unique contacts, inherited and per-instance settings, and lower stable ID routing. |
| S04 | Expose operational Audio and per-ball controls, per-impact previews, defaults and remappable mute. | PASS | Cooked Audio controls and previews observed at both native resolutions. Normal mute and settings lifecycle passed. |
| S05 | Verify playback lifecycle, all rates, swaps, reset, single step, exit and no obsolete audio. | PASS | Release runtime, motion, reset, audio traces, explicit rates and both live stability checks passed. |
| D01 | Preserve exact Modern Original, integrate Retro, Bells, Metallic and Physics Laboratory appropriately. | PASS | PIE verified all six protected demos and Modern Original matched references. Classic Retro, Bells and Metallic were acoustically qualified. |
| D02 | Verify updated Christmas and legacy snapshot imports and modular linked/snapshot behavior. | PASS | Live Christmas export carries Bells. Validated a genuine independently accepted v5 Christmas snapshot in current PIE. |
| D03 | Preserve PRESET-001 through PRESET-005 and migrate v5 while retaining custom records, choices and defaults. | PASS | Production migration and transfer automation passed, including stable named references and preserved historical explicit choices. |
| T01 | Add production behavioral tests for numerical visualization, serialization, audio policy, dependencies and migration. | PASS | 46 Python regressions, production standalone audio coverage and 24 development Unreal automation cases passed, including typed profiles, visualization math/history, linked transfer and snapshots. |
| T02 | Run complete Python, native, Unreal automation and exact 72,000-state/897-contact comparison. | PASS | Complete Release passed Python, native, current Unreal automation and the exact accepted simulation comparison. |
| L01 | Compile and run Unreal PIE and cooked Win64, with authentic 1080p/4K overlay and control captures. | PASS | Current Development Editor and isolated cooked Win64 verified. Release contains ten native educational captures. |
| L02 | Capture actual audible gameplay and verify profiles, overrides and collision timing through Windows output. | PASS | Windows synchronized loopback matched actual impact output, every new audible bank, deliberate Silent and mixed overrides. |
| P01 | Measure disabled/basic/trails/full/multiple-ball overhead, history memory, voice bounds and clean lifecycle. | PASS | Three 300-frame educational trials per condition recorded CPU/GPU/frame times and history allocation; custom long run retained bounded resources. |
| Q01 | Qualify Release with established performance thresholds and isolated benchmark capture. | PASS | Release passed 13 of 13 with unchanged performance criteria. Fixed 1080p P99 was 9.2288 ms. |
| Q02 | Verify the 30-minute live Modern Original soak. | PASS | Validated the unchanged runtime's default soak at 1834.207 wall and 1804.850000 simulated seconds with zero out-of-bounds, dropped time and mixer warnings. |
| Q03 | Verify a 30-minute customized multi-ball overlay and audio soak with original and failed evidence retained. | PASS | Fresh custom live run reached 1830.185 wall and 1800.458333 simulated seconds, 925 pair contacts and zero instability. |
| N01 | Document visualization, physical assumptions, audio synthesis, overrides, schema, migration and current limits. | PASS | Requested guides describe equations, audio provenance, inheritance, preset migration, numerical limits and observed tradeoffs. |
| Z01 | Stage, extract, verify and promote the candidate ZIP with evidence and the portable Christmas example. | PASS | Temporary archive verification, promotion and fresh extraction passed with 994 manifest entries. |
| Z02 | Independent technical acceptance of the frozen alpha.6 candidate. | PASS | Release-owner independent technical acceptance recorded in the separate technical receipt for the unchanged archive. |

## Implementation plan

1. [x] Exercise reusable profiles and reference transfer through production preset tests. Keep legacy audio preferences and diagnostics decoding intact. Add explicit typed profiles to schema version 6.
2. [x] Implement bounded visualization using live observation capture, copied numerical prediction and lightweight viewport presentation. Keep the default overlay disabled.
3. [x] Extend audio routing through the existing dispatcher and create original source WAVs and supported Unreal assets. Keep global mute and the qualified Original path.
4. [x] Integrate working edits, named presets, per-ball overrides, factory demonstrations and optional telemetry in collapsed Slate sections. Preserve immutable factory values and PRESET-001 through PRESET-005.
5. [x] Exercise current Editor and cooked builds, authentic visual and recorded audible evidence, bounded resource behavior and Release with two live soaks. Verify the temporary archive before promotion and pause for independent review.

At staging: 28 PASS, 0 FAIL, 1 BLOCKED, 1 NOT TESTED, 0 WAIVED. The post-staging receipt records temporary verification and promotion.

After local verification: 29 PASS, 0 FAIL, 1 BLOCKED, 0 NOT TESTED, 0 WAIVED.

After independent technical acceptance: 30 PASS, 0 FAIL, 0 BLOCKED, 0 NOT TESTED, 0 WAIVED.
