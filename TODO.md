# TODO

## v1.1.0 stable

- Track remaining local stable work in the [acceptance checklist](docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md).
- Seek independent stable review after verification of all eight local artifacts and both checksum manifests.
- Track the resource growth investigation in the [maintenance policy](docs/MAINTENANCE_POLICY.md). Include both gameplay scenarios and the screensaver.
- Preserve the future [v1.2.0 roadmap](docs/V110_DEVELOPMENT_ROADMAP.md) and deferred [native Windows screensaver integration](docs/SCREENSAVER_WINDOWS_INTEGRATION.md).

## v1.1.0-rc.2

- The Release and extended tests passed. The [acceptance checklist](docs/V110_RC2_ACCEPTANCE_CHECKLIST.md) records Escape and Alt+F4 verification, identity-file removal, build and installer qualification, and the remaining compatibility and interruption limitations.
- Independent RC.2 archive acceptance is complete. Its separate receipt records the review scope and archive identity.
- Use the [stable release plan](docs/V110_STABLE_RELEASE_PLAN.md) only after the owner authorizes promotion. The [maintenance policy](docs/MAINTENANCE_POLICY.md) defines the v1.1.x scope. Feature work remains in the roadmap.


Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

## v0.1.0 accepted follow-up

- Accepted visual findings were addressed in v0.2.0. The accepted archives remain available under `releases/`.

## RC.1 production qualification

Independent RC.1 review is pending. The [checklist](docs/V110_RC1_ACCEPTANCE_CHECKLIST.md) records completed local staging and the clean-machine audio blocker. The elevated all-users installer passed. The identity-file dependency was retained in the frozen RC.1 release.

## Release roadmap

Beta.2 is the [accepted and verified public prerelease](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/tag/v1.1.0-beta.2). Current RC.2 qualification is tracked above. Subsequent milestones require explicit authorization.

- v0.2.0 — Procedural red-and-white checkerboard sphere and visual corrections.
- v0.3.0 — Animation and collision physics.
- v0.4.0 — Advanced rendering.
- v0.5.0 — Demonstration controls.
- v0.6.0 — Audio.
- v0.7.0 — Performance optimization.
- v0.8.0 — Automated testing.
- v0.9.0 — Release preparation.
- v1.0.0 — Independently accepted internal Windows production baseline. Clean-machine testing and public distribution authorization remain open.
- v1.1.0 — Additional Windows application functionality. The [milestone roadmap](docs/V110_DEVELOPMENT_ROADMAP.md) records the complete cycle. Beta.1 is technically accepted. See the [beta.1 checklist](docs/V110_BETA1_ACCEPTANCE_CHECKLIST.md).
- v1.x — Preserve the shared architecture's cross-platform suitability. Android development begins no earlier than v2.0.0.
- v2.0.0 — Android support.

## Future maintenance

- Verify clean-machine audio once a suitable Windows installation exposes an endpoint. The owner deferral and qualification status are in the [RC.2 checklist](docs/V110_RC2_ACCEPTANCE_CHECKLIST.md).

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

## Beta.2 usability review

The category menu, benchmark descriptions, outlined trajectories, and lower-right telemetry passed native 1080p and 4K PIE review. All 13 Release checks passed. The source ZIP, packaging receipt, Win64 ZIP, Setup executable, documentation ZIP and both checksum manifests are verified in `releases/` and the public downloads passed both checksum checks. Clean-machine and elevated all-users installer compatibility remain open. See the [acceptance checklist](docs/V110_BETA2_ACCEPTANCE_CHECKLIST.md).
