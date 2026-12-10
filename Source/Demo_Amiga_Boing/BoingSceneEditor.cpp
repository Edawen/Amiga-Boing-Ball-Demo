// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Slate implementation for transactional room, surface and lighting editing.
#include "BoingSceneEditor.h"

#include "BoingWorldSubsystem.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Misc/DefaultValueHelper.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
constexpr const TCHAR* SurfaceNames[] = {TEXT("Floor"), TEXT("Ceiling"), TEXT("Back"), TEXT("Left"), TEXT("Right")};
constexpr const TCHAR* PatternNames[] = {TEXT("Grid"), TEXT("Checkerboard"), TEXT("Solid")};
constexpr const TCHAR* LightTypes[] = {TEXT("Point"), TEXT("Spot"), TEXT("Rect"), TEXT("Directional"), TEXT("Sky")};

/** Format a compact, nonlocalized label consistently with the surrounding controls. */
FText Label(const TCHAR* Text)
{
    return FText::FromString(Text);
}

/** Enumerate a fixed menu whose IDs are the values in its declared order. */
template <SIZE_T Count>
TArray<TPair<FString, FText>> EnumOptions(const TCHAR* const (&Names)[Count])
{
    TArray<TPair<FString, FText>> Options;
    for (int32 Index = 0; Index < static_cast<int32>(Count); ++Index)
        Options.Emplace(FString::FromInt(Index), Label(Names[Index]));
    return Options;
}
}

void SBoingSceneEditor::Construct(const FArguments& Arguments)
{
    Owner = Arguments._Owner;
    OnApplied = Arguments._OnApplied;
    Sections = SNew(SVerticalBox);
    RoomFields = Section(TEXT("Room"));
    MaterialFields = Section(TEXT("Materials"));
    LightingFields = Section(TEXT("Lighting"));
    ReflectionFields = Section(TEXT("Reflections"));
    const auto Dirty = TAttribute<bool>::CreateLambda([this] { return HasDraft(); });
    Sections->AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(Label(TEXT("Preview scene")), [this] { Preview(); }, Dirty)]
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(TAttribute<FText>::CreateLambda([this] {
            return Label(bConfirmReset ? TEXT("Apply and reset") : TEXT("Apply scene"));
        }), [this] { Apply(); }, Dirty)]
        + SHorizontalBox::Slot().FillWidth(1)
        [Button(Label(TEXT("Discard scene")), [this] { ResetDraft(); }, Dirty)]
    ];
    Sections->AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SBox).Visibility_Lambda([this] {
            return bConfirmReset ? EVisibility::Visible : EVisibility::Collapsed;
        })
        [Button(Label(TEXT("Cancel reset")), [this] {
            bConfirmReset = false;
            Feedback = Label(TEXT("Reset canceled. Scene edits are still staged."));
        })]
    ];
    Sections->AddSlot().AutoHeight().Padding(0, 3)
    [
        SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Feedback; })
    ];
    ChildSlot[Sections.ToSharedRef()];
    ResetDraft();
}

bool SBoingSceneEditor::HasDraft() const
{
    const auto& Working = Owner->GetPresets().Working;
    return !InvalidFields.IsEmpty() || !StagedBallSet.IsEmpty() || Draft.Room != Working.Room
        || Draft.RoomMaterial != Working.RoomMaterial || Draft.Surfaces != Working.Surfaces
        || Draft.Lighting != Working.Lighting;
}

bool SBoingSceneEditor::ReadDraft(FBoingPresetValue& Out) const
{
    return ReadDraft(Owner->GetPresets().Working, Out);
}

