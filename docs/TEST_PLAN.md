# Test plan

For v0.7.0 use the [profiling methods](PROFILING_METHODS.md) and [acceptance checklist](V070_ACCEPTANCE_CHECKLIST.md). Compare repeated same-resolution and same-pacing trials, re-run the exact v0.6.0 solver comparison and capture at least 30 minutes of unpaused default gameplay with periodic resource samples. Verify audiovisual evidence and the staged ZIP before candidate promotion.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

1. Inspect the project, CLI operational documents, native Unreal toolsets, active editor, existing assets, and dirty packages before mutation.
2. Run strict CLI qualification with screenshot enabled and a new report path; inspect each check.
3. Build only in `/Game/Boing/`. Confirm five room surfaces, sphere, lights, camera, and materials.
4. Query actor bounds: floor X/Y span 1219.2; wall inner faces X/Y = ±609.6; ceiling bottom Z = 1219.2; sphere diameter 243.84.
5. Inspect the material graph for UV × 20 and calculate 1219.2 ÷ 20 = 60.96 cm grid spacing.
6. Capture and visually inspect 1920 × 1080 editor and runtime PNGs for opening, camera view, grid, light, and shadows.
7. Restart the editor without a map override. Verify the Boing map opens automatically with 12 actors, and compare the authored sphere transform before and after PIE.
8. Start PIE, capture a runtime screenshot, stop PIE, and confirm both transitions.
9. Compare SHA-256 hashes of every existing MCP test content and external actor/object file against the prework baseline.

Only claim a check passed when its observed output supports it. Record limits in [test results](TEST_RESULTS.md).

## v0.3.0 runtime acceptance

1. Run the Python regressions and the [standalone C++ runner](DEVELOPER_GUIDE.md). Check the radius-inset limits, six contact directions, corner and repeated events, frame partitioning, restitution, rotation, reset and invalid inputs.
2. Compile the Unreal editor target, restart and confirm the auto-loaded map. Use native MCP for PIE start/stop or inspection and capture screenshots via Remote CLI. Capture the editor image before PIE and capture at least three gameplay phases, with at least one 1920 × 1080 and one 3840 × 2160 image.
3. Run [the read-only PIE probe](../tools/verify_boing_pie.py) to verify `BoingGameMode`, the standard controller, zero pawns, `BoingCamera`, and positive camera-plane clearance across all eight corners of the movement envelope. Inspect playback and captures for motion, checkerboard attachment, moving shadows and framing. Include floor and wall interactions and verify the invisible front interaction by its negative-Y impact counter. Verify that the editor ball returns to the authored pose after stopping PIE and that the second PIE log starts again at the default position and orientation.
4. Let the first PIE session run for at least ten continuous minutes and confirm at least 600 simulated seconds in the final `LogBoingSimulation` sample. Verify all six contact counts are positive, the presented count is nonzero, the out-of-bounds count is zero, and the maximum position error is at most `1e-4 cm`. Compare MCP asset hashes with the checklist baseline.
5. After the last stop, run strict qualification with a fresh report and inspect all six results. Review and stage a candidate under the versioned [packaging procedure](RELEASE_PACKAGING.md).

From the project root, use unique capture reports and read each PNG path from `result.path`. Run the first command before PIE and the next three during separate points of the live session. Capture again if a PNG shows the editor viewport or duplicates a gameplay phase.

```powershell
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$cli = '.\Unreal-Remote-CLI-v1.0.0\ue_remote.py'
python $cli --screenshot --width 1920 --height 1080 --report ".\Saved\v030-editor-$stamp.json"
python $cli --runtime-screenshot --width 1920 --height 1080 --report ".\Saved\v030-gameplay-$stamp.json"
python $cli --runtime-screenshot --width 3840 --height 2160 --report ".\Saved\v030-gameplay-4k-$stamp.json"
python $cli --runtime-screenshot --width 1920 --height 1080 --report ".\Saved\v030-rotation-$stamp.json"
```
