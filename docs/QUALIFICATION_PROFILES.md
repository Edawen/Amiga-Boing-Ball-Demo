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