bool SBoingSceneEditor::ReadDraft(const FBoingPresetValue& Base, FBoingPresetValue& Out) const
{
    if (!InvalidFields.IsEmpty()) return false;
    auto Next = Base;
    Next.Room = Draft.Room;
    Next.RoomMaterial = Draft.RoomMaterial;
    Next.Surfaces = Draft.Surfaces;
    Next.Lighting = Draft.Lighting;
    if (!StagedBallSet.IsEmpty())
    {
        auto& Library = Owner->GetPresets();
        FBoingPresetRecord Record;
        if (!Library.Find(StagedBallSet, Record) || Record.Category != TEXT("ball-set")) return false;
        Next.BallSet = Record.Value.BallSet;
        if (StagedBallSet == FBoingPresetLibrary::FactoryId(TEXT("ball-set")))
        {
            FBoingPresetValue Original;
            if (!Library.Resolve(StagedBallSet, Original)) return false;
            Next.Ball = Original.Ball;
            Next.Material = Original.Material;
            Next.Settings.Physics.InitialVelocity = Original.Settings.Physics.InitialVelocity;
            Next.Settings.Physics.AngularVelocity = Original.Settings.Physics.AngularVelocity;
        }
    }
    if (!Next.Room.IsValid() || !Next.RoomMaterial.IsValid() || !Next.Lighting.IsValid()
        || Next.Surfaces.Num() != FBoingRoomDefinition::SurfaceCount) return false;
    for (const auto& Material : Next.Surfaces)
        if (!Material.IsValid()) return false;
    const auto& Library = Owner->GetPresets();
    if ((Next.Room.Materials != Library.Working.Room.Materials || Next.Surfaces != Library.Working.Surfaces
        || Next.Room.RecommendedBallSet != Library.Working.Room.RecommendedBallSet)
        && !Library.ResolveRoom(Next)) return false;
    Out = MoveTemp(Next);
    return true;
}

void SBoingSceneEditor::ResetDraft()
{
    if (!Owner) return;
    if (bPreviewActive) Owner->DiscardScenePreview();
    Draft = Owner->GetPresets().Working;
    InvalidFields.Reset();
    StagedBallSet.Reset();
    Feedback = FText::GetEmpty();
    bConfirmReset = false;
    bPreviewActive = false;
    if (!Light()) SelectedLight = Draft.Lighting.Lights.IsEmpty() ? 0 : Draft.Lighting.Lights[0].Id;
    PopulateRoom();
    PopulateMaterials();
    PopulateLighting();
    PopulateReflection();
}

TSharedRef<SVerticalBox> SBoingSceneEditor::Section(const TCHAR* Name)
{
    const auto Content = SNew(SVerticalBox);
    Sections->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
    [
        SNew(SExpandableArea).AreaTitle(Label(Name)).InitiallyCollapsed(true)
        .HeaderPadding(FMargin(7, 8)).Padding(FMargin(6, 4)).BodyContent()[Content]
    ];
    return Content;
}

TSharedRef<SEditableTextBox> SBoingSceneEditor::Field(SVerticalBox& Box, const TCHAR* Name, const FString& Initial,
    TFunction<bool(const FString&)> Accept)
{
    TSharedPtr<SEditableTextBox> Input;
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
        [SNew(STextBlock).Text(Label(Name)).AutoWrapText(true)]
        + SHorizontalBox::Slot().AutoWidth()
        [
            SNew(SBox).WidthOverride(125).MinDesiredHeight(34)
            [
                SAssignNew(Input, SEditableTextBox).Text(FText::FromString(Initial)).Padding(FMargin(6, 6))
                .OnTextChanged_Lambda([this, Key = FString(Name), Accept = MoveTemp(Accept)](const FText& Text) {
                    Changed();
                    if (Accept(Text.ToString())) InvalidFields.Remove(Key);
                    else InvalidFields.Add(Key);
                })
            ]
        ]
    ];
    return Input.ToSharedRef();
}

void SBoingSceneEditor::Number(SVerticalBox& Box, const TCHAR* Name, double Initial, double Min, double Max,
    TFunction<void(double)> Accept)
{
    const FString Original = FString::SanitizeFloat(Initial);
    Field(Box, Name, Original, [Original, Initial, Min, Max, Accept = MoveTemp(Accept)](const FString& Text) {
        if (Text == Original)
        {
            Accept(Initial);
            return true;
        }
        double Value;
        if (!FDefaultValueHelper::ParseDouble(Text, Value) || !FMath::IsFinite(Value)
            || Value < Min || Value > Max) return false;
        Accept(Value);
        return true;
    });
}

