// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native local-player Slate controls and keyboard routing for Boing demonstrations.
#include "BoingControls.h"
#include "BoingWorldSubsystem.h"

#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "GeneralProjectSettings.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
/** Return the workspace or staged identity manifest text for About. */
FText AboutText()
{
    FString Raw;
    TSharedPtr<FJsonObject> Identity;
    FString Organization, Copyright;
    if (!FFileHelper::LoadFileToString(Raw, *FPaths::Combine(FPaths::ProjectDir(), TEXT("etc-identity.json")))
        || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Identity) || !Identity
        || !Identity->TryGetStringField(TEXT("ETC_ORGANIZATION_NAME"), Organization)
        || !Identity->TryGetStringField(TEXT("ETC_COPYRIGHT_NOTICE"), Copyright))
    {
        return FText::FromString(TEXT("Identity manifest unavailable"));
    }
    Copyright.ReplaceInline(TEXT("Â©"), TEXT("©"));
    return FText::FromString(FString::Printf(TEXT("Amiga Boing %s\n%s\n%s"),
        *GetDefault<UGeneralProjectSettings>()->ProjectVersion, *Organization, *Copyright));
}

/** Read the local Slate DPI curve for the actual render viewport size. */
float ViewportScale(const APlayerController* Player)
{
    int32 Width = 1920, Height = 1080;
    if (Player)
    {
        Player->GetViewportSize(Width, Height);
    }
    return GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(
        FIntPoint(FMath::Max(Width, 1), FMath::Max(Height, 1)));
}

/** Return text used throughout the project-only demonstration overlay. */
FText Label(const TCHAR* Text)
{
    return FText::FromString(Text);
}
}

