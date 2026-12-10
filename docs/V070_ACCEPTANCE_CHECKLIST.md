# v0.7.0 performance acceptance checklist

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

PASS requires observed evidence. FAIL means an executed check failed. BLOCKED identifies the missing dependency. NOT TESTED marks pending verification. WAIVED requires explicit release authority approval.

The release authority accepted v0.6.0 and authorized v0.7.0. The accepted v0.6.0 SHA-256 is `529002da94664342944c634d0aaab8c9c8cb7d4871c8df2e289b0bd1587c0efd`.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Read global, shared Unreal, project, handoff and architecture instructions | PASS | Read applicable instructions and the rendering, audio and gameplay architecture. |
| A02 | Create and maintain this checklist before implementation and reread after compaction | PASS | Created before optimization or instrumentation changes. |
| A03 | Verify and preserve all six accepted archives | PASS | All six approved SHA-256 digests observed. The preservation report also verifies accepted asset bytes and 440 MCP fixtures. |
| A04 | Reconcile the full submitted release requirements | PASS | Received and incorporated sections 7–17 before optimization. |
| B01 | Record CPU and configuration, system memory, GPU and driver, Unreal build and graphics API | PASS | Environment JSON records i9-13900K, installed and visible RAM, Windows build, RTX 4090 driver, UE changelist and DX12 SM6. |
| B02 | Record rendering configuration, frame limit, VSync and internal scale | PASS | Observed initial console values and explicit per-trial resolution, scaling, caps, synchronization and Ultra settings. |
| B03 | Record output device and format and audio mixer configuration | PASS | WASAPI Klipsch endpoint, 48 kHz stereo, callback size, queue, worker count and engine voice limit recorded. |
| B04 | Run repeated accepted-build measurements at 1920 × 1080 | PASS | Accepted 1080p baseline, three 300-frame captures at each explicit pacing setting. |
| B05 | Run repeated accepted-build measurements at 3840 × 2160 | PASS | Accepted native 4K baseline, three 300-frame captures at each explicit pacing setting. |
| B06 | Use a repeatable camera, matched pose or playback and settling conditions | PASS | Recorded fixed pose, camera and settling conditions for the repeated baseline. |
| B07 | Measure capped and uncapped conditions where practical and compare like for like | PASS | Matched explicit 120 and zero cap conditions. PIE remains near 120 FPS at 1080p, as documented. |
| P01 | Investigate game, render and RHI execution using Unreal Insights and timing evidence | PASS | Accepted and candidate Insights threads and timer exports captured GameThread, RenderThread and RHIThread. |
| P02 | Investigate GPU passes, Lumen, virtual shadow maps, reflections, post-processing and temporal upscaling | PASS | Matched baseline GPU CSV and Insights scopes include Lumen, VSM, TSR, reflections and post-processing. |
| P03 | Investigate Slate, collision audio event processing and mixer execution | PASS | Slate timing captured in CSV and named project audio work and mixer commands captured in Insights. |
| P04 | Identify actual CPU-bound and GPU-bound conditions before implementation | PASS | Accepted 4K GPU-limited and 1080p preview-paced behavior observed before production changes. |
| R01 | Evaluate 4K throughput, frame-time consistency and attributable rendering costs | PASS | Three matched trials per cap plus GPU isolation runs measured throughput, tails and pass costs. |
| R02 | Preserve the accepted default appearance, render resolution, internal scale and quality | PASS | Authored Ultra config and assets preserved. Matched 4K Ultra review showed 0.273-code mean RGB difference. |
| R03 | Record measurable Low, Medium, High and Ultra differences | PASS | Three 4K trials each for Low, Medium, High and Ultra, with measured quality values. |
| R04 | Document quality tradeoffs with matched evidence for any optional preset changes | PASS | Matched native screenshots and pass screening document the rejected renderer alternatives and retained presets. |
| G01 | Preserve simulation accuracy, analytical collisions and fixed-step playback | PASS | Exact 72,000-state and 897-event comparison against accepted v0.6.0. Standalone GCC regressions passed. |
| G02 | Preserve geometry, checkerboard, dimensions, boundaries and the camera envelope | PASS | Accepted content hashes matched. Live probe verified positive clearance for the pawn-free authored camera. |
| G03 | Preserve pawn-free gameplay, demonstration controls, persistent preferences and collision audio | PASS | Live pawn-free envelope and controls, settings migration/persistence, and audible analytical impacts verified. |
| G04 | Keep implementation focused on evidence-backed performance, resource efficiency and responsiveness | PASS | Retained measured callback improvement and profiling scopes. Rendering and solver alternatives reviewed. |
| R05 | Keep the existing Ultra configuration available | PASS | Ultra renderer config, preset mapping and content retained. Initial observed quality is Ultra. |
| AL01 | Separate collision dispatch, frame scheduling and mixer submission where practical | PASS | Candidate dispatch records show 27 same-frame submissions. Documentation separates sim, observation and output clocks. |
| AL02 | Measure Unreal buffer format, callback and Windows output/recording-path latency | PASS | Recorded the Windows mixer and endpoint configuration, loopback clock alignment and matched PCM samples. |
| AL03 | Evaluate latency improvements without underruns, clipping or broken playback | PASS | Correlated loopback preserved peak level without clipping. No buffer warnings in over 30 minutes. |
| AL04 | State exploratory target result and hardware, clock and OS limitations | PASS | Candidate 58.82 ms median. The exploratory target remains unmet and is documented with measurement limits. |
| A05 | Measure event selection, collision collection, submission and mixer CPU where available | PASS | Candidate Insights and GCC observer benchmark cover game-thread policy, collision collection, submission and available mixer timers. |
| A06 | Measure voice concurrency, drops, cleanup and preloaded audio readiness | PASS | Before first impact all three waves were resident. Two maximum voices observed, eligible events were delivered and idle checks returned to zero. |
| A07 | Preserve sound character, spatial behavior and audio defaults | PASS | Settings and all six audio source and asset files matched. Compared PCM peaks were identical. |
| S01 | Measure production advancement, observation, playback, presentation and telemetry | PASS | Named Insights scopes measured actual playback, collision observation, presentation and telemetry. |
| S02 | Repeat exact 72,000-state comparison with v0.6.0 and preserve numerical behavior | PASS | Exact ten-minute source comparison matched 72,000 states and all fields of 897 events. |
| M01 | Record working set, private commit, board and process GPU allocation where available | PASS | Per-PID process and WDDM counters are collected separately from NVIDIA board-wide memory. |
| M02 | Measure audio and interface resources and explain allocation scope | PASS | Recorded SoundWave object and PCM sizes, named RHI allocations, aggregate interface resources and Slate workload. |
| M03 | Exercise repeated PIE lifecycle, reset, panel, presets and audio toggles | PASS | Repeated PIE restarts, reset, native panel open/close, render preset and audio enable/disable actions sampled. |
| M04 | Complete at least 30 minutes continuous default gameplay with periodic samples | PASS | 1,851.32 wall seconds and 1,851.383 simulated seconds with 33 resource samples. |
| I01 | Measure hidden, visible, diagnostics and Audio-section UI states | PASS | Three 300-frame 4K trials each for hidden, visible, diagnostics and Audio section. |
| I02 | Preserve responsive controls, DPI, settings persistence and avoid unjustified UI changes | PASS | Native controls, default settings, both resolutions and persistence verified. UI implementation retained. |
| W01 | Carry forward original L03/L04 waivers without reclassification | PASS | Original rendering decisions and waived measurements remain in the v0.4.0 checklist and evidence. |
| E01 | Compare retained changes in matched conditions and report absolute, relative, P95/P99 and samples | PASS | Matched median, P95/P99, trial counts and absolute and percentage deltas, including a fresh 1080p motion retest. |
| E02 | Document tested and rejected options and observed variability | PASS | Comparison documents 4K timing variability, rejected profiler alternatives and excluded unfocused recordings. |
| T01 | Rerun Python, native, playback, collision-audio and Unreal automation | PASS | 19 Python, five GCC simulation suites, playback and collision-audio tests, and three UE automation tests passed. |
| T02 | Compile, verify automatic startup, camera envelope and pawn-free gameplay | PASS | Full UE Development Editor compile/link, automatic Boing startup, no pawn and both camera envelopes verified. |
| T03 | Verify settings migration/persistence, sound timing and reset | PASS | Version-1 load and save as version 2, restart persistence, Restore Defaults, exact step/reset and correlated audio verified. |
| T04 | Verify all six impacts, zero out of bounds, MCP integrity and strict qualification | PASS | All six boundaries, zero out-of-bounds samples, 440 MCP fixture digests and strict qualification passed. |
| D01 | Add six performance and audio docs and update applicable documentation | PASS | All requested current performance documents and applicable release notes updated. |
| Z01 | Stage complete code/assets, current testing, performance, memory, audio and visual evidence | PASS | Current source, screenshots, performance trials, resource snapshots, qualification and recorded audiovisual evidence staged. |
| Z02 | Document external evidence with SHA-256 and avoid large duplicate traces | PASS | Raw traces and renderer isolation images indexed with byte sizes and SHA-256. Timing exports included. |
| Z03 | Verify the temporary archive before promotion and record the promoted identity | PASS | Temporary ZIP passed CRC, manifest, extraction, evidence and path checks. The packaging receipt records the promoted identity. |
| Z04 | Review checklist and pause for independent review before v0.8.0 | PASS | Reviewed the complete checklist for independent v0.7.0 review. |

Baseline evidence uses the accepted v0.6.0 project. Experimental profiles must record their differences and use the same resolution, camera and timing conditions as their matched controls. Establish the baseline and actual bottlenecks before changing implementation.

**Totals** 51 PASS, 0 FAIL, 0 BLOCKED, 0 NOT TESTED and 0 WAIVED. The v0.4.0 L03 and L04 waivers remain in their original checklist.
