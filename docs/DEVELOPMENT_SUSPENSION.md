# Development suspension checkpoint

The project is suspended at technically accepted v1.1.0-beta.1. The scope includes internal Windows delivery and local preparation of historical releases. Beta.2, the release candidate and Android remain unauthorized.

## Windows delivery

- The frozen source is `releases/Amiga-Boing-v1.1.0-beta.1.zip`. Its SHA-256 is `8b2e356b7cc2277e4dc7c086d713e90f8009a270cdc766c745116732fc004e3e`.
- The portable ZIP is `releases/Amiga-Boing-v1.1.0-beta.1-Win64.zip`. It contains 75 files, including the release manifest, and is 336,798,089 bytes. SHA-256 is `f09e8c3984af660dfd4bdf0f705f7e83b9feac75ecc4c6d337a79c5e73abd2d6`.
- Setup is `releases/Amiga-Boing-v1.1.0-beta.1-Win64-Setup.exe`. It is 294,930,844 bytes. SHA-256 is `60580315ba52aa1314718620cb9827ab0452f0b6ea1daf7828671e059487b98b`.
- The verified executable is `Demo_Amiga_Boing.exe` under the beta.1 Win64 folder extracted into `Verified Windows Application` in the local suspension evidence directory.
- UE 5.8.4, MSVC 14.51.36260 and Windows SDK 10.0.28000.0 built and cooked the accepted source in isolation. The Windows 11 Build 26200 workstation used an RTX 4090 with driver 32.0.16.1088. The recent editor, Shipping and cook transcripts are in the local evidence directory.
- Fresh extracted Shipping started and animated at 1080p and 4K. The 4K process exited with code 0 and the network endpoint spot check found no listening TCP or UDP endpoints. The per-user setup log records no administrator privileges. Setup installed all 74 verified payload files, and the installed application started and exited at 1080p. Reinstall, uninstall and test user-data preservation passed.
- Clean Windows and all-users installer qualification remain separate work. Windows Sandbox attempts for v1.0.0 failed to complete the prerequisites and provided no usable clean-machine gameplay result.

## Repositories and evidence

The working project remains separate from the reconstructed repository. The local suspension evidence directory is under the project drive's `BoingVerification/suspension-2026-12-10` folder. Its `pub/Amiga-Boing-Demo` repository has distinct annotated tags for all 18 versions, and its `pub/distribution-drafts` folders contain the local release asset drafts and SHA256SUMS files. The `DEVELOPMENT_SUSPENSION_RECEIPT.json` records their exact locations, hashes, build and runtime results. The original inventory records accepted source, original binary ZIPs, superseded candidates and historical receipts.

The known accepted v0.9.0 internal binary is preserved in addition to the requested Windows distribution series beginning with v1.0.0. The original v1.0.0 accepted Win64 ZIP is eligible for reuse after release owner approval. Later Windows artifacts are isolated, version-specific reconstructions.

The fresh Offline profile passed Python, WAV, native GCC, exact v0.6.0 equivalence and preservation. All 50 Python tests passed. The original comparison matched 72,000 states and 897 collisions, and all 440 MCP fixtures matched the accepted fingerprint. The historical beta.1 Release report remains part of the frozen archive. Its 13 successful checks and the preserved failed-run context describe the accepted application revision. The Windows distribution checks provide separate evidence.

No unfinished beta.2 runtime changes were found in the comparison with the frozen source. The settings and project descriptor differ where the development workspace enables tooling and the distribution disables it. Two configuration backups were retained separately. Runtime source and assets remain unchanged.

## Remaining work

Use the [resume prompt](../RESUME_DEVELOPMENT.md) after receiving a defined development scope. The [roadmap](V110_DEVELOPMENT_ROADMAP.md), [known issues](KNOWN_ISSUES.md), [handoff](../HANDOFF.md) and [TODO](../TODO.md) carry the remaining beta.2 and candidate work. Preserve the v0.4.0 moving-shadow and noise waivers and the v1.1.0 recorded performance evidence and unchanged failure thresholds. Beta.2 includes panel width, dense benchmark labels, trail contrast, telemetry and navigation. Consider further distribution and usability refinements for v1.2.0 only after the accepted Windows release path is complete. Android remains deferred until v2.0.0.

The [publication decision document](PUBLICATION_DECISIONS.md) records source and binary rights, component notices, installer entitlement, signing and embedded build paths. GitHub authentication and repository access have been verified. All local release preparation remains private pending the owner's approval.
