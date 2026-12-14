// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Dialogs keep choices visible until the user commits a preset operation.
#include "BoingPresetDialogs.h"

#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
using FOption = TSharedPtr<FString>;

/** Build all dialog actions with the established minimum and complete glyph padding. */
TSharedRef<SWidget> Action(const TCHAR* Name, TFunction<void()> Execute)
{
    return SNew(SBox).MinDesiredHeight(34)
        [SNew(SButton).Text(FText::FromString(Name)).ContentPadding(FMargin(10, 6))
            .HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([Action = MoveTemp(Execute)] {
                Action();
                return FReply::Handled();
            })];
}

/** Keep informational rows wrappable at the modal's current logical size. */
TSharedRef<SWidget> Text(const FString& Value)
{
    return SNew(STextBlock).Text(FText::FromString(Value)).AutoWrapText(true);
}

/** Give each preset modal an Escape handler ahead of its editable descendants. */
class SBoingModalContent final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBoingModalContent) {}
        SLATE_DEFAULT_SLOT(FArguments, Content)
    SLATE_END_ARGS()

    /** Bind the cancel destination to this content's own window. */
    void Construct(const FArguments& Args, const TSharedRef<SWindow>& InWindow)
    {
        Window = InWindow;
        ChildSlot[Args._Content.Widget];
    }

    bool SupportsKeyboardFocus() const override { return true; }

    /** A key held across creation of a modal must not dismiss it. */
    FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override
    {
        if (Event.GetKey() != EKeys::Escape) return FReply::Unhandled();
        if (!Event.IsRepeat())
        {
            auto& Slate = FSlateApplication::Get();
            if (Slate.AnyMenusVisible()) Slate.DismissAllMenus();
            else if (const auto Open = Window.Pin()) Open->RequestDestroyWindow();
        }
        return FReply::Handled();
    }

private:
    TWeakPtr<SWindow> Window;
};

/** Attach a scrollable body and fixed action bar to a parent-owned modal window. */
void Show(const TSharedRef<SWidget>& Parent, const TSharedRef<SWindow>& Window,
    const TSharedRef<SVerticalBox>& Body, const TSharedRef<SHorizontalBox>& Actions)
{
    auto& Slate = FSlateApplication::Get();
    if (!Slate.CanAddModalWindow()) return;
    const auto OwnerWindow = Slate.FindWidgetWindow(Parent);
    if (!OwnerWindow) return;
    const auto Content = SNew(SBoingModalContent, Window)
        [SNew(SBorder).Padding(14)
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox) + SScrollBox::Slot()[Body]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Actions]]];
    Window->SetContent(Content);
    Window->SetWidgetToFocusOnActivate(Content);
    Slate.AddModalWindow(Window, OwnerWindow);
}

/** Make an explicitly sized slate dialog centered over the game instead of the desktop. */
TSharedRef<SWindow> Modal(const FString& Title, float Height)
{
    return SNew(SWindow).Title(FText::FromString(Title)).ClientSize(FVector2D(700, Height))
        .AutoCenter(EAutoCenter::PreferredWorkArea).SupportsMinimize(false).SupportsMaximize(false);
}

/** Give every modal action a predictable hit area and modest separation. */
void AddAction(const TSharedRef<SHorizontalBox>& Row, const TCHAR* Name, TFunction<void()> Execute)
{
    Row->AddSlot().AutoWidth().Padding(0, 0, 7, 0)[Action(Name, MoveTemp(Execute))];
}

/** Present simple bounded choices. Platform close and an unavailable modal both cancel. */
int32 Choose(const TSharedRef<SWidget>& Parent, const FString& Title, const FString& Explanation,
    std::initializer_list<const TCHAR*> Choices)
{
    const auto Window = Modal(Title, 235);
    const TWeakPtr<SWindow> Lifetime = Window;
    auto Body = SNew(SVerticalBox);
    Body->AddSlot().AutoHeight()[Text(Explanation)];
    auto Row = SNew(SHorizontalBox);
    int32 Result = INDEX_NONE;
    int32 Index = 0;
    for (const TCHAR* Choice : Choices)
    {
        AddAction(Row, Choice, [Lifetime, &Result, Index] {
            Result = Index;
            if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
        });
        ++Index;
    }
    Show(Parent, Window, Body, Row);
    return Result;
}

/** Keep each selector's option array alive throughout its modal. */
struct FDialogSelect
{
    TArray<FOption> Options;
    FOption Selected;
};

