# Windows screensaver integration

Beta.1 provides [screensaver mode inside the application](SCREENSAVER_MODE.md). Native Windows `.scr` integration is deferred. Windows owns workstation locking and authentication.

| Windows invocation | Required host behavior | Beta.1 disposition |
| --- | --- | --- |
| `/s` | Run a full screensaver session, cover the chosen displays and end the owned session on dismissal. | The application can enter screensaver mode in its existing window. OS invocation, multiple-display coordination and process cleanup under the Windows host are unqualified. |
| `/c` | Show configuration from the Windows Screen Saver Settings dialog and return focus correctly. | The F1 Screensaver section configures the application. A Windows settings host is deferred. |
| `/p <HWND>` | Render into the preview host identified by the supplied window handle and clean up when that host closes. | An independent game window cannot satisfy this hosting contract. Embedded preview is deferred. |

The Windows invocation and configuration contracts are documented in Microsoft's [screensaver sample](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ms686421(v=vs.85)) and [Win32 screen saver library](https://learn.microsoft.com/en-us/windows/win32/api/scrnsave/).

The installed Unreal Engine 5.8.4 source creates the ordinary standalone game window in `UGameEngine::CreateGameWindow` in `Engine/Source/Runtime/Engine/Private/GameEngine.cpp` and registers it with Slate. `FWindowsWindow::Initialize` in `Engine/Source/Runtime/ApplicationCore/Private/Windows/WindowsWindow.cpp` uses a supplied native window only through the engine's embedded path. `Engine/Source/Runtime/UELibrary/Public/UELibraryAPI.h` exposes initialization with a host HWND, ticking, native message processing and shutdown. The current project builds an ordinary game executable. A preview using the embedded path needs a separate engine-library target, a Windows host and validation of DPI, resize, input, focus and teardown. Renaming the game executable to `.scr` leaves those requirements unresolved.

Any future native integration needs verification from Windows Screen Saver Settings under a standard user account. Test preview cancellation, full-session dismissal, process cleanup, monitor removal and the interaction with Windows lock policy before offering a launcher. Windows maintains the screensaver registration and can override it through policy. [Windows screensaver registration](https://learn.microsoft.com/en-us/windows/win32/devnotes/scrnsave-exe).
