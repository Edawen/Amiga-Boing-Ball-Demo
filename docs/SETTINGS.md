# Demonstration settings

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

The demonstration saves its preferences to `Saved/Config/BoingDemo.json`. Version 1 is a JSON object with a required integer-equivalent `version` of 1 and the following fields.

| Fields | Format |
| --- | --- |
| `gravity`, `restitution` | Numbers in the documented physics ranges |
| `initial_velocity`, `angular_velocity` | Arrays of three numbers in XYZ order |
| `rotation`, `shadows`, `reflection`, `diagnostics` | Booleans |
| `playback_speed` | 0.25, 0.5, 1 or 2 |
| `quality` | 0 Low, 1 Medium, 2 High, 3 Ultra |
| `ui_scale`, `ui_opacity` | Numbers in 0.75–1.50 and 0.65–1.00 respectively |
| `keys` | Five distinct Unreal key names in action-table order |

Missing, malformed, oversized, unsupported version, or out-of-range settings load the factory snapshot. Each apply validates the complete proposed snapshot and saves it using a temporary sibling. A failed validation leaves the running preferences unchanged. Restore Defaults saves the factory values, resets the run, returns to the authored camera and refreshes the displayed fields. Camera selection, panel visibility, pause, elapsed time, position, velocity state and impact counters are session-local.

See the [controls](DEMONSTRATION_CONTROLS.md) for units and boundary cases and the [keyboard bindings](INPUT_BINDINGS.md) for key order.
