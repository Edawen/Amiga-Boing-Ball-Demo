# Resume Amiga Boing development

## v1.1.0 stable verification

Start with the [stable checklist](docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md) and current [handoff](HANDOFF.md). The verified baseline is frozen RC.2. The release owner authorized the local stable work, including the compiled identity correction. Preserve RC.1, RC.2 and their evidence. If interrupted, inspect the current build status, running processes and the qualification report before rerunning any step. The [stable release plan](docs/V110_STABLE_RELEASE_PLAN.md) records the qualification and promotion sequence. Keep publication and future development outside this authorization.

## Historical RC.2 staging checkpoint

All eight RC.2 artifacts are verified locally and pending independent acceptance. The packaging receipt is releases/Amiga-Boing-v1.1.0-rc.2-packaging-verification.json. The full path, byte size, SHA-256 and SHA-512 for each artifact are in Saved/RC2/final/artifact-inventory.json. Stable promotion requires independent RC.2 acceptance and release-owner authorization.

## Recorded RC.2 corrective pass

<!-- RC.2 qualified checkpoint -->
All 13 Release groups passed, including three live 30-minute sessions. 9.8386 ms fixed-1080p P99 against 10.8663 ms. PASS with a warning. The missing historical checklist was restored byte-for-byte in the isolated Editor copy. The separate failed report, resumption ledger and retained valid preflight evidence remain preserved. The extended trials completed. The final distribution receipt and acceptance checklist govern the handoff to independent RC.2 review.
<!-- End RC.2 qualified checkpoint -->

The four-hour screensaver ran to completion on the reserved Windows desktop. See Saved/RC2/extended-reserved/status.json. Earlier attempts and their input-session diagnostics remain in Saved/RC2/blocked-review, Saved/RC2/extended-isolated and Saved/RC2/extended-final.

The isolated final Release report passed all 13 groups with the unchanged gates. All three extended runs passed independently. See the RC.2 checklist for individual results.

The earlier Release run at Saved/Qualification/v110-rc2-release-resumed recorded 0.006665 seconds of dropped simulation time in its first default attempt. The final qualified report is in Saved/Qualification/v110-rc2-release-isolated.

The first corrected Release evidence is in Saved/Qualification/v110-rc2-release-final. The workspace and isolated Editor source fingerprints match. The restored historical checklist was missing only from the isolated copy. Inspect Saved/RC2/release-final-console.log, Saved/RC2/release-resume.log and Saved/RC2/release-resume-errors.log before resuming. Saved/RC2/resume-release.ps1 checks the existing Release report, retains successful evidence and runs the remaining test groups and three sequential extended sessions under their established gates. Check for an existing runner before starting another.

The current corrected distribution inputs are in Saved/RC2/current-rc2. Earlier guest and keyboard failures are retained. The latest clean guest launched and exited successfully without an audio endpoint. Keep the workstation available for the active measurements.

Read the current [handoff](HANDOFF.md) and [RC.2 checklist](docs/V110_RC2_ACCEPTANCE_CHECKLIST.md), then inspect the corresponding logs and receipts under Saved/RC2 and Saved/Qualification. Preserve completed and failed evidence and resume only outstanding qualification. Sequence the Release performance and runtime tests with exclusive access to the qualifying workstation. All previous review instructions remain historical checkpoints. Independent RC.2 acceptance and stable promotion each require the appropriate owner decision. Keep all work local.


Public distributions require both `SHA256SUMS.txt` and `SHA512SUMS.txt`. Follow the [public release checksum policy](docs/RELEASE_PACKAGING.md#public-release-checksum-policy) and retain the original SHA-256 internal evidence. RC.1 is paused for independent review. See the [current checklist](docs/V110_RC1_ACCEPTANCE_CHECKLIST.md). Further milestones and publication require separate authorization.

## Local RC.1 checkpoint

The verified local RC.1 artifacts are in releases and are pending independent acceptance. See the [checklist](docs/V110_RC1_ACCEPTANCE_CHECKLIST.md) and Saved/RC1Recovery/final/artifact-inventory.json. The clean-machine audio check remains blocked. Resume only with the approved next scope.

## Public release checkpoint

Edward Teach Computing approved PolyForm Noncommercial License 1.0.0 for original contributions it owns. The current accepted Windows prerelease is [v1.1.0-beta.2](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/tag/v1.1.0-beta.2). The public repository uses SHA-256 Git objects. See the [publication record](docs/PUBLICATION_RECORD.md). Further development requires release-owner authorization.

Copy the following request into a new session after receiving release-owner authorization. Insert the newly authorized scope before proceeding.

> Work in the existing Demo_Amiga_Boing project. Read the global, shared Unreal and project AGENTS instructions, then HANDOFF, TODO, the master design, roadmap and applicable acceptance checklists. The latest accepted baseline is v1.1.0-beta.2. Verify the frozen source SHA-256 `71b7c399a5885f4a97bb48d06b420eff9a3cf8f01f4fb1fa7a9255636f32e6a3` against the archive under releases. Read the local distribution and historical receipts referenced in HANDOFF. Preserve all accepted archives, superseded candidates, evidence and all 440 MCP fixtures.
>
> Current authorized scope: [release owner to provide]. Feature work stopped after beta.2. New development and publication require explicit authorization. Android is deferred to v2.0.0. Keep the simulation, accepted renderer, 512-frame audio callback and unchanged performance gates. Preserve the historical rendering waivers and benchmark failures.
>
> Use Unreal Engine 5.8.4 and its matched Windows toolchain. Run quick and offline checks first. Use the Release profile and applicable Windows and installer checks before proposing acceptance. Full qualification needs the accepted v0.7.0 archive. Keep evidence and promotion distinct from an independent acceptance decision.
>
> The public GitHub repository is Edawen/Amiga-Boing-Demo. Read the maintenance and publication policies, inspect the local repository and remote, and verify authorization before any public operation. Retain authentic history and existing tags. Keep secrets and workstation evidence private. Ask for licensing or publication approval when required. Do not purchase signing, tooling or hosted capacity without authorization.
