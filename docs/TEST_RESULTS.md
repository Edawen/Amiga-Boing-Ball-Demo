# Amiga Boing v0.2.0 test results

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

## Final corrective pass

- The existing gameplay camera and ball transform were preserved. Unreal loaded `SM_BoingBall_UV128` with 8,383 LOD0 render vertices and 16,128 triangles. The origin pivot and 50 cm local bounds yield a 243.84 cm diameter at scale 2.4384.
- The 1080p gameplay capture shows the entire ball, floor, back wall and both side walls. Dedicated upper, lower and +X views show orderly pole convergence and no visible gap at the longitude seam. A PIE-only rotation at pitch 24°, yaw 45°, roll 15° produced separate attachment evidence.
- Empty-map reconstruction and reload passed in `/Game/BoingAcceptanceV020`. All 12 actors were present after reload. The development Boing and MCP file SHA-256 inventories matched before and after reconstruction. The development level was reloaded afterward.
- Six scene tests and four packaging verifier tests passed. The new geometry test checks export counts, normals, the shared seam position with split UV indices, and distinct positions in every face.

| Capture | Resolution | Current report in Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-final-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-final-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-final-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-final-rotation.json` |
| Both poles and seam | 1920 × 1080 | `boing-v020-final-north.json`, `boing-v020-final-south.json`, `boing-v020-final-seam.json` |
| Grain pairs | 1920 × 1080 | `boing-v020-grain-{baseline,release}-{a,b}.json` |

The grain comparison used two fresh PIE sessions, the same camera, identical 1920 × 1080 capture settings, fixed EV100 5, and an eight-second settling wait before each capture sequence. The baseline ran Lumen final-gather/scene-lighting quality 1/1. The release ran 3/2. Mean absolute frame-to-frame difference in the green channel, on a 0–255 scale, fell from 0.307 to 0.163 in the floor/shadow region (x 900–1019, y 970–1039) and from 0.291 to 0.124 on the back wall (x 775–814, y 320–359). This measures temporal variation in those regions for one pair per setting. The PIE overrides were discarded when the sessions ended.

Independent PowerShell qualification passed all six checks in 3.673 seconds, with zero failures, zero skips, and `qualified: true`. The verified report is `boing-v020-final-20261207-145542.json` in development and qualification.json in the release. It postdates the final map and mesh writes. It identifies UE 5.8.4, the project's descriptor, `/Game/Boing/Maps/L_Boing`, 12 actors, no dirty packages, stopped PIE, a build environment with no blockers, and a 1920 × 1080 screenshot.

The report validates the configured editor startup map `/Game/Boing/Maps/L_Boing.L_Boing`. The effective startup value in the current editor process remains `/Game/MCPTests/L_MCP_Original.L_MCP_Original`. Confirm startup behavior at the next editor restart. Compilation and opening the archive's extracted project in Unreal were not part of this pass.

The final local attempt returned 5 passes, 1 failure and 0 skips in 3.710 seconds. WinError 5 prevented local DotNet discovery. The independent passing report is the release evidence.

## Earlier v0.2.0 corrective pass

- PIE selected `CineCameraActor_0` at (0, −1300, 650) cm, pitch −6°, yaw 90°, roll 0°. The lens reported 18 mm and the camera manager reported 66.85° FOV. A default pawn spawned at the camera location, while the view target remained the camera.
- The editor and PIE both reported the ball centered at (0, 0, 0) cm before correction, level with the floor surface. Moving it to Z = 400 cm while retaining the same camera restored the composition. The final PIE scale was 2.4384 on each axis. At a measured 50 cm mesh radius this gives a 243.84 cm diameter.
- The LOD0 mesh reported 559 render vertices and 960 triangles via `StaticMesh.get_num_vertices(0)` and `get_num_triangles(0)`.
- The material-only 1080p PIE capture showed stronger matte grid lines and saturated red. The subsequent lighting capture showed reduced side-wall bands and visible soft floor shadow. The full ball, floor, back wall and both sides are visible.
- Current captures in development are recorded below. Archive filenames are assigned by the packager on a successful release run.

| Role | Resolution | CLI report under Saved |
| --- | --- | --- |
| Editor | 1920 × 1080 | `boing-v020-pass2-editor.json` |
| Gameplay | 1920 × 1080 | `boing-v020-pass2-gameplay.json` |
| Gameplay 4K | 3840 × 2160 | `boing-v020-pass2-gameplay-4k.json` |
| Rotation | 1920 × 1080 | `boing-v020-pass2-rotation-verified.json` |

The first rotation attempt returned false because PIE treated the mesh as static. A second attempt changed mobility in the PIE copy, confirmed pitch 24°, yaw 45°, roll 15°, and showed the checkerboard turning with the mesh. Stopping PIE discarded the temporary pose.

Five scene tests and four packaging verifier tests passed. The packager rejected the failed qualification report and left the existing candidate intact.

Earlier strict qualification in `Saved/boing-v020-pass2-qualification.json` returned 5 passes, 1 failure, 0 skips and `qualified: false` in 3.717 seconds. Build-environment discovery failed with WinError 5 at the Unreal Engine DotNet directory.

Run from regular Windows PowerShell for independent qualification:

```powershell
$project = '[workstation path omitted] Projects\Demo_Amiga_Boing'
$report = Join-Path $project ('Saved\boing-v020-strict-independent-' + [guid]::NewGuid() + '.json')
python (Join-Path $project 'Unreal-Remote-CLI-v1.0.0\ue_remote.py') --project-root $project --qualify --qualification-screenshot --strict-qualification --progress --width 1920 --height 1080 --report $report
```

See the [acceptance checklist](V020_ACCEPTANCE_CHECKLIST.md) for remaining verification.

## Historical v0.1.0 only

The independently accepted v0.1.0 qualification passed six checks in 3.794 seconds. It applies to the initial scene release.
