// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Slate implementation for staging camera values and selecting complete demonstrations.
#include "BoingCameraEditor.h"

#include "BoingWorldSubsystem.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Misc/DefaultValueHelper.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
constexpr float ControlHeight = 34.0f;
using FProfile = FBoingCameraProfile;
constexpr const TCHAR* CameraCategory = TEXT("camera");
constexpr const TCHAR* DemonstrationCategory = TEXT("demonstration");
constexpr const TCHAR* ModeNames[] = {TEXT("Original"), TEXT("Wide"), TEXT("Front"), TEXT("Left Side"),
    TEXT("Right Side"), TEXT("Overhead"), TEXT("Orbit"), TEXT("Automatic Fit"), TEXT("Follow Ball"), TEXT("Inspection")};
constexpr const TCHAR* ProjectionNames[] = {TEXT("Perspective"), TEXT("Orthographic")};
constexpr const TCHAR* PositionNames[] = {TEXT("Camera X (cm)"), TEXT("Camera Y (cm)"), TEXT("Camera Z (cm)")};
constexpr const TCHAR* AngleNames[] = {TEXT("Pitch (degrees)"), TEXT("Yaw (degrees)"), TEXT("Roll (degrees)")};
constexpr const TCHAR* TargetNames[] = {TEXT("Target offset X (cm)"), TEXT("Target offset Y (cm)"), TEXT("Target offset Z (cm)")};
constexpr const TCHAR* PanNames[] = {TEXT("Pan X (cm)"), TEXT("Pan Y (cm)"), TEXT("Pan Z (cm)")};

/** Use compact captions and wrapped labels within the panel's fixed width. */
FText Label(const TCHAR* Text)
{
    return FText::FromString(Text);
}

/** Keep repeated instance names distinguishable by their durable identity. */
FText BallCaption(const FBoingBallInstance& Ball)
{
    return FText::Format(Label(TEXT("{0} (#{1})")),
        Ball.Name.IsEmpty() ? Label(TEXT("Ball")) : FText::FromString(Ball.Name),
        FText::FromString(LexToString(Ball.Id)));
}

/** Place actions on the same centered, keyboard-focusable row as the rest of the panel. */
TSharedRef<SWidget> Button(const TCHAR* Caption, TFunction<void()> Action,
    TAttribute<bool> Enabled = true, const TCHAR* Help = TEXT(""))
{
    return SNew(SBox).MinDesiredHeight(ControlHeight)
    [
        SNew(SButton).ContentPadding(FMargin(8, 6)).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .IsEnabled(Enabled).ToolTipText(Label(Help)).OnClicked_Lambda([Action = MoveTemp(Action)] {
            Action();
            return FReply::Handled();
        })
        [SNew(STextBlock).Text(Label(Caption)).AutoWrapText(true)]
    ];
}

/** Place optional detail in a collapsible area within the panel's shared scroll box. */
TSharedRef<SWidget> Section(const TCHAR* Caption, TSharedRef<SWidget> Body)
{
    return SNew(SExpandableArea).AreaTitle(Label(Caption)).InitiallyCollapsed(true)
        .HeaderPadding(FMargin(7, 8)).Padding(FMargin(6, 4)).BodyContent()[Body];
}

/** Enumerate the available values for a fixed mode or projection menu. */
template <SIZE_T Count>
TArray<TPair<FString, FText>> OptionsFor(const TCHAR* const (&Names)[Count])
{
    TArray<TPair<FString, FText>> Options;
    for (int32 Index = 0; Index < static_cast<int32>(Count); ++Index)
        Options.Emplace(FString::FromInt(Index), Label(Names[Index]));
    return Options;
}
}

void SBoingCameraEditor::Construct(const FArguments& Arguments)
{
    Owner = Arguments._Owner;
    OnLoadPreset = Arguments._OnLoadPreset;
    OnManageDemonstrations = Arguments._OnManageDemonstrations;
    ActiveDemonstrationName = Arguments._ActiveDemonstrationName;
    CameraSelection = Owner->GetPresets().DefaultId(CameraCategory);
    DemonstrationSelection = Owner->GetPresets().DefaultId(DemonstrationCategory);
    ResetDraft();
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[BuildCamera()]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[BuildDemonstration()]
    ];
}

