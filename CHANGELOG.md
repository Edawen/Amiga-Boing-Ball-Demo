# Changelog

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## v0.3.0 — development

- Add analytical gravity, radius-aware six-plane collisions, and constant quaternion spin.
- Present the simulation through a gameplay world subsystem using the accepted mesh, materials, and camera lens.
- Add standalone C++ tests, a ten-minute numerical soak, and runtime diagnostics for live verification.
- Add a Boing-only native GameMode that keeps the standard PlayerController and removes the foreground DefaultPawn from gameplay.
- Add a live pawn, camera, and frustum regression probe.
- Extend the release packager to include the UBT log, native and Python regression transcripts, and current live animation evidence.

## v0.1.0 — 2026-12-07

- Added the independent `/Game/Boing/Maps/L_Boing` scene and two procedural project materials.
- Added a fixed gameplay camera, room lighting, post process volume, and temporary static sphere.
- Added a documented editor configuration script and release, design, construction, developer, and test documentation.
- Verified saved level reload, actor bounds, screenshots, PIE start/stop, and unchanged MCP test assets.
- Recorded independent strict CLI qualification: 6 passed, 0 failed, 0 skipped, qualified in 3.794 seconds.
- Recorded accepted visual review limitations for v0.2.0 and the fact that C++ compilation was not performed.
- Added repeatable release packaging documentation and the v0.1.0 archive.

## v0.2.0 — accepted

- Replaced the temporary sphere with the generated SM_BoingBall_UV128 and M_BoingBall_Checkerboard.
- Widened the fixed camera and rebalanced neutral room lighting.
- Added guarded construction, source regression checks, geometry/material/lighting/comparison documentation, and 4K evidence.
- Static behavior remains intentional; animation and physics remain scheduled for v0.3.0.
- Verified isolated empty-map reconstruction, pole and seam views, rotation attachment and controlled rendering grain.
