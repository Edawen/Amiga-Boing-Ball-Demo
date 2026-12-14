# v1.1.0-rc.1 production qualification

Local qualification resumed on 2026-12-13. Beta.2 is the accepted starting point. RC.1 carries forward its runtime behavior and existing qualification thresholds. Publication and subsequent milestones require separate authorization.

| Check | Status | Evidence |
| --- | --- | --- |
| Recover the latest verified checkpoint | PASS | The workspace configured beta.2 and had no Git metadata. The separate publication checkout was clean at beta.2. The previous Release report records 13 passes. The beta.2 Shipping cook ended with AutomationTool exit code 0. No RC.1 checklist, build, report or incomplete RC.1 command log was present in the project or known evidence locations. |
| Verify baseline source, archives and assets | PASS | RC.1 preservation verified 23 archives, 440 MCP fixtures, 155 accepted runtime inputs and three prior receipts. |
| Qualify RC.1 source offline | PASS | All five offline checks passed, including 53 Python tests, GCC, and exact deterministic equivalence. See the report under Saved/Qualification/v110-rc1-offline. |
| Build and qualify the RC.1 Editor | PASS | The Release run is under Saved/Qualification/v110-rc1-release. UE 5.8.4 UBT confirmed the Editor target was up to date. All six strict editor checks and 38 automation tests passed. PIE runtime and automated visual comparison passed. Manual review of the two native fixed views and their difference images is recorded in Saved/RC1Recovery/appearance-review.json. Performance passed, with fixed-1080p P99 of 8.6486 ms against 10.8663 ms. Audible collision and audio profile qualification passed. |
| Complete live stability checks | PASS | All three scenarios passed the unchanged 30-minute gate. The original default attempt with 0.150 seconds dropped is retained with its logs and hashes in Saved/Qualification/v110-rc1-release. |
| Build and verify Win64 Shipping, portable ZIP and installer | PASS | Isolated fingerprint-bound Shipping build and cook passed. The 86-member portable ZIP passed fresh extraction and native 1080p and 4K desktop checks. Inno Setup 6.7.3, matching metadata, current-user installation, all 85 installed payload hashes and uninstall passed. Evidence is under Saved/RC1Recovery. |
| Verify clean-machine and elevated all-users compatibility | BLOCKED | See the separate guest rows and both sets of guest receipts under Saved/RC1Recovery/final. |
| Prepare local source and documentation distributions | PASS | Both source ZIPs, the final Win64 ZIP and Setup, the verified documentation ZIP, and packaging receipt are under releases. The internal and public source ZIPs passed fresh extraction with 1,165 and 390 entries. The documented Shipping input fingerprints match the frozen source. |
| Independent RC.1 acceptance | PENDING | Review follows completed qualification and verified staging. |


## Independent production checks

The Release profile and the checks below have separate evidence. No new waivers apply.

| Check | Status | Evidence |
| --- | --- | --- |
| Default gameplay soak, 30 minutes | PASS | The isolated same-gate retry observed 1,834.849 wall seconds, 1,803.808333 simulated seconds, all six boundaries, 31 resource samples, zero dropped time, zero bounds violations and no buffer warnings. The initial dropped-time failure remains in the first Release run. |
| Customized multi-ball soak, 30 minutes | PASS | The fresh four-ball session observed 1,836.967 wall seconds, 1,802.658 simulated seconds, 929 pair impacts and no rejected steps, overlaps, bounds violations, dropped time or buffer warnings. |
| Screensaver playlist soak, 30 minutes | PASS | The fresh playlist session observed 1,803.192 wall seconds and 1,802.967 aggregate simulated seconds and 91 transitions. The original resource and transition logs passed the production validator. |
| Final Release qualification | PASS | All 13 checks passed for the current project fingerprint in Saved/Qualification/v110-rc1-release-retry/report.json. Fixed-1080p P99 was 9.6875 ms against 10.8663 ms. The warning margin was exceeded and the gate passed. |
| Remove dependency on etc-identity.json | NOT TESTED | Removal was not performed. The About panel still reads the file, Unreal stages it as NonUFS, and the installer and portable verifier require it. Existing identity cleanup remains in Future maintenance. |
| Existing numerical boundary validation | PASS | Current Release native suites and exact equivalence passed with GCC and MSVC. The production solver tests exercise radius-adjusted bounds, all six room faces, invalid initial placement, and timed contacts. |
| Randomized configuration testing | PASS | GCC and MSVC both passed seed 2954498305, with 128 generated cases and 46,080 steps each for single- and multi-ball production solvers. Both hit all six faces and recorded 108 pair contacts. Coverage includes varied room dimensions, radii, gravity, velocities, restitution and mass, plus invalid reset preservation. Transcripts and source are under Saved/RC1Recovery/final. |
| Shutdown reliability investigation | PASS | Six scoped Windows close requests exited 0 across ordinary gameplay, paused play and the open controls panel, two per state. Forced termination, crash and operating-system shutdown paths were NOT TESTED. |
| Complete-library transfer verification | PASS | The current PresetReview automation passed complete export, merge, conflict cancellation, remapping and restore. PlaylistTransfer passed whole-library restore with playlist dependencies and defaults. Both used the native production APIs. |
| Clean-machine standard-user compatibility | BLOCKED | The exact portable executable launched under a standard account and shut down with exit code 0. Guest has no enumerated audio device. Clean standard-user launch passed, audio compatibility is unverified. |
| Elevated all-users installer qualification | PASS | Setup and uninstall exited 0. The guest verified Program Files, HKLM registration, 85 installed payload hashes and removal of the launcher and registry entry. |
| Shipping security and privacy checks | PASS | UnrealPak confirmed the map, version, 512-frame audio configuration, editor remoting disabled and Android File Server settings and token absent. Three exact Shipping process spot checks found zero TCP sockets and zero UDP endpoints. The separate sanitized source credential, private-path, exclusion and local-link checks passed. |
| Final installer license page and verification | PASS | The final unsigned installer used the exact approved beta.2 EULA in the wizard and passed metadata, current-user install and uninstall, and 85 installed payload hashes. The earlier working installer remains in Saved. |
| Local dual-checksum distribution verification | PASS | The SHA256SUMS and SHA512SUMS manifests under releases/v1.1.0-rc.1 cover the same four public-facing files. Independent Windows Get-FileHash matched all eight requested artifacts and the four version-directory distribution copies. |
| Final historical preservation | PASS | Post-staging reverified 40 earlier local release files, both beta.2 checksum sets, all 440 MCP fixtures and the original RC.1 failure evidence. A read-only comparison reconfirmed 19 published releases, 19 annotated tags, 79 public assets and unchanged public main. |

The packaging receipt records the exact local candidate and its staged evidence. The checklist bytes at artifact freeze are retained as Saved/RC1Recovery/final/checklist-at-artifact-freeze.md. The live checklist also records the completed placement and post-staging verification. The original failing run and all Windows guest attempts are preserved. No new waivers apply. Independent acceptance remains pending.
