// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validation, component composition and atomic persistence for Boing presets.
#include "BoingPresetLibrary.h"
#include "BoingBallJson.h"

#include "Dom/JsonObject.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonSerializer.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace
{
constexpr int64 MaxDocument = 4 * 1024 * 1024;
constexpr int32 MaxPresets = 512;

/** Write GUIDs in one canonical case and representation across systems. */
FString NewId() { return FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower(); }

/** Limit each file read before parsing user-controlled JSON. */
bool Read(const FString& File, FString& Text)
{
    const int64 Size = IFileManager::Get().FileSize(*File);
    return Size >= 0 && Size <= MaxDocument && FFileHelper::LoadFileToString(Text, *File);
}

/** Deserialize only an object root. */
TSharedPtr<FJsonObject> Object(const FString& Text)
{
    TSharedPtr<FJsonObject> Parsed;
    return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Parsed) ? Parsed : nullptr;
}

/** Serialize an object with Unreal's stock JSON writer. */
FString Write(const FJsonObject& Value)
{
    FString Result;
    FJsonSerializer::Serialize(MakeShared<FJsonObject>(Value), TJsonWriterFactory<>::Create(&Result));
    return Result;
}

/** Validate a useful bounded preset name before it can enter the UI. */
bool ValidName(const FString& Name)
{
    if (Name.IsEmpty() || Name.Len() > 80 || Name != Name.TrimStartAndEnd())
        return false;
    for (TCHAR C : Name)
        if (C < 32 || C == 127) return false;
    return true;
}

/** Serialize a preset value around the accepted preferences codec. */
TSharedRef<FJsonObject> EncodeValue(const FBoingPresetValue& Value)
{
    auto Result = MakeShared<FJsonObject>();
    Result->SetBoolField(TEXT("wide"), Value.bWide);
    Result->SetObjectField(TEXT("settings"), Object(Value.Settings.Encode()));
    Result->SetObjectField(TEXT("ball"), Boing::BallJson::Encode(Value.Ball));
    Result->SetObjectField(TEXT("material"), Boing::BallJson::Encode(Value.Material));
    return Result;
}

/** Reject scalar coercion and match the published version-2 preference schema. */
bool HasFields(const FJsonObject& Doc, EJson Type, std::initializer_list<const TCHAR*> Keys)
{
    for (const TCHAR* Key : Keys)
    {
        const auto Field = Doc.TryGetField(Key);
        if (!Field || Field->Type != Type) return false;
    }
    return true;
}

/** Require the full version-2 value. Legacy normalization is confined to migration. */
bool DecodeValue(const FJsonObject& Parent, const TCHAR* Key, FBoingPresetValue& Value, int32 LibraryVersion)
{
    const TSharedPtr<FJsonObject>* Node = nullptr;
    const TSharedPtr<FJsonObject>* Settings = nullptr;
    const TSharedPtr<FJsonObject>* Audio = nullptr;
    double Version = 0, Master, Bounce;
    bool Flag;
    return Parent.TryGetObjectField(Key, Node) && (*Node)->Values.Num() == (LibraryVersion == 1 ? 2 : 4)
        && (*Node)->TryGetBoolField(TEXT("wide"), Value.bWide)
        && (*Node)->TryGetObjectField(TEXT("settings"), Settings) && (*Settings)->Values.Num() == 15
        && HasFields(**Settings, EJson::Number, {TEXT("version"), TEXT("gravity"), TEXT("restitution"),
            TEXT("playback_speed"), TEXT("quality"), TEXT("ui_scale"), TEXT("ui_opacity")})
        && HasFields(**Settings, EJson::Boolean, {TEXT("rotation"), TEXT("shadows"), TEXT("reflection"), TEXT("diagnostics")})
        && (*Settings)->TryGetNumberField(TEXT("version"), Version) && Version == 2
        && (*Settings)->TryGetObjectField(TEXT("audio"), Audio) && (*Audio)->Values.Num() == 6
        && HasFields(**Audio, EJson::Number, {TEXT("master"), TEXT("bounce")})
        && HasFields(**Audio, EJson::Boolean, {TEXT("enabled"), TEXT("muted"), TEXT("spatial"), TEXT("front")})
        && (*Audio)->TryGetNumberField(TEXT("master"), Master) && Master >= 0 && Master <= 1
        && (*Audio)->TryGetNumberField(TEXT("bounce"), Bounce) && Bounce >= 0 && Bounce <= 1
        && (*Audio)->TryGetBoolField(TEXT("enabled"), Flag) && (*Audio)->TryGetBoolField(TEXT("muted"), Flag)
        && (*Audio)->TryGetBoolField(TEXT("spatial"), Flag) && (*Audio)->TryGetBoolField(TEXT("front"), Flag)
        && FBoingDemoSettings::Decode(Write(**Settings), Value.Settings)
        && (LibraryVersion == 1 || [&] {
            const TSharedPtr<FJsonObject>* Ball;
            const TSharedPtr<FJsonObject>* Material;
            return (*Node)->TryGetObjectField(TEXT("ball"), Ball) && Boing::BallJson::Decode(**Ball, Value.Ball)
                && (*Node)->TryGetObjectField(TEXT("material"), Material) && Boing::BallJson::Decode(**Material, Value.Material);
        }());
}

