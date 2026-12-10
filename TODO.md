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
- v1.0.0 — Production release.

## v0.6.0 review

- Review the [v0.6.0 checklist](docs/V060_ACCEPTANCE_CHECKLIST.md) before authorizing the next release.

## v0.4.0 follow-up

- Synchronize reflected checkerboard division parameters with the actual ball material rather than hardcoding longitude and latitude divisions.

## Optional v0.7.0 rendering optimization

- Improve moving-shadow stability and reduce temporal noise using the matched motion and fixed-pose measurements from v0.4.0. See the [rendering benchmarks](docs/RENDERING_BENCHMARKS.md).

## v0.2.0 completed source improvements

- Guard the scene script entry point.
- Validate actor components before modifying assets.
- Check material graph connection results.
- Check asset saving results.
- Detect duplicate actor labels.
- Parameterize scene construction constants.
- Provide complete reproducible scene construction.
- Add automated source regression tests.
