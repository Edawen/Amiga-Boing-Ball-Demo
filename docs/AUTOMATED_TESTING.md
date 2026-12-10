# Running qualification

Run from the Boing project root. Python 3.10 or later can run the harness. Install NumPy, Pillow and PyAudioWPatch in the Python environment used for the Visual, Performance and Release profiles. FFmpeg must be on PATH for the synchronized audio sample.

```powershell
python tools/qualify_boing.py --profile quick
python tools/qualify_boing.py --profile offline --cxx C:/msys64/ucrt64/bin/g++.exe
python tools/qualify_boing.py --profile integration --start-editor
python tools/qualify_boing.py --profile visual --start-editor
python tools/qualify_boing.py --profile performance --start-editor
python tools/qualify_boing.py --profile soak --soak-seconds 1800
python tools/qualify_boing.py --profile release --start-editor --cxx C:/msys64/ucrt64/bin/g++.exe
```

Choose the installed compiler path or use a Visual Studio developer prompt and `--cxx cl`. Repeat `--cxx` to run both compiler paths. The tools capture compiler invocation, native output and exit status. GCC reports its version explicitly. MSVC emits its compiler banner during compilation.

The UE Remote CLI requires all UnrealEditor processes to be closed before invoking the editor target build. Save work in each editor and close it before Integration or Release. The standalone soak also checks for an exclusive workstation. With `--start-editor`, the runner starts its own editor after compilation and closes it before starting standalone gameplay. Visual and Performance can use an already-open, clean Boing editor with PIE stopped. `--remote-cli` points to a separate Unreal Remote CLI v1.0.0 installation. `--engine` accepts the exact UnrealEditor executable for owned sessions. Keep the Windows desktop unlocked and leave keyboard focus available to the preview during input and recording checks.

`--timeout` sets the default command deadline in seconds. Long build, capture and soak actions have explicit additional time budgets. `--output` must name a directory that does not exist yet. Release enforces at least 1,800 elapsed seconds of continuous default gameplay. An exclusive current soak can also precede later editor checks. Supply its folder using `--soak-evidence`. Qualification validates its logged project version, path, mixer, duration, collisions, resources and audio warnings.

If a run fails, inspect its `summary.txt`, `report.json` and the named command log. Use a new output directory for the retry. A remaining `Saved/Qualification/editor.lock` contains the owner PID and run path. Confirm the process is no longer running and inspect the editor for an active session before clearing a stale lock. If an owned editor stays open after a cleanup failure, save any user work, stop its test PIE session, and restore the original preference bytes from the run's `*-preferences-before.json` file when necessary. That local backup remains outside release archives.

Give ordinary subprocess test fixtures enough time for interpreter startup and scheduling on slower hosts. TEST-080-001 used a 0.3-second deadline for a Python child expected to exit with code 7, while the independent Linux environment measured about 0.67 seconds for interpreter startup alone. The fixture uses a 10-second default and applies 0.3 seconds explicitly to the command designed to time out. Run the complete Python suite with `python -m unittest discover -s tools -p "test_*.py" -v`.

For v1.0.0, follow the [release acceptance gate](RELEASE_ACCEPTANCE_GATE.md) after the Release profile to verify the separately extracted Shipping executable and bind both review ZIPs to the distribution checks.


## Adopt the exact paired live soak evidence

Alpha.4 still runs both live soaks on a fresh Release invocation. A retry on the same compiled runtime can use `--adopt-soaks-from <completed-report.json>`. The preceding report must have completed both sessions and verified the soak check even if an unrelated check failed. Its evidence inventory must contain `soak-source-identity.json` with the full qualification file hash inventory, the editor module SHA-256 and Unreal executable identity. For the alpha.4 retry this inventory was recorded during the original owned run. The importer rechecks voice, duration, bounds, placement, scene identity and resource conditions using the original log and sample files. It checks all adopted file hashes against the completed report, compares runtime and measurement code, and preserves the original failed performance evidence. Only the named orchestration and adoption-test files may differ. Other Release checks still execute for the current revision.

The qualification-owned editor closes through Unreal's Slate main-frame command after the existing owner and PIE checks. It rechecks dirty content and PIE on the deferred execution tick. An editor with unsaved work or an unrelated process remains open.
