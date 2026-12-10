# Demonstration settings

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Alpha.7 saves working preferences in `Saved/Config/BoingPresets.json` for the editor and PIE. Packaged Win64 games use `%LOCALAPPDATA%/Demo_Amiga_Boing/Saved/Config/BoingPresets.json`. The current library uses schema version 7 and embeds version-3 preferences. Reusable Display values are stored alongside the preferences and existing scene components. Legacy `BoingDemo.json` version-1 and version-2 preferences remain readable for [migration](PRESET_MIGRATION.md).

| Fields | Format |
| --- | --- |
| `gravity`, `restitution` | Numbers in the documented physics ranges |
| `initial_velocity`, `angular_velocity` | Arrays of three numbers in XYZ order |
| `rotation`, `shadows`, `reflection`, `diagnostics` | Booleans |
| `playback_speed` | 0.25, 0.5, 1 or 2 |
| `quality` | 0 Low, 1 Medium, 2 High, 3 Ultra |
| `ui_scale`, `ui_opacity` | Numbers in 0.75–1.50 and 0.65–1.00 respectively |
| `keys` | Seven distinct Unreal key names in action-table order |
| `audio` | `master` and `bounce` from 0 to 1, plus Boolean `enabled`, `muted`, `spatial`, and `front` |

Migration preserves the five original bindings and existing preferences, adds factory audio levels and switches, and supplies the first free mute key among F4, F6, F7, F8, F9 and F10. The next successful save writes version 3 and adds a screenshot binding, preferring F12 when free. A missing or invalid version-2 audio object restores just the factory audio values. Transient voice state and pending observations never enter the saved file.

Missing, malformed, oversized, unsupported version, or out-of-range settings load the factory snapshot. Each apply validates the complete proposed snapshot and saves it using a temporary sibling. A failed validation leaves the running preferences unchanged. Restore Defaults saves the factory values, resets the run, returns to the authored camera and refreshes the displayed fields. Camera selection, panel visibility, pause, elapsed time, position, velocity state and impact counters are session-local.

See the [controls](DEMONSTRATION_CONTROLS.md) for units and boundary cases and the [keyboard bindings](INPUT_BINDINGS.md) for key order.
