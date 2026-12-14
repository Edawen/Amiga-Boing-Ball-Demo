// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native local-player Slate controls and keyboard routing for Boing demonstrations.
#include "BoingControls.h"
#include "BoingCameraEditor.h"
#include "BoingAudioProfile.h"
#include "Widgets/SNullWidget.h"
#include <array>
#include "BoingPresetDialogs.h"
#include "BoingSceneEditor.h"
#include "BoingScreensaverEditor.h"
#include "BoingWorldSubsystem.h"

#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "GeneralProjectSettings.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GameFramework/PlayerController.h"
#include "Layout/WidgetPath.h"
#include "HAL/PlatformMisc.h"
#include "Misc/DefaultValueHelper.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
/** Format About from the project settings used by the Windows build. */
FText AboutText()
{
    const auto* Project = GetDefault<UGeneralProjectSettings>();
    return FText::FromString(FString::Printf(TEXT("Amiga Boing %s\n%s\n%s"),
        *Project->ProjectVersion, *Project->CompanyName, *Project->CopyrightNotice));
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

/** Metadata shared by the Ball Set field layout, formatter and parser. */
struct FSetScalarField
{
    const TCHAR* Label;
    TOptional<double> FBoingBallInstance::* Member;
};

struct FSetVectorField
{
    const TCHAR* Label;
    TOptional<FVector> FBoingBallInstance::* Member;
};

constexpr FSetScalarField SetScalars[] = {
    {TEXT("Diameter (cm)"), &FBoingBallInstance::Diameter},
    {TEXT("Mass (kg)"), &FBoingBallInstance::MassKg},
    {TEXT("Density (kg/m³)"), &FBoingBallInstance::Density},
};
constexpr FSetVectorField SetVectors[] = {
    {TEXT("Start position XYZ (cm)"), &FBoingBallInstance::Position},
    {TEXT("Start velocity XYZ (cm/s)"), &FBoingBallInstance::Velocity},
    {TEXT("Start orientation roll / pitch / yaw (degrees)"), &FBoingBallInstance::Angles},
    {TEXT("Start angular velocity XYZ (rad/s)"), &FBoingBallInstance::Angular},
};
constexpr const TCHAR* EmbeddedReference = TEXT(":embedded");

/** Expose the added category by its display name without changing its persisted key. */
FText CategoryCaption(const FString& Category)
{
    if (Category == TEXT("ball-set")) return Label(TEXT("Ball Set"));
    if (Category == TEXT("room")) return Label(TEXT("Room"));
    if (Category == TEXT("room-material")) return Label(TEXT("Room Material"));
    if (Category == TEXT("lighting")) return Label(TEXT("Lighting"));
    return FText::FromString(Category);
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
        Sections = SNew(SVerticalBox);
        Section(TEXT("Playback"), false);
        auto PlaybackRow = SNew(SHorizontalBox);
        PlaybackRow->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [
            ActionButton(TAttribute<FText>::CreateLambda([this] { return Label(Owner->IsPlaybackPaused() ? TEXT("Resume") : TEXT("Pause")); }),
                [this] { Owner->TogglePlayback(); })
        ];
        PlaybackRow->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
        [Button(TEXT("Reset"), [this] { Owner->ResetPlayback(); })];
        PlaybackRow->AddSlot().AutoWidth()
        [
            ActionButton(Label(TEXT("Step")), [this] { Owner->StepPlayback(); }, FText::GetEmpty(),
                TAttribute<bool>::CreateLambda([this] { return Owner->IsPlaybackPaused(); }))
        ];
        Body->AddSlot().AutoHeight().Padding(0, 5)[PlaybackRow];
        auto Speeds = SNew(SHorizontalBox);
        const TCHAR* RateLabels[] = {TEXT("0.25x"), TEXT("0.5x"), TEXT("1.0x"), TEXT("2.0x")};
        const double Rates[] = {0.25, 0.5, 1, 2};
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const double Rate = Rates[Index];
            Speeds->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
            [Button(RateLabels[Index], [this, Rate] { Change([Rate](auto& S) { S.Speed = Rate; }); })];
        }
        Body->AddSlot().AutoHeight().Padding(0, 4)[Speeds];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this] {
            return FText::FromString(FString::Printf(TEXT("Speed %.2fx"), Owner->GetPreferences().Speed)); })];

        Section(TEXT("Physics"));
        Field(TEXT("Gravity (cm/s²)"));
        Field(TEXT("Restitution (0–1)"));
        VectorFields(TEXT("Initial velocity XYZ (cm/s)"));
        VectorFields(TEXT("Angular velocity XYZ (rad/s)"));
        Body->AddSlot().AutoHeight().Padding(0, 3)
        [
            SAssignNew(RotationBox, SCheckBox)[SNew(STextBlock).Text(Label(TEXT("Enable rotation")))]
        ];
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Apply physics and reset"), [this] { ApplyPhysics(); })];

        BuildBallAppearance();
        BuildBallSet();
        Sections->AddSlot().AutoHeight()[SAssignNew(SceneEditor, SBoingSceneEditor).Owner(Owner)
            .IsEnabled_Lambda([this] { return CanEditConfiguration(); })];
        Categories.Emplace(TEXT("Room and lighting"), SceneEditor, nullptr);
        Sections->AddSlot().AutoHeight()[SAssignNew(CameraSlot, SBox)
            .IsEnabled_Lambda([this] { return CanEditConfiguration(); })];
        Categories.Emplace(TEXT("Camera"), CameraSlot, nullptr);
        Section(TEXT("Graphics Quality"));
        auto Presets = SNew(SHorizontalBox);
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const auto Quality = static_cast<EBoingQuality>(Index);
            Presets->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
            [ActionButton(Label(FBoingRenderProfile::Name(Quality)),
                [this, Quality] { Change([Quality](auto& S) { S.Quality = Quality; }); }, QualityHelp(Quality))];
        }
        Body->AddSlot().AutoHeight().Padding(0, 4)[Presets];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this] {
            return FText::FromString(FString::Printf(TEXT("Preset: %s"), FBoingRenderProfile::Name(Owner->GetPreferences().Quality))); })];
        Option(TEXT("Dynamic shadows"), &FBoingDemoSettings::bShadows,
            TEXT("Toggle shadow casting for the room lights authored to cast shadows."));
        Option(TEXT("Additional floor reflection"), &FBoingDemoSettings::bReflection,
            TEXT("Modern Original toggles its analytical sphere reflection. Custom rooms toggle the additional floor clear-coat contribution. Ordinary material reflections remain governed by the material and scene reflection method."));
        Option(TEXT("Diagnostics and performance stats"), &FBoingDemoSettings::bDiagnostics,
            TEXT("Show measured frame, GPU and simulation counters. This does not change render quality."));

        BuildRuntimeTools();
        Section(TEXT("Screensaver"));
        Body->AddSlot().AutoHeight()
        [SAssignNew(ScreensaverEditor, SBoingScreensaverEditor)
            .Owner(Owner).ParentWindow([this] { return DialogParent(); })];

        Section(TEXT("Audio"));
        AudioOption(TEXT("Audio enabled"), &Boing::AudioOptions::Enabled);
        AudioOption(TEXT("Muted"), &Boing::AudioOptions::Muted);
        AudioOption(TEXT("Spatial audio"), &Boing::AudioOptions::Spatial);
        AudioOption(TEXT("Invisible front boundary sound"), &Boing::AudioOptions::Front);
        Slider(TEXT("Master volume"), 0, 1, DraftMaster);
        Slider(TEXT("Bounce volume"), 0, 1, DraftBounce);
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Apply audio levels"), [this] {
            Change([this](auto& S) { S.Audio.Master = DraftMaster; S.Audio.Bounce = DraftBounce; });
        })];
        AudioControls();

        Section(TEXT("Visualization"));
        VisualizationControls();
        Section(TEXT("Physics Telemetry"));
        Body->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true)
            .Text_Lambda([this] {
                const auto Summary = Owner->GetPhysicsTelemetry();
                return Summary.IsEmpty() ? Label(TEXT("Enable energy and momentum or counters in Visualization.")) : Summary;
            })];

        Section(TEXT("Interface"));
        Slider(TEXT("Scale"), 0.75, 1.50, DraftScale);
        Slider(TEXT("Opacity"), 0.65f, 1, DraftOpacity);
        Body->AddSlot().AutoHeight().Padding(0, 4)
        [Button(TEXT("Apply interface settings"), [this] {
            Change([this](auto& S) { S.Scale = DraftScale; S.Opacity = DraftOpacity; });
        })];

        Section(TEXT("Keyboard"));
        for (const TCHAR* Name : {TEXT("Show / hide"), TEXT("Pause / resume"), TEXT("Reset"),
            TEXT("Diagnostics"), TEXT("Close"), TEXT("Mute"), TEXT("Screenshot")})
        {
            auto Row = SNew(SHorizontalBox);
            Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Name))];
            TSharedPtr<SEditableTextBox> Input;
            Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(110).MinDesiredHeight(34)
                [SAssignNew(Input, SEditableTextBox).Padding(FMargin(6, 6))]];
            KeyFields.Add(Input);
            Body->AddSlot().AutoHeight().Padding(0, 3)[Row];
        }
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Apply shortcuts"), [this] {
            if (Change([this](auto& S) {
                for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
                {
                    const FString Key = KeyFields[Index]->GetText().ToString().TrimStartAndEnd();
                    S.Keys[Index] = Key.Len() <= 64 ? FKey(FName(*Key)) : FKey{};
                }
            }))
                for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
                    FieldBaseline[PhysicsFields.Num() + Index] = KeyFields[Index]->GetText().ToString();
        })];

        BuildPresets();
        Section(TEXT("About and application"));
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(STextBlock).Text(AboutText()).AutoWrapText(true)];
        Body->AddSlot().AutoHeight().Padding(0, 6)[Button(TEXT("Restore defaults"), [this] {
            LoadPreset(FBoingPresetLibrary::FactoryId(TEXT("demonstration")));
        })];
        // PIE belongs to the editor. Only an independent game process may exit here.
        if (!GIsEditor)
        {
            Body->AddSlot().AutoHeight().Padding(0, 6)[Button(TEXT("Exit Amiga Boing"), [this] {
                RequestGameExit();
            })];
        }
        ChildSlot
        [
            SNew(SBox).WidthOverride_Lambda([this] {
                int32 Width = 1920, Height = 1080;
                if (Player.IsValid()) Player->GetViewportSize(Width, Height);
                const float Available = Width / (ViewportScale(Player.Get()) * ManualScale());
                return FOptionalSize(FMath::Max(1.0f,
                    FMath::Min(Available - 32.0f, FMath::Clamp(Available * 0.30f, 300.0f, 540.0f))));
            }).MaxDesiredHeight_Lambda([this] {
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
                    [SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)
                        [SNew(SComboButton).OnGetMenuContent(this, &SBoingPanel::CategoryMenu)
                            .ButtonContent()[SNew(STextBlock).Text(Label(TEXT("Jump to category")))]]
                        + SHorizontalBox::Slot().AutoWidth()
                        [Button(TEXT("Close controls"), [this] { SetOpen(false); })]]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SVerticalBox).Visibility_Lambda([this] {
                            return Owner->GetDisplay().IsPending() ? EVisibility::Visible : EVisibility::Collapsed;
                        })
                        + SVerticalBox::Slot().AutoHeight()
                        [SNew(STextBlock).Text_Lambda([this] {
                            return FText::FromString(FString::Printf(TEXT("Display preview reverts in %d seconds."),
                                FMath::CeilToInt(Owner->GetDisplay().SecondsRemaining())));
                        })]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 7, 0)
                            [Button(TEXT("Keep Changes"), [this] { KeepDisplayChanges(); })]
                            + SHorizontalBox::Slot().AutoWidth()
                            [Button(TEXT("Revert"), [this] { RevertDisplayChanges(); })]
                        ]
                    ]
                    + SVerticalBox::Slot().FillHeight(1)
                    [SAssignNew(CategoryScroll, SScrollBox) + SScrollBox::Slot()[Sections.ToSharedRef()]]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
                    [SNew(STextBlock).Text_Lambda([this] { return CurrentFeedback(); })
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.82f, 1))).AutoWrapText(true)]
                ]
            ]
        ];
        RefreshFields();
        LoadedWorking = Owner->GetPresets().Working;
        Feedback = FText::FromString(Owner->GetPresets().Message);
        SetVisibility(EVisibility::Collapsed);
    }

    /** Detect focus on editable widgets so shortcuts do not consume typed text. */
    bool IsEditing() const
    {
        // Slate's text editors own pending characters until commit. Detect their
        // keyboard focus even when the enclosing draft still equals its saved value.
        if (const auto Focused = FSlateApplication::Get().GetKeyboardFocusedWidget())
        {
            static const FName SingleLine(TEXT("SEditableText"));
            static const FName MultiLine(TEXT("SMultiLineEditableText"));
            if (Focused->GetType() == SingleLine || Focused->GetType() == MultiLine) return true;
        }
        for (const auto& FieldWidget : PhysicsFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : EducationFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : KeyFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& Item : AppearanceFields)
            if (Item.Widget->HasKeyboardFocus() || Item.Widget->HasFocusedDescendants()) return true;
        if (CameraEditor && CameraEditor->IsEditing()) return true;
        for (const auto& FieldWidget : BallSetFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        if (BallSetName->HasKeyboardFocus() || BallSetName->HasFocusedDescendants()
            || BallSetSeed->HasKeyboardFocus() || BallSetSeed->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : {PresetName, PresetPath})
            if (FieldWidget && (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants())) return true;
        return false;
    }

    /** Exclude staging and confirmation dialogs without treating the persisted working copy as disposable. */
    bool CanStartScreensaver() const
    {
        const auto& Slate = FSlateApplication::Get();
        return !bReviewingClose && !Slate.GetActiveModalWindow() && !Slate.AnyMenusVisible()
            && !IsEditing() && !HasDraft();
    }

    /** Set panel visibility and hand keyboard and mouse focus back to gameplay on close. */
    void SetOpen(bool Visible)
    {
        bOpen = Visible;
        MountCameraControls(Visible);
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

    /** Build on first use and detach the new widget tree while the panel is hidden.
     *  Keep the shared widget alive so closing the panel preserves any staged camera edits.
     */
    void MountCameraControls(bool bVisible)
    {
        if (!bVisible)
        {
            CameraSlot->SetContent(SNullWidget::NullWidget);
            return;
        }
        if (!CameraEditor)
        {
            SAssignNew(CameraEditor, SBoingCameraEditor).Owner(Owner)
                .OnLoadPreset(FOnBoingCameraEditorLoadPreset::CreateLambda([this](const FString& Id) { LoadPreset(Id); }))
                .OnManageDemonstrations(FSimpleDelegate::CreateLambda([this] {
                    PresetCategory = TEXT("demonstration");
                    RefreshPresets();
                    Feedback = Label(TEXT("Create, compose, duplicate or export demonstrations in Presets."));
                }))
                .ActiveDemonstrationName_Lambda([this] {
                    FBoingPresetRecord Record;
                    return Owner->GetPresets().Find(ActiveDemoId, Record) ? FText::FromString(Record.Name)
                        : Label(TEXT("Working configuration"));
                });
        }
        CameraSlot->SetContent(CameraEditor.ToSharedRef());
    }

    /** Permit focus on the panel without putting focus into a text editor. */
    bool SupportsKeyboardFocus() const override { return true; }
    /** Return the currently active visibility state. */
    bool IsOpen() const { return bOpen; }
    /** Native Windows Close and Alt+F4 share the game's Exit decision. */
    bool PermitExit()
    {
        if (Owner->IsScreensaverActive() && !Owner->StopScreensaver()) return false;
        if (bReviewingClose) return false;
        Owner->CancelBenchmark();
        Owner->RevertDisplay();
        const bool bDraft = HasDraft();
        const bool bNamed = !ActivePresetId.IsEmpty() && WorkingChanged();
        if (!bDraft && !bNamed) return true;
        TGuardValue<bool> Guard(bReviewingClose, true);
        using Boing::PresetDialogs::EDraftChoice;
        const auto Decision = Boing::PresetDialogs::ReviewDraft(DialogParent(), bDraft, bNamed, true);
        if (Decision == EDraftChoice::Apply)
        {
            if (ApplyDraft()) return true;
            SetOpen(true);
        }
        if (Decision == EDraftChoice::Discard) return true;
        return false;
    }
    /** Route an application exit through the same draft review as Windows Close. */
    void RequestGameExit()
    {
        if (!GIsEditor && PermitExit()) FPlatformMisc::RequestExit(false, TEXT("Boing controls exit"));
    }

    /** Apply only the manual factor here. Unreal's game layer applies the viewport DPI. */
    float ManualScale() const { return Owner->GetPreferences().Scale; }

    /** Restore the previous display and discard the values staged for its preview. */
    void RevertDisplayChanges()
    {
        Owner->RevertDisplay();
        DisplayDraft.Reset();
        PendingDisplayPreset.Reset();
        Feedback = FText::FromString(Owner->GetDisplay().Message);
    }

    /** Route one scoped keyboard action through the same runtime methods as the buttons. */
    bool Dispatch(EBoingAction Action)
    {
        if (Action != EBoingAction::Panel && Action != EBoingAction::Close
            && Action != EBoingAction::Screenshot && !CanEditConfiguration()) return false;
        switch (Action)
        {
        case EBoingAction::Panel: SetOpen(!bOpen); return true;
        case EBoingAction::Pause: Owner->TogglePlayback(); return true;
        case EBoingAction::Reset: Owner->ResetPlayback(); return true;
        case EBoingAction::Diagnostics: Change([](auto& S) { S.bDiagnostics = !S.bDiagnostics; }); return true;
        case EBoingAction::Mute: Change([](auto& S) { S.Audio.Muted = !S.Audio.Muted; }); return true;
        case EBoingAction::Screenshot: TakeScreenshot(); return true;
        case EBoingAction::Close:
            switch (Boing::ResolveCloseAction(Owner->GetDisplay().IsPending(),
                Owner->GetBenchmark().IsActive(), bOpen, GIsEditor))
            {
            case Boing::ECloseAction::RevertDisplay: RevertDisplayChanges(); return true;
            case Boing::ECloseAction::CancelBenchmark: Owner->CancelBenchmark(); return true;
            case Boing::ECloseAction::ClosePanel: SetOpen(false); return true;
            case Boing::ECloseAction::ExitGame: RequestGameExit(); return true;
            case Boing::ECloseAction::Unhandled: return false;
            }
            return false;
        default: return false;
        }
    }

    /** Toggle one persisted audio option using the same route as other settings. */
    void AudioOption(const TCHAR* Text, bool Boing::AudioOptions::* Member)
    {
        Body->AddSlot().AutoHeight().Padding(0, 3)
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
    /** Use a common 34-unit minimum and center the complete glyph box. */
    TSharedRef<SWidget> ActionButton(TAttribute<FText> Text, TFunction<void()> Action,
        FText Help = FText::GetEmpty(), TAttribute<bool> Enabled = true)
    {
        return SNew(SBox).MinDesiredHeight(34)
            [SNew(SButton).ContentPadding(FMargin(8, 6)).VAlign(VAlign_Center).HAlign(HAlign_Center)
                .IsEnabled(Enabled).ToolTipText(Help).OnClicked_Lambda([Action = MoveTemp(Action)] {
                    Action(); return FReply::Handled();
                })[SNew(STextBlock).Text(Text)]];
    }

    /** Apply one explicit educational or audio edit without removing unrelated drafted fields. */
    bool EditPresentation(TFunctionRef<bool(FBoingPresetValue&)> Edit)
    {
        auto Working = Owner->GetPresets().Working;
        if (Edit(Working) && Owner->ApplyConfiguration(Working, false)) return true;
        const auto& Message = Owner->GetPresets().Message;
        Feedback = Message.IsEmpty() ? Label(TEXT("That value is unsupported.")) : FText::FromString(Message);
        return false;
    }

    /** Read a list only when opening a picker, and preserve stable IDs in its choices. */
    void PresentationChoice(const TCHAR* Name, TFunction<TArray<FString>()> List,
        TFunction<FText(const FString&)> Caption, TFunction<FText()> Current,
        TFunction<void(const FString&)> Select)
    {
        using FChoice = TSharedPtr<FString>;
        auto Options = MakeShared<TArray<FChoice>>();
        auto WeakCombo = MakeShared<TWeakPtr<SComboBox<FChoice>>>();
        auto Combo = SNew(SComboBox<FChoice>)
            .OptionsSource(&Options.Get())
            .OnComboBoxOpening_Lambda([WeakCombo, Options, List = MoveTemp(List)] {
                Options->Reset();
                for (FString Id : List()) Options->Add(MakeShared<FString>(MoveTemp(Id)));
                if (const auto Pinned = WeakCombo->Pin()) Pinned->RefreshOptions();
            })
            .OnGenerateWidget_Lambda([Caption = MoveTemp(Caption)](FChoice Id) -> TSharedRef<SWidget> {
                return SNew(STextBlock).Text(Id ? Caption(*Id) : FText::GetEmpty());
            })
            .OnSelectionChanged_Lambda([Select = MoveTemp(Select)](FChoice Id, ESelectInfo::Type Reason) {
                if (Id && Reason != ESelectInfo::Direct) Select(*Id);
            })
            [SNew(STextBlock).Text_Lambda(MoveTemp(Current))];
        *WeakCombo = Combo;
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)];
        Body->AddSlot().AutoHeight()[SNew(SBox).MinDesiredHeight(34)[Combo]];
    }

    /** Show factory and reusable records through the ordinary guarded load workflow. */
    void PresentationPreset(const TCHAR* LabelText, FString Category)
    {
        PresentationChoice(LabelText, [this, Category] {
            auto Ids = FBoingPresetLibrary::FactoryIds(Category);
            for (const auto& Item : Owner->GetPresets().Records)
                if (Item.Category == Category) Ids.Add(Item.Id);
            return Ids;
        }, [this, Category](const FString& Id) {
            FBoingPresetRecord Record;
            if (!Owner->GetPresets().Find(Id, Record)) return FText::GetEmpty();
            const auto Suffix = FBoingPresetLibrary::FactoryIds(Category).Contains(Id) ? TEXT(" (factory)") : TEXT("");
            return FText::FromString(Record.Name + Suffix);
        }, [] { return Label(TEXT("Load named preset")); }, [this](const FString& Id) { LoadPreset(Id); });
    }

    /** Apply a number only after the user commits a valid, finite edit. */
    void PresentationNumber(const TCHAR* Name, double Minimum, double Maximum,
        TFunction<double()> Read, TFunction<bool(double)> Write)
    {
        auto Row = SNew(SHorizontalBox);
        Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)
            [SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)];
        TSharedPtr<SEditableTextBox> Field;
        Row->AddSlot().AutoWidth()[SNew(SBox).MinDesiredHeight(34).WidthOverride(90)
            [SAssignNew(Field, SEditableTextBox).Padding(FMargin(6))
                .Text_Lambda([Read] { return FText::FromString(FString::SanitizeFloat(Read())); })
                .OnTextCommitted_Lambda([this, Minimum, Maximum, Read, Write](const FText& Text, ETextCommit::Type Commit) {
                    if (Commit == ETextCommit::OnCleared) return;
                    double Number;
                    if (!LexTryParseString(Number, *Text.ToString()) || !FMath::IsFinite(Number)
                        || Number < Minimum || Number > Maximum)
                    {
                        Feedback = FText::FromString(FString::Printf(TEXT("Enter %.2f to %.2f."), Minimum, Maximum));
                        return;
                    }
                    if (Number != Read()) Write(Number);
                })]];
        EducationFields.Add(Field);
        Body->AddSlot().AutoHeight().Padding(0, 2)[Row];
    }

    /** Apply one hexadecimal overlay color without a live renderer-side conversion. */
    void VisualizationColor(const TCHAR* Name, FColor FBoingVisualizationProfile::* Field)
    {
        TSharedPtr<SEditableTextBox> Entry;
        auto Row = SNew(SHorizontalBox);
        Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)];
        Row->AddSlot().AutoWidth()[SNew(SBox).MinDesiredHeight(34).WidthOverride(95)
            [SAssignNew(Entry, SEditableTextBox).Padding(FMargin(6))
                .Text_Lambda([this, Field] {
                    const auto Color = Owner->GetPresets().Working.Visualization.*Field;
                    return FText::FromString(Color.ToHex().Left(6));
                })
                .OnTextCommitted_Lambda([this, Field](const FText& Text, ETextCommit::Type Commit) {
                    if (Commit == ETextCommit::OnCleared) return;
                    FString Hex = Text.ToString().TrimStartAndEnd();
                    Hex.RemoveFromStart(TEXT("#"));
                    bool bValid = Hex.Len() == 6;
                    for (const TCHAR C : Hex) bValid &= FChar::IsHexDigit(C);
                    if (!bValid) { Feedback = Label(TEXT("Enter six hexadecimal digits, such as 80CFFF.")); return; }
                    const FColor Color = FColor::FromHex(Hex);
                    if (Color == Owner->GetPresets().Working.Visualization.*Field) return;
                    EditPresentation([Field, Color](auto& Value) { Value.Visualization.*Field = Color; return true; });
                })]];
        EducationFields.Add(Entry);
        Body->AddSlot().AutoHeight().Padding(0, 2)[Row];
    }

    /** Offer every supported overlay in a collapsed category with independent settings. */
    void VisualizationControls()
    {
        PresentationPreset(TEXT("Visualization profile"), TEXT("visualization"));
        PresentationChoice(TEXT("Ball selection"), [this] {
            TArray<FString> Ids{FString{}};
            for (const auto& Ball : Owner->GetVisualizationBalls()) Ids.Add(Ball.Key);
            return Ids;
        }, [this](const FString& Id) { return VisualizationBallLabel(Id); }, [this] {
            return VisualizationBallLabel(Owner->GetPresets().Working.Visualization.BallId);
        }, [this](const FString& Id) {
            EditPresentation([&](auto& Value) { Value.Visualization.BallId = Id; return true; });
        });

        const TPair<const TCHAR*, bool FBoingVisualizationProfile::*> Switches[] = {
            {TEXT("Recorded trail"), &FBoingVisualizationProfile::bHistory},
            {TEXT("Predicted trajectory"), &FBoingVisualizationProfile::bPrediction},
            {TEXT("Linear velocity"), &FBoingVisualizationProfile::bVelocity},
            {TEXT("Angular velocity"), &FBoingVisualizationProfile::bSpin},
            {TEXT("Gravity acceleration"), &FBoingVisualizationProfile::bGravity},
            {TEXT("Collision normals"), &FBoingVisualizationProfile::bNormals},
            {TEXT("Impact impulse"), &FBoingVisualizationProfile::bImpulse},
            {TEXT("Contact markers and history"), &FBoingVisualizationProfile::bContacts},
            {TEXT("Energy and momentum"), &FBoingVisualizationProfile::bEnergy},
            {TEXT("Collision counters"), &FBoingVisualizationProfile::bCounters}
        };
        for (const auto& [Name, Field] : Switches)
            Body->AddSlot().AutoHeight().Padding(0, 3)
            [SNew(SCheckBox).IsChecked_Lambda([this, Field] {
                return Owner->GetPresets().Working.Visualization.*Field ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
            }).OnCheckStateChanged_Lambda([this, Field](ECheckBoxState Checked) {
                EditPresentation([&](auto& Value) {
                    Value.Visualization.*Field = Checked == ECheckBoxState::Checked; return true;
                });
            })[SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)]];

        const auto Field = [this](const TCHAR* Name, double Low, double High, double FBoingVisualizationProfile::* Member) {
            PresentationNumber(Name, Low, High, [this, Member] { return Owner->GetPresets().Working.Visualization.*Member; },
                [this, Member](double Number) {
                    return EditPresentation([&](auto& Value) { Value.Visualization.*Member = Number; return true; });
                });
        };
        Field(TEXT("History (s)"), .25, 10, &FBoingVisualizationProfile::HistorySeconds);
        Field(TEXT("Sampling (Hz)"), 4, 30, &FBoingVisualizationProfile::SampleHertz);
        Field(TEXT("Prediction horizon (s)"), .1, 2, &FBoingVisualizationProfile::PredictionSeconds);
        Field(TEXT("Vector scale"), .1, 5, &FBoingVisualizationProfile::VectorScale);
        Field(TEXT("Line width"), 1, 8, &FBoingVisualizationProfile::LineWidth);
        Field(TEXT("Contact lifetime (s)"), .1, 3, &FBoingVisualizationProfile::MarkerSeconds);
        VisualizationColor(TEXT("Trail color"), &FBoingVisualizationProfile::HistoryColor);
        VisualizationColor(TEXT("Prediction color"), &FBoingVisualizationProfile::PredictionColor);
        VisualizationColor(TEXT("Velocity color"), &FBoingVisualizationProfile::VelocityColor);
        VisualizationColor(TEXT("Angular color"), &FBoingVisualizationProfile::SpinColor);
        VisualizationColor(TEXT("Gravity color"), &FBoingVisualizationProfile::GravityColor);
        VisualizationColor(TEXT("Normal color"), &FBoingVisualizationProfile::NormalColor);
        VisualizationColor(TEXT("Impulse color"), &FBoingVisualizationProfile::ImpulseColor);
        VisualizationColor(TEXT("Contact color"), &FBoingVisualizationProfile::ContactColor);
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Clear visualization history"), [this] {
            Owner->ClearVisualizationHistory();
        })];
    }

    /** Show a ball identity independently of its display name and list index. */
    FText VisualizationBallLabel(const FString& Id) const
    {
        if (Id.IsEmpty()) return Label(TEXT("All balls"));
        for (const auto& Ball : Owner->GetVisualizationBalls())
            if (Ball.Key == Id) return FText::FromString(Ball.Value);
        return Label(TEXT("Selected ball unavailable"));
    }

    /** Show and edit the working impact map, response and per-ball inheritance. */
    void AudioControls()
    {
        using namespace Boing;
        PresentationPreset(TEXT("Audio profile"), TEXT("audio"));
        const auto Banks = [] {
            TArray<FString> Values;
            for (int32 Index = 0; Index < static_cast<int32>(AudioBank::Count); ++Index)
                Values.Add(LexToString(Index));
            return Values;
        };
        const auto BankCaption = [](const FString& Id) {
            return Label(AudioProfiles::BankName(static_cast<AudioBank>(FCString::Atoi(*Id))));
        };
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const AudioImpact Impact = static_cast<AudioImpact>(Index);
            PresentationChoice(AudioProfiles::ImpactName(Impact), Banks, BankCaption, [this, Index] {
                return Label(AudioProfiles::BankName(Owner->GetPresets().Working.AudioProfile.Sounds[Index]));
            }, [this, Index](const FString& Id) {
                EditPresentation([&](auto& Value) {
                    Value.AudioProfile.Sounds[Index] = static_cast<AudioBank>(FCString::Atoi(*Id)); return true;
                });
            });
            Body->AddSlot().AutoHeight().Padding(0, 3)
                [ActionButton(FText::FromString(FString(TEXT("Test ")) + AudioProfiles::ImpactName(Impact)), [this, Impact] {
                    Feedback = Label(Owner->TestImpactAudio(Impact) ? TEXT("Playing the selected impact.")
                        : TEXT("No audible preview. Check the sound, mute and levels."));
                }, Label(TEXT("Preview the current demonstration audio profile.")), true)];
        }

        const auto Field = [this](const TCHAR* Name, double Low, double High, auto Member) {
            PresentationNumber(Name, Low, High,
                [this, Member] { return double(Owner->GetPresets().Working.AudioProfile.*Member); },
                [this, Member](double Number) {
                    using ValueType = std::remove_reference_t<decltype(Owner->GetPresets().Working.AudioProfile.*Member)>;
                    return EditPresentation([&](auto& Value) {
                        if constexpr (std::is_integral_v<ValueType>)
                            if (FMath::FloorToDouble(Number) != Number) return false;
                        Value.AudioProfile.*Member = static_cast<ValueType>(Number);
                        return Value.AudioProfile.IsValid();
                    });
                });
        };
        Field(TEXT("Pitch multiplier"), .5, 2, &AudioProfile::Pitch);
        Field(TEXT("Pitch variation"), 0, .5, &AudioProfile::PitchVariation);
        Field(TEXT("Unattenuated distance (cm)"), 0, 50000, &AudioProfile::InnerRadius);
        Field(TEXT("Falloff distance (cm)"), 1, 50000, &AudioProfile::Falloff);
        Field(TEXT("Minimum impact (cm/s)"), 0, 20000, &AudioProfile::Threshold);
        Field(TEXT("Full impact gain (cm/s)"), 1, 50000, &AudioProfile::FullSpeed);
        Field(TEXT("Concurrent voices"), 1, 12, &AudioProfile::Voices);
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Restore audio defaults"), [this] {
            if (EditPresentation([](auto& Value) { Value.Settings.Audio = {}; Value.AudioProfile = {}; return true; }))
            {
                DraftMaster = Owner->GetPreferences().Audio.Master;
                DraftBounce = Owner->GetPreferences().Audio.Bounce;
            }
        })];

        PresentationChoice(TEXT("Override target"), [this] {
            TArray<FString> Ids{FString{}};
            for (const auto& Ball : Owner->GetVisualizationBalls()) Ids.Add(Ball.Key);
            return Ids;
        }, [this](const FString& Id) { return AudioTargetCaption(Id); },
        [this] { return AudioTargetCaption(AudioBallSelection); },
        [this](const FString& Id) { AudioBallSelection = Id; });
        PresentationChoice(TEXT("Assign override"), [this] {
            TArray<FString> Ids{FString{}};
            Ids.Append(FBoingPresetLibrary::FactoryIds(TEXT("audio")));
            for (const auto& Record : Owner->GetPresets().Records) if (Record.Category == TEXT("audio")) Ids.Add(Record.Id);
            return Ids;
        }, [this](const FString& Id) {
            FBoingPresetRecord Record;
            return Id.IsEmpty() ? Label(TEXT("Inherit")) : Owner->GetPresets().Find(Id, Record)
                ? FText::FromString(Record.Name) : Label(TEXT("Unavailable"));
        }, [this] { return AudioOverrideCaption(); }, [this](const FString& Id) {
            EditPresentation([&](auto& Value) {
                if (AudioBallSelection.IsEmpty() || AudioBallSelection == TEXT("original-single"))
                {
                    Value.Ball.AudioId = Id;
                    Value.Ball.AudioOverride.Reset();
                    return true;
                }
                uint64 RowId = 0;
                if (!LexTryParseString(RowId, *AudioBallSelection)) return false;
                auto* Row = Value.BallSet.Instances.FindByPredicate([RowId](const auto& Item) { return Item.Id == RowId; });
                if (!Row) return false;
                Row->AudioId = Id;
                if (Id.IsEmpty() && Row->EmbeddedBall.IsSet())
                {
                    Row->EmbeddedBall->AudioId.Reset();
                    Row->EmbeddedBall->AudioOverride.Reset();
                }
                return true;
            });
        });
    }

    /** The Ball definition is editable independently of individual Ball Set overrides. */
    FText AudioTargetCaption(const FString& Id) const
    {
        return Id.IsEmpty() ? Label(TEXT("Ball definition")) : VisualizationBallLabel(Id);
    }

    /** Report whether the current source is linked, captured in a snapshot, or inherited. */
    FText AudioOverrideCaption() const
    {
        const auto& Working = Owner->GetPresets().Working;
        FString Id;
        bool bEmbedded = false;
        if (AudioBallSelection.IsEmpty() || AudioBallSelection == TEXT("original-single"))
        {
            Id = Working.Ball.AudioId;
            bEmbedded = Working.Ball.AudioOverride.IsSet();
        }
        else
        {
            uint64 RowId = 0;
            if (!LexTryParseString(RowId, *AudioBallSelection)) return Label(TEXT("Unavailable"));
            const auto* Row = Working.BallSet.Instances.FindByPredicate([RowId](const auto& Item) { return Item.Id == RowId; });
            if (!Row) return Label(TEXT("Unavailable"));
            Id = Row->AudioId;
            bEmbedded = Row->EmbeddedBall.IsSet() && Row->EmbeddedBall->AudioOverride.IsSet();
            if (Id.IsEmpty() && !bEmbedded) return Label(TEXT("Inherit Ball definition"));
        }
        FBoingPresetRecord Record;
        if (!Id.IsEmpty() && Owner->GetPresets().Find(Id, Record)) return FText::FromString(Record.Name);
        return bEmbedded ? Label(TEXT("Embedded profile")) : Label(TEXT("Inherit demonstration"));
    }

    /** Build a static-caption action through the same sizing policy. */
    TSharedRef<SWidget> Button(const TCHAR* Text, TFunction<void()> Action, const TCHAR* Help = TEXT(""))
    {
        return ActionButton(Label(Text), MoveTemp(Action), Label(Help));
    }

    /** Block changes to the measured trial or to a scene awaiting display confirmation. */
    bool CanEditConfiguration() const
    {
        return !Owner->IsScreensaverActive() && !Owner->GetBenchmark().IsActive() && !Owner->GetDisplay().IsPending();
    }

    /** Replace a display preview prompt with its actual outcome when the deadline has elapsed. */
    FText CurrentFeedback() const
    {
        const auto& Display = Owner->GetDisplay();
        if (!DisplayPreviewNotice.IsEmpty() && Feedback.EqualTo(DisplayPreviewNotice)
            && !Display.IsPending() && !Display.Message.IsEmpty())
            return FText::FromString(Display.Message);
        return Feedback;
    }

    /** Keep the expiry and rollback banner associated with the action which started it. */
    void RememberDisplayPreview()
    {
        if (Owner->GetDisplay().IsPending()) DisplayPreviewNotice = Feedback;
    }

    /** Match the active named demonstration while describing an unnamed working copy honestly. */
    FString DemonstrationName() const
    {
        FBoingPresetRecord Record;
        return Owner->GetPresets().Find(ActiveDemoId, Record) ? Record.Name : FString(TEXT("Working demonstration"));
    }

    /** Configure a local output directory without adding host paths to reusable presets. */
    TSharedRef<SEditableTextBox> OutputPath(const TCHAR* Hint)
    {
        return SNew(SEditableTextBox).Padding(FMargin(6, 6)).HintText(Label(Hint));
    }

    /** Share the panel and keybinding request path, including validation feedback. */
    void TakeScreenshot()
    {
        auto Options = CaptureOptions;
        Options.OutputDirectory = ScreenshotPath->GetText().ToString().TrimStartAndEnd();
        FString Error;
        if (!Owner->CaptureScreenshot(Options, DemonstrationName(), Error))
            Feedback = FText::FromString(Error);
    }

    /** Present independent benchmark and screenshot operation controls. */
    void BuildRuntimeTools()
    {
        Section(TEXT("Benchmarks"), true, true, true);
        PresentationChoice(TEXT("Trial profile"), [] {
            TArray<FString> Choices;
            for (int32 Index = 0; Index <= static_cast<int32>(EBoingBenchmarkProfile::Current); ++Index)
                Choices.Add(LexToString(Index));
            return Choices;
        }, [](const FString& Id) {
            return Label(FBoingBenchmark::ProfileName(static_cast<EBoingBenchmarkProfile>(FCString::Atoi(*Id))));
        }, [this] { return Label(FBoingBenchmark::ProfileName(BenchmarkProfile)); },
        [this](const FString& Id) {
            if (!CanEditConfiguration()) return;
            BenchmarkProfile = static_cast<EBoingBenchmarkProfile>(FCString::Atoi(*Id));
            BenchmarkSeconds = FBoingBenchmark::DefaultSeconds(BenchmarkProfile);
            if (BenchmarkProfile == EBoingBenchmarkProfile::Audio) bBenchmarkFixed = false;
        });
        PresentationNumber(TEXT("Seconds per trial"), 1, 300, [this] { return BenchmarkSeconds; },
            [this](double Value) { BenchmarkSeconds = Value; return true; });
        ToolToggle(TEXT("Fixed initial pose"), bBenchmarkFixed);
        Body->AddSlot().AutoHeight().Padding(0, 5)[SNew(STextBlock).AutoWrapText(true)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12))
            .Text_Lambda([this] { return Label(BenchmarkDescription(BenchmarkProfile)); })];
        Body->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[SNew(STextBlock).AutoWrapText(true)
            .Text(Label(TEXT("Each trial settles for 3 seconds before measuring. Moving trials start at the configured initial pose. Your camera and motion are restored when the benchmark ends.")))];
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
            [ActionButton(Label(TEXT("Start benchmark")), [this] {
                if (HasDraft())
                {
                    Feedback = Label(TEXT("Apply or discard pending edits before starting a benchmark."));
                    return;
                }
                FString Error;
                if (!Owner->StartBenchmark(BenchmarkProfile, BenchmarkSeconds, bBenchmarkFixed, DemonstrationName(), Error))
                    Feedback = FText::FromString(Error);
            }, FText::GetEmpty(), TAttribute<bool>::CreateLambda([this] { return CanEditConfiguration(); }))]
            + SHorizontalBox::Slot().AutoWidth()
            [ActionButton(Label(TEXT("Cancel")), [this] { Owner->CancelBenchmark(); }, FText::GetEmpty(),
                TAttribute<bool>::CreateLambda([this] { return Owner->GetBenchmark().IsActive(); }))]];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true)
            .Text_Lambda([this] { return Owner->GetBenchmark().Status(); })];
        BenchmarkPath = OutputPath(TEXT("Optional benchmark output folder"));
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(SBox).MinDesiredHeight(34)[BenchmarkPath.ToSharedRef()]];
        for (const bool bJson : {true, false})
            Body->AddSlot().AutoHeight().Padding(0, 3)[ActionButton(
                Label(bJson ? TEXT("Export benchmark JSON") : TEXT("Export benchmark CSV")), [this, bJson] {
                    FString Path, Error;
                    const bool bSaved = Owner->GetBenchmark().Export(BenchmarkPath->GetText().ToString().TrimStartAndEnd(), bJson, Path, Error);
                    Feedback = FText::FromString(bSaved ? TEXT("Saved benchmark: ") + Path : Error);
                }, FText::GetEmpty(), TAttribute<bool>::CreateLambda([this] { return Owner->GetBenchmark().IsExportAvailable(); }))];

        Section(TEXT("Screenshots"));
        ScreenshotPath = OutputPath(TEXT("Optional screenshot output folder"));
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(SBox).MinDesiredHeight(34)[ScreenshotPath.ToSharedRef()]];
        ToolToggle(TEXT("Include visible interface and overlays"), CaptureOptions.bIncludeInterface);
        ToolToggle(TEXT("Include demonstration in filename"), CaptureOptions.bIncludeDemonstrationName);
        ToolToggle(TEXT("Write JSON metadata"), CaptureOptions.bWriteMetadata);
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Capture native PNG"), [this] { TakeScreenshot(); },
            TEXT("Capture the game viewport. The screenshot shortcut defaults to F12 and can be remapped under Keyboard."))];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true)
            .Text_Lambda([this] { return Owner->GetScreenshot().IsPending() ? FText::GetEmpty()
                : FText::FromString(Owner->GetScreenshot().GetStatus()); })];
        BuildDisplayTools();
    }

    /** Bind a checkbox to an interface-local option. */
    void ToolToggle(const TCHAR* Name, bool& Value)
    {
        bool* OptionValue = &Value;
        Body->AddSlot().AutoHeight().Padding(0, 3)[SNew(SBox).MinDesiredHeight(34)[SNew(SCheckBox)
            .IsChecked_Lambda([OptionValue] { return *OptionValue ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([OptionValue](ECheckBoxState State) { *OptionValue = State == ECheckBoxState::Checked; })
            [SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)]]];
    }

    /** Read a draft without turning a field refresh into a new edit. */
    const FBoingDisplayProfile& ReadDisplay() const
    {
        return DisplayDraft ? *DisplayDraft : Owner->GetPresets().Working.Display;
    }

    /** Stage a display edit; the separate Apply button starts the confirmation flow. */
    void EditDisplay(TFunctionRef<void(FBoingDisplayProfile&)> Edit)
    {
        if (!CanEditConfiguration()) return;
        auto Candidate = ReadDisplay();
        Edit(Candidate);
        DisplayDraft = MoveTemp(Candidate);
    }

    /** Keep an accepted display edit or a complete presentation that was waiting on it. */
    void KeepDisplayChanges()
    {
        if (Owner->KeepDisplay())
        {
            // A temporary screensaver preview must not refresh ordinary form values.
            if (Owner->IsScreensaverActive()) return;
            FBoingPresetRecord Record;
            if (Owner->GetPresets().Find(PendingDisplayPreset, Record))
            {
                if (Record.Category == TEXT("demonstration")) ActiveDemoId = Record.Id;
                ActivePresetId = FBoingPresetLibrary::FactoryIds(Record.Category).Contains(Record.Id) ? FString() : Record.Id;
                LoadedWorking = Owner->GetPresets().Working;
            }
            DisplayDraft.Reset();
            RefreshFields();
            Feedback = Label(TEXT("Display changes kept."));
        }
        else Feedback = FText::FromString(Owner->GetPresets().Message);
        PendingDisplayPreset.Reset();
    }

    /** Stage locally discovered window and raster modes through a portable Display profile. */
    void BuildDisplayTools()
    {
        Section(TEXT("Display"));
        PresentationPreset(TEXT("Display preset"), TEXT("display"));
        static const TArray<FString> Modes{TEXT("Unchanged"), TEXT("Windowed"), TEXT("Borderless"), TEXT("Fullscreen")};
        static const TArray<FString> Aspects{TEXT("Use camera aspect"), TEXT("Native"), TEXT("4:3 presentation")};
        auto LabeledChoice = [this](const TCHAR* Caption, const TArray<FString>& Names,
            TFunction<int32()> Read, TFunction<void(int32)> Write) {
            PresentationChoice(Caption, [Names] { return Names; },
                [](const FString& Item) { return FText::FromString(Item); },
                [Names, Read] { return FText::FromString(Names[Read()]); },
                [Names, Write](const FString& Item) { Write(Names.IndexOfByKey(Item)); });
        };
        LabeledChoice(TEXT("Window mode"), Modes, [this] { return static_cast<int32>(ReadDisplay().Mode); },
            [this](int32 Choice) { EditDisplay([Choice](auto& P) { P.Mode = static_cast<EBoingDisplayMode>(Choice); }); });
        PresentationChoice(TEXT("Monitor"), [this] {
            DisplayMonitors = Boing::Display::Discover();
            TArray<FString> Choices{FString()};
            for (const auto& Monitor : DisplayMonitors) Choices.Add(Monitor.Id);
            return Choices;
        }, [this](const FString& Id) { return MonitorCaption(Id); },
        [this] { return MonitorCaption(ReadDisplay().MonitorId); },
        [this](const FString& Id) { EditDisplay([&Id](auto& P) { P.MonitorId = Id; }); });
        PresentationChoice(TEXT("Physical output resolution"), [this] {
            DisplayMonitors = Boing::Display::Discover();
            const auto* Monitor = DisplayMonitors.FindByPredicate([this](const auto& Item) {
                return ReadDisplay().MonitorId.IsEmpty() ? Item.bPrimary : Item.Id == ReadDisplay().MonitorId;
            });
            TArray<FString> Choices{ResolutionCaption(FIntPoint::ZeroValue)};
            if (Monitor)
            {
                Choices.AddUnique(ResolutionCaption(Monitor->Desktop));
                for (FIntPoint Mode : Monitor->Fullscreen)
                    if (ReadDisplay().Mode != EBoingDisplayMode::Windowed
                        || (Mode.X <= Monitor->WorkArea.X && Mode.Y <= Monitor->WorkArea.Y))
                        Choices.AddUnique(ResolutionCaption(Mode));
            }
            return Choices;
        }, [](const FString& Name) { return FText::FromString(Name); },
        [this] { return FText::FromString(ResolutionCaption(ReadDisplay().Resolution)); },
        [this](const FString& Size) {
            FString Width, Height;
            FIntPoint Resolution = FIntPoint::ZeroValue;
            if (Size.Split(TEXT(" x "), &Width, &Height))
                Resolution = {FCString::Atoi(*Width), FCString::Atoi(*Height)};
            EditDisplay([Resolution](auto& P) { P.Resolution = Resolution; });
        });
        LabeledChoice(TEXT("VSync"), {TEXT("Inherited"), TEXT("Off"), TEXT("On")},
            [this] { return ReadDisplay().VSync + 1; },
            [this](int32 Choice) { EditDisplay([Choice](auto& P) { P.VSync = Choice - 1; }); });
        PresentationNumber(TEXT("FPS limit (-1 inherited, 0 uncapped)"), -1, 1000,
            [this] { return ReadDisplay().FrameLimit; }, [this](double Value) {
                if (Value != -1 && Value != 0 && Value < 15)
                {
                    Feedback = Label(TEXT("Enter -1, 0, or a limit of 15 to 1000 FPS."));
                    return false;
                }
                EditDisplay([Value](auto& P) { P.FrameLimit = Value; }); return true;
            });
        PresentationNumber(TEXT("Internal resolution % (0 inherited, 50 to 100)"), 0, 100,
            [this] { return ReadDisplay().RenderScale; }, [this](double Value) {
                if (Value != 0 && Value < 50) { Feedback = Label(TEXT("Enter 0 or 50 to 100 percent.")); return false; }
                EditDisplay([Value](auto& P) { P.RenderScale = Value; }); return true;
            });
        LabeledChoice(TEXT("Aspect"), Aspects, [this] { return static_cast<int32>(ReadDisplay().Aspect); },
            [this](int32 Choice) { EditDisplay([Choice](auto& P) { P.Aspect = static_cast<EBoingDisplayAspect>(Choice); }); });
        Body->AddSlot().AutoHeight().Padding(0, 4)
            [SNew(STextBlock).AutoWrapText(true).Text(Label(
                TEXT("Internal resolution scales scene rendering only. The viewport and PNG use physical pixels. The editor owns physical display modes during PIE.")))];
        Body->AddSlot().AutoHeight().Padding(0, 3)[Button(TEXT("Apply display changes"), [this] {
            PendingDisplayPreset.Reset();
            if (DisplayDraft && Owner->ApplyDisplay(*DisplayDraft)) DisplayDraft.Reset();
            Feedback = FText::FromString(DisplayDraft ? Owner->GetPresets().Message : Owner->GetDisplay().Message);
            RememberDisplayPreview();
        })];
        Body->AddSlot().AutoHeight().Padding(0, 3)[Button(TEXT("Discard display draft"), [this] { DisplayDraft.Reset(); })];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true)
            .Text_Lambda([this] { return FText::FromString(Owner->GetDisplay().Message); })];
    }

    /** Display an inherited resolution or an exact native pixel pair. */
    static FString ResolutionCaption(FIntPoint Size)
    {
        return Size == FIntPoint::ZeroValue ? FString(TEXT("Default / desktop"))
            : FString::Printf(TEXT("%d x %d"), Size.X, Size.Y);
    }

    /** Describe the machine's monitor while leaving disconnected saved identifiers intact. */
    FText MonitorCaption(const FString& Id) const
    {
        if (Id.IsEmpty()) return Label(TEXT("Automatic"));
        const auto* Monitor = DisplayMonitors.FindByPredicate([&Id](const auto& Item) { return Item.Id == Id; });
        return FText::FromString(Monitor ? Monitor->Name : TEXT("Requested monitor"));
    }

    /** Explain only what the selected benchmark measures. Trial settings are shown separately. */
    static const TCHAR* BenchmarkDescription(EBoingBenchmarkProfile Profile)
    {
        switch (Profile)
        {
        case EBoingBenchmarkProfile::Quick:
            return TEXT("A short frame-time check of the current scene.");
        case EBoingBenchmarkProfile::Standard:
            return TEXT("A longer sample of the current scene for routine comparisons.");
        case EBoingBenchmarkProfile::Extended:
            return TEXT("A sustained sample of the current scene to expose occasional slow frames.");
        case EBoingBenchmarkProfile::MultiBall:
            return TEXT("Compare performance as the number of balls increases.");
        case EBoingBenchmarkProfile::Graphics:
            return TEXT("Compare Low, Medium, High, and Ultra in the same scene.");
        case EBoingBenchmarkProfile::Audio:
            return TEXT("Compare the current scene with collision audio enabled and disabled.");
        case EBoingBenchmarkProfile::Current:
            return TEXT("Measure the active demonstration with its current settings.");
        }
        return TEXT("");
    }

    /** Build a keyboard-accessible index that jumps to the original widgets and preserves drafts. */
    TSharedRef<SWidget> CategoryMenu()
    {
        FMenuBuilder Menu(true, nullptr);
        for (int32 Index = 0; Index < Categories.Num(); ++Index)
        {
            Menu.AddMenuEntry(Label(*Categories[Index].Name), FText::GetEmpty(), FSlateIcon(),
                FUIAction(FExecuteAction::CreateLambda([this, Index] {
                    const FCategory& Target = Categories[Index];
                    if (Target.Area) Target.Area->SetExpanded(true);
                    CategoryScroll->ScrollDescendantIntoView(Target.Anchor, false, EDescendantScrollDestination::TopOrLeft);
                })));
        }
        return Menu.MakeWidget();
    }

    /** Start one independently collapsible category and register its navigation anchor. */
    void Section(const TCHAR* Text, bool bCollapsed = true, TAttribute<bool> Enabled = true, bool bRuntimeTools = false)
    {
        Body = SNew(SVerticalBox).IsEnabled_Lambda([this, Enabled, bRuntimeTools] {
            return Enabled.Get() && (bRuntimeTools || CanEditConfiguration());
        });
        auto Area = SNew(SExpandableArea).AreaTitle(Label(Text)).InitiallyCollapsed(bCollapsed)
            .HeaderPadding(FMargin(7, 8)).Padding(FMargin(6, 4))
            .BodyContent()[Body.ToSharedRef()];
        Sections->AddSlot().AutoHeight().Padding(0, 0, 0, 5)[Area];
        Categories.Emplace(Text, Area, Area);
    }

    /** Describe the actual mapped changes and authored Ultra restore. */
    static FText QualityHelp(EBoingQuality Quality)
    {
        return FBoingRenderProfile::Describe(Quality);
    }

    /** Preserve camera selection in the applied working configuration. */
    bool HasDraft() const
    {
        const auto& Current = Owner->GetPreferences();
        if (ScreensaverEditor && ScreensaverEditor->HasDraft()) return true;
        if (DisplayDraft && *DisplayDraft != Owner->GetPresets().Working.Display) return true;
        if (AppearanceChanged(true) || AppearanceChanged(false) || BallSetChanged() || SceneEditor->HasDraft() || (CameraEditor && CameraEditor->HasDraft())) return true;
        if (DraftScale != Current.Scale || DraftOpacity != Current.Opacity || DraftMaster != Current.Audio.Master
            || DraftBounce != Current.Audio.Bounce || RotationBox->IsChecked() != Current.Physics.Rotation)
            return true;
        int32 Index = 0;
        for (const auto& FieldWidget : PhysicsFields)
            if (FieldWidget->GetText().ToString() != FieldBaseline[Index++]) return true;
        for (const auto& FieldWidget : KeyFields)
            if (FieldWidget->GetText().ToString() != FieldBaseline[Index++]) return true;
        return false;
    }

    /** Parent the modal to the game window even when the controls are collapsed. */
    TSharedRef<SWidget> DialogParent()
    {
        if (const auto* Viewport = Owner->GetWorld()->GetGameViewport(); Viewport && Viewport->GetWindow())
            return Viewport->GetWindow().ToSharedRef();
        return AsShared();
    }

    /** Separate applied working edits from the draft fields that have never been committed. */
    bool WorkingChanged() const
    {
        const auto& Value = Owner->GetPresets().Working;
        return Value.EffectiveCamera() != LoadedWorking.EffectiveCamera() || Value.Settings.Encode() != LoadedWorking.Settings.Encode()
            || Value.Ball != LoadedWorking.Ball || Value.Material != LoadedWorking.Material
            || Value.BallSet != LoadedWorking.BallSet || Value.Room != LoadedWorking.Room
            || Value.RoomMaterial != LoadedWorking.RoomMaterial || Value.Surfaces != LoadedWorking.Surfaces
            || Value.Lighting != LoadedWorking.Lighting || Value.Visualization != LoadedWorking.Visualization
            || Value.AudioProfile != LoadedWorking.AudioProfile || Value.Display != LoadedWorking.Display;
    }

    /** Apply every edited field through one validated preference transaction. */
    bool ApplyDraft()
    {
        if (!HasDraft()) return true;
        if (ScreensaverEditor && ScreensaverEditor->HasDraft() && !ScreensaverEditor->ApplyDraft()) return false;
        FBoingDemoSettings Next = Owner->GetPreferences();
        bool bPhysics = RotationBox->IsChecked() != Next.Physics.Rotation;
        for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
            bPhysics |= PhysicsFields[Index]->GetText().ToString() != FieldBaseline[Index];
        if (bPhysics && !ReadPhysics(Next.Physics)) return false;
        for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
        {
            const FString Key = KeyFields[Index]->GetText().ToString().TrimStartAndEnd();
            Next.Keys[Index] = Key.Len() <= 64 ? FKey(FName(*Key)) : FKey{};
        }
        Next.Scale = DraftScale;
        Next.Opacity = DraftOpacity;
        Next.Audio.Master = DraftMaster;
        Next.Audio.Bounce = DraftBounce;
        auto Working = Owner->GetPresets().Working;
        Working.Settings = Next;
        if (DisplayDraft) Working.Display = *DisplayDraft;
        const bool bBall = AppearanceChanged(true);
        const bool bSet = BallSetChanged();
        if (!ReadAppearance(Working, true) || !ReadAppearance(Working, false)) return false;
        if (bSet && !ReadBallSet(Working.BallSet)) return false;
        if (SceneEditor->HasDraft() && !SceneEditor->ReadDraft(Working, Working))
        {
            Feedback = Label(TEXT("Check the room, surface and lighting draft fields."));
            return false;
        }
        if (CameraEditor && !CameraEditor->ReadDraft(Working))
        {
            Feedback = Label(TEXT("Check the camera draft fields."));
            return false;
        }
        if (!Owner->ApplyConfiguration(Working, bPhysics || bBall || bSet))
        {
            Feedback = Next.IsValid() ? FText::FromString(Owner->GetPresets().Message)
                : Label(TEXT("Cannot apply. Check the physics, levels, interface values and unique shortcuts."));
            RememberDisplayPreview();
            return false;
        }
        DisplayDraft.Reset();
        RefreshFields();
        Feedback = Label(TEXT("Drafts applied to working configuration."));
        return true;
    }

    /** Remember only the exact operation the user was asked to confirm. */
    bool Confirm(const FString& Operation, const TCHAR* Explanation)
    {
        if (Pending == Operation)
        {
            Pending.Reset();
            return true;
        }
        Pending = Operation;
        Feedback = Label(Explanation);
        return false;
    }

    /** Apply an already validated preset through the world subsystem. */
    void LoadPreset(const FString& Id)
    {
        auto& Library = Owner->GetPresets();
        FBoingPresetRecord Record;
        FBoingPresetValue Value;
        if (!Library.Find(Id, Record) || !Library.Resolve(Id, Value))
        {
            Feedback = Label(TEXT("Choose an available preset."));
            return;
        }
        const bool bDraft = HasDraft();
        const bool bChanged = WorkingChanged();
        if (FBoingPresetLibrary::NeedsConfirmation(bDraft, bChanged, false))
        {
            using Boing::PresetDialogs::EDraftChoice;
            const auto Decision = Boing::PresetDialogs::ReviewDraft(DialogParent(), bDraft, bChanged, false);
            if (Decision == EDraftChoice::Cancel) return;
            if (Decision == EDraftChoice::Apply)
            {
                if (ApplyDraft()) Feedback = Label(TEXT("Working configuration retained. Save a named snapshot to reuse it."));
                return;
            }
        }
        const bool bReset = Record.Category == TEXT("demonstration") || Record.Category == TEXT("physics")
            || Record.Category == TEXT("ball") || Record.Category == TEXT("ball-set");
        const bool bLoaded = Record.Category == TEXT("ball-set")
            ? Owner->ApplyBallSetPreset(Id) : Owner->ApplyConfiguration(Value, bReset, Record.Category == TEXT("camera")
                || Record.Category == TEXT("demonstration"));
        if (bLoaded)
        {
            if (ScreensaverEditor) ScreensaverEditor->DiscardDraft();
            DisplayDraft.Reset();
            // A component load can leave edits from other categories in the working configuration.
            if (!bChanged || Record.Category == TEXT("demonstration")) LoadedWorking = Library.Working;
            if (Record.Category == TEXT("demonstration") || !bChanged)
                ActivePresetId = FBoingPresetLibrary::FactoryIds(Record.Category).Contains(Id) ? FString() : Id;
            if (Record.Category == TEXT("demonstration")) ActiveDemoId = Id;
            RefreshFields();
            Feedback = FText::FromString(TEXT("Loaded ") + Record.Name);
        }
        else
        {
            if (Owner->GetDisplay().IsPending()) PendingDisplayPreset = Id;
            Feedback = FText::FromString(Library.Message);
            RememberDisplayPreview();
        }
        Pending.Reset();
    }

    /** Rebuild the name selector using IDs so renaming leaves selection stable. */
    void RefreshPresets()
    {
        PresetIds.Reset();
        for (const auto& Id : FBoingPresetLibrary::FactoryIds(PresetCategory))
            PresetIds.Add(MakeShared<FString>(Id));
        for (const auto& Item : Owner->GetPresets().Records)
            if (Item.Category == PresetCategory) PresetIds.Add(MakeShared<FString>(Item.Id));
        const auto* Match = PresetIds.FindByPredicate([this](const auto& Id) { return *Id == PresetId; });
        auto Selection = Match ? *Match : PresetIds[0];
        PresetId = *Selection;
        if (PresetPicker)
        {
            PresetPicker->RefreshOptions();
            PresetPicker->SetSelectedItem(Selection);
        }
    }

    /** Show display names while the selection stores the immutable ID. */
    FText PresetCaption(const FString& Id) const
    {
        FBoingPresetRecord Record;
        const auto& Library = Owner->GetPresets();
        if (!Library.Find(Id, Record)) return Label(TEXT("Choose a preset"));
        FString Name = Record.Name;
        if (Id == Library.DefaultId(PresetCategory)) Name += TEXT(" (default)");
        if (!Record.Links.IsEmpty()) Name += TEXT(" (linked)");
        return FText::FromString(Name);
    }

    /** Report the transaction result and refresh selectors after changes. */
    void PresetFeedback()
    {
        Feedback = FText::FromString(Owner->GetPresets().Message);
        Pending.Reset();
        RefreshPresets();
        RefreshAppearancePresets();
        RefreshBallSetReferences();
    }

    /** Compose category, record and file operations for every runtime preset category. */
    void BuildPresets()
    {
        Section(TEXT("Presets"));
        for (const auto& Category : FBoingPresetLibrary::RuntimeCategories())
            PresetCategories.Add(MakeShared<FString>(Category));
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SNew(SComboBox<TSharedPtr<FString>>).OptionsSource(&PresetCategories).ContentPadding(FMargin(8, 6))
                .InitiallySelectedItem(PresetCategories.Last())
                .OnGenerateWidget_Lambda([](TSharedPtr<FString> Category) -> TSharedRef<SWidget> {
                    return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
                        [SNew(STextBlock).Text(CategoryCaption(*Category))];
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Category, ESelectInfo::Type) {
                    if (Category) { PresetCategory = *Category; Pending.Reset(); RefreshPresets(); }
                })[SNew(STextBlock).Text_Lambda([this] { return CategoryCaption(PresetCategory); })]]];
        RefreshPresets();
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(PresetPicker, SComboBox<TSharedPtr<FString>>).OptionsSource(&PresetIds).ContentPadding(FMargin(8, 6))
                .InitiallySelectedItem(PresetIds[0])
                .OnGenerateWidget_Lambda([this](TSharedPtr<FString> Id) -> TSharedRef<SWidget> {
                    return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
                        [SNew(STextBlock).Text(PresetCaption(*Id))];
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Id, ESelectInfo::Type) {
                    if (Id) { PresetId = *Id; Pending.Reset(); }
                })[SNew(STextBlock).Text_Lambda([this] { return PresetCaption(PresetId); })]]];
        auto LoadRow = SNew(SHorizontalBox);
        LoadRow->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[Button(TEXT("Load"), [this] { LoadPreset(PresetId); })];
        LoadRow->AddSlot().FillWidth(1)[Button(TEXT("Load default"), [this] {
            LoadPreset(Owner->GetPresets().DefaultId(PresetCategory));
        })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[LoadRow];
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(PresetName, SEditableTextBox).Padding(FMargin(6, 6)).HintText(Label(TEXT("New preset name")))]];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Save working as new"), [this] {
            if (HasDraft()) { Feedback = Label(TEXT("Apply the draft fields before saving a preset.")); return; }
            const FString Id = Owner->GetPresets().Create(PresetCategory, PresetName->GetText().ToString());
            if (!Id.IsEmpty())
            {
                PresetId = Id;
                if (PresetCategory == TEXT("demonstration"))
                {
                    LoadedWorking = Owner->GetPresets().Working;
                    ActivePresetId = Id;
                }
            }
            PresetFeedback();
        })];
        auto Composition = SNew(SVerticalBox).Visibility_Lambda([this] {
            return PresetCategory == TEXT("demonstration") ? EVisibility::Visible : EVisibility::Collapsed;
        });
        Composition->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Create linked"), [this] { ComposePreset(false); })];
        Composition->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Edit linked components"), [this] { ComposePreset(true); })];
        Composition->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Save linked demonstration settings"), [this] {
            if (HasDraft()) { Feedback = Label(TEXT("Apply draft fields first.")); return; }
            if (Owner->GetPresets().UpdateLinkedSettings(PresetId))
                Owner->GetPresets().Message = TEXT("Saved playback rate, interface and keyboard settings. Component links are unchanged.");
            PresetFeedback();
        }, TEXT("Save playback rate, interface settings and shortcuts. Linked categories keep their selected presets."))];
        Composition->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Make independent"), [this] {
            if (Boing::PresetDialogs::Confirm(DialogParent(), TEXT("Make demonstration independent"),
                TEXT("Save the effective values of this linked demonstration and sever its component links? Working edits remain separate.")))
            {
                Owner->GetPresets().MakeIndependent(PresetId);
                PresetFeedback();
            }
        })];
        Body->AddSlot().AutoHeight()[Composition];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Update from working"), [this] {
            auto& Library = Owner->GetPresets();
            if (HasDraft()) { Feedback = Label(TEXT("Apply the draft fields before updating a preset.")); return; }
            if (Library.References(PresetId) && !Confirm(TEXT("update:") + PresetId,
                TEXT("Other presets use this preset. Click Update again to apply the shared change."))) return;
            if (Library.Update(PresetId, true))
            {
                FBoingPresetRecord Updated;
                if (Library.Find(PresetId, Updated) && Updated.Category == TEXT("demonstration") && Updated.Links.IsEmpty())
                {
                    LoadedWorking = Library.Working;
                    ActivePresetId = PresetId;
                }
            }
            PresetFeedback();
        })];
        auto RenameRow = SNew(SHorizontalBox);
        RenameRow->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[Button(TEXT("Duplicate"), [this] {
            const FString Id = Owner->GetPresets().Duplicate(PresetId, PresetName->GetText().ToString());
            if (!Id.IsEmpty()) PresetId = Id;
            PresetFeedback();
        })];
        RenameRow->AddSlot().FillWidth(1)[Button(TEXT("Rename"), [this] {
            auto& Library = Owner->GetPresets();
            const FString Name = PresetName->GetText().ToString();
            if (Library.References(PresetId) && !Confirm(TEXT("rename:") + PresetId + TEXT(":") + Name,
                TEXT("This preset is shared by other presets. Click Rename again to confirm."))) return;
            Library.Rename(PresetId, Name, true); PresetFeedback();
        })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[RenameRow];
        auto DefaultRow = SNew(SHorizontalBox);
        DefaultRow->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[Button(TEXT("Set as default"), [this] {
            Owner->GetPresets().SetDefault(PresetCategory, PresetId); PresetFeedback();
        })];
        DefaultRow->AddSlot().FillWidth(1)[Button(TEXT("Delete"), [this] {
            if (!Confirm(TEXT("delete:") + PresetId, TEXT("Click Delete again to remove this unused custom preset."))) return;
            Owner->GetPresets().Remove(PresetId); PresetFeedback();
        })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[DefaultRow];
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(PresetPath, SEditableTextBox).Padding(FMargin(6, 6)).HintText(Label(TEXT("Full .json file path")))]];
        auto Files = SNew(SHorizontalBox);
        Files->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[Button(TEXT("Export preset"), [this] {
            Owner->GetPresets().Export(PresetId, PresetPath->GetText().ToString().TrimStartAndEnd()); PresetFeedback();
        })];
        Files->AddSlot().FillWidth(1)[Button(TEXT("Import preset"), [this] { ImportPreset(false); })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Files];
        auto LibraryFiles = SNew(SHorizontalBox);
        LibraryFiles->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[Button(TEXT("Export Library"), [this] {
            Owner->GetPresets().ExportLibrary(PresetPath->GetText().ToString().TrimStartAndEnd()); PresetFeedback();
        })];
        LibraryFiles->AddSlot().FillWidth(1)[Button(TEXT("Import Library"), [this] { ImportPreset(true); })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[LibraryFiles];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Button(TEXT("Export working configuration"), [this] {
            if (HasDraft()) { Feedback = Label(TEXT("Apply draft fields before exporting working values.")); return; }
            Owner->GetPresets().ExportWorking(PresetPath->GetText().ToString().TrimStartAndEnd()); PresetFeedback();
        })];
    }

    /** Import through the file transaction, leaving current simulation values in place. */
    void ImportPreset(bool bLibrary)
    {
        Owner->GetPresets().Message = TEXT("Import cancelled. No records changed.");
        Boing::PresetDialogs::Import(DialogParent(), Owner->GetPresets(), PresetPath->GetText().ToString().TrimStartAndEnd(), bLibrary);
        PresetFeedback();
    }

    /** Open component selection with stable IDs and the current applied values. */
    void ComposePreset(bool bEdit)
    {
        if (HasDraft()) { Feedback = Label(TEXT("Apply draft fields before composing a demonstration.")); return; }
        Owner->GetPresets().Message.Reset();
        const FString Id = Boing::PresetDialogs::Compose(DialogParent(), Owner->GetPresets(), bEdit ? PresetId : FString(),
            PresetName->GetText().ToString());
        if (!Id.IsEmpty()) PresetId = Id;
        PresetFeedback();
    }

    /** Install a single labeled numeric field. */
    void Field(const TCHAR* Name)
    {
        auto Row = SNew(SHorizontalBox);
        Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Name))];
        TSharedPtr<SEditableTextBox> Input;
        Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(100).MinDesiredHeight(34)
            [SAssignNew(Input, SEditableTextBox).Padding(FMargin(6, 6))]];
        PhysicsFields.Add(Input);
        Body->AddSlot().AutoHeight().Padding(0, 3)[Row];
    }

    /** Install three ordered numeric inputs for a Cartesian vector. */
    void VectorFields(const TCHAR* Name)
    {
        Body->AddSlot().AutoHeight().Padding(0, 5, 0, 3)[SNew(STextBlock).Text(Label(Name))];
        auto Row = SNew(SHorizontalBox);
        for (const TCHAR* Axis : {TEXT("X"), TEXT("Y"), TEXT("Z")})
        {
            TSharedPtr<SEditableTextBox> Input;
            Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 3, 0)
            [SNew(STextBlock).Text(Label(Axis))];
            Row->AddSlot().FillWidth(1).Padding(0, 0, 6, 0)[SNew(SBox).MinDesiredHeight(34)
                [SAssignNew(Input, SEditableTextBox).Padding(FMargin(5, 6))]];
            PhysicsFields.Add(Input);
        }
        Body->AddSlot().AutoHeight().Padding(0, 3)[Row];
    }

    /** Bind a checkbox to an immediate saved preference. */
    void Option(const TCHAR* Text, bool FBoingDemoSettings::* Member, const TCHAR* Help)
    {
        Body->AddSlot().AutoHeight().Padding(0, 3)
        [
            SNew(SCheckBox).ToolTipText(Label(Help))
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
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(STextBlock).Text_Lambda([Name, Value] {
            return FText::FromString(FString::Printf(TEXT("%s %.2f"), Name, *Value)); })];
        Body->AddSlot().AutoHeight().Padding(0, 3)
        [
            SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize(0.05f)
            .Value_Lambda([Value] { return static_cast<float>(*Value); })
            .OnValueChanged_Lambda([Value](float Next) { *Value = Next; })
        ];
    }

    /** Commit an immediate preference and tell the user whether it was accepted. */
    bool Change(TFunctionRef<void(FBoingDemoSettings&)> Edit)
    {
        FBoingDemoSettings Next = Owner->GetPreferences();
        Edit(Next);
        Pending.Reset();
        const bool bSaved = Owner->ApplyPreferences(Next, false);
        Feedback = bSaved ? Label(TEXT("Working configuration saved."))
            : FText::FromString(Next.IsValid() ? Owner->GetPresets().Message : TEXT("Invalid setting."));
        return bSaved;
    }

    /** Parse all eight draft numbers into the caller's candidate settings. */
    bool ReadPhysics(Boing::PhysicsOptions& Physics)
    {
        double V[8]{};
        for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
        {
            if (!FDefaultValueHelper::ParseDouble(PhysicsFields[Index]->GetText().ToString(), V[Index]))
            {
                Feedback = Label(TEXT("Enter finite numbers in all physics fields."));
                return false;
            }
        }
        Physics = {V[0], V[1], {V[2], V[3], V[4]}, {V[5], V[6], V[7]}, RotationBox->IsChecked()};
        return true;
    }

    /** Apply physics as a single saved change and reset the demonstration. */
    void ApplyPhysics()
    {
        auto Next = Owner->GetPreferences();
        if (!ReadPhysics(Next.Physics)) return;
        Pending.Reset();
        if (Owner->ApplyPreferences(Next, true))
        {
            for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
                FieldBaseline[Index] = PhysicsFields[Index]->GetText().ToString();
            Feedback = Label(TEXT("Physics saved and simulation reset."));
        }
        else Feedback = FText::FromString(Next.IsValid() ? Owner->GetPresets().Message
            : TEXT("Use gravity 0–5000, restitution 0–1, speed ±5000 cm/s and spin ±20 rad/s per axis."));
    }

    /** Fill editable controls with their actual current preferences. */
    void RefreshFields()
    {
        const auto& S = Owner->GetPreferences();
        const auto P = S.Physics;
        const double Values[] = {P.Gravity, P.Restitution, P.InitialVelocity.X, P.InitialVelocity.Y,
            P.InitialVelocity.Z, P.AngularVelocity.X, P.AngularVelocity.Y, P.AngularVelocity.Z};
        FieldBaseline.Reset();
        for (int32 Index = 0; Index < PhysicsFields.Num(); ++Index)
        {
            FieldBaseline.Add(FString::SanitizeFloat(Values[Index]));
            PhysicsFields[Index]->SetText(FText::FromString(FieldBaseline.Last()));
        }
        for (int32 Index = 0; Index < KeyFields.Num(); ++Index)
        {
            KeyFields[Index]->SetText(FText::FromName(S.Keys[Index].GetFName()));
            FieldBaseline.Add(KeyFields[Index]->GetText().ToString());
        }
        RotationBox->SetIsChecked(P.Rotation ? ECheckBoxState::Checked : ECheckBoxState::Unchecked);
        DraftScale = S.Scale;
        DraftOpacity = S.Opacity;
        DraftMaster = S.Audio.Master;
        DraftBounce = S.Audio.Bounce;
        if (CameraEditor) CameraEditor->ResetDraft();
        RefreshAppearance(true);
        RefreshAppearance(false);
        ResetBallSet();
        SceneEditor->ResetDraft();
    }

    /** Keep the selected identity when the presentation order changes. */
    FBoingBallInstance* SelectedBall()
    {
        return BallSetDraft.Instances.FindByPredicate([this](const auto& Ball) { return Ball.Id == SelectedBallId; });
    }

    /** Show the named instance and its place in the display list. */
    FText BallCaption(uint64 Id) const
    {
        const int32 Index = BallSetDraft.Instances.IndexOfByPredicate([Id](const auto& Ball) { return Ball.Id == Id; });
        if (Index == INDEX_NONE) return Label(TEXT("No instances"));
        const FString& Name = BallSetDraft.Instances[Index].Name;
        return FText::FromString(FString::Printf(TEXT("%d. %s"), Index + 1, Name.IsEmpty() ? TEXT("Unnamed ball") : *Name));
    }

    /** Show stable references with the current library names and flag missing draft references. */
    FText BallReferenceCaption(const FString& Id, bool bMaterial) const
    {
        if (Id == EmbeddedReference) return Label(TEXT("Independent snapshot"));
        if (Id.IsEmpty()) return Label(bMaterial ? TEXT("Inherit from Ball") : TEXT("Choose a Ball"));
        FBoingPresetRecord Record;
        return Owner->GetPresets().Find(Id, Record)
            ? FText::FromString(Record.Name) : Label(TEXT("Missing preset"));
    }

    /** Refresh the named Ball and Material choices after library or selection changes. */
    void RefreshBallSetReferences()
    {
        TGuardValue<bool> Guard(bRefreshingBallSet, true);
        const auto* Ball = SelectedBall();
        for (int32 Index = 0; Index < 2; ++Index)
        {
            if (!BallSetReferences[Index]) continue;
            const bool bMaterial = Index == 1;
            const FString Category = bMaterial ? TEXT("ball-material") : TEXT("ball");
            auto& Options = BallSetReferenceOptions[Index];
            Options.Reset();
            if (bMaterial) Options.Add(MakeShared<FString>());
            const bool bEmbedded = Ball && (bMaterial ? Ball->EmbeddedMaterial.IsSet() : Ball->EmbeddedBall.IsSet());
            if (bEmbedded) Options.Add(MakeShared<FString>(EmbeddedReference));
            for (const auto& Id : FBoingPresetLibrary::FactoryIds(Category))
                Options.Add(MakeShared<FString>(Id));
            for (const auto& Record : Owner->GetPresets().Records)
                if (Record.Category == Category) Options.Add(MakeShared<FString>(Record.Id));
            FString Selected;
            if (Ball) Selected = bMaterial ? Ball->MaterialId : Ball->BallId;
            if (bEmbedded) Selected = EmbeddedReference;
            const auto* Item = Options.FindByPredicate([&Selected](const auto& Option) { return *Option == Selected; });
            BallSetReferences[Index]->RefreshOptions();
            BallSetReferences[Index]->SetSelectedItem(Item ? *Item : TSharedPtr<FString>());
        }
    }

    /** Present a named component picker or an inherited Material for the selected instance. */
    void BallSetReference(const TSharedRef<SVerticalBox>& Editor, int32 Index, const TCHAR* Caption)
    {
        Editor->AddSlot().AutoHeight().Padding(0, 4, 0, 1)[SNew(STextBlock).Text(Label(Caption))];
        const bool bMaterial = Index == 1;
        Editor->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(BallSetReferences[Index], SComboBox<TSharedPtr<FString>>)
                .OptionsSource(&BallSetReferenceOptions[Index]).ContentPadding(FMargin(8, 6))
                .OnComboBoxOpening_Lambda([this] { RefreshBallSetReferences(); })
                .OnGenerateWidget_Lambda([this, bMaterial](TSharedPtr<FString> Id) -> TSharedRef<SWidget> {
                    return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
                        [SNew(STextBlock).Text(BallReferenceCaption(*Id, bMaterial))];
                })
                .OnSelectionChanged_Lambda([this, bMaterial](TSharedPtr<FString> Id, ESelectInfo::Type) {
                    if (bRefreshingBallSet || !Id || *Id == EmbeddedReference) return;
                    if (auto* Ball = SelectedBall())
                    {
                        if (bMaterial)
                        {
                            Ball->MaterialId = *Id;
                            Ball->EmbeddedMaterial.Reset();
                        }
                        else
                        {
                            Ball->BallId = *Id;
                            Ball->EmbeddedBall.Reset();
                        }
                    }
                })[SNew(STextBlock).Text_Lambda([this, bMaterial] {
                    const auto* Ball = SelectedBall();
                    if (!Ball) return FText::GetEmpty();
                    const bool bEmbedded = bMaterial ? Ball->EmbeddedMaterial.IsSet() : Ball->EmbeddedBall.IsSet();
                    if (bEmbedded) return BallReferenceCaption(EmbeddedReference, bMaterial);
                    return BallReferenceCaption(bMaterial ? Ball->MaterialId : Ball->BallId, bMaterial);
                })]]];
    }

    /** Format the existing optional override without converting inherited values into overrides. */
    static FString BallSetStoredNumber(const FBoingBallInstance& Ball, int32 Field)
    {
        if (Field < UE_ARRAY_COUNT(SetScalars))
        {
            const auto& Value = Ball.*SetScalars[Field].Member;
            return Value.IsSet() ? FString::SanitizeFloat(Value.GetValue()) : FString();
        }
        const int32 VectorField = Field - UE_ARRAY_COUNT(SetScalars);
        const auto& Value = Ball.*SetVectors[VectorField / 3].Member;
        return Value.IsSet() ? FString::SanitizeFloat(Value.GetValue()[VectorField % 3]) : FString();
    }

    /** Keep typed text with its instance until all rows can be parsed and committed together. */
    TSharedRef<SWidget> BallSetNumberField(const TCHAR* Hint)
    {
        const int32 Index = BallSetFields.Num();
        TSharedPtr<SEditableTextBox> Field;
        const auto Widget = SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(Field, SEditableTextBox).Padding(FMargin(5, 6)).HintText(Label(Hint))
                .OnTextChanged_Lambda([this, Index](const FText& Text) {
                    if (bRefreshingBallSet) return;
                    if (const auto* Ball = SelectedBall())
                    {
                        const FString Value = Text.ToString();
                        auto& Overrides = BallSetOverrides.FindOrAdd(Ball->Id);
                        if (Value == BallSetStoredNumber(*Ball, Index)) Overrides.Remove(Index);
                        else Overrides.Add(Index, Value);
                        if (Overrides.IsEmpty()) BallSetOverrides.Remove(Ball->Id);
                    }
                })];
        BallSetFields.Add(MoveTemp(Field));
        return Widget;
    }

    /** Refill a single selected row without discarding text typed into any other row. */
    void RefreshBallSetSelection()
    {
        TGuardValue<bool> Guard(bRefreshingBallSet, true);
        const auto* Ball = SelectedBall();
        BallSetName->SetText(FText::FromString(Ball ? Ball->Name : FString()));
        const auto* Overrides = Ball ? BallSetOverrides.Find(Ball->Id) : nullptr;
        for (int32 Index = 0; Index < BallSetFields.Num(); ++Index)
        {
            const auto* Override = Overrides ? Overrides->Find(Index) : nullptr;
            BallSetFields[Index]->SetText(FText::FromString(Override ? *Override : Ball ? BallSetStoredNumber(*Ball, Index) : FString()));
        }
        RefreshBallSetReferences();
    }

    /** Update the ordered picker, retaining the selection by instance ID when possible. */
    void RefreshBallSetList()
    {
        TGuardValue<bool> Guard(bRefreshingBallSet, true);
        BallSetIds.Reset();
        for (const auto& Ball : BallSetDraft.Instances)
            BallSetIds.Add(MakeShared<uint64>(Ball.Id));
        const auto* Match = BallSetIds.FindByPredicate([this](const auto& Id) { return *Id == SelectedBallId; });
        const auto Item = Match ? *Match : BallSetIds.IsEmpty() ? TSharedPtr<uint64>() : BallSetIds[0];
        SelectedBallId = Item ? *Item : 0;
        BallSetPicker->RefreshOptions();
        BallSetPicker->SetSelectedItem(Item);
        RefreshBallSetSelection();
    }

    /** Create a stable instance, copying any staged numeric text when duplicating. */
    void AddBallSetInstance(bool bDuplicate)
    {
        if (BallSetDraft.Instances.Num() >= FBoingBallSet::MaxBalls) return;
        const auto* Original = SelectedBall();
        if (bDuplicate && !Original) return;
        FBoingBallInstance New = bDuplicate ? *Original : FBoingBallInstance{};
        const auto Overrides = bDuplicate ? BallSetOverrides.FindRef(New.Id) : TMap<int32, FString>{};
        New.Id = BallSetDraft.NextId();
        if (New.Id == 0)
        {
            Feedback = Label(TEXT("No more instance IDs are available for this set."));
            return;
        }
        New.Name = FString::Printf(TEXT("Ball %llu"), static_cast<unsigned long long>(New.Id));
        for (int32 Suffix = 2; BallSetDraft.Instances.ContainsByPredicate([&New](const auto& Ball) {
            return Ball.Name.Equals(New.Name, ESearchCase::IgnoreCase);
        }); ++Suffix)
            New.Name = FString::Printf(TEXT("Ball %llu (%d)"), static_cast<unsigned long long>(New.Id), Suffix);
        if (!Overrides.IsEmpty()) BallSetOverrides.Add(New.Id, Overrides);
        SelectedBallId = New.Id;
        BallSetDraft.Instances.Add(MoveTemp(New));
        RefreshBallSetList();
    }

    /** Remove a draft row and select its nearest remaining neighbor. */
    void RemoveBallSetInstance()
    {
        const int32 Index = BallSetDraft.Instances.IndexOfByPredicate([this](const auto& Ball) { return Ball.Id == SelectedBallId; });
        if (Index == INDEX_NONE) return;
        BallSetOverrides.Remove(SelectedBallId);
        BallSetDraft.Instances.RemoveAt(Index);
        SelectedBallId = BallSetDraft.Instances.IsEmpty() ? 0
            : BallSetDraft.Instances[FMath::Min(Index, BallSetDraft.Instances.Num() - 1)].Id;
        RefreshBallSetList();
    }

    /** Move the display row without changing the stable identity used by the solver. */
    void MoveBallSetInstance(int32 Offset)
    {
        const int32 Index = BallSetDraft.Instances.IndexOfByPredicate([this](const auto& Ball) { return Ball.Id == SelectedBallId; });
        if (Index == INDEX_NONE || !BallSetDraft.Instances.IsValidIndex(Index + Offset)) return;
        BallSetDraft.Instances.Swap(Index, Index + Offset);
        RefreshBallSetList();
    }

    /** Identify exactly which part of the working configuration has an unapplied Ball Set draft. */
    bool BallSetChanged() const
    {
        const auto& Applied = Owner->GetPresets().Working.BallSet;
        return BallSetDraft != Applied || !BallSetOverrides.IsEmpty()
            || BallSetSeed->GetText().ToString() != LexToString(Applied.Seed);
    }

    /** Parse all edited override fields before passing the complete candidate to runtime validation. */
    bool ReadBallSet(FBoingBallSet& Set)
    {
        Set = BallSetDraft;
        if (Set.Placement == EBoingBallPlacement::Grid)
        {
            const FString Text = BallSetSeed->GetText().ToString().TrimStartAndEnd();
            bool bDigits = !Text.IsEmpty() && Text.Len() <= 10;
            for (TCHAR Character : Text) bDigits &= Character >= TEXT('0') && Character <= TEXT('9');
            const uint64 Seed = bDigits ? FCString::Strtoui64(*Text, nullptr, 10) : MAX_uint64;
            if (Seed > MAX_uint32)
            {
                Feedback = Label(TEXT("Enter a grid seed from 0 to 4294967295."));
                return false;
            }
            Set.Seed = static_cast<uint32>(Seed);
        }
        else
        {
            Set.Seed = Owner->GetPresets().Working.BallSet.Seed;
        }

        for (auto& Ball : Set.Instances)
        {
            Ball.Name.TrimStartAndEndInline();
            const auto* Overrides = BallSetOverrides.Find(Ball.Id);
            if (!Overrides) continue;
            const auto Invalid = [this, &Ball](const TCHAR* Field, const TCHAR* Instruction) {
                Feedback = FText::FromString(FString::Printf(TEXT("%s. %s. %s"), *Ball.Name, Field, Instruction));
                return false;
            };
            const auto Parse = [](const FString& Text, double& Number) {
                return FDefaultValueHelper::ParseDouble(Text, Number) && FMath::IsFinite(Number);
            };
            for (int32 Index = 0; Index < UE_ARRAY_COUNT(SetScalars); ++Index)
            {
                const auto* Edited = Overrides->Find(Index);
                if (!Edited) continue;
                auto& Value = Ball.*SetScalars[Index].Member;
                const FString Text = Edited->TrimStartAndEnd();
                if (Text.IsEmpty()) Value.Reset();
                else
                {
                    double Number;
                    if (!Parse(Text, Number)) return Invalid(SetScalars[Index].Label, TEXT("Enter a finite number or leave it blank."));
                    Value = Number;
                }
            }
            for (int32 Index = 0; Index < UE_ARRAY_COUNT(SetVectors); ++Index)
            {
                auto& Value = Ball.*SetVectors[Index].Member;
                FVector Number = Value.Get(FVector::ZeroVector);
                int32 Changed = 0, Filled = 0;
                for (int32 Axis = 0; Axis < 3; ++Axis)
                {
                    const auto* Edited = Overrides->Find(UE_ARRAY_COUNT(SetScalars) + 3 * Index + Axis);
                    Changed += Edited != nullptr;
                    if (!Edited) Filled += Value.IsSet();
                    else
                    {
                        const FString Text = Edited->TrimStartAndEnd();
                        if (Text.IsEmpty()) continue;
                        if (!Parse(Text, Number[Axis]))
                            return Invalid(SetVectors[Index].Label, TEXT("Enter a finite number for each component."));
                        ++Filled;
                    }
                }
                if (!Changed) continue;
                if (Filled == 0) Value.Reset();
                else if (Filled == 3) Value = Number;
                else return Invalid(SetVectors[Index].Label, TEXT("Fill or clear all three components."));
            }
        }
        return true;
    }

    /** Reset only the Ball Set draft from the applied working configuration. */
    void ResetBallSet()
    {
        BallSetDraft = Owner->GetPresets().Working.BallSet;
        BallSetOverrides.Reset();
        BallSetSeed->SetText(FText::FromString(LexToString(BallSetDraft.Seed)));
        RefreshBallSetList();
    }

    /** Stage a collection of named independent spheres in the existing F1 overlay. */
    void BuildBallSet()
    {
        Section(TEXT("Ball Set"));
        AppearancePicker(2, TEXT("ball-set"));
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] {
            if (BallSetDraft.Instances.IsEmpty()) return Label(TEXT("No instances. The single-ball settings will be used."));
            return FText::FromString(FString::Printf(TEXT("%d instances%s"), BallSetDraft.Instances.Num(),
                BallSetChanged() ? TEXT(" (unapplied)") : TEXT("")));
        })];
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(BallSetPicker, SComboBox<TSharedPtr<uint64>>).OptionsSource(&BallSetIds).ContentPadding(FMargin(8, 6))
                .OnGenerateWidget_Lambda([this](TSharedPtr<uint64> Id) -> TSharedRef<SWidget> {
                    return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
                        [SNew(STextBlock).Text_Lambda([this, Id] { return BallCaption(*Id); })];
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<uint64> Id, ESelectInfo::Type) {
                    if (bRefreshingBallSet || !Id) return;
                    SelectedBallId = *Id;
                    RefreshBallSetSelection();
                })[SNew(STextBlock).Text_Lambda([this] { return BallCaption(SelectedBallId); })]]];
        auto Row = SNew(SHorizontalBox);
        const auto CanAdd = TAttribute<bool>::CreateLambda([this] { return BallSetDraft.Instances.Num() < FBoingBallSet::MaxBalls; });
        const auto CanSelect = TAttribute<bool>::CreateLambda([this] { return SelectedBallId != 0; });
        Row->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)
            [ActionButton(Label(TEXT("Add")), [this] { AddBallSetInstance(false); }, FText::GetEmpty(), CanAdd)];
        Row->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)
            [ActionButton(Label(TEXT("Duplicate")), [this] { AddBallSetInstance(true); }, FText::GetEmpty(),
                TAttribute<bool>::CreateLambda([this] { return SelectedBallId != 0 && BallSetDraft.Instances.Num() < FBoingBallSet::MaxBalls; }))];
        Row->AddSlot().FillWidth(1)
            [ActionButton(Label(TEXT("Remove")), [this] { RemoveBallSetInstance(); }, FText::GetEmpty(), CanSelect)];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Row];
        auto Order = SNew(SHorizontalBox).IsEnabled(CanSelect);
        Order->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)
            [Button(TEXT("Move up"), [this] { MoveBallSetInstance(-1); }, TEXT("Change display order only."))];
        Order->AddSlot().FillWidth(1)
            [Button(TEXT("Move down"), [this] { MoveBallSetInstance(1); }, TEXT("Change display order only."))];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Order];
        const auto Grid = [this] { return BallSetDraft.Placement == EBoingBallPlacement::Grid; };
        Body->AddSlot().AutoHeight().Padding(0, 2)[ActionButton(
            TAttribute<FText>::CreateLambda([Grid] { return Label(Grid() ? TEXT("Placement: Seeded grid") : TEXT("Placement: Manual")); }),
            [this, Grid] { BallSetDraft.Placement = Grid() ? EBoingBallPlacement::Manual : EBoingBallPlacement::Grid; },
            Label(TEXT("Switch between manual placement and a deterministic grid for instances without a position override.")))];
        Body->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            .Visibility_Lambda([Grid] { return Grid() ? EVisibility::Visible : EVisibility::Collapsed; })
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(TEXT("Grid seed")))]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(120)
                    [SAssignNew(BallSetSeed, SEditableTextBox).Padding(FMargin(6, 6))]]]];

        const auto Editor = SNew(SVerticalBox).Visibility_Lambda([this] {
            return SelectedBallId == 0 ? EVisibility::Collapsed : EVisibility::Visible;
        });
        Editor->AddSlot().AutoHeight().Padding(0, 4, 0, 1)[SNew(STextBlock).Text(Label(TEXT("Instance name")))];
        Editor->AddSlot().AutoHeight().Padding(0, 2)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(BallSetName, SEditableTextBox).Padding(FMargin(6, 6)).OnTextChanged_Lambda([this](const FText& Text) {
                if (!bRefreshingBallSet)
                    if (auto* Ball = SelectedBall()) Ball->Name = Text.ToString();
            })]];
        BallSetReference(Editor, 0, TEXT("Ball preset"));
        BallSetReference(Editor, 1, TEXT("Material preset"));
        Editor->AddSlot().AutoHeight().Padding(0, 5)[SNew(STextBlock).AutoWrapText(true)
            .Text(Label(TEXT("Blank overrides inherit from the Ball. Enter either mass or density. In grid mode a position override pins the instance.")))];
        for (const auto& Field : SetScalars)
        {
            Editor->AddSlot().AutoHeight().Padding(0, 2)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Field.Label))]
                    + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(120)[BallSetNumberField(TEXT("Inherit"))]]];
        }
        for (const auto& Field : SetVectors)
        {
            Editor->AddSlot().AutoHeight().Padding(0, 5, 0, 2)[SNew(STextBlock).AutoWrapText(true).Text(Label(Field.Label))];
            auto Components = SNew(SHorizontalBox);
            const auto Axes = Field.Member == &FBoingBallInstance::Angles
                ? std::array{TEXT("Roll"), TEXT("Pitch"), TEXT("Yaw")}
                : std::array{TEXT("X"), TEXT("Y"), TEXT("Z")};
            for (const TCHAR* Axis : Axes)
                Components->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)[BallSetNumberField(Axis)];
            Editor->AddSlot().AutoHeight().Padding(0, 2)[Components];
        }
        Body->AddSlot().AutoHeight()[Editor];
        const auto HasChanges = TAttribute<bool>::CreateLambda([this] { return BallSetChanged(); });
        const auto ApplyRow = SNew(SHorizontalBox);
        ApplyRow->AddSlot().FillWidth(1).Padding(0, 0, 4, 0)
            [ActionButton(Label(TEXT("Apply set and reset")), [this] {
                auto Value = Owner->GetPresets().Working;
                if (!ReadBallSet(Value.BallSet)) return;
                if (Owner->ApplyConfiguration(Value, true))
                {
                    ResetBallSet();
                    Feedback = Label(TEXT("Ball Set applied and playback reset."));
                }
                else Feedback = FText::FromString(Owner->GetPresets().Message);
            }, FText::GetEmpty(), HasChanges)];
        ApplyRow->AddSlot().FillWidth(1)[ActionButton(Label(TEXT("Discard draft")), [this] {
            ResetBallSet();
            Feedback = Label(TEXT("Ball Set draft discarded."));
        }, FText::GetEmpty(), HasChanges)];
        Body->AddSlot().AutoHeight().Padding(0, 4)[ApplyRow];
    }

    /** One editable appearance field with a parser, formatter and validation baseline. */
    struct FAppearanceField
    {
        bool bBall;
        FString Baseline;
        TSharedPtr<SEditableTextBox> Widget;
        TFunction<FString(const FBoingPresetValue&)> Format;
        TFunction<bool(const FString&, FBoingPresetValue&)> Parse;
    };

    /** Add an appearance field using the accepted control height and typography. */
    void AppearanceField(const TCHAR* Name, bool bBall, TFunction<FString(const FBoingPresetValue&)> Format,
        TFunction<bool(const FString&, FBoingPresetValue&)> Parse, TAttribute<EVisibility> Visibility = EVisibility::Visible)
    {
        auto Row = SNew(SHorizontalBox).Visibility(Visibility);
        Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)];
        TSharedPtr<SEditableTextBox> Input;
        Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(105).MinDesiredHeight(34)
            [SAssignNew(Input, SEditableTextBox).Padding(FMargin(6, 6))]];
        AppearanceFields.Add({bBall, {}, Input, MoveTemp(Format), MoveTemp(Parse)});
        Body->AddSlot().AutoHeight().Padding(0, 3)[Row];
    }

    /** Bind one finite numeric control with explicit inclusive limits. */
    template<class Accessor>
    void AppearanceNumber(const TCHAR* Name, bool bBall, Accessor Access, double Low, double High,
        bool bInteger = false, TAttribute<EVisibility> Visibility = EVisibility::Visible)
    {
        AppearanceField(Name, bBall, [Access](const auto& Value) { return FString::SanitizeFloat(Access(Value)); },
            [Access, Low, High, bInteger](const FString& Text, auto& Value) {
                double Number;
                if (!FDefaultValueHelper::ParseDouble(Text, Number) || !FMath::IsFinite(Number)
                    || Number < Low || Number > High || (bInteger && FMath::FloorToDouble(Number) != Number)) return false;
                using Scalar = std::remove_reference_t<decltype(Access(Value))>;
                Access(Value) = static_cast<Scalar>(Number);
                return true;
            }, Visibility);
    }

    /** Bind precise sRGB HEX input and retain original linear values for untouched fields. */
    template<class Accessor>
    void AppearanceColor(const TCHAR* Name, Accessor Access, TAttribute<EVisibility> Visibility = EVisibility::Visible)
    {
        AppearanceField(Name, false, [Access](const auto& Value) {
            return TEXT("#") + Access(Value).ToFColorSRGB().ToHex().Left(6);
        }, [Access](FString Text, auto& Value) {
            Text.RemoveFromStart(TEXT("#"));
            if (Text.Len() != 6) return false;
            for (TCHAR C : Text) if (!FChar::IsHexDigit(C)) return false;
            Access(Value) = FLinearColor::FromSRGBColor(FColor::FromHex(Text));
            return true;
        }, Visibility);
    }

    /** Map one named category to its selector model. */
    struct FAppearancePicker
    {
        FString Category, Selected;
        TArray<TSharedPtr<FString>> Ids;
        TSharedPtr<SComboBox<TSharedPtr<FString>>> Widget;
    };

    /** Keep factory and user names visible while selection stores a stable ID. */
    void RefreshAppearancePresets()
    {
        for (auto& Picker : AppearancePickers)
        {
            if (!Picker.Widget) continue;
            Picker.Ids.Reset();
            for (const auto& Id : FBoingPresetLibrary::FactoryIds(Picker.Category))
                Picker.Ids.Add(MakeShared<FString>(Id));
            for (const auto& Record : Owner->GetPresets().Records)
                if (Record.Category == Picker.Category) Picker.Ids.Add(MakeShared<FString>(Record.Id));
            const auto* Match = Picker.Ids.FindByPredicate([&](const auto& Id) { return *Id == Picker.Selected; });
            const auto Selection = Match ? *Match : Picker.Ids[0];
            Picker.Widget->RefreshOptions();
            Picker.Widget->SetSelectedItem(Selection);
        }
    }

    /** Build a picker that follows the existing unsaved-change policy when loading. */
    void AppearancePicker(int32 Index, const TCHAR* Category)
    {
        auto* Picker = &AppearancePickers[Index];
        Picker->Category = Category;
        Picker->Selected = Owner->GetPresets().DefaultId(Category);
        Body->AddSlot().AutoHeight().Padding(0, 3)[SNew(SBox).MinDesiredHeight(34)
            [SAssignNew(Picker->Widget, SComboBox<TSharedPtr<FString>>).OptionsSource(&Picker->Ids)
                .ContentPadding(FMargin(8, 6))
                .OnGenerateWidget_Lambda([this](TSharedPtr<FString> Id) -> TSharedRef<SWidget> {
                    return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)[SNew(STextBlock).Text(PresetCaption(*Id))];
                })
                .OnSelectionChanged_Lambda([Picker](TSharedPtr<FString> Id, ESelectInfo::Type) {
                    if (Id) Picker->Selected = *Id;
                })[SNew(STextBlock).Text_Lambda([this, Picker] { return PresetCaption(Picker->Selected); })]]];
        Body->AddSlot().AutoHeight().Padding(0, 3)
            [Button(TEXT("Load selected preset"), [this, Picker] { LoadPreset(Picker->Selected); })];
        RefreshAppearancePresets();
    }

    /** Define structural controls and safe, nonpersistent material preview. */
    void BuildBallAppearance()
    {
        const auto SingleBall = TAttribute<bool>::CreateLambda([this] {
            return Owner->GetPresets().Working.ResolvedBalls.IsEmpty();
        });
        Section(TEXT("Ball"), true, SingleBall);
        AppearancePicker(0, TEXT("ball"));
        AppearanceNumber(TEXT("Diameter (cm)"), true, [](auto& V) -> auto& { return V.Ball.Diameter; }, 10, 600);
        AppearanceNumber(TEXT("Mass (kg)"), true, [](auto& V) -> auto& { return V.Ball.MassKg; }, 0.001, 1000000);
        AppearanceNumber(TEXT("Density (kg/m³)"), true, [](auto& V) -> auto& { return V.Ball.Density; }, 1, 50000);
        Body->AddSlot().AutoHeight().Padding(0, 3)[SNew(SCheckBox)
            .IsChecked_Lambda([this] { return bUseDensity ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this](ECheckBoxState State) { bUseDensity = State == ECheckBoxState::Checked; })
            [SNew(STextBlock).Text(Label(TEXT("Calculate mass from density")))]];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this] {
            return FText::FromString(FString::Printf(TEXT("Applied mass %.4f kg"),
                Owner->GetPresets().Working.Ball.EffectiveMassKg()));
        })];
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            const TCHAR* Positions[]{TEXT("Start X (cm)"), TEXT("Start Y (cm)"), TEXT("Start Z (cm)")};
            const TCHAR* Angles[]{TEXT("Start roll (°)"), TEXT("Start pitch (°)"), TEXT("Start yaw (°)")};
            const auto Component = std::array{&FVector::X, &FVector::Y, &FVector::Z}[Axis];
            AppearanceNumber(Positions[Axis], true, [Component](auto& V) -> auto& { return V.Ball.Position.*Component; }, -1219.2, 1219.2);
            AppearanceNumber(Angles[Axis], true, [Component](auto& V) -> auto& { return V.Ball.Angles.*Component; }, -360, 360);
        }
        Body->AddSlot().AutoHeight().Padding(0, 3)[SNew(STextBlock)
            .Text(Label(TEXT("Edit initial velocity and spin in Physics. Load a named Material before saving a Ball preset.")))
            .AutoWrapText(true)];
        Body->AddSlot().AutoHeight().Padding(0, 3)
            [Button(TEXT("Apply ball and reset"), [this] { ApplyAppearance(true, false); })];
        Body->AddSlot().AutoHeight().Padding(0, 3)
            [Button(TEXT("Discard ball changes"), [this] { RefreshAppearance(true); })];

        Section(TEXT("Material"), true, SingleBall);
        AppearancePicker(1, TEXT("ball-material"));
        Body->AddSlot().AutoHeight().Padding(0, 3)[SNew(STextBlock).Text_Lambda([this] {
            const TCHAR* Names[]{TEXT("Solid"), TEXT("Checkerboard"), TEXT("Beach Ball")};
            return FText::FromString(FString::Printf(TEXT("Pattern: %s"), Names[static_cast<int32>(PendingPattern)]));
        })];
        Body->AddSlot().AutoHeight().Padding(0, 3)[Button(TEXT("Change pattern"), [this] {
            PendingPattern = static_cast<EBoingBallPattern>((static_cast<int32>(PendingPattern) + 1) % 3);
        })];
        const auto Checker = TAttribute<EVisibility>::CreateLambda([this] {
            return PendingPattern == EBoingBallPattern::Checkerboard ? EVisibility::Visible : EVisibility::Collapsed;
        });
        const auto Beach = TAttribute<EVisibility>::CreateLambda([this] {
            return PendingPattern == EBoingBallPattern::Beach ? EVisibility::Visible : EVisibility::Collapsed;
        });
        const auto BaseColor = TAttribute<EVisibility>::CreateLambda([this] {
            return PendingPattern == EBoingBallPattern::Beach ? EVisibility::Collapsed : EVisibility::Visible;
        });
        AppearanceColor(TEXT("Primary (#RRGGBB)"), [](auto& V) -> auto& { return V.Material.Primary; }, BaseColor);
        AppearanceColor(TEXT("Secondary (#RRGGBB)"), [](auto& V) -> auto& { return V.Material.Secondary; }, Checker);
        AppearanceNumber(TEXT("Longitude divisions (even)"), false, [](auto& V) -> auto& { return V.Material.Longitude; }, 2, 64, true, Checker);
        AppearanceNumber(TEXT("Latitude divisions"), false, [](auto& V) -> auto& { return V.Material.Latitude; }, 2, 64, true, Checker);
        AppearanceField(TEXT("Beach panels (2–12)"), false, [](const auto& V) { return FString::FromInt(V.Material.Panels.Num()); },
            [](const FString& Text, auto& V) {
                int32 Count = 0;
                if (!FDefaultValueHelper::ParseInt(Text, Count) || Count < 2 || Count > 12) return false;
                const int32 Existing = V.Material.Panels.Num();
                V.Material.Panels.SetNum(Count);
                for (int32 I = Existing; I < Count; ++I) V.Material.Panels[I] = FLinearColor::White;
                return true;
            }, Beach);
        PanelCountField = AppearanceFields.Last().Widget;
        for (int32 I = 0; I < 12; ++I)
        {
            auto Visible = TAttribute<EVisibility>::CreateLambda([this, I] {
                int32 Count = 0;
                FDefaultValueHelper::ParseInt(PanelCountField->GetText().ToString(), Count);
                return PendingPattern == EBoingBallPattern::Beach && I < Count ? EVisibility::Visible : EVisibility::Collapsed;
            });
            AppearanceField(*FString::Printf(TEXT("Panel %d (#RRGGBB)"), I + 1), false,
                [I](const auto& V) {
                    return TEXT("#") + (V.Material.Panels.IsValidIndex(I) ? V.Material.Panels[I] : FLinearColor::White)
                        .ToFColorSRGB().ToHex().Left(6);
                }, [I](FString Text, auto& V) {
                    if (!V.Material.Panels.IsValidIndex(I)) return true;
                    Text.RemoveFromStart(TEXT("#"));
                    if (Text.Len() != 6) return false;
                    for (TCHAR C : Text) if (!FChar::IsHexDigit(C)) return false;
                    V.Material.Panels[I] = FLinearColor::FromSRGBColor(FColor::FromHex(Text));
                    return true;
                }, Visible);
        }
        AppearanceNumber(TEXT("Cap angle (°, 0=off)"), false, [](auto& V) -> auto& { return V.Material.CapDegrees; }, 0, 45, false, Beach);
        AppearanceColor(TEXT("North cap (#RRGGBB)"), [](auto& V) -> auto& { return V.Material.North; }, Beach);
        AppearanceColor(TEXT("South cap (#RRGGBB)"), [](auto& V) -> auto& { return V.Material.South; }, Beach);
        AppearanceNumber(TEXT("Metallic"), false, [](auto& V) -> auto& { return V.Material.Metallic; }, 0, 1);
        AppearanceNumber(TEXT("Roughness"), false, [](auto& V) -> auto& { return V.Material.Roughness; }, 0, 1);
        AppearanceNumber(TEXT("Specular"), false, [](auto& V) -> auto& { return V.Material.Specular; }, 0, 1);
        AppearanceNumber(TEXT("Emissive"), false, [](auto& V) -> auto& { return V.Material.Emissive; }, 0, 4);
        AppearanceNumber(TEXT("Clear coat"), false, [](auto& V) -> auto& { return V.Material.Coat; }, 0, 1);
        AppearanceNumber(TEXT("Clear coat roughness"), false, [](auto& V) -> auto& { return V.Material.CoatRoughness; }, 0, 1);
        Body->AddSlot().AutoHeight().Padding(0, 3)
            [Button(TEXT("Preview material"), [this] { ApplyAppearance(false, true); })];
        Body->AddSlot().AutoHeight().Padding(0, 3)
            [Button(TEXT("Apply material"), [this] { ApplyAppearance(false, false); })];
        Body->AddSlot().AutoHeight().Padding(0, 3)[Button(TEXT("Discard material changes"), [this] {
            Owner->PreviewAppearance(Owner->GetPresets().Working.Material);
            RefreshAppearance(false);
        })];
    }

    /** Compare typed fields with their last applied display values. */
    bool AppearanceChanged(bool bBall) const
    {
        const auto& Value = Owner->GetPresets().Working;
        if (bBall ? bUseDensity != Value.Ball.bUseDensity : PendingPattern != Value.Material.Pattern) return true;
        return AppearanceFields.ContainsByPredicate([bBall](const auto& Field) {
            return Field.bBall == bBall && Field.Widget->GetText().ToString() != Field.Baseline;
        });
    }

    /** Parse only edited fields to preserve exact factory values and unchanged linear colors. */
    bool ReadAppearance(FBoingPresetValue& Value, bool bBall)
    {
        if (bBall) Value.Ball.bUseDensity = bUseDensity;
        else Value.Material.Pattern = PendingPattern;
        for (const auto& Field : AppearanceFields)
            if (Field.bBall == bBall && Field.Widget->GetText().ToString() != Field.Baseline
                && !Field.Parse(Field.Widget->GetText().ToString(), Value))
            {
                Feedback = Label(TEXT("Check the edited numbers and six-digit hexadecimal colors."));
                return false;
            }
        return true;
    }

    /** Persist a valid edit, or render a preview that leaves the working configuration intact. */
    void ApplyAppearance(bool bBall, bool bPreview)
    {
        auto Value = Owner->GetPresets().Working;
        if (!ReadAppearance(Value, bBall)) return;
        if (!Value.Material.IsValid())
        {
            Feedback = Label(TEXT("Check the material range and use an even longitude division count."));
            return;
        }
        const bool bApplied = bPreview ? Owner->PreviewAppearance(Value.Material) : Owner->ApplyConfiguration(Value, bBall);
        if (bApplied && !bPreview) RefreshAppearance(bBall);
        Feedback = bApplied ? Label(bPreview ? TEXT("Preview only. Apply to keep the material.")
            : bBall ? TEXT("Ball applied and playback reset.") : TEXT("Material applied."))
            : FText::FromString(Owner->GetPresets().Message);
    }

    /** Reset one draft from the applied values after load, apply or discard. */
    void RefreshAppearance(bool bBall)
    {
        const auto& Value = Owner->GetPresets().Working;
        if (bBall) bUseDensity = Value.Ball.bUseDensity;
        else PendingPattern = Value.Material.Pattern;
        for (auto& Field : AppearanceFields)
            if (Field.bBall == bBall)
            {
                Field.Baseline = Field.Format(Value);
                Field.Widget->SetText(FText::FromString(Field.Baseline));
            }
    }

    TArray<FAppearanceField> AppearanceFields;
    FAppearancePicker AppearancePickers[3];
    TSharedPtr<SEditableTextBox> PanelCountField;
    bool bUseDensity = false;
    EBoingBallPattern PendingPattern = EBoingBallPattern::Checkerboard;

    FBoingBallSet BallSetDraft;
    uint64 SelectedBallId = 0;
    bool bRefreshingBallSet = false;
    TMap<uint64, TMap<int32, FString>> BallSetOverrides;
    TArray<TSharedPtr<uint64>> BallSetIds;
    TSharedPtr<SComboBox<TSharedPtr<uint64>>> BallSetPicker;
    TArray<TSharedPtr<FString>> BallSetReferenceOptions[2];
    TSharedPtr<SComboBox<TSharedPtr<FString>>> BallSetReferences[2];
    TSharedPtr<SEditableTextBox> BallSetName, BallSetSeed;
    TArray<TSharedPtr<SEditableTextBox>> BallSetFields;

    UBoingWorldSubsystem* Owner = nullptr;
    TWeakObjectPtr<APlayerController> Player;
    TSharedPtr<SVerticalBox> Body, Sections;
    // The scroll anchors are presentation widgets, so jumping never recreates their drafts.
    struct FCategory
    {
        FString Name;
        TSharedPtr<SWidget> Anchor;
        TSharedPtr<SExpandableArea> Area;
    };
    TArray<FCategory> Categories;
    TSharedPtr<SScrollBox> CategoryScroll;
    TSharedPtr<SBoingScreensaverEditor> ScreensaverEditor;
    TSharedPtr<SBoingSceneEditor> SceneEditor;
    TSharedPtr<SBoingCameraEditor> CameraEditor;
    TSharedPtr<SBox> CameraSlot;
    FString ActiveDemoId;
    FString AudioBallSelection;
    TArray<TSharedPtr<SEditableTextBox>> PhysicsFields, KeyFields, EducationFields;
    TSharedPtr<SCheckBox> RotationBox;
    TArray<FString> FieldBaseline;
    TArray<TSharedPtr<FString>> PresetCategories, PresetIds;
    TSharedPtr<SComboBox<TSharedPtr<FString>>> PresetPicker;
    TSharedPtr<SEditableTextBox> PresetName, PresetPath;
    FString PresetCategory = TEXT("demonstration"), PresetId, Pending, ActivePresetId;
    FBoingPresetValue LoadedWorking;
    TOptional<FBoingDisplayProfile> DisplayDraft;
    TArray<FBoingMonitorModes> DisplayMonitors;
    FString PendingDisplayPreset;
    TSharedPtr<SEditableTextBox> ScreenshotPath, BenchmarkPath;
    FBoingScreenshotOptions CaptureOptions;
    EBoingBenchmarkProfile BenchmarkProfile = EBoingBenchmarkProfile::Quick;
    double BenchmarkSeconds = FBoingBenchmark::DefaultSeconds(EBoingBenchmarkProfile::Quick);
    bool bBenchmarkFixed = false;
    bool bReviewingClose = false;
    FText Feedback;
    FText DisplayPreviewNotice;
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

    /** Give modal controls and popups first refusal before routing local game actions. */
    bool HandleKeyDownEvent(FSlateApplication& Slate, const FKeyEvent& Event) override
    {
        const auto View = Viewport.Pin();
        const auto Surface = Panel.Pin();
        if (!View || !Surface) return false;
        const auto GameWindow = Slate.FindWidgetWindow(View.ToSharedRef());
        if (const auto Modal = Slate.GetActiveModalWindow(); Modal && Modal != GameWindow) return false;

        const bool bModified = Event.IsAltDown() || Event.IsControlDown() || Event.IsShiftDown() || Event.IsCommandDown();
        const bool bEscape = Event.GetKey() == EKeys::Escape && !bModified;
        if (Slate.AnyMenusVisible())
        {
            // The menu can have its own Slate window. Check its invoker rather than its focused widget.
            const auto Host = Slate.GetMenuHostWidget();
            FWidgetPath Path;
            if (Host && Slate.GeneratePathToWidgetUnchecked(Host.ToSharedRef(), Path)
                && Path.ContainsWidget(Surface.Get()))
            {
                if (bEscape && !Event.IsRepeat()) Slate.DismissAllMenus();
                return bEscape;
            }
        }

        const bool bOwnsFocus = View->HasKeyboardFocus() || View->HasFocusedDescendants()
            || Surface->HasKeyboardFocus() || Surface->HasFocusedDescendants();
        // The standalone window can briefly lack a focused Slate child after a popup closes.
        if (!bOwnsFocus && (GIsEditor || !GameWindow || GameWindow != Slate.GetActiveTopLevelWindow())) return false;

        // Holding Escape must not dismiss one layer and then act on the layer underneath.
        if (bEscape && Event.IsRepeat()) return true;
        if (Owner.HandleScreensaverInput(bEscape ? EBoingScreensaverInput::Escape
            : EBoingScreensaverInput::Keyboard)) return true;
        if (bEscape && (Owner.GetDisplay().IsPending() || Owner.GetBenchmark().IsActive()))
            return Surface->Dispatch(EBoingAction::Close);

        return Surface->Dispatch(Owner.GetPreferences().FindAction(
            Event.GetKey(), Surface->IsEditing(), bModified, Event.IsRepeat()));
    }

    /** Capture only accepted orbit or pan gestures directed at the focused game. */
    bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
    {
        if (ObservePointer(Event, EBoingScreensaverInput::MouseButton))
        {
            DragButton = FKey();
            bSwallowMouseRelease = true;
            return true;
        }
        const FKey Button = Event.GetEffectingButton();
        if (!CanMoveCamera() || (Button != EKeys::RightMouseButton && Button != EKeys::MiddleMouseButton))
            return false;
        DragButton = Button;
        return true;
    }

    /** Release our logical drag even if focus was lost before the release. */
    bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& Event) override
    {
        if (bSwallowMouseRelease)
        {
            bSwallowMouseRelease = false;
            return true;
        }
        if (DragButton != Event.GetEffectingButton()) return false;
        DragButton = FKey();
        return CanMoveCamera();
    }

    /** Apply pointer displacement exactly once without scaling by frame delta. */
    bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& Event) override
    {
        if (ObservePointer(Event, EBoingScreensaverInput::MouseMove))
        {
            DragButton = FKey();
            return true;
        }
        if (!DragButton.IsValid()) return false;
        if (!CanMoveCamera() || !Event.IsMouseButtonDown(DragButton))
        {
            DragButton = FKey();
            return false;
        }
        const FVector2D Delta = Event.GetCursorDelta();
        return Owner.MoveCamera(DragButton == EKeys::RightMouseButton ? EBoingCameraGesture::Orbit
            : EBoingCameraGesture::Pan, Delta.X, Delta.Y);
    }

    /** Use the wheel for dolly and the shifted wheel for perspective FOV. */
    bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& Event, const FPointerEvent*) override
    {
        if (ObservePointer(Event, EBoingScreensaverInput::MouseButton)) return true;
        return CanMoveCamera() && Owner.MoveCamera(Event.IsShiftDown() ? EBoingCameraGesture::FOV
            : EBoingCameraGesture::Dolly, 0, -8 * Event.GetWheelDelta());
    }

