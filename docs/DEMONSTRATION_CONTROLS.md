# Demonstration controls

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Press **F1** to open the controls. Use **Jump to category** to scroll directly to a section. The menu expands ordinary sections and keeps your existing fields and drafts. The room and camera groups retain their own subheadings. You can also scroll and expand sections directly.

Pause freezes the simulation clock and presented ball. Resume continues with any fractional fixed-step remainder from before the pause. Step is available while paused and advances precisely 1/120 simulated second. Playback rates are 0.25×, 0.5×, 1× and 2×. They change the number of fixed steps scheduled over real time. Unreal UI, camera rendering, and diagnostics continue to run during a demonstration pause.

Reset restores the configured start position, velocity, mesh orientation, elapsed time and per-face impact counters. It retains the current pause state. Physics changes take effect together through **Apply physics and reset**. Playback rate, view, rendering and appearance apply live.

Factory physics uses gravity 980 cm/s², restitution 1, position (0, 0, 400) cm, velocity (400, 220, 1,200) cm/s and spin (0.9, 1.7, 0.45) rad/s with rotation enabled. Gravity accepts 0–5,000 cm/s², restitution 0–1, and linear and angular components up to ±5,000 cm/s and ±20 rad/s respectively. Zero gravity leaves inertial flight and boundary collisions. Zero restitution removes the normal rebound velocity on impact while leaving tangential components unchanged. Gravity keeps a resting sphere at the floor once rebound ends. Disabling rotation holds the mesh's initial orientation. The controls reject non-finite values.

**Default camera** is the accepted fitted v0.4.0 view. **Wide camera** adds a 475 cm axial retreat to the same fixed camera. The retreat increases the sphere envelope's clearance on every frustum side. Both retain the authored 18 mm lens and 16:9 composition. The F1 Camera section saves the applied profile or stages new camera settings. Advanced envelope and inspection views are available in the same gameplay world. See [camera controls](CAMERA_CONTROLS.md). Gameplay remains pawn-free.

The **Graphics Quality** section controls live post-processing, dynamic shadows and additional floor reflection. Ultra restores the authored Modern Original settings. The floor switch controls the analytical sphere projection in Modern Original and the clear-coat contribution on custom floors. Ordinary PBR reflections can remain visible. See [graphics quality presets](GRAPHICS_QUALITY_PRESETS.md) for actual mappings and measured differences. The v0.4.0 L03 and L04 waivers remain recorded.

The **Display** section independently sets the window, output resolution, internal rendering scale and aspect. The panel also offers [integrated benchmarks](INTEGRATED_BENCHMARKS.md) and [PNG capture](SCREENSHOT_CAPTURE.md). See [display configuration](DISPLAY_CONFIGURATION.md) and [display recovery](DISPLAY_RECOVERY.md).

F1 groups the existing controls in independently collapsible sections. In Presets, select a category and a named record. Use **Save working as new** to create a component or independent demonstration. Select **Create linked** to explicitly choose the named components of a complete demonstration by stable ID. See [preset architecture](PRESET_ARCHITECTURE.md) and [import and export](PRESET_IMPORT_EXPORT.md).

Playback also controls the emission of bounce sounds. Pause and reset stop active voices, and advancing a single step can sound an actual impact. See [audio controls](AUDIO_CONTROLS.md).