void SBoingSceneEditor::Proportion(SVerticalBox& Box, const TCHAR* Name, TFunction<float()> Read,
    TFunction<void(float)> Accept)
{
    const auto Input = Field(Box, Name, FString::SanitizeFloat(Read()), [Accept = MoveTemp(Accept)](const FString& Text) {
        double Value;
        if (!FDefaultValueHelper::ParseDouble(Text, Value) || !FMath::IsFinite(Value) || Value < 0 || Value > 1)
            return false;
        Accept(static_cast<float>(Value));
        return true;
    });
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 3)
    [
        SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
        [SNew(SSlider).Value_Lambda([Read = MoveTemp(Read)] { return Read(); })
            .ToolTipText(Label(Name)).OnValueChanged_Lambda([Input](float Value) {
                Input->SetText(FText::FromString(FString::SanitizeFloat(Value)));
            })]
    ];
}

void SBoingSceneEditor::Color(SVerticalBox& Box, const TCHAR* Name, FLinearColor Initial,
    TFunction<void(FLinearColor)> Accept)
{
    const FString Original = TEXT("#") + Initial.ToFColorSRGB().ToHex().Left(6);
    const auto Input = Field(Box, Name, Original, [Original, Initial, Accept = MoveTemp(Accept)](FString Text) {
        if (Text.Equals(Original, ESearchCase::IgnoreCase))
        {
            Accept(Initial);
            return true;
        }
        Text.RemoveFromStart(TEXT("#"));
        if (Text.Len() != 6) return false;
        for (TCHAR Character : Text)
            if (!FChar::IsHexDigit(Character)) return false;
        Accept(FLinearColor::FromSRGBColor(FColor::FromHex(Text)));
        return true;
    });
    constexpr const TCHAR* Colors[] = {TEXT("FFFFFF"), TEXT("20242A"), TEXT("CA162F"),
        TEXT("26A45C"), TEXT("4393C6"), TEXT("FFBF67")};
    const auto Palette = SNew(SHorizontalBox);
    for (const TCHAR* Hex : Colors)
    {
        const FString Value = TEXT("#") + FString(Hex);
        Palette->AddSlot().FillWidth(1).Padding(0, 0, 3, 0)
        [
            SNew(SBox).MinDesiredHeight(34)
            [SNew(SButton).ContentPadding(FMargin(3)).ToolTipText(FText::FromString(Value))
                .OnClicked_Lambda([Input, Value] {
                    Input->SetText(FText::FromString(Value));
                    return FReply::Handled();
                })
                [SNew(SColorBlock).Color(FLinearColor::FromSRGBColor(FColor::FromHex(Hex)))
                    .Size(FVector2D(15, 16))]]
        ];
    }
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 3)[Palette];
}

TSharedRef<SWidget> SBoingSceneEditor::Button(TAttribute<FText> Text, TFunction<void()> Action,
    TAttribute<bool> Enabled)
{
    return SNew(SBox).MinDesiredHeight(34)
    [
        SNew(SButton).ContentPadding(FMargin(8, 6)).VAlign(VAlign_Center).HAlign(HAlign_Center)
        .IsEnabled(Enabled).OnClicked_Lambda([Action = MoveTemp(Action)] {
            Action();
            return FReply::Handled();
        })
        [SNew(STextBlock).Text(Text).AutoWrapText(true)]
    ];
}

TSharedRef<SWidget> SBoingSceneEditor::Choice(TFunction<FText()> Current,
    TFunction<TArray<FChoice>()> Options, TFunction<void(const FString&)> Select)
{
    return SNew(SBox).MinDesiredHeight(34)
    [
        SNew(SComboButton).ContentPadding(FMargin(8, 6))
        .OnGetMenuContent_Lambda([Options = MoveTemp(Options), Select = MoveTemp(Select)] {
            FMenuBuilder Menu(true, nullptr);
            for (const auto& Option : Options())
                Menu.AddMenuEntry(Option.Value, FText::GetEmpty(), FSlateIcon(), FUIAction(
                    FExecuteAction::CreateLambda([Select, Id = Option.Key] { Select(Id); })));
            return Menu.MakeWidget();
        })
        .ButtonContent()[SNew(STextBlock).Text_Lambda(MoveTemp(Current)).AutoWrapText(true)]
    ];
}

