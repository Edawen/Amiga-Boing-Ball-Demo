# Release acceptance gate

## Requalifying after a packaging-only change

The development fingerprint covers the packager. After changing it, generate a new Release report. Preserve and verify the original report and compare the fingerprinted inputs and compiled runtime before reusing any existing soak. The documented `--soak-evidence` option revalidates the original demonstration's launch, telemetry and resource records. It runs the customized soak again for alpha.5. Paired adoption through `--adopt-soaks-from` also requires the original report to inventory its measured source identity, Unreal executable and compiled module. An alpha.5 corrective run without that record uses the single-soak option and a fresh customized run.

## v1.1.0-alpha.1 source candidate

Run the complete Release profile for the exact alpha.1 revision. Review the existing matched fixed views and separately exercise the F1 interface at native 1080p and 4K with manual scales 0.75, 1 and 1.5. The interface review records its project fingerprint, observations and the SHA-256 of the native layout, rendering and working-configuration captures. The [alpha.1 checklist](V110_ALPHA1_ACCEPTANCE_CHECKLIST.md) records the milestone's scope and evidence.

```powershell
python tools/package_v020.py --version 1.1.0-alpha.1 --qualification $report --visual-review $appearance --alpha1-evidence $interfaceReview --verify-only --review-copy $sourceZip
python tools/package_v020.py --version 1.1.0-alpha.1 --qualification $report --visual-review $appearance --alpha1-evidence $interfaceReview
```

The source candidate retains the sanitized staging fingerprint, existing qualification evidence and alpha.1 interface captures. The packager verifies a temporary ZIP and its fresh extraction before publishing the new filename. Independent review follows promotion.

The corrected alpha.1 evidence also binds native captures for complete library export and import, conflict choices, linked creation and editing, and the unsaved-edit prompt. Its preservation check binds the original alpha.1 candidate under its historical filename as well as the accepted releases and MCP fixtures.

## v1.0.0 production review

For v1.0.0, qualify the development workspace and use the same report and exact-hash appearance review with `--version 1.0.0`. The source packager validates the original fingerprint before applying two planned transformations. It removes development-only engine settings and disables development plugins in the portable descriptor. The staging inventory in `docs/evidence/staging-transformations.json` carries both fingerprints and the before and after digests for the two changed files. It carries only paths and digests for excluded local `DefaultEngine.ini` backup files. Extraction recomputes the distribution fingerprint and reconstructs the development fingerprint. The source ZIP manifest covers the inventory itself and all release evidence.

Both source fingerprints use canonical POSIX member names ordered by Windows path ordering, including when an independent reviewer extracts the source on Linux. UAT cooks the sanitized project for Win64. The separate binary manifest binds the Windows executable, cooked containers and other runtime files. Run qualification against a fresh extraction of that ZIP and retain the evidence outside the end-user payload. Record public distribution approval separately from technical qualification. See [distribution](DISTRIBUTION.md) and [security](SECURITY.md).

```powershell
python tools/package_v020.py --version 1.0.0 --qualification $report --visual-review $appearance --standalone-evidence $standaloneEvidence --verify-only --review-copy $sourceZip
python tools/package_boing_win64.py $shippingArchiveDirectory $binaryZip --engine "$engine/Engine"
python tools/qualify_boing_win64.py $extractedBinary $desktopEvidence --controls --audio
python tools/promote_boing_v090.py $sourceZip $binaryZip $distributionReview --version 1.0.0 --verify-only
```

The desktop probe needs an unlocked Windows desktop with Pillow, NumPy and, for audio, WASAPI loopback support and FFmpeg. Use separate report directories for 1080p, `--resolution 2160p`, and extended gameplay with `--seconds`. Complete the filesystem portability, provenance, controls and display observations that require manual review. Each promotion review names the version, qualification `project_fingerprint`, source and binary ZIP hashes, and a `results` object keyed by the checks in `tools/promote_boing_v090.py`. Each result records its status, observations and evidence paths with SHA-256. Use the same exact ZIPs for promotion by rerunning the final command without `--verify-only` after every distribution gate has passed.

For v1.0.0 the review scope is `internal-production-review`. The freeze verifies each tested Shipping runtime file against the binary manifest and the exact executable hash in all three standalone reports. The resulting ZIPs are candidates for independent review. After verification, record the actual filenames, lengths, manifest checks, ZIP SHA-256 values and any checklist updates made after staging in a separate publication receipt. Keep the receipt outside the ZIPs to avoid changing the hashes it identifies. Record clean-machine compatibility and public release authorization separately from the development profile and this archive freeze.

## v0.8.0 qualification procedure

Run the complete Release profile on the candidate. The packager checks the exact current project version and fingerprint, the mandatory result set, all original evidence hashes, the six strict Unreal checks, the current continuous soak and the two historical rendering waiver records. Failed, blocked, untested or unauthorized current outcomes prevent promotion.

A reviewer inspects the two native captures and amplified differences. Write a separate UTF-8 JSON review with `run_id`, `status` set to `PASS`, the actual `reviewer`, qualitative `observations`, and an `images` object mapping `visual/1080p.png` and `visual/2160p.png` to the exact hashes from the Release report. This review approves the appearance recorded in the run for packaging. Independent release acceptance remains a separate decision.

```powershell
python tools/package_v020.py --version 0.8.0 --qualification $report --visual-review $review --verify-only
python tools/package_v020.py --version 0.8.0 --qualification $report --visual-review $review
```

The existing packager stages an isolated copy, validates organizational identity and exclusions, and verifies ZIP CRC, manifest coverage, sizes, SHA-256 checksums and a fresh extraction before promotion. This also protects the seven accepted release archives from replacement. The external evidence inventory identifies unshipped generated binaries, preference backups, duplicate raw video and the historical waiver archive by checksums.

## v1.1.0-alpha.6 source candidate

Use the current Release report after the native visual, educational performance, audible profile, and two 30-minute live soak checks. The default and customized cases are separate measurements. The packager validates their resources, complete visual and audible evidence, the current development fingerprint, and the packaged source transformation and file digests.

The cooked review supplies a Win64 Development build transcript, a runtime digest and observed native gameplay at 1920 x 1080 and 3840 x 2160. It also supplies independently hashed native images of Physics Laboratory and the expanded Audio and Visualization controls. Use the working export from the Release run as the portable Christmas example, with its resolved Bells configuration.

```powershell
python tools/package_v020.py --version 1.1.0-alpha.6 --qualification $report --visual-review $appearance --alpha6-evidence $cookedReview --verify-only
python tools/package_v020.py --version 1.1.0-alpha.6 --qualification $report --visual-review $appearance --alpha6-evidence $cookedReview
```

Keep the post-staging verification in a separate receipt. The receipt reconciles archive verification with the checklist state frozen inside the ZIP. Independent acceptance follows a verified candidate.

## Screensaver release evidence

Beta.1 adds a fresh live screensaver soak to the mandatory Release profile. The gate validates repeated playlist transitions, all six boundary counters, wall and simulated time, bounded scene resource counts, audio-buffer warnings and periodic memory samples against that run's raw evidence. The cooked review separately covers interactive activation, display preview and recovery, input dismissal and portable playlists. [Screensaver verification](SCREENSAVER_ARCHITECTURE.md)
