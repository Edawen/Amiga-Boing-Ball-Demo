# v1.1.0-alpha.4 acceptance checklist

Reread after context compaction. PASS requires observed evidence. FAIL records observed failure. BLOCKED records an unavailable prerequisite. NOT TESTED records outstanding verification. WAIVED requires explicit release-owner authorization.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record alpha.3 technical acceptance and preserve the frozen archive. | PASS | Separate release receipt, exact SHA-256 and 27 PASS in the workspace checklist. |
| A02 | Preserve all accepted archives, MCP fixtures and previous qualifications. | PASS | Offline preservation verified 17 earlier ZIPs, 440 MCP fixtures and 57 protected runtime inputs. |
| A03 | Preserve original solver, Modern Original, Ball Sets, materials and audio. | PASS | Exact 72,000 states and 897 contacts. Original P99 was two RGB codes at each resolution. Final runtime preserved the five sets and all seven ball materials. |
| R01 | Validate one centered rectangular room definition and share its dimensions between geometry and solver. | PASS | Unreal production tests verified inward face positions. Live PIE at 1,500 x 1,450 x 1,320 cm observed five surfaces, matching dimensions and bounds. |
| R02 | Reject invalid room, placement, framing and resource usage; Apply, Discard and Cancel structural edits. | PASS | Native UI rejected a 400 cm width around the current spheres and kept the 1,500 cm room. A confirmed 1,800 cm width applied safely. Native tests covered invalid rooms and placements. |
| R03 | Support five independent surface assignments, Apply to All, shared references and local overrides. | PASS | Production library tests verified shared reference updates and preserved snapshots. Native floor swatch persisted while four other faces retained their values. |
| M01 | Provide four protected procedural materials, physical dimensions, overlays and PBR controls. | PASS | Unreal generated and compiled the procedural material. Production tests passed factory pattern and physical-size validation. |
| M02 | Verify pattern parity, alignment, anti-aliasing and resize invariance. | PASS | Production pattern and geometry tests and procedural boundary checks passed. Both native resolutions show checks on all five faces. |
| L01 | Implement independently identified, bounded, validated runtime lights and original lighting. | PASS | Production light validation passed. Live PIE used and counted three custom lights under both camera modes. |
| L02 | Add, duplicate, edit, disable, remove, preview, apply, discard and save arrangements. | PASS | Reviewed cooked 4K light editing and verified Preview and Discard against the applied scene. Production preset and runtime transition tests verified persisted lighting and cleanup. |
| V01 | Preserve Modern Original reflection and verify actual balls in custom reflections. | PASS | Reviewed both native resolutions and the matched Lumen/hardware isolation captures. Reflective custom rooms use actual live scene geometry. |
| V02 | Verify useful moving shadows in customized rooms. | PASS | Three native live frames show floor and wall shadow motion, plus shifting near-floor sphere reflections. Historical rendering waivers remain unchanged. |
| P01 | Migrate alpha.3 and integrate defaults, factory protection, dependencies, links and snapshots. | PASS | Final RoomLibrary automation passed the v3 migration, linked refresh, portable snapshot and factory protections. |
| P02 | Preserve transfers, conflict preview and resolution, warning, atomic save, recovery and unsaved changes. | PASS | Final PresetLibrary, PresetReview, BallSetPortable and RoomLibrary automation passed. |
| P03 | Load rooms independently and offer explicit recommended Ball Set load. | PASS | Native switch matrix retained four spheres across the room-only load. The Room editor exposes a separate recommended set stage action. |
| F01 | Provide protected original, checkered, solid and reflective rooms and original, festive and studio lighting. | PASS | The final capture matrix and named-factory transitions exercised the approved room and lighting examples. |
| C01 | Fit the complete sphere envelope in Original and Wide without embedding cameras. | PASS | Live PIE measured positive complete-envelope clearance in Original and Wide. The production frustum test passed. |
| U01 | Add operational categorized Room, Material, Lighting and Reflection editors with retained scaling. | PASS | Native 1080p at 0.75 scale and cooked 4K at 1.5 rendered operational controls with full descenders and accessible scroll areas. |
| G01 | Compile, run PIE and cook Win64; verify native visual matrix and repeated scene replacement. | PASS | The Win64 Development cook and Editor build passed. Six ornaments ran in the actual 4K executable. Native PIE captures and the scene-switch matrix passed. |
| G02 | Verify preset CRUD, import, export and snapshots in runtime. | PASS | RoomLibrary and portable Unreal tests used production transactions. The runtime matrix applied and replaced named Room, Lighting and Ball Set presets. |
| Q01 | Run original 72,000-state and 897-collision exact comparison and established Release qualification. | PASS | Release retry passed 13 of 13 checks with 41 Python tests and GCC/MSVC numerical equivalence. Both live soak logs were adopted after exact source and binary verification. |
| Q02 | Complete the original 30-minute live soak. | PASS | Live Unreal measured 1,833.554 wall seconds and 1,802.325 simulated seconds, with all six boundaries and zero dropped time, bounds violations or audio buffer warnings. |
| Q03 | Complete a distinct customized room multi-ball and lighting soak of at least 30 minutes. | PASS | Four balls, three lights and the reflective room ran for 1,840.987 wall and 1,805.483 simulated seconds with 931 pair contacts and no stability violations. |
| Q04 | Measure one, four and eight balls, representative lighting and reflection cost, and resources. | PASS | Native 1080p, 4K rendering checks and 31 resource samples characterize the measured custom fixtures. The separate Release performance gate retains its original limits. |
| D01 | Document supported scene, material, lighting and reflection architecture and limits. | PASS | Room, pattern, lighting, reflection and reconstruction guides plus v4 JSON schema document the supported architecture. |
| Z01 | Verify and promote the temporary alpha.4 source archive. | PASS | The exact temporary ZIP passed the promotion gate. Separate fresh extraction verified all 773 manifest entries and 522 included qualification evidence hashes. |
| Z02 | Obtain independent alpha.4 technical acceptance. | PASS | Release-owner independent technical acceptance and separate frozen-archive receipt. |

## Post-promotion verification

Workspace totals are 27 PASS, 0 BLOCKED, 0 FAIL, 0 NOT TESTED and 0 WAIVED. The archived checklist records Z01 before staging. Fresh extraction and the independent post-promotion workspace preservation check completed afterward.

The frozen source candidate contains 774 files and 301,425,882 bytes. Its SHA-256 is `26d65a21f4e60b2ec9093394f930cc856aa298bcdd65dbebd4cbee560a032dfe`.