void SBoingSceneEditor::Check(SVerticalBox& Box, const TCHAR* Name,
    TFunction<bool()> Read, TFunction<void(bool)> Set)
{
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SBox).MinDesiredHeight(34).VAlign(VAlign_Center)
        [
            SNew(SCheckBox).IsChecked_Lambda([Read = MoveTemp(Read)] {
                return Read() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
            })
            .OnCheckStateChanged_Lambda([this, Set = MoveTemp(Set)](ECheckBoxState State) {
                Changed();
                Set(State == ECheckBoxState::Checked);
            })
            [SNew(STextBlock).Text(Label(Name))]
        ]
    ];
}

TArray<SBoingSceneEditor::FChoice> SBoingSceneEditor::PresetOptions(
    const TCHAR* Category, const TCHAR* EmptyLabel) const
{
    const auto& Library = Owner->GetPresets();
    TArray<FChoice> Options;
    Options.Emplace(FString(), Label(EmptyLabel));
    for (const FString& Id : FBoingPresetLibrary::FactoryIds(Category))
    {
        FBoingPresetRecord Record;
        if (Library.Find(Id, Record)) Options.Emplace(Id, FText::FromString(Record.Name));
    }
    for (const auto& Record : Library.Records)
        if (Record.Category == Category) Options.Emplace(Record.Id, FText::FromString(Record.Name));
    return Options;
}

FText SBoingSceneEditor::PresetName(const FString& Id, const TCHAR* EmptyLabel) const
{
    if (Id.IsEmpty()) return Label(EmptyLabel);
    FBoingPresetRecord Record;
    return Owner->GetPresets().Find(Id, Record) ? FText::FromString(Record.Name) : Label(TEXT("Missing preset"));
}

void SBoingSceneEditor::PopulateRoom()
{
    auto& Box = *RoomFields;
    Box.ClearChildren();
    constexpr const TCHAR* Axes[] = {TEXT("Width (cm)"), TEXT("Depth (cm)"), TEXT("Height (cm)")};
    for (int32 Axis = 0; Axis < 3; ++Axis)
        Number(Box, Axes[Axis], Draft.Room.Size[Axis], FBoingRoomDefinition::MinimumSize,
            FBoingRoomDefinition::MaximumSize, [this, Axis](double Value) { Draft.Room.Size[Axis] = Value; });
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return FText::Format(Label(TEXT("Recommended Ball Set: {0}")),
                PresetName(Draft.Room.RecommendedBallSet, TEXT("None"))); },
            [this] { return PresetOptions(TEXT("ball-set"), TEXT("None")); },
            [this](const FString& Id) {
                Changed();
                Draft.Room.RecommendedBallSet = Id;
                StagedBallSet.Reset();
            })
    ];
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Button(Label(TEXT("Stage recommended Ball Set")), [this] {
            Changed();
            StagedBallSet = Draft.Room.RecommendedBallSet;
            Feedback = Label(TEXT("Recommended Ball Set staged. Apply scene to load it."));
        }, TAttribute<bool>::CreateLambda([this] {
            return !Draft.Room.RecommendedBallSet.IsEmpty() && StagedBallSet != Draft.Room.RecommendedBallSet;
        }))
    ];
}

