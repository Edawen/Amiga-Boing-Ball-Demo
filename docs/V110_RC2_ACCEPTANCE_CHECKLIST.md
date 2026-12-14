# v1.1.0-rc.2 acceptance checklist

RC.2 starts from the frozen RC.1 candidate while independent RC.1 archive review remains separate. Scope is corrective development and local qualification. Stable promotion and publication require separate authorization after independent RC.2 acceptance.

| Requirement | Status | Evidence |
| --- | --- | --- |
| Preserve RC.1, historical releases, and 440 MCP fixtures | PASS | Both hashes match all eight frozen RC.1 artifacts and the four public-staging copies. Compared 40 older release files, both beta.2 sets, the original RC.1 failure evidence and 440 fixtures. Read-only GitHub comparison verified all 19 releases, 19 annotated tags, 79 assets and public main. |
| Remove live identity-file dependency | PASS | The live dependency is absent from compilation, staging, portable and installed payloads. Both PE resources and Setup use the exact organization, notice and release version. About screenshots from both distributions verify the displayed values. |
| Fresh source extraction and Win64 build/cook | PASS | UE 5.8.4 Win64 Shipping linked from an isolated fresh extraction. A separate cook-prerequisite attempt collided with an owned Editor Live Coding mutex. The retry built the isolated Editor and cooked successfully with exit 0. Logs in Saved/RC2/fresh. |
| No-endpoint operation and shutdown | PASS | The final corrected Shipping executable launched and shut down with exit 0 under a clean standard account without an audio endpoint. The earlier failed close and the controlled RC.1/RC.2 comparison are preserved. Endpoint listening remains BLOCKED. |
| Clean-machine audio | BLOCKED | The RC.1 guest exposed no audio endpoint. The owner confirmed ordinary audio and explicitly deferred only clean-machine audio verification unless an actual defect is discovered. This is a deferral, with the original BLOCKED result retained. |
| Abnormal termination and restart | PASS | Actual isolated process kills and separate restarts during gameplay and screensaver operation preserved the committed library. Corrupt-primary recovery reused the retained backup. Invalid primary and backup files allowed normal default startup. |
| Operating-system shutdown | BLOCKED | The isolated guest recorded the shutdown request. The host observation timed out before clean process exit could be verified. No OS crash was exercised. |
| Extended configuration stress | PASS | Seed 2954498306 covered 56 accepted and 56 rejected operations with bounded object counts, exact persisted-state preservation on rejection and an active 64-ball configuration. Production Unreal transfer automation covered imports and library restoration. The separately opted-in final Release and extended screensaver passed real transitions. The earlier unflagged harness result is retained. |
| Existing functionality and numerical equivalence | PASS | Unreal native runtime, visual and preset integration groups passed. GCC and MSVC matched the exact 72,000 reference states and 897 events, and each passed both solver modes with 128 seeded configurations. |
| Release, performance and audio qualification | PASS | All 13 Release groups passed, including three live 30-minute sessions. 9.8386 ms fixed-1080p P99 against 10.8663 ms. PASS with a warning. The missing historical checklist was restored byte-for-byte in the isolated Editor copy. The separate failed report, resumption ledger and retained valid preflight evidence remain preserved. |
| Release 30-minute default gameplay | PASS | 1,803.933 simulated seconds, 1,834.387 wall-clock seconds, all six boundaries, and zero dropped time and bounds violations. |
| Release 30-minute customized multi-ball gameplay | PASS | 1,802.675 simulated seconds and 929 pair impacts, with zero rejected steps, overlaps and dropped time. |
| Release 30-minute screensaver playlist | PASS | 1,805.460 wall-clock seconds and 91 observed transitions. |
| Extended default gameplay | PASS | 7,233.0 wall-clock and 7,205.6 simulated seconds. 10,784 boundary impacts and 0 pair impacts. Peak audio concurrency 3. Zero bounds, dropped time and audio-buffer faults. |
| Extended customized multi-ball gameplay | PASS | 7,236.6 wall-clock and 7,202.7 simulated seconds. 49,303 boundary impacts and 3,909 pair impacts. Peak audio concurrency 6. Zero bounds, dropped time and audio-buffer faults. |
| Extended screensaver playlist | PASS | 14,405.7 wall-clock and 14,403.7 simulated seconds. 131,189 boundary impacts and 10,656 pair impacts. Peak audio concurrency 6. Zero bounds, dropped time and audio-buffer faults. 721 transitions. |
| Native Windows runtime and installer | PASS | Portable and current-user installed gameplay passed native 1920 × 1080 and 3840 × 2160 with clean shutdown. Setup and uninstall passed under the current user and in the elevated guest. The guest enforced downgrade rejection and preserved data through the upgrade and uninstall. |
| Security and licensing | PASS | Verified cooked settings disable development services and exclude the Android File Server token. The exact Shipping runtime passed repeated normal close and observed no TCP sockets or UDP endpoints. Approved license, separate terms and unsigned status are retained. The final public Source ZIP passed privacy scanning, archive verification and fresh extraction. It excludes internal qualification evidence and MCP fixtures. |
| RC.2 staging and dual checksums | PASS | Eight review artifacts were verified and placed in releases. Both public manifests cover the four distributions in releases/v1.1.0-rc.2. See the receipt and Saved/RC2/final/artifact-inventory.json. |
| Stable planning and maintenance transition | PASS | Prepared the stable release plan, draft notes, publication checklist and v1.1.x maintenance policy. Recorded the requested v1.2.0 expansion in the roadmap and preserved the Android deferral. |
| Independent RC.2 acceptance | PASS | Independent technical acceptance and successful reconstruction were recorded in the separate RC.2 receipt. Windows runtime, installer execution, MSVC, and external evidence inspection were developer evidence or outside the independent review. |

