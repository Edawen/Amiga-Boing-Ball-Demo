# TODO

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## v0.1.0 accepted follow-up

- Accepted visual findings were addressed in v0.2.0. The accepted archives remain available under `releases/`.

## Release roadmap

- v0.2.0 — Procedural red-and-white checkerboard sphere and visual corrections.
- v0.3.0 — Animation and collision physics.
- v0.4.0 — Advanced rendering.
- v0.5.0 — Demonstration controls.
- v0.6.0 — Audio.
- v0.7.0 — Performance optimization.
- v0.8.0 — Automated testing.
- v0.9.0 — Release preparation.
- v1.0.0 — Independently accepted internal Windows production baseline. Clean-machine testing and public distribution authorization remain open.
- v1.1.0 — Additional Windows application functionality. The [milestone roadmap](docs/V110_DEVELOPMENT_ROADMAP.md) records the complete cycle. Alpha.6 is technically accepted. Only alpha.7 is authorized. See the [alpha.7 checklist](docs/V110_ALPHA7_ACCEPTANCE_CHECKLIST.md).
- v1.x — Preserve the shared architecture's cross-platform suitability. Android development begins no earlier than v2.0.0.
- v2.0.0 — Android support.

## v1.0.0 outstanding items

- Complete clean-machine testing on a suitable Windows system and obtain a separate licensing and distribution decision. See the [v1.0.0 checklist](docs/V100_ACCEPTANCE_CHECKLIST.md) and [release-owner decisions](docs/PRODUCTION_RELEASE.md).
- Further audio latency work depends on a controlled comparison with the device period, endpoint format and recorder clock held fixed. The sub-50 ms target is exploratory.

## v0.4.0 follow-up

- Synchronize reflected checkerboard division parameters with the actual ball material rather than hardcoding longitude and latitude divisions.

## Optional rendering research

- Investigate moving-shadow stability or temporal noise when a controlled comparison shows a perceptible benefit. Keep the v0.4.0 waivers and the associated evidence in the [rendering benchmarks](docs/RENDERING_BENCHMARKS.md).

## v0.2.0 completed source improvements

- Guard the scene script entry point.
- Validate actor components before modifying assets.
- Check material graph connection results.
- Check asset saving results.
- Detect duplicate actor labels.
- Parameterize scene construction constants.
- Provide complete reproducible scene construction.
- Add automated source regression tests.

## Beta usability review

- Inspect educational trajectory contrast against the room grid.
- Review readability and sizing of the lower-right physics telemetry panel.
