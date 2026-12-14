# Keyboard bindings

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

| Action | Default key |
| --- | --- |
| Show or hide controls | F1 |
| Pause or resume simulation | Space |
| Reset simulation | R |
| Toggle diagnostics | F2 |
| Dismiss the active control or mode, or request standalone exit | Escape |
| Toggle mute | F4 |
| Capture a PNG | F12 |

The shortcuts apply to the focused Boing playback viewport and its panel only. Click the game viewport once if focus remains in an editor window. Escape dismisses an open dropdown or cancels a modal first. In gameplay it dismisses the screensaver, reverts pending display confirmation or cancels a benchmark and restores its previous state. Once those controls are clear, Escape dismisses F1 even if an editable field has focus. The next press requests a normal standalone exit and offers Apply, Discard Changes or Cancel when required. With the panel closed in PIE, Unreal Editor retains its Stop PIE shortcut. Alt+F4 and the native window close button use the same unsaved-changes protection in standalone. Outside the Boing viewport, editor commands such as R scale mode, Space transform-gizmo cycling, F2 rename and Shift+F1 documentation retain their normal routing. The project's F11 fullscreen binding stays available.

The Keyboard section accepts Unreal key names such as `F3`, `SpaceBar`, `R`, and `Escape`. Apply shortcuts validates all seven together and saves them. Keys must be valid distinct digital keyboard keys. Presses with modifiers and held-key repeats do not dispatch demonstration shortcuts. While a field has focus, typing stays in that field. Escape can still dismiss the panel when assigned to Close. Reassigning Close changes the ordinary close/exit shortcut. Escape remains the recovery key for menus, dialogs, display previews, benchmarks and the screensaver.

## Advanced camera gestures

With F1 hidden and the game viewport focused, hold the right mouse button and drag to rotate. Middle-button drag pans. The wheel dollies or changes orthographic width. Shift-wheel changes perspective field of view. The authored Original and Wide cameras keep their existing input behavior. See [camera controls](CAMERA_CONTROLS.md).
