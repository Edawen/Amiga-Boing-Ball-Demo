// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native Slate review dialogs for presets and working configuration changes.
#pragma once

#include "BoingPresetLibrary.h"

class SWidget;

namespace Boing::PresetDialogs
{
    /** Acknowledgment choices shared by replacement and application-close paths. */
    enum class EDraftChoice { Apply, Discard, Cancel };

    /** Ask what to do with drafts and named changes before the requested operation. */
    EDraftChoice ReviewDraft(const TSharedRef<SWidget>& Parent, bool bDraft, bool bNamed, bool bExit);

    /** Ask the user to confirm a specific operation with visible consequences. */
    bool Confirm(const TSharedRef<SWidget>& Parent, const FString& Title, const FString& Explanation);

    /** Select explicit component references and save a linked record or working snapshot. */
    FString Compose(const TSharedRef<SWidget>& Parent, FBoingPresetLibrary& Library,
        const FString& ExistingId, const FString& InitialName);

    /** Preview the requested document and commit exactly the selected import decisions. */
    bool Import(const TSharedRef<SWidget>& Parent, FBoingPresetLibrary& Library, const FString& Path, bool bLibrary);
}
