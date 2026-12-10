# Amiga Boing v0.2.0 release packaging

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Review the [acceptance checklist](V020_ACCEPTANCE_CHECKLIST.md) and capture current evidence with Unreal Remote CLI v1.0.0. Resolve each screenshot path from its explicit capture report and inspect the PNG before packaging. Obtain a passing strict qualification report for the current Boing level. Run the scene and packaging unittest modules before proceeding.

From the project root, pass the exact evidence paths to the packager:

```powershell
python tools/package_v020.py --qualification $qualificationJson `
  --editor $editorPng --gameplay $gameplayPng --gameplay-4k $gameplay4kPng --rotation $rotationPng `
  --north $northPng --south $southPng --seam $seamPng `
  --grain-baseline-a $grainBaselineA --grain-baseline-b $grainBaselineB `
  --grain-release-a $grainReleaseA --grain-release-b $grainReleaseB
```

The required project files include root-level `etc-identity.json`. Keep the Edward Teach Computing identity values from the accepted release. The staging copy uses `EditorStartupMap=/Game/Boing/Maps/L_Boing.L_Boing` and `GameDefaultMap=None`. The packager removes the Android File Server token and disables the service in staging.

The archive includes project source, configuration, Boing content and its external packages when present, Markdown documentation, qualification JSON and explicitly selected PNGs under `docs/screenshots/`. The PNG names match their command-line flags. Preserve the accepted v0.1.0 archive.

Exclude Unreal Engine and Unreal Remote CLI installations, Epic's `remote_execution.py`, backups, generated files, caches, Git metadata, unrelated Saved files, credentials, MCP test content and previous ZIPs. The separately installed CLI uses the library supplied by matching Unreal Engine under `Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python/remote_execution.py`. The demonstration uses the Engine cube and Engine rendering assets through Unreal Engine 5.8.4.

The packager creates and cleans up a uniquely owned temporary directory under `releases`. It emits POSIX paths under one `Amiga-Boing-v0.2.0` root. `RELEASE_MANIFEST.json` records the path, byte size and SHA-256 for every member except itself. The temporary archive must pass CRC, path and member checks before it replaces the existing v0.2.0 candidate.

Use `--verify-only` for a dry run of the staging, ZIP, manifest and extraction checks. The existing candidate remains in place.

Before promotion, the packager extracts the candidate into a fresh directory and checks required files, configuration, exclusions and local Markdown links. For independent review, repeat the extraction and compare all manifest member sizes and digests. Record archive path, member count, byte size and SHA-256. Record extracted-project opening or compilation only if performed.