/** Associate IDs with names without copying or changing any library records. */
TSharedRef<SWidget> Selector(TSharedRef<FDialogSelect> State, TFunction<FText(const FString&)> Caption)
{
    return SNew(SBox).MinDesiredHeight(34)
        [SNew(SComboBox<FOption>).OptionsSource(&State->Options).InitiallySelectedItem(State->Selected)
            .ContentPadding(FMargin(8, 6))
            .OnGenerateWidget_Lambda([Caption](FOption Id) -> TSharedRef<SWidget> {
                return SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
                    [SNew(STextBlock).Text(Caption(*Id)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)];
            }).OnSelectionChanged_Lambda([State](FOption Next, ESelectInfo::Type) {
                if (Next) State->Selected = Next;
            })[SNew(STextBlock).Text_Lambda([State, Caption] { return Caption(*State->Selected); })
                .OverflowPolicy(ETextOverflowPolicy::Ellipsis)]];
}

/** List the local dependents a shared component change can affect. */
FString Affected(const FBoingPresetLibrary& Library, const FString& Id)
{
    return FString::Join(Library.Dependents(Id), TEXT(", "));
}
}

Boing::PresetDialogs::EDraftChoice Boing::PresetDialogs::ReviewDraft(
    const TSharedRef<SWidget>& Parent, bool bDraft, bool bNamed, bool bExit)
{
    FString Explanation;
    if (bDraft) Explanation += TEXT("Some interface fields have unapplied changes. ");
    if (bNamed) Explanation += TEXT("The working configuration has changes that are separate from the saved preset. ");
    Explanation += bExit
        ? TEXT("Apply saves valid fields to working and closes. Discard closes with the last applied working values. Named presets stay as saved.")
        : TEXT("Apply saves valid fields to working and keeps this configuration open. Save a named snapshot if you want to reuse it. Discard Changes continues with the requested load. Cancel keeps the current fields.");
    const int32 Choice = Choose(Parent, TEXT("Unsaved preset or interface changes"), Explanation,
        {TEXT("Apply"), TEXT("Discard Changes"), TEXT("Cancel")});
    return Choice == 0 ? EDraftChoice::Apply : Choice == 1 ? EDraftChoice::Discard : EDraftChoice::Cancel;
}

bool Boing::PresetDialogs::Confirm(const TSharedRef<SWidget>& Parent, const FString& Title, const FString& Explanation)
{
    return Choose(Parent, Title, Explanation, {TEXT("Continue"), TEXT("Cancel")}) == 0;
}

