# v1.1.0-alpha.3 acceptance checklist

Reread after context compaction. PASS records verified success. FAIL records an observed failure. BLOCKED records an unavailable prerequisite. NOT TESTED records outstanding verification. WAIVED requires explicit release-owner approval.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record independent alpha.2 acceptance without changing the frozen archive. | PASS | The technical acceptance receipt identifies the ZIP by its verified SHA-256. |
| A02 | Preserve earlier accepted archives, historical candidates and MCP fixtures. | PASS | Release preservation verified 16 earlier ZIPs, 49 protected runtime inputs and all 440 MCP fixtures. |
| S01 | Preserve the original single-ball solver and exact numerical reference. | PASS | GCC and MSVC matched all 72,000 original states and 897 recorded contacts exactly. |
| S02 | Advance independently configured spheres with deterministic fixed-step simulation. | PASS | Both native toolchains passed bounded 120 Hz clock, pause, reset and deferred-frame tests. |
| S03 | Detect continuous sphere-to-sphere and sphere-to-room impacts. | PASS | Native tests exercised unequal radii, grazing, receding contacts and high-speed tunneling prevention. |
| S04 | Support different masses and radii and elastic and inelastic impacts. | PASS | Native tests covered isolated unequal-mass and elastic and inelastic momentum and energy behavior. |
| S05 | Handle simultaneous and multiple contacts with bounded processing and valid separation. | PASS | Native tests covered wall and pair groups, corner contacts, zero gravity, the 64-ball resting stack and transactional iteration-limit rejection. |
| S06 | Retain independent angular velocities and per-ball collision statistics. | PASS | Integration fixtures showed independent orientation and motion with distinct rendered radii. |
| S07 | Determine a qualified ball-count limit. | PASS | GCC and MSVC completed the count sweep and 216,000-step runs at 16, 32 and 64 balls. The implementation cap is 64. |
| P01 | Activate reusable Ball Set presets and preserve prior libraries. | PASS | Both managed Unreal Ball Set automation suites passed, including the alpha.2 migration and working cache. |
| P02 | Verify portable Ball Set dependencies, linked demonstrations and resolved snapshots. | PASS | Ball Set automation exercised transitive remapping, named link application and resolved snapshots. |
| P03 | Validate manual and deterministic procedural placement before applying the entire set. | PASS | Placement tests verified deterministic order and rejection of invalid geometry, overlaps and excess counts. |
| P04 | Preserve alpha.1 preset corrections, transactional persistence and unsaved-change protection. | PASS | PresetLibrary, PresetReview, BallSets and BallSetPortable passed, including transactional updates and recovery. |
| U01 | Provide immutable, duplicable examples and editable stable named instances. | PASS | Native 1080p and 4K frames show the protected picker and ordered instance editor. Automation covered every protected set. |
| U02 | Verify the 34-unit F1 controls, keyboard remapping, DPI and 1080p and 4K access. | PASS | Inspected native 1080p and 4K, including the scrolled instance editor and complete descenders. The 1080p native remap opened via F5 at 0.75 opacity. Windows Close offered Cancel for an unapplied duplicate. Discard kept the four applied IDs and permitted a clean exit. Cooked 4K also passed at 1.5 interface scale. |
| G01 | Manage independent presentations and clean up on set changes and teardown. | PASS | The live factory-switch matrix saw the exact actor count after each switch, private custom materials and no stale actors. Factory Original restored zero transient spheres. |
| G02 | Preserve both camera modes and their complete movement envelopes. | PASS | Independent PIE fixture checks passed the full frustum-envelope test and measured the 475 cm Wide retreat. |
| G03 | Preserve Modern Original projection and use scene reflections for multi-ball sets. | PASS | Matched Modern Original at both resolutions had two RGB codes at P99. Native multi-ball captures showed the existing room with no legacy projected checkerboard sphere. |
| G04 | Preserve boundary audio and submit each analytical sphere-pair impact once. | PASS | Release loopback matched 16 original boundary submissions and three uniquely identified sphere-pair submissions. Pair offset median was 60.169 ms. |
| E01 | Measure scaling, pair and impact counts, limits, timings, memory and voices. | PASS | Both compilers completed the eight-count sweep. Live telemetry records pair work, bounded voices, frame timings, memory samples and zero rejection counters. |
| Q01 | Compile Unreal and qualify solver, runtime and presets. | PASS | The current Release run passed 39 Python tests, native GCC and MSVC, Development Editor compilation, six strict checks, Unreal automation and the live PIE matrix. |
| Q02 | Verify single-ball and multi-ball gameplay in PIE and cooked Win64 with video evidence. | PASS | PIE and an isolated Win64 Development cook passed. The 1080p, 18-second desktop recording shows four moving spheres with loopback audio and 13 analytically timed pair contacts. |
| Q03 | Run the complete Release profile and the original 30-minute soak. | PASS | Fresh Release passed 13 of 13 checks. Modern Original ran 1,833.665 wall seconds and 1,804.308 simulated seconds. |
| Q04 | Run and measure a separate 30-minute live multi-ball soak. | PASS | Four independent spheres ran 1,832.162 wall seconds and 1,802.592 simulated seconds. The run logged 1,578 pair impacts and no dropped time, bounds violations, overlaps, rejected work or audio buffer warnings. |
| D01 | Document architecture, numerical methods, Ball Sets, placement and measured limits. | PASS | Numerical, placement and performance documentation and the v3 JSON schema are published. |
| Z01 | Temporarily stage, independently verify and promote the source candidate. | PASS | The final temporary ZIP passed the promotion gate and the promoted bytes passed separate fresh extraction and all 572 manifest entries. |
| R01 | Obtain independent alpha.3 acceptance. | PASS | The release owner recorded independent technical acceptance. The separate receipt identifies the frozen ZIP. |

## Post-promotion verification

Workspace totals confirm 27 PASS, 0 BLOCKED, 0 FAIL, 0 NOT TESTED and 0 WAIVED. The archived checklist records Z01 at staging. The separate fresh extraction and preservation checks completed after promotion.

The frozen source candidate contains 573 files and 97,246,520 bytes. Its SHA-256 is `de4e55b97d388b4122f6652dc575fcd90b2a25939c7132b3f46b458b10c28b9c`. The release owner independently accepted those exact bytes. The original archive remains frozen.
