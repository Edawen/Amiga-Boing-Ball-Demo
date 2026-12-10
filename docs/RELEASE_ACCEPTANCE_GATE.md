# Release acceptance gate

Run the complete Release profile on the candidate. The packager checks the exact current project version and fingerprint, the mandatory result set, all original evidence hashes, the six strict Unreal checks, the current continuous soak and the two historical rendering waiver records. Failed, blocked, untested or unauthorized current outcomes prevent promotion.

A reviewer inspects the two native captures and amplified differences. Write a separate UTF-8 JSON review with `run_id`, `status` set to `PASS`, the actual `reviewer`, qualitative `observations`, and an `images` object mapping `visual/1080p.png` and `visual/2160p.png` to the exact hashes from the Release report. This review approves the appearance recorded in the run for packaging. Independent release acceptance remains a separate decision.

```powershell
python tools/package_v020.py --version 0.8.0 --qualification $report --visual-review $review --verify-only
python tools/package_v020.py --version 0.8.0 --qualification $report --visual-review $review
```

The existing packager stages an isolated copy, validates organizational identity and exclusions, and verifies ZIP CRC, manifest coverage, sizes, SHA-256 checksums and a fresh extraction before promotion. This also protects the seven accepted release archives from replacement. The external evidence inventory identifies unshipped generated binaries, preference backups, duplicate raw video and the historical waiver archive by checksums.
