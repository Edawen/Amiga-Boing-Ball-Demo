# Windows screensaver integration

Stable v1.1.0 provides [screensaver mode inside the application](SCREENSAVER_MODE.md). Native Windows `.scr` integration remains deferred. Windows owns workstation locking and authentication.

| Windows invocation | Required host behavior | v1.1.0 disposition |
| --- | --- | --- |
| `/s` | Run a full screensaver session, cover the chosen displays and end the owned session on dismissal. | The application can enter screensaver mode in its existing window. OS invocation, multiple-display coordination and process cleanup under the Windows host are unqualified. |
| `/c` | Show configuration from the Windows Screen Saver Settings dialog and return focus correctly. | The F1 Screensaver section configures the application. A Windows settings host is deferred. |
| `/p <HWND>` | Render into the preview host identified by the supplied window handle and clean up when that host closes. | An independent game window cannot satisfy this hosting contract. Embedded preview is deferred. |

The Windows invocation and configuration contracts are documented in Microsoft's [screensaver sample](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ms686421(v=vs.85)) and [Win32 screen saver library](https://learn.microsoft.com/en-us/windows/win32/api/scrnsave/).

The installed Unreal Engine 5.8.4 source creates the ordinary standalone game window in `UGameEngine::CreateGameWindow` in `Engine/Source/Runtime/Engine/Private/GameEngine.cpp` and registers it with Slate. `FWindowsWindow::Initialize` in `Engine/Source/Runtime/ApplicationCore/Private/Windows/WindowsWindow.cpp` uses a supplied native window only through the engine's embedded path. `Engine/Source/Runtime/UELibrary/Public/UELibraryAPI.h` exposes initialization with a host HWND, ticking, native message processing and shutdown. The current project builds an ordinary game executable. A preview using the embedded path needs a separate engine-library target, a Windows host and validation of DPI, resize, input, focus and teardown. Renaming the game executable to `.scr` leaves those requirements unresolved.

Any future native integration needs verification from Windows Screen Saver Settings under a standard user account. Test preview cancellation, full-session dismissal, process cleanup, monitor removal and the interaction with Windows lock policy before offering a launcher. Windows maintains the screensaver registration and can override it through policy. [Windows screensaver registration](https://learn.microsoft.com/en-us/windows/win32/devnotes/scrnsave-exe).


## Proposed native launcher

A small project-owned `AmigaBoing.scr` could dispatch `/s` to a dedicated, isolated Shipping screensaver session and `/c` to configuration under the interactive user's account. Use an explicit packaged executable path and own only the launched game and its children. Dismissal should request the same clean exit path used for display restoration, with bounded cleanup of the owned process tree if the child stops responding. Verify the running Windows session separately from any ordinary Amiga Boing instance. Multi-monitor coverage, mixed DPI, device changes, focus, activation and standard-user permissions require native integration tests.

For `/p`, investigate a bounded project-owned preview drawn into the valid supplied host window. A live Unreal preview would need the separate embedded engine path described above. Test that closing or replacing the preview host releases all owned resources. The launcher is deferred until its full invocation and cleanup behavior can be qualified.

## Proposed Setup integration

After qualification, the installer could offer three separate choices.

- Install the available screensaver component in the confirmed scope. Setup may select this task by default.
- Select Amiga Boing as the current Windows screensaver. Leave this unchecked and perform it only for the initiating interactive user.
- Open Windows Screen Saver Settings after installation in the initiating user's session.

Installation and uninstallation must preserve the user's timeout and security settings. Never write the elevated operator's profile on behalf of another user. Validate discovery for both per-user and all-users installation before offering each scope. On uninstall, remove the installed component and clean up only a registration that still points to that installed copy. Preserve a newer user choice and managed policy settings. Test both scopes and rollback with an existing different selection, a policy-managed selection, and a separate administrator account. See [Windows screensaver registration](https://learn.microsoft.com/en-us/windows/win32/devnotes/scrnsave-exe).