private:
    /** Treat pointer activity in the application's viewport as local input only. */
    bool ObservePointer(const FPointerEvent& Event, EBoingScreensaverInput Kind)
    {
        if (!Owner.WantsScreensaverInput()) return false;
        const auto View = Viewport.Pin();
        if (!View || !View->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) return false;
        const auto& Slate = FSlateApplication::Get();
        if (Slate.GetActiveTopLevelWindow() != Slate.FindWidgetWindow(View.ToSharedRef())) return false;
        return Owner.HandleScreensaverInput(Kind, Event.GetScreenSpacePosition());
    }

    /** Leave editor widgets, panel input and the original fixed camera alone. */
    bool CanMoveCamera() const
    {
        const auto View = Viewport.Pin();
        const auto Surface = Panel.Pin();
        return View && Surface && !Surface->IsOpen() && !Owner.GetBenchmark().IsActive()
            && !Owner.GetDisplay().IsPending() && (View->HasKeyboardFocus() || View->HasFocusedDescendants())
            && !Boing::Cameras::UsesAuthoredView(Owner.GetLiveCamera());
    }

    FKey DragButton;
    bool bSwallowMouseRelease = false;
    UBoingWorldSubsystem& Owner;
    TWeakPtr<SBoingPanel> Panel;
    TWeakPtr<SViewport> Viewport;
};

