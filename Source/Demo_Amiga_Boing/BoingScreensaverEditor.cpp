// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Implement transactional screensaver settings and the ordered playlist editor.
#include "BoingScreensaverEditor.h"

#include "BoingPresetDialogs.h"
#include "BoingWorldSubsystem.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/Guid.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
/** Format labels consistently with the surrounding project controls. */
FText Text(const TCHAR* Value) { return FText::FromString(Value); }

/** Validate input at the controls and again when saving the complete document. */
bool ReadNumber(const FString& Input, double Minimum, double Maximum, double& Value)
{
    double Candidate = 0;
    if (!FDefaultValueHelper::ParseDouble(Input.TrimStartAndEnd(), Candidate) || !FMath::IsFinite(Candidate)
        || Candidate < Minimum || Candidate > Maximum) return false;
    Value = Candidate;
    return true;
}

constexpr const TCHAR* Category = TEXT("playlist");
constexpr const TCHAR* Demo = TEXT("demonstration");
}

void SBoingScreensaverEditor::Button(SVerticalBox& Box, const TCHAR* Caption, TFunction<void()> Run, const TCHAR* Help)
{
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [SNew(SBox).MinDesiredHeight(34)
        [SNew(SButton).VAlign(VAlign_Center).ContentPadding(FMargin(9, 6)).Text(Text(Caption))
            .ToolTipText(Text(Help)).OnClicked_Lambda([Run = MoveTemp(Run)] { Run(); return FReply::Handled(); })]];
}

void SBoingScreensaverEditor::Choice(SVerticalBox& Box, const TCHAR* Caption, TFunction<TArray<FString>()> Items,
    TFunction<FText(const FString&)> Label, TFunction<FText()> Current, TFunction<void(const FString&)> Write)
{
    using FOptions = TArray<TSharedPtr<FString>>;
    const auto Choices = MakeShared<FOptions>();
    using FCombo = SComboBox<TSharedPtr<FString>>;
    auto Weak = MakeShared<TWeakPtr<FCombo>>();
    TSharedPtr<FCombo> Combo;
    Box.AddSlot().AutoHeight().Padding(0, 3, 0, 1)[SNew(STextBlock).Text(Text(Caption)).AutoWrapText(true)];
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 2)
    [SNew(SBox).MinDesiredHeight(34)
        [SAssignNew(Combo, SComboBox<TSharedPtr<FString>>)
            .OptionsSource(&Choices.Get()).ContentPadding(FMargin(9, 6))
            .OnComboBoxOpening_Lambda([Weak, Choices, Items = MoveTemp(Items)] {
                Choices->Reset();
                for (const FString& Id : Items()) Choices->Add(MakeShared<FString>(Id));
                if (const auto List = Weak->Pin()) List->RefreshOptions();
            })
            .OnGenerateWidget_Lambda([Choices, Label](TSharedPtr<FString> Item) -> TSharedRef<SWidget> {
                return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(*Item))];
            })
            .OnSelectionChanged_Lambda([Write](TSharedPtr<FString> Item, ESelectInfo::Type Reason) {
                if (Item && Reason != ESelectInfo::Direct) Write(*Item);
            })[SNew(STextBlock).Text_Lambda(MoveTemp(Current)).AutoWrapText(true)]]];
    *Weak = Combo;
}

void SBoingScreensaverEditor::Number(SVerticalBox& Box, const TCHAR* Caption, TFunction<FText()> Read,
    TFunction<bool(const FString&)> Write)
{
    Box.AddSlot().AutoHeight().Padding(0, 3, 0, 1)[SNew(STextBlock).Text(Text(Caption)).AutoWrapText(true)];
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 2)
    [SNew(SBox).MinDesiredHeight(34)
        [SNew(SEditableTextBox).Padding(FMargin(8, 6)).Text_Lambda(MoveTemp(Read))
            .OnTextCommitted_Lambda([this, Write](const FText& Input, ETextCommit::Type) {
                if (!Write(Input.ToString())) Feedback = Text(TEXT("Invalid value. Enter a number within the stated range."));
            })]];
}

