# v1.0.0 release plan

After independent v0.9.0 acceptance, resolve any outstanding entries in the [v0.9.0 checklist](V090_ACCEPTANCE_CHECKLIST.md). Production should promote the qualified functionality. Preserve the accepted solver, viewport composition, audio callback and user preferences.

- Confirm the final product license, Unreal product distribution terms, required notices and any release notification with the release owner. Establish whether code signing is required for the chosen channel.
- Prepare a public evidence packet with sanitized workstation paths. Keep the raw qualification transcripts in the versioned internal review evidence so the original provenance remains available.
- Verify the Shipping ZIP on a clean Windows x64 machine with a standard account, the documented redistributable and no Unreal or compiler installation. Exercise the supported graphics modes, high-DPI Windows scaling and audio endpoint changes on representative hardware.
- Run the full Release profile, independent extracted source build, independent Shipping checks, and final ZIP and SHA-256 verification. Record supported OS, graphics and runtime versions from the actual environment.
- Keep v0.4.0 waivers L03 and L04, the v0.7.0 moving 1080p P99 limitation and exploratory audio latency target. None justifies an unrelated change in a packaging release.
- Send the frozen source and Shipping archives, manifests, checksums and verification evidence to the release authority. Promote the reviewed hashes only after explicit acceptance.