bool SBoingCameraEditor::HasDraft() const
{
    return !InvalidNumbers.IsEmpty() || (Draft.IsSet() && Draft.GetValue() != DraftBaseline);
}

bool SBoingCameraEditor::ReadDraft(FBoingPresetValue& Value) const
{
    if (!HasDraft()) return true;
    if (!InvalidNumbers.IsEmpty() || !Camera().IsValid()) return false;
    Value.Camera = Camera();
    Value.bWide = Value.Camera.Mode == EBoingCameraMode::Wide;
    return true;
}

void SBoingCameraEditor::ResetDraft()
{
    DraftBaseline = Owner->GetPresets().Working.Camera;
    Draft.Reset();
    TypedNumbers.Reset();
    InvalidNumbers.Reset();
    Feedback = FText::GetEmpty();
}

bool SBoingCameraEditor::IsEditing() const
{
    for (const auto& Field : NumberFields)
        if (Field->HasKeyboardFocus() || Field->HasFocusedDescendants()) return true;
    return false;
}

TSharedRef<SWidget> SBoingCameraEditor::BuildCamera()
{
    const auto CameraFields = SNew(SVerticalBox);
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)[PresetPicker(CameraCategory, CameraSelection)];
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)[ModePicker()];
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SBox).Visibility_Lambda([this] {
            return Camera().Mode == EBoingCameraMode::FollowBall ? EVisibility::Visible : EVisibility::Collapsed;
        })[FollowPicker()]
    ];
    CameraFields->AddSlot().AutoHeight().Padding(0, 4)
        [SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return FramingCaption(); })];

    const auto Optics = SNew(SVerticalBox);
    Optics->AddSlot().AutoHeight().Padding(0, 2)[ProjectionPicker()];
    Check(*Optics, TEXT("Use 4:3 presentation"), &FBoingCameraProfile::bFourThree);
    Check(*Optics, TEXT("Allow inspection cropping"), &FBoingCameraProfile::bInspection,
        TAttribute<bool>::CreateLambda([this] {
            const auto Mode = Camera().Mode;
            return Mode != EBoingCameraMode::Original && Mode != EBoingCameraMode::Wide
                && Mode != EBoingCameraMode::FollowBall && Mode != EBoingCameraMode::Inspection;
        }));
    Number(*Optics, TEXT("Horizontal field of view (degrees)"), FProfile::MinimumFOV, FProfile::MaximumFOV,
        [this] { return Camera().FOV; }, [](auto& Value, double Number) { Value.FOV = Number; });
    Number(*Optics, TEXT("Orthographic width (cm)"), FProfile::MinimumDistance, FProfile::MaximumDistance,
        [this] { return Camera().OrthoWidth; }, [](auto& Value, double Number) { Value.OrthoWidth = Number; });
    Number(*Optics, TEXT("Orthographic near clip (cm)"), FProfile::MinimumNearClip, FProfile::MaximumNearClip,
        [this] { return Camera().NearClip; }, [](auto& Value, double Number) { Value.NearClip = Number; });
    Number(*Optics, TEXT("Mouse sensitivity"), FProfile::MinimumSensitivity, FProfile::MaximumSensitivity,
        [this] { return Camera().Sensitivity; }, [](auto& Value, double Number) { Value.Sensitivity = Number; });
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)[Section(TEXT("Camera optics"), Optics)];

    const auto Transform = SNew(SVerticalBox);
    Transform->AddSlot().AutoHeight().Padding(0, 3)
    [
        SNew(STextBlock).AutoWrapText(true).Text(Label(TEXT("Inspection uses absolute camera coordinates. "
            "Other advanced modes aim relative to the room or followed ball.")))
    ];
    Vector(*Transform, PositionNames, FProfile::CoordinateLimit, &FBoingCameraProfile::Position);
    Vector(*Transform, AngleNames, 180, &FBoingCameraProfile::Angles);
    Vector(*Transform, TargetNames, FProfile::CoordinateLimit, &FBoingCameraProfile::Target);
    Vector(*Transform, PanNames, FProfile::CoordinateLimit, &FBoingCameraProfile::Pan);
    Number(*Transform, TEXT("Camera distance (cm)"), FProfile::MinimumDistance, FProfile::MaximumDistance,
        [this] { return Camera().Distance; }, [](auto& Value, double Number) { Value.Distance = Number; });
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)[Section(TEXT("Camera position and aim"), Transform)];

    const auto Dirty = TAttribute<bool>::CreateLambda([this] { return HasDraft(); });
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)
    [
        Button(TEXT("Stage live camera"), [this] { StageLiveCamera(); },
            TAttribute<bool>::CreateLambda([this] {
                return !HasDraft() && Owner->GetLiveCamera() != Owner->GetPresets().Working.Camera;
            }), TEXT("Stage mouse changes. Apply camera before saving a preset."))
    ];
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(TEXT("Reset camera"), [this] { StageFactoryCamera(FBoingPresetLibrary::FactoryId(CameraCategory)); },
            true, TEXT("Stage the Original profile, then apply it to restore the authored camera."))]
        + SHorizontalBox::Slot().FillWidth(1)
        [Button(TEXT("Auto fit"), [this] { StageFactoryCamera(TEXT("factory:auto-camera")); },
            true, TEXT("Stage the Automatic Fit profile, then apply it to frame the full room."))]
    ];
    CameraFields->AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(TEXT("Apply camera"), [this] { Apply(); }, Dirty)]
        + SHorizontalBox::Slot().FillWidth(1)
        [Button(TEXT("Discard edits"), [this] { ResetDraft(); }, Dirty)]
    ];
    CameraFields->AddSlot().AutoHeight().Padding(0, 3)
        [SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Feedback; })];
    CameraFields->AddSlot().AutoHeight().Padding(0, 3)
    [
        SNew(STextBlock).AutoWrapText(true).Text(Label(TEXT("Hide controls for advanced camera gestures. "
            "Right drag rotates, middle drag pans, wheel dollies, and Shift + wheel changes field of view.")))
    ];
    return Section(TEXT("Camera"), CameraFields);
}

