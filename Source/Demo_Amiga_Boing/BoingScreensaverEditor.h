// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Slate editing surface for local screensaver preferences and reusable playlists.
#pragma once

#include "BoingScreensaverTypes.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class SEditableTextBox;
class UBoingWorldSubsystem;

/** Edits value copies. Only explicit Save actions change the library. */
class SBoingScreensaverEditor final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBoingScreensaverEditor) {}
        SLATE_ARGUMENT(UBoingWorldSubsystem*, Owner)
        SLATE_ARGUMENT(TFunction<TSharedRef<SWidget>()>, ParentWindow)
    SLATE_END_ARGS()

    /** Construct one collapsible section's content using the normal Slate sizing. */
    void Construct(const FArguments& Args);
    /** Protect staged preferences and named playlist edits across activation and shutdown. */
    bool HasDraft() const;
    /** Apply validated local preferences and edits to a custom playlist at explicit user request. */
    bool ApplyDraft();
    /** Discard staged changes and reload the effective values without mutating presets. */
    void DiscardDraft();

private:
    /** Read an optional local preference draft or the currently persisted value. */
    const FBoingScreensaverPreferences& Options() const;
    /** Copy the persisted options before the first edit. */
    FBoingScreensaverPreferences& EditOptions();
    /** Return a stable ID label, including recovery for deleted records. */
    FText RecordLabel(const FString& Id) const;
    /** Populate a menu on demand rather than walking the library every frame. */
    TArray<FString> RecordIds(const TCHAR* Category, bool bAllowEmpty) const;
    /** Select a different named playlist after explicit draft review. */
    void LoadPlaylist(const FString& Id);
    /** Restore a selected playlist or the library default after a file operation. */
    void ReadPlaylist(const FString& Id);
    /** Save a new or edited playlist through the library validator. */
    bool SavePlaylist(bool bAsNew);
    /** Rebuild the bounded list of playable entries after an edit. */
    void RefreshRows();
    /** Append one fresh independently editable playlist entry. */
    void AddEntry(const FString& Demonstration, int32 CopyIndex = INDEX_NONE);

    /** Add a single full-width action using the established 34-unit minimum. */
    void Button(SVerticalBox& Box, const TCHAR* Caption, TFunction<void()> Run, const TCHAR* Help = TEXT(""));
    /** Add a deferred option menu with a wrapping current label. */
    void Choice(SVerticalBox& Box, const TCHAR* Caption, TFunction<TArray<FString>()> Items,
        TFunction<FText(const FString&)> Label, TFunction<FText()> Current, TFunction<void(const FString&)> Write);
    /** Add a labelled editable number. Reject malformed inputs before changing the draft. */
    void Number(SVerticalBox& Box, const TCHAR* Caption, TFunction<FText()> Read, TFunction<bool(const FString&)> Write);
    /** Add one high-contrast option toggle with a keyboard-focusable label. */
    void Toggle(SVerticalBox& Box, const TCHAR* Caption, TFunction<bool()> Read, TFunction<void(bool)> Write);
    /** Surface the library's transactional error or success notice. */
    void LibraryFeedback();

    UBoingWorldSubsystem* Owner = nullptr;
    TFunction<TSharedRef<SWidget>()> ParentWindow;
    TOptional<FBoingScreensaverPreferences> DraftOptions;
    FBoingPlaylist Playlist, Baseline;
    FString PlaylistId;
    FString AddDemonstration;
    int32 Selected = INDEX_NONE;
    TSharedPtr<SVerticalBox> Rows;
    TSharedPtr<SEditableTextBox> NameField, PathField;
    FText Feedback;
};
