# Amiga Boing release packaging

From v1.1.0-rc.2, verify fixed project identity in Config/DefaultGame.ini and verify that the legacy identity file is absent from both source staging and Win64 staging. Use the matching historical rules when verifying older archives.


## Local candidate handoff

Keep verified versioned candidates and their packaging verification receipts in the project `releases/` directory. Temporary work and raw evidence live under `Saved/Qualification/`. When a candidate is frozen there, copy the exact verified bytes into `releases/`, independently compare SHA-256 and SHA-512 across both copies, and retain the evidence original. Use the existing versioned filenames and never overwrite an earlier candidate or recorded manifest. Record all local artifacts as pending independent acceptance. Publication requires separate authorization.

Generate the two checksum lists from the exact distribution basenames and verify both algorithms before handoff. If the unversioned checksum filenames in `releases/` are already assigned to an earlier candidate, keep the new set under a version-specific subdirectory of `releases/` and verify it alongside copies of the corresponding distribution files.

## Public release checksum policy

Every future public release requires `SHA256SUMS.txt` and `SHA512SUMS.txt` with identical coverage of all explicitly attached distribution artifacts. Use the final public bytes. This policy leaves SHA-256 in place for Git objects, internal file manifests, qualification evidence, distribution fingerprints, acceptance receipts and archive identifiers.

Generate both manifests as a separate step after staging the final build. Pass the exact artifact basenames, including any installer or documentation archive. For example:

```powershell
python tools/public_release_checksums.py generate public-stage Amiga-Boing-Source.zip Amiga-Boing-Win64.zip
python tools/public_release_checksums.py verify public-stage
```

Independently verify both manifests before publication with Windows `Get-FileHash` or Linux `sha256sum -c` and `sha512sum -c`. Publish the manifests with the artifacts, then download both public manifests and compare their bytes with the local editions. Verify both algorithms for the public artifacts against those manifests. Record artifact coverage, file sizes, both digests and the remote verification results.

For a historical enhancement, retain all existing artifacts, release metadata and version tags. Upload an absent manifest by its exact filename. If one is already attached, compare the public bytes and report any discrepancy. See [download verification](DOWNLOAD_VERIFICATION.md) and the [proposed ETC-wide standard](ETC-Public-Release-Integrity-Standard.md).


The development-suspension assignment produces separate historical source distributions and local Win64 drafts. Use the frozen release inventory and `tools/reconstruct_boing_history.py` for local source snapshots. The script validates each original manifest before staging, records transformations, verifies fresh extraction and creates annotated tags. For installers use the [Inno Setup build instructions](../installer/README.md) after binary archive verification. A reconstructed historical source manifest and the original acceptance evidence cover different artifacts. See [publication decisions](PUBLICATION_DECISIONS.md) before any remote operation.

## v1.1.0-beta.2 local source candidate

Use the passing beta.2 Release report, the normal visual composition review, and a usability `review.json` for the same run ID. The usability review records the reviewer, observations, `PASS` status, and SHA-256 for eight PNGs. Capture `categories`, `benchmarks`, `trajectories`, and `telemetry` at both `1080p` and `2160p`. Name each capture `<view>-<resolution>.png`.

```powershell
python tools/package_v020.py --version 1.1.0-beta.2 --qualification $report `
  --visual-review $compositionReview --beta2-evidence $usabilityFolder `
  --verify-only --review-copy $candidatePath
```

Keep the temporary review copy outside `releases` while verification is in progress. After verification, copy the frozen source ZIP and packaging receipt into `releases` and compare both hashes as described above. See the [beta.2 checklist](V110_BETA2_ACCEPTANCE_CHECKLIST.md).

## v1.1.0-beta.1 source candidate

Supply the completed Release profile and the cooked review through `--beta1-evidence`. Release verifies the original and customized gameplay soaks and a fresh screensaver run of at least 1,800 wall-clock and simulated seconds, including repeated transitions, six boundary contacts, resource samples and audio-buffer warning checks. It retains the accepted quality comparisons and unchanged performance thresholds.

The cooked review hashes `cooked-build.txt`, `cooked-runtime.json`, `playlist.json`, `playlist-transitions.mp4` and the `screensaver` and `playlist` PNGs at both `1080p` and `2160p`. Bind the review to the Release project fingerprint. Use `--verify-only` before promotion and preserve earlier candidates.

## v1.1.0-alpha.7 source candidate

