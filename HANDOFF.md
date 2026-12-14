# Amiga Boing production qualification handoff

## Current checkpoint ? v1.1.0 stable qualification

The release owner authorized stable local preparation after independent RC.2 technical acceptance and separately confirmed Escape exit. Record the accepted archive, both hashes and review scope in the separate RC.2 technical acceptance receipt. Keep the RC.2 archive unchanged. The stable [acceptance checklist](docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md) and [release plan](docs/V110_STABLE_RELEASE_PLAN.md) govern the remaining checks. Beta.2 remains the public download.

The stable application compiles its About fields, standalone title and export version through BoingApplicationIdentity.h. Verify the staged Shipping build and installer version resources separately. The local Shipping and Editor builds used UE 5.8.4. Full Release qualification is tracked separately from the application and installer probes.

Record artifact inventory and complete local publication preparation using the [publication checklist](docs/V110_STABLE_PUBLICATION_CHECKLIST.md). Publication requires separate approval.

## Historical checkpoint — RC.2 staging

All eight RC.2 artifacts are verified locally and pending independent acceptance. The packaging receipt is releases/Amiga-Boing-v1.1.0-rc.2-packaging-verification.json. The full path, byte size, SHA-256 and SHA-512 for each artifact are in Saved/RC2/final/artifact-inventory.json.

<!-- RC.2 qualified checkpoint -->
All 13 Release groups passed, including three live 30-minute sessions. 9.8386 ms fixed-1080p P99 against 10.8663 ms. PASS with a warning. The missing historical checklist was restored byte-for-byte in the isolated Editor copy. The separate failed report, resumption ledger and retained valid preflight evidence remain preserved. The extended default, four-ball and screensaver trials passed. The archive contains the checklist as it stood at freeze. The separate staged receipt records post-freeze verification, and the working checklist reflects that result.
<!-- End RC.2 qualified checkpoint -->

Three historical screensaver attempts ended at 1,132.969, 0.359 and 465.596 seconds. The monitored foreground dismissal correlated with pointer movement. Windows denied the separate window-station attempt. See Saved/RC2/blocked-review/screensaver-blocker.json. The subsequent reserved-desktop trial completed the full four-hour gate. The initial failed evidence remains available.

The isolated final Release report passed all 13 groups with the unchanged gates. The three 30-minute runs are separate from the three extended runs. The guest-side OS shutdown request did not return a normal process-exit result before the host limit. Evidence remains in Saved/RC2/guest-os-shutdown-retry.

The resumed Release run passed all 12 pre-soak checks. Fixed-1080p P99 measured 9.8386 ms, passing the unchanged 10.8663 ms failure limit with the existing warning. The first 30-minute attempt failed at 30.650 simulated seconds with 0.006665 seconds dropped and zero bounds violations. Keep the raw log and failed report in Saved/Qualification/v110-rc2-release-resumed. The first tick ran editor-only Python scripts taking 139.412 ms, and the early timing evidence is consistent with their contribution to crossing the 250 ms frame ceiling. The one controlled startup probe applies the same -DisablePython flag already used by the screensaver test. Its production coordinator retains all 12 successful checks and uses the exact runtime and gates.

Corrected Shipping current-user and elevated all-users Setup checks passed. The corrected clean guest also completed standard-user launch and shutdown with no exposed audio endpoint. Native 1080p and 4K launches passed from both distributions, and their About captures confirmed the fixed identity at 1080p. Clean-machine listening remains BLOCKED with the owner's deferral.


The Escape regression is reproduced in the verified published beta.2 Shipping build and corrected in RC.2. The latest Editor and Shipping builds passed the native keyboard checks. Escape cancels the current dropdown, modal or runtime mode before closing the F1 panel or requesting standalone exit. The display cancellation reuses the Revert button's complete rollback. The Development Editor is qualifying from the byte-identical project in Saved/RC2/editor-exact after a locked generated PCH blocked the workspace build. The first corrected Release attempt is preserved in Saved/Qualification/v110-rc2-release-final. Its preservation check encountered a missing historical checklist in the isolated copy. The exact checklist was restored, and Saved/RC2/resume-release.ps1 checks the resumption prerequisites and runs the unchanged remaining checks and sequential extended trials.


