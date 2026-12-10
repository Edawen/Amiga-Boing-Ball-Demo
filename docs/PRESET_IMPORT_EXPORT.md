# Preset import and export

Expand F1 Presets and enter a full path to a JSON file. Export Preset writes the currently selected record plus the custom dependencies it needs. Export Working Configuration writes an independent demonstration of the applied working values. Export Library writes every custom record and explicit default assignment in one file. A destination path must be unused.

Import Preset opens a bundle preview. Import Library first offers Merge or Restore. Restore shows the number of records and confirms replacement of the local custom library and defaults. Restore keeps the current working configuration. Protected factory records are supplied by the application and absent from portable record lists.

## Review a merge

Each conflicting record shows its category, incoming name, matched name and dependent records, including playlists that use the matching demonstration. Choose a resolution per record.

- **Keep Existing** retains the destination values and points the incoming links and default references to its stable ID.
- **Replace** applies the incoming values while preserving the destination ID. Existing dependent demonstrations continue referencing it and see the new values.
- **Import as New** assigns a fresh ID and unique copy name and redirects all applicable incoming links and default references.
- **Cancel** closes the preview and commits nothing.

When a name and an ID identify different destination records, or a conflicting ID belongs to another category, Import as New is the available resolution. A changed library invalidates the preview. The complete proposed graph is validated before one transaction writes the library. Export and import enforce a 4 MiB input limit and a maximum of 512 custom records. On Windows, cooperating instances use a path-specific mutex, retained backup and same-directory atomic replacement.

Alpha.2 traverses ball-to-material references. A selected Ball export includes its named custom material. A linked demonstration export includes every custom component and each referenced Ball material. Import as New remaps copied Ball material IDs. An independent snapshot exports its resolved appearance without named material dependencies.

## Alpha.5 complete demonstration transfer

A linked demonstration bundle includes its custom camera and scene dependencies. Factory links resolve from the installed milestone. Export Working freezes the complete effective scene, including independently editable balls, assigned surface materials, lighting and the applied camera. Import the [Christmas example](examples/Christmas-Ornaments.json) as a preset, then load the imported demonstration. The import alone leaves the running scene in place.

## Playlist transfer

A selected playlist export includes the playlist, its custom demonstrations and their transitive custom components. The application supplies any referenced protected factory records. Import as New remaps incoming demonstration references if the importer assigns a different demonstration ID. Existing playlist entries retain their local references. A library export includes custom playlists and the explicit Playlist default alongside the other named records. Inactivity, dismissal and temporary display and audio preferences stay local.