/** Encode a map of category names to stable IDs. */
TSharedRef<FJsonObject> EncodeIds(const TMap<FString, FString>& Ids)
{
    auto Doc = MakeShared<FJsonObject>();
    for (const auto& Item : Ids) Doc->SetStringField(Item.Key, Item.Value);
    return Doc;
}

/** Decode only string-valued references and default assignments. */
bool DecodeIds(const FJsonObject& Doc, const TCHAR* Key, TMap<FString, FString>& Ids)
{
    const TSharedPtr<FJsonObject>* Values = nullptr;
    if (!Doc.TryGetObjectField(Key, Values) || (*Values)->Values.Num() > 13) return false;
    for (const auto& Pair : (*Values)->Values)
    {
        FString Id;
        const FString Name(Pair.Key.ToView());
        if (!Pair.Value->TryGetString(Id) || !FBoingPresetLibrary::Categories().ContainsByPredicate([&](const FString& Category) {
            return Name.Equals(Category, ESearchCase::CaseSensitive);
        })) return false;
        Ids.Add(Name, MoveTemp(Id));
    }
    return true;
}

/** Derive the process mutex from the normalized library or export location. */
FString MutexName(FString File)
{
    File = FPaths::ConvertRelativePathToFull(File);
    FPaths::NormalizeFilename(File);
    FPaths::CollapseRelativeDirectories(File);
    return TEXT("EdwardTeachComputing.BoingPresets.") + FMD5::HashAnsiString(*File.ToLower());
}

/** Publish a fully written sibling file. The Windows replacement preserves an existing target until commit. */
bool AtomicWrite(const FString& Path, const FString& Text, bool bReplace)
{
    if (Text.Len() > MaxDocument / sizeof(TCHAR)
        || !IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)) return false;
    const FString Stage = Path + TEXT(".") + NewId() + TEXT(".tmp");
    if (!FFileHelper::SaveStringToFile(Text, *Stage, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {
        IFileManager::Get().Delete(*Stage, false, true, true);
        return false;
    }
#if PLATFORM_WINDOWS
    const bool bSuccess = ::MoveFileExW(*Stage, *Path, MOVEFILE_WRITE_THROUGH | (bReplace ? MOVEFILE_REPLACE_EXISTING : 0)) != 0;
#else
    const bool bSuccess = IFileManager::Get().Move(*Path, *Stage, bReplace, false);
#endif
    if (!bSuccess) IFileManager::Get().Delete(*Stage, false, true, true);
    return bSuccess;
}

/** Recognize canonical user GUIDs and reject case aliases as separate IDs. */
bool ValidId(const FString& Id)
{
    FGuid Guid;
    return Id.Len() == 32 && Id.Equals(Id.ToLower(), ESearchCase::CaseSensitive)
        && FGuid::ParseExact(Id, EGuidFormats::Digits, Guid) && Guid.IsValid();
}
}

const TArray<FString>& FBoingPresetLibrary::RuntimeCategories()
{
    static const TArray<FString> Result{TEXT("physics"), TEXT("audio"), TEXT("rendering"),
        TEXT("camera"), TEXT("visualization"), TEXT("ball"), TEXT("ball-material"), TEXT("demonstration")};
    return Result;
}

const TArray<FString>& FBoingPresetLibrary::Categories()
{
    static const TArray<FString> Result{TEXT("ball"), TEXT("ball-material"), TEXT("ball-set"), TEXT("room"),
        TEXT("room-material"), TEXT("lighting"), TEXT("audio"), TEXT("physics"), TEXT("camera"),
        TEXT("rendering"), TEXT("display"), TEXT("visualization"), TEXT("demonstration")};
    return Result;
}

FString FBoingPresetLibrary::FactoryId(const FString& Category) { return TEXT("factory:") + Category; }
TArray<FString> FBoingPresetLibrary::FactoryIds(const FString& Category)
{
    return Category == TEXT("ball-material") ? Boing::BallMaterials::FactoryIds() : TArray<FString>{FactoryId(Category)};
}

FString FBoingPresetLibrary::UserPath() { return FPaths::GetPath(FBoingDemoSettings::UserPath()) / TEXT("BoingPresets.json"); }

bool FBoingPresetLibrary::NeedsConfirmation(bool bDraft, bool bChanged, bool bConfirmed)
{
    return (bDraft || bChanged) && !bConfirmed;
}

bool FBoingPresetLibrary::Fail(const TCHAR* Reason) { Message = Reason; return false; }