## Separate qualification items

| Requirement | Status | Evidence |
| --- | --- | --- |
| Python regression and packaging tests | PASS | 54 tests, including current no-JSON sanitization and the existing archive checks. |
| Exact numerical reference equivalence | PASS | 72,000 original states and 897 collision events matched exactly in the RC.2 preflight. |
| Native GCC and MSVC suites | PASS | Both compilers passed the registered suites. Extra seed 2954498305 ran 46,080 frames per solver and observed 108 pair contacts. |
| Approved license and installer EULA | PASS | Exact approved source license digest and EULA matched during staging. |
| Windows executable metadata | PASS | Windows VERSIONINFO matched project version, organization and copyright for both Shipping executables in the freshly extracted ZIP. |
| Interrupted preference and preset writes | PASS | Actual isolated process interruption and separate incomplete-file and corrupt-primary fixtures preserved the last committed primary/backup and allowed valid recovery. Live interruption of a specific successful rename was outside this probe. |
| Interrupted benchmark execution and report recovery | PASS | A running native Quick trial was forcibly stopped. The same profile reopened and produced valid native JSON exports. |
| Benchmark report interrupted during atomic publication | NOT TESTED | The report completed before its atomic write could be interrupted. Active benchmark interruption and report regeneration passed separately. |
| Interrupted screenshot publication | PASS | Terminated the live runtime with its staged 4K image present and confirmed a valid new 3840 ? 2160 PNG after restart. |
| Complete-library transfer | PASS | On the final rebuilt Editor module, production PresetReview and PlaylistTransfer passed complete-library export, merge, conflict handling, restore and playlist dependencies. |
| Native 1080p and 4K launch and 1080p About | PASS | Both distributions ran and shut down at 1920 × 1080 and 3840 × 2160. About values were verified at 1080p in both distributions. The 4K captures substantiate gameplay. |
| P99 | PASS | 9.8386 ms fixed-1080p P99 against 10.8663 ms. PASS with a warning. |
| Historical audio deferral | BLOCKED | The RC.1 clean guest exposed no audio endpoint. Owner deferral only covers this clean-machine listening check. |
| Elevated all-users installer and user data | PASS | The final corrected Setup verified its expected Program Files location, HKLM publisher and all 84 manifested files. RC.1 downgrade was refused and RC.1-to-RC.2 upgrade passed. User presets and backup remained byte-identical through upgrade, rejected downgrade and uninstall. |
| Windows Setup identity and license | PASS | The final unsigned Setup compiled with Inno Setup 6.7.3 and the approved EULA. The installer shows v1.1.0-rc.2, Edward Teach Computing and the exact copyright notice. |
| Final documentation ZIP | PASS | Fresh extraction verified 157 members, the approved license and local documentation links. |

## Escape and clean exit correction

| Requirement | Status | Evidence |
| --- | --- | --- |
| Reproduce default Escape in published beta.2 Shipping | PASS | The exact previously downloaded Win64 ZIP matched both published hashes. Its Shipping process stayed open after Escape in ordinary play. Escape dismissed the open panel, and native window close exited 0. Evidence in Saved/RC2/escape-beta2. |
| Escape priority and event consumption | PASS | Final Shipping passed default exit, dropdown-only dismissal, benchmark cancel, screensaver dismiss with restored paused pose, native display preview rollback, and focused-text panel dismissal. PIE verified dropdown, benchmark and F1 dismissal before the editor Stop command. |
| Unsaved settings, remapping and migration | PASS | Shipping opened the established Apply/Discard/Cancel dialog. Escape cancelled the modal without closing the process; a later Discard closed it cleanly. No preference or backup hashes changed. Production automation covers Escape remapping and legacy keyboard migration. |
| PIE and Win64 Shipping Escape and Alt+F4 | PASS | Both reached the expected termination in floating PIE with the Editor retained. Shipping exited 0 across seven keyboard cases. Artifacts and findings are under Saved/RC2/escape-pie-final and Saved/RC2/current-rc2/escape-shipping-runtime. |