TSharedRef<SWidget> SBoingCameraEditor::BuildDemonstration()
{
    const auto Fields = SNew(SVerticalBox);
    Fields->AddSlot().AutoHeight().Padding(0, 3)
    [
        SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] {
            return FText::Format(Label(TEXT("Active demonstration: {0}")),
                ActiveDemonstrationName.Get(Label(TEXT("Working configuration"))));
        })
    ];
    Fields->AddSlot().AutoHeight().Padding(0, 2)[PresetPicker(DemonstrationCategory, DemonstrationSelection)];
    Fields->AddSlot().AutoHeight().Padding(0, 3)
        [SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return CompositionCaption(); })];
    if (OnManageDemonstrations.IsBound())
    {
        Fields->AddSlot().AutoHeight().Padding(0, 2)
        [
            Button(TEXT("Manage demonstrations"), [this] { OnManageDemonstrations.ExecuteIfBound(); }, true,
                TEXT("Edit component links, create independent snapshots, or import and export demonstrations in Presets."))
        ];
    }
    return Section(TEXT("Demonstration"), Fields);
}

TSharedRef<SWidget> SBoingCameraEditor::PresetPicker(const TCHAR* Category, FString& Selection)
{
    const bool bCamera = FCString::Strcmp(Category, CameraCategory) == 0;
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 3)
        [
            Choice(
                [this, Category, &Selection, bCamera] {
                    FBoingPresetRecord Record;
                    if (!FindPreset(Category, Selection, Record))
                        return Label(bCamera ? TEXT("Choose a camera profile") : TEXT("Choose a demonstration"));
                    return FText::FromString(Record.Name);
                },
                [this, Category] {
                    TArray<FChoice> Choices;
                    FBoingPresetRecord Record;
                    for (const FString& Id : FBoingPresetLibrary::FactoryIds(Category))
                        if (FindPreset(Category, Id, Record)) Choices.Emplace(Id, FText::FromString(Record.Name));
                    for (const FBoingPresetRecord& Custom : Owner->GetPresets().Records)
                        if (Custom.Category == Category) Choices.Emplace(Custom.Id, FText::FromString(Custom.Name));
                    return Choices;
                },
                [&Selection](const FString& Id) { Selection = Id; })
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            Button(bCamera ? TEXT("Load camera profile") : TEXT("Load demonstration"),
                [this, &Selection] { OnLoadPreset.ExecuteIfBound(Selection); },
                TAttribute<bool>::CreateLambda([this, Category, &Selection] {
                    FBoingPresetRecord Record;
                    return OnLoadPreset.IsBound() && FindPreset(Category, Selection, Record);
                }))
        ];
}

