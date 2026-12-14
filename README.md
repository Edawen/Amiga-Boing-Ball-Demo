# Amiga Boing — A Classic Reimagined

**From a single bouncing ball to an interactive laboratory for computer graphics, physics, and sound.**

Inspired by the legendary Amiga Boing Ball demonstration, this project reimagines a classic computer graphics demonstration using Unreal Engine and native C++. Edward Teach Computing developed the project with assistance from Codex and ChatGPT.

**Stable Windows release** — [Amiga Boing v1.1.0](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/tag/v1.1.0) for Windows x64.

The v1.1.0 stable source is in local release preparation. See the [stable checklist](docs/V110_STABLE_ACCEPTANCE_CHECKLIST.md).

## Run on Windows

Every public release includes [SHA-256 and SHA-512 download verification](docs/DOWNLOAD_VERIFICATION.md).

[Install Windows Setup](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/download/v1.1.0/Amiga-Boing-v1.1.0-Win64-Setup.exe) · [Download portable ZIP](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/download/v1.1.0/Amiga-Boing-v1.1.0-Win64.zip) · [Download documentation](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/download/v1.1.0/Amiga-Boing-v1.1.0-Documentation.zip) · [SHA-256](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/download/v1.1.0/SHA256SUMS.txt) · [SHA-512](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases/download/v1.1.0/SHA512SUMS.txt)

Choose the Win64 Setup installer from [Releases](https://github.com/Edawen/Amiga-Boing-Ball-Demo/releases), or extract the portable Win64 ZIP and open `Demo_Amiga_Boing.exe`. The installer is the usual choice. The portable ZIP is suitable for running from an extracted folder. Windows x64 gameplay uses DirectX 12 and Shader Model 6. See [installation](docs/INSTALLATION.md) and [quick start](docs/QUICK_START.md).

Press **F1** for controls, **Space** to pause, **R** to reset, **F2** for diagnostics, **F4** to mute and **F12** for a native PNG. You can remap these shortcuts.

## Factory demonstrations

| Modern Original | Classic Amiga |
| --- | --- |
| ![Modern Original](docs/gallery/modern-original.png) | ![Classic Amiga](docs/gallery/classic-amiga.png) |
| **Color Spectrum** | **Christmas Ornaments** |
| ![Color Spectrum](docs/gallery/color-spectrum.png) | ![Christmas Ornaments](docs/gallery/christmas-ornaments.png) |
| **Metallic Showcase** | **Physics Laboratory** |
| ![Metallic Showcase](docs/gallery/metallic-showcase.png) | ![Physics Laboratory](docs/gallery/physics-laboratory.png) |

Customize spheres, materials, rooms and lights. Explore collisions with fixed-step deterministic multi-ball physics, camera cutaways or close-up inspection, spatial impact audio and educational overlays. Compose reusable presets into demonstrations, export them as portable JSON, or schedule them as an in-application screensaver playlist. Benchmark your current scene, capture PNGs and apply display changes with confirmation and rollback.

The [screensaver](docs/SCREENSAVER_MODE.md) runs inside Amiga Boing. Windows screensaver registration is a [future integration task](docs/SCREENSAVER_WINDOWS_INTEGRATION.md).

## Learn and contribute

Use the Source ZIP attached to each release or clone with Git LFS to obtain the complete Unreal assets.

Start with the [documentation index](docs/INDEX.md), [user guide](docs/USER_GUIDE.md) and [historical release notes](CHANGELOG.md) and [publication record](docs/PUBLICATION_RECORD.md). The project documents continuous collision detection, procedural materials, camera projection, synthesized audio, native Slate controls and versioned JSON presets. Developers can follow [build from source](docs/BUILD_FROM_SOURCE.md), [automated qualification](docs/AUTOMATED_TESTING.md) and [GitHub maintenance](docs/GITHUB_MAINTENANCE.md). For the accepted baseline and remaining work, see [known issues](docs/KNOWN_ISSUES.md) and [handoff](HANDOFF.md).

Edward Teach Computing  
Copyright © 2026 Edward Teach Computing. All rights reserved. See the [project licensing](docs/LICENSE.md) and [third-party notices](docs/THIRD_PARTY_NOTICES.md).


## License

Source-available under the [PolyForm Noncommercial License 1.0.0](LICENSE) for original contributions owned by Edward Teach Computing. Educational and non-commercial reuse is encouraged. See the [license guide](docs/LICENSE.md), [asset provenance](ASSET_PROVENANCE.md) and [trademark notice](TRADEMARKS.md).
