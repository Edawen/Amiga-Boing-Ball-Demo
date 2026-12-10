# Edward Teach Computing — Public Release Integrity Standard

**Status: proposed ETC-wide standard pending final organizational adoption.** The release owner approved this policy for Amiga Boing. Its application to other projects requires organizational adoption.

1. Publish SHA-256 and SHA-512 manifests with every public software release. Both manifests must cover the same explicitly distributed files. Exclude checksum manifests and automatic hosting-service archives unless the release explicitly distributes them as artifacts.
2. Calculate both digests directly from the final distribution bytes. Record each lowercase hexadecimal digest, two spaces and the exact filename. Sort by filename and use UTF-8 without a BOM, LF line endings and a final newline.
3. Before publication, verify both manifests independently against the final files and confirm matching coverage. After publication, download both public manifests, compare their bytes with the verified editions, and verify the corresponding public artifacts.
4. Preserve historical release artifacts and their checksums. When adding a checksum manifest to a historical release, preserve existing assets, release metadata and version tags.
5. Encourage digital signing where supported. Describe checksum verification as an integrity check and communicate publisher authentication and signing status separately.