FBoingControls::FBoingControls(UBoingWorldSubsystem& Owner, APlayerController& Player)
    : Controller(&Player)
{
    auto* Viewport = Player.GetWorld()->GetGameViewport();
    Panel = SNew(SBoingPanel, &Owner, &Player);
    // PIE belongs to the editor. Bind only the independent game's native close route.
    if (!GIsEditor && !Viewport->OnWindowCloseRequested().IsBound())
    {
        CloseViewport = Viewport;
        Viewport->OnWindowCloseRequested().BindLambda([WeakPanel = TWeakPtr<SBoingPanel>(Panel)] {
            const auto Live = WeakPanel.Pin();
            return !Live || Live->PermitExit();
        });
    }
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
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(18)
        [
            SNew(SBorder).Padding(10).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(FLinearColor(0.035f, 0.05f, 0.075f, 0.96f))
                .Visibility_Lambda([&Owner] { return Owner.GetScreenshot().HasRecentFeedback()
                    ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                [SNew(STextBlock).WrapTextAt(640).Text_Lambda([&Owner] {
                    return FText::FromString(Owner.GetScreenshot().GetStatus());
                })]
        ];
    Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 40);
    Keyboard = MakeShared<FBoingInput>(Owner, Panel.ToSharedRef(), Viewport->GetGameViewportWidget());
    FSlateApplication::Get().RegisterInputPreProcessor(Keyboard, 0);
}

FBoingControls::~FBoingControls()
{
    if (auto* Viewport = CloseViewport.Get()) Viewport->OnWindowCloseRequested().Unbind();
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

bool FBoingControls::CanStartScreensaver() const
{
    const auto* Player = Controller.Get();
    const auto* Viewport = Player ? Player->GetWorld()->GetGameViewport() : nullptr;
    return Panel && Viewport && FSlateApplication::IsInitialized()
        && Viewport->GetWindow() == FSlateApplication::Get().GetActiveTopLevelWindow()
        && Panel->CanStartScreensaver();
}

void FBoingControls::CaptureScreensaverPresentation(bool& bOpen, bool& bCursor) const
{
    bOpen = Panel && Panel->IsOpen();
    bCursor = Controller.IsValid() && Controller->bShowMouseCursor;
}

void FBoingControls::SetScreensaverPresentation(bool bOpen, bool bCursor)
{
    if (Panel) Panel->SetOpen(bOpen);
    if (Controller.IsValid()) Controller->bShowMouseCursor = bCursor;
}
