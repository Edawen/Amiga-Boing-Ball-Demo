# Amiga Boing v1.1.0 master design

The Windows v1.0.0 internal production baseline is the regression reference. Preserve accepted archives, historical candidates, qualification evidence, acceptance receipts and the MCP fixtures. Clean Windows compatibility and public distribution authorization remain outstanding. Use Edward Teach Computing source documentation standards, persistent milestone checklists and independent review after verified packaging.

## Presets and factory demonstrations

Use one versioned JSON library for user presets. Independently named and reusable categories are ball definitions, ball materials, ball sets, rooms, room materials, lighting arrangements, audio, physics, cameras, rendering, display, visualization and complete demonstrations. Each has an immutable Factory Default, a selectable user default, a working configuration and named customs. Factory records support duplication, while ordinary operations cannot edit, rename or delete them. The immutable Modern Original demonstration preserves the accepted v1.0.0 appearance and behavior, including the solver, authored room, sphere, lighting, rendering and Windows 512-frame audio callback.

Stable IDs survive name changes. Create, load, save, duplicate, rename, delete, import and export use validated data. Linked demonstrations resolve reusable components. Independent snapshots preserve values. Track references and warn before changing referenced records. Provide conflict resolution, transactional imports, atomic replacements, backups, stale-writer detection, malformed recovery, unsaved-edit protection and v1.0.0 migration.

The alpha.1 review requires explicit selection of each operational component by name. Editing a linked demonstration separates local playback and interface settings from its component references. Make Independent freezes its effective values. Library export carries all named records and user-default assignments, and working export captures a separate independent snapshot. Restore and merge require preview. Merge offers Keep Existing, Replace, Import as New and Cancel and identifies local dependents before shared replacement. Loading and ordinary Windows application close present Apply, Discard Changes and Cancel when edits require attention.

Christmas Ornaments combines individually colored, differently sized glossy ornament balls in a reusable ball set, customized room and surfaces, festive lighting, audio, physics, camera, rendering and display profiles. A room may recommend a ball set. Loading the room alone leaves the current balls in place. Loading the complete demonstration applies all its components. Portable JSON export includes dependencies. Final immutable demonstrations are Modern Original, Classic Amiga, Color Spectrum, Christmas Ornaments, Metallic Showcase and Physics Laboratory. Users can duplicate and customize them.

## Simulation and ball appearance

Keep the qualified original single-ball solver and numerical reference. Introduce an independent deterministic fixed-step multi-ball solver with sphere–sphere and sphere–room continuous collision detection, multiple events per step, simultaneous events, unequal mass and diameter, elasticity and inelasticity, deterministic placement, independent angular velocities and per-ball statistics. Prevent tunneling, invalid overlap and unbounded contact loops. Qualify an initial proposed ceiling of 64 balls and test conservation of momentum and mechanical energy under suitable conditions.

Independent physical ball properties include diameter, mass and density, starting position, velocity and rotation. Independent appearance includes colors, checker divisions, surface pattern, metallic, roughness, specular, emissive and clear coat where supported. Patterns rotate with each sphere. Immutable materials are Original red-and-white checkerboard, Chrome with mirror-like response, warm Gold, softer polished Silver, Beach Ball with procedural configurable longitudinal panels, per-panel colors and optional pole caps, Glossy Ornament and Matte Solid.

## Room, lighting and camera

Generate geometry and collider boundaries from one validated width, depth and height definition. Structural changes reconstruct and reset. Assign independent floor, ceiling, back, left and right materials with Apply to All Surfaces. Immutable room materials include the original measurement grid, red-and-white checks, black-and-white checks and solid color. Support custom colors, physical cell dimensions, grid spacing, line width and color, optional overlay, roughness, metallic, specular and reflection. Use live scene reflections for custom rooms and multiple spheres when supported and qualified. Modern Original retains its qualified analytical floor implementation.

Named light arrangements contain multiple individually enabled lights with applicable type, position, orientation, color or temperature, intensity, attenuation radius, source dimensions and shadows. Protect the original arrangement. Camera profiles offer original and wide, front, side, overhead, orbit, pan, zoom, following a selected ball, automatic framing and close inspection. Distinguish envelope-safe demonstration views from intentional cropping. Keep pawn-free gameplay.

## Controls and rendering

Categorize and collapse F1 controls while preserving DPI, manual scale, opacity and remapping. Fix clipped descenders in buttons, dropdowns and text inputs with readable font sizes, centered text, padding and a minimum around 32 Slate units at scale 100%. Verify 1080p, 4K and multiple manual scales. Present only implemented runtime controls.

Clarify Dynamic Shadows and Floor Reflection against actual code and runtime effect. Explain all rendering controls. Low, Medium and High primarily tune Lumen Final Gather Quality and Lumen Reflection Quality. Ultra restores authored values. Protect the v1.0.0 Ultra factory profile. Later graphics presets require measured visual and performance comparisons.

## Education, audio and Windows integration

Show measured trajectory history, labeled predictions where supported, velocity and angular velocity, contact normals and positions, impulses, ball IDs, linear and rotational kinetic and potential energy, momentum, counters and time. Use the mathematical simulation's actual data.

Provide named original synthesized Original, Classic Retro, Soft, Metallic, Bells and Silent audio profiles. Configure floor, wall, ceiling, front and ball contacts, levels, pitch, spatial attenuation, thresholds and bounded voice counts. Optional ball overrides preserve independent reuse. Document provenance and preserve the Windows 512-frame default.

Export runtime CPU, GPU, frame, simulation, memory and audio benchmark measurements to JSON and CSV. Capture PNG to a selected directory with optional UI. Display controls cover resolution, window mode, monitor, VSync, FPS and supported aspect ratios, with a confirmation countdown and recovery. Screensaver mode provides manual and idle activation, hidden controls and cursor, audio and frame limits, and demonstration playlists. Evaluate optional Windows .scr integration subject to practical compatibility. Video recording is excluded. Android development is deferred until v2.0.0. Preserve shared cross-platform architecture.

See the [feature matrix](V110_FEATURE_MATRIX.md), [roadmap](V110_DEVELOPMENT_ROADMAP.md) and [alpha.1 checklist](V110_ALPHA1_ACCEPTANCE_CHECKLIST.md).

Alpha.2 activates one Ball and one Ball Material without replacing the accepted solver. See the [checklist](V110_ALPHA2_ACCEPTANCE_CHECKLIST.md), [structural values](BALL_DEFINITIONS.md) and [material guide](BALL_MATERIALS.md).

The [alpha.3 checklist](V110_ALPHA3_ACCEPTANCE_CHECKLIST.md) tracks Ball Sets and the independent solver. See the [multi-ball architecture](MULTI_BALL_ARCHITECTURE.md) for application paths.

The [alpha.4 checklist](V110_ALPHA4_ACCEPTANCE_CHECKLIST.md) tracks independently reusable rooms, surfaces, lights and custom scene reflections.

## Alpha.5 camera and demonstration implementation

See [Camera architecture](CAMERA_ARCHITECTURE.md), [Demonstration presets](DEMONSTRATION_PRESETS.md) and the [alpha.5 acceptance checklist](V110_ALPHA5_ACCEPTANCE_CHECKLIST.md).

## Alpha.6 educational presentation and audio

The [alpha.6 checklist](V110_ALPHA6_ACCEPTANCE_CHECKLIST.md) tracks the concrete delivery. Modern Original keeps both overlays disabled and the accepted Original sound. Other factory demonstrations may opt into [Visualization](VISUALIZATION_ARCHITECTURE.md) and the [named audio banks](AUDIO_PROFILES.md).