/** One focusable, scrollable control surface. Hidden state collapses all hit targets. */
class SBoingPanel final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBoingPanel) {}
    SLATE_END_ARGS()

    /** Build the control groups and initialize their field values. */
    void Construct(const FArguments&, UBoingWorldSubsystem* InOwner, APlayerController* InPlayer)
    {
        Owner = InOwner;
        Player = InPlayer;
        Section(TEXT("Amiga Boing"), 19);
        auto PlaybackRow = SNew(SHorizontalBox);
        PlaybackRow->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [
            SNew(SButton).Text_Lambda([this] { return Label(Owner->IsPlaybackPaused() ? TEXT("Resume") : TEXT("Pause")); })
            .OnClicked_Lambda([this] { Owner->TogglePlayback(); return FReply::Handled(); })
        ];
        PlaybackRow->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [Button(TEXT("Reset"), [this] { Owner->ResetPlayback(); })];
        PlaybackRow->AddSlot().AutoWidth()
        [
            SNew(SButton).Text(Label(TEXT("Step"))).IsEnabled_Lambda([this] { return Owner->IsPlaybackPaused(); })
            .OnClicked_Lambda([this] { Owner->StepPlayback(); return FReply::Handled(); })
        ];
        Body->AddSlot().Padding(0, 5)[PlaybackRow];
        auto Speeds = SNew(SHorizontalBox);
        const TCHAR* RateLabels[] = {TEXT("0.25x"), TEXT("0.5x"), TEXT("1.0x"), TEXT("2.0x")};
        const double Rates[] = {0.25, 0.5, 1, 2};
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const double Rate = Rates[Index];
            Speeds->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
            [Button(RateLabels[Index], [this, Rate] { Change([Rate](auto& S) { S.Speed = Rate; }); })];
        }
        Body->AddSlot().Padding(0, 4)[Speeds];
        Body->AddSlot()[SNew(STextBlock).Text_Lambda([this] {
            return FText::FromString(FString::Printf(TEXT("Speed %.2fx"), Owner->GetPreferences().Speed)); })];

        Section(TEXT("Physics"));
        Field(TEXT("Gravity (cm/s²)"));
        Field(TEXT("Restitution (0–1)"));
        VectorFields(TEXT("Initial velocity XYZ (cm/s)"));
        VectorFields(TEXT("Angular velocity XYZ (rad/s)"));
        Body->AddSlot().Padding(0, 3)
        [
            SAssignNew(RotationBox, SCheckBox)[SNew(STextBlock).Text(Label(TEXT("Enable rotation")))]
        ];
        Body->AddSlot().Padding(0, 4)[Button(TEXT("Apply physics and reset"), [this] { ApplyPhysics(); })];

        Section(TEXT("View and rendering"));
        auto Cameras = SNew(SHorizontalBox);
        Cameras->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
        [Button(TEXT("Default camera"), [this] { Owner->SetWideView(false); })];
        Cameras->AddSlot().AutoWidth()[Button(TEXT("Wide camera"), [this] { Owner->SetWideView(true); })];
        Body->AddSlot().Padding(0, 4)[Cameras];
        Body->AddSlot()[SNew(STextBlock).Text_Lambda([this] {
            return Label(Owner->IsWideView() ? TEXT("Camera: Wide") : TEXT("Camera: Default")); })];
        auto Presets = SNew(SHorizontalBox);
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const auto Quality = static_cast<EBoingQuality>(Index);
            Presets->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
            [Button(FBoingRenderProfile::Name(Quality), [this, Quality] { Change([Quality](auto& S) { S.Quality = Quality; }); })];
        }
        Body->AddSlot().Padding(0, 4)[Presets];
        Body->AddSlot()[SNew(STextBlock).Text_Lambda([this] {
            return FText::FromString(FString::Printf(TEXT("Preset: %s"), FBoingRenderProfile::Name(Owner->GetPreferences().Quality))); })];
        Option(TEXT("Dynamic shadows"), &FBoingDemoSettings::bShadows);
        Option(TEXT("Floor reflection"), &FBoingDemoSettings::bReflection);
        Option(TEXT("Diagnostics and performance stats"), &FBoingDemoSettings::bDiagnostics);

        Section(TEXT("Audio"));
        AudioOption(TEXT("Audio enabled"), &Boing::AudioOptions::Enabled);
        AudioOption(TEXT("Muted"), &Boing::AudioOptions::Muted);
        AudioOption(TEXT("Spatial audio"), &Boing::AudioOptions::Spatial);
        AudioOption(TEXT("Invisible front boundary sound"), &Boing::AudioOptions::Front);
        Slider(TEXT("Master volume"), 0, 1, DraftMaster);
        Slider(TEXT("Bounce volume"), 0, 1, DraftBounce);
        Body->AddSlot().Padding(0, 4)[Button(TEXT("Apply audio levels"), [this] {
            Change([this](auto& S) { S.Audio.Master = DraftMaster; S.Audio.Bounce = DraftBounce; });
        })];
        Body->AddSlot().Padding(0, 4)[Button(TEXT("Test sound"), [this] {
            Feedback = Label(Owner->TestAudio() ? TEXT("Playing floor sound.")
                : TEXT("Sound unavailable. Check audio enablement, mute and levels."));
        })];
        Body->AddSlot().Padding(0, 4)[Button(TEXT("Restore audio defaults"), [this] {
            Change([](auto& S) { S.Audio = {}; });
            DraftMaster = Owner->GetPreferences().Audio.Master;
            DraftBounce = Owner->GetPreferences().Audio.Bounce;
        })];

        Section(TEXT("Interface"));
        Slider(TEXT("Scale"), 0.75, 1.50, DraftScale);
        Slider(TEXT("Opacity"), 0.65, 1, DraftOpacity);
        Body->AddSlot().Padding(0, 4)
        [Button(TEXT("Apply interface settings"), [this] {
            Change([this](auto& S) { S.Scale = DraftScale; S.Opacity = DraftOpacity; });
        })];

        Section(TEXT("Keyboard"));
        for (const TCHAR* Name : {TEXT("Show / hide"), TEXT("Pause / resume"), TEXT("Reset"),
            TEXT("Diagnostics"), TEXT("Close"), TEXT("Mute")})
        {
            auto Row = SNew(SHorizontalBox);
            Row->AddSlot().FillWidth(1)[SNew(STextBlock).Text(Label(Name))];
            TSharedPtr<SEditableTextBox> Input;
            Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(110)[SAssignNew(Input, SEditableTextBox)]];
            KeyFields.Add(Input);
            Body->AddSlot().Padding(0, 3)[Row];
        }
        Body->AddSlot().Padding(0, 4)[Button(TEXT("Apply shortcuts"), [this] {
            Change([this](auto& S) {
                for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
                {
                    const FString Key = KeyFields[Index]->GetText().ToString().TrimStartAndEnd();
                    S.Keys[Index] = Key.Len() <= 64 ? FKey(FName(*Key)) : FKey{};
                }
            });
        })];

        Section(TEXT("About"));
        // The panel width is fixed in Slate units. Reserve the wrapped height during prepass.
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(STextBlock).Text(AboutText()).WrapTextAt(320.0f)];
        Body->AddSlot().Padding(0, 6)[Button(TEXT("Restore defaults"), [this] {
            if (Owner->ApplyPreferences(FBoingDemoSettings::Defaults(), true))
            {
                Owner->SetWideView(false);
                RefreshFields();
                Feedback = Label(TEXT("Defaults restored."));
            }
            else
            {
                Feedback = Label(TEXT("Could not save defaults."));
            }
        })];
        // PIE belongs to the editor. Only an independent game process may exit here.
        if (!GIsEditor)
        {
            Body->AddSlot().Padding(0, 6)[Button(TEXT("Exit Amiga Boing"), [] {
                FPlatformMisc::RequestExit(false, TEXT("Boing controls exit"));
            })];
        }
        ChildSlot
        [
            SNew(SBox).WidthOverride(368).MaxDesiredHeight_Lambda([this] {
                int32 W = 0, H = 0;
                if (Player.IsValid()) Player->GetViewportSize(W, H);
                const float LayoutScale = ViewportScale(Player.Get()) * ManualScale();
                return FOptionalSize(FMath::Clamp(static_cast<float>(H) / LayoutScale - 52, 245, 920));
            })
            [
                SNew(SBorder).Padding(13).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor_Lambda([this] {
                    return FSlateColor(FLinearColor(0.035f, 0.05f, 0.075f, Owner->GetPreferences().Opacity));
                })
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
                    [Button(TEXT("Close controls"), [this] { SetOpen(false); })]
                    + SVerticalBox::Slot().FillHeight(1)
                    [SNew(SScrollBox) + SScrollBox::Slot()[Body.ToSharedRef()]]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
                    [SNew(STextBlock).Text_Lambda([this] { return Feedback; })
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.82f, 1))).AutoWrapText(true)]
                ]
            ]
        ];
        RefreshFields();
        SetVisibility(EVisibility::Collapsed);
    }

    /** Detect focus on editable widgets so shortcuts do not consume typed text. */
    bool IsEditing() const
    {
        for (const auto& FieldWidget : PhysicsFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : KeyFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        return false;
    }

    /** Set panel visibility and hand keyboard and mouse focus back to gameplay on close. */
    void SetOpen(bool Visible)
    {
        bOpen = Visible;
        SetVisibility(bOpen ? EVisibility::Visible : EVisibility::Collapsed);
        if (auto* PC = Player.Get())
        {
            PC->bShowMouseCursor = bOpen;
            if (bOpen)
            {
                FInputModeGameAndUI Input;
                Input.SetHideCursorDuringCapture(false);
                Input.SetWidgetToFocus(AsShared());
                PC->SetInputMode(Input);
            }
            else
            {
                PC->SetInputMode(FInputModeGameOnly());
            }
        }
    }

    /** Permit focus on the panel without putting focus into a text editor. */
    bool SupportsKeyboardFocus() const override { return true; }
    /** Return the currently active visibility state. */
    bool IsOpen() const { return bOpen; }
    /** Apply only the manual factor here. Unreal's game layer applies the viewport DPI. */
    float ManualScale() const { return Owner->GetPreferences().Scale; }

    /** Route one scoped keyboard action through the same runtime methods as the buttons. */
    bool Dispatch(EBoingAction Action)
    {
        switch (Action)
        {
        case EBoingAction::Panel: SetOpen(!bOpen); return true;
        case EBoingAction::Pause: Owner->TogglePlayback(); return true;
        case EBoingAction::Reset: Owner->ResetPlayback(); return true;
        case EBoingAction::Diagnostics: Change([](auto& S) { S.bDiagnostics = !S.bDiagnostics; }); return true;
        case EBoingAction::Mute: Change([](auto& S) { S.Audio.Muted = !S.Audio.Muted; }); return true;
        case EBoingAction::Close:
            if (bOpen) { SetOpen(false); return true; }
            return false;
        default: return false;
        }
    }

    /** Toggle one persisted audio option using the same route as other settings. */
    void AudioOption(const TCHAR* Text, bool Boing::AudioOptions::* Member)
    {
        Body->AddSlot().Padding(0, 3)
        [
            SNew(SCheckBox)
            .IsChecked_Lambda([this, Member] {
                return Owner->GetPreferences().Audio.*Member ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
            })
            .OnCheckStateChanged_Lambda([this, Member](ECheckBoxState Checked) {
                Change([Member, Checked](auto& S) { S.Audio.*Member = Checked == ECheckBoxState::Checked; });
            })
            [SNew(STextBlock).Text(Label(Text))]
        ];
    }

private:
    /** Create a standard action button with a handled Slate reply. */
    TSharedRef<SButton> Button(const TCHAR* Text, TFunction<void()> Action)
    {
        return SNew(SButton).Text(Label(Text)).OnClicked_Lambda([Action = MoveTemp(Action)] {
            Action();
            return FReply::Handled();
        });
    }

    /** Append a group label using the installed Slate typeface. */
    void Section(const TCHAR* Text, int32 Size = 14)
    {
        if (!Body) Body = SNew(SVerticalBox);
        Body->AddSlot().AutoHeight().Padding(0, 12, 0, 4)
        [SNew(STextBlock).Text(Label(Text)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Size))];
    }

    /** Install a single labeled numeric field. */
    void Field(const TCHAR* Name)
    {
        auto Row = SNew(SHorizontalBox);
        Row->AddSlot().FillWidth(1)[SNew(STextBlock).Text(Label(Name))];
        TSharedPtr<SEditableTextBox> Input;
        Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(100)[SAssignNew(Input, SEditableTextBox)]];
        PhysicsFields.Add(Input);
        Body->AddSlot().Padding(0, 3)[Row];
    }

    /** Install three ordered numeric inputs for a Cartesian vector. */
    void VectorFields(const TCHAR* Name)
    {
        Body->AddSlot().Padding(0, 5, 0, 3)[SNew(STextBlock).Text(Label(Name))];
        auto Row = SNew(SHorizontalBox);
        for (const TCHAR* Axis : {TEXT("X"), TEXT("Y"), TEXT("Z")})
        {
            TSharedPtr<SEditableTextBox> Input;
            Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 3, 0)
            [SNew(STextBlock).Text(Label(Axis))];
            Row->AddSlot().FillWidth(1).Padding(0, 0, 6, 0)[SAssignNew(Input, SEditableTextBox)];
            PhysicsFields.Add(Input);
        }
        Body->AddSlot().Padding(0, 3)[Row];
    }

    /** Bind a checkbox to an immediate saved preference. */
    void Option(const TCHAR* Text, bool FBoingDemoSettings::* Member)
    {
        Body->AddSlot().Padding(0, 3)
        [
            SNew(SCheckBox)
            .IsChecked_Lambda([this, Member] {
                return Owner->GetPreferences().*Member ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
            })
            .OnCheckStateChanged_Lambda([this, Member](ECheckBoxState Checked) {
                Change([Member, Checked](auto& S) { S.*Member = Checked == ECheckBoxState::Checked; });
            })
            [SNew(STextBlock).Text(Label(Text))]
        ];
    }

    /** Bind a slider to a draft value that is written on Apply. */
    void Slider(const TCHAR* Name, float Min, float Max, double& Draft)
    {
        double* Value = &Draft;
        Body->AddSlot().Padding(0, 4)[SNew(STextBlock).Text_Lambda([Name, Value] {
            return FText::FromString(FString::Printf(TEXT("%s %.2f"), Name, *Value)); })];
        Body->AddSlot().Padding(0, 3)
        [
            SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize(0.05f)
            .Value_Lambda([Value] { return static_cast<float>(*Value); })
            .OnValueChanged_Lambda([Value](float Next) { *Value = Next; })
        ];
    }

    /** Commit an immediate preference and tell the user whether it was accepted. */
    void Change(TFunctionRef<void(FBoingDemoSettings&)> Edit)
    {
        FBoingDemoSettings Next = Owner->GetPreferences();
        Edit(Next);
        Feedback = Label(Owner->ApplyPreferences(Next, false)
            ? TEXT("Saved.") : TEXT("Invalid setting or settings file unavailable."));
    }

    /** Parse all eight draft numbers before applying a new run. */
    void ApplyPhysics()
    {
        double V[8]{};
        for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
        {
            if (!FDefaultValueHelper::ParseDouble(PhysicsFields[Index]->GetText().ToString(), V[Index]))
            {
                Feedback = Label(TEXT("Enter finite numbers in all physics fields."));
                return;
            }
        }
        auto Next = Owner->GetPreferences();
        Next.Physics = {V[0], V[1], {V[2], V[3], V[4]}, {V[5], V[6], V[7]}, RotationBox->IsChecked()};
        Feedback = Label(Owner->ApplyPreferences(Next, true) ? TEXT("Physics saved and simulation reset.")
            : TEXT("Use gravity 0–5000, restitution 0–1, speed ±5000 cm/s and spin ±20 rad/s per axis."));
    }

    /** Fill editable controls with their actual current preferences. */
    void RefreshFields()
    {
        const auto& S = Owner->GetPreferences();
        const auto P = S.Physics;
        const double Values[] = {P.Gravity, P.Restitution, P.InitialVelocity.X, P.InitialVelocity.Y,
            P.InitialVelocity.Z, P.AngularVelocity.X, P.AngularVelocity.Y, P.AngularVelocity.Z};
        for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
        {
            PhysicsFields[Index]->SetText(FText::FromString(FString::SanitizeFloat(Values[Index])));
        }
        for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
        {
            KeyFields[Index]->SetText(FText::FromName(S.Keys[Index].GetFName()));
        }
        RotationBox->SetIsChecked(P.Rotation ? ECheckBoxState::Checked : ECheckBoxState::Unchecked);
        DraftScale = S.Scale;
        DraftOpacity = S.Opacity;
        DraftMaster = S.Audio.Master;
        DraftBounce = S.Audio.Bounce;
    }

    UBoingWorldSubsystem* Owner = nullptr;
    TWeakObjectPtr<APlayerController> Player;
    TSharedPtr<SVerticalBox> Body;
    TArray<TSharedPtr<SEditableTextBox>> PhysicsFields, KeyFields;
    TSharedPtr<SCheckBox> RotationBox;
    FText Feedback;
    double DraftScale = 1, DraftOpacity = 1, DraftMaster = 1, DraftBounce = 1;
    bool bOpen = false;
};