void SBoingSceneEditor::PopulateMaterials()
{
    auto& Box = *MaterialFields;
    Box.ClearChildren();
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return Label(SurfaceNames[Surface]); }, [] { return EnumOptions(SurfaceNames); },
            [this](const FString& Id) { SelectSurface(FCString::Atoi(*Id)); })
    ];
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return PresetName(Draft.Room.Materials[Surface], TEXT("Local override")); },
            [this] { return PresetOptions(TEXT("room-material"), TEXT("Local override")); },
            [this](const FString& Id) { AssignMaterial(Id); })
    ];
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [Button(Label(TEXT("Apply to all surfaces")), [this] { ApplyMaterialToAll(); })];
    if (!Draft.Room.Materials[Surface].IsEmpty()) return;

    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return Label(PatternNames[static_cast<int32>(Draft.Surfaces[Surface].Pattern)]); },
            [] { return EnumOptions(PatternNames); }, [this](const FString& Id) {
                Changed();
                EditMaterial(Surface, [&Id](auto& Material) {
                    Material.Pattern = static_cast<EBoingRoomPattern>(FCString::Atoi(*Id));
                });
            })
    ];
    const auto& Material = Draft.Surfaces[Surface];
    constexpr const TCHAR* Axes[] = {TEXT("Cell width (cm)"), TEXT("Cell depth (cm)")};
    for (int32 Axis = 0; Axis < 2; ++Axis)
        Number(Box, Axes[Axis], Material.CellSize[Axis], 5, 5000,
            [this, Axis](double Value) { EditMaterial(Surface, [=](auto& Edit) { Edit.CellSize[Axis] = Value; }); });
    struct FNumber { const TCHAR* Name; float FBoingRoomMaterial::*Member; double Min; double Max; };
    constexpr FNumber Numbers[] = {
        {TEXT("Grid spacing (cm)"), &FBoingRoomMaterial::GridSpacing, 5, 5000},
        {TEXT("Grid width (cm)"), &FBoingRoomMaterial::GridWidth, 0.01, 2500},
        {TEXT("Metallic"), &FBoingRoomMaterial::Metallic, 0, 1},
        {TEXT("Roughness"), &FBoingRoomMaterial::Roughness, 0, 1},
        {TEXT("Specular"), &FBoingRoomMaterial::Specular, 0, 1}
    };
    for (const auto& Definition : Numbers)
    {
        const auto Accept = [this, Member = Definition.Member](double Value) {
            EditMaterial(Surface, [=](auto& Edit) { Edit.*Member = static_cast<float>(Value); });
        };
        if (Definition.Max == 1)
            Proportion(Box, Definition.Name, [this, Member = Definition.Member] {
                return Draft.Surfaces[Surface].*Member;
            }, Accept);
        else Number(Box, Definition.Name, Material.*Definition.Member, Definition.Min, Definition.Max, Accept);
    }
    struct FColorField { const TCHAR* Name; FLinearColor FBoingRoomMaterial::*Member; };
    constexpr FColorField Colors[] = {
        {TEXT("Primary (#RRGGBB)"), &FBoingRoomMaterial::Primary},
        {TEXT("Secondary (#RRGGBB)"), &FBoingRoomMaterial::Secondary},
        {TEXT("Grid color (#RRGGBB)"), &FBoingRoomMaterial::GridColor}
    };
    for (const auto& Definition : Colors)
        Color(Box, Definition.Name, Material.*Definition.Member,
            [this, Member = Definition.Member](FLinearColor Value) {
                EditMaterial(Surface, [=](auto& Edit) { Edit.*Member = Value; });
            });
    Check(Box, TEXT("Overlay grid"), [this] { return Draft.Surfaces[Surface].bGridOverlay; },
        [this](bool bEnabled) { EditMaterial(Surface, [=](auto& Edit) { Edit.bGridOverlay = bEnabled; }); });
}

void SBoingSceneEditor::SelectSurface(int32 Index)
{
    if (Index == Surface || !CanSwitch()) return;
    Surface = Index;
    PopulateMaterials();
}

void SBoingSceneEditor::AssignMaterial(const FString& Id)
{
    if (!CanSwitch() || Draft.Room.Materials[Surface] == Id) return;
    if (!Id.IsEmpty())
    {
        FBoingPresetRecord Record;
        if (!Owner->GetPresets().Find(Id, Record) || Record.Category != TEXT("room-material")) return;
        Draft.Surfaces[Surface] = Record.Value.RoomMaterial;
    }
    Changed();
    Draft.Room.Materials[Surface] = Id;
    Draft.RoomMaterial = Draft.Surfaces[Surface];
    PopulateMaterials();
    PopulateReflection();
}

