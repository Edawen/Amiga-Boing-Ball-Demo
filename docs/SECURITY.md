# Distribution security

The development workspace retains explicitly enabled editor automation. The game-target plugin references restrict those plugins to Editor. Source staging disables the editor automation plugin entries and Python Remote Execution and removes the Android File Server credential from the portable source. The Shipping cook uses sanitized configuration and includes the authored gameplay map, Boing audio and runtime assets. The [release gate](RELEASE_ACCEPTANCE_GATE.md) verifies extracted staging contents.

Keep editor automation on a trusted development desktop. Enable it intentionally in an isolated development copy when needed for qualification. Keep Unreal Remote CLI, engine development code and historical archives outside the production binary ZIP. Raw qualification reports can contain local evidence paths. Share the review archive through the project’s approved review channel and review path disclosure before public distribution.

User preferences in the standalone build live under `%LOCALAPPDATA%/Demo_Amiga_Boing/Saved/Config/BoingDemo.json`. The install directory can be moved independently. Preferences use validated JSON and do not hold credentials.

The v0.9.0 Shipping review opened the actual packaged configuration with UnrealPak. The default map and game DPI flag were present, Python remote and developer modes were false, and the Android File Server credential was absent. The exact Shipping process launched from the fresh ZIP extraction had no listening TCP sockets or UDP endpoints when inspected. The same payload launched from a read-only UDF volume at normal Windows integrity. The diagnostic toggle confirmed writable per-user preferences while the install rejected writes.
