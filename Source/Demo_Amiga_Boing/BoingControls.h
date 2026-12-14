// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Own the Slate overlay and its scoped keyboard registration for one local player.
#pragma once

#include "CoreMinimal.h"

class APlayerController;
class IInputProcessor;
class SBoingPanel;
class SWidget;
class UBoingWorldSubsystem;
class UGameViewportClient;

namespace Boing
{
/** One local action from the close shortcut after Slate menus and modals have first refusal. */
enum class ECloseAction : uint8 { RevertDisplay, CancelBenchmark, ClosePanel, ExitGame, Unhandled };

/** Resolve the highest-priority active mode, or leave ordinary PIE exit to the editor. */
constexpr ECloseAction ResolveCloseAction(bool bDisplayPending, bool bBenchmarkActive, bool bPanelOpen, bool bEditor)
{
    if (bDisplayPending) return ECloseAction::RevertDisplay;
    if (bBenchmarkActive) return ECloseAction::CancelBenchmark;
    if (bPanelOpen) return ECloseAction::ClosePanel;
    return bEditor ? ECloseAction::Unhandled : ECloseAction::ExitGame;
}
}

/** Mounts and removes the native control panel with the local viewport. */
class FBoingControls
{
public:
    /** Attach the initially hidden panel and optional diagnostics. */
    FBoingControls(UBoingWorldSubsystem& Owner, APlayerController& Player);
    /** Release viewport widgets, input registration and mouse capture. */
    ~FBoingControls();

    /** Check all staged edits and active dialogs before scheduling. */
    bool CanStartScreensaver() const;
    /** Preserve physical visibility before temporarily hiding the application controls. */
    void CaptureScreensaverPresentation(bool& bOpen, bool& bCursor) const;
    /** Set control and pointer visibility for entry or restoration. */
    void SetScreensaverPresentation(bool bOpen, bool bCursor);

private:
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<UGameViewportClient> CloseViewport;
    TSharedPtr<SBoingPanel> Panel;
    TSharedPtr<SWidget> Root;
    TSharedPtr<IInputProcessor> Keyboard;
};
