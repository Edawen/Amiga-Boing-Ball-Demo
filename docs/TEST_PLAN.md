# Test plan

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

1. Inspect the project, CLI operational documents, native Unreal toolsets, active editor, existing assets, and dirty packages before mutation.
2. Run strict CLI qualification with screenshot enabled and a new report path; inspect each check.
3. Build only in `/Game/Boing/`. Confirm five room surfaces, sphere, lights, camera, and materials.
4. Query actor bounds: floor X/Y span 1219.2; wall inner faces X/Y = ±609.6; ceiling bottom Z = 1219.2; sphere diameter 243.84.
5. Inspect the material graph for UV × 20 and calculate 1219.2 ÷ 20 = 60.96 cm grid spacing.
6. Capture and visually inspect 1920 × 1080 editor and runtime PNGs for opening, camera view, grid, light, and shadows.
7. Save the level, load another clean test level, reload Boing, and verify all 11 actors return.
8. Start PIE, capture a runtime screenshot, stop PIE, and confirm both transitions.
9. Compare SHA-256 hashes of every existing MCP test content and external actor/object file against the prework baseline.

Only claim a check passed when its observed output supports it. Record limits in [test results](TEST_RESULTS.md).
