# Keyboard bindings

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

| Action | Default key |
| --- | --- |
| Show or hide controls | F1 |
| Pause or resume simulation | Space |
| Reset simulation | R |
| Toggle diagnostics | F2 |
| Close an open panel | Escape |
| Toggle mute | F4 |
| Capture a PNG | F12 |

The shortcuts apply to the focused Boing playback viewport and its panel only. Click the game viewport once if focus remains in an editor window. Escape is consumed by the open panel when a text field is unfocused. With the panel closed, the editor can still use Escape to stop PIE. Outside the Boing viewport, editor commands such as R scale mode, Space transform-gizmo cycling, F2 rename and Shift+F1 documentation retain their normal routing. The project's F11 fullscreen binding stays available.

The Keyboard section accepts Unreal key names such as `F3`, `SpaceBar`, `R`, and `Escape`. Apply shortcuts validates all seven together and saves them. Keys must be valid distinct digital keyboard keys. Modifier keys, chord presses, held-key repeats and shortcuts during editable text focus are excluded from demonstration dispatch.

## Advanced camera gestures

With F1 hidden and the game viewport focused, hold the right mouse button and drag to rotate. Middle-button drag pans. The wheel dollies or changes orthographic width. Shift-wheel changes perspective field of view. The authored Original and Wide cameras keep their existing input behavior. See [camera controls](CAMERA_CONTROLS.md).
