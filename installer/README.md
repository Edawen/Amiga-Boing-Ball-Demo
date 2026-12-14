# Amiga Boing Windows installer

Build the installer from the staged Windows Shipping distribution for the exact source version being packaged. Keep `Demo_Amiga_Boing.exe` beside the `Demo_Amiga_Boing` and `Engine` directories, and include the approved distribution documentation. For a historical version, extract its verified Windows ZIP into a fresh staging directory. If only the source ZIP exists, build and qualify that source version first. When the staging includes `RELEASE_MANIFEST.json`, its version must match `-Version`.

Verify the staged payload and check the compiler banner before production use. Inno Setup 6.7.3 was used for the fixture compile. The vendor requests a license purchase for commercial use. [Inno Setup downloads](https://jrsoftware.org/inno-setup/downloads) · [Inno Setup commercial licenses](https://jrsoftware.org/inno-setup/purchase)

## Build

From the project root, supply the staged Win64 payload and an output directory. This form permits the repository script to run in the child PowerShell process when the local execution policy requires it.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\installer\Build-Installer.ps1 `
    -PayloadDir $payload -OutputDir $output -Version '1.1.0-beta.1'
```

The default compiler lookup covers the standard per-user and system Inno Setup 6 locations and PATH. Pass `-ISCC` to select a specific `ISCC.exe`. The output is `Amiga-Boing-v1.1.0-beta.1-Win64-Setup.exe` for this invocation. Builds keep existing installers intact and use a temporary directory beside the output until compilation finishes.

The installer build uses fixed publisher and copyright values for Edward Teach Computing. Supply the optional -IdentityFile argument only when reproducing archived inputs for an older release. Pass `-LicenseFile` with approved plain-text or RTF terms to display a license page. Omitting that argument skips the license page. Approved documentation already in the payload is carried through.

Use `-MinimumVCRuntime` to set the minimum x64 redistributable version for the staged Shipping build. The default is `14.51.36247.0`, the version of the x64 redistributable supplied with the current build host's Visual Studio v145 toolset. Use the redistributable package's file version for other toolsets. The MSVC compiler directory and the redistributable package can have different patch numbers.

## Install and upgrade

| Scope | Default program directory | How to select |
| --- | --- | --- |
| Current user | `%LOCALAPPDATA%\Programs\Edward Teach Computing\Amiga Boing` | Open Setup or pass `/CURRENTUSER` |
| All users | `%ProgramFiles%\Edward Teach Computing\Amiga Boing` | Pass `/ALLUSERS` and approve elevation |

Setup registers Amiga Boing in Installed Apps and creates a Start menu shortcut in the selected scope. The desktop shortcut and post-install launch are unchecked on a fresh installation. Add `/TASKS=desktopicon` to select the desktop shortcut for a new unattended installation. Use `/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG` for an unattended run.

Setup checks the installed x64 Visual C++ v14 redistributable before copying files. If it is missing or too old, install the official Microsoft package and rerun Setup. Interactive setup offers to open the download page. Unattended setup logs the requirement and exits with a nonzero status. [Microsoft’s supported Visual C++ redistributables](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/)

For an in-place upgrade or repair, use the existing installation scope and location. A newer installed version blocks an older installer according to Semantic Versioning, including prerelease precedence. Uninstall before intentionally downgrading or changing scope. Upgrades use the saved payload inventory to remove obsolete program files by their individual paths. If a file cannot be removed, Setup reports the failure, exits with code 20, and skips launch. Close any running copy and rerun the same installer to retry the cleanup.

Use Windows **Installed apps** to uninstall. Windows removes tracked program files and shortcuts. Setup leaves game settings, presets, playlists, benchmarks, screenshots and logs under `%LOCALAPPDATA%\Demo_Amiga_Boing\Saved`, along with exports the user placed elsewhere.

## Optional signing

Use `-SignCommand` with an approved Authenticode certificate, SHA-256 timestamps, and the Inno Setup `$f` placeholder. The compiler signs both Setup and its generated uninstaller. Keep the certificate and its secrets in your approved signing environment. Inno Setup accepts `$q` for quotes inside the command.

```powershell
$signCommand = 'signtool.exe sign /sha1 CERTIFICATE_THUMBPRINT /fd SHA256 /tr SIGNING_SERVICE_TIMESTAMP_URL /td SHA256 $f'
& .\installer\Build-Installer.ps1 -PayloadDir $payload -OutputDir $output `
    -Version '1.1.0-beta.1' -SignCommand $signCommand
```

Verify the signed installer and the installed uninstaller with `signtool.exe verify /pa /v` before release. [Inno Setup SignTool reference](https://jrsoftware.org/inno-setup/documentation/topic_setup_signtool.htm)

Setup installs the application and its ordinary shortcuts. Configure the [application screensaver](../docs/SCREENSAVER_MODE.md) in F1. Windows screensaver registration is a [separate future integration](../docs/SCREENSAVER_WINDOWS_INTEGRATION.md).
