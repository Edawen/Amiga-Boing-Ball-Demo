// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native Slate editor for reusable camera profiles and complete demonstration selection.
#pragma once

#include "BoingPresetLibrary.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SVerticalBox;
class UBoingWorldSubsystem;

DECLARE_DELEGATE_OneParam(FOnBoingCameraEditorLoadPreset, const FString&);

/** Stages the camera separately while routing preset loads through the parent panel. */
class SBoingCameraEditor final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBoingCameraEditor) {}
        SLATE_ARGUMENT(UBoingWorldSubsystem*, Owner)
        SLATE_EVENT(FOnBoingCameraEditorLoadPreset, OnLoadPreset)
        SLATE_EVENT(FSimpleDelegate, OnManageDemonstrations)
        SLATE_ATTRIBUTE(FText, ActiveDemonstrationName)
    SLATE_END_ARGS()

    /** Create the camera and demonstration sections for the panel's existing scroll box. */
    void Construct(const FArguments& Arguments);
    /** Report staged values and unfinished numeric entry. */
    bool HasDraft() const;
    /** Overlay a valid camera draft without changing other fields in the caller's candidate. */
    bool ReadDraft(FBoingPresetValue& Value) const;
    /** Discard local edits so the widgets reflect the applied profile. */
    void ResetDraft();
    /** Keep gameplay shortcuts from intercepting camera text entry. */
    bool IsEditing() const;

private:
    using FChoice = TPair<FString, FText>;

    /** Render the two sections and keep all choices bound to the current world. */
    TSharedRef<SWidget> BuildCamera();
    TSharedRef<SWidget> BuildDemonstration();
    /** Present preset names while storing immutable IDs in the selector. */
    TSharedRef<SWidget> PresetPicker(const TCHAR* Category, FString& Selection);
    /** Build a menu from current choices whenever it opens. */
    TSharedRef<SWidget> Choice(TFunction<FText()> Caption, TFunction<TArray<FChoice>()> Options,
        TFunction<void(const FString&)> Select, TAttribute<bool> Enabled = true);
    /** Arrange fixed choices associated with a camera mode or projection. */
    TSharedRef<SWidget> ModePicker();
    TSharedRef<SWidget> ProjectionPicker();
    /** Offer applied ball instances without converting their IDs to display indices. */
    TSharedRef<SWidget> FollowPicker();
    TArray<FChoice> FollowOptions() const;
    /** Preserve exact text while a number is being edited and check its profile range. */
    void Number(SVerticalBox& Box, const TCHAR* Label, double Min, double Max,
        TFunction<double()> Read, TFunction<void(FBoingCameraProfile&, double)> Write);
    /** Render a complete position, angle or offset vector using the same numeric validation. */
    void Vector(SVerticalBox& Box, const TCHAR* const (&Labels)[3], double Limit,
        FVector FBoingCameraProfile::* Member);
    /** Bind a persisted profile flag, such as the 4:3 presentation crop. */
    void Check(SVerticalBox& Box, const TCHAR* Label, bool FBoingCameraProfile::* Member,
        TAttribute<bool> Enabled = true);

    /** Read the latest applied profile whenever there is no local draft. */
    const FBoingCameraProfile& Camera() const;
    /** Start an edit from the live profile on the first local change. */
    FBoingCameraProfile& Edit();
    /** Select a mode and maintain its required inspection opt-in. */
    void SetMode(EBoingCameraMode Mode);
    /** Stage a protected camera profile without modifying the applied world. */
    void StageFactoryCamera(const FString& Id);
    /** Stage the current mouse-operated view for explicit application and preset saving. */
    void StageLiveCamera();
    /** Apply just the staged camera through the world's validated transaction. */
    void Apply();
    /** Describe the chosen framing policy and selected demonstration composition. */
    FText FramingCaption() const;
    FText CompositionCaption() const;
    /** Check whether the selected stable ID still resolves in the intended category. */
    bool FindPreset(const TCHAR* Category, const FString& Id, FBoingPresetRecord& Record) const;

    UBoingWorldSubsystem* Owner = nullptr;
    FOnBoingCameraEditorLoadPreset OnLoadPreset;
    FSimpleDelegate OnManageDemonstrations;
    TAttribute<FText> ActiveDemonstrationName;
    FBoingCameraProfile DraftBaseline;
    TOptional<FBoingCameraProfile> Draft;
    TMap<FString, FString> TypedNumbers;
    TSet<FString> InvalidNumbers;
    TArray<TSharedPtr<SEditableTextBox>> NumberFields;
    FString CameraSelection;
    FString DemonstrationSelection;
    FText Feedback;
};
