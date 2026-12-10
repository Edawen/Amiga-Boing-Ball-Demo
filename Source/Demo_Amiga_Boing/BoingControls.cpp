// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Native local-player Slate controls and keyboard routing for Boing demonstrations.
#include "BoingControls.h"
#include <array>
#include "BoingPresetDialogs.h"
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
#include "Widgets/Input/SComboBox.h"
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
        Section(TEXT("View and rendering"));
        auto Cameras = SNew(SHorizontalBox);
        Cameras->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
        [Button(TEXT("Default camera"), [this] { ChooseView(false); }, TEXT("Use the authored, envelope-safe camera."))];
        Cameras->AddSlot().AutoWidth()[Button(TEXT("Wide camera"), [this] { ChooseView(true); }, TEXT("Pull back along the same view axis."))];
        Body->AddSlot().AutoHeight().Padding(0, 4)[Cameras];
        Body->AddSlot().AutoHeight()[SNew(STextBlock).Text_Lambda([this] {
            return Label(Owner->IsWideView() ? TEXT("Camera: Wide") : TEXT("Camera: Default")); })];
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
        Option(TEXT("Floor reflection"), &FBoingDemoSettings::bReflection,
            TEXT("Show the analytical image of the original checkerboard in the floor. Customized surfaces use scene reflections. Cast shadows are separate."));
        Option(TEXT("Diagnostics and performance stats"), &FBoingDemoSettings::bDiagnostics,
            TEXT("Show measured frame, GPU and simulation counters. This does not change render quality."));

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
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Test sound"), [this] {
            Feedback = Label(Owner->TestAudio() ? TEXT("Playing floor sound.")
                : TEXT("Sound unavailable. Check audio enablement, mute and levels."));
        })];
        Body->AddSlot().AutoHeight().Padding(0, 4)[Button(TEXT("Restore audio defaults"), [this] {
            Change([](auto& S) { S.Audio = {}; });
            DraftMaster = Owner->GetPreferences().Audio.Master;
            DraftBounce = Owner->GetPreferences().Audio.Bounce;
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
            TEXT("Diagnostics"), TEXT("Close"), TEXT("Mute")})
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
        // The panel width is fixed in Slate units. Reserve the wrapped height during prepass.
        Body->AddSlot().AutoHeight().Padding(0, 4)[SNew(STextBlock).Text(AboutText()).WrapTextAt(320.0f)];
        Body->AddSlot().AutoHeight().Padding(0, 6)[Button(TEXT("Restore defaults"), [this] {
            LoadPreset(FBoingPresetLibrary::FactoryId(TEXT("demonstration")));
        })];
        // PIE belongs to the editor. Only an independent game process may exit here.
        if (!GIsEditor)
        {
            Body->AddSlot().AutoHeight().Padding(0, 6)[Button(TEXT("Exit Amiga Boing"), [this] {
                if (PermitExit()) FPlatformMisc::RequestExit(false, TEXT("Boing controls exit"));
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
                    [SNew(SScrollBox) + SScrollBox::Slot()[Sections.ToSharedRef()]]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
                    [SNew(STextBlock).Text_Lambda([this] { return Feedback; })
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
        for (const auto& FieldWidget : PhysicsFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : KeyFields)
            if (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants()) return true;
        for (const auto& Item : AppearanceFields)
            if (Item.Widget->HasKeyboardFocus() || Item.Widget->HasFocusedDescendants()) return true;
        for (const auto& FieldWidget : {PresetName, PresetPath})
            if (FieldWidget && (FieldWidget->HasKeyboardFocus() || FieldWidget->HasFocusedDescendants())) return true;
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
    /** Native Windows Close and Alt+F4 share the game's Exit decision. */
    bool PermitExit()
    {
        if (bReviewingClose) return false;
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

    /** Build a static-caption action through the same sizing policy. */
    TSharedRef<SWidget> Button(const TCHAR* Text, TFunction<void()> Action, const TCHAR* Help = TEXT(""))
    {
        return ActionButton(Label(Text), MoveTemp(Action), Label(Help));
    }

    /** Start one independently collapsible category. */
    void Section(const TCHAR* Text, bool bCollapsed = true)
    {
        Body = SNew(SVerticalBox);
        Sections->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
        [SNew(SExpandableArea).AreaTitle(Label(Text)).InitiallyCollapsed(bCollapsed)
            .HeaderPadding(FMargin(7, 8)).Padding(FMargin(6, 4))
            .BodyContent()[Body.ToSharedRef()]];
    }

    /** Describe the exact mapped Lumen values, or the authored Ultra restore. */
    static FText QualityHelp(EBoingQuality Quality)
    {
        if (Quality == EBoingQuality::Ultra)
            return Label(TEXT("Restore the authored Modern Original Lumen values and override flags."));
        const auto Profile = FBoingRenderProfile::For(Quality);
        return FText::FromString(FString::Printf(TEXT("Lumen Final Gather %.2f, Lumen Reflections %.2f. Other quality settings are unchanged."),
            Profile.Gather, Profile.Reflections));
    }

    /** Preserve camera selection in the applied working configuration. */
    void ChooseView(bool bWide)
    {
        if (!Owner->ApplyPreferences(Owner->GetPreferences(), false, bWide))
            Feedback = FText::FromString(Owner->GetPresets().Message);
    }

    /** Determine whether loading a preset would replace an uncommitted edit. */
    bool HasDraft() const
    {
        const auto& Current = Owner->GetPreferences();
        if (AppearanceChanged(true) || AppearanceChanged(false)) return true;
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
        return Value.bWide != LoadedWorking.bWide || Value.Settings.Encode() != LoadedWorking.Settings.Encode()
            || Value.Ball != LoadedWorking.Ball || Value.Material != LoadedWorking.Material;
    }

    /** Apply every edited field through one validated preference transaction. */
    bool ApplyDraft()
    {
        if (!HasDraft()) return true;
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
        const bool bBall = AppearanceChanged(true);
        if (!ReadAppearance(Working, true) || !ReadAppearance(Working, false)) return false;
        if (!Owner->ApplyConfiguration(Working, bPhysics || bBall))
        {
            Feedback = Next.IsValid() ? FText::FromString(Owner->GetPresets().Message)
                : Label(TEXT("Cannot apply. Check the physics, levels, interface values and unique shortcuts."));
            return false;
        }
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
            || Record.Category == TEXT("ball");
        if (Owner->ApplyConfiguration(Value, bReset))
        {
            // A component load can leave edits from other categories in the working configuration.
            if (!bChanged || Record.Category == TEXT("demonstration")) LoadedWorking = Library.Working;
            if (Record.Category == TEXT("demonstration") || !bChanged)
                ActivePresetId = FBoingPresetLibrary::FactoryIds(Record.Category).Contains(Id) ? FString() : Id;
            RefreshFields();
            Feedback = FText::FromString(TEXT("Loaded ") + Record.Name);
        }
        else Feedback = FText::FromString(Library.Message);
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
    }

    /** Compose category, record and file operations for supported alpha.1 values. */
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
                        [SNew(STextBlock).Text(FText::FromString(*Category))];
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Category, ESelectInfo::Type) {
                    if (Category) { PresetCategory = *Category; Pending.Reset(); RefreshPresets(); }
                })[SNew(STextBlock).Text_Lambda([this] { return FText::FromString(PresetCategory); })]]];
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
        RefreshAppearance(true);
        RefreshAppearance(false);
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
        Section(TEXT("Ball"));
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

        Section(TEXT("Material"));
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
    FAppearancePicker AppearancePickers[2];
    TSharedPtr<SEditableTextBox> PanelCountField;
    bool bUseDensity = false;
    EBoingBallPattern PendingPattern = EBoingBallPattern::Checkerboard;

    UBoingWorldSubsystem* Owner = nullptr;
    TWeakObjectPtr<APlayerController> Player;
    TSharedPtr<SVerticalBox> Body, Sections;
    TArray<TSharedPtr<SEditableTextBox>> PhysicsFields, KeyFields;
    TSharedPtr<SCheckBox> RotationBox;
    TArray<FString> FieldBaseline;
    TArray<TSharedPtr<FString>> PresetCategories, PresetIds;
    TSharedPtr<SComboBox<TSharedPtr<FString>>> PresetPicker;
    TSharedPtr<SEditableTextBox> PresetName, PresetPath;
    FString PresetCategory = TEXT("demonstration"), PresetId, Pending, ActivePresetId;
    FBoingPresetValue LoadedWorking;
    bool bReviewingClose = false;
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