TSharedRef<SWidget> SBoingCameraEditor::Choice(TFunction<FText()> Caption,
    TFunction<TArray<FChoice>()> Options, TFunction<void(const FString&)> Select, TAttribute<bool> Enabled)
{
    return SNew(SBox).MinDesiredHeight(ControlHeight)
    [
        SNew(SComboButton).ContentPadding(FMargin(8, 6)).IsEnabled(Enabled)
        .OnGetMenuContent_Lambda([Options = MoveTemp(Options), Select = MoveTemp(Select)] {
            FMenuBuilder Menu(true, nullptr);
            for (const auto& Option : Options())
            {
                Menu.AddMenuEntry(FUIAction(FExecuteAction::CreateLambda([Select, Id = Option.Key] { Select(Id); })),
                    SNew(SBox).MinDesiredHeight(ControlHeight).VAlign(VAlign_Center)
                    [SNew(STextBlock).Text(Option.Value).WrapTextAt(270)]);
            }
            return Menu.MakeWidget(nullptr, 360);
        })
        .ButtonContent()[SNew(STextBlock).Text_Lambda(MoveTemp(Caption)).AutoWrapText(true)]
    ];
}

TSharedRef<SWidget> SBoingCameraEditor::ModePicker()
{
    return Choice([this] {
        return FText::Format(Label(TEXT("Mode: {0}")), Label(ModeNames[static_cast<int32>(Camera().Mode)]));
    }, [] { return OptionsFor(ModeNames); }, [this](const FString& Id) {
        SetMode(static_cast<EBoingCameraMode>(FCString::Atoi(*Id)));
    });
}

TSharedRef<SWidget> SBoingCameraEditor::ProjectionPicker()
{
    return Choice([this] {
        return FText::Format(Label(TEXT("Projection: {0}")), Label(ProjectionNames[static_cast<int32>(Camera().Projection)]));
    }, [] { return OptionsFor(ProjectionNames); }, [this](const FString& Id) {
        Edit().Projection = static_cast<EBoingCameraProjection>(FCString::Atoi(*Id));
    });
}

TSharedRef<SWidget> SBoingCameraEditor::FollowPicker()
{
    return Choice([this] {
        const uint64 Id = Camera().FollowId;
        const auto& Balls = Owner->GetPresets().Working.BallSet.Instances;
        if (Id == 0) return Label(TEXT("Follow: room framing"));
        if (Balls.IsEmpty() && Id == 1) return Label(TEXT("Follow: Original Ball"));
        if (const auto* Ball = Balls.FindByPredicate([Id](const auto& Item) { return Item.Id == Id; }))
            return FText::Format(Label(TEXT("Follow: {0}")), BallCaption(*Ball));
        return FText::Format(Label(TEXT("Follow: missing ball #{0}")), FText::FromString(LexToString(Id)));
    }, [this] { return FollowOptions(); }, [this](const FString& Id) {
        Edit().FollowId = FCString::Strtoui64(*Id, nullptr, 10);
    });
}

