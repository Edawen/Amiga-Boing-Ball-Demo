# Amiga Boing v0.2.0 acceptance checklist

Keep this file current and reread it and the corrective requests after context compaction. See [test results](TEST_RESULTS.md) for evidence and reproduction details.

## Tracking and scope

- [x] PASS — Create this checklist before corrective work.
- [x] PASS — Record the requirements individually.
- [x] PASS — Update the checklist as work progresses.
- [ ] NOT TESTED — Reread the checklist and task after any compaction. No context compaction occurred during this pass.
- [x] PASS — Preserve the accepted v0.1.0 archive.
- [x] PASS — Keep v0.2.0 and leave v0.3.0 untouched.
- [x] PASS — Leave animation unimplemented.
- [x] PASS — Leave physics unimplemented.

## Priority 1 — Gameplay camera

- [x] PASS — Identify actual runtime camera transform and view target.
- [x] PASS — Identify actual runtime ball transform.
- [x] PASS — Establish the cause using observed camera selection, orientation, focal length, actor movement and spawn state.
- [x] PASS — Make gameplay camera selection deterministic.
- [x] PASS — Verify the entire ball is visible.
- [x] PASS — Verify the floor is visible.
- [x] PASS — Verify the back wall is visible.
- [x] PASS — Verify suitable portions of both side walls are visible.
- [x] PASS — Capture and inspect the actual gameplay image.
- [x] PASS — Clear the gameplay composition gate before proceeding to later corrective priorities.

## Priority 2 — Visuals

- [x] PASS — Correct washed-out red cells.
- [x] PASS — Improve grid visibility.
- [x] PASS — Reduce ceramic tile appearance.
- [x] PASS — Reduce upper-corner darkness.
- [x] PASS — Improve side wall illumination uniformity.
- [x] PASS — Compare rendering grain. Matched camera, fixed EV100, 1080p and eight-second settling. The release settings lowered local frame-to-frame variation in both sampled regions. Some soft-shadow grain remains.
- [x] PASS — Use measured material, lighting, exposure and rendering adjustments.
- [x] PASS — Verify visual improvements in actual screenshots.
- [x] PASS — Preserve room dimensions and grid spacing.
- [x] PASS — Preserve ball diameter.
- [x] PASS — Preserve static demonstration behavior.

## Priority 3 — Source

- [x] PASS — Blend checkerboard colors equally at the boundary.
- [x] PASS — Enforce valid division values in the material calculation.
- [x] PASS — Validate all required actors before the first mutation.
- [x] PASS — Validate all required components before the first mutation.
- [x] PASS — Validate all required assets before the first mutation.
- [x] PASS — Validate all required mesh dependencies before the first mutation.
- [x] PASS — Exercise production mathematical functions in tests.
- [x] PASS — Evaluate and adopt the 128 × 64 UV sphere. The gameplay framing and the ball position at (0, 0, 400) cm are preserved.
- [x] PASS — Preserve the centered pivot, smooth normals, UV seam split and object-relative checkerboard.
- [x] PASS — Measure and document sphere vertex count. Unreal reported 8,383 LOD0 render vertices.
- [x] PASS — Measure and document sphere triangle count. Unreal reported 16,128 LOD0 triangles.
- [x] PASS — Inspect dedicated views of the north pole, south pole and longitude seam.
- [x] PASS — Implement complete scene reconstruction. The constructor generates the room actors, procedural mesh and materials from an empty map.
- [x] PASS — Verify reconstruction in an isolated content namespace. The saved map reloaded all 12 actors and before/after SHA-256 comparisons matched for the development scene and MCP fixtures.
- [x] PASS — Keep incomplete functionality clearly labeled.

## Priority 4 — Packaging

- [x] PASS — Guard the entry point.
- [x] PASS — Document the module and functions comprehensively.
- [x] PASS — Reject missing required files.
- [x] PASS — Require root-level etc-identity.json.
- [x] PASS — Require current qualification JSON.
- [x] PASS — Require explicitly identified editor screenshot.
- [x] PASS — Require explicitly identified gameplay screenshot.
- [x] PASS — Require 4K gameplay screenshot.
- [x] PASS — Require checkerboard rotation evidence.
- [x] PASS — Never select by newest screenshot.
- [x] PASS — Restrict cleanup to the exact verified staging directory.
- [x] PASS — Preserve unrelated staging directories.
- [x] PASS — Build and verify a temporary archive before candidate replacement.
- [x] PASS — Verify ZIP integrity before candidate promotion.
- [x] PASS — Verify full manifest coverage and every entry before candidate promotion.
- [x] PASS — Preserve forward-slash archive paths.
- [x] PASS — Verify security and exclusion requirements, local links and organizational identity in the temporary archive's extracted project.
- [x] PASS — Add and run practical packaging regression tests.

## Priority 5 — Documentation and qualification

- [x] PASS — Rewrite test results to distinguish current from historical evidence.
- [x] PASS — Attribute the 3.794-second qualification to v0.1.0 only.
- [x] PASS — Run current strict qualification. Verified the user's independent final report. Six passes, zero failures and skips, qualified true in 3.673 seconds. The report postdates the final map and mesh writes.
- [x] PASS — If access is restricted, request appropriate access or give the exact independent PowerShell command.
- [x] PASS — Record outstanding issues accurately.
- [x] PASS — Describe the implemented source accurately.
- [x] PASS — Stage current test evidence and the supplied qualification JSON in the archive.
- [x] PASS — Stage and verify all eleven required PNGs. Includes 1080p editor and gameplay, 4K gameplay, rotation, both poles, seam and both grain pairs.
- [x] PASS — Rerun applicable scene and packaging tests. Ten passed.
- [x] PASS — Confirm the configured editor startup map points to Boing.
- [ ] NOT TESTED — Confirm automatic Boing startup at the next editor restart. The running process still reports the MCP map as effective.
- [ ] NOT TESTED — Open and compile the extracted project. Archive extraction and contents were verified on disk. No extracted project was opened or compiled in Unreal.

## Release gate

- [x] PASS — Review this checklist before any completion claim.
- [x] PASS — Assign each requirement PASS, FAIL, BLOCKED or NOT TESTED.
- [x] PASS — Explain every non-PASS result.
- [x] PASS — Verify all mandatory checks on a temporary archive before replacing the previous candidate. The verify-only run left the previous candidate in place.
- [x] PASS — Report final archive path, member count, byte size and SHA-256 in the release handoff.
- [x] PASS — Pause for independent review.