FString Boing::PresetDialogs::Compose(const TSharedRef<SWidget>& Parent, FBoingPresetLibrary& Library,
    const FString& ExistingId, const FString& InitialName)
{
    FBoingPresetRecord Existing;
    if (!ExistingId.IsEmpty() && (!Library.Find(ExistingId, Existing) || Existing.Category != TEXT("demonstration")
        || ExistingId == FBoingPresetLibrary::FactoryId(TEXT("demonstration"))))
    {
        Library.Message = TEXT("Choose a custom demonstration to edit its components.");
        return {};
    }
    auto Links = Existing.Links.IsEmpty() ? FBoingPresetLibrary::FactoryLinks() : Existing.Links;
    TMap<FString, FString> NewNames;
    FString Name = InitialName;
    // Explicit component saves can rebuild the pickers without losing the other selections.
    for (;;)
    {
        enum class EAction { Cancel, SaveLinks, Snapshot, UpdateComponent, NewComponent };
        EAction Result = EAction::Cancel;
        FString CategoryAction;
        const auto Window = Modal(ExistingId.IsEmpty() ? TEXT("Create linked demonstration") : TEXT("Edit linked components"), 585);
        const TWeakPtr<SWindow> Lifetime = Window;
        auto Body = SNew(SVerticalBox);
        auto Footer = SNew(SHorizontalBox);
        TMap<FString, TSharedRef<FDialogSelect>> Picks;
        TMap<FString, TSharedRef<SEditableTextBox>> Names;
        Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Text(ExistingId.IsEmpty()
            ? TEXT("Choose a named preset for each category. Resolve differences against working values before saving a linked demonstration.")
            : TEXT("Changing links selects the named components. The saved demonstration's playback and interface settings remain in place."))];
        const auto NameBox = SNew(SEditableTextBox).Text(FText::FromString(Name)).HintText(FText::FromString(TEXT("New demonstration name")))
            .Padding(FMargin(7, 6));
        Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[SNew(SBox).MinDesiredHeight(34)[NameBox]];
        for (const auto& Category : FBoingPresetLibrary::RuntimeCategories())
        {
            if (Category == TEXT("demonstration")) continue;
            const auto Pick = MakeShared<FDialogSelect>();
            for (const auto& Id : FBoingPresetLibrary::FactoryIds(Category))
                Pick->Options.Add(MakeShared<FString>(Id));
            for (const auto& Record : Library.Records)
                if (Record.Category == Category) Pick->Options.Add(MakeShared<FString>(Record.Id));
            const auto* Match = Pick->Options.FindByPredicate([&](const auto& Id) { return *Id == Links.FindRef(Category); });
            Pick->Selected = Match ? *Match : Pick->Options[0];
            Picks.Add(Category, Pick);
            auto Caption = [&Library](const FString& Id) {
                FBoingPresetRecord Record;
                return FText::FromString(Library.Find(Id, Record) ? Record.Name : FString());
            };
            auto SelectRow = SNew(SHorizontalBox);
            const FString DisplayCategory = Category == TEXT("ball-set") ? TEXT("Ball Set") : Category;
            SelectRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(93)[Text(DisplayCategory)]];
            SelectRow->AddSlot().FillWidth(1)[Selector(Pick, Caption)];
            SelectRow->AddSlot().AutoWidth().Padding(7, 0, 0, 0)[Action(TEXT("Update shared"), [&, Category, Lifetime] {
                CategoryAction = Category; Result = EAction::UpdateComponent;
                if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
            })];
            auto NewRow = SNew(SHorizontalBox);
            const auto NewName = SNew(SEditableTextBox).Padding(FMargin(7, 6))
                .Text(FText::FromString(NewNames.FindRef(Category))).HintText(FText::FromString(TEXT("New component name")));
            Names.Add(Category, NewName);
            NewRow->AddSlot().FillWidth(1)[SNew(SBox).MinDesiredHeight(34)[NewName]];
            NewRow->AddSlot().AutoWidth().Padding(7, 0, 0, 0)[Action(TEXT("Save working component"), [&, Category, Lifetime] {
                CategoryAction = Category; Result = EAction::NewComponent;
                if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
            })];
            Body->AddSlot().AutoHeight().Padding(0, 3, 0, 0)[SelectRow];
            Body->AddSlot().AutoHeight().Padding(93, 2, 0, 4)[NewRow];
        }
        Body->AddSlot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([&Library, Picks] {
            TMap<FString, FString> Current;
            for (const auto& Item : Picks) Current.Add(Item.Key, *Item.Value->Selected);
            const auto Different = Library.DifferentComponents(Current);
            return FText::FromString(Different.IsEmpty() ? TEXT("Selected components match applied working values.")
                : TEXT("Selections differ from working in ") + FString::Join(Different, TEXT(", ")) + TEXT("."));
        })];
        if (!Library.Message.IsEmpty()) Body->AddSlot().AutoHeight().Padding(0, 7)[Text(Library.Message)];
        const auto Close = [&](const TCHAR* Label, EAction Selection) {
            AddAction(Footer, Label, [&, Selection, Lifetime] {
                Result = Selection;
                if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
            });
        };
        Close(ExistingId.IsEmpty() ? TEXT("Save linked") : TEXT("Save links only"), EAction::SaveLinks);
        Close(TEXT("Save working snapshot as new"), EAction::Snapshot);
        Close(TEXT("Cancel"), EAction::Cancel);
        Show(Parent, Window, Body, Footer);
        if (Result == EAction::Cancel) return {};
        for (const auto& Item : Picks) Links.Add(Item.Key, *Item.Value->Selected);
        for (const auto& Item : Names) NewNames.Add(Item.Key, Item.Value->GetText().ToString());
        Name = NameBox->GetText().ToString();
        if (Result == EAction::NewComponent)
        {
            const FString Id = Library.Create(CategoryAction, NewNames.FindRef(CategoryAction));
            if (!Id.IsEmpty()) Links.Add(CategoryAction, Id);
        }
        else if (Result == EAction::UpdateComponent)
        {
            const FString Id = Links.FindRef(CategoryAction);
            const FString Dependents = Affected(Library, Id);
            if (FBoingPresetLibrary::FactoryIds(CategoryAction).Contains(Id))
                Library.Message = TEXT("Factory components are immutable. Enter a name and save a new component.");
            else if (Boing::PresetDialogs::Confirm(Parent, TEXT("Update component from working"), Dependents.IsEmpty()
                ? TEXT("Replace this component's values with the applied working values?")
                : TEXT("Replace the shared values used by these presets? ") + Dependents))
                Library.Update(Id, true);
        }
        else if (Result == EAction::Snapshot)
        {
            const FString Id = Library.Create(TEXT("demonstration"), Name);
            if (!Id.IsEmpty()) return Id;
        }
        else if (!ExistingId.IsEmpty())
        {
            if (Library.EditLinks(ExistingId, Links)) return ExistingId;
        }
        else
        {
            const FString Id = Library.Create(TEXT("demonstration"), Name, Links);
            if (!Id.IsEmpty()) return Id;
        }
    }
}

