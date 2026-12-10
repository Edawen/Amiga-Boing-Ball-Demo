# Build from source

Use Unreal Engine 5.8.4, Windows x64, the Visual Studio C++ desktop workload and a Windows SDK supported by the engine. The v1.0.0 Shipping build used MSVC 14.51.36260 and Windows SDK 10.0.28000.0. That compiler was newer than the engine's preferred 14.50.35717 toolset. The bundled .NET SDK runs Unreal Build Tool and Automation Tool. Python 3.10 or later is a development dependency for the test tools.

Extract into a new directory. Point `$engine` at the root of your UE 5.8.4 installation and `$project` at the extracted `.uproject`. Generating IDE files is optional for these commands. Close the editor before building and cooking.

```powershell
& "$engine/Engine/Build/BatchFiles/Build.bat" Demo_Amiga_BoingEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReload
& "$engine/Engine/Binaries/Win64/UnrealEditor.exe" $project
```

The editor opens `L_Boing`. Test with Play, then Stop. For a portable binary, run UAT on the sanitized project from the v1.0.0 source distribution. Repeat the command for each configuration and use a separate archive directory for each.

```powershell
& "$engine/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -utf8output -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -archive "-archivedirectory=$development" -unattended
& "$engine/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -archive "-archivedirectory=$shipping" -unattended
```

If the build accelerator stalls while compiling, build each target separately with `Build.bat`: `Demo_Amiga_BoingEditor Win64 Development`, `Demo_Amiga_Boing Win64 Development`, and `Demo_Amiga_Boing Win64 Shipping`, each with `"-Project=$project" -NoUBA -WaitMutex -NoHotReload`. After all three succeed, replace `-build` with `-skipbuild` in the two UAT commands. This separates compiler activity from cooking and uses only the receipts and executables generated in the current source tree.

MCP and Python Remote Execution are disabled in the portable source. Automated editor testing requires a separate trusted development copy, the matching engine editor plugins and Unreal Remote CLI v1.0.0. For the extracted v0.8.0 baseline, the CLI alone could contact editor Python, but the MCP test required explicitly enabling editor-only server startup. In that isolated test copy, set `bAutoStartServer=True` in `[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]` in `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`. The TCP port used was 8000. Test fixtures and accepted reference ZIPs are separate development inputs for the complete [qualification suite](AUTOMATED_TESTING.md).
