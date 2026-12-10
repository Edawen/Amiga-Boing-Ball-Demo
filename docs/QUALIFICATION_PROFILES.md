# Qualification profiles

Run `python tools/qualify_boing.py --list` to print the resolved tests and dependencies. Profile names are case insensitive.

| Profile | Tests in execution order |
| --- | --- |
| Quick | `python`, `wav` |
| Offline | `python`, `wav`, `native`, `equivalence`, `preservation` |
| Integration | `build`, `editor`, `automation`, `runtime` |
| Visual | `editor`, `visual` |
| Performance | `editor`, `performance`, `wav`, `audible` |
| Soak | `soak` |
| Release | `python`, `wav`, `native`, `equivalence`, `preservation`, `build`, `editor`, `automation`, `runtime`, `visual`, `performance`, `audible`, `soak` |

Quick needs Python and no Unreal instance. Offline also needs a supported C++ compiler and the published accepted archives. Integration compiles the Development Editor target and then exercises a real editor session. Visual requires Pillow and NumPy. Performance also requires FFmpeg, PyAudioWPatch and a working Windows WASAPI output endpoint. Soak requires Unreal and PowerShell. Release combines these checks and uses the original authorized v0.4.0 waiver records as historical evidence. The current release has no authorized waiver.

Pass `--test NAME` more than once to select individual checks. Prerequisites run first. For example, `--test equivalence` first compiles and runs the native suites. Select Release explicitly to produce a report eligible for packaging.

For beta.1, the Release and Soak profiles run the original and customized live gameplay scenarios followed by an owned Development standalone screensaver process. The screensaver process uses a fresh user directory and the opt-in `-BoingScreensaverQualification` flag to exercise the factory playlist at shorter transition intervals. Release requires 30 minutes of observed wall-clock and simulated time for that session. The run keeps its launch arguments, raw Unreal log, process and available WDDM samples and validated summary under `screensaver-soak/`. The standalone cooked review covers normal user activation and dismissal without relying on the qualification flag.

The standalone screensaver launch disables editor Python startup with Unreal's `-DisablePython` option. It verifies the engine's corresponding log message. The cooked screensaver uses the native application code, and the editor's regular build and automation checks still run with their configured Python support.

During the screensaver soak, use the JSON events for aggregate simulated time across scene resets. The CSV is the source for periodic process and WDDM resource observations. The profiler's legacy simulation column follows the ordinary single-scene log series.