Supply the passing Release profile for the exact source fingerprint and the standalone review through `--alpha7-evidence`. The accepted historical ZIPs and technical receipts remain required for full developer qualification. The alpha.7 review hashes the cooked build transcript, integrated JSON and CSV examples, native screenshots, and runtime display confirmation and rollback evidence. The Release run contains the repeated native quality matrix, unchanged historical performance comparison, and live default and customized soaks.

Run `--verify-only` first. Promote the same revision only after temporary ZIP validation and fresh extraction pass. See [the alpha.7 checklist](V110_ALPHA7_ACCEPTANCE_CHECKLIST.md).

For v1.0.0, use the [release gate](RELEASE_ACCEPTANCE_GATE.md) and [distribution instructions](DISTRIBUTION.md) for the source and Win64 ZIPs. The source packager accepts a completed Release profile and a manual review keyed to the captured screenshots. Promotion also verifies the independent standalone review.

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

## v0.7.0 performance evidence

For v0.7.0, use the v0.6.0 audio and control evidence arguments together with `--performance-evidence`. Supply the current build, strict qualification, native and Python transcripts, and current exact-resolution screenshots. The performance directory supplies the fixed benchmark matrices, preset and interface measurements, resource samples, speaker recordings and current audiovisual evidence. The packager requires at least 1,800 elapsed and simulated seconds with all six impacts and zero out-of-bounds samples. It also requires exact state equivalence against accepted v0.6.0.

The raw Insights traces remain outside the ZIP. The included evidence inventory records their paths, byte sizes and SHA-256 checksums. Timing exports and measurements travel with the candidate. Use `--verify-only` first. Promotion of `releases/Amiga-Boing-v0.7.0.zip` requires matching manifest, CRC, extraction, local links and release exclusions. The six accepted releases are preserved.

## v0.6.0 candidate

Use `--version 0.6.0` with current build, native tests, qualification, soak and gameplay screenshots. Pass `--audio-evidence Saved/v060`, together with the accepted controls and renderer evidence directories. The audio evidence includes the native collision and solver equivalence reports, Unreal automation, captured speaker PCM, representative gameplay video, timing comparison and performance samples. The project source includes the authored WAVs and engine SoundWaves. Follow the [audio synthesis and provenance notes](SOUND_SYNTHESIS.md). Verify the temporary ZIP before promotion.

## v0.5.0 candidate

Use `--version 0.5.0` with the current build, qualification, simulation and gameplay evidence used by the animation release workflow. Provide the 1080p panel, 4K panel and 1080p diagnostic overlay using `--controls`, `--controls-4k` and `--diagnostics`. Supply `--controls-evidence Saved/v050` and `--render-evidence Saved/v040`. The earlier renderer evidence documents the accepted default profile and its waivers. Use `--verify-only` before the promotion run.

The preview window screenshots include Slate window trim. The v0.5.0 evidence uses the original viewport pixels with the window trim cropped out. Keep local user preferences in Saved outside the release.

## v0.4.0 final release

Independent acceptance on 2026-12-08 authorized two waivers. Preserve the reviewed candidate ZIP and finalize from its verified payload. Update release documentation, regenerate the manifest, and compare every other member byte-for-byte with the reviewed candidate. Verify the temporary archive before promotion. Record the final archive's exact digest in the external packaging receipt.

## v0.4.0 candidate reproduction

Follow the [v0.4.0 checklist](V040_ACCEPTANCE_CHECKLIST.md) and supply the same animation and regression inputs as v0.3.0. Select `--version 0.4.0 --render-evidence Saved/v040` along with the current strict qualification and distinct final screenshots. The render evidence directory supplies historical baseline comparisons and current evidence in its `corrections` subfolder. The latter contains the matched motion comparison, native stills, capture settings, regional results, Path Tracer convergence images, live CSV timings and soak summary. First verify with `--verify-only`, then rerun without it to promote a verified v0.4.0 archive. Protect all earlier accepted archives.

The archive records the checklist at staging. Record the exact published ZIP size, file count and digest in the workspace checklist and promotion report after verification. The ZIP cannot carry its own final SHA-256 in an archived Markdown file.

## v0.3.0 candidate

Complete the [v0.3.0 acceptance checklist](V030_ACCEPTANCE_CHECKLIST.md) and use the exact evidence from the compiled build. Supply the successful Remote CLI build report and UBT log, standalone C++ and Python regression transcripts, selected `LogBoingSimulation` lines from the live soak and reset, a new strict qualification report, and distinct editor and gameplay PNGs.

```powershell
python tools/package_v020.py --version 0.3.0 --qualification $qualificationJson `
  --build $buildJson --build-log $buildLog --simulation $simulationText `
  --python-tests $pythonTestsText --pie-log $pieLogText `
  --editor $editorPng --gameplay $gameplayPng --gameplay-4k $gameplay4kPng --rotation $rotationPng
