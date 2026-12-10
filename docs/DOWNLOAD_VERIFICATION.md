# Verify Amiga Boing downloads

Download the artifacts and both checksum files from the same [GitHub release](https://github.com/Edawen/Amiga-Boing-Demo/releases). The SHA-256 and SHA-512 lists cover the same explicitly attached distribution files. GitHub's automatic source archives and the checksum files themselves are outside that list.

## Windows PowerShell

```powershell
Get-FileHash "filename.zip" -Algorithm SHA256
Get-FileHash "filename.zip" -Algorithm SHA512
```

Replace `filename.zip` with the downloaded filename. Compare the output of each command with the matching row in `SHA256SUMS.txt` or `SHA512SUMS.txt`. Hexadecimal letter case does not affect the comparison.

## Linux

From the download directory, with all listed artifacts present, run:

```sh
sha256sum -c SHA256SUMS.txt
sha512sum -c SHA512SUMS.txt
```

Matching hashes verify artifact integrity against the reference files. A checksum alone cannot authenticate the publisher or serve as a digital signature. Obtain the manifests through the project's official release page. The current Windows executables and installers are unsigned.
