# Preset JSON schema

The [version 1 schema](preset-library.schema.json) describes three document kinds. All use stable identifiers and the validated version-2 settings value.

| Format | Purpose | Contents |
| --- | --- | --- |
| library | Local application persistence | Working configuration, all custom records, user-default assignments |
| library-export | Complete portable library | All custom records, links and explicit user-default assignments |
| bundle | Selected preset or exported working configuration | Selected ID plus the custom dependency closure |

A working export is a bundle containing one independent demonstration. It can be imported as a preset. A library export can be merged or restored. It preserves custom records and defaults without replacing the destination's working configuration.

Each component record uses its category's fields. A linked demonstration contains one ID per operational component category and stores its local rate, interface and shortcuts. An independent demonstration has empty links and owns its complete snapshot. The runtime validates canonical IDs, case-insensitive names within categories, factory immutability, category matches, complete dependency graphs and engine keyboard values. Factory references resolve to protected records supplied by the app.
