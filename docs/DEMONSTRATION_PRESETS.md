# Demonstration presets

A linked demonstration stores explicit stable IDs for Ball, Ball Material, Ball Set, Room, Room Material, Lighting, Physics, Camera, Rendering, Audio and Visualization. Ball Sets resolve each ball definition and material override. Rooms resolve five visible surface materials. Rendering, audio and diagnostic controls use the existing settings. Display profiles and educational overlays remain future work.

A linked demonstration reads named components when loaded, independently of category user defaults. Editing a shared record can affect dependent demonstrations. Duplicate a protected factory record to make an editable copy. Make Independent freezes resolved balls, materials, room, lighting, camera and other settings.

The runtime validates references, initial clearance, resource limits and camera compatibility before commit. Replacement actors and simulation state are prepared in scratch storage. Previous actors remain active if staging or atomic persistence fails. Room-only loads retain the Ball Set. A recommended set may be loaded explicitly when it fits.

Use the Demonstration category in Presets to edit links, save a snapshot or export. A linked export includes the custom dependency closure and uses stable built-in references. Export Working produces a portable independent snapshot. Import adds the snapshot to the library and keeps the current scene until the imported record is loaded.

See [Factory demonstrations](FACTORY_DEMONSTRATIONS.md).

The [Christmas Ornaments portable snapshot](examples/Christmas-Ornaments.json) was exported from the live factory demonstration.
