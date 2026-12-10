# v1.1.0-alpha.2 acceptance checklist

Reread after context compaction. PASS records verified success. FAIL records observed failure. BLOCKED records an unavailable prerequisite. NOT TESTED records outstanding verification. WAIVED requires explicit release-owner approval.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Record alpha.1 independent acceptance and preserve both alpha.1 artifacts. | PASS | Exact ZIP hashes matched and a separate technical acceptance receipt records the release owner decision. |
| A02 | Preserve all 440 MCP fixtures and alpha.2 scope. | PASS | Offline qualification verified the accepted archive set and all 440 MCP fixture hashes. |
| B01 | Activate reusable ball definitions with stable IDs and all physical inputs. | PASS | Unreal BallLibrary exercised stable IDs and named material references. The native panel displayed mass and applied diameter and initial center. |
| B02 | Validate diameter, initial placement, numerical ranges and density conversion. | PASS | BallDefinition rejected non-finite and out-of-range values. A native 180 cm sphere rejected a 50 cm starting Z and accepted a 90 cm starting Z. |
| B03 | Apply structural edits atomically with one radius for rendering and collision and a safe reset. | PASS | Native resize reset safely at floor tangency. PIE measured both 243.84 cm and 160 cm visual diameters against their analytical radii. |
| M01 | Provide seven immutable factory materials and editable duplicates. | PASS | BallLibrary verified each factory is immutable. A Beach Ball duplicate retained its edited color and cap size. |
| M02 | Provide supported appearance settings and ornament examples. | PASS | The material graph exposes the supported PBR values and the ornament library contains four reusable example records. |
| M03 | Verify distinguishable Chrome, Gold and Silver reflections in the original room. | PASS | Inspected measured 1080p and 4K renders. Chrome reflects the rectangular lights sharply, Gold warms them, and Silver softens their edges. |
| M04 | Verify Beach Ball panels, independent colors, caps, antialiasing, seam and rotation. | PASS | Compared native poses and the cooked yaw ?90? capture. Longitudinal colors turned across the visible face, with a smooth wrap and a circular cap at the rotated pose. |
| M05 | Preserve original checkerboard and qualified floor reflection. | PASS | The inspected matched frames averaged 0.300 and 0.269 RGB codes at 1080p and 4K. The floor P99 was two codes at both resolutions. |
| M06 | Synchronize custom sphere reflection or use a documented per-material fallback. | PASS | PIE measured floor contribution 38 for the exact original and zero for all six alternative appearances. Sphere radius reached the floor instance in both sizes. |
| P01 | Integrate complete CRUD, defaults, working state and unsaved protections. | PASS | Unreal preset automation passed. The cooked client saved, reloaded and duplicated a matte snapshot. |
| P02 | Validate links, snapshots, dependency export/import, conflicts, migration and recovery. | PASS | BallLibrary and PresetReview covered references and transactions. The cooked client exported the snapshot copy and merged four ornament examples. |
| U01 | Implement usable Ball and Material panels with staged physics and safe preview. | PASS | Native panels loaded the factory materials without a reset and applied validated geometry only through the explicit reset action. The cooked client previewed a red material without changing the saved blue value. Apply persisted red and Discard rejected a later uncommitted color. |
| U02 | Verify 34-unit controls, full descenders, DPI and scales 0.75, 1.0 and 1.5. | PASS | Inspected actual native Ball and Material panels at 1080p and 4K, using manual scales 0.75, 1.0 and 1.5. |
| Q01 | Preserve exact 72,000 states and 897 ordered collisions and pass regressions. | PASS | The current Release run passed 37 Python tests, GCC and MSVC native suites, exact equivalence and seven Unreal automation groups. |
| Q02 | Compile Unreal and verify all seven appearances in PIE and applicable standalone runs. | PASS | Development Editor compilation, all seven material paths in PIE and the seven native selections in an independently cooked Win64 Development application passed. |
| Q03 | Verify variable diameter, contacts, safe reset and established live qualification. | PASS | The fresh Release run passed all 13 checks. The live soak reached 1,803.508 simulated seconds in 1,832.965 wall seconds, with all six boundaries hit and zero dropped time, bounds violations or audio buffer warnings. |
| D01 | Document parameters, migration, patterns, observations and limitations. | PASS | Published the ball ranges, reference ownership, material settings, pattern formulas, migration and reflection limits. |
| Z01 | Verify and promote alpha.2 source archive with current evidence. | PASS | The temporary ZIP passed before promotion. A fresh extraction verified all 463 manifest entries, the distribution fingerprint, 37 PNGs, four WAVs and gameplay video. |
| R01 | Obtain independent alpha.2 acceptance. | PASS | Independent technical acceptance recorded in the separate workspace receipt. |

After promotion, the workspace checklist records 21 PASS, 0 BLOCKED, 0 FAIL, 0 NOT TESTED and 0 WAIVED. The archived checklist records Z01 at staging. The promoted `releases/Amiga-Boing-v1.1.0-alpha.2.zip` contains 464 files and is 162,282,220 bytes. Its SHA-256 is `4b8981e226e076263399a1b50a44e624fd9168c19ce154be01a250c11d6babb3`. The release owner independently accepted this exact archive.