void FBoingPresetLibrary::Open(const FString& File, const FString& Legacy)
{
    *this = FBoingPresetLibrary();
    Path = FPaths::ConvertRelativePathToFull(File);
    bPresent = IFileManager::Get().FileExists(*Path);
    bReadable = bPresent && Read(Path, Observed);
    FBoingPresetLibrary Parsed;
    if (bReadable && Parsed.Decode(Observed, false))
    {
        Working = Parsed.Working;
        Records = MoveTemp(Parsed.Records);
        Defaults = MoveTemp(Parsed.Defaults);
        return;
    }
    FString Backup;
    Parsed = FBoingPresetLibrary();
    if (Read(Path + TEXT(".bak"), Backup) && Parsed.Decode(Backup, false))
    {
        Working = Parsed.Working;
        Records = MoveTemp(Parsed.Records);
        Defaults = MoveTemp(Parsed.Defaults);
        Message = TEXT("Recovered the preset backup. The next successful save repairs the primary.");
        return;
    }
    if (bPresent || IFileManager::Get().FileExists(*(Path + TEXT(".bak"))))
    {
        bProtected = true;
        Message = TEXT("Preset files could not be recovered. Move them aside before saving new presets.");
        return;
    }
    FString Previous;
    if (!Legacy.IsEmpty() && Read(Legacy, Previous) && FBoingDemoSettings::Decode(Previous, Working.Settings))
    {
        auto Candidate = *this;
        if (Commit(MoveTemp(Candidate))) Message = TEXT("Imported existing Boing preferences.");
    }
}

bool FBoingPresetLibrary::Find(const FString& Id, FBoingPresetRecord& Out) const
{
    FString Name;
    FBoingBallMaterial Appearance;
    if (Boing::BallMaterials::Factory(Id, Name, Appearance))
    {
        Out = {Id, TEXT("ball-material"), Name, {}, {}};
        Out.Value.Material = MoveTemp(Appearance);
        return true;
    }
    for (const FString& Category : Categories())
    {
        if (!Id.Equals(FactoryId(Category), ESearchCase::CaseSensitive)) continue;
        Out = {Id, Category, Category == TEXT("demonstration") ? TEXT("Modern Original") : TEXT("Factory Default"), {}, {}};
        return true;
    }
    if (const auto* Record = Records.FindByPredicate([&](const auto& Item) { return Item.Id.Equals(Id, ESearchCase::CaseSensitive); }))
    {
        Out = *Record;
        return true;
    }
    return false;
}

FString FBoingPresetLibrary::DefaultId(const FString& Category) const
{
    const FString* Selected = Defaults.Find(Category);
    return Selected ? *Selected : FactoryId(Category);
}

void FBoingPresetLibrary::ApplyComponent(const FBoingPresetRecord& Record, FBoingPresetValue& Value) const
{
    const auto& Source = Record.Value.Settings;
    auto& Target = Value.Settings;
    if (Record.Category == TEXT("physics")) Target.Physics = Source.Physics;
    else if (Record.Category == TEXT("audio")) Target.Audio = Source.Audio;
    else if (Record.Category == TEXT("ball"))
    {
        Value.Ball = Record.Value.Ball;
        const auto& Linear = Value.Ball.Velocity;
        const auto& Angular = Value.Ball.Angular;
        Target.Physics.InitialVelocity = {Linear.X, Linear.Y, Linear.Z};
        Target.Physics.AngularVelocity = {Angular.X, Angular.Y, Angular.Z};
        FBoingPresetRecord Material;
        if (Find(Value.Ball.MaterialId, Material)) Value.Material = Material.Value.Material;
    }
    else if (Record.Category == TEXT("ball-material"))
    {
        Value.Material = Record.Value.Material;
        Value.Ball.MaterialId = Record.Id;
    }
    else if (Record.Category == TEXT("camera")) Value.bWide = Record.Value.bWide;
    else if (Record.Category == TEXT("visualization")) Target.bDiagnostics = Source.bDiagnostics;
    else if (Record.Category == TEXT("rendering"))
    {
        Target.Quality = Source.Quality;
        Target.bShadows = Source.bShadows;
        Target.bReflection = Source.bReflection;
    }
}

bool FBoingPresetLibrary::Resolve(const FString& Id, FBoingPresetValue& Out) const
{
    FBoingPresetRecord Record;
    if (!Find(Id, Record) || !RuntimeCategories().Contains(Record.Category)) return false;
    FBoingPresetValue Value = Working;
    if (Record.Category == TEXT("demonstration"))
    {
        Value = Record.Value;
        if (!Record.Links.IsEmpty() && !Compose(Record.Links, Value)) return false;
        if (Record.Links.IsEmpty() && Record.Id != FactoryId(TEXT("demonstration")))
            Value.Ball.MaterialId.Reset(); // An independent demo owns its resolved appearance.
    }
    else ApplyComponent(Record, Value);
    Out = Value;
    return true;
}