TArray<SBoingCameraEditor::FChoice> SBoingCameraEditor::FollowOptions() const
{
    TArray<FChoice> Choices;
    Choices.Emplace(TEXT("0"), Label(TEXT("Room framing")));
    const auto& Balls = Owner->GetPresets().Working.BallSet.Instances;
    if (Balls.IsEmpty()) Choices.Emplace(TEXT("1"), Label(TEXT("Original Ball")));
    for (const FBoingBallInstance& Ball : Balls) Choices.Emplace(LexToString(Ball.Id), BallCaption(Ball));
    return Choices;
}

void SBoingCameraEditor::Number(SVerticalBox& Box, const TCHAR* Name, double Min, double Max,
    TFunction<double()> Read, TFunction<void(FBoingCameraProfile&, double)> Write)
{
    const FString Key(Name);
    const FText Range = FText::Format(Label(TEXT("{0}. Range {1} to {2}.")), Label(Name),
        FText::AsNumber(Min), FText::AsNumber(Max));
    TSharedPtr<SEditableTextBox> Input;
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Text(Label(Name)).AutoWrapText(true).ColorAndOpacity_Lambda([this, Key] {
                return InvalidNumbers.Contains(Key) ? FSlateColor(FLinearColor(1, 0.55f, 0.45f)) : FSlateColor::UseForeground();
            })
        ]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(122).MinDesiredHeight(ControlHeight)
            [
                SAssignNew(Input, SEditableTextBox).Padding(FMargin(6, 6)).ToolTipText(Range)
                .Text_Lambda([this, Key, Read = MoveTemp(Read)] {
                    if (HasDraft() || DraftBaseline == Owner->GetPresets().Working.Camera)
                        if (const FString* Typed = TypedNumbers.Find(Key)) return FText::FromString(*Typed);
                    return FText::FromString(FString::SanitizeFloat(Read()));
                })
                .OnTextChanged_Lambda([this, Key, Min, Max, Write = MoveTemp(Write)](const FText& Text) {
                    const FString Raw = Text.ToString();
                    double Number = 0;
                    if (FDefaultValueHelper::ParseDouble(Raw, Number) && FMath::IsFinite(Number)
                        && Number >= Min && Number <= Max)
                    {
                        Write(Edit(), Number);
                        InvalidNumbers.Remove(Key);
                    }
                    else InvalidNumbers.Add(Key);
                    TypedNumbers.Add(Key, Raw);
                    Feedback = InvalidNumbers.IsEmpty() ? FText::GetEmpty() : Label(TEXT("Check the camera numbers."));
                })
            ]
        ]
    ];
    NumberFields.Add(Input);
}

void SBoingCameraEditor::Vector(SVerticalBox& Box, const TCHAR* const (&Names)[3], double Limit,
    FVector FBoingCameraProfile::* Member)
{
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        Number(Box, Names[Axis], -Limit, Limit, [this, Member, Axis] { return (Camera().*Member)[Axis]; },
            [Member, Axis](FBoingCameraProfile& Value, double Number) { (Value.*Member)[Axis] = Number; });
    }
}

void SBoingCameraEditor::Check(SVerticalBox& Box, const TCHAR* Caption, bool FBoingCameraProfile::* Member,
    TAttribute<bool> Enabled)
{
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SBox).MinDesiredHeight(ControlHeight).VAlign(VAlign_Center)
        [
            SNew(SCheckBox).IsEnabled(Enabled)
            .IsChecked_Lambda([this, Member] { return Camera().*Member ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Member](ECheckBoxState State) {
                Edit().*Member = State == ECheckBoxState::Checked;
            })
            [SNew(STextBlock).Text(Label(Caption)).AutoWrapText(true)]
        ]
    ];
}

const FBoingCameraProfile& SBoingCameraEditor::Camera() const
{
    return Draft.IsSet() && HasDraft() ? Draft.GetValue() : Owner->GetPresets().Working.Camera;
}

FBoingCameraProfile& SBoingCameraEditor::Edit()
{
    if (!Draft.IsSet() || !HasDraft())
    {
        const auto& Working = Owner->GetPresets().Working.Camera;
        if (DraftBaseline != Working) TypedNumbers.Reset();
        DraftBaseline = Working;
        Draft = Working;
    }
    Feedback = FText::GetEmpty();
    return Draft.GetValue();
}

