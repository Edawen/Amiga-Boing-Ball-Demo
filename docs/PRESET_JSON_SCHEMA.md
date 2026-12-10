# Preset JSON schema

The [versioned schema](preset-library.schema.json) describes three document kinds. All use stable identifiers and the validated version-2 settings value.

| Format | Purpose | Contents |
| --- | --- | --- |
| library | Local application persistence | Working configuration, all custom records, user-default assignments |
| library-export | Complete portable library | All custom records, links and explicit user-default assignments |
| bundle | Selected preset or exported working configuration | Selected ID plus the custom dependency closure |

A working export is a bundle containing one independent demonstration. It can be imported as a preset. A library export can be merged or restored. It preserves custom records and defaults without replacing the destination's working configuration.

Each component record uses its category's fields. A linked demonstration contains one ID per operational component category and stores its local rate, interface and shortcuts. An independent demonstration has empty links and owns its complete snapshot. The runtime validates canonical IDs, case-insensitive names within categories, factory immutability, category matches, complete dependency graphs and engine keyboard values. Factory references resolve to protected records supplied by the app.


Alpha.2 writes library schema version 2. In addition to the version-2 settings object, every value contains a ball definition and a material value. Version-1 alpha.1 documents have the original two-field value and remain readable. Named balls add a typed material edge via the stable ID in the ball value. Independent snapshots store resolved ball and material values with an empty material ID. Portable export walks the transitive closure, including a named ball's material. The JSON schema covers shape and scalar ranges. The native library verifies category matching, transitive references and radius-inset placement.