TMap<FString, FString> FBoingPresetLibrary::FactoryLinks()
{
    TMap<FString, FString> Links;
    for (const FString& Category : RuntimeCategories())
        if (Category != TEXT("demonstration")) Links.Add(Category, FactoryId(Category));
    return Links;
}

bool FBoingPresetLibrary::Compose(const TMap<FString, FString>& Links, FBoingPresetValue& Value) const
{
    const auto Required = FactoryLinks();
    if (Required.Num() != Links.Num()) return false;
    // Apply physics first and the explicitly chosen visual override last.
    for (const FString& Category : RuntimeCategories())
    {
        if (Category == TEXT("demonstration")) continue;
        FBoingPresetRecord Component;
        const FString* Id = Links.Find(Category);
        if (!Id || !Find(*Id, Component) || Component.Category != Category) return false;
        if (Category == TEXT("ball") && *Id == FactoryId(Category))
        {
            // Legacy linked physics profiles still own velocity when using the authored ball.
            Value.Ball = Component.Value.Ball;
            continue;
        }
        ApplyComponent(Component, Value);
    }
    return true;
}

TArray<FString> FBoingPresetLibrary::DifferentComponents(const TMap<FString, FString>& Links) const
{
    TArray<FString> Result;
    for (const FString& Category : RuntimeCategories())
    {
        if (Category == TEXT("demonstration")) continue;
        FBoingPresetRecord Chosen;
        auto Projected = Working;
        const FString* Id = Links.Find(Category);
        if (!Id || !Find(*Id, Chosen) || Chosen.Category != Category) { Result.Add(Category); continue; }
        ApplyComponent(Chosen, Projected);
        auto Ball = Chosen.Value.Ball;
        Ball.MaterialId = Working.Ball.MaterialId;
        if (*Id == FactoryId(TEXT("ball")))
        {
            Ball.Velocity = Working.Ball.Velocity;
            Ball.Angular = Working.Ball.Angular;
        }
        if ((Category == TEXT("ball") && Ball != Working.Ball)
            || (Category == TEXT("ball-material") && Projected.Material != Working.Material)
            || (Category != TEXT("ball") && (Projected.bWide != Working.bWide
                || Projected.Settings.Encode() != Working.Settings.Encode())))
            Result.Add(Category);
    }
    return Result;
}

int32 FBoingPresetLibrary::References(const FString& Id) const
{
    return Dependents(Id).Num();
}

TArray<FString> FBoingPresetLibrary::Dependents(const FString& Id) const
{
    TArray<FString> Names;
    for (const auto& Record : Records)
        if (Record.Id != Id && ClosureFor(Record.Id).Contains(Id)) Names.Add(Record.Name);
    return Names;
}

bool FBoingPresetLibrary::Validate() const
{
    const auto ValidValue = [](const FBoingPresetValue& Value) {
        return Value.Settings.IsValid() && Value.Ball.Fits(FVector(1219.2)) && Value.Material.IsValid();
    };
    if (!ValidValue(Working) || Records.Num() > MaxPresets) return false;
    TSet<FString> Ids, Names;
    for (const auto& Item : Records)
    {
        const FString NameKey = Item.Category + TEXT(":") + Item.Name.ToLower();
        const FString FactoryName = Item.Category == TEXT("demonstration") ? TEXT("modern original") : TEXT("factory default");
        const bool bProtectedName = FactoryIds(Item.Category).ContainsByPredicate([&](const FString& Id) {
            FBoingPresetRecord FactoryRecord;
            return Find(Id, FactoryRecord) && Item.Name.Equals(FactoryRecord.Name, ESearchCase::IgnoreCase);
        });
        if (bProtectedName || !ValidId(Item.Id) || Ids.Contains(Item.Id) || !ValidName(Item.Name) || Item.Name.ToLower() == FactoryName
            || Names.Contains(NameKey) || !RuntimeCategories().ContainsByPredicate([&](const FString& Category) {
                return Item.Category.Equals(Category, ESearchCase::CaseSensitive);
            }) || !ValidValue(Item.Value)
            || (!Item.Links.IsEmpty() && (Item.Category != TEXT("demonstration") || Item.Links.Num() != RuntimeCategories().Num() - 1)))
            return false;
        Ids.Add(Item.Id);
        Names.Add(NameKey);
    }
    for (const auto& Item : Records)
    {
        if (Item.Category == TEXT("ball"))
        {
            FBoingPresetRecord Material;
            if (!Find(Item.Value.Ball.MaterialId, Material) || Material.Category != TEXT("ball-material")) return false;
        }
        for (const auto& Link : Item.Links)
        {
            FBoingPresetRecord Found;
            if (Link.Key == TEXT("demonstration") || !RuntimeCategories().Contains(Link.Key)
                || !Find(Link.Value, Found) || Found.Category != Link.Key) return false;
        }
    }
    for (const auto& Pair : Defaults)
    {
        FBoingPresetRecord Found;
        if (!Find(Pair.Value, Found) || Found.Category != Pair.Key) return false;
    }
    return true;
}