void SBoingSceneEditor::ApplyMaterialToAll()
{
    if (!CanSwitch()) return;
    const auto Selected = Draft.Surfaces[Surface];
    const auto Reference = Draft.Room.Materials[Surface];
    Changed();
    Draft.Surfaces.Init(Selected, FBoingRoomDefinition::SurfaceCount);
    Draft.Room.Materials.Init(Reference, FBoingRoomDefinition::SurfaceCount);
    Draft.RoomMaterial = Selected;
    PopulateReflection();
}

void SBoingSceneEditor::EditMaterial(int32 Index, TFunctionRef<void(FBoingRoomMaterial&)> Edit)
{
    auto& Material = Draft.Surfaces[Index];
    const auto Previous = Material;
    Edit(Material);
    if (Material != Previous) Draft.RoomMaterial = Material;
}

void SBoingSceneEditor::PopulateReflection()
{
    auto& Box = *ReflectionFields;
    Box.ClearChildren();
    constexpr int32 Floor = static_cast<int32>(EBoingSurface::Floor);
    if (!Draft.Room.Materials[Floor].IsEmpty())
    {
        Box.AddSlot().AutoHeight().Padding(0, 2)
        [Button(Label(TEXT("Use local floor material override")), [this] {
            if (!CanSwitch()) return;
            SelectSurface(Floor);
            AssignMaterial(FString());
        })];
        return;
    }
    Proportion(Box, TEXT("Floor reflection strength"), [this] { return Draft.Surfaces[Floor].Reflection; },
        [this](float Value) { EditMaterial(Floor, [=](auto& Edit) { Edit.Reflection = Value; }); });
}

FBoingLight* SBoingSceneEditor::Light()
{
    return Draft.Lighting.Lights.FindByPredicate([this](const auto& Item) { return Item.Id == SelectedLight; });
}

