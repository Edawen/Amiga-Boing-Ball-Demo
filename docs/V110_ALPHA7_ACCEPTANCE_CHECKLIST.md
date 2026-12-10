# v1.1.0-alpha.7 acceptance checklist

Reread after context compaction. Statuses are PASS, FAIL, BLOCKED, NOT TESTED and WAIVED. WAIVED requires explicit release-owner authorization.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record alpha.6 acceptance in a separate receipt and bring its workspace checklist to 30 PASS. | PASS | The frozen archive digest matches the independent decision. The separate receipt records the submitted evidence counts. |
| A02 | Preserve accepted archives, 440 MCP fixtures and historical evidence. | PASS | Offline qualification verified 20 prior archives and candidates and all 440 MCP fixtures. |
| A03 | Preserve solvers, audio, rendering, cameras, presets, F1 and exact Modern Original behavior. | PASS | The numerical reference is exact. Native matched Modern Original visual comparisons passed at both resolutions, and existing preset and presentation automation passed. |
| B01 | Provide Quick, Standard, Extended, multi-ball, graphics, audio and current demonstration benchmarks with validated durations. | PASS | The Win64 Development client completed all seven profiles. Quick used its 15-second default; the longer and comparative workflows also ran with an explicit 1-second custom duration. |
| B02 | Collect available live metrics, mark unavailable metrics and compute documented FPS and percentiles. | PASS | Recorded real frame, GPU, game and render timings and simulation and voice counters. Automatic internal scale was null in JSON and blank in CSV. |
| B03 | Present results and export portable JSON and CSV with unique names after sampling. | PASS | Win64 exported machine-readable JSON and CSV, and Unreal tests verified repeat exports use distinct paths. |
| B04 | Restore temporary benchmark state after completion, cancellation, failure and exit while protecting unsaved edits. | PASS | The cooked client returned to the paused initial pose following completed and cancelled runs. The underlying working-library bytes remained identical. |
| S01 | Capture native clean and interface-inclusive PNGs, optional metadata and demo name, using configurable directory and remappable shortcut. | PASS | Win64 saved clean and interface-inclusive 1080p PNGs, including a verified metadata sidecar. F12 triggered the clean request. |
| S02 | Validate capture, prevent overlapping requests, preserve runtime state and report errors. | PASS | Production ownership, failure and atomic publication tests passed. Cooked native capture rejected a file as an output directory and retained its settings. |
| D01 | Discover available modes and support appropriate resolution, window mode, VSync, cap, rendering scale and aspect controls. | PASS | Verified native Windows mode discovery, two attached monitors, physical viewport changes, 4:3, VSync, a measured 60 FPS cap and a configured 75% internal scale. |
| D02 | Confirm, keep and revert disruptive changes, with timeout and safe startup fallback. | PASS | Timed and manual rollback returned the actual viewport from 1280 x 720 to its previous 1920 x 1080 after refreshing the native checkpoint. The earlier failed rollback remains recorded. |
| D03 | Activate reusable Display profiles with factory protection, CRUD, defaults, links, snapshots and transfer. | PASS | Production DisplayPresets automation verified named transfer, factory protection, defaults, links and snapshots. |
| D04 | Migrate alpha.6 and retain requested values across unsupported-mode fallback. | PASS | Production planning and migration tests passed for unsupported local modes and legacy v6 display inheritance. |
| G01 | Implement and explain differentiated Low, Medium, High and Ultra while preserving factory Ultra and independently controlled scale. | PASS | Unreal tested the authored Ultra restoration and observed four production mappings at the same native screen percentage. |
| G02 | Perform multiple matched 1080p and 4K quality and performance trials including custom metallic multi-ball scenes and lights. | PASS | Completed 32 matched 240-frame trials across Modern Original and Metallic Showcase, two sizes and four quality profiles. Native stills and differences were inspected. |
| G03 | Explain Dynamic Shadows and the distinct original and custom floor reflection contributions. | PASS | The Graphics Quality section distinguishes eligible dynamic shadows, the original analytical floor reflection and custom floor clear-coat. |
| F01 | Provide accessible categorized F1 tools at 1080p and 4K with existing accessibility and protection behavior. | PASS | Inspected native 1920 x 1080 and 3840 x 2160 control captures, including benchmark, screenshot and display sections. |
| T01 | Exercise production benchmark statistics, profile validation, serialization, cancellation and restoration. | PASS | Unreal production analysis and export automation passed, and cooked cancellation restored pre-run state. |
| T02 | Exercise production screenshot naming, coordination and error paths. | PASS | Production screenshot ownership and disk tests passed. The corrected cooked build then produced a verified native F12 PNG. |
| T03 | Exercise display modes, recovery, mappings, preset integration, migration and unsaved changes. | PASS | 33 Unreal cases passed, including the engine CVar override regression, validation, recovery, Display transfers, snapshots, migration and unsaved-change behavior. |
| T04 | Run existing tests and reproduce all 72,000 states and 897 collisions exactly. | PASS | 47 Python tests and five native C++17 programs under GCC and MSVC passed. The established comparison matched 72,000 states and 897 collisions exactly. |
| L01 | Compile Unreal and verify PIE and cooked Win64 benchmark profiles, exports and restoration. | PASS | Rebuilt the Editor and isolated Win64 Development targets. PIE runtime integration passed and all seven benchmark profiles ran in the cooked game. |
| L02 | Verify live native screenshots, validation, shortcut, interface and error paths. | PASS | Actual clean and interface-inclusive PNGs at both native resolutions passed integrity checks. F12, metadata and invalid-destination feedback were observed. |
| L03 | Verify cooked display options, timeout, rollback, aspect modes and preset workflows. | PASS | Native Keep, manual Revert, timeout and cross-monitor recovery were observed. Display preset and migration transactions passed Unreal automation. |
| Q01 | Pass Release with unchanged performance gate and post-window filesystem discovery. | PASS | Current Release qualification passed all 13 checks under the original thresholds and measurement-window isolation. The first failed report remains retained. |
| Q02 | Verify original and customized live soaks, bounds, resource limits and restoration. | PASS | Current Release passed the two required 30-minute live soaks. See the Release report for bounds, collision, audio and resource evidence. |
| N01 | Document tools and mappings, correct alpha.6 history, list historical prerequisites and record beta usability observations. | PASS | Added runtime tool guides, corrected the final alpha.6 Python count and Classic Retro description, and recorded historical prerequisites and beta observations. |
| Z01 | Stage, extract and verify alpha.7 archive and all current evidence before promotion. | PASS | Temporary verification, promotion, fresh extraction and all 1111 manifest entries passed. |
| Z02 | Independent alpha.7 technical review. | PASS | Independent technical acceptance recorded separately for the unchanged archive. |

## Implementation order

1. Record the frozen acceptance and establish preservation references.
2. Implement benchmark analysis and capture, PNG capture and display recovery in separate runtime paths.
3. Integrate controls, settings, preset migration and graphics mappings with the existing world and rendering owners.
4. Verify Editor and cooked functionality, matched quality evidence, regression suite and the existing Release gate before packaging.

After local package verification: 28 PASS, 1 BLOCKED, 0 FAIL, 0 NOT TESTED, 0 WAIVED. The remaining item is independent technical review.

After independent technical acceptance: 29 PASS, 0 FAIL, 0 BLOCKED, 0 NOT TESTED, 0 WAIVED.
