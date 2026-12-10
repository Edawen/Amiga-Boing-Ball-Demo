# Amiga Boing — v1.1.0 Master Development Plan

## 1. Organization and baseline

Edward Teach Computing

Copyright © 2026 Edward Teach Computing. All rights reserved.

Amiga Boing v1.0.0 has received independent technical acceptance as the internal Windows production baseline.

Preserve both frozen v1.0.0 archives, their acceptance receipt, all earlier accepted releases and historical candidates unchanged.

Clean-machine compatibility and public distribution authorization remain outstanding. Do not represent internal acceptance as public distribution authorization.

Android development is deferred until v2.0.0.

## 2. Development objective

Transform Amiga Boing into a modular, customizable graphics and physics demonstration system.

The complete v1.1.0 feature scope includes:

1. Multiple bouncing balls with analytical ball-to-ball collision physics.
2. Ball customization.
3. Room customization.
4. Advanced camera controls.
5. Independently reusable named component presets.
6. Complete demonstration presets.
7. Classic Amiga demonstration mode.
8. Categorized collapsible control interface.
9. Lighting customization.
10. Advanced material controls.
11. Educational physics visualization.
12. Audio customization.
13. Integrated benchmark mode.
14. Runtime screenshot capture.
15. Display configuration.
16. Screensaver mode and demonstration playlists.

Video recording is outside the v1.1.0 scope.

Do not begin Android development.

## 3. Persistent development instructions

Read all applicable global, shared Unreal Engine and project-specific AGENTS.md files.

Read the current architecture, HANDOFF.md, TODO.md and qualification documentation.

Maintain a persistent v1.1.0 master requirements document and a separate acceptance checklist for each prerelease milestone.

After context compaction, reread the current milestone checklist and applicable requirements.

Maintain comprehensive educational internal source documentation and external Markdown documentation.

Do not add redundant source-file revision histories.

## 4. Preset architecture

Implement a modular, versioned preset system.

Support independently reusable categories:

- Ball definitions.
- Ball materials.
- Ball sets.
- Room definitions.
- Room materials.
- Lighting profiles.
- Audio profiles.
- Physics profiles.
- Camera profiles.
- Rendering profiles.
- Display profiles.
- Visualization profiles.
- Complete demonstrations.

A ball set contains multiple ball instances with independent initial positions, velocities, orientations and references to ball definitions.

A room may optionally identify a recommended ball set, but loading a room alone must not unexpectedly replace current balls.

A complete demonstration combines all applicable component profiles.

Store all user-created presets in one versioned JSON library.

Keep immutable factory defaults in protected application resources.

Support:

- Factory Default.
- User Default.
- Current Working Configuration.

Factory presets cannot be modified, deleted or renamed through ordinary user operations.

Users may duplicate factory presets and modify the copies.

Allow user-default assignments independently for every supported category.

Support linked demonstrations and independent snapshot demonstrations.

Use stable identifiers separate from display names.

Implement dependency validation, reference tracking and protection against deleting or modifying referenced presets unexpectedly.

Provide:

- Create.
- Load.
- Save.
- Save As.
- Duplicate.
- Rename.
- Delete.
- Set as User Default.
- Restore Factory Default.
- Import.
- Export.

Support exporting an individual preset, a complete demonstration with dependencies, or the entire library.

Imports must be validated and applied transactionally.

Never silently discard unsaved changes.

Use atomic file replacement, backups, concurrent modification detection and recovery from malformed JSON.

Preserve existing v1.0.0 preferences through a documented migration mechanism.

## 5. Multiple-ball architecture

Preserve the original qualified single-ball solver and its exact numerical reference.

Develop the multi-ball solver as an independently testable extension sharing appropriate mathematical primitives.

Support analytical or equivalent continuous collision detection for:

- Sphere-to-sphere impacts.
- All room boundaries.
- Simultaneous impacts.
- Multiple impacts within one timestep.
- Unequal masses.
- Unequal radii.
- Elastic and inelastic collisions.

Prevent tunneling, invalid overlap, unbounded collision loops and numerical instability.

Preserve fixed-step simulation.

The proposed initial supported maximum is 64 balls, subject to qualification.

Provide validated manual and deterministic procedural placement methods.

Document friction and angular momentum behavior explicitly.

Do not silently change the qualified original rotation behavior.

## 6. Scene customization

Support configurable ball dimensions, colors, checkerboard divisions, procedural patterns, metallic, roughness, specular and supported material properties.

Support configurable room width, depth, height, individual surface materials, grid spacing, grid color and line width.

Generate room geometry and mathematical boundaries from the same validated definition.

Support multiple configurable lights with individually editable positions, colors, intensities, orientations, source dimensions and shadow settings.

Extend or supplement the existing reflection system to support multiple independently moving balls and their actual material parameters.

Preserve the accepted v1.0.0 visual appearance as an immutable factory demonstration.

