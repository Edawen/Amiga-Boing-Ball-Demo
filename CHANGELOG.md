# Changelog

## v1.1.0 ? stable Windows release preparation

- Compile the application identity and version used by About, the standalone window title, benchmark output and screenshot metadata. Keep matching resource metadata in the Windows distributions.
- Route stable v1.1.0 through the current Release qualification and packaging gates. Retain the previous releases' historical requirements.
- Clarify application-local screensaver setup and document deferred native Windows integration. Establish the v1.1.x maintenance scope.

## v1.1.0-rc.2 pending independent acceptance

- Pass all 13 Release checks and the extended two-hour default, two-hour four-ball and four-hour screensaver trials. Verify eight local review artifacts.

- Correct standalone Escape exit and prioritize dismissing menus, dialogs, pending display changes, benchmarks, the screensaver and the F1 panel. Keep remappable shortcuts and existing unsaved-changes protection.

- Display the fixed Edward Teach Computing identity and project version from Unreal General Project Settings.
- Use fixed Windows installer identity defaults and retain explicit historical identity inputs.
- Verify current source and Win64 staging without the legacy JSON file while retaining older archive verification.
- Pass all 13 Release checks, both extended gameplay runs and the isolated live recovery checks. Record the blocked four-hour screensaver run before final packaging. Track deferred clean-machine audio and the other verification limitations in the [RC.2 checklist](docs/V110_RC2_ACCEPTANCE_CHECKLIST.md).


## v1.1.0-rc.1 pending independent acceptance

- Stage and verify the local source, Windows, installer and documentation candidates with both checksum manifests.
- Verify elevated all-users installation and uninstall. Record the clean-machine audio limitation.
- Pass all 13 Release checks, including the three full stability sessions, with the original failing run retained.
- Verify the Win64 Shipping package and the final installer with the approved license page.
- Carry the accepted beta.2 runtime forward into local Windows production qualification.
- Record separate numerical, library transfer, stability, installer and Shipping security evidence in the [RC.1 checklist](docs/V110_RC1_ACCEPTANCE_CHECKLIST.md).

## v1.1.0-beta.2

[Published Windows prerelease](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/tag/v1.1.0-beta.2). Public downloads passed SHA-256 and SHA-512 verification.

- Widen F1 controls based on viewport size and add a menu that jumps to existing categories without rebuilding drafts.
- Describe each benchmark next to its selector and separate trial setup and restoration text.
- Outline educational trajectories and increase the contrast, size, and spacing of lower-right physics telemetry.
- Pass the full Release qualification and complete independent technical acceptance of the frozen source.

## Development suspension

- Recorded technical acceptance of v1.1.0-beta.1 and prepared its standalone Win64 portable and Inno Setup distributions from the frozen accepted source.
- Established local historical reconstruction, preservation checks, GitHub maintenance policy and the [development resumption checkpoint](RESUME_DEVELOPMENT.md). Public licensing and distribution approval remain outstanding.

## v1.1.0-beta.1

- Add temporary screensaver presentation with application-local idle activation, scoped input dismissal and ordinary runtime restoration.
- Add named, portable playlists with ordered demonstration references, durations, repeat and shuffled order.
- Add an opt-in developmental screensaver soak to Release qualification. Native Windows .scr hosting is deferred.

## v1.1.0-alpha.7

- Add integrated runtime benchmarks, statistical results and JSON and CSV export.
- Add verified native PNG capture with clean and interface-inclusive modes, optional metadata and a remappable shortcut.
- Activate reusable Display profiles with mode discovery, a confirmation deadline and safe fallback.
- Extend Graphics Quality profiles while retaining the authored Ultra settings.
- Record alpha.6 technical acceptance in an external receipt.

## v1.1.0-alpha.6

- Add opt-in educational overlays, isolated prediction, measured SI telemetry and protected Visualization presets.
- Add per-impact synthesized audio banks, bounded acoustic controls and stable per-ball override selection.
- Extend modular preset persistence to version 6 and retain explicit legacy Audio and Visualization choices.

## v1.1.0-alpha.5

- Correct Classic 4:3 by applying the aspect at the Cine Camera crop and restoring the authored crop and focal length for Original and Wide.
- Defer qualification CSV discovery until the measured frame window ends, preserving the original capture size and performance gate.
- Restore the release verifier's exact copyright comparison to the accepted organizational identity.
- Add reusable perspective and orthographic camera profiles, orbit, pan, dolly, fit, follow and inspection.
- Add five protected factory demonstrations alongside the accepted Modern Original.
- Add scoped visual cutaways and schema version 5 with backward-compatible Original and Wide migration.

## v1.1.0-alpha.4

- Added reusable rectangular rooms, independent world-scaled surface materials and named light arrangements.
- Added validated scene staging, normal/Wide framing, explicit recommended Ball Set loads and Room/Material/Lighting editors.
- Enabled live scene reflections in custom rooms, retaining Modern Original's analytical floor projection.
- Migrated preset libraries to version 4 and extended the Release evidence for custom rooms and lights.