void SBoingCameraEditor::SetMode(EBoingCameraMode Mode)
{
    const EBoingCameraMode Previous = Camera().Mode;
    if (Mode == Previous) return;
    auto& Value = Edit();
    Value.Mode = Mode;
    // A factory direction makes fixed-view selection useful while explicit angle edits take precedence.
    const auto FactoryIds = Boing::Cameras::FactoryIds();
    const int32 ModeIndex = static_cast<int32>(Mode);
    FProfile Factory;
    FString FactoryName;
    if (FactoryIds.IsValidIndex(ModeIndex) && Boing::Cameras::Factory(FactoryIds[ModeIndex], FactoryName, Factory))
    {
        for (int32 Axis = 0; Axis < 3; ++Axis)
            if (!TypedNumbers.Contains(AngleNames[Axis])) Value.Angles[Axis] = Factory.Angles[Axis];
        if (Mode == EBoingCameraMode::Overhead || Previous == EBoingCameraMode::Overhead)
            Value.Projection = Factory.Projection;
    }
    if (Mode == EBoingCameraMode::FollowBall || Mode == EBoingCameraMode::Inspection)
        Value.bInspection = true;
    else if (Mode == EBoingCameraMode::Original || Mode == EBoingCameraMode::Wide
        || Mode == EBoingCameraMode::AutomaticFit || Previous == EBoingCameraMode::FollowBall
        || Previous == EBoingCameraMode::Inspection)
        Value.bInspection = false;
}

void SBoingCameraEditor::StageFactoryCamera(const FString& Id)
{
    FBoingPresetRecord Record;
    if (!FindPreset(CameraCategory, Id, Record))
    {
        Feedback = Label(TEXT("Camera profile is unavailable."));
        return;
    }
    ResetDraft();
    Draft = Record.Value.Camera;
    if (HasDraft()) Feedback = Label(TEXT("Camera profile staged."));
}

void SBoingCameraEditor::StageLiveCamera()
{
    ResetDraft();
    Draft = Owner->GetLiveCamera();
    if (HasDraft()) Feedback = Label(TEXT("Live camera staged."));
}

void SBoingCameraEditor::Apply()
{
    FBoingPresetValue Candidate = Owner->GetPresets().Working;
    if (!ReadDraft(Candidate))
    {
        Feedback = Label(TEXT("Check the camera values before applying."));
        return;
    }
    if (!Owner->ApplyConfiguration(Candidate, false, true))
    {
        const FString& Message = Owner->GetPresets().Message;
        Feedback = Message.IsEmpty() ? Label(TEXT("Could not apply the camera.")) : FText::FromString(Message);
        return;
    }
    ResetDraft();
    Feedback = Label(TEXT("Camera applied."));
}

FText SBoingCameraEditor::FramingCaption() const
{
    const auto& Value = Camera();
    if (Value.Mode == EBoingCameraMode::FollowBall)
        return Label(TEXT("Follow Ball may crop the room. A missing ball falls back to room framing."));
    if (Value.bInspection)
        return Label(TEXT("Inspection framing can crop the room or ball."));
    if (Boing::Cameras::UsesAuthoredView(Value))
        return Label(TEXT("Authored envelope-safe framing."));
    return Label(TEXT("Fits the room's full movement envelope."));
}

FText SBoingCameraEditor::CompositionCaption() const
{
    FBoingPresetRecord Record;
    if (!FindPreset(DemonstrationCategory, DemonstrationSelection, Record)) return FText::GetEmpty();
    if (!Record.Links.IsEmpty()) return Label(TEXT("Linked demonstration. Loads the current values of its named components."));
    if (FBoingPresetLibrary::FactoryIds(DemonstrationCategory).Contains(Record.Id))
        return Label(TEXT("Protected demonstration. Loads the complete factory configuration."));
    return Label(TEXT("Independent snapshot. Loads its saved component values."));
}

bool SBoingCameraEditor::FindPreset(const TCHAR* Category, const FString& Id, FBoingPresetRecord& Record) const
{
    return Owner->GetPresets().Find(Id, Record) && Record.Category == Category;
}