TSet<FString> FBoingPresetLibrary::ClosureFor(const FString& Id) const
{
    TArray<FString> Pending{Id};
    TSet<FString> Closure;
    while (!Pending.IsEmpty())
    {
        const FString Next = Pending.Pop(EAllowShrinking::No);
        if (Closure.Contains(Next)) continue;
        Closure.Add(Next);
        FBoingPresetRecord Record;
        if (!Find(Next, Record)) continue;
        for (const auto& Link : Record.Links) Pending.Add(Link.Value);
        if (Record.Category == TEXT("ball")) Pending.Add(Record.Value.Ball.MaterialId);
    }
    return Closure;
}

FString FBoingPresetLibrary::Encode(const FString& Selected, bool bPortableLibrary) const
{
    auto Doc = MakeShared<FJsonObject>();
    Doc->SetNumberField(TEXT("version"), 2);
    Doc->SetStringField(TEXT("format"), Selected.IsEmpty()
        ? (bPortableLibrary ? TEXT("library-export") : TEXT("library")) : TEXT("bundle"));
    TArray<TSharedPtr<FJsonValue>> Entries;
    TSet<FString> Closure;
    if (Selected.IsEmpty())
    {
        if (!bPortableLibrary) Doc->SetObjectField(TEXT("working"), EncodeValue(Working));
        Doc->SetObjectField(TEXT("defaults"), EncodeIds(Defaults));
    }
    else
    {
        Doc->SetStringField(TEXT("selected"), Selected);
        Closure = ClosureFor(Selected);
    }
    for (const auto& Item : Records)
    {
        if (!Selected.IsEmpty() && !Closure.Contains(Item.Id)) continue;
        auto Node = MakeShared<FJsonObject>();
        Node->SetStringField(TEXT("id"), Item.Id);
        Node->SetStringField(TEXT("category"), Item.Category);
        Node->SetStringField(TEXT("name"), Item.Name);
        Node->SetObjectField(TEXT("value"), EncodeValue(Item.Value));
        Node->SetObjectField(TEXT("links"), EncodeIds(Item.Links));
        Entries.Add(MakeShared<FJsonValueObject>(Node));
    }
    Doc->SetArrayField(TEXT("records"), Entries);
    return Write(*Doc);
}

bool FBoingPresetLibrary::Decode(const FString& Text, bool bBundle, bool bPortableLibrary)
{
    const auto Doc = Object(Text);
    double Version = 0;
    FString Format, Selected;
    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    if (!Doc || Doc->Values.Num() != ((bBundle || bPortableLibrary) ? 4 : 5)
        || !HasFields(*Doc, EJson::Number, {TEXT("version")})
        || !Doc->TryGetNumberField(TEXT("version"), Version) || (Version != 1 && Version != 2)
        || !Doc->TryGetStringField(TEXT("format"), Format)
        || !Format.Equals(bBundle ? TEXT("bundle") : bPortableLibrary ? TEXT("library-export") : TEXT("library"), ESearchCase::CaseSensitive)
        || !Doc->TryGetArrayField(TEXT("records"), Entries) || Entries->Num() > MaxPresets)
        return false;
    if (!bBundle && ((!bPortableLibrary && !DecodeValue(*Doc, TEXT("working"), Working, Version))
        || !DecodeIds(*Doc, TEXT("defaults"), Defaults)))
        return false;
    for (const auto& Entry : *Entries)
    {
        const TSharedPtr<FJsonObject>* Node = nullptr;
        FBoingPresetRecord Item;
        if (!Entry->TryGetObject(Node) || (*Node)->Values.Num() != 5
            || !(*Node)->TryGetStringField(TEXT("id"), Item.Id)
            || !(*Node)->TryGetStringField(TEXT("category"), Item.Category)
            || !(*Node)->TryGetStringField(TEXT("name"), Item.Name)
            || !DecodeValue(**Node, TEXT("value"), Item.Value, Version) || !DecodeIds(**Node, TEXT("links"), Item.Links))
            return false;
        if (Version == 1)
        {
            if (Item.Category == TEXT("ball") || Item.Category == TEXT("ball-material")
                || Item.Links.Contains(TEXT("ball")) || Item.Links.Contains(TEXT("ball-material"))) return false;
            if (Item.Category == TEXT("demonstration") && !Item.Links.IsEmpty())
            {
                Item.Links.Add(TEXT("ball"), FactoryId(TEXT("ball")));
                Item.Links.Add(TEXT("ball-material"), FactoryId(TEXT("ball-material")));
            }
        }
        Records.Add(MoveTemp(Item));
    }
    if (!Validate()) return false;
    if (!bBundle) return true;
    FBoingPresetRecord Root;
    if (!Doc->TryGetStringField(TEXT("selected"), Selected) || !Find(Selected, Root)) return false;
    const auto Closure = ClosureFor(Selected);
    for (const auto& Item : Records)
        if (!Closure.Contains(Item.Id)) return false;
    return true;
}

