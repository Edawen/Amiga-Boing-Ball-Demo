# Installation

For Windows x64 gameplay, extract the entire `Amiga-Boing-v1.0.0-Win64.zip` to a local folder and launch `Demo_Amiga_Boing.exe`. Keep the staged `Engine` and `Demo_Amiga_Boing` folders next to the launcher. The Win64 target uses DirectX 12 and Shader Model 6 with the authored Ultra settings. Use a current graphics driver and select the desired Windows sound output before launch.

Install the official Microsoft x64 Visual C++ v14 Redistributable when it is absent or older than the toolchain used to build the game. The one-time prerequisite installer can require administrator access. Gameplay runs under the normal user account. [Microsoft x64 prerequisites](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/)

The binary distribution uses cooked content and requires no editor or Python. Follow the [quick start](QUICK_START.md) for gameplay. The separate source distribution contains `docs/BUILD_FROM_SOURCE.md` for the editor and compiler workflow.