/** Intercept unmodified shortcuts only while this player's viewport owns keyboard focus. */
class FBoingInput final : public IInputProcessor
{
public:
    /** Connect input routing to the one viewport and its owned panel. */
    FBoingInput(UBoingWorldSubsystem& InOwner, TSharedRef<SBoingPanel> InPanel, TSharedPtr<SViewport> InViewport)
        : Owner(InOwner), Panel(InPanel), Viewport(InViewport) {}

    /** Slate requires a tick implementation. Input itself is event-driven. */
    void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}

    /** Leave unrelated editor and text input events in their ordinary routes. */
    bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
    {
        const auto View = Viewport.Pin();
        const auto Surface = Panel.Pin();
        if (!View || !Surface || !(View->HasKeyboardFocus() || View->HasFocusedDescendants()
            || Surface->HasKeyboardFocus() || Surface->HasFocusedDescendants()))
        {
            return false;
        }
        const bool bModified = Event.IsAltDown() || Event.IsControlDown() || Event.IsShiftDown() || Event.IsCommandDown();
        return Surface->Dispatch(Owner.GetPreferences().FindAction(
            Event.GetKey(), Surface->IsEditing(), bModified, Event.IsRepeat()));
    }

private:
    UBoingWorldSubsystem& Owner;
    TWeakPtr<SBoingPanel> Panel;
    TWeakPtr<SViewport> Viewport;
};

