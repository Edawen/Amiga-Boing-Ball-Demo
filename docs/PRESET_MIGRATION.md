# Preset migration

The library file `BoingPresets.json` lives beside the legacy preferences. The packaged Windows location remains under the per-user local application data directory. Editors use the project's Saved configuration directory.

On first launch without a library, read the accepted BoingDemo.json version 2 format. The original version 1 migration also remains supported. Populate the working configuration, using Modern Original as the factory and initial default. Retain the legacy file. A discovered library takes precedence on later launches. Recover a valid backup after malformed primary content. If both files fail validation, report the problem and keep the files available for diagnosis.

Qualification uses an isolated copy of both preference files when exercising migration. Simulation time, pose, paused state and counters are excluded from the preset format.

Alpha.2 reads alpha.1 version-1 local files, library exchanges and bundles. It fills the new working values with authored defaults and adds factory Ball and Ball Material references to legacy linked demonstrations. Existing physics velocity and spin continue through the factory Ball link. The next successful save writes version 2 with the usual backup and concurrent modification protections.
