# Amiga Boing v1.1.0 stable acceptance checklist

Local stable preparation is authorized. GitHub publication requires a separate release-owner decision. Beta.2 remains the latest published version during preparation.

| Requirement | Status | Evidence |
| --- | --- | --- |
| Independent RC.2 acceptance and frozen baseline | PASS | Both hashes, exact byte size and 1,264 manifest entries confirmed before recording the separate technical acceptance receipt. |
| Stable version and compiled identity | PASS | Actual About, title and both Windows executables and Setup resources display the approved values and v1.1.0. The benchmark and screenshot export paths use the same compiled constant. |
| Shipping configuration tamper tests | PASS | 1080p About remained correct for the baseline, loose DefaultGame.ini, isolated Game.ini and command-line override attempts. All runs exited 0. The config was restored. Unreal automation confirmed the result with modified General Project Settings in memory. |
| Full stable qualification coverage | PASS | Stable selects the cumulative historical capabilities. Tests reject missing expanded audio evidence, and the full Release run executes the current profile. |
| Python, GCC, MSVC and Unreal automation | PASS | 55 Python tests, five standalone C++ programs on each toolchain, 72,000 states, 897 collisions, strict Editor and 39 Unreal automation tests. |
| Fresh stable Shipping build and cook | PASS | UE 5.8.4 compiled and cooked fresh stable Win64 Shipping. Both UBT builds and AutomationTool exited 0. |
| Stable Release, performance and live soak | PASS | All 13 stable groups passed. Fixed-1080p P99 was 9.6696 ms with a warning under the unchanged 10.8663 ms limit. 1833.764 wall-clock seconds, 1803.025 simulated seconds. 1834.768 wall-clock seconds, 1802.550 simulated seconds, 929 pair collisions. 1805.925 wall-clock seconds, 1805.667 simulated seconds, 91 playlist transitions. |
| RC.2 extended evidence adoption | PASS | Recorded exact accepted and stable fingerprints, changed and unchanged runtime inputs, and the three reviewed RC.2 scenarios. Stable runs retain the new Release and affected identity checks. |
| Portable and installed application checks | PASS | Verified the exact stable portable payload at native 1080p and 4K, including loopback audio, and both installed runtime scopes where display resources allowed. Measured the installed application at native 1080p. The largest guest desktop was 3840 by 2000, below native 4K. |
| Installer scopes, upgrade, downgrade and retention | PASS | Verified both scopes, beta.2 and RC.2 upgrades, downgrade rejection, user data, all manifested files, stable metadata and uninstallation. Setup license page PASS. |
| Clean-machine audio listening | BLOCKED | Owner-deferred. Clean guest lacks an audio endpoint. |
| No-endpoint operation and shutdown | PASS | Clean guest operation without an audio endpoint and ordinary application shutdown were tested separately from audio listening and guest OS shutdown. |
| Guest operating-system shutdown | BLOCKED | Existing isolated guest probe timed out before verified process exit. |
| Exact benchmark atomic publication interruption | NOT TESTED | Prior interruption and recovery checks passed separately. |
| Signatures | UNSIGNED | The release owner authorized unsigned Windows packages. |
| Screensaver installation and operation documentation | PASS | Verified application controls and timeout limits in source. Documented the existing mode and deferred native launch, preview, installer and cleanup work. |
| Public source privacy, licensing and package verification | PENDING | Verify final artifacts, legal notices and both checksum manifests. |
| Eight stable artifacts and sizes and hashes | PENDING | Verify temporary promotion, fresh extraction and artifact inventory. |
| Historical preservation | PASS | Stable Release preservation, accepted RC.2 dual hash, prior archive checks and 440 fixture matches. Read-only GitHub checks matched the prior public main, 19 releases, 19 tags and 79 assets. |
| RC.1, RC.2 and stable publication preparation | PENDING | Prepare local source revisions, annotated tags, notes and commands. |
| Maintenance policy and v1.2.0 roadmap | PASS | Recorded the qualified resource investigation, compatibility backlog, maintenance branch conventions and approved future ranges and features. |
| Final stable review and publication | PENDING | Local release preparation only. |


Stable PIE covered all six factory scenes and Unreal automation passed preset management, complete-library transfer and persistence. The installed repeat was blocked by the disposable guest's PowerShell policy.

| Additional installed scope | Status | Evidence |
| --- | --- | --- |
| Native installed 4K | NOT TESTED | The maximized guest's usable desktop was 3840 by 2000. The actual portable application passed native 4K. |
| Installed six-demo and complete-library UI repeat | BLOCKED | The guest policy blocked its OCR script before any demo selection. Stable PIE and Unreal automation passed the corresponding production paths. |

The stable portable runtime exported native PNG plus JSON metadata and a complete benchmark JSON. Both production exports reported application version 1.1.0.
