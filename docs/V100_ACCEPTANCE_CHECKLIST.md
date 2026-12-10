# v1.0.0 production candidate checklist

PASS records an observed success. FAIL records an observed failure. BLOCKED records an unavailable prerequisite or decision. NOT TESTED records work still awaiting execution. WAIVED requires explicit release authority approval and retained original evidence.

| ID | Requirement | Status | Evidence |
| --- | --- | --- | --- |
| A01 | Read development instructions and production handoff. | PASS | Global, shared Unreal, project, architecture and planning documents reviewed. |
| A02 | Preserve accepted archives, historical candidates and MCP fixtures. | PASS | Preservation preflight checked ten accepted archives, one historical candidate and 440 fixtures. |
| A03 | Preserve runtime behavior, assets, mixer and qualification coverage. | PASS | The v0.9.0 runtime input comparison matched assets, C++ source, mixer and identity. The reviewed runtime configuration change is the version. |
| L01 | Prepare a sourced licensing and distribution decision brief. | PASS | See the [production decision brief](PRODUCTION_RELEASE.md). |
| L02 | Obtain public license and distribution approval. | BLOCKED | Release-owner decision pending. |
| C01 | Qualify a clean Windows x64 environment and its documented prerequisites. | BLOCKED | The clean Windows 11 Sandbox inventory found no development tools. Repeated guest termination and a stalled runtime install prevented its qualification so far. |
| C02 | Run Shipping under a standard account in that clean environment. | BLOCKED | No verified standard-account application launch has been observed in the clean guest. |
| B01 | Build and stage Win64 Shipping. | PASS | UE 5.8.4 built both the cook's editor target and Shipping. BuildCookRun cooked and staged the portable project. |
| B02 | Verify first startup, default map, pawn-free view, camera envelope, all six boundaries and bounds. | PASS | Extracted Shipping opened the Boing scene and showed all six counters with zero samples outside bounds. Current live qualification verified the pawn-free camera envelopes. |
| B03 | Verify playback, rates, physics settings and reset. | PASS | Shipping pause, single-step, reset, four rates and modified gravity passed. The documented launcher probe measured 0.06 px while paused and 99.97 px of movement after resuming. |
| B04 | Verify rendering presets, shadows, reflections and native display behavior. | PASS | Native 1080p windowed and 4K fullscreen passed. The walkthrough applied all four presets, toggled shadows and reflections, and resized to 1600 × 900. |
| B05 | Verify collision audio, spatial output, mute, volume, test sound and endpoint recovery where practical. | PASS | Shipping produced audible collision and Test Sound loopback. The control walkthrough applied mute and reduced master volume, and stereo output and the enabled front voice were observed in Release. Endpoint recovery is a separate compatibility probe. |
| B06 | Verify keyboard, diagnostics, UI settings, About, persistence, defaults and exit. | PASS | Observed F5 remap, diagnostic counters, UI scale and opacity, version 1.0.0 in About, restart persistence, malformed recovery, legacy migration, Restore Defaults and Exit code 0. |
| S01 | Build the exact source candidate from a fresh extraction. | NOT TESTED | |
| S02 | Verify startup and representative PIE controls, simulation and audio from that extraction. | NOT TESTED | |
| SEC01 | Inspect Shipping configuration, payload exclusions and network endpoints. | PASS | UnrealPak inspection confirmed disabled Python remoting, absent Android token, version 1.0.0, the Boing map and 512-frame mixer. The tested Shipping process had zero TCP listeners and UDP endpoints in one spot check. |
| SEC02 | Prepare public-safe evidence and retain the original internal evidence. | NOT TESTED | |
| Q01 | Run Python, both native toolchains and exact reference comparison. | PASS | The Windows Release profile passed 35 Python tests, GCC and MSVC native tests, and all 72,000 reference states and 897 ordered collisions. Ubuntu under WSL separately passed 35 Python tests. |
| Q02 | Run Unreal compilation, strict qualification, automation and live integration. | PASS | The current Release profile passed the Unreal build, six strict checks, automation and live runtime checks. |
| Q03 | Run visual, sound, performance and fresh 30-minute stability checks. | PASS | Both visual comparisons passed. Release matched 16 audible impacts. Performance retained the fixed 1080p P99 warning. The fresh soak reached 1,804.892 simulated seconds with zero out-of-bounds samples and zero dropped time. |
| Q04 | Preserve historical waivers, warnings and limitations. | PASS | Historical rendering, audio and performance evidence and [known limitations](KNOWN_ISSUES.md) retained. |
| D01 | Finalize documentation, links, metadata and version identity. | NOT TESTED | |
| Z01 | Verify temporary source ZIP and staging fingerprint. | NOT TESTED | |
| Z02 | Verify temporary Shipping ZIP, manifest and tested payload binding. | NOT TESTED | |
| Z03 | Freeze both candidates and issue a post-verification receipt. | NOT TESTED | |
| R01 | Obtain independent production acceptance. | BLOCKED | Review follows candidate submission. |
