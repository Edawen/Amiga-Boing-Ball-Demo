# v0.1.0 release packaging procedure

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

This procedure creates the source/content archive without changing the accepted development scene or MCP regression assets.

## Staging

Create one clean staging directory named Amiga-Boing-v0.1.0. Copy the uproject, Config, Source, project Python source, Content/Boing, root documentation, docs, relevant read-only test scripts, accepted qualification report, and final screenshots. Put the reviewed images at docs/screenshots/editor.png and docs/screenshots/gameplay.png.

In the staging copy only, set:

    EditorStartupMap=/Game/Boing/Maps/L_Boing.L_Boing
    GameDefaultMap=None

The development project keeps its MCP startup map. The staging project uses the full map object path because MCP assets are excluded.

Place the Edward Teach Computing identity manifest at the archive root as etc-identity.json, preserving its existing key names and values.

## Exclusions and security

Exclude Unreal Engine installation files, Binaries, Intermediate, DerivedDataCache, .vs, .git, _SAVE, unrelated Saved contents, configuration .bak files, Content/MCPTests, MCP external actor/object packages, duplicate docs/docs and tools/tools trees, credentials, security tokens, and previous release archives.

Exclude Epic's remote_execution.py unless redistribution rights have been established. Developers obtain the matching library from the installed Unreal Engine at Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python/remote_execution.py. The working development copy remains outside the distributable archive.

## Manifest and archive

Generate RELEASE_MANIFEST.json after all staging changes. It must list every archived file except itself, using its relative POSIX path, byte size, and SHA-256 checksum. Create the ZIP with Python's standard zipfile module and explicit forward-slash archive names. The archive must contain exactly one top-level directory named Amiga-Boing-v0.1.0.

## Verification

Verify ZIP integrity and extract it into a fresh temporary directory. Confirm the required map, materials, source, configuration, documentation, identity manifest, screenshots, test evidence, and manifest are present. Verify every manifest entry's size and SHA-256 checksum. Confirm EditorStartupMap=/Game/Boing/Maps/L_Boing.L_Boing and GameDefaultMap=None. Scan extracted text for credentials, security tokens, .bak files, duplicate directories, MCP assets, generated files, and remote_execution.py. Check that README and test results link to docs/screenshots/editor.png and docs/screenshots/gameplay.png. Calculate and report the final ZIP SHA-256, size, and file count. Do not claim compilation or editor opening unless actually performed.
