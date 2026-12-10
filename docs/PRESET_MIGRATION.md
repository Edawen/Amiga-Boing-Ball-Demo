# Preset migration

The library file `BoingPresets.json` lives beside the legacy preferences. The packaged Windows location remains under the per-user local application data directory. Editors use the project's Saved configuration directory.

On first launch without a library, read the accepted BoingDemo.json version 2 format. The original version 1 migration also remains supported. Populate the working configuration, using Modern Original as the factory and initial default. Retain the legacy file. A discovered library takes precedence on later launches. Recover a valid backup after malformed primary content. If both files fail validation, report the problem and keep the files available for diagnosis.

Qualification uses an isolated copy of both preference files when exercising migration. Simulation time, pose, paused state and counters are excluded from the preset format.
