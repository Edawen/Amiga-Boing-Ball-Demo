# v0.9.0 handoff

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

The release authority independently accepted v0.8.0 at SHA-256 `571790c90e34866e4f45fe08eed2abd3cb5dd0c1d0bad8833c2db643bfdf8a81` and authorized v0.9.0 release preparation. Follow the [v0.9.0 checklist](docs/V090_ACCEPTANCE_CHECKLIST.md) and [build instructions](docs/BUILD_FROM_SOURCE.md). Preserve the eight accepted archives and the original v0.8.0 candidate. See the [production plan](docs/V100_RELEASE_PLAN.md) for later work after independent v0.9.0 review.

## v0.8.0 historical handoff

The release authority independently accepted v0.7.0 and authorized v0.8.0. Its approved archive SHA-256 is `906829b70f8bc13d214f935f72802c2e05811c7c37ed75b8089fc168970eda3a`. v0.8.0 adds the qualification runner and release gate. The accepted map, default renderer, controls, solver, 512-frame mixer and collision sounds carry forward.

Use the [v0.8.0 acceptance checklist](docs/V080_ACCEPTANCE_CHECKLIST.md), [test results](docs/TEST_RESULTS.md), [qualification instructions](docs/AUTOMATED_TESTING.md) and [release gate](docs/RELEASE_ACCEPTANCE_GATE.md). The [v0.4.0 checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) retains waivers L03 and L04 and their original measured deficiencies.

TEST-080-001 was the only failure found in the first independent review. The ordinary Python fixture deadline now allows for interpreter startup. All 28 tests passed in six Windows runs, including one with a 0.75-second child startup delay, and three Ubuntu runs under WSL. The corrected candidate carries the `v080-test-080-001-release` report with 13 passing checks and the corresponding fixed-pose visual review. The report records the validated adoption of the exclusive live soak through `--soak-evidence`.

All seven accepted archives are protected. The originally reviewed candidate is preserved at `releases/Amiga-Boing-v0.8.0-candidate-80335315.zip` with SHA-256 `80335315b756aa23ce0ab9bee043c49b42997f9e819a3da6b19127a46aa8e0d4`. The corrected v0.8.0 candidate is subject to independent review before v0.9.0 work begins.
