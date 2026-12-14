# User guide

The ball runs autonomously. Press **F1** to show or hide the control panel and **F2** for diagnostics. **Escape** first dismisses the active menu, dialog or runtime mode. With those clear, it closes the control panel or requests a clean standalone exit. Unsaved settings show Apply, Discard or Cancel. Use the category picker or mouse wheel to reach the lower groups. Text input takes precedence over ordinary gameplay shortcuts while editing a field.

- **Playback** controls pause, resume, reset, single-step and rate. Pause before stepping.
- **Physics** changes are applied together with a reset. See [demonstration controls](DEMONSTRATION_CONTROLS.md) for units and ranges.
- **Camera** offers the original and wide views, room-relative fixed views, Orbit, Automatic Fit, Follow Ball and Inspection. See [camera controls](CAMERA_CONTROLS.md).
- **Demonstration** loads a complete factory or custom scene. See [factory demonstrations](FACTORY_DEMONSTRATIONS.md) and [preset composition](DEMONSTRATION_PRESETS.md).
- **Graphics Quality** offers presets, dynamic shadows and additional floor reflection. Ultra is the authored default. See [graphics quality](GRAPHICS_QUALITY_PRESETS.md).
- **Display** sets resolution, window mode, VSync, FPS limit, scale and aspect. A confirmation protects disruptive changes. See [display configuration](DISPLAY_CONFIGURATION.md).
- **Benchmarks** measures the current demonstration or compares configurations. Export completed trials to JSON or CSV. See [integrated benchmarks](INTEGRATED_BENCHMARKS.md).
- **Screenshots** captures the displayed game pixels with or without the visible interface. Press **F12** or use the panel. See [screenshot capture](SCREENSHOT_CAPTURE.md).
- **Audio** offers master and bounce levels, mute, spatial sound, front wall sound and a test sound. See [audio controls](AUDIO_CONTROLS.md).
- **Interface and shortcuts** lets you apply scale, opacity and key changes. See [input bindings](INPUT_BINDINGS.md).
- **About**, **Restore defaults** and **Exit Amiga Boing** are in the final group. The Exit control appears in standalone gameplay.

The game stores [preferences](SETTINGS.md) per user. It uses Unreal's high-DPI game mode so Windows can keep the game client at native pixels. Use the in-game Display section to request supported output modes and adjust the internal rendering scale. The ordinary window can also be resized while running.

## Customize one ball

Open F1 and expand Ball to set the diameter, mass or density, and starting position and orientation. Set starting linear velocity and spin in Physics. Apply Ball and Reset validates the sphere against the room before changing the rendered scale or analytical collision radius.

In Material, load a factory surface or a named custom material. Use Preview Material to inspect draft values, Apply Material to retain them, or Discard Material Changes to return to the applied values. The Presets section saves separate Ball and Ball Material records. To save a ball with an edited appearance, first save the appearance as a named material and load it. Complete demonstrations can also hold an independent snapshot.

See [ball definitions](BALL_DEFINITIONS.md), [factory materials](BALL_MATERIALS.md) and [material parameters](MATERIAL_PARAMETERS.md).

## Build and share a demonstration

1. Open **Demonstration** in F1 and load a factory example. Modern Original preserves the single-ball starting scene. Physics Laboratory shows multi-ball interactions with telemetry.
2. Use **Ball Set** to add, duplicate or edit spheres. Placement, diameter and room changes require a validated apply and reset. The 64-ball implementation cap describes configuration validation. Actual real-time performance depends on interactions and hardware. [Ball Sets](BALL_SETS.md)
3. Open **Room**, **Room Materials** and **Lighting** for room dimensions, procedural surfaces and light arrangements. Preview supported material and lighting changes before applying them. [Room definitions](ROOM_DEFINITIONS.md), [surfaces](ROOM_MATERIALS.md), [lighting](LIGHTING_PRESETS.md)
4. Select a complete-envelope camera for normal play or an inspection camera for a deliberate close-up. Orbit and Follow Ball may crop other balls. Presentation cutaways can make the boundaries of the room visible from outside. [Camera controls](CAMERA_CONTROLS.md)
5. Choose a shared **Audio** profile and optional per-ball overrides. Use **Visualization** for trajectories, vectors, energy, momentum and contact observations. [Audio profiles](AUDIO_PROFILES.md), [override policy](AUDIO_OVERRIDE_POLICY.md), [physics telemetry](PHYSICS_TELEMETRY.md)
6. Use **Presets** to save a reusable component or a complete demonstration. Choose a linked preset to follow its selected reusable components, or a snapshot to retain its resolved values. Duplicate factory presets before editing them. Export a demonstration with its dependencies or export the complete library. The import preview lets you keep, replace, copy or cancel conflicting records. [Import and export](PRESET_IMPORT_EXPORT.md)

## Capture and measure

Use **Benchmarks** for a fixed or moving scenario and let the trial finish before exporting JSON or CSV. The results distinguish measured statistics from unavailable Shipping metrics. Use **Screenshots** or **F12** to capture displayed pixels as PNG, with or without the interface. Display resolution and internal render scale are separate settings. Use **Keep Changes** to confirm a new mode or let the timeout restore the previous one. [Benchmarks](INTEGRATED_BENCHMARKS.md), [screenshots](SCREENSHOT_CAPTURE.md), [display recovery](DISPLAY_RECOVERY.md)

## Screensaver and playlists

Open **Screensaver** in F1. Pick a demonstration or playlist, choose a temporary audio policy and start the screensaver. Automatic activation is off until enabled explicitly and measures application-local inactivity. Escape normally restores the previous working demonstration and controls. Playlist entries reference named demonstrations and can have individual durations. Screensaver mode is an application presentation feature. Windows controls authentication and workstation lock. [Screensaver](SCREENSAVER_MODE.md), [playlists](DEMONSTRATION_PLAYLISTS.md)

## Troubleshooting

- If Windows reports a missing runtime, install the Microsoft x64 Visual C++ Redistributable from the link in the [installation guide](INSTALLATION.md).
- If the panel is crowded, collapse unused sections and scroll or adjust its manual scale. The platform DPI factor still applies. [Interface controls](USER_INTERFACE.md)
- If a resolution is rejected or the display is interrupted, wait for automatic rollback and choose a supported mode. [Display recovery](DISPLAY_RECOVERY.md)
- If a preset import is rejected, check the conflict preview and referenced components. Keep a complete library export before restoring a different one. [Presets and recovery](PRESET_IMPORT_EXPORT.md)
- If sound is missing, select the intended Windows output endpoint, verify mute and volume and use the Audio test sound. [Audio controls](AUDIO_CONTROLS.md)