bool Boing::PresetDialogs::Import(const TSharedRef<SWidget>& Parent, FBoingPresetLibrary& Library,
    const FString& Path, bool bLibrary)
{
    EBoingImportMode Mode = EBoingImportMode::Bundle;
    if (bLibrary)
    {
        const int32 ModeChoice = Choose(Parent, TEXT("Import library"),
            TEXT("Merge adds records with reviewed conflict choices. Restore replaces all custom records and user defaults. The working configuration and protected factory records stay in place."),
            {TEXT("Merge"), TEXT("Restore"), TEXT("Cancel")});
        if (ModeChoice == INDEX_NONE || ModeChoice == 2) return false;
        Mode = ModeChoice == 1 ? EBoingImportMode::Restore : EBoingImportMode::Merge;
    }
    FBoingImportPreview Preview;
    if (!Library.PreviewImport(Path, Mode, Preview)) return false;
    const auto Window = Modal(Mode == EBoingImportMode::Restore ? TEXT("Confirm full library restore") : TEXT("Import preview"), 480);
    const TWeakPtr<SWindow> Lifetime = Window;
    auto Body = SNew(SVerticalBox);
    auto Footer = SNew(SHorizontalBox);
    Body->AddSlot().AutoHeight().Padding(0, 0, 0, 9)[Text(FString::Printf(
        TEXT("Incoming records: %d. Local custom records: %d. Conflicts: %d."),
        Preview.IncomingCount, Preview.ExistingCount, Preview.Conflicts.Num()))];
    if (Mode == EBoingImportMode::Restore)
        Body->AddSlot().AutoHeight()[Text(TEXT("Restore removes local custom records and default assignments absent from the incoming library. Working settings are retained."))];
    TMap<FString, TSharedRef<FDialogSelect>> Picks;
    static const TCHAR* Names[] = {TEXT("Keep Existing"), TEXT("Replace"), TEXT("Import as New")};
    for (const auto& Conflict : Preview.Conflicts)
    {
        const auto Pick = MakeShared<FDialogSelect>();
        for (int32 Index = Conflict.bCanUseExisting ? 0 : 2; Index < 3; ++Index)
            Pick->Options.Add(MakeShared<FString>(FString::FromInt(Index)));
        Pick->Selected = Pick->Options[0];
        Picks.Add(Conflict.IncomingId, Pick);
        const FString Detail = FString::Printf(TEXT("%s: %s matches %s"), *Conflict.Category, *Conflict.IncomingName, *Conflict.ExistingName);
        Body->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Text(Detail)];
        if (!Conflict.Dependents.IsEmpty())
            Body->AddSlot().AutoHeight()[Text(TEXT("Replace affects dependent presets: ") + FString::Join(Conflict.Dependents, TEXT(", ")))];
        if (!Conflict.bCanUseExisting)
            Body->AddSlot().AutoHeight()[Text(TEXT("Identity and name point to different records, or categories differ. Import as New is available."))];
        Body->AddSlot().AutoHeight().Padding(0, 2)[Selector(Pick,
            [](const FString& Id) { return FText::FromString(Names[FCString::Atoi(*Id)]); })];
    }
    bool bApplied = false;
    AddAction(Footer, Mode == EBoingImportMode::Restore ? TEXT("Restore library") : TEXT("Apply import"), [&, Lifetime] {
        TMap<FString, EBoingConflictChoice> Choices;
        for (const auto& Item : Picks)
            Choices.Add(Item.Key, static_cast<EBoingConflictChoice>(FCString::Atoi(**Item.Value->Selected)));
        bApplied = Library.ApplyImport(Preview, Choices);
        if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
    });
    AddAction(Footer, TEXT("Cancel"), [Lifetime] {
        if (auto Open = Lifetime.Pin()) Open->RequestDestroyWindow();
    });
    Show(Parent, Window, Body, Footer);
    return bApplied;
}
