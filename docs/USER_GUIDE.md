# User guide

The ball runs autonomously. Press **F1** to show or hide the control panel, **F2** for diagnostics, or **Escape** to close the panel. Use the mouse wheel to reach the lower groups. Text input takes precedence over gameplay shortcuts while editing a field.

- **Playback** controls pause, resume, reset, single-step and rate. Pause before stepping.
- **Physics** changes are applied together with a reset. See [demonstration controls](DEMONSTRATION_CONTROLS.md) for units and ranges.
- **Cameras** offers the default and wide views. Both are fitted to the motion envelope.
- **Rendering** offers presets, dynamic shadows and floor reflection. Ultra is the authored default.
- **Audio** offers master and bounce levels, mute, spatial sound, front wall sound and a test sound. See [audio controls](AUDIO_CONTROLS.md).
- **Interface and shortcuts** lets you apply scale, opacity and key changes. See [input bindings](INPUT_BINDINGS.md).
- **About**, **Restore defaults** and **Exit Amiga Boing** are in the final group. The Exit control appears in standalone gameplay.

The game stores [preferences](SETTINGS.md) per user. It uses Unreal's high-DPI game mode so Windows can keep the game client at native pixels. To change display scaling or resolution, use Windows Display settings and relaunch. The ordinary window can also be resized while running.

## Customize one ball

Open F1 and expand Ball to set the diameter, mass or density, and starting position and orientation. Set starting linear velocity and spin in Physics. Apply Ball and Reset validates the sphere against the room before changing the rendered scale or analytical collision radius.

In Material, load a factory surface or a named custom material. Use Preview Material to inspect draft values, Apply Material to retain them, or Discard Material Changes to return to the applied values. The Presets section saves separate Ball and Ball Material records. To save a ball with an edited appearance, first save the appearance as a named material and load it. Complete demonstrations can also hold an independent snapshot.

See [ball definitions](BALL_DEFINITIONS.md), [factory materials](BALL_MATERIALS.md) and [material parameters](MATERIAL_PARAMETERS.md).