bool FBoingPresetLibrary::Commit(FBoingPresetLibrary&& Candidate)
{
    if (bProtected || !Candidate.Validate())
        return Fail(TEXT("Invalid preset, duplicate name, missing dependency, or protected library."));
    FSystemWideCriticalSection Lock(MutexName(Path), FTimespan::FromMilliseconds(250));
    if (!Lock.IsValid()) return Fail(TEXT("Preset library is busy."));
    FString Prior;
    const bool bNowPresent = IFileManager::Get().FileExists(*Path);
    const bool bNowReadable = bNowPresent && Read(Path, Prior);
    if (bNowPresent != bPresent || bNowReadable != bReadable || !Prior.Equals(Observed, ESearchCase::CaseSensitive)
        || (bNowPresent && !bNowReadable))
        return Fail(TEXT("Preset library changed in another session. Reopen Boing before saving."));
    FBoingPresetLibrary Validation;
    if (bNowReadable && Validation.Decode(Prior, false) && !AtomicWrite(Path + TEXT(".bak"), Prior, true))
        return Fail(TEXT("Could not write the preset backup."));
    const FString Text = Candidate.Encode();
    if (!AtomicWrite(Path, Text, true)) return Fail(TEXT("Could not replace the preset library."));
    Candidate.Observed = Text;
    Candidate.bPresent = Candidate.bReadable = true;
    Candidate.Message = TEXT("Preset library saved.");
    *this = MoveTemp(Candidate);
    return true;
}

bool FBoingPresetLibrary::SaveWorking(const FBoingPresetValue& Value)
{
    auto Candidate = *this;
    Candidate.Working = Value;
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::SetDefault(const FString& Category, const FString& Id)
{
    if (!Categories().ContainsByPredicate([&](const FString& Known) {
        return Known.Equals(Category, ESearchCase::CaseSensitive);
    })) return Fail(TEXT("Unknown preset category."));
    auto Candidate = *this;
    Candidate.Defaults.Add(Category, Id);
    return Commit(MoveTemp(Candidate));
}

FString FBoingPresetLibrary::Add(FBoingPresetRecord Item, const FString& Name)
{
    auto Candidate = *this;
    Item.Id = NewId();
    Item.Name = Name.TrimStartAndEnd();
    const FString Id = Item.Id;
    Candidate.Records.Add(MoveTemp(Item));
    return Commit(MoveTemp(Candidate)) ? Id : FString();
}

FString FBoingPresetLibrary::Create(const FString& Category, const FString& Name, const TMap<FString, FString>& Links)
{
    FBoingPresetRecord Item{{}, Category, {}, Working, Links};
    if (Category == TEXT("ball") && !WorkingMaterialIsNamed())
    {
        Fail(TEXT("Save the material under a name and load it before saving this ball."));
        return {};
    }
    if (Category == TEXT("demonstration") && Links.IsEmpty()) Item.Value.Ball.MaterialId.Reset();
    if (!Links.IsEmpty() && (Category != TEXT("demonstration") || !Compose(Links, Item.Value)
        || !DifferentComponents(Links).IsEmpty()))
    {
        Fail(TEXT("The selected components differ from working. Save the components or create a snapshot."));
        return {};
    }
    return Add(MoveTemp(Item), Name);
}

bool FBoingPresetLibrary::EditLinks(const FString& Id, const TMap<FString, FString>& Links)
{
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item || Item->Category != TEXT("demonstration") || !Compose(Links, Item->Value))
        return Fail(TEXT("Choose a complete set of components for a custom demonstration."));
    Item->Links = Links;
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::UpdateLinkedSettings(const FString& Id)
{
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item || Item->Links.IsEmpty()) return Fail(TEXT("Choose a linked demonstration."));
    Item->Value.Settings.Speed = Working.Settings.Speed;
    Item->Value.Settings.Scale = Working.Settings.Scale;
    Item->Value.Settings.Opacity = Working.Settings.Opacity;
    Item->Value.Settings.Keys = Working.Settings.Keys;
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::MakeIndependent(const FString& Id)
{
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item || Item->Links.IsEmpty() || !Resolve(Id, Item->Value))
        return Fail(TEXT("Choose a linked demonstration to freeze."));
    Item->Links.Reset();
    Item->Value.Ball.MaterialId.Reset();
    return Commit(MoveTemp(Candidate));
}

FString FBoingPresetLibrary::Duplicate(const FString& Id, const FString& Name)
{
    FBoingPresetRecord Item;
    if (Find(Id, Item)) return Add(MoveTemp(Item), Name);
    Fail(TEXT("Choose an existing preset to duplicate."));
    return {};
}