void SBoingScreensaverEditor::Toggle(SVerticalBox& Box, const TCHAR* Caption, TFunction<bool()> Read,
    TFunction<void(bool)> Write)
{
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
        [SNew(SCheckBox).IsChecked_Lambda([Read] { return Read() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([Write](ECheckBoxState State) { Write(State == ECheckBoxState::Checked); })
            [SNew(STextBlock).Text(Text(Caption)).AutoWrapText(true)]]];
}

const FBoingScreensaverPreferences& SBoingScreensaverEditor::Options() const
{
    return DraftOptions ? DraftOptions.GetValue() : Owner->GetPresets().GetScreensaver();
}

FBoingScreensaverPreferences& SBoingScreensaverEditor::EditOptions()
{
    if (!DraftOptions) DraftOptions = Owner->GetPresets().GetScreensaver();
    return DraftOptions.GetValue();
}

bool SBoingScreensaverEditor::HasDraft() const
{
    return (DraftOptions && DraftOptions.GetValue() != Owner->GetPresets().GetScreensaver()) || Playlist != Baseline;
}

bool SBoingScreensaverEditor::ApplyDraft()
{
    if (Playlist != Baseline && !SavePlaylist(false)) return false;
    if (DraftOptions && !Owner->GetPresets().SaveScreensaver(DraftOptions.GetValue()))
    {
        LibraryFeedback();
        return false;
    }
    DraftOptions.Reset();
    return true;
}

void SBoingScreensaverEditor::DiscardDraft()
{
    DraftOptions.Reset();
    ReadPlaylist(PlaylistId);
}

FText SBoingScreensaverEditor::RecordLabel(const FString& Id) const
{
    FBoingPresetRecord Record;
    return Owner->GetPresets().Find(Id, Record) ? FText::FromString(Record.Name) : Text(TEXT("Unavailable preset"));
}

TArray<FString> SBoingScreensaverEditor::RecordIds(const TCHAR* Key, bool bAllowEmpty) const
{
    auto Ids = FBoingPresetLibrary::FactoryIds(Key);
    if (bAllowEmpty) Ids.Insert(FString(), 0);
    for (const auto& Record : Owner->GetPresets().Records)
        if (Record.Category == Key) Ids.Add(Record.Id);
    return Ids;
}

void SBoingScreensaverEditor::LibraryFeedback()
{
    Feedback = FText::FromString(Owner->GetPresets().Message);
}

void SBoingScreensaverEditor::ReadPlaylist(const FString& Id)
{
    FBoingPresetRecord Record;
    auto& Library = Owner->GetPresets();
    if (!Library.Find(Id, Record) || Record.Category != Category)
        Library.Find(Library.DefaultId(Category), Record);
    PlaylistId = Record.Id;
    Playlist = Baseline = Record.Playlist;
    Selected = Playlist.Entries.IsEmpty() ? INDEX_NONE : 0;
    RefreshRows();
}

void SBoingScreensaverEditor::LoadPlaylist(const FString& Id)
{
    if (Playlist != Baseline && !Boing::PresetDialogs::Confirm(ParentWindow(), TEXT("Change playlist"),
        TEXT("Discard unsaved changes to the edited playlist?"))) return;
    ReadPlaylist(Id);
}

bool SBoingScreensaverEditor::SavePlaylist(bool bAsNew)
{
    auto& Library = Owner->GetPresets();
    const FString Saved = bAsNew ? Library.CreatePlaylist(NameField->GetText().ToString(), Playlist)
        : Library.UpdatePlaylist(PlaylistId, Playlist) ? PlaylistId : FString();
    LibraryFeedback();
    if (Saved.IsEmpty())
    {
        if (Feedback.IsEmpty()) Feedback = Text(TEXT("Could not save. Use Save As for a factory playlist."));
        return false;
    }
    PlaylistId = Saved;
    Baseline = Playlist;
    return true;
}

void SBoingScreensaverEditor::AddEntry(const FString& Demonstration, int32 CopyIndex)
{
    if (Playlist.Entries.Num() >= FBoingPlaylist::MaxEntries)
    {
        Feedback = Text(TEXT("This playlist already has 128 entries."));
        return;
    }
    FBoingPlaylistEntry Entry = Playlist.Entries.IsValidIndex(CopyIndex)
        ? Playlist.Entries[CopyIndex] : FBoingPlaylistEntry{FString(), Demonstration, {}};
    Entry.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
    Selected = Playlist.Entries.Add(MoveTemp(Entry));
    RefreshRows();
}

void SBoingScreensaverEditor::RefreshRows()
{
    if (!Rows) return;
    Rows->ClearChildren();
    // The selector represents all entries without constructing one Slate tree per list row.
    Choice(*Rows, TEXT("Playlist entry"), [this] {
        TArray<FString> Ids;
        for (const auto& Entry : Playlist.Entries) Ids.Add(Entry.Id);
        return Ids;
    }, [this](const FString& Id) {
        const int32 Index = Playlist.Entries.IndexOfByPredicate([&Id](const auto& Entry) { return Entry.Id == Id; });
        return Playlist.Entries.IsValidIndex(Index) ? FText::Format(Text(TEXT("{0}. {1}")), FText::AsNumber(Index + 1),
            RecordLabel(Playlist.Entries[Index].DemonstrationId)) : Text(TEXT("No entry"));
    }, [this] {
        return Playlist.Entries.IsValidIndex(Selected) ? FText::Format(Text(TEXT("{0} of {1}  {2}")),
            FText::AsNumber(Selected + 1), FText::AsNumber(Playlist.Entries.Num()),
            RecordLabel(Playlist.Entries[Selected].DemonstrationId)) : Text(TEXT("No entries"));
    }, [this](const FString& Id) {
        Selected = Playlist.Entries.IndexOfByPredicate([&Id](const auto& Entry) { return Entry.Id == Id; });
    });
    Number(*Rows, TEXT("Selected entry duration (5–86400 seconds, blank uses default)"), [this] {
        if (Playlist.Entries.IsValidIndex(Selected) && Playlist.Entries[Selected].DurationSeconds)
            return FText::AsNumber(Playlist.Entries[Selected].DurationSeconds.GetValue(),
                &FNumberFormattingOptions::DefaultNoGrouping());
        return FText::GetEmpty();
    }, [this](const FString& Input) {
        if (!Playlist.Entries.IsValidIndex(Selected)) return false;
        auto& Duration = Playlist.Entries[Selected].DurationSeconds;
        if (Input.TrimStartAndEnd().IsEmpty()) { Duration.Reset(); return true; }
        double Seconds;
        if (!ReadNumber(Input, FBoingPlaylist::MinSeconds, FBoingPlaylist::MaxSeconds, Seconds)) return false;
        Duration = Seconds;
        return true;
    });
}

void SBoingScreensaverEditor::Construct(const FArguments& Args)
{
    Owner = Args._Owner;
    ParentWindow = Args._ParentWindow;
    const auto Body = SNew(SVerticalBox);
    const auto Editor = SNew(SVerticalBox);
    const auto Name = [this](const FString& Id) { return RecordLabel(Id); };
    const auto NumberText = [](double Value) {
        return FText::AsNumber(Value, &FNumberFormattingOptions::DefaultNoGrouping());
    };
    auto& Library = Owner->GetPresets();
    AddDemonstration = FBoingPresetLibrary::FactoryId(Demo);
    ReadPlaylist(Library.DefaultId(Category));

    Button(*Body, TEXT("Start Screensaver"), [this] {
        Owner->StartScreensaver();
        LibraryFeedback();
    }, TEXT("Applies the saved screensaver preferences temporarily. Escape restores the ordinary demonstration."));
    Toggle(*Body, TEXT("Start after application inactivity"), [this] { return Options().bAutomatic; },
        [this](bool bSet) { EditOptions().bAutomatic = bSet; });
    Number(*Body, TEXT("Idle timeout (5–86400 seconds)"), [this, NumberText] { return NumberText(Options().IdleSeconds); },
        [this](const FString& Input) { return ReadNumber(Input, 5, 86400, EditOptions().IdleSeconds); });
    Choice(*Body, TEXT("Screensaver playlist"), [this] { return RecordIds(Category, true); },
        [Name](const FString& Id) { return Id.IsEmpty() ? Text(TEXT("Use one demonstration")) : Name(Id); },
        [this, Name] { return Options().PlaylistId.IsEmpty() ? Text(TEXT("Use one demonstration")) : Name(Options().PlaylistId); },
        [this](const FString& Id) { auto& Draft = EditOptions(); Draft.PlaylistId = Id; if (!Id.IsEmpty()) Draft.DemonstrationId.Reset(); });
    Choice(*Body, TEXT("Single demonstration (clears playlist selection)"), [this] { return RecordIds(Demo, false); }, Name,
        [this, Name] { return Options().DemonstrationId.IsEmpty() ? Text(TEXT("Modern Original")) : Name(Options().DemonstrationId); },
        [this](const FString& Id) { auto& Draft = EditOptions(); Draft.DemonstrationId = Id; Draft.PlaylistId.Reset(); });
    static const TArray<FString> AudioNames{TEXT("Muted"), TEXT("Reduced"), TEXT("Demonstration volume")};
    Choice(*Body, TEXT("Temporary audio"), [] { return AudioNames; }, [](const FString& Id) { return FText::FromString(Id); },
        [this] { return FText::FromString(AudioNames[static_cast<int32>(Options().Audio)]); },
        [this](const FString& Id) { EditOptions().Audio = static_cast<EBoingScreensaverAudio>(AudioNames.IndexOfByKey(Id)); });
    Number(*Body, TEXT("Reduced volume fraction (0–1)"), [this, NumberText] { return NumberText(Options().ReducedVolume); },
        [this](const FString& Input) { return ReadNumber(Input, 0, 1, EditOptions().ReducedVolume); });
    Number(*Body, TEXT("Temporary FPS limit (-1 inherit, 0 unlimited, 15–360)"),
        [this, NumberText] { return NumberText(Options().Display.FrameLimit); }, [this](const FString& Input) {
            double Value;
            if (!ReadNumber(Input, -1, 360, Value) || (Value != -1 && Value != 0 && Value < 15)) return false;
            EditOptions().Display.FrameLimit = Value;
            return true;
        });
    Choice(*Body, TEXT("Temporary Display profile (window changes require manual confirmation)"),
        [this] { return RecordIds(TEXT("display"), true); },
        [Name](const FString& Id) { return Id.IsEmpty() ? Text(TEXT("Inherit ordinary display")) : Name(Id); },
        [this] {
            return Options().Display == FBoingDisplayProfile{} ? Text(TEXT("Inherit ordinary display"))
                : Text(TEXT("Temporary display values set"));
        },
        [this](const FString& Id) {
            FBoingPresetValue Display;
            if (Id.IsEmpty()) EditOptions().Display = {};
            else if (Owner->GetPresets().Resolve(Id, Display)) EditOptions().Display = Display.Display;
        });
    auto AddToggle = [this, Body](const TCHAR* Caption, bool FBoingScreensaverPreferences::* Member) {
        Toggle(*Body, Caption, [this, Member] { return Options().*Member; },
            [this, Member](bool bSet) { EditOptions().*Member = bSet; });
    };
    AddToggle(TEXT("Hide normal diagnostics"), &FBoingScreensaverPreferences::bHideDiagnostics);
    AddToggle(TEXT("Dismiss on keyboard input"), &FBoingScreensaverPreferences::bDismissKeyboard);
    AddToggle(TEXT("Dismiss on mouse movement"), &FBoingScreensaverPreferences::bDismissMouseMovement);
    AddToggle(TEXT("Dismiss on mouse button"), &FBoingScreensaverPreferences::bDismissMouseButtons);
    Button(*Body, TEXT("Save screensaver settings"), [this] {
        if (Owner->GetPresets().SaveScreensaver(Options())) DraftOptions.Reset();
        LibraryFeedback();
    });
    Button(*Body, TEXT("Restore Screensaver Defaults"), [this] {
        if (!Boing::PresetDialogs::Confirm(ParentWindow(), TEXT("Restore Screensaver Defaults"),
            TEXT("Replace local screensaver preferences with factory defaults? Saved playlists will remain available."))) return;
        if (Owner->GetPresets().SaveScreensaver({})) DraftOptions.Reset();
        LibraryFeedback();
    });
    Button(*Body, TEXT("Discard screensaver settings edits"), [this] { DraftOptions.Reset(); });

    Choice(*Editor, TEXT("Playlist to edit"), [this] { return RecordIds(Category, false); }, Name,
        [this, Name] { return Name(PlaylistId); }, [this](const FString& Id) { LoadPlaylist(Id); });
    Toggle(*Editor, TEXT("Repeat"), [this] { return Playlist.bRepeat; }, [this](bool bSet) { Playlist.bRepeat = bSet; });
    Toggle(*Editor, TEXT("Randomize order"), [this] { return Playlist.bShuffle; }, [this](bool bSet) { Playlist.bShuffle = bSet; });
    Number(*Editor, TEXT("Playlist default interval (5–86400 seconds)"),
        [this, NumberText] { return NumberText(Playlist.IntervalSeconds); },
        [this](const FString& Input) { return ReadNumber(Input, 5, 86400, Playlist.IntervalSeconds); });
    Editor->AddSlot().AutoHeight()[SAssignNew(Rows, SVerticalBox)];
    RefreshRows();
    Choice(*Editor, TEXT("Demonstration to add"), [this] { return RecordIds(Demo, false); }, Name,
        [this, Name] { return Name(AddDemonstration); }, [this](const FString& Id) { AddDemonstration = Id; });
    Button(*Editor, TEXT("Add entry"), [this] { AddEntry(AddDemonstration); });
    Button(*Editor, TEXT("Duplicate selected entry"), [this] {
        if (Playlist.Entries.IsValidIndex(Selected)) AddEntry({}, Selected);
    });
    Button(*Editor, TEXT("Remove selected entry"), [this] {
        if (!Playlist.Entries.IsValidIndex(Selected)) return;
        Playlist.Entries.RemoveAt(Selected);
        Selected = FMath::Min(Selected, Playlist.Entries.Num() - 1);
    });
    for (int32 Step : {-1, 1})
        Button(*Editor, Step < 0 ? TEXT("Move entry up") : TEXT("Move entry down"), [this, Step] {
            if (!Playlist.Entries.IsValidIndex(Selected) || !Playlist.Entries.IsValidIndex(Selected + Step)) return;
            Playlist.Entries.Swap(Selected, Selected + Step);
            Selected += Step;
        });
    Editor->AddSlot().AutoHeight().Padding(0, 2)
    [SNew(SBox).MinDesiredHeight(34)
        [SAssignNew(NameField, SEditableTextBox).Padding(FMargin(8, 6)).HintText(Text(TEXT("New playlist name")))]];
    Button(*Editor, TEXT("New playlist draft"), [this] {
        if (Playlist != Baseline && !Boing::PresetDialogs::Confirm(ParentWindow(), TEXT("New playlist"),
            TEXT("Discard unsaved changes to the edited playlist?"))) return;
        PlaylistId.Reset();
        Baseline = Playlist = {};
        Selected = INDEX_NONE;
        AddEntry(AddDemonstration);
        Feedback = Text(TEXT("Edit the new playlist and choose Save As."));
    });
    Button(*Editor, TEXT("Save playlist"), [this] { SavePlaylist(false); });
    Button(*Editor, TEXT("Save As playlist"), [this] { SavePlaylist(true); });
    Button(*Editor, TEXT("Duplicate saved playlist"), [this] {
        if (Playlist != Baseline) { Feedback = Text(TEXT("Save or discard playlist edits before duplicating.")); return; }
        const FString Id = Owner->GetPresets().Duplicate(PlaylistId, NameField->GetText().ToString());
        if (!Id.IsEmpty()) ReadPlaylist(Id);
        LibraryFeedback();
    });
    Button(*Editor, TEXT("Rename playlist"), [this] {
        Owner->GetPresets().Rename(PlaylistId, NameField->GetText().ToString(), false);
        LibraryFeedback();
    });
    Button(*Editor, TEXT("Set playlist as default"), [this] {
        Owner->GetPresets().SetDefault(Category, PlaylistId);
        LibraryFeedback();
    });
    Button(*Editor, TEXT("Delete playlist"), [this] {
        if (!Boing::PresetDialogs::Confirm(ParentWindow(), TEXT("Delete playlist"),
            TEXT("Delete this saved custom playlist and discard changes to its draft?"))) return;
        if (Owner->GetPresets().Remove(PlaylistId)) ReadPlaylist(Owner->GetPresets().DefaultId(Category));
        LibraryFeedback();
    });
    Button(*Editor, TEXT("Discard playlist edits"), [this] { ReadPlaylist(PlaylistId); });
    Editor->AddSlot().AutoHeight().Padding(0, 2)
    [SNew(SBox).MinDesiredHeight(34)
        [SAssignNew(PathField, SEditableTextBox).Padding(FMargin(8, 6)).HintText(Text(TEXT("Full playlist JSON file path")))]];
    Button(*Editor, TEXT("Export saved playlist"), [this] {
        Owner->GetPresets().Export(PlaylistId, PathField->GetText().ToString().TrimStartAndEnd());
        LibraryFeedback();
    });
    Button(*Editor, TEXT("Import playlist bundle"), [this] {
        if (Playlist != Baseline) { Feedback = Text(TEXT("Save or discard playlist edits before importing.")); return; }
        Boing::PresetDialogs::Import(ParentWindow(), Owner->GetPresets(),
            PathField->GetText().ToString().TrimStartAndEnd(), false);
        ReadPlaylist(PlaylistId);
        LibraryFeedback();
    });
    Body->AddSlot().AutoHeight().Padding(0, 3)
    [SNew(SExpandableArea).AreaTitle(Text(TEXT("Playlist editor"))).InitiallyCollapsed(true)
        .HeaderPadding(FMargin(7, 8)).BodyContent()[Editor]];
    Body->AddSlot().AutoHeight().Padding(0, 4)
    [SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Feedback; })];
    ChildSlot[Body];
}
