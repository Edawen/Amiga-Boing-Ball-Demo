// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Slate controls for staging and applying runtime room, material and lighting edits.
#pragma once

#include "BoingPresetLibrary.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SVerticalBox;
class UBoingWorldSubsystem;

/** Owns the local scene draft and exposes it to the panel's shared save and load flow. */
class SBoingSceneEditor final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBoingSceneEditor) {}
        SLATE_ARGUMENT(UBoingWorldSubsystem*, Owner)
        SLATE_EVENT(FSimpleDelegate, OnApplied)
    SLATE_END_ARGS()

    /** Construct the categorized controls from the world's applied configuration. */
    void Construct(const FArguments& Arguments);
    /** Report parsed edits, invalid typed values and explicitly staged Ball Set loads. */
    bool HasDraft() const;
    /** Read a valid draft against the currently applied settings. */
    bool ReadDraft(FBoingPresetValue& Out) const;
    /** Overlay this editor's values on a candidate from the other property editors. */
    bool ReadDraft(const FBoingPresetValue& Base, FBoingPresetValue& Out) const;
    /** Clear typed edits and restore the applied preview and controls. */
    void ResetDraft();

private:
    using FChoice = TPair<FString, FText>;

    /** Create one collapsible category and return the box for its fields. */
    TSharedRef<SVerticalBox> Section(const TCHAR* Label);
    /** Format and validate one field while preserving invalid input for correction. */
    TSharedRef<SEditableTextBox> Field(SVerticalBox& Box, const TCHAR* Label, const FString& Initial,
        TFunction<bool(const FString&)> Accept);
    /** Parse an inclusive finite numerical range. */
    void Number(SVerticalBox& Box, const TCHAR* Label, double Initial, double Min, double Max,
        TFunction<void(double)> Accept);
    /** Keep normalized sliders and precise numeric entry bound to the same value. */
    void Proportion(SVerticalBox& Box, const TCHAR* Label, TFunction<float()> Read, TFunction<void(float)> Accept);
    /** Offer common swatches alongside exact user-facing sRGB hex entry. */
    void Color(SVerticalBox& Box, const TCHAR* Label, FLinearColor Initial,
        TFunction<void(FLinearColor)> Accept);
    /** Build a control using the parent panel's 34-unit minimum height. */
    TSharedRef<SWidget> Button(TAttribute<FText> Label, TFunction<void()> Action,
        TAttribute<bool> Enabled = true);
    /** Rebuild a menu on demand so preset and light names remain current. */
    TSharedRef<SWidget> Choice(TFunction<FText()> Current, TFunction<TArray<FChoice>()> Options,
        TFunction<void(const FString&)> Select);
    /** Render one draft flag as a centered checkbox. */
    void Check(SVerticalBox& Box, const TCHAR* Label, TFunction<bool()> Read, TFunction<void(bool)> Set);
    /** List protected and user presets by stable ID. */
    TArray<FChoice> PresetOptions(const TCHAR* Category, const TCHAR* EmptyLabel) const;
    /** Resolve an ID to its current display name. */
    FText PresetName(const FString& Id, const TCHAR* EmptyLabel) const;

    /** Rebuild the field groups while keeping each section's expand state. */
    void PopulateRoom();
    void PopulateMaterials();
    void PopulateLighting();
    void PopulateReflection();
    /** Change surface focus and its dynamic material property widgets. */
    void SelectSurface(int32 Index);
    /** Set a named surface material or preserve its values as a local override. */
    void AssignMaterial(const FString& Id);
    /** Copy a selected surface's reference or override to every visible surface. */
    void ApplyMaterialToAll();
    /** Mark the active override as the working room-material value for preset saving. */
    void EditMaterial(int32 Index, TFunctionRef<void(FBoingRoomMaterial&)> Edit);
    /** Resolve the currently focused light by stable identity. */
    FBoingLight* Light();
    /** Create a fresh light or copy the selected light under a fresh ID. */
    void AddLight(bool bDuplicate);
    /** Remove the selected light and choose the next available record. */
    void RemoveLight();
    /** Preview surface and lighting values against applied geometry. */
    void Preview();
    /** Prepare or commit the validated scene transaction. */
    void Apply();
    /** Clear a stale confirmation when the candidate changes. */
    void Changed();
    /** Check local field syntax before switching away from those fields. */
    bool CanSwitch();

    UBoingWorldSubsystem* Owner = nullptr;
    FSimpleDelegate OnApplied;
    FBoingPresetValue Draft;
    TSet<FString> InvalidFields;
    FString StagedBallSet;
    FText Feedback;
    int32 Surface = 0;
    int32 SelectedLight = 0;
    bool bConfirmReset = false;
    bool bPreviewActive = false;
    TSharedPtr<SVerticalBox> Sections, RoomFields, MaterialFields, LightingFields, ReflectionFields;
};
