# Developer guide

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

Use Unreal Engine 5.8.4 and open `/Game/Boing/Maps/L_Boing`. Native Unreal MCP owns ordinary scene and asset operations. The project-local CLI supplies remote Python, screenshots, PIE checks, and qualification. Its safety instructions are in `Unreal-Remote-CLI-v1.0.0/docs/SECURITY.md` and `CODEX_WORKFLOW.md`.

To reapply material and component settings after intentional edits, run from the project root:

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --inspect-level
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --script .\tools\boing_scene.py --allow-write
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --save-level --allow-write
```

The script is safe to rerun for its two material graphs and component values, but it requires all 11 labeled actors. It checks the active level path and does not create or remove actors. Always inspect dirty packages before a level load or save. Run CLI operations sequentially; the CLI uses a session lock.

For a new strict qualification report, choose a unique filename:

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --qualify --qualification-screenshot --strict-qualification --width 1920 --height 1080 --report .\Saved\boing-qualification-new.json
```

The saved scene can be inspected before compiling. To run the v0.3.0 simulation, build `Demo_Amiga_BoingEditor` for Win64 Development, then restart the editor with only the project argument. Use [the acceptance checklist](V030_ACCEPTANCE_CHECKLIST.md) for build, startup, and qualification commands. Unreal Remote CLI v1.0.0 is a separate development dependency and is intentionally excluded from release archives.

## Workspace permissions

Under Codex `workspace-write`, the default sandbox denied external reads. User-approved escalation completed all four read-only diagnostics on 2026-12-07.

| Access test | Observed result |
| --- | --- |
| Read `[workstation path omitted] Projects/AGENTS.md` | Read the complete shared Unreal instructions. |
| Enumerate `[workstation path omitted]` | Listed `10.0` and `NET SDK.tps`. |
| Read `Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll` | Verified byte reads. File size was 3,214,776 bytes. |
| Read `Engine/Binaries/ThirdParty/DotNet/10.0/win-x64/dotnet.exe` | Verified byte reads. File size was 178,400 bytes. |

If a legitimate command needs access outside the sandbox, request approval for the specific operation. Request approval for the Unreal Build Tool invocation when compiling and for strict qualification when it reads engine prerequisites. An initial sandbox denial calls for a narrowly scoped approved retry. Keep Windows filesystem permissions, the sandbox, and the Unreal installation intact. For independently run commands, retain the build and strict qualification JSON reports and the UBT log.

## Verify pawn-free PIE

With `L_Boing` playing, run the read-only probe. Remote CLI requires its execution acknowledgement for any Python script. The probe checks the actual GameMode, controller, pawn inventory, view target, and minimum sphere clearance across the movement envelope.

```powershell
python ./Unreal-Remote-CLI-v1.0.0/ue_remote.py --script ./tools/verify_boing_pie.py --allow-write
```

## Native regression runner

The simulation has no Unreal dependency. From the project root, build and run its regression runner from a Visual Studio Developer PowerShell and retain its output under `Saved/`:

```powershell
$module = Join-Path $PWD 'Source\Demo_Amiga_Boing'
Push-Location -LiteralPath .\Saved
try {
    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 "/I$module" `
        ..\tools\test_boing_simulation.cpp "$module\BoingSimulation.cpp" /Fe:boing_simulation_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'Native test compilation failed' }
    .\boing_simulation_test.exe | Tee-Object -FilePath .\boing-v030-simulation.txt
    if ($LASTEXITCODE -ne 0) { throw 'Native simulation tests failed' }
} finally {
    Pop-Location
}
```
