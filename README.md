# Amiga Boing v1.1.0-alpha.5

The active milestone is v1.1.0-alpha.5. See the [alpha.5 checklist](docs/V110_ALPHA5_ACCEPTANCE_CHECKLIST.md), [camera controls](docs/CAMERA_CONTROLS.md) and [factory demonstrations](docs/FACTORY_DEMONSTRATIONS.md). Alpha.4 is independently accepted. The corrective alpha.5 revision passed the unchanged performance gate. The corrected release passed all 13 qualification checks and is prepared for independent review. See the [alpha.4 checklist](docs/V110_ALPHA4_ACCEPTANCE_CHECKLIST.md), [room reconstruction](docs/SCENE_RECONSTRUCTION.md) and [lighting controls](docs/LIGHTING_PRESETS.md). See the [alpha.3 checklist](docs/V110_ALPHA3_ACCEPTANCE_CHECKLIST.md), [Ball Sets](docs/BALL_SETS.md) and [multi-ball architecture](docs/MULTI_BALL_ARCHITECTURE.md).

Edward Teach Computing  
Copyright © 2026 Edward Teach Computing. All rights reserved.

v1.0.0 is independently accepted as the internal Windows production baseline. Clean-machine compatibility and public distribution authorization remain open. See the [release checklist](docs/V100_ACCEPTANCE_CHECKLIST.md) and [roadmap](TODO.md#release-roadmap).

Alpha.1 adds the [preset library](docs/PRESET_ARCHITECTURE.md) and a collapsible F1 panel. See the [master design](docs/V110_MASTER_DESIGN.md), [alpha.1 checklist](docs/V110_ALPHA1_ACCEPTANCE_CHECKLIST.md) and [milestone roadmap](docs/V110_DEVELOPMENT_ROADMAP.md).

Checkerboard Boing Ball demonstration for Unreal Engine 5.8.4. Start with the [Windows installation instructions](docs/INSTALLATION.md), [quick start](docs/QUICK_START.md) and [user guide](docs/USER_GUIDE.md), or [build the source project](docs/BUILD_FROM_SOURCE.md). The editor and game start in `/Game/Boing/Maps/L_Boing`. The native solver applies gravity, rotation and six-plane collision detection. See [architecture](docs/ARCHITECTURE.md) for gameplay ownership.

The original MCP content is retained as a regression fixture in the development project. The project-local Unreal Remote CLI v1.0.0 is a separate development dependency and is excluded from the release archive.

In the playing viewport, press **F1** to open the native control panel. Use **Space** to pause or resume, **R** to reset, and **F2** to show diagnostics. The [demonstration controls](docs/DEMONSTRATION_CONTROLS.md) describe playback, physics, cameras and rendering presets. See [settings](docs/SETTINGS.md) for preferences and the [v0.5.0 checklist](docs/V050_ACCEPTANCE_CHECKLIST.md) for release verification.

Bounce audio follows the analytically solved contacts. Press **F4** to mute, or open the [Audio controls](docs/AUDIO_CONTROLS.md) for level, spatial, front-plane and preview options. See the [v0.6.0 checklist](docs/V060_ACCEPTANCE_CHECKLIST.md) for release verification.

v0.7.0 uses a shorter Windows audio callback and keeps the accepted Ultra renderer. The [performance baseline](docs/PERFORMANCE_BASELINE.md), [optimization results](docs/OPTIMIZATION_RESULTS.md) and [v0.7.0 checklist](docs/V070_ACCEPTANCE_CHECKLIST.md) describe the measurements and candidate status.

Run `python tools/qualify_boing.py --profile quick` for local development checks. Use the [qualification profiles](docs/QUALIFICATION_PROFILES.md), [v1.0.0 checklist](docs/V100_ACCEPTANCE_CHECKLIST.md) and [release gate](docs/RELEASE_ACCEPTANCE_GATE.md) for live and release testing. See [distribution](docs/DISTRIBUTION.md) and [license information](docs/LICENSE.md) before sharing an archive.

## Review

- [Scene screenshot](docs/screenshots/editor.png) (editor, 1920 × 1080)
- [PIE screenshot](docs/screenshots/gameplay.png) (runtime, 1920 × 1080)
- [Test results](docs/TEST_RESULTS.md) and [known issues](docs/KNOWN_ISSUES.md)

v0.2.0 is the accepted static checkerboard and visual-correction release. v0.3.0 is independently accepted. Track the rendering release in the [v0.4.0 acceptance checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) and the [rendering architecture](docs/RENDERING_ARCHITECTURE.md). See [physics design](docs/PHYSICS_DESIGN.md), [release packaging](docs/RELEASE_PACKAGING.md), and the [developer guide](docs/DEVELOPER_GUIDE.md).

v0.4.0 was independently accepted on 2026-12-08 with 116 requirements passed and two explicitly waived. The waivers cover moving-shadow stability and temporal-noise reduction. The measured deficiencies and evidence remain in the [acceptance checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) and [rendering benchmarks](docs/RENDERING_BENCHMARKS.md).


## License

Source-available under the [PolyForm Noncommercial License 1.0.0](LICENSE) for original contributions owned by Edward Teach Computing. Educational and non-commercial reuse is encouraged. See the [license guide](docs/LICENSE.md), [asset provenance](ASSET_PROVENANCE.md) and [trademark notice](TRADEMARKS.md).
