# Amiga Boing v0.8.0 automated testing

Edward Teach Computing  
Copyright © 2026 Edward Teach Computing. All rights reserved.

Checkerboard Boing Ball demonstration for Unreal Engine 5.8.4. Open `/Game/Boing/Maps/L_Boing`. The scene has a 1219.2 cm cube interior, 60.96 cm procedural grid, a fixed camera, neutral area lighting, and a 243.84 cm sphere with a procedural red-and-white checkerboard. The v0.3.0 native simulation applies gravity, rotation, and six-plane collision detection when gameplay starts. The Boing GameMode supplies a fixed-camera demonstration with no spawned player or spectator pawn. See [architecture](docs/ARCHITECTURE.md) for gameplay ownership.

The original MCP content is retained as a regression fixture in the development project. The project-local Unreal Remote CLI v1.0.0 is a separate development dependency and is excluded from the release archive.

In the playing viewport, press **F1** to open the native control panel. Use **Space** to pause or resume, **R** to reset, and **F2** to show diagnostics. The [demonstration controls](docs/DEMONSTRATION_CONTROLS.md) describe playback, physics, cameras and rendering presets. See [settings](docs/SETTINGS.md) for preferences and the [v0.5.0 checklist](docs/V050_ACCEPTANCE_CHECKLIST.md) for release verification.

Bounce audio follows the analytically solved contacts. Press **F4** to mute, or open the [Audio controls](docs/AUDIO_CONTROLS.md) for level, spatial, front-plane and preview options. See the [v0.6.0 checklist](docs/V060_ACCEPTANCE_CHECKLIST.md) for release verification.

v0.7.0 uses a shorter Windows audio callback and keeps the accepted Ultra renderer. The [performance baseline](docs/PERFORMANCE_BASELINE.md), [optimization results](docs/OPTIMIZATION_RESULTS.md) and [v0.7.0 checklist](docs/V070_ACCEPTANCE_CHECKLIST.md) describe the measurements and candidate status.

For v0.8.0, run `python tools/qualify_boing.py --profile quick` for local checks. Use the [qualification profiles](docs/QUALIFICATION_PROFILES.md) and [release gate](docs/RELEASE_ACCEPTANCE_GATE.md) for live and release testing.

## Review

- [Scene screenshot](docs/screenshots/editor.png) (editor, 1920 × 1080)
- [PIE screenshot](docs/screenshots/gameplay.png) (runtime, 1920 × 1080)
- [Test results](docs/TEST_RESULTS.md) and [known issues](docs/KNOWN_ISSUES.md)

v0.2.0 is the accepted static checkerboard and visual-correction release. v0.3.0 is independently accepted. Track the rendering release in the [v0.4.0 acceptance checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) and the [rendering architecture](docs/RENDERING_ARCHITECTURE.md). See [physics design](docs/PHYSICS_DESIGN.md), [release packaging](docs/RELEASE_PACKAGING.md), and the [developer guide](docs/DEVELOPER_GUIDE.md).

v0.4.0 was independently accepted on 2026-12-08 with 116 requirements passed and two explicitly waived. The waivers cover moving-shadow stability and temporal-noise reduction. The measured deficiencies and evidence remain in the [acceptance checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) and [rendering benchmarks](docs/RENDERING_BENCHMARKS.md).


## License

Source-available under the [PolyForm Noncommercial License 1.0.0](LICENSE) for original contributions owned by Edward Teach Computing. Educational and non-commercial reuse is encouraged. See the [license guide](docs/LICENSE.md), [asset provenance](ASSET_PROVENANCE.md) and [trademark notice](TRADEMARKS.md).
