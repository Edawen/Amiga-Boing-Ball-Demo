# Portable Windows distribution

Extract the entire Win64 ZIP into a new directory and launch `Demo_Amiga_Boing.exe`. Keep the cooked content and engine directories in the same folder as the launcher. Check the ZIP against both published checksum manifests before extracting. See [download verification](DOWNLOAD_VERIFICATION.md). If Windows reports a missing Visual C++ runtime, install the [Microsoft x64 Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/).

Portable describes the program files. Preferences and generated files still use the Windows user profile unless you choose a different supported output directory. This lets you replace the extracted program without losing your custom library. See [installation](INSTALLATION.md) and [uninstallation](UNINSTALLATION.md).
