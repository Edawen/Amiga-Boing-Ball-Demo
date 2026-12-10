# Testing architecture

The [qualification entry point](../tools/qualify_boing.py) selects a test graph and writes a report before executing the first test. The [check registry](../tools/boing_qualification_checks.py) owns the shipped profile membership. The host process captures subprocess invocations, exit codes and durations. Unreal returns separate native observations for editor and gameplay checks.

| Layer | Evidence |
| --- | --- |
| Python discovery | Sphere generation, checkerboard math, manifest coverage, analysis and qualification behavior |
| Standalone C++ | Analytical simulation, fixed-step playback, collision events, grouping and audio policy |
| Unreal automation | Versioned settings, audio preferences and presentation policy |
| Owned floating PIE | Pawn-free controller, both cameras, input, exact step/reset, preferences reload and native captures |
| Windows loopback | Audible floor, wall and ceiling waveforms with submission-relative timing |
| Owned standalone game | Wall and simulation clocks, contacts, bounds, audio warnings and process counters |
| Extracted Shipping executable | Native window captures, Windows input, settings persistence, WASAPI output and extended continuous operation |
| Release packager | Current finished qualification, manual appearance record and verification of an extracted temporary candidate |

The runner reads the accepted release archives for reference materials. It writes each run below `Saved/Qualification/` unless an explicit unused output directory is supplied. The shipped source, project configuration, approved Boing assets and audio files contribute to the run fingerprint. Earlier accepted archives remain read-only inputs.

The UE Remote CLI scopes Python and strict qualification to the Boing project. The floating PIE adapter checks that the native MCP listener belongs to the same editor PID. The test suite backs up saved preferences before installing its fixture and restores the original bytes after the session. The standalone soak uses its own process and log. No tests write to the production map or source assets.

See [release acceptance](RELEASE_ACCEPTANCE_GATE.md) for who decides when a checked candidate may be promoted.
