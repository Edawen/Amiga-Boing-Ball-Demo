# Amiga Boing v1.1.x maintenance policy

## Scope

The v1.1.x maintenance series covers defect correction, security corrections, operating system compatibility, installer corrections, dependency maintenance, documentation corrections, data integrity, preset compatibility, and qualified performance and resource defect corrections. Track planned features in the [development roadmap](V110_DEVELOPMENT_ROADMAP.md). Development beyond the maintenance scope requires separate authorization.

## Reproduce and verify

1. Record the exact version and distribution checksum, Windows build, display settings, device availability, reproduction steps and expected outcome. Collect logs and captures with private user information removed.
2. Start from a verified source archive and reproduce with isolated preset and configuration data. Preserve the original diagnostic evidence and record whether the reproduction used a process kill or an operating-system event.
3. Build with the qualified Unreal Engine and toolchain listed in the handoff. Run targeted tests first, then run applicable automated suites, strict editor and Release qualification. Use the established performance, stability and audio gates. Revalidate the relevant installer modes, compatibility and user-data retention.
4. Package in a fresh temporary staging area, verify before promotion and inspect a fresh extraction and installation. Place the verified candidate and receipt in releases/ and place matched SHA-256 and SHA-512 manifests in the version-specific release directory. See [release packaging](RELEASE_PACKAGING.md).
5. Request independent acceptance and release-owner publication authorization. Verify every public download afterward against both manifests and confirm prior release inventory preservation. See [GitHub maintenance](GITHUB_MAINTENANCE.md).

## Deferred verification

Clean-machine audio remains BLOCKED from RC.1 because the clean Windows guest exposed no endpoint. The owner accepted deferral to maintenance if no audio defect is discovered. Run the listening and audio-log check once a suitable clean Windows host or guest exposes an endpoint, and link the evidence in the active qualification record. Keep no-endpoint startup and shutdown evidence separate. The Windows Sandbox OS shutdown probe did not establish a clean process exit after the guest request. The exact benchmark atomic-write interruption is unobserved. Keep those results separate from the successful forced-process and output recovery tests. Track remaining environment-limited qualification in the [current acceptance checklist](V110_RC2_ACCEPTANCE_CHECKLIST.md).

Maintain the approved PolyForm Noncommercial License 1.0.0, separate Unreal and third-party terms, and approved installer end-user terms. Record signature status and support limitations for each distributed build.


## Maintenance branches and tags

Start a maintenance branch from the accepted stable tag or its most recent maintenance release. Use a purpose-specific branch such as `maintenance/v1.1.x`. Use annotated SemVer tags such as `v1.1.1` for released fixes and preserve the SHA-256 Git object format. Follow the separate review and publication requirements for every release.

## Resource investigation

The RC.2 settled-window median private commit rose 65.7 MiB in default gameplay over two hours, 111.3 MiB in customized gameplay over two hours, and 281.7 MiB in the four-hour screensaver. The screensaver also gained about 7.4 MiB of dedicated GPU memory. Each case passed the established resource gate. The allocation sources remain unknown. Reproduce each workload on a matched configuration, capture allocation stacks and repeated per-scene deltas, and extend observation beyond the original duration to distinguish retained caches or allocator behavior from an unbounded increase. Preserve the existing qualification limits pending measured evidence. [RC.2 test results](TEST_RESULTS.md)
