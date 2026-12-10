# Preset migration

The library file `BoingPresets.json` lives beside the legacy preferences. The packaged Windows location remains under the per-user local application data directory. Editors use the project's Saved configuration directory.

On first launch without a library, read the accepted BoingDemo.json version 2 format. The original version 1 migration also remains supported. Populate the working configuration, using Modern Original as the factory and initial default. Retain the legacy file. A discovered library takes precedence on later launches. Recover a valid backup after malformed primary content. If both files fail validation, report the problem and keep the files available for diagnosis.

Qualification uses an isolated copy of both preference files when exercising migration. Simulation time, pose, paused state and counters are excluded from the preset format.

Alpha.3 reads alpha.2 version-2 local files, library exchanges and bundles. Custom IDs, names, defaults, Ball definitions, materials, embedded snapshots and existing component references carry forward. A linked demonstration gains the Factory Original `ball-set` reference. Its single-ball behavior remains identical. Working values migrate with an empty Ball Set and continue through the existing single-ball path.

Version-1 alpha.1 documents continue to gain the authored Ball and Ball Material values and the corresponding factory links. Existing physics velocity and spin continue through the factory Ball link. A new save writes schema version 3, with the previous valid primary retained in the backup. Opening a valid older library alone leaves its bytes intact.

## Alpha.3 to alpha.4

Version 3 libraries and portable documents load as the exact authored room, surface material and lights. Existing linked demonstrations gain explicit factory Room, Room Material and Lighting components. Ball, Ball Material and Ball Set IDs, overrides, record names and default assignments are preserved. The next ordinary save writes version 4 under the existing atomic backup policy. Loading older version 1 and 2 documents still applies the previous migration steps.

## Alpha.4 to alpha.5

The next atomic save writes version 5. Older false wide flags map to the authored Original profile and true flags map to historical Wide. Custom IDs, defaults, references and snapshots carry forward. Camera gestures outside the applied workflow and the current simulation transforms are transient.

## Alpha.5 to alpha.6

The next atomic save writes version 6. Version-5 working values, named records, defaults and portable demonstrations retain their exact identities and legacy audio preferences. Legacy records receive the Original sample bank and disabled educational overlays unless the new version explicitly stores other choices. Historic factory IDs such as `factory:classic-audio`, `factory:ornament-audio` and `factory:laboratory-diagnostics` retain their former semantics for explicitly linked custom records. The protected themed demonstrations now link to the new reusable profiles. Opening a legacy file leaves its bytes available under the ordinary atomic backup policy. Display labels introduced by new factory components may coincide with legacy custom names. Stable IDs distinguish those entries.

## Alpha.6 to alpha.7

Version-6 documents receive inherited Display values. Every linked demonstration adds an explicit `factory:display` reference. Existing IDs, names, selections and defaults are retained. An imported legacy independent demonstration still follows its saved camera aspect. The factory display profile preserves startup window mode, VSync, FPS and render scale. The first normal save writes version 7 and retains the prior validated primary as a backup. Legacy shortcuts retain their order and an available screenshot binding is added during migration.

## Alpha.7 to beta.1

Version-7 libraries and portable documents preserve all existing records, stable IDs, working values, component links and explicit defaults. Older local libraries receive disabled automatic activation and the other factory screensaver preferences in memory. They gain access to the protected Factory Showcase playlist without adding a user record. The next successful save writes version 8 and retains the original validated primary as the backup. Version-7 portable libraries and bundles remain importable. A restore that removes the selected screensaver source clears that selection and disables automatic activation.
