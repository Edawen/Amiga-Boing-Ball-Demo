# v0.6.0 audio acceptance checklist

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

PASS requires observed evidence. FAIL records an executed check that failed. BLOCKED names the dependency preventing verification. NOT TESTED marks pending verification. WAIVED requires explicit release authority approval.

The independent v0.5.0 release acceptance authorizes v0.6.0. The accepted ZIP digest is `718e84d3aabe178bd102cdc3c0ed5428a06ae327399409ea0ff83838a04e1541`.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Read global, shared Unreal, project, handoff and architecture instructions | PASS | Read global, shared Unreal, project, HANDOFF, TODO and the runtime architecture. |
| A02 | Create and maintain checklist before implementation and reread after compaction | PASS | Created this checklist before implementation. Revisit after compaction. |
| A03 | Verify and preserve all five accepted releases | PASS | Observed all five accepted hashes. |
| B01 | Use actual analytical contacts and keep the solver Unreal-independent | PASS | The native solver observes its existing successful analytical roots, without Unreal dependencies. |
| B02 | Expose time, boundary, center, surface contact, incoming and outgoing normal speed | PASS | GCC verified precise timestamps, face IDs, exact surface points and incoming/outgoing normal speeds. |
| B03 | Handle multiple contacts, simultaneous corners and rejected solve intervals | PASS | Native suite covered two contacts per axis in one interval, simultaneous corners, and empty observations on invalid advance. |
| B04 | Preserve qualified numerical behavior, assets, camera, renderer, controls and pawn-free gameplay | PASS | Matched all 72,000 accepted v0.5.0 states exactly with 897 observations enabled. Accepted map, GameMode, base content and sanitized DefaultEngine settings matched their archive. |
| S01 | Create original resonant floor, wall and ceiling sounds without music | PASS | Generated three original signed PCM samples and imported them as separate Unreal SoundWaves. Recorded floor, wall and ceiling waveforms match the source files. |
| S02 | Make indoor sound balance, front behavior and voice duration appropriate | PASS | Windows loopback peaks below 0.12 full scale. Default front was silent and observed voice overlap stayed bounded. |
| S03 | Document synthesis, waveform, envelope, filtering, sample format, reproduction and rights | PASS | SOUND_SYNTHESIS documents modal frequencies, filtered noise, normalized gain, format, generation and copyright provenance. |
| P01 | Dispatch one eligible sound per impact or corner group, with no repeated render duplicates | PASS | The standalone case rejects repeated batches and selects two sounds from two simultaneous three-plane groups. The live recording has 17 unique matched voice indices. |
| P02 | Map gain to incoming velocity and place spatial voices at contact points | PASS | Native gain tests and actual PIE waveforms show velocity-scaled gain and directional channel differences for opposite walls. |
| P03 | Control near-simultaneous events, concurrency and queue size | PASS | Native selection discards duplicates and groups coincident impacts. Unreal caps live voices at six with no deferred queue. |
| P04 | Document timing and pitch policy | PASS | The audio architecture and collision event docs record per-frame dispatch, fixed pitch, and measured endpoint latency. |
| P05 | Verify pause, resume, single-step and reset audio | PASS | Live paused tests each advanced 16 physical steps. The exact 0.100-second wall and opted-in front crossings each started one sound, with no repeats during the paused frames. Resume, reset and voice handling were exercised. |
| P06 | Verify all four playback rates and physics changes | PASS | Native replay tests verified event timing at all four rates. Live selected rates measured 0.249×, 0.498×, 0.996× and 1.991×. Zero gravity and restitution 0.5 applied through the normal UI. |
| P07 | Verify PIE teardown and restart | PASS | Stopped PIE with the audio adapter in use. Restart began an independent simulation with the persisted preferences and new event numbering. |
| U01 | Add Audio section, enable switch, master level, bounce level, spatial and front toggles | PASS | Live Audio panel exercised all four switches and both saved gain sliders. |
| U02 | Add test sound, Restore Audio Defaults and configurable mute key | PASS | Actual test preview emitted one floor voice. F4 muted, disabled audio suppressed playback, F6 remapping worked and defaults restored F4. |
| U03 | Preserve DPI, opacity and usable layout at 1080p and 4K | PASS | Inspected final Audio screenshots at 1080p and 4K using the existing scroll container, DPI and opacity. |
| F01 | Migrate v0.5 settings and bindings | PASS | Unreal audio settings automation verified v1 migration including a pre-existing F4 binding. |
| F02 | Validate audio settings, version and malformed data | PASS | Automation verified invalid and missing audio fields recover factory audio, preserve valid earlier preferences, and reject invalid committed gain. |
| F03 | Persist audio settings and restore factory defaults | PASS | Live version-2 preferences retained both gains, spatial and front switches after PIE restart. Audio-only and global Restore Defaults both passed. |
| F04 | Exclude transient voice and event state | PASS | Version 2 JSON contains user values and key names only. Voices and event sequence consumption are world-local. |
| T01 | Retain and rerun existing native, playback and Python tests | PASS | 14 Python regressions, five native simulation suites and the standalone playback behavioral tests passed. |
| T02 | Test analytical collision times, boundaries, contacts and velocities | PASS | GCC production collision tests verified exact event timestamps, axes, points and velocities. |
| T03 | Test multiple and simultaneous events and no duplicates | PASS | Native policy tests verified all six contacts, corner selection, failed interval rejection and replay suppression. |
| T04 | Test gain, filtering, pause, reset and all rates | PASS | Native playback exercised all rates, skipped paused advances, cleared the batch on reset and distinguished steps with and without impacts. |
| T05 | Test persistence, migration, bad audio fields and defaults | PASS | Unreal Boing.Controls AudioSettings, Preferences, and PresentationPolicy succeeded. |
| V01 | Compile Unreal Win64 Development Editor and verify automatic startup and no pawns | PASS | Win64 Development Editor compiled on UE 5.8.4. Startup loaded L_Boing and the real PIE envelope probe found zero pawns. |
| V02 | Verify audible floor, wall and ceiling sounds, optional front and spatial audio | PASS | The default video and actual Windows speaker recording verified floor, walls, ceiling and default-silent front. A paused opt-in front impact emitted a 2D voice. |
| V03 | Verify volume, mute, test tone, persistence and Restore Defaults | PASS | Live gain 0.25 preview, mute and enable suppression, remappable mute, persisted settings and both restore operations verified. |
| V04 | Verify playback controls, rates and settings in actual PIE | PASS | Live rates, pause, single-step, reset and physics edits verified. The settled test traces show newly sounded contacts only. |
| V05 | Inspect 1080p and 4K Audio UI | PASS | Inspected paired native-resolution audio-panel images at 1920×1080 and 3840×2160. |
| V06 | Complete ten-minute default live run, six boundaries and zero out of bounds | PASS | 611.383 simulated seconds, 612.902 wall seconds, 72,300 presentations, six boundaries exercised, zero out-of-bounds poses and zero position error. |
| V07 | Verify MCP fixture integrity and strict qualification | PASS | All 440 fixture hashes matched. Current strict qualification passed all six checks with PIE stopped. |
| V08 | Capture representative real gameplay video and synchronized audio timing evidence | PASS | Captured and inspected a 1920 × 1080 gameplay video with 48 kHz Windows stereo loopback, an aligned waveform and 17 unique submissions matched to actual audio. |
| V09 | Measure preliminary audio and simulation overhead | PASS | Measured two 300-frame enabled/muted profiles and separate nine-batch solver observer benchmark. Median total frame times were 8.3335 and 8.3334 ms. |
| Z01 | Maintain requested and existing docs, correct Known Issues heading and preserve waivers | PASS | Added all requested audio docs. Updated applicable existing docs, corrected Known Issues heading and retained v0.4.0 waivers. |
| Z02 | Stage complete source, original audio assets, evidence, screenshots and audio video | PASS | Verify-only stage included current code, generated PCM WAVs, imported SoundWaves, current qualification, regressions, soak, audio control screenshots, real gameplay video and timed audio evidence. |
| Z03 | Verify temporary archive and generated manifest before promotion | PASS | Temporary and promoted ZIPs passed CRC, safe paths, manifest and extraction checks. Independent post-promotion read verified all 227 manifest entries and 49 PNGs. |
| Z04 | Report published archive identity and every outstanding item | PASS | Published releases/Amiga-Boing-v0.6.0.zip with 228 members and 185,179,441 bytes. SHA-256 529002da94664342944c634d0aaab8c9c8cb7d4871c8df2e289b0bd1587c0efd. The published verification receipt confirms 43 PASS. |
| Z05 | Pause for independent review before v0.7.0 | PASS | Reverified all five accepted archive hashes after promotion. Work pauses for independent v0.6.0 review before v0.7.0. |

## Implementation order

1. Add native collision event tests, expose exact solver events and verify unchanged state.
2. Implement the local audio policy, synthesize original assets and extend the interface and settings codec.
3. Compile and verify actual playback, capture synced video and audio, and complete the default run.
4. Recheck the five accepted releases, verify a temporary package and pause after promotion.