void SBoingSceneEditor::PopulateLighting()
{
    auto& Box = *LightingFields;
    Box.ClearChildren();
    if (Draft.Lighting.bAuthored)
    {
        Box.AddSlot().AutoHeight().Padding(0, 2)
        [Button(Label(TEXT("Customize lighting")), [this] {
            if (!CanSwitch()) return;
            Changed();
            Draft.Lighting.bAuthored = false;
            AddLight(false);
        })];
        return;
    }
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(Label(TEXT("Add light")), [this] { AddLight(false); },
            Draft.Lighting.Lights.Num() < FBoingLighting::MaxLights)]
        + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)
        [Button(Label(TEXT("Duplicate")), [this] { AddLight(true); },
            Light() && Draft.Lighting.Lights.Num() < FBoingLighting::MaxLights)]
        + SHorizontalBox::Slot().FillWidth(1)
        [Button(Label(TEXT("Remove")), [this] { RemoveLight(); }, Light() != nullptr)]
    ];
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [Button(Label(TEXT("Use original lighting")), [this] {
        if (!CanSwitch()) return;
        Changed();
        Draft.Lighting = {};
        SelectedLight = 0;
        PopulateLighting();
    })];
    const auto* Current = Light();
    if (!Current) return;
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return Light() ? FText::FromString(Light()->Name) : Label(TEXT("Select light")); },
            [this] {
                TArray<FChoice> Options;
                for (const auto& Item : Draft.Lighting.Lights)
                    Options.Emplace(FString::FromInt(Item.Id), FText::FromString(Item.Name));
                return Options;
            }, [this](const FString& Id) {
                if (!CanSwitch()) return;
                SelectedLight = FCString::Atoi(*Id);
                PopulateLighting();
            })
    ];
    Field(Box, TEXT("Light name"), Current->Name, [this](const FString& Name) {
        if (Name.IsEmpty() || Name.Len() > 80 || !Name.Equals(Name.TrimStartAndEnd(), ESearchCase::CaseSensitive))
            return false;
        for (TCHAR Character : Name)
            if (Character < 32 || Character == 127) return false;
        Light()->Name = Name;
        return true;
    });
    Box.AddSlot().AutoHeight().Padding(0, 2)
    [
        Choice([this] { return Light() ? Label(LightTypes[static_cast<int32>(Light()->Type)]) : FText::GetEmpty(); },
            [] { return EnumOptions(LightTypes); }, [this](const FString& Id) {
                if (!CanSwitch() || !Light()) return;
                const auto Type = static_cast<EBoingLightType>(FCString::Atoi(*Id));
                for (const auto& Item : Draft.Lighting.Lights)
                {
                    if (Type == EBoingLightType::Sky && Item.Type == Type && Item.Id != SelectedLight)
                    {
                        Feedback = Label(TEXT("Only one skylight is supported."));
                        return;
                    }
                }
                Changed();
                Light()->Type = Type;
                if (Type == EBoingLightType::Sky && Light()->Intensity > 20) Light()->Intensity = 1;
                PopulateLighting();
            })
    ];
    struct FFlag { const TCHAR* Name; bool FBoingLight::*Member; };
    constexpr FFlag Flags[] = {
        {TEXT("Enabled"), &FBoingLight::bEnabled},
        {TEXT("Cast shadows"), &FBoingLight::bCastShadows},
        {TEXT("Use color temperature"), &FBoingLight::bUseTemperature}
    };
    for (const auto& Flag : Flags)
        Check(Box, Flag.Name, [this, Member = Flag.Member] { return Light() && Light()->*Member; },
            [this, Member = Flag.Member](bool Value) { if (auto* Item = Light()) Item->*Member = Value; });
    Color(Box, TEXT("Light color (#RRGGBB)"), Current->Color,
        [this](FLinearColor Value) { if (auto* Item = Light()) Item->Color = Value; });

    const auto Type = Current->Type;
    const bool bLocal = Type == EBoingLightType::Point || Type == EBoingLightType::Spot || Type == EBoingLightType::Rect;
    const bool bRotatable = Type == EBoingLightType::Spot || Type == EBoingLightType::Rect || Type == EBoingLightType::Directional;
    constexpr const TCHAR* Positions[] = {TEXT("Light X (cm)"), TEXT("Light Y (cm)"), TEXT("Light Z (cm)")};
    constexpr const TCHAR* Angles[] = {TEXT("Pitch (degrees)"), TEXT("Yaw (degrees)"), TEXT("Roll (degrees)")};
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        if (bLocal)
            Number(Box, Positions[Axis], Current->Position[Axis], -20000, 20000,
                [this, Axis](double Value) { if (auto* Item = Light()) Item->Position[Axis] = Value; });
        if (bRotatable)
            Number(Box, Angles[Axis], Current->Angles[Axis], -360, 360,
                [this, Axis](double Value) { if (auto* Item = Light()) Item->Angles[Axis] = Value; });
    }
    const auto AddNumber = [this, &Box, Current](const TCHAR* Name, float FBoingLight::*Member, double Min, double Max) {
        Number(Box, Name, Current->*Member, Min, Max,
            [this, Member](double Value) { if (auto* Item = Light()) Item->*Member = static_cast<float>(Value); });
    };
    AddNumber(TEXT("Temperature (K)"), &FBoingLight::Temperature, 1000, 15000);
    const TCHAR* Intensity = bLocal ? TEXT("Intensity (lumens)")
        : Type == EBoingLightType::Directional ? TEXT("Intensity (lux)") : TEXT("Sky multiplier");
    AddNumber(Intensity, &FBoingLight::Intensity, 0, Type == EBoingLightType::Sky ? 20 : 100000);
    if (bLocal) AddNumber(TEXT("Range (cm)"), &FBoingLight::AttenuationRadius, 1, 15000);
    if (Type == EBoingLightType::Point || Type == EBoingLightType::Spot)
        AddNumber(TEXT("Source radius (cm)"), &FBoingLight::SourceRadius, 0, 2500);
    if (Type == EBoingLightType::Rect)
    {
        AddNumber(TEXT("Emitter width (cm)"), &FBoingLight::SourceWidth, 1, 5000);
        AddNumber(TEXT("Emitter height (cm)"), &FBoingLight::SourceHeight, 1, 5000);
    }
    if (Type == EBoingLightType::Spot)
    {
        AddNumber(TEXT("Inner cone (degrees)"), &FBoingLight::InnerConeAngle, 0, 89);
        AddNumber(TEXT("Outer cone (degrees)"), &FBoingLight::OuterConeAngle, 1, 89);
    }
}

