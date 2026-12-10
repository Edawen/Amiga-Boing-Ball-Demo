# Developer guide

Use the [qualification profiles](QUALIFICATION_PROFILES.md) for project checks and [running qualification](AUTOMATED_TESTING.md) for editor prerequisites, evidence paths and recovery.

For a clean extraction, follow [build from source](BUILD_FROM_SOURCE.md) to establish dependencies and compile. The portable project starts with developer endpoints disabled. Use a dedicated development copy when running tests that need editor automation.

Use the [profiling methods](PROFILING_METHODS.md) and [performance architecture](PERFORMANCE_ARCHITECTURE.md) for repeatable viewport timings, Unreal Insights, the 30-minute resource run and audio loopback capture.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

Use Unreal Engine 5.8.4 and open `/Game/Boing/Maps/L_Boing`. Native Unreal MCP owns ordinary scene and asset operations. The project-local CLI supplies remote Python, screenshots, PIE checks, and qualification. Its safety instructions are in `Unreal-Remote-CLI-v1.0.0/docs/SECURITY.md` and `CODEX_WORKFLOW.md`.

To reapply material and component settings after intentional edits, run from the project root:

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --inspect-level
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --script .\tools\boing_scene.py --allow-write
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --save-level --allow-write
```

The base scene script requires its authored actor labels. Reapply the v0.4.0 lighting and material layer using `tools/boing_advanced_rendering.py` after rebuilding the base materials. The advanced tool saves only Boing assets and the Boing level. It checks the active level path and does not create or remove actors. Always inspect dirty packages before a level load or save. Run CLI operations sequentially; the CLI uses a session lock.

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

## Rendering comparisons

For reproducible comparisons, open floating PIE with L_Boing active. Run the [pose tool](../tools/boing_render_pose.py) through the local Remote CLI and its Python execution acknowledgement. The optional Saved/v040/pose-request.json can select a ball position or the baseline camera. The tool pauses only the playing copy. Stop PIE to discard it.

The [capture helper](../tools/boing_render_capture.py) reads Saved/v040/capture-request.json with label, size, frames, csv and paused fields. It selects the current editor's floating preview window, verifies its actual render dimensions, then captures direct gameplay images and optionally records an Unreal CSV timing profile. Use [the timing analyzer](../tools/measure_boing_rendering.py) on the explicitly chosen raw CSV files. The PowerShell regional analyzer in tools can be evaluated as a local PowerShell command without changing Windows execution policy. See [the benchmarks](RENDERING_BENCHMARKS.md) for conditions and region coordinates.

For consecutive frames, start a fresh floating PIE session and use [the sequence capture tool](../tools/boing_render_sequence.py). Create `Saved/v040/corrections/request.json` with `size` and `profiles`. Copy the desired `profile` objects from the corrective pass's `capture-settings.json` into `profiles`. Each label must name a new output directory. Running the script is asynchronous. Watch for each profile's `capture.json` or `capture-error.txt`. The tool disables dynamic resolution for the captures, verifies viewport size and CVar readback, and records engine frame IDs with each pose. Stop PIE before doing any map authoring. The screenshot readback and PNG encoding add capture overhead, so collect real-time CSV timings in a separate live run.

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --script .\tools\boing_render_sequence.py --allow-write
```

Install NumPy and Pillow in the analysis Python environment and use [the sequence analyzer](../tools/measure_boing_sequences.py). Supply repeated moving runs in identical pose order to `--replay`, and isolated static pairs to `--compare`. Start from the preserved original candidate for original profiles. Running an empty light override uses the loaded map's authored settings.

## Historical inputs for full qualification

Keep the accepted historical ZIPs under the developer workspace's `releases` directory. The source ZIPs intentionally omit them. The offline numerical comparison reads the exact v0.6.0 reference and the performance test uses baseline timings and environment metadata from the accepted v0.7.0 ZIP. Audio, visual, and preservation tests also load the required archives and receipts declared by the qualification registry. A missing archive makes the relevant checks incomplete. Do not reconstruct an accepted archive from a later source tree. See the [qualification profiles](QUALIFICATION_PROFILES.md).
