# v1.1.0-alpha.5 acceptance checklist

Reread after context compaction. PASS requires observed evidence. FAIL records an observed failure. BLOCKED records an unmet prerequisite. NOT TESTED denotes outstanding verification. WAIVED requires explicit release-owner authorization.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record alpha.4 technical acceptance and preserve the accepted archive. | PASS | Separate receipt and exact SHA-256 verified. Alpha.4 workspace checklist totals 27 PASS. |
| A02 | Preserve prior archives, 440 MCP fixtures, alpha.4 performance history and performance thresholds. | PASS | Release preservation verified accepted archives, prior receipts, both alpha.4 timing outcomes and all 440 MCP fixtures. Performance thresholds are unchanged. |
| A03 | Preserve both solvers, authored assets, audio, Ball Sets and pawn-free gameplay. | PASS | Both native compilers matched the original numerical reference. Existing source and asset hashes were verified, audio loopback passed, and PIE and cooked sessions remained pawn-free. |
| C01 | Validate and serialize reusable advanced camera profiles and migrate Original and Wide. | PASS | Editor automation passed ProfileData and legacy library tests. The version 5 soak fixture passed schema validation. |
| C02 | Provide eight protected camera presets plus Follow Ball and Inspection modes. | PASS | Editor automation resolved eight protected profiles and tested both inspection capabilities. |
| C03 | Support frame-independent orbit, pan, dolly, FOV, reset, fit, sensitivity and input safeguards. | PASS | Native gesture and limit tests passed. Cooked window orbit, pan and dolly changed the paused view, and PIE confirmed camera-only changes leave simulated time unchanged. |
| C04 | Fit the full permitted envelope across room dimensions, radii and supported aspect ratios. | PASS | Native envelope projection tests passed at alternate aspect ratios and radius limits. Live front, side, overhead, orbit and Auto Fit views were inspected. |
| C05 | Open obstructing presentation surfaces and restore authored views without changing collisions. | PASS | Side and overhead captures show the near wall and roof openings. Returning to Original restored the measured transform and visible room. Numerical equivalence and camera-only timing checks passed. |
| C06 | Follow stable ball IDs through movement, pause, reset and missing-instance fallback. | PASS | Owned PIE verified movement, pause settling, one paused step and room-fit fallback when the selected fourth ball disappeared. |
| C07 | Verify centered 4:3 and native widescreen Classic presentation in PIE and cooked Windows. | PASS | Native 1080p and 4K PIE plus 1080p cooked Win64 verified centered 4:3 and unmasked native widescreen output. |
| D01 | Resolve complete explicit linked and independent snapshot components transactionally. | PASS | Unreal factory, linked, snapshot and room transaction tests passed. PIE switched Christmas, Metallic and Modern Original successfully. |
| D02 | Provide Modern Original, Classic Amiga, Color Spectrum, Christmas Ornaments, Metallic Showcase and Physics Laboratory. | PASS | Protected factory resolution tests passed. Inspected all six factory captures at native 1080p and 4K. |
| D03 | Preserve exact Modern Original rendering and numerical composition. | PASS | Matched live Modern Original comparison passed at both resolutions. GCC and MSVC matched 72,000 states and 897 collisions. |
| D04 | Export and import Christmas in one portable bundle and verify component reuse and preservation. | PASS | PIE exported the resolved snapshot. Cooked Windows imported and loaded it, matching all six balls, surfaces, lighting, camera and settings. Live PIE exported a Studio lighting copy and verified the factory remained exact. |
| P01 | Retain CRUD, sharing, defaults, conflict preview, persistence, rollback and unsaved edit protections. | PASS | Existing Unreal preset review, persistence and factory protection tests passed. Live migration, controls and persistence probes passed. |
| U01 | Provide accessible Camera and Demonstration Slate controls at 1080p and 4K. | PASS | Cooked 1080p Follow and 4K Inspection controls, linked composition, and import preview were observed. Camera actions and display labels remained accessible through the scroll panel. |
| V01 | Compile and run actual PIE and cooked Win64, capturing all six demos at both resolutions. | PASS | Unreal editor compilation and cooked Win64 Development passed. All six PIE demonstrations were captured at both native resolutions. |
| V02 | Capture camera-operation video and verify movement, contacts, audio, reflections and repeated cleanup. | PASS | The current 15-second cooked video and stereo loopback decoded with six logged pair contacts. Twelve live scene switches restored exact counts of transient ball, room and light actors. |
| P02 | Compare alpha.4 and alpha.5 with matched, interleaved workstation trials. | PASS | Interleaved A-B-B-A on one hardware and engine session with six trials per version and visibility condition. The large historical difference did not reproduce in clean project copies. |
| P03 | Isolate game-thread and Slate costs before retaining a focused change. | PASS | Same executable and 538 retained items reproduced the penalty. Unreal Insights and direct capture polling timings isolate game-thread benchmark I/O. |
| Q01 | Pass complete Release with 72,000 exact states and 897 collisions and unchanged performance gate. | PASS | Final Release passed 13 checks. The exact state and collision counts matched and fixed-1080p P99 passed the unchanged gate at 8.6728 ms. |
| Q02 | Complete original 30-minute live soak. | PASS | Release validated the unchanged qualified runtime's original soak at 1,833.761 wall seconds and 1,804.566667 simulated seconds. All six boundaries and zero dropped time, bounds violations or audio-buffer warnings. |
| Q03 | Complete separate 30-minute customized advanced-camera multi-ball live soak. | PASS | Final four-ball Follow Ball ran 1,839.551 wall and 1,805.458333 simulated seconds with 931 pair impacts, all six boundaries and no overlap, dropped time or audio-buffer warnings. |
| Q04 | Measure camera update cost and frame timing and investigate significant new regressions. | PASS | Matched trials and Unreal Insights isolated benchmark I/O. The final live follow camera had 62 valid samples with 18.8 microseconds median and 97 maximum sampled update. |
| N01 | Document advanced cameras, framing, complete demonstrations, Classic and v5 migration. | PASS | Camera architecture, controls, framing, demonstrations, Classic and schema migration guides are present. |
| Z01 | Stage, independently verify and promote the alpha.5 source ZIP. | PASS | Temporary verification, promotion, full ZIP integrity and fresh extraction passed. All 735 manifest entries verified. The archive SHA-256 is 8d6c195b6fe897694cb8248ad70c419d2e780f65d521150c8a37669e67bfe026. |
| Z02 | Obtain independent alpha.5 technical acceptance. | PASS | Release owner confirmed the frozen checksum and independent verification. See the separate technical acceptance receipt in releases. |

## Workspace totals after verification

27 PASS, 0 FAIL, 0 BLOCKED, 0 NOT TESTED and 0 WAIVED. Independent technical acceptance was recorded after staging.

## Pre-correction workspace totals

21 PASS, 1 FAIL, 2 BLOCKED, 0 NOT TESTED and 0 WAIVED. The original Release report and its separate successful same-fingerprint soak repeat are preserved.