```

Use `--verify-only` for a dry run. The final versioned path is `releases/Amiga-Boing-v0.3.0.zip`. Staging preserves the accepted procedure's allowlist, startup configuration sanitization, manifest hashes, ZIP verification and extraction checks. The archived checklist reflects the staging checkpoint. The workspace checklist records the published ZIP metrics after promotion. Verify live visual evidence independently of the packager's format and integrity checks. Preserve the accepted v0.1.0 and v0.2.0 archives.

## v0.2.0 reproduction

Review the [acceptance checklist](V020_ACCEPTANCE_CHECKLIST.md) and capture current evidence with Unreal Remote CLI v1.0.0. Resolve each screenshot path from its explicit capture report and inspect the PNG before packaging. Obtain a passing strict qualification report for the current Boing level. Run the scene and packaging unittest modules before proceeding.

From the project root, pass the exact evidence paths to the packager:

```powershell
python tools/package_v020.py --verify-only --qualification $qualificationJson `
  --editor $editorPng --gameplay $gameplayPng --gameplay-4k $gameplay4kPng --rotation $rotationPng `
  --north $northPng --south $southPng --seam $seamPng `
  --grain-baseline-a $grainBaselineA --grain-baseline-b $grainBaselineB `
  --grain-release-a $grainReleaseA --grain-release-b $grainReleaseB
```

Through v1.1.0-rc.1, the required project files include root-level `etc-identity.json`. Keep the Edward Teach Computing identity values from the accepted release. The staging copy uses `EditorStartupMap=/Game/Boing/Maps/L_Boing.L_Boing` and `GameDefaultMap=None`. The packager removes the Android File Server token and disables the service in staging.

The archive includes project source, configuration, Boing content and its external packages when present, Markdown documentation, qualification JSON and explicitly selected PNGs under `docs/screenshots/`. The PNG names match their command-line flags. Preserve the accepted v0.1.0 archive.

Exclude Unreal Engine and Unreal Remote CLI installations, Epic's `remote_execution.py`, backups, generated files, caches, Git metadata, unrelated Saved files, credentials, MCP test content and previous ZIPs. The separately installed CLI uses the library supplied by matching Unreal Engine under `Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python/remote_execution.py`. The demonstration uses the Engine cube and Engine rendering assets through Unreal Engine 5.8.4.

The packager creates and cleans up a uniquely owned temporary directory under `releases`. It emits POSIX paths under one versioned release root. `RELEASE_MANIFEST.json` records the path, byte size and SHA-256 for every member except itself. The temporary archive must pass CRC, path and member checks before it can be promoted. The accepted v0.2.0 archive is protected from replacement.

Use `--verify-only` for a dry run of the staging, ZIP, manifest and extraction checks. The existing candidate remains in place.

Before promotion, the packager extracts the candidate into a fresh directory and checks required files, configuration, exclusions and local Markdown links. For independent review, repeat the extraction and compare all manifest member sizes and digests. Record archive path, member count, byte size and SHA-256. Record extracted-project opening or compilation only if performed.

## v1.1.0-alpha.5 source candidate

Use the Release profile report for the exact revision. Supply the two matching Modern Original screenshots through the usual visual review and the advanced camera review with the alpha5-evidence option. The latter includes the verified cooked Win64 evidence, native 1080p and 4K camera interface evidence, video, composition and reimport captures, and the preserved initial comparison. The verified run supplies both live stability sessions, native factory pairs and the portable Christmas example.

For alpha.5, the existing fixed-1080p gate applies without changes. Promotion remains blocked while that check fails. Once the required Release and review inputs pass, run the packager with verify-only before promoting the same revision. See the [alpha.5 checklist](V110_ALPHA5_ACCEPTANCE_CHECKLIST.md).

## v1.1.0-beta.1 source candidate

Supply the current passing Release report and the cooked Windows screensaver review through `--beta1-evidence`. The review binds the cooked build transcript, activation and restoration checks, native 1080p and 4K captures, a portable playlist, and a developer-recorded transition video to the qualified project fingerprint. Release retains the original two fresh stability cases and requires a third 30-minute live screensaver session. The package validator checks the summarized measurements against the original log and periodic resource samples.

Run `--verify-only` before promotion. Keep the accepted alpha.7 archive and its separate receipt. The beta.1 packaging receipt reconciles verification performed after staging. [Beta.1 checklist](V110_BETA1_ACCEPTANCE_CHECKLIST.md)