FBoingControls::FBoingControls(UBoingWorldSubsystem& Owner, APlayerController& Player)
    : Controller(&Player)
{
    auto* Viewport = Player.GetWorld()->GetGameViewport();
    Panel = SNew(SBoingPanel, &Owner, &Player);
    Root = SNew(SOverlay)
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(14)
        [SNew(SDPIScaler).DPIScale_Lambda([Panel = Panel] { return Panel->ManualScale(); })[Panel.ToSharedRef()]]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(14)
        [
            SNew(SDPIScaler).DPIScale_Lambda([Panel = Panel] { return Panel->ManualScale(); })
            [
                SNew(SBorder).Padding(10).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(FLinearColor(0.035f, 0.05f, 0.075f, 0.96f))
                .Visibility_Lambda([&Owner] { return Owner.GetPreferences().bDiagnostics
                    ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                [SNew(STextBlock).Text_Lambda([&Owner] { return Owner.GetDiagnostics(); })]
            ]
        ];
    Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 40);
    Keyboard = MakeShared<FBoingInput>(Owner, Panel.ToSharedRef(), Viewport->GetGameViewportWidget());
    FSlateApplication::Get().RegisterInputPreProcessor(Keyboard, 0);
}

FBoingControls::~FBoingControls()
{
    if (FSlateApplication::IsInitialized() && Keyboard)
    {
        FSlateApplication::Get().UnregisterInputPreProcessor(Keyboard);
    }
    if (auto* Player = Controller.Get())
    {
        if (auto* Viewport = Player->GetWorld()->GetGameViewport(); Viewport && Root)
        {
            Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
        }
    }
}
