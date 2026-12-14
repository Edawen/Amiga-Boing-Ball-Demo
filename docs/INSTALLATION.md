# Installation

Amiga Boing v1.1.0 targets Windows x64. The Win64 target uses DirectX 12 and Shader Model 6 with the authored Ultra settings. Use a current graphics driver and select the desired Windows sound output before launch. The development-workstation results cover 1080p and 4K. See the [known issues](KNOWN_ISSUES.md) for clean-machine audio and OS shutdown verification limits.

The Setup wizard defaults to a per-user install under `%LOCALAPPDATA%\Programs\Edward Teach Computing\Amiga Boing`. You may choose a different folder or an all-users install under `%ProgramFiles%\Edward Teach Computing\Amiga Boing`. All-users installation needs administrator approval. Setup adds a Start Menu shortcut. The desktop shortcut is optional. See [uninstallation](UNINSTALLATION.md).

For portable use, extract the entire `Amiga-Boing-v1.1.0-Win64.zip` into a local folder and launch `Demo_Amiga_Boing.exe`. Keep the `Engine` and `Demo_Amiga_Boing` folders next to the launcher. See [portable Windows distribution](PORTABLE_WINDOWS.md).

Install the official Microsoft x64 Visual C++ v14 Redistributable when it is absent or older than the toolchain used to build the game. The one-time prerequisite installer can require administrator access. Gameplay runs under the normal user account. [Microsoft x64 prerequisites](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/)

The binary distribution uses cooked content and requires no editor or Python. Follow the [quick start](QUICK_START.md) for gameplay. The separate source distribution contains `docs/BUILD_FROM_SOURCE.md` for the editor and compiler workflow.

Preferences and user-generated content default to `%LOCALAPPDATA%\Demo_Amiga_Boing\Saved`. Installed and portable copies use this same location. Windows may show a SmartScreen warning for an unsigned build. Verify the download against both published checksum manifests before running it. See [download verification](DOWNLOAD_VERIFICATION.md).

Set up the [application screensaver](SCREENSAVER_MODE.md) from F1 after launching Amiga Boing. The installer leaves Windows Screen Saver Settings alone.
