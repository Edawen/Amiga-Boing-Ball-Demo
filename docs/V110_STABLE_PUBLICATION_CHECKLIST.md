# Publish Amiga Boing v1.1.0 releases

Local preparation only. The release owner must authorize public publication after stable review. The repository is [Amiga-Boing-Ball-Demo](https://github.com/Edawen/Amiga-Boing-Ball-Demo).

| Tag | Release title | GitHub type | Evidence basis |
| --- | --- | --- | --- |
| `v1.1.0-rc.1` | Amiga Boing v1.1.0 RC 1 | Prerelease | Developer Release and Windows qualification. Independent archive review was not performed. |
| `v1.1.0-rc.2` | Amiga Boing v1.1.0 RC 2 | Prerelease | Developer Windows qualification and separate independent technical archive acceptance. |
| `v1.1.0` | Amiga Boing v1.1.0 | Stable | Final stable acceptance and packaging receipts. |

Use the four verified public distribution files in each version's release directory and the two matching checksum manifests. The internal source and qualification archive, receipts and transfer parts remain local.

Review the [RC.1 notes](V110_RC1_RELEASE_NOTES.md), [RC.2 notes](V110_RC2_RELEASE_NOTES.md) and [stable notes](V110_STABLE_RELEASE_NOTES.md) separately.

## Preparation

1. Verify all six staged assets for each release. Confirm both manifests cover the four intended names and recompute both digests. Confirm the sanitized Source ZIP contains the approved terms and excludes internal evidence. Record each asset's SHA-512 after final review.
2. Verify the public SHA-256 Git object format, clean local publication branch, current remote main, and existing history. Inventory the 19 releases, 19 annotated version tags and 79 existing assets for comparison after publication.
3. Start from the existing public main. Apply the sanitized source and documentation snapshot for RC.1, then RC.2, then stable as three successive source revisions. Review the full diff and runtime source identity at each step. Use each package's associated public-source tree. For the stable revision, prominently identify the stable release and update all download links. Verify licensing, screenshots and release limits. Follow the applicable release audit before submission.
4. Create each annotated tag on its associated source revision. Confirm the tag targets, commit ancestry, object format, staged Git content, and the intended version before upload.

## After written publication approval

- Push main as a fast-forward and push only the three reviewed annotated tags explicitly.
- From the matching version directory, run `gh release create <tag> --verify-tag --title <title> --notes-file <notes> --draft <six assets>`. Add `--prerelease` for RC.1 and RC.2. Confirm draft settings, note text and attached assets before using `gh release edit <tag> --draft=false`. Preserve unrelated release metadata and assets.
- Download the new assets over their unauthenticated public HTTPS URLs. Verify the four distributions against both published manifests, compare manifest bytes to the verified local copies, and verify all download links. Check release visibility and prerelease flags.
- Reconcile the earlier inventory and record results in the [publication record](PUBLICATION_RECORD.md). The expected totals after all three releases are 22 releases, 22 annotated version tags and 97 public assets. Apply the [GitHub maintenance policy](GITHUB_MAINTENANCE.md) for preservation and independent verification.