## 7. Camera and interface

Provide fixed, wide, orbit, pan, zoom, follow-ball and appropriate inspection views.

Distinguish cameras intended to preserve the complete movement envelope from deliberate close-up inspection cameras.

Preserve pawn-free gameplay.

Reorganize the Slate interface into categorized collapsible sections.

Retain DPI scaling, manual scaling, opacity, keyboard remapping and hidden-interface operation.

Distinguish immediate settings from structural changes requiring validation and reset.

Apply structural changes transactionally.

## 8. Complete demonstrations

Provide factory demonstrations including:

- Modern Original, preserving v1.0.0.
- Classic Amiga, retro-inspired.
- Color Spectrum.
- Christmas Ornaments.
- Metallic Showcase.
- Physics Laboratory.

All factory demonstrations and their protected component definitions must remain immutable.

Christmas Ornaments should demonstrate multiple independently customized glossy and metallic balls, reusable festive lighting, reusable room materials and a suitable audio profile.

Users must be able to reuse these components in other demonstrations.

## 9. Educational visualization

Provide optional overlays for:

- Actual trajectories.
- Predicted trajectories where supported.
- Velocity vectors.
- Angular velocity.
- Collision normals.
- Contact positions.
- Impulses.
- Ball identification.
- Energy.
- Momentum.
- Collision statistics.
- Simulation timing.

Use actual production simulation data.

Distinguish predictions from recorded history.

## 10. Audio customization

Extend audio profiles to support configurable floor, wall, ceiling, front-boundary and ball-to-ball impact sounds.

Provide selectable original synthesized sound profiles, volume, pitch variation, attenuation and bounded voice concurrency.

Allow optional per-ball audio overrides.

Preserve the existing default audio profile and accepted 512-frame Windows callback setting.

Document audio asset provenance.

## 11. Benchmark, screenshot and display functionality

Provide user-facing benchmark profiles and JSON/CSV export.

Use actual available CPU, GPU, frame-time, simulation, memory and audio measurements.

Provide runtime PNG screenshot capture with configurable output location and optional interface inclusion.

Restore temporary screenshot and benchmark settings after completion or cancellation.

Provide display resolution, window mode, monitor selection, VSync, frame-rate limit and supported aspect-ratio controls.

Implement confirmation countdown and automatic recovery for potentially disruptive display changes.

## 12. Screensaver functionality

Implement application-level screensaver mode.

Support manual activation, configurable idle activation, hidden controls, hidden cursor, audio policy, frame-rate limits and playlists of complete demonstration presets.

Implement appropriate dismissal and settings recovery.

Do not represent screensaver mode as a security lock.

Evaluate optional Windows .scr integration using an isolated Windows-specific launcher.

Native .scr integration is optional pending practical compatibility findings.

## 13. Development milestones

Proceed through the following milestones individually:

- v1.1.0-alpha.1: Preset architecture and categorized interface foundation.
- v1.1.0-alpha.2: Ball and material customization.
- v1.1.0-alpha.3: Multiple-ball physics.
- v1.1.0-alpha.4: Room, lighting and reflection customization.
- v1.1.0-alpha.5: Camera and complete demonstration presets.
- v1.1.0-alpha.6: Educational visualization and audio customization.
- v1.1.0-alpha.7: Benchmark, screenshot and display functionality.
- v1.1.0-beta.1: Screensaver mode and integration.
- v1.1.0-beta.2: Comprehensive testing.
- v1.1.0-rc.1: Production qualification.
- v1.1.0: Stable Windows release.

Do not advance automatically between milestones.

Every milestone requires independent review and explicit authorization before advancing.

## 14. Qualification

Extend the existing qualification framework.

Retain all established regression tests and numerical references.

Preserve historical rendering waivers and documented performance limitations.

Add behavioral tests for every new subsystem.

Use actual production implementation functions in tests.

Maintain Windows standalone Shipping compatibility.

Keep the shared simulation, preset and rendering architecture suitable for future Android support.

Preserve all 440 MCP fixture files and accepted historical archives.

## 15. Release packaging

Use the established verified temporary-archive promotion process.

Each prerelease source archive must include:

- Complete applicable source.
- Required Unreal assets.
- Project configuration.
- Documentation.
- Test infrastructure.
- Current qualification evidence.
- Acceptance checklist.
- RELEASE_MANIFEST.json.

Create standalone Win64 distributions at integration checkpoints where practical and require complete source and Shipping distributions for the release candidate and stable release.

Preserve every independently accepted prerelease archive.

## 16. Current authorization

Only v1.1.0-alpha.1 is authorized by this task.

The complete master plan establishes future requirements but does not authorize implementation of subsequent milestones.

Begin by creating the master design documentation and the alpha.1 acceptance checklist.

Implement only the alpha.1 preset architecture and categorized interface foundation.

Pause for independent review after packaging alpha.1.

Do not begin alpha.2.