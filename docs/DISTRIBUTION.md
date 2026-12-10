# Distribution

`Amiga-Boing-v1.0.0.zip` is a source project. It includes project source, authored assets, original audio, documentation, test scripts and current qualification evidence. `Amiga-Boing-v1.0.0-Win64.zip` is the cooked Windows Shipping payload and user documentation. Each manifest covers all other members by relative path, size and SHA-256. An external receipt records the final ZIP identity.

The development report binds the exact tested workspace, including test source. The source staging inventory binds the scrubbed distributable project separately and records the original and staged digests of each approved change. The extracted archive reconstructs the qualification fingerprint from this inventory. The binary ZIP manifest identifies different bytes and is verified independently of the source fingerprint. See the [release gate](RELEASE_ACCEPTANCE_GATE.md).

Keep the accepted and superseded candidate ZIPs outside staging. Keep symbols and unshipped raw evidence in the development evidence directory. Distribute the Win64 ZIP as a single product. See [third-party notices](THIRD_PARTY_NOTICES.md) and [security](SECURITY.md).