bool FBoingPresetLibrary::Update(const FString& Id, bool bConfirmShared)
{
    if (References(Id) && !bConfirmShared) return Fail(TEXT("Confirm updating the dependent presets."));
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item) return Fail(TEXT("Factory presets are immutable."));
    if (!Item->Links.IsEmpty()) return Fail(TEXT("Edit demonstration settings or select components explicitly."));
    if (Item->Category == TEXT("ball") && !WorkingMaterialIsNamed())
        return Fail(TEXT("Save the material under a name and load it before updating this ball."));
    Item->Value = Working;
    if (Item->Category == TEXT("demonstration")) Item->Value.Ball.MaterialId.Reset();
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::Rename(const FString& Id, const FString& Name, bool bConfirmShared)
{
    if (References(Id) && !bConfirmShared) return Fail(TEXT("Confirm renaming the shared preset."));
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item) return Fail(TEXT("Factory presets are immutable."));
    Item->Name = Name.TrimStartAndEnd();
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::Remove(const FString& Id)
{
    if (References(Id)) return Fail(TEXT("This preset is used by another preset."));
    auto Candidate = *this;
    const int32 Removed = Candidate.Records.RemoveAll([&](const auto& Record) { return Record.Id == Id; });
    if (!Removed) return Fail(TEXT("Factory presets are immutable."));
    for (auto It = Candidate.Defaults.CreateIterator(); It; ++It)
        if (It.Value() == Id) It.RemoveCurrent();
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::WorkingMaterialIsNamed() const
{
    FBoingPresetRecord Material;
    return Find(Working.Ball.MaterialId, Material) && Material.Category == TEXT("ball-material")
        && Material.Value.Material == Working.Material;
}

bool FBoingPresetLibrary::PublishExport(const FString& File, const FString& Document)
{
    if (File.IsEmpty() || !FPaths::GetExtension(File).Equals(TEXT("json"), ESearchCase::IgnoreCase))
        return Fail(TEXT("Enter a new .json export path."));
    const FString Target = FPaths::ConvertRelativePathToFull(File);
    FSystemWideCriticalSection Lock(MutexName(Target), FTimespan::FromMilliseconds(250));
    if (!Lock.IsValid() || !AtomicWrite(Target, Document, false))
        return Fail(TEXT("Export failed. Use a writable path that does not exist."));
    return true;
}

bool FBoingPresetLibrary::Export(const FString& Id, const FString& File)
{
    FBoingPresetRecord Item;
    if (!Find(Id, Item)) return Fail(TEXT("Choose an available preset to export."));
    if (!PublishExport(File, Encode(Id))) return false;
    Message = TEXT("Exported the selected preset and its dependencies.");
    return true;
}

bool FBoingPresetLibrary::ExportLibrary(const FString& File)
{
    if (!Validate() || !PublishExport(File, Encode({}, true))) return false;
    Message = TEXT("Exported all custom presets and their user-default assignments.");
    return true;
}

bool FBoingPresetLibrary::ExportWorking(const FString& File)
{
    FBoingPresetLibrary Snapshot;
    const FString Id = NewId();
    Snapshot.Records.Add({Id, TEXT("demonstration"), TEXT("Working Configuration"), Working, {}});
    Snapshot.Records.Last().Value.Ball.MaterialId.Reset();
    if (!Snapshot.Validate() || !PublishExport(File, Snapshot.Encode(Id))) return false;
    Message = TEXT("Exported the working configuration as an independent demonstration.");
    return true;
}

FBoingImportConflict FBoingPresetLibrary::ConflictFor(const FBoingPresetRecord& Incoming) const
{
    const auto* ById = Records.FindByPredicate([&](const auto& Item) { return Item.Id == Incoming.Id; });
    const auto* ByName = Records.FindByPredicate([&](const auto& Item) {
        return Item.Category == Incoming.Category && Item.Name.Equals(Incoming.Name, ESearchCase::IgnoreCase);
    });
    FBoingImportConflict Result;
    const auto* Existing = ById ? ById : ByName;
    if (!Existing) return Result;
    Result.IncomingId = Incoming.Id;
    Result.ExistingId = Existing->Id;
    Result.IncomingName = Incoming.Name;
    Result.ExistingName = Existing->Name;
    Result.Category = Incoming.Category;
    Result.bCanUseExisting = Existing->Category == Incoming.Category && (!ById || !ByName || ById == ByName);
    if (ById && ByName && ById != ByName)
        Result.ExistingName = ById->Name + TEXT(" / ") + ByName->Name;
    Result.Dependents = Dependents(Existing->Id);
    return Result;
}

bool FBoingPresetLibrary::PreviewImport(const FString& File, EBoingImportMode Mode, FBoingImportPreview& Out)
{
    FString Text;
    const bool bBundle = Mode == EBoingImportMode::Bundle;
    FBoingPresetLibrary Incoming;
    if (!Read(File, Text) || !Incoming.Decode(Text, bBundle, !bBundle))
        return Fail(TEXT("Import rejected. Check the document kind, values and dependencies."));
    FBoingImportPreview Preview;
    Preview.Mode = Preview.InspectedMode = Mode;
    Preview.Source = MoveTemp(Text);
    Preview.Local = Encode();
    Preview.Destination = Path;
    Preview.IncomingCount = Incoming.Records.Num();
    Preview.ExistingCount = Records.Num();
    if (Mode != EBoingImportMode::Restore)
    {
        for (const auto& Item : Incoming.Records)
        {
            auto Conflict = ConflictFor(Item);
            if (!Conflict.ExistingId.IsEmpty()) Preview.Conflicts.Add(MoveTemp(Conflict));
        }
    }
    Out = MoveTemp(Preview);
    return true;
}

bool FBoingPresetLibrary::ApplyImport(const FBoingImportPreview& Preview, const TMap<FString, EBoingConflictChoice>& Choices)
{
    for (const auto& Choice : Choices)
        if (Choice.Value == EBoingConflictChoice::Cancel) return Fail(TEXT("Import cancelled. No records changed."));
    if (Preview.Mode != Preview.InspectedMode || Preview.Destination != Path
        || !Preview.Local.Equals(Encode(), ESearchCase::CaseSensitive))
        return Fail(TEXT("The library changed since preview. Review the import again."));
    const bool bBundle = Preview.Mode == EBoingImportMode::Bundle;
    FBoingPresetLibrary Incoming;
    if (!Incoming.Decode(Preview.Source, bBundle, !bBundle))
        return Fail(TEXT("The preview does not contain a valid import."));
    auto Candidate = *this;
    if (Preview.Mode == EBoingImportMode::Restore)
    {
        if (!Choices.IsEmpty()) return Fail(TEXT("Restore does not take merge decisions."));
        Candidate.Records = MoveTemp(Incoming.Records);
        Candidate.Defaults = MoveTemp(Incoming.Defaults);
        if (!Commit(MoveTemp(Candidate))) return false;
        Message = TEXT("Restored custom presets and defaults. Working configuration retained.");
        return true;
    }

    TSet<FString> Changed;
    TSet<FString> UsedDestinations;
    TMap<FString, FString> Remap;
    int32 Resolved = 0;
    for (auto Item : Incoming.Records)
    {
        const FString OriginalId = Item.Id;
        const auto Conflict = ConflictFor(Item);
        if (!Conflict.ExistingId.IsEmpty())
        {
            const auto* Choice = Choices.Find(OriginalId);
            if (!Choice) return Fail(TEXT("Choose a resolution for every conflict."));
            ++Resolved;
            if (*Choice == EBoingConflictChoice::ImportAsNew)
            {
                Item.Id = NewId();
                const auto BindsName = [&](const auto& Other) {
                    return Other.Category == Item.Category && Other.Name.Equals(Item.Name, ESearchCase::IgnoreCase);
                };
                const FString Base = Item.Name.Left(67);
                int32 Copy = 1;
                do { Item.Name = FString::Printf(TEXT("%s (copy %d)"), *Base, Copy++); }
                while (Incoming.Records.ContainsByPredicate(BindsName) || Candidate.Records.ContainsByPredicate(BindsName));
            }
            else
            {
                if (!Conflict.bCanUseExisting || UsedDestinations.Contains(Conflict.ExistingId))
                    return Fail(TEXT("The existing target is ambiguous. Import the record as new."));
                Item.Id = Conflict.ExistingId;
                UsedDestinations.Add(Item.Id);
                if (*Choice == EBoingConflictChoice::KeepExisting)
                {
                    Remap.Add(OriginalId, Item.Id);
                    continue;
                }
                if (*Choice != EBoingConflictChoice::Replace) return Fail(TEXT("Unknown conflict decision."));
                Candidate.Records.RemoveAll([&](const auto& Local) { return Local.Id == Item.Id; });
            }
        }
        Remap.Add(OriginalId, Item.Id);
        Changed.Add(Item.Id);
        Candidate.Records.Add(MoveTemp(Item));
    }
    if (Resolved != Choices.Num()) return Fail(TEXT("A choice does not match a previewed conflict."));

    // Bind only incoming edges. Existing links still point to the preserved local IDs.
    for (auto& Item : Candidate.Records)
        if (Changed.Contains(Item.Id))
        {
            for (auto& Link : Item.Links)
                if (const FString* Id = Remap.Find(Link.Value)) Link.Value = *Id;
            if (Item.Category == TEXT("ball"))
                if (const FString* Id = Remap.Find(Item.Value.Ball.MaterialId)) Item.Value.Ball.MaterialId = *Id;
        }
    for (const auto& Pair : Incoming.Defaults)
    {
        const auto* Mapped = Remap.Find(Pair.Value);
        Candidate.Defaults.Add(Pair.Key, Mapped ? *Mapped : Pair.Value);
    }
    if (!Commit(MoveTemp(Candidate))) return false;
    Message = TEXT("Imported and validated the selected records and dependencies.");
    return true;
}