The earlier RC.2 clean Windows guest showed gameplay and movement with no exposed audio endpoint, then failed to close within the ordinary 20-second verification window. The failure remains under Saved/RC2/guest-output-final. The same guest passed elevated Setup, downgrade rejection, RC.1 to RC.2 upgrade and user-data preservation. The comparison against the frozen RC.1 runtime is separate from the owner's audio listening deferral. The current verified working Win64, Setup and documentation artifacts are in Saved/RC2/current-rc2/deliverables. Earlier working distributions remain preserved in Saved/RC2/deliverables.


The owner authorized local corrective development and extended production qualification. The RC.1 candidate and all eight distributions remain frozen and its independent review remains separate. RC.2 switches About and Unreal metadata to General Project Settings and fixes the installer identity defaults. The active project has no identity JSON file. The Python suite passed 54 tests, including the no-JSON staging case. Check [RC.2 acceptance](docs/V110_RC2_ACCEPTANCE_CHECKLIST.md) for current qualification and artifact status.

The owner confirmed ordinary audio and deferred clean-machine listening only because the available guest exposed no audio endpoint. The original blocked outcome remains in the record. The corrected no-endpoint launch and shutdown passed separately.

Use the [stable v1.1.0 plan](docs/V110_STABLE_RELEASE_PLAN.md) after independent RC.2 acceptance and separate release-owner authorization. Consult the [maintenance policy](docs/MAINTENANCE_POLICY.md). GitHub publication, v1.2.0 implementation and Android remain outside the authorized scope.


RC.1 passed all 13 Release checks and all three 30-minute stability sessions. The initial default attempt that dropped 0.150 seconds remains preserved in Saved/Qualification/v110-rc1-release. The passing Release report is in Saved/Qualification/v110-rc1-release-retry.

The eight requested artifacts are staged in releases, with both checksum manifests in releases/v1.1.0-rc.1. Saved/RC1Recovery/final/artifact-inventory.json records exact paths, sizes and both hashes. Keep the candidate pending independent review.

The isolated Shipping build and cook, both native-resolution portable checks, and current-user and elevated all-users installation and uninstall passed. The final Setup includes the approved license page. Both Windows executables are unsigned. Clean standard-user launch and shutdown passed. Clean-machine audio remains blocked because the guest exposed no audio endpoint. The [RC.1 checklist](docs/V110_RC1_ACCEPTANCE_CHECKLIST.md) tracks these separate outcomes and the deferred identity-file maintenance.

# v1.1.0-beta.2 development handoff

Beta.2 passed independent technical acceptance and is the [current Windows prerelease](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/tag/v1.1.0-beta.2). All six public assets passed anonymous download and both public manifests verified the four distributions. Track evidence, remaining qualification, and candidate preparation in the [beta.2 acceptance checklist](docs/V110_BETA2_ACCEPTANCE_CHECKLIST.md). The approved scope covers F1 category navigation and benchmark readability, trajectory contrast, and lower-right telemetry. The identity-file cleanup remains in Future maintenance. The next milestone requires separate authorization.

The UE 5.8.4 Development Editor build passed after an initial stall. The successful `-NoUBA` retry completed both changed C++ translation units and the Editor link. Eight native 1080p and 4K PIE PNGs are in `Saved/Qualification/v110-beta2-default-reviewed-usability`. All 13 Release checks passed in `Saved/Qualification/v110-beta2-release-default-reviewed`. The run revalidated the isolated successful default soak and completed fresh customized and screensaver sessions. Previous failed Release reports remain preserved.