void SBoingSceneEditor::AddLight(bool bDuplicate)
{
    if (!CanSwitch() || Draft.Lighting.Lights.Num() >= FBoingLighting::MaxLights) return;
    FBoingLight Added;
    if (bDuplicate)
    {
        const auto* Current = Light();
        if (!Current || Current->Type == EBoingLightType::Sky)
        {
            Feedback = Label(TEXT("Only one skylight is supported."));
            return;
        }
        Added = *Current;
    }
    Added.Id = 1;
    while (Draft.Lighting.Lights.ContainsByPredicate([&Added](const auto& Item) { return Item.Id == Added.Id; }))
        ++Added.Id;
    Added.Name = bDuplicate ? Added.Name.Left(75).TrimEnd() + TEXT(" copy")
        : FString::Printf(TEXT("Light %d"), Added.Id);
    Changed();
    SelectedLight = Added.Id;
    Draft.Lighting.Lights.Add(MoveTemp(Added));
    PopulateLighting();
}

void SBoingSceneEditor::RemoveLight()
{
    if (!CanSwitch()) return;
    Changed();
    auto& Lights = Draft.Lighting.Lights;
    Lights.RemoveAll([this](const auto& Item) { return Item.Id == SelectedLight; });
    SelectedLight = Lights.IsEmpty() ? 0 : Lights[0].Id;
    PopulateLighting();
}

void SBoingSceneEditor::Preview()
{
    auto Value = Owner->GetPresets().Working;
    if (!CanSwitch()) return;
    Value.Surfaces = Draft.Surfaces;
    Value.Room.Materials = Draft.Room.Materials;
    Value.Lighting = Draft.Lighting;
    if (Owner->PreviewScene(Value))
    {
        bPreviewActive = true;
        Feedback = Label(TEXT("Previewing materials and lighting at the applied room size."));
    }
    else Feedback = Label(TEXT("Preview rejected. Check materials, lighting and referenced presets."));
}

void SBoingSceneEditor::Apply()
{
    FBoingPresetValue Value;
    if (!CanSwitch()) return;
    if (!ReadDraft(Value))
    {
        Feedback = Label(TEXT("Cannot apply. Check room, light, surface and preset values."));
        return;
    }
    const bool bReset = Value.Room.Size != Owner->GetPresets().Working.Room.Size || !StagedBallSet.IsEmpty();
    if (bReset && !bConfirmReset)
    {
        bConfirmReset = true;
        Feedback = Label(TEXT("Changing room dimensions or loading the Ball Set resets playback. Apply and reset, discard the scene draft, or cancel."));
        return;
    }
    if (!Owner->ApplyConfiguration(Value, bReset))
    {
        const auto& Message = Owner->GetPresets().Message;
        Feedback = Message.IsEmpty() ? Label(TEXT("Scene configuration rejected.")) : FText::FromString(Message);
        return;
    }
    ResetDraft();
    OnApplied.ExecuteIfBound();
    Feedback = Label(TEXT("Scene applied."));
}

void SBoingSceneEditor::Changed()
{
    Feedback = FText::GetEmpty();
    bConfirmReset = false;
}

bool SBoingSceneEditor::CanSwitch()
{
    if (InvalidFields.IsEmpty()) return true;
    Feedback = FText::Format(Label(TEXT("Check the value for {0}.")), FText::FromString(*InvalidFields.CreateConstIterator()));
    return false;
}
