# v1.1.0-rc.1 production qualification

Local qualification resumed on 2026-12-13. Beta.2 is the accepted starting point. RC.1 carries forward its runtime behavior and existing qualification thresholds. Publication and subsequent milestones require separate authorization.

| Check | Status | Evidence |
| --- | --- | --- |
| Recover the latest verified checkpoint | PASS | The workspace configured beta.2 and had no Git metadata. The separate publication checkout was clean at beta.2. The previous Release report records 13 passes. The beta.2 Shipping cook ended with AutomationTool exit code 0. No RC.1 checklist, build, report or incomplete RC.1 command log was present in the project or known evidence locations. |
| Verify baseline source, archives and assets | PASS | RC.1 preservation verified 23 archives, 440 MCP fixtures, 155 accepted runtime inputs and three prior receipts. |
| Qualify RC.1 source offline | PASS | All five offline checks passed, including 53 Python tests, GCC, and exact deterministic equivalence. See the report under Saved/Qualification/v110-rc1-offline. |
| Build and qualify the RC.1 Editor | PASS | The Release run is under Saved/Qualification/v110-rc1-release. UE 5.8.4 UBT confirmed the Editor target was up to date. All six strict editor checks and 38 automation tests passed. PIE runtime and automated visual comparison passed. Manual review of the two native fixed views and their difference images is recorded in Saved/RC1Recovery/appearance-review.json. Performance passed, with fixed-1080p P99 of 8.6486 ms against 10.8663 ms. Audible collision and audio profile qualification passed. |
| Complete live stability checks | PASS | All three full sessions passed the unchanged gates. The initial attempt that dropped 0.150 seconds remains preserved under Saved/Qualification/v110-rc1-release. |
| Build and verify Win64 Shipping, portable ZIP and installer | PASS | Isolated fingerprint-bound Shipping build and cook passed. The 86-member portable ZIP passed fresh extraction and native 1080p and 4K desktop checks. Inno Setup 6.7.3, matching metadata, current-user installation, all 85 installed payload hashes and uninstall passed. Evidence is under Saved/RC1Recovery. |
| Verify clean-machine and elevated all-users compatibility | PENDING | The separate checks track actual disposable Windows guest results. |
| Prepare local source and documentation distributions | PENDING | The 155-member documentation ZIP passed fresh extraction, links and license verification. The source archive and final distribution checksum manifests are in staging. The packaging receipt records results after freezing, including Windows guest dispositions. The checked Windows and documentation files are retained as working artifacts under Saved/RC1Recovery/deliverables. Retain the versioned candidates and receipt under releases. |
| Independent RC.1 acceptance | PENDING | Review follows completed qualification and verified staging. |


## Independent production checks

The Release profile and the checks below have separate evidence. No new waivers apply.

| Check | Status | Evidence |
| --- | --- | --- |
| Default gameplay soak, 30 minutes | PASS | The isolated same-gate retry observed 1,834.849 wall seconds, 1,803.808333 simulated seconds, all six boundaries, 31 resource samples, zero dropped time, zero bounds violations and no buffer warnings. The initial dropped-time failure remains in the first Release run. |
| Customized multi-ball soak, 30 minutes | PASS | The fresh four-ball session observed 1,836.967 wall seconds, 1,802.658333 simulated seconds, 929 pair impacts and zero rejected steps, overlaps, bounds violations, dropped time or buffer warnings. |
| Screensaver playlist soak, 30 minutes | PASS | The fresh playlist session measured 1,803.192371 wall and 1,802.966667 simulated seconds with 91 transitions, 31 resource samples and zero dropped time or bounds violations. |
| Final Release qualification | PASS | All 13 checks passed in Saved/Qualification/v110-rc1-release-retry/report.json. The validator verified 950 evidence files. Fixed-1080p P99 was 9.6875 ms against 10.8663 ms. The warning margin was exceeded and the gate passed. |
| Remove dependency on etc-identity.json | NOT TESTED | Removal was not performed. The About panel still reads the file, Unreal stages it as NonUFS, and the installer and portable verifier require it. Existing identity cleanup remains in Future maintenance. |
| Existing numerical boundary validation | PASS | Current Release native suites and exact equivalence passed with GCC and MSVC. The production solver tests exercise radius-adjusted bounds, all six room faces, invalid initial placement, and timed contacts. |
| Randomized configuration testing | PASS | GCC and MSVC both passed seed 2954498305, with 128 generated cases and 46,080 steps each for single- and multi-ball production solvers. Both hit all six faces and recorded 108 pair contacts. Coverage includes varied room dimensions, radii, gravity, velocities, restitution and mass, plus invalid reset preservation. Transcripts and source are under Saved/RC1Recovery/final. |
| Shutdown reliability investigation | PASS | Six additional ordinary close requests exited 0 across running, paused and open-controls states. Force termination, crash and OS shutdown were NOT TESTED. |
| Complete-library transfer verification | PASS | The current PresetReview automation passed complete export, merge, conflict cancellation, remapping and restore. PlaylistTransfer passed whole-library restore with playlist dependencies and defaults. Both used the native production APIs. |
| Clean-machine standard-user compatibility | PENDING | Requires a fresh guest with matching prerequisites, graphics and an output endpoint. Historical guest results do not qualify RC.1. |
| Elevated all-users installer qualification | PENDING | Requires an isolated elevated guest, Program Files and HKLM verification, followed by uninstall. |
| Shipping security and privacy checks | PASS | Exact cooked configuration and runtime payload exclusions passed. Three process endpoint spot checks found no TCP sockets or UDP endpoints. Sanitized source staging has a separate privacy check. |
| Final installer license page and verification | PENDING | The verified preliminary installer omitted the approved wizard license page. Rebuild only Setup against the already verified payload and recheck the resulting installer. |
| Local dual-checksum distribution verification | PENDING | Verify matching coverage of public Source, Win64, Setup and Documentation from a version-specific directory. |
| Final historical preservation | PASS | Verified 40 earlier local release files, beta.2 manifests, all 440 fixtures, and the first failed RC.1 report and logs. A read-only GitHub comparison found all 19 releases, 19 tags, 79 assets and public main unchanged. Repeat after staging. |