## v1.1.0-alpha.3

- Add reusable Ball Sets, per-instance overrides and deterministic placement.
- Run sphere pairs and room boundaries through a separate continuous fixed-step solver.
- Add independently owned mesh presentations and collision-driven pair audio.
- Preserve Modern Original and add native scaling tests and a separate live multi-ball soak.

## v1.1.0-alpha.2

- Added reusable one-ball definitions, validated diameter and mass settings, and seven protected materials.
- Activated ball and material preset dependency transfers, snapshot values, and safe material preview.
- Preserved the original solver and taught the application to suppress the checkerboard projection for custom appearances.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## v1.1.0-alpha.1

- Separate complete-library transfer and working export from individual preset bundles. Add per-record import decisions and explicit Restore confirmation.
- Require explicit linked component selection, separate local demonstration edits from shared changes, and allow conversion to an independent preset.
- Present Apply, Discard Changes and Cancel before replacing pending edits and at ordinary Windows application-close boundaries.
- Add named presets, reusable linked components, independent demonstrations, portable imports and exports, and the protected Modern Original.
- Migrate existing preferences into the preset library and protect applied working values and editable drafts when changing presets.
- Give F1 controls collapsible sections, taller buttons and inputs, and tooltips for the existing rendering controls.

## v1.0.0 - independently accepted internal Windows baseline

- Advance the product identity to v1.0.0 while preserving the accepted runtime and assets.
- Verify production archive identity, standalone behavior and review authorization separately.
- Record independent technical acceptance of both frozen archives. Clean-machine compatibility and public distribution authorization remain open.

## v0.9.0 - release preparation

- Configure packaged startup and add an Exit control for the standalone game.
- Store packaged-game preferences in per-user local application data.
- Separate distributable settings from the editor automation configuration and bind the sanitized source staging fingerprint to the qualified workspace.
- Document Win64 dependencies, installation, build steps, distribution contents, licensing and production release readiness.

## v0.8.0 - automated testing

- Correct TEST-080-001 by allowing ordinary Python test children 10 seconds and limiting the 0.3-second deadline to the intentional timeout fixture. All 28 tests passed in six Windows runs and three Ubuntu runs under WSL. The corrected revision passed all 13 Release checks.
- Consolidate qualification profiles, dependencies, captured command evidence, live probes and release-gate verification.
- Add matched native-resolution image and performance comparisons, an owned standalone soak and Windows loopback verification.
- Retain the accepted runtime, original collision events, authored Ultra renderer and 512-frame Windows audio configuration.

## v0.7.0 - performance optimization, independently accepted

- Reduce the Windows mixer callback from 1,024 to 512 frames at 48 kHz and verify the change with speaker-loopback measurements.
- Add Unreal Insights scopes for world tick, fixed-step playback, presentation, telemetry and collision audio.
- Record repeatable 1080p and 4K performance trials, an extended gameplay run and per-process memory measurements.
- Retain the accepted Ultra renderer and the v0.4.0 moving-shadow and temporal-noise waivers.

## v0.6.0 - collision audio, independently accepted

- Expose exact collision events from the analytical solver and drive bounded spatial Unreal audio from the fixed-step playback batch.
- Add three original synthesized PCM bounce variants, including a configurable front-boundary wall sound.
- Add the Audio panel section, test preview, volume controls, restore operation and remappable mute.
- Migrate version-1 preferences and retain the accepted renderer and gameplay architecture.

## v0.5.0 - demonstration controls

- Add native Slate playback, physics, camera, renderer and diagnostic controls.
- Drive the existing analytical solver at 120 fixed steps per simulated second, with pause, reset, single-step and four playback rates.
- Persist versioned local preferences and configurable shortcuts with validation and Restore Defaults.
- Add standalone playback tests, Unreal settings and rendering-policy automation, and exact-resolution interface evidence.

## v0.4.0 - advanced rendering, independently accepted 2026-12-08

- Center the fixed 18 mm camera and add a neutral surround outside the collision room.
- Add an adjustable rough dielectric floor instance with the original 60.96 cm grid.
- Tune area lights, VSM contact shadows, fixed exposure and Lumen gathering and reflection quality.
- Add exact-resolution rendering capture and measurement tools and a v0.4.0 evidence path in the release packager.
- Improve the floor shadow with a stronger, smaller key, reduced fill and skylight, and a shorter contact-shadow reach.
- Add paired consecutive-frame shadow comparisons, an isolated Lumen diffuse diagnostic, and a static Path Tracer convergence comparison.
- Record the explicit L03 moving-shadow stability and L04 temporal-noise waivers. Retain the failed measurements and their evidence.

## v0.3.0 - independently accepted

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
