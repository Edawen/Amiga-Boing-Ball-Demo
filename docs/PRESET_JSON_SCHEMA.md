# Preset JSON schema

The [versioned schema](preset-library.schema.json) describes three document kinds. All use stable identifiers and validated settings values.

| Format | Purpose | Contents |
| --- | --- | --- |
| library | Local application persistence | Working configuration, all custom records, user-default assignments and local screensaver preferences |
| library-export | Complete portable library | All custom records, links and explicit user-default assignments |
| bundle | Selected preset or exported working configuration | Selected ID plus the custom dependency closure |

A working export is a bundle containing one independent demonstration. It can be imported as a preset. A library export can be merged or restored. It preserves custom records and defaults without replacing the destination's working configuration.

Each component record uses its category's fields. A linked demonstration contains one ID per operational component category and stores its local rate, interface and shortcuts. An independent demonstration has empty links and owns its complete snapshot. The runtime validates canonical IDs, case-insensitive names within categories, factory immutability, category matches, complete dependency graphs and engine keyboard values. Factory references resolve to protected records supplied by the app.


Alpha.3 writes library schema version 3. Every preset value has the version-2 settings, `wide`, `ball`, `material` and `ball_set`. A Ball Set contains `placement` (`manual` or `grid`), `seed` (an unsigned 32-bit integer), `last_id` and an `instances` array in display order. Each instance has an ID, a name, a named `ball_id` or embedded `ball`, and optional `material_id`, embedded `material` and physical overrides. An omitted material inherits the named Ball's reference. Each instance ID is a canonical positive decimal string, which preserves all 64 bits in JSON readers. The allocation counter uses the same encoding, accepts `"0"` for a set that has never allocated an ID and must be at least as high as every stored instance ID.

Local `working` additionally stores `resolved_balls` in ascending ID order. Each row contains the matching ID and name, an effective `ball` with an empty material ID, and the effective `material`. Portable independent demonstrations store those values as embedded instances, with placement already resolved. A linked demonstration stores an explicit `ball-set` component ID. Bundles follow custom Ball Set, Ball and Ball Material references transitively. Factory IDs are available from the program.

Schema versions 1 and 2 remain readable. The JSON schema checks document shape and scalar ranges. The native validator also checks numeric identity uniqueness, typed references, room bounds and starting overlap.

## Version 4

Version 4 adds `room`, `room_material`, `surfaces` and `lighting` to each preset value. Room size is `size_cm` in X/Y/Z order. Its `materials` array has five stable IDs or empty local slots. `surfaces` contains five complete material values in Floor, Ceiling, Back, Left and Right order. Lighting records store an `authored` flag and a bounded array of identified emitters. Version 4 retains the version-3 Ball Set representation and keeps the older document definitions available for migration.

## Version 5

Each value includes a camera object. Mode and projection have stable integer codes. Positions, targets, pan and lens distances are in centimeters. Angles and field of view are in degrees. The follow ID is a canonical 64-bit decimal string. Zero means no selection. The wide flag is retained for compatibility and must agree with Wide mode. All three formats retain their existing dependency and factory-reference conventions.

## Version 6

Every value adds closed objects `audio_profile` and `visualization`. Audio stores five sound banks in Floor, Wall, Ceiling, Pair and Front order and specifies finite pitch, distances, impact thresholds, and voice limits. The runtime also validates the full pitch interval and ensures the full-response speed is at least the impact threshold. A Ball or Ball Set instance can reference a named `audio_id`. A resolved override uses an `audio` object containing the version-2 gain and switch fields plus `profile`. Independent snapshots embed override values. Working rows cache the applied values.

Visualization stores the enabled flags, a stable selected ball identity, simulation-time durations and cadence, vector scale and line width, and eight six-digit RGB colors. Empty selection means all balls. `original-single` identifies the authored sphere. Versions 1 through 5 remain readable.

## Version 7

Every value adds a `display` object. It stores the requested width and height in output pixels, an optional local monitor ID, window mode, VSync, frame-rate cap, primary render scale and framing aspect. Width and height must either both be zero for automatic selection or both be valid pixel counts. Window mode codes 0 through 3 are Inherit, Windowed, Borderless and Fullscreen. Aspect codes 0 through 2 are Camera profile, Native and Classic 4:3. VSync uses -1 for Inherit, 0 for Off and 1 for On. Frame limits use -1 for Inherit and 0 for Uncapped, with positive limits from 15 to 1000 FPS. Render scale is zero for Inherit or 50 to 100 percent for an explicit request.

Link maps include a Display component. Hardware capability checks and fallback are local to the running application. Named records and independent snapshots retain the requested portable values. The modified settings version 3 adds the screenshot binding as a seventh key. Older settings with six bindings remain readable within the library. See [Display configuration](DISPLAY_CONFIGURATION.md) and [Migration](PRESET_MIGRATION.md).

## Version 8

The local `library` adds a `screensaver` object holding inactivity, diagnostics, dismissal, audio and temporary display preferences. Audio codes 0, 1 and 2 select Muted, Reduced and Original respectively. The optional source is either a `playlist` or a `demonstration` ID. Both fields are empty when no explicit source is selected. Automatic activation defaults to off. The local preferences are excluded from portable library exports and bundles.

A record whose category is `playlist` has empty `links` and stores a dedicated `value` with `interval_seconds`, `repeat`, `shuffle` and an ordered `entries` array. Each of the 1 to 128 entries has a unique canonical lowercase GUID `id`, a `demonstration` ID and optional `duration_seconds`. An omitted duration uses the playlist interval. Durations and idle timeout are finite and range from 5 to 86,400 seconds. The application validates entry ID uniqueness and resolves each reference to a complete named demonstration. Playlist defaults are independent of demonstration defaults. Demonstration value and link shapes are unchanged from version 7.