The frozen source candidate and original packaging receipt are in `releases/` as `Amiga-Boing-v1.1.0-beta.2.zip` and `Amiga-Boing-v1.1.0-beta.2-packaging-verification.json`. Both files match their qualification-folder originals under SHA-256 and SHA-512. The source archive contains 1,158 files and 521,123,753 bytes. SHA-256 is `71b7c399a5885f4a97bb48d06b420eff9a3cf8f01f4fb1fa7a9255636f32e6a3`. Its final verification covered all 1,157 manifest entries.

The Win64 ZIP, Setup executable, documentation ZIP and both checksum manifests are also in `releases/`. Windows Shipping was built and cooked from a fresh extraction of the frozen source. The portable game passed native 1080p and 4K checks. Inno Setup 6.7.3 metadata and the isolated current-user install, all 85 installed payload hashes, and uninstall passed. The documentation ZIP passed fresh extraction, link and license checks. The exact artifact paths, sizes and hashes are in `Saved/b2dist/beta2-distribution-verification.json`. The public files are staged under `releases/v1.1.0-beta.2/`. The qualification archive and its receipt preserve their original evidence. Clean-machine and elevated all-users compatibility remain unverified.

## Historical development suspension handoff

Public distributions require both `SHA256SUMS.txt` and `SHA512SUMS.txt`. Follow the [public release checksum policy](docs/RELEASE_PACKAGING.md#public-release-checksum-policy) and retain the original SHA-256 internal evidence. Development remains suspended.

## Public release checkpoint

Edward Teach Computing approved PolyForm Noncommercial License 1.0.0 for original contributions it owns. The [public repository](https://github.com/Edawen/Amiga-Boing-Demo) has 18 annotated [version tags](https://github.com/Edawen/Amiga-Boing-Demo/tags), and the [release catalog](https://github.com/Edawen/Amiga-Boing-Demo/releases) has 18 published releases with 55 publicly downloaded, hash-verified assets. The [beta.1 release](https://github.com/Edawen/Amiga-Boing-Demo/releases/tag/v1.1.0-beta.1) is the current Windows prerelease. The public Git repository uses SHA-256 object IDs. The original internal archives and accepted checksums retain their original scope. Development stays suspended. Further publication or development requires its own authorization.

The release owner accepted v1.1.0-beta.1 and suspended feature development. The frozen source under `releases/Amiga-Boing-v1.1.0-beta.1.zip` has SHA-256 `8b2e356b7cc2277e4dc7c086d713e90f8009a270cdc766c745116732fc004e3e`. See the [technical acceptance receipt](docs/V110_BETA1_TECHNICAL_ACCEPTANCE_RECEIPT.md) and [resume prompt](RESUME_DEVELOPMENT.md).

The [suspension checkpoint](docs/DEVELOPMENT_SUSPENSION.md) records the delivered packages, local repository, exact inventory and verification status.

Local evidence root: `[workstation path omitted]`. The working launcher is `[workstation path omitted] Windows Application\Amiga-Boing-v1.1.0-beta.1-Win64\Demo_Amiga_Boing.exe`. The verified installer, portable ZIP and documentation ZIP are in the development project's `releases` directory. The reconstructed Git repository is under `pub/Amiga-Boing-Demo` in the evidence root. Its version subdirectories in `pub/distribution-drafts` carry the local release notes, downloadable files and SHA256SUMS.

The verified portable executable is `Demo_Amiga_Boing.exe` at the top of the fresh extraction of `releases/Amiga-Boing-v1.1.0-beta.1-Win64.zip`. The development workstation ran the extracted Shipping application at 1080p and 4K. Clean-machine testing remains open.

The public remote is `https://github.com/Edawen/Amiga-Boing-Demo.git`. Reconstructed release snapshots use annotated version tags and truthful reconstruction dates. The proposed branches are `main` for the latest accepted baseline and `develop` for subsequent authorized work. Follow the [GitHub policy](docs/GITHUB_MAINTENANCE.md). The first public series was authorized under PolyForm Noncommercial License 1.0.0.

Use Unreal 5.8.4, Windows x64, MSVC, the Windows SDK and Python for development. Use Inno Setup 6.7.3 for the installer. In a fresh accepted-source extraction use Unreal `Build.bat Demo_Amiga_BoingEditor Win64 Development -Project=<uproject> -WaitMutex -NoHotReload` and `Build.bat Demo_Amiga_Boing Win64 Shipping -Project=<uproject> -WaitMutex`. Cook using `RunUAT.bat BuildCookRun -project=<uproject> -NoP4 -utf8output -platform=Win64 -clientconfig=Shipping -skipbuild -cook -stage -pak -iostore -archive -archivedirectory=<path> -unattended -CrashReporter=false`. See [build instructions](docs/BUILD_FROM_SOURCE.md) and [installer source](installer/README.md).

Use `python tools/qualify_boing.py --profile quick`, then the relevant [qualification profiles](docs/QUALIFICATION_PROFILES.md) and the Release profile with its actual live evidence inputs. The accepted v0.7.0 source archive is a historical reference prerequisite. Preserve the default performance gate and the v0.4.0 rendering waivers. Working beta.2 material, if any, stays separate from accepted-source builds. See [outstanding work](TODO.md) before planning any further milestone.

# Historical v1.1.0-beta.1 development handoff

Alpha.5 received independent technical acceptance. Its frozen archive is preserved and its workspace checklist records 27 PASS. The separate technical receipt is in releases. The final alpha.5 fixed-1080p P99 was 8.6728 ms against the unchanged 10.8663 ms failure threshold. Its historical failed reports and successful corrected report remain intact.

The frozen alpha.6 candidate is releases/Amiga-Boing-v1.1.0-alpha.6.zip. It contains 995 files and 316,594,951 bytes. SHA-256 is `2491eee5453ed16a99416eabd5a30b018c753350d23b556ef9fe567d39f6cd47`. Fresh verification passed all 994 manifest entries, the media and the current Release report. Post-promotion preservation verified 19 earlier archives and all 440 MCP fixtures. The separate packaging receipt reconciles the workspace checklist with the staged copy. Independent technical acceptance is recorded in the separate alpha.6 technical acceptance receipt. The accepted archive remains unchanged.

The [beta.1 checklist](docs/V110_BETA1_ACCEPTANCE_CHECKLIST.md) records the milestone. Educational overlays use bounded observations and copied solver prediction. Typed Audio and Visualization profiles extend the version-6 library, with explicit Ball and instance audio inheritance.

# v1.1.0-alpha.5 development handoff

The [alpha.5 checklist](docs/V110_ALPHA5_ACCEPTANCE_CHECKLIST.md) tracks advanced cameras, complete demonstrations and current evidence. Educational overlays and audio expansion begin only after separate authorization. Android remains deferred to v2.0.0.

## Alpha.5 corrective pass

Controlled profiling isolated a game-thread timing artifact from per-frame CSV enumeration during recording. The corrected runner waits out the measured frame window under the same configuration and gate. Classic 4:3 and native widescreen are verified in PIE and cooked Win64. The original corrected Release run at Saved/Qualification/v110-alpha5-corrective-final passed all 13 checks with two fresh soaks. Temporary verification then caught and rejected an encoded copyright mismatch in the packager. The final applicable 13-pass Release run is Saved/Qualification/v110-alpha5-packaging-verified. The accepted renderer settings, 512-frame callback and benchmark limits are unchanged. The report validates the unchanged runtime's earlier default soak and a fresh customized soak. The original complete run and the packaging rejection remain preserved.

The frozen source candidate is releases/Amiga-Boing-v1.1.0-alpha.5.zip. It contains 736 files and 223,529,943 bytes. SHA-256 is `8d6c195b6fe897694cb8248ad70c419d2e780f65d521150c8a37669e67bfe026`. Fresh extraction verified all 735 manifest entries and the included media. The post-staging receipt records local verification. The archive subsequently received independent technical acceptance.

This section records the alpha.5 history.

## Pre-correction alpha.5 disposition

The revised candidate passed live camera and scene checks, all six native capture pairs and Win64 Development cooking. The Release gate failed at 11.0056 ms fixed-1080p P99. The configured threshold remains approximately 10.8663 ms. The first performance comparison and the revised raw evidence are both retained. Do not promote an archive while this gate is unresolved. The revised Release report is under Saved/Qualification/v110-alpha5-revised. Original live gameplay passed 1,833.973 wall seconds. The customized session stopped at 1,387.367 simulated seconds after an audio-buffer underrun. A separate same-fingerprint repeat passed under Saved/Qualification/v110-alpha5-multi-soak-repeat with 1,837.420 wall seconds, 1,804.208333 simulated seconds and zero audio-buffer warnings. The original Release report remains intact and unqualified.

Cooked 1080p and 4K verification, camera-operation video, linked composition, and Christmas snapshot transfer are in [workstation path omitted] Live follow and scene replacement evidence is under Saved/Qualification/v110-alpha5-resource-check-2. The frozen alpha.4 archive and all earlier releases remain preserved. See [test results](docs/TEST_RESULTS.md).

## Alpha.4 history


Track the active room, surface, lighting and reflection work in the [alpha.4 checklist](docs/V110_ALPHA4_ACCEPTANCE_CHECKLIST.md). The final Release retry passed 13 of 13 checks. The packaged evidence preserves the first performance failure, the passing repeat and two full live soaks verified against the same compiled runtime. [Test results](docs/TEST_RESULTS.md) record the native 1080p, 4K cooked, shadow and rendering evidence.

The frozen candidate is `releases/Amiga-Boing-v1.1.0-alpha.4.zip`. It contains 774 files and 301,425,882 bytes. SHA-256 is `26d65a21f4e60b2ec9093394f930cc856aa298bcdd65dbebd4cbee560a032dfe`. Fresh extraction verified all 773 manifest entries, 522 included qualification hashes, 78 PNGs, 5 WAVs and 2 MP4s. Post-freeze preservation verified 17 earlier ZIPs and all 440 MCP fixtures. The frozen package subsequently received independent technical acceptance. See the separate receipt under releases.

## v1.1.0-alpha.3 historical handoff

Follow the [alpha.3 checklist](docs/V110_ALPHA3_ACCEPTANCE_CHECKLIST.md) for multi-ball simulation and reusable Ball Sets. The fresh Release profile passed all 13 checks, including separate 30-minute Modern Original and four-ball soaks. [Test results](docs/TEST_RESULTS.md) identify the cooked gameplay, interface, audio/video and native performance evidence. Independent source candidate review gates the next authorized milestone.

The frozen candidate is `releases/Amiga-Boing-v1.1.0-alpha.3.zip`. Fresh extraction verified 572 manifest entries, the distribution fingerprint, 18 PNGs, five WAVs and three MP4s. The archive contains 573 files and 97,246,520 bytes. SHA-256 is `de4e55b97d388b4122f6652dc575fcd90b2a25939c7132b3f46b458b10c28b9c`. The post-freeze preservation check verified the 16 earlier ZIPs and all 440 MCP fixtures. The release owner independently accepted alpha.3 and recorded that decision in a separate receipt.

## v1.1.0-alpha.2 historical handoff

Follow the [alpha.2 checklist](docs/V110_ALPHA2_ACCEPTANCE_CHECKLIST.md) and the [ball and material guide](docs/BALL_MATERIALS.md). Alpha.2 authorizes one customizable ball.

The frozen `releases/Amiga-Boing-v1.1.0-alpha.2.zip` contains 464 files and is 162,282,220 bytes. Its SHA-256 is `4b8981e226e076263399a1b50a44e624fd9168c19ce154be01a250c11d6babb3`. Fresh extraction verified all 463 manifest entries, the distribution fingerprint and the included media. The fresh Release run passed 13 of 13 checks, including the live soak. Post-promotion preservation verified the 15 earlier ZIPs and all 440 MCP fixtures. Independent technical acceptance is recorded in the separate alpha.2 receipt in releases.

## v1.1.0-alpha.1 historical handoff

Follow the [alpha.1 checklist](docs/V110_ALPHA1_ACCEPTANCE_CHECKLIST.md) and the [master design](docs/V110_MASTER_DESIGN.md). Alpha.1 covers presets, migration, F1 layout and rendering-control explanations. Independent review and explicit authorization are required before alpha.2.

Independent review accepted the first candidate's archive checks and the categorized F1 layout. The reviewed bytes are preserved in `releases/Amiga-Boing-v1.1.0-alpha.1-candidate-dceb8fc8.zip` with SHA-256 `dceb8fc8a721c681cfa1476e6a0e27d0a710d93c1fb48d16ac1808edf71788e0`. The five preset corrections are tracked separately in the alpha.1 checklist.

The corrected `releases/Amiga-Boing-v1.1.0-alpha.1.zip` contains 393 files and is 78,647,102 bytes. Its SHA-256 is `02d41d4f01c4414dee1f46692141b40af2fdd7f470578033cef3f080758b465c`. Fresh extraction verified all 392 manifest entries, the distribution fingerprint and the included media. The fresh Release run passed all 13 checks, including the 30-minute live soak. PRESET-001 through PRESET-005 passed. Independent technical acceptance is recorded in the separate alpha.1 receipt in releases.

# v1.0.0 production handoff

The release owner independently accepted the v0.9.0 pair for internal use and authorized v1.0.0 production preparation. Follow the [current checklist](docs/V100_ACCEPTANCE_CHECKLIST.md), [build instructions](docs/BUILD_FROM_SOURCE.md) and [production decisions](docs/PRODUCTION_RELEASE.md). Public distribution requires explicit approval.

The fresh `v100-release` run passed 13 checks, including the full live soak. The source archive compiled and ran from a fresh extraction. The extracted Win64 executable passed the 1080p and 4K desktop checks, audible test and standalone gameplay spot check. Independent review accepted both frozen archives as the internal Windows production baseline. The post-review receipt at `releases/Amiga-Boing-v1.0.0-technical-acceptance-receipt.json` in the development workspace records the decision and links it to the original publication receipt. Clean-machine compatibility and public distribution authorization remain blocked.

The [roadmap](TODO.md#release-roadmap) assigns additional Windows application functionality to v1.1.0 and defers Android support to v2.0.0. Preserve the shared architecture's cross-platform suitability.

# v0.9.0 historical handoff

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

The release authority independently accepted v0.8.0 at SHA-256 `571790c90e34866e4f45fe08eed2abd3cb5dd0c1d0bad8833c2db643bfdf8a81` and authorized v0.9.0 release preparation. Follow the [v0.9.0 checklist](docs/V090_ACCEPTANCE_CHECKLIST.md) and [build instructions](docs/BUILD_FROM_SOURCE.md). Preserve the eight accepted archives and the original v0.8.0 candidate. See the [production plan](docs/V100_RELEASE_PLAN.md) for later work after independent v0.9.0 review.

The v0.9.0 source review ZIP is `releases/Amiga-Boing-v0.9.0.zip` with SHA-256 `59d3c6038827dce3cd89095c9a54ef703e8dee9f62d1adbdad070a41e6f75dd5`. The Win64 review ZIP is `releases/Amiga-Boing-v0.9.0-Win64.zip` with SHA-256 `1daea05c0b5d820130f23e61f25b036ef3562035f42b2677560e6b0b3599fbe6`. Both exact ZIPs passed the distribution review and manifest verification. The `v090-release-staging-fix` report passed all 13 checks and retains the validated earlier live soak. The workspace checklist records 27 passing requirements and the promoted ZIPs await independent acceptance.

## v0.8.0 historical handoff

The release authority independently accepted v0.7.0 and authorized v0.8.0. Its approved archive SHA-256 is `906829b70f8bc13d214f935f72802c2e05811c7c37ed75b8089fc168970eda3a`. v0.8.0 adds the qualification runner and release gate. The accepted map, default renderer, controls, solver, 512-frame mixer and collision sounds carry forward.

Use the [v0.8.0 acceptance checklist](docs/V080_ACCEPTANCE_CHECKLIST.md), [test results](docs/TEST_RESULTS.md), [qualification instructions](docs/AUTOMATED_TESTING.md) and [release gate](docs/RELEASE_ACCEPTANCE_GATE.md). The [v0.4.0 checklist](docs/V040_ACCEPTANCE_CHECKLIST.md) retains waivers L03 and L04 and their original measured deficiencies.

TEST-080-001 was the only failure found in the first independent review. The ordinary Python fixture deadline now allows for interpreter startup. All 28 tests passed in six Windows runs, including one with a 0.75-second child startup delay, and three Ubuntu runs under WSL. The corrected candidate carries the `v080-test-080-001-release` report with 13 passing checks and the corresponding fixed-pose visual review. The report records the validated adoption of the exclusive live soak through `--soak-evidence`.

All seven accepted archives are protected. The originally reviewed candidate is preserved at `releases/Amiga-Boing-v0.8.0-candidate-80335315.zip` with SHA-256 `80335315b756aa23ce0ab9bee043c49b42997f9e819a3da6b19127a46aa8e0d4`. The corrected v0.8.0 candidate is subject to independent review before v0.9.0 work begins.

The cooked alpha.7 runtime review verified both native resolutions, all seven benchmark profiles, screenshot modes and filename metadata, and display confirmation and recovery. The final Release qualification passed all 13 checks in `Saved/Qualification/v110-alpha7-release-final`, including two fresh 30-minute live sessions. The accepted alpha.6 archive remains frozen and all earlier archives retain their existing checksums.

The frozen alpha.7 candidate is `releases/Amiga-Boing-v1.1.0-alpha.7.zip`. It contains 1,112 files and 531,809,834 bytes. SHA-256 is `5159a2ec1e262a91de4f0764197652f898b239f2401f0edce14033e1549b724f`. Temporary verification, fresh extraction and all 1,111 manifest entries passed. The separate packaging receipt records post-staging verification and prior-release preservation. Independent technical acceptance is recorded in the separate `releases/Amiga-Boing-v1.1.0-alpha.7-technical-acceptance-receipt.json`. The alpha.7 archive remains frozen.

## Beta.1 runtime

Screensaver preferences and reusable playlists use preset library schema 8. The F1 Screensaver section supports activation, editing, temporary audio and display selection, and portable playlist transfers. The previous live analytical state is checkpointed in memory. Native .scr hosting is deferred. See the [screensaver architecture](docs/SCREENSAVER_ARCHITECTURE.md), [playlist guide](docs/DEMONSTRATION_PLAYLISTS.md) and [restoration details](docs/SCREENSAVER_RESTORATION.md).

The workspace editor compile, isolated Win64 Development cook, 49 Python tests, exact numerical comparison, preservation checks and all 38 Unreal automation tests passed. Current qualification evidence and open items are tracked in the [beta.1 checklist](docs/V110_BETA1_ACCEPTANCE_CHECKLIST.md).

The final beta.1 Release report passed all 13 checks. It revalidated the default soak from the same compiled runtime and completed fresh four-ball and screensaver soaks. The final report is `Saved/Qualification/v110-beta1-release-slate/report.json`. Confirmed the existing fixed-1080p performance warnings and unchanged failure threshold. The archive requires verified staging and independent review.

The frozen beta.1 candidate is `releases/Amiga-Boing-v1.1.0-beta.1.zip`. It contains 1,125 files and 512,468,264 bytes. SHA-256 is `8b2e356b7cc2277e4dc7c086d713e90f8009a270cdc766c745116732fc004e3e`. Temporary verification, fresh extraction and all 1,124 manifest entries passed. The separate packaging receipt records the post-staging checks and the workspace acceptance totals. Independent beta.1 review is pending.

Public Git checkout for the SHA-256 remote: `[workstation path omitted]`. The earlier reconstruction is preserved separately.
