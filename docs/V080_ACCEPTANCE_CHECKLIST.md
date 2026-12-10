# v0.8.0 acceptance checklist

PASS denotes executed, successful verification. FAIL denotes observed failure. BLOCKED identifies a missing prerequisite. NOT TESTED indicates unexecuted work. WAIVED requires explicit release authority and retained original evidence. The v0.4.0 L03 and L04 waivers retain their original status and evidence.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Read applicable project instructions and architecture. Create checklist before implementation. | PASS | Global, shared and project instructions, handoff, TODO and architecture reviewed. |
| A02 | Preserve seven accepted releases and all 440 MCP fixtures. | PASS | Offline preservation matched seven accepted archive digests and all 440 fixture packages. |
| A03 | Preserve accepted application, renderer, physics, settings and 512-frame mixer. | PASS | Offline preservation verified approved runtime and asset digests and normalized configuration. WAV test verified 512 frames. |
| Q01 | Discover and select tests and seven named profiles. Resolve prerequisites and dependencies. | PASS | --list and unit tests observed profile discovery, selection and dependency expansion. |
| Q02 | Progress, timeouts, structured failure, partial reports, unique names and exit codes. | PASS | Unit fixtures exercised failing commands, timeout, duplicate output rejection, reports and exit statuses. |
| Q03 | Record execution status separately from explicit waivers and reject unresolved release checks. | PASS | Current unmet states and unauthorized waivers reject the release. The historical waiver record preserves the original authority. |
| O01 | Run Python, sphere, material, archive and performance analyzer regressions. | PASS | Offline unittest discovery exercised Python, sphere and material, analysis and archive tests. |
| O02 | Compile and run native simulation, playback and collision audio. Record observed toolchains. | PASS | Standalone native simulation, playback and collision-audio suites passed with GCC and MSVC. |
| O03 | Run exact 72,000-state and 897-collision comparison against v0.6.0. | PASS | Exact comparison matched 72,000 states and 897 events against accepted v0.6.0 with both compilers. |
| I01 | Compile UE target and verify selected project, startup and strict qualification. | PASS | UE fresh compiler run and Integration build, project-scoped startup and all six strict checks passed. |
| I02 | Unreal automation, owned PIE lifecycle, pawn-free gameplay, cameras, controls and reset. | PASS | Three UE automation tests passed. Owned floating PIE confirmed no pawn, both camera envelopes, pause, fixed step and reset. |
| I03 | Live settings migration and persistence, audio and default restoration. | PASS | Version-1 preferences migrated, mute persisted through restart, and the original settings were restored. |
| V01 | Fixed-pose 1080p and 4K captures, deterministic settings and temporal settling. | PASS | The live Visual profile captured both exact native dimensions with fixed pose, Ultra and controlled settling. |
| V02 | Accepted reference comparison, regions, thresholds, difference images and manual appearance assessment. | PASS | The Release views matched 1080p and 4K thresholds and were manually inspected alongside their references and amplified differences. Review tied to exact PNG hashes. |
| L01 | WAV, asset readiness, event policy, mute, front boundary, rates and settings. | PASS | GCC and MSVC audio policy tests, three live SoundWaves and four measured PIE playback rates passed. A real enabled front submission was logged. |
| L02 | Supported real loopback, waveform, event timing and separate scope of audible proof. | PASS | Windows output matched 16 collision voices across floor, wall and ceiling in the Performance profile. Waveform and timing are retained. |
| P01 | Repeated matched 1080p, 4K, interface, CPU/GPU and audio timings. | PASS | 21 matched native CSV trials measured fixed and moving throughput, frame tails, GPU/CPU and visible interface/audio conditions. |
| P02 | Hardware-aware thresholds, variability and preservation of known 1080p moving P99 limitation. | PASS | Documented hardware-aware bands were exercised on the matching RTX 4090 workstation. The accepted 1080p moving P99 remains the moving reference. |
| S01 | Continuous live default soak â‰¥30 minutes with wall/simulation duration, resources and reset. | PASS | An exclusive run measured 1,803.536 wall seconds, 1,802.858333 simulated seconds and 31 resource samples. Reset passed in owned PIE. |
| S02 | All boundaries, zero bounds failures and unexplained drops, voice cleanup and buffer warnings. | PASS | All six hits, zero dropped time, zero out-of-bounds samples and zero audio warnings. Observed active voices returned to one after overlap and peaked at two. |
| F01 | Safe critical failure, partial preservation, owned cleanup and diagnostic restoration. | PASS | Failed early Integration stopped its owned PIE and editor; retries used new run paths and preserved original preferences. |
| E01 | Organized run IDs, version/environment provenance, evidence checksums and external inventory. | PASS | Observed run reports include unique paths, version and hardware evidence, and SHA-256 inventory. The package indexes external evidence. |
| G01 | Promotion gate verifies complete current evidence, identity and authorized outcomes. | PASS | Negative promotion rejected the failed report. Positive dry staging verified the complete current Release report and exact-hash manual review. |
| G02 | Temporary ZIP, extraction, integrity, manifest, sizes and digests before promotion. | PASS | Temporary ZIP passed CRC, extraction, manifest coverage, identity and all size and digest checks. |
| T01 | Framework regressions cover profiles, selection, dependencies, missing prerequisites, subprocesses and timeout. | PASS | Regression fixtures cover dependency scheduling, missing compiler, bad child command, timeout and selection. |
| T02 | Framework regressions cover reports, duplicate protection, waivers, cleanup and negative release gate. | PASS | Regression fixtures verify report preservation, cleanup, tampering, unauthorized waiver and negative promotion. |
| T03 | Execute every profile and complete Release qualification. | PASS | The seven profiles were exercised for v0.8.0. A new Release run after TEST-080-001 passed all 13 checks for the corrected fingerprint and validated the retained live soak through `--soak-evidence`. |
| T04 | Correct TEST-080-001 and verify subprocess fixture reliability. | PASS | A 10-second default and explicit 0.3-second timeout for the delayed child passed all 28 tests in six Windows runs, including a 0.75-second startup delay, and three Ubuntu runs under WSL. |
| D01 | Deliver requested documentation and reproduce profiles and human steps. | PASS | Eight requested documents and applicable development and release workflows are documented. |
| Z01 | Complete v0.8.0 archive, published identity and independent review pause. | PASS | Verified temporary candidate staged for promotion. Published identity and verification are recorded in the release receipt. |

**Totals** 30 PASS, 0 FAIL, 0 BLOCKED, 0 NOT TESTED and 0 new WAIVED. The v0.4.0 L03 and L04 waivers retain their original authorization and evidence.
