// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validation, component composition and atomic persistence for Boing presets.
#include "BoingPresetLibrary.h"
#include "BoingAudioProfile.h"
#include "BoingBallJson.h"
#include "BoingFactoryDemonstrations.h"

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
constexpr int32 CurrentLibraryVersion = 8;
constexpr TCHAR PlaylistCategory[] = TEXT("playlist");
const FVector LargestRoom(FBoingRoomDefinition::MaximumSize);

/** A reusable starter playlist built from protected demonstration IDs. */
FBoingPlaylist FactoryPlaylist()
{
    FBoingPlaylist Result;
    Result.Entries = {
        {TEXT("51480c4fdfe54c858e14e708a9200001"), TEXT("factory:demonstration"), {}},
        {TEXT("51480c4fdfe54c858e14e708a9200002"), TEXT("factory:color-spectrum"), {}},
        {TEXT("51480c4fdfe54c858e14e708a9200003"), TEXT("factory:metallic-showcase"), {}},
        {TEXT("51480c4fdfe54c858e14e708a9200004"), TEXT("factory:christmas-ornaments"), {}},
        {TEXT("51480c4fdfe54c858e14e708a9200005"), TEXT("factory:classic-amiga"), {}}
    };
    return Result;
}

/** Stable ID tables for the built-in Audio and Visualization records. */
const TCHAR* AudioIds[] = {TEXT("factory:audio"), TEXT("factory:audio-retro"), TEXT("factory:audio-soft"),
    TEXT("factory:audio-metallic"), TEXT("factory:audio-bells"), TEXT("factory:audio-silent")};
const TCHAR* AudioNames[] = {TEXT("Original"), TEXT("Classic Retro"), TEXT("Soft"),
    TEXT("Metallic"), TEXT("Bells"), TEXT("Silent")};
const TCHAR* VisualizationIds[] = {TEXT("factory:visualization"), TEXT("factory:visualization-motion"),
    TEXT("factory:visualization-trajectories"), TEXT("factory:visualization-collision-analysis"),
    TEXT("factory:visualization-energy-momentum"), TEXT("factory:visualization-physics-laboratory")};
const TCHAR* VisualizationKeys[] = {TEXT("none"), TEXT("motion"), TEXT("trajectories"),
    TEXT("collision-analysis"), TEXT("energy-momentum"), TEXT("physics-laboratory")};
const TCHAR* VisualizationNames[] = {TEXT("None"), TEXT("Motion"), TEXT("Trajectories"),
    TEXT("Collision Analysis"), TEXT("Energy and Momentum"), TEXT("Physics Laboratory")};

/** Validate the existing single-ball fields even while a Ball Set is active. */
bool ValidLegacyValue(const FBoingPresetValue& Value)
{
    return Value.Settings.IsValid() && Value.Material.IsValid() && Value.Camera.IsValid()
        && Value.Visualization.IsValid() && Value.AudioProfile.IsValid() && Value.Display.IsValid()
        && (!Value.Ball.AudioOverride.IsSet() || Value.Ball.AudioOverride->IsValid())
        && Value.Ball.Fits(LargestRoom) && Value.Room.IsValid() && Value.RoomMaterial.IsValid()
        && Value.Lighting.IsValid() && Value.Surfaces.Num() == 5
        && !Value.Surfaces.ContainsByPredicate([](const auto& Material) { return !Material.IsValid(); });
}

/** The working rows must describe the same identities as the editable display rows. */
bool ValidWorkingRows(const FBoingPresetValue& Value)
{
    if (Value.BallSet.Instances.Num() != Value.ResolvedBalls.Num()
        || !FBoingBallSet::Fits(Value.ResolvedBalls, Value.Room.Size)
        || (Value.ResolvedBalls.IsEmpty() && !Value.Ball.Fits(Value.Room.Size))) return false;
    TSet<uint64> Seen;
    for (const auto& Row : Value.BallSet.Instances)
    {
        const auto* Resolved = Value.ResolvedBalls.FindByPredicate([&](const auto& Ball) { return Ball.Id == Row.Id; });
        if (!Resolved || Seen.Contains(Row.Id) || !Resolved->Name.Equals(Row.Name, ESearchCase::CaseSensitive)
            || !Resolved->Ball.MaterialId.IsEmpty() || !Resolved->Ball.AudioId.IsEmpty()
            || (Resolved->Ball.AudioOverride.IsSet() && !Resolved->Ball.AudioOverride->IsValid())) return false;
        Seen.Add(Row.Id);
    }
    return true;
}

/** Convert effective values to portable definitions with no preset dependencies. */
void FreezeValue(FBoingPresetValue& Value)
{
    Value.BallSet.Freeze(Value.ResolvedBalls);
    Value.Ball.MaterialId.Reset();
    Value.Ball.AudioId.Reset();
    for (FString& Material : Value.Room.Materials) Material.Reset();
    Value.Room.RecommendedBallSet.Reset();
}

/** A component stores only the scene fields it owns. */
void ProjectSceneFields(FBoingPresetRecord& Item)
{
    if (Item.Category == TEXT("demonstration") && Item.Links.IsEmpty()) return;
    const FBoingPresetValue Factory;
    if (Item.Category != TEXT("room"))
    {
        Item.Value.Room = Factory.Room;
        Item.Value.Surfaces = Factory.Surfaces;
    }
    if (Item.Category != TEXT("camera"))
    {
        Item.Value.Camera = Factory.Camera;
        Item.Value.bWide = Factory.bWide;
    }

    if (Item.Category != TEXT("audio")) Item.Value.AudioProfile = Factory.AudioProfile;
    if (Item.Category != TEXT("visualization")) Item.Value.Visualization = Factory.Visualization;
    if (Item.Category != TEXT("display")) Item.Value.Display = Factory.Display;
    if (Item.Category != TEXT("ball"))
    {
        Item.Value.Ball.AudioId.Reset();
        Item.Value.Ball.AudioOverride.Reset();
    }
    else if (!Item.Value.Ball.AudioId.IsEmpty()) Item.Value.Ball.AudioOverride.Reset();
    if (Item.Category != TEXT("room-material")) Item.Value.RoomMaterial = Factory.RoomMaterial;
    if (Item.Category != TEXT("lighting")) Item.Value.Lighting = Factory.Lighting;
}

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

/** Require an actual JSON string, without scalar conversion. */
bool ReadString(const FJsonObject& Doc, const TCHAR* Key, FString& Out)
{
    const auto Field = Doc.TryGetField(Key);
    return Field && Field->Type == EJson::String && Field->TryGetString(Out);
}

/** Stable 64-bit identities are decimal strings so JSON readers cannot round them. */
bool ReadInstanceId(const FJsonObject& Doc, const TCHAR* Key, uint64& Id)
{
    FString Text;
    return ReadString(Doc, Key, Text) && LexTryParseString(Id, *Text)
        && Text.Equals(LexToString(Id), ESearchCase::CaseSensitive);
}

/** Read an optional override and leave the exact absence available for inheritance. */
template <typename T, typename Reader>
bool ReadOptional(const FJsonObject& Doc, const TCHAR* Key, TOptional<T>& Out, Reader ReadField)
{
    if (!Doc.HasField(Key)) return true;
    T Value;
    if (!ReadField(Doc, Key, Value)) return false;
    Out = MoveTemp(Value);
    return true;
}

/** Decode a strict, finite JSON number, without string coercion. */
bool ReadNumber(const FJsonObject& Doc, const TCHAR* Key, double& Out)
{
    const auto Field = Doc.TryGetField(Key);
    return Field && Field->Type == EJson::Number && Field->TryGetNumber(Out) && FMath::IsFinite(Out);
}

/** Decode one finite XYZ override. */
bool ReadVector(const FJsonObject& Doc, const TCHAR* Key, FVector& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Doc.TryGetArrayField(Key, Values) || Values->Num() != 3) return false;
    for (int32 Index = 0; Index < 3; ++Index)
        if ((*Values)[Index]->Type != EJson::Number || !(*Values)[Index]->TryGetNumber(Out[Index])
            || !FMath::IsFinite(Out[Index])) return false;
    return true;
}

/** Serialize a set in UI order with links, overrides and embedded definitions distinct. */
TSharedRef<FJsonObject> EncodeBallSet(const FBoingBallSet& Set)
{
    auto Node = MakeShared<FJsonObject>();
    Node->SetStringField(TEXT("placement"), Set.Placement == EBoingBallPlacement::Grid ? TEXT("grid") : TEXT("manual"));
    Node->SetNumberField(TEXT("seed"), Set.Seed);
    Node->SetStringField(TEXT("last_id"), LexToString(Set.LastId));
    TArray<TSharedPtr<FJsonValue>> Instances;
    for (const auto& Instance : Set.Instances)
    {
        auto Row = MakeShared<FJsonObject>();
        Row->SetStringField(TEXT("id"), LexToString(Instance.Id));
        Row->SetStringField(TEXT("name"), Instance.Name);
        if (!Instance.BallId.IsEmpty()) Row->SetStringField(TEXT("ball_id"), Instance.BallId);
        if (!Instance.MaterialId.IsEmpty()) Row->SetStringField(TEXT("material_id"), Instance.MaterialId);
        if (!Instance.AudioId.IsEmpty()) Row->SetStringField(TEXT("audio_id"), Instance.AudioId);
        if (Instance.EmbeddedBall.IsSet()) Row->SetObjectField(TEXT("ball"), Boing::BallJson::Encode(*Instance.EmbeddedBall));
        if (Instance.EmbeddedMaterial.IsSet()) Row->SetObjectField(TEXT("material"), Boing::BallJson::Encode(*Instance.EmbeddedMaterial));
        if (Instance.Diameter.IsSet()) Row->SetNumberField(TEXT("diameter_cm"), *Instance.Diameter);
        if (Instance.MassKg.IsSet()) Row->SetNumberField(TEXT("mass_kg"), *Instance.MassKg);
        if (Instance.Density.IsSet()) Row->SetNumberField(TEXT("density_kg_m3"), *Instance.Density);
        const auto Vector = [&](const TCHAR* Key, const TOptional<FVector>& Value) {
            if (Value.IsSet()) Row->SetArrayField(Key, {MakeShared<FJsonValueNumber>(Value->X),
                MakeShared<FJsonValueNumber>(Value->Y), MakeShared<FJsonValueNumber>(Value->Z)});
        };
        Vector(TEXT("position_cm"), Instance.Position);
        Vector(TEXT("velocity_cm_s"), Instance.Velocity);
        Vector(TEXT("orientation_deg"), Instance.Angles);
        Vector(TEXT("angular_rad_s"), Instance.Angular);
        Instances.Add(MakeShared<FJsonValueObject>(Row));
    }
    Node->SetArrayField(TEXT("instances"), MoveTemp(Instances));
    return Node;
}

/** Validate known fields before resolving references against the proposed library. */
bool DecodeBallSet(const FJsonObject& Doc, FBoingBallSet& Set)
{
    FString Placement;
    double Seed = 0;
    const TArray<TSharedPtr<FJsonValue>>* Instances = nullptr;
    if (Doc.Values.Num() != 4 || !ReadString(Doc, TEXT("placement"), Placement)
        || (!Placement.Equals(TEXT("manual"), ESearchCase::CaseSensitive) && !Placement.Equals(TEXT("grid"), ESearchCase::CaseSensitive))
        || !ReadNumber(Doc, TEXT("seed"), Seed) || Seed < 0 || Seed > MAX_uint32 || Seed != FMath::FloorToDouble(Seed)
        || !ReadInstanceId(Doc, TEXT("last_id"), Set.LastId)
        || !Doc.TryGetArrayField(TEXT("instances"), Instances) || Instances->Num() > FBoingBallSet::MaxBalls) return false;
    Set.Placement = Placement.Equals(TEXT("grid"), ESearchCase::CaseSensitive) ? EBoingBallPlacement::Grid : EBoingBallPlacement::Manual;
    Set.Seed = static_cast<uint32>(Seed);
    const auto IdField = [](const FJsonObject& Row, const TCHAR* Key, FString& Out) {
        return ReadString(Row, Key, Out) && !Out.IsEmpty();
    };
    const auto Embedded = [](const FJsonObject& Row, const TCHAR* Key, auto& Out) {
        const TSharedPtr<FJsonObject>* Node = nullptr;
        return Row.TryGetObjectField(Key, Node) && Boing::BallJson::Decode(**Node, Out);
    };
    for (const auto& Value : *Instances)
    {
        const TSharedPtr<FJsonObject>* Row = nullptr;
        auto& Instance = Set.Instances.AddDefaulted_GetRef();
        Instance.BallId.Reset();
        TOptional<FString> BallId, MaterialId, AudioId;
        if (!Value->TryGetObject(Row) || !ReadInstanceId(**Row, TEXT("id"), Instance.Id)
            || !ReadString(**Row, TEXT("name"), Instance.Name)
            || !ReadOptional(**Row, TEXT("ball_id"), BallId, IdField)
            || !ReadOptional(**Row, TEXT("material_id"), MaterialId, IdField)
            || !ReadOptional(**Row, TEXT("audio_id"), AudioId, IdField)
            || !ReadOptional(**Row, TEXT("ball"), Instance.EmbeddedBall, Embedded)
            || !ReadOptional(**Row, TEXT("material"), Instance.EmbeddedMaterial, Embedded)
            || !ReadOptional(**Row, TEXT("diameter_cm"), Instance.Diameter, ReadNumber)
            || !ReadOptional(**Row, TEXT("mass_kg"), Instance.MassKg, ReadNumber)
            || !ReadOptional(**Row, TEXT("density_kg_m3"), Instance.Density, ReadNumber)
            || !ReadOptional(**Row, TEXT("position_cm"), Instance.Position, ReadVector)
            || !ReadOptional(**Row, TEXT("velocity_cm_s"), Instance.Velocity, ReadVector)
            || !ReadOptional(**Row, TEXT("orientation_deg"), Instance.Angles, ReadVector)
            || !ReadOptional(**Row, TEXT("angular_rad_s"), Instance.Angular, ReadVector)) return false;
        const int32 Known = 2 + BallId.IsSet() + MaterialId.IsSet() + AudioId.IsSet() + Instance.EmbeddedBall.IsSet()
            + Instance.EmbeddedMaterial.IsSet() + Instance.Diameter.IsSet() + Instance.MassKg.IsSet()
            + Instance.Density.IsSet() + Instance.Position.IsSet() + Instance.Velocity.IsSet()
            + Instance.Angles.IsSet() + Instance.Angular.IsSet();
        if ((*Row)->Values.Num() != Known) return false;
        if (BallId.IsSet()) Instance.BallId = MoveTemp(*BallId);
        if (MaterialId.IsSet()) Instance.MaterialId = MoveTemp(*MaterialId);
        if (AudioId.IsSet()) Instance.AudioId = MoveTemp(*AudioId);
    }
    return true;
}

/** Cache the applied values independently of later changes to named components. */
TArray<TSharedPtr<FJsonValue>> EncodeResolved(const TArray<FBoingResolvedBall>& Balls)
{
    TArray<TSharedPtr<FJsonValue>> Result;
    for (const auto& Ball : Balls)
    {
        auto Row = MakeShared<FJsonObject>();
        Row->SetStringField(TEXT("id"), LexToString(Ball.Id));
        Row->SetStringField(TEXT("name"), Ball.Name);
        Row->SetObjectField(TEXT("ball"), Boing::BallJson::Encode(Ball.Ball));
        Row->SetObjectField(TEXT("material"), Boing::BallJson::Encode(Ball.Material));
        Result.Add(MakeShared<FJsonValueObject>(Row));
    }
    return Result;
}

/** Read the self-contained applied values from a local library document only. */
bool DecodeResolved(const FJsonObject& Doc, TArray<FBoingResolvedBall>& Balls)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Doc.TryGetArrayField(TEXT("resolved_balls"), Values) || Values->Num() > FBoingBallSet::MaxBalls) return false;
    for (const auto& Value : *Values)
    {
        const TSharedPtr<FJsonObject>* Row = nullptr;
        const TSharedPtr<FJsonObject>* Ball = nullptr;
        const TSharedPtr<FJsonObject>* Material = nullptr;
        auto& Data = Balls.AddDefaulted_GetRef();
        if (!Value->TryGetObject(Row) || (*Row)->Values.Num() != 4 || !ReadInstanceId(**Row, TEXT("id"), Data.Id)
            || !ReadString(**Row, TEXT("name"), Data.Name)
            || !(*Row)->TryGetObjectField(TEXT("ball"), Ball) || !Boing::BallJson::Decode(**Ball, Data.Ball)
            || !(*Row)->TryGetObjectField(TEXT("material"), Material) || !Boing::BallJson::Decode(**Material, Data.Material)) return false;
    }
    return true;
}

/** Serialize a preset value around the accepted preferences codec. */
TSharedRef<FJsonObject> EncodeValue(const FBoingPresetValue& Value, bool bWorking = false)
{
    auto Result = MakeShared<FJsonObject>();
    const auto Camera = Value.EffectiveCamera();
    Result->SetBoolField(TEXT("wide"), Camera.Mode == EBoingCameraMode::Wide);
    Result->SetObjectField(TEXT("camera"), Boing::Cameras::Encode(Camera));
    Result->SetObjectField(TEXT("settings"), Object(Value.Settings.Encode()));
    Result->SetObjectField(TEXT("audio_profile"), Boing::AudioProfiles::Encode(Value.AudioProfile));
    Result->SetObjectField(TEXT("visualization"), Boing::Visualization::Write(Value.Visualization));
    Result->SetObjectField(TEXT("display"), Boing::Display::Encode(Value.Display));
    Result->SetObjectField(TEXT("ball"), Boing::BallJson::Encode(Value.Ball));
    Result->SetObjectField(TEXT("material"), Boing::BallJson::Encode(Value.Material));
    Result->SetObjectField(TEXT("ball_set"), EncodeBallSet(Value.BallSet));
    if (bWorking) Result->SetArrayField(TEXT("resolved_balls"), EncodeResolved(Value.ResolvedBalls));
    using namespace Boing::SceneDefinitions;
    Result->SetObjectField(TEXT("room"), EncodeRoom(Value.Room));
    Result->SetObjectField(TEXT("room_material"), EncodeRoomMaterial(Value.RoomMaterial));
    Result->SetObjectField(TEXT("lighting"), EncodeLighting(Value.Lighting));
    TArray<TSharedPtr<FJsonValue>> Surfaces;
    for (const auto& Material : Value.Surfaces)
        Surfaces.Add(MakeShared<FJsonValueObject>(EncodeRoomMaterial(Material)));
    Result->SetArrayField(TEXT("surfaces"), MoveTemp(Surfaces));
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

/** Decode the fields owned by the document version, preserving legacy defaults. */
bool DecodeValue(const FJsonObject& Parent, const TCHAR* Key, FBoingPresetValue& Value, int32 LibraryVersion, bool bWorking = false)
{
    const TSharedPtr<FJsonObject>* Node = nullptr;
    const TSharedPtr<FJsonObject>* Settings = nullptr;
    const TSharedPtr<FJsonObject>* Audio = nullptr;
    double Version = 0, Master, Bounce;
    bool Flag;
    const int32 FieldCount = LibraryVersion == 1 ? 2 : LibraryVersion == 2 ? 4 : (bWorking ? 6 : 5)
        + (LibraryVersion >= 4 ? 4 : 0) + (LibraryVersion >= 5 ? 1 : 0) + (LibraryVersion >= 6 ? 2 : 0)
        + (LibraryVersion >= 7 ? 1 : 0);
    return Parent.TryGetObjectField(Key, Node) && (*Node)->Values.Num() == FieldCount
        && (*Node)->TryGetBoolField(TEXT("wide"), Value.bWide)
        && (*Node)->TryGetObjectField(TEXT("settings"), Settings) && (*Settings)->Values.Num() == 15
        && HasFields(**Settings, EJson::Number, {TEXT("version"), TEXT("gravity"), TEXT("restitution"),
            TEXT("playback_speed"), TEXT("quality"), TEXT("ui_scale"), TEXT("ui_opacity")})
        && HasFields(**Settings, EJson::Boolean, {TEXT("rotation"), TEXT("shadows"), TEXT("reflection"), TEXT("diagnostics")})
        && (*Settings)->TryGetNumberField(TEXT("version"), Version)
        && (Version == 2 || (LibraryVersion >= 7 && Version == 3))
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
        }()) && (LibraryVersion < 3 || [&] {
            const TSharedPtr<FJsonObject>* Set;
            return (*Node)->TryGetObjectField(TEXT("ball_set"), Set) && DecodeBallSet(**Set, Value.BallSet)
                && (!bWorking || DecodeResolved(**Node, Value.ResolvedBalls));
        }()) && (LibraryVersion < 4 || [&] {
            using namespace Boing::SceneDefinitions;
            const TSharedPtr<FJsonObject>* Room;
            const TSharedPtr<FJsonObject>* Material;
            const TSharedPtr<FJsonObject>* Lighting;
            const TArray<TSharedPtr<FJsonValue>>* Surfaces;
            if (!(*Node)->TryGetObjectField(TEXT("room"), Room) || !DecodeRoom(**Room, Value.Room)
                || !(*Node)->TryGetObjectField(TEXT("room_material"), Material) || !DecodeRoomMaterial(**Material, Value.RoomMaterial)
                || !(*Node)->TryGetObjectField(TEXT("lighting"), Lighting) || !DecodeLighting(**Lighting, Value.Lighting)
                || !(*Node)->TryGetArrayField(TEXT("surfaces"), Surfaces) || Surfaces->Num() != 5) return false;
            for (int32 Index = 0; Index < Surfaces->Num(); ++Index)
            {
                const TSharedPtr<FJsonObject>* Field;
                if (!(*Surfaces)[Index]->TryGetObject(Field) || !DecodeRoomMaterial(**Field, Value.Surfaces[Index])) return false;
            }
            return true;
        }()) && [&] {
            if (LibraryVersion < 5)
            {
                Value.Camera = Value.EffectiveCamera();
                return true;
            }
            const TSharedPtr<FJsonObject>* Camera = nullptr;
            return (*Node)->TryGetObjectField(TEXT("camera"), Camera) && Boing::Cameras::Decode(**Camera, Value.Camera)
                && Value.bWide == (Value.Camera.Mode == EBoingCameraMode::Wide);
        }() && (LibraryVersion < 6 || [&] {
            const TSharedPtr<FJsonObject>* Profile = nullptr;
            const TSharedPtr<FJsonObject>* Visual = nullptr;
            return (*Node)->TryGetObjectField(TEXT("audio_profile"), Profile)
                && Boing::AudioProfiles::Decode(**Profile, Value.AudioProfile)
                && (*Node)->TryGetObjectField(TEXT("visualization"), Visual)
                && Boing::Visualization::Read(**Visual, Value.Visualization);
        }()) && (LibraryVersion < 7 || [&] {
            const TSharedPtr<FJsonObject>* Display = nullptr;
            return (*Node)->TryGetObjectField(TEXT("display"), Display) && Boing::Display::Decode(**Display, Value.Display);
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
        TEXT("camera"), TEXT("visualization"), TEXT("ball"), TEXT("ball-material"), TEXT("room"),
        TEXT("room-material"), TEXT("lighting"), TEXT("ball-set"), TEXT("display"), TEXT("demonstration")};
    return Result;
}

const TArray<FString>& FBoingPresetLibrary::Categories()
{
    static const TArray<FString> Result{TEXT("ball"), TEXT("ball-material"), TEXT("ball-set"), TEXT("room"),
        TEXT("room-material"), TEXT("lighting"), TEXT("audio"), TEXT("physics"), TEXT("camera"),
        TEXT("rendering"), TEXT("display"), TEXT("visualization"), TEXT("demonstration"), PlaylistCategory};
    return Result;
}

FString FBoingPresetLibrary::FactoryId(const FString& Category) { return TEXT("factory:") + Category; }
TArray<FString> FBoingPresetLibrary::FactoryIds(const FString& Category)
{
    TArray<FString> Ids;
    if (Category == TEXT("ball-material")) Ids = Boing::BallMaterials::FactoryIds();
    else if (Category == TEXT("ball-set")) Ids = Boing::BallSets::FactoryIds();
    else if (Category == TEXT("camera")) Ids = Boing::Cameras::FactoryIds();
    else if (Category == TEXT("audio")) for (const TCHAR* Id : AudioIds) Ids.Add(Id);
    else if (Category == TEXT("visualization")) for (const TCHAR* Id : VisualizationIds) Ids.Add(Id);
    else if (Category == TEXT("room") || Category == TEXT("room-material") || Category == TEXT("lighting"))
        Ids = Boing::SceneDefinitions::FactoryIds(Category);
    else Ids.Add(FactoryId(Category));
    Ids.Append(Boing::Demonstrations::FactoryIds(Category));
    return Ids;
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
        Screensaver = MoveTemp(Parsed.Screensaver);
        return;
    }
    FString Backup;
    Parsed = FBoingPresetLibrary();
    if (Read(Path + TEXT(".bak"), Backup) && Parsed.Decode(Backup, false))
    {
        Working = Parsed.Working;
        Records = MoveTemp(Parsed.Records);
        Defaults = MoveTemp(Parsed.Defaults);
        Screensaver = MoveTemp(Parsed.Screensaver);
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
    if (Id.Equals(FactoryId(PlaylistCategory), ESearchCase::CaseSensitive))
    {
        Out = {Id, PlaylistCategory, TEXT("Factory Showcase"), {}, {}, FactoryPlaylist()};
        return true;
    }
    FString Name;
    FBoingBallMaterial Appearance;
    if (Boing::BallMaterials::Factory(Id, Name, Appearance))
    {
        Out = {Id, TEXT("ball-material"), Name, {}, {}};
        Out.Value.Material = MoveTemp(Appearance);
        return true;
    }
    FBoingBallSet Set;
    if (Boing::BallSets::Factory(Id, Name, Set))
    {
        Out = {Id, TEXT("ball-set"), Name, {}, {}};
        Out.Value.BallSet = MoveTemp(Set);
        return true;
    }
    FBoingCameraProfile Camera;
    if (Boing::Cameras::Factory(Id, Name, Camera))
    {
        Out = {Id, TEXT("camera"), Name, {}, {}};
        Out.Value.Camera = Camera;
        Out.Value.bWide = Camera.Mode == EBoingCameraMode::Wide;
        return true;
    }
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(AudioIds); ++Index)
    {
        if (!Id.Equals(AudioIds[Index], ESearchCase::CaseSensitive)) continue;
        Out = {Id, TEXT("audio"), AudioNames[Index], {}, {}};
        Out.Value.AudioProfile = Boing::AudioProfiles::Factory(static_cast<Boing::AudioBank>(Index));
        if (Index == 1) Out.Value.Settings.Audio.Spatial = false;
        if (Index == 4)
        {
            Out.Value.Settings.Audio.Master = 0.65;
            Out.Value.Settings.Audio.Bounce = 0.45;
        }
        return true;
    }
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(VisualizationIds); ++Index)
    {
        if (!Id.Equals(VisualizationIds[Index], ESearchCase::CaseSensitive)) continue;
        Out = {Id, TEXT("visualization"), VisualizationNames[Index], {}, {}};
        Out.Value.Visualization = Boing::Visualization::Factory(VisualizationKeys[Index]);
        return true;
    }
    if (Boing::Demonstrations::Factory(Id, Out)) return true;
    using namespace Boing::SceneDefinitions;
    FBoingPresetValue Scene;
    if (FactoryRoom(Id, Name, Scene.Room))
    {
        FactoryRoomOverrides(Id, Scene.Surfaces);
        Out = {Id, TEXT("room"), Name, MoveTemp(Scene), {}};
        return true;
    }
    if (FactoryMaterial(Id, Name, Scene.RoomMaterial))
    {
        Out = {Id, TEXT("room-material"), Name, MoveTemp(Scene), {}};
        return true;
    }
    if (FactoryLighting(Id, Name, Scene.Lighting))
    {
        Out = {Id, TEXT("lighting"), Name, MoveTemp(Scene), {}};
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

bool FBoingPresetLibrary::ResolveBallAudio(FBoingBallDefinition& Ball) const
{
    if (!Ball.AudioId.IsEmpty())
    {
        FBoingPresetRecord Audio;
        if (!Find(Ball.AudioId, Audio) || Audio.Category != TEXT("audio")) return false;
        Ball.AudioOverride = FBoingEmbeddedAudio{Audio.Value.Settings.Audio, Audio.Value.AudioProfile};
    }
    return !Ball.AudioOverride.IsSet() || Ball.AudioOverride->IsValid();
}

bool FBoingPresetLibrary::ResolveBallSet(const FBoingBallSet& Set, TArray<FBoingResolvedBall>& Out, const FVector& RoomSize) const
{
    if (Set.Instances.Num() > FBoingBallSet::MaxBalls) return false;
    TArray<FBoingResolvedBall> Candidate;
    for (const auto& Instance : Set.Instances)
    {
        auto& Row = Candidate.AddDefaulted_GetRef();
        Row.Id = Instance.Id;
        Row.Name = Instance.Name;
        const bool bNamedBall = !Instance.BallId.IsEmpty();
        if (Instance.Id == 0 || Instance.Id > Set.LastId || bNamedBall == Instance.EmbeddedBall.IsSet()
            || (!Instance.MaterialId.IsEmpty() && Instance.EmbeddedMaterial.IsSet())
            || (Instance.MassKg.IsSet() && Instance.Density.IsSet())) return false;
        if (Instance.EmbeddedBall.IsSet())
        {
            Row.Ball = *Instance.EmbeddedBall;
            if (!Row.Ball.MaterialId.IsEmpty() || !Row.Ball.Fits(LargestRoom)) return false;
        }
        else
        {
            FBoingPresetRecord Ball;
            if (!Find(Instance.BallId, Ball) || Ball.Category != TEXT("ball")) return false;
            Row.Ball = Ball.Value.Ball;
        }
        if (Instance.EmbeddedMaterial.IsSet()) Row.Material = *Instance.EmbeddedMaterial;
        else
        {
            FBoingPresetRecord Material;
            const FString& Id = Instance.MaterialId.IsEmpty() ? Row.Ball.MaterialId : Instance.MaterialId;
            if (!Find(Id, Material) || Material.Category != TEXT("ball-material")) return false;
            Row.Material = Material.Value.Material;
        }
        Row.Ball.MaterialId.Reset();
        if (!Instance.AudioId.IsEmpty()) Row.Ball.AudioId = Instance.AudioId;
        if (!ResolveBallAudio(Row.Ball)) return false;
        Row.Ball.AudioId.Reset();
        if (Instance.Diameter.IsSet()) Row.Ball.Diameter = *Instance.Diameter;
        if (Instance.MassKg.IsSet()) { Row.Ball.MassKg = *Instance.MassKg; Row.Ball.bUseDensity = false; }
        if (Instance.Density.IsSet()) { Row.Ball.Density = *Instance.Density; Row.Ball.bUseDensity = true; }
        if (Instance.Position.IsSet()) Row.Ball.Position = *Instance.Position;
        if (Instance.Velocity.IsSet()) Row.Ball.Velocity = *Instance.Velocity;
        if (Instance.Angles.IsSet()) Row.Ball.Angles = *Instance.Angles;
        if (Instance.Angular.IsSet()) Row.Ball.Angular = *Instance.Angular;
    }
    Candidate.Sort([](const auto& A, const auto& B) { return A.Id < B.Id; });
    if (!Set.Layout(Candidate, RoomSize)) return false;
    Out = MoveTemp(Candidate);
    return true;
}

bool FBoingPresetLibrary::ResolveRoom(FBoingPresetValue& Value) const
{
    if (!Value.Room.IsValid() || Value.Surfaces.Num() != 5) return false;
    auto Effective = Value.Surfaces;
    for (int32 Face = 0; Face < Effective.Num(); ++Face)
    {
        const auto& Reference = Value.Room.Materials[Face];
        if (Reference.IsEmpty()) continue;
        FBoingPresetRecord Material;
        if (!Find(Reference, Material) || Material.Category != TEXT("room-material")) return false;
        Effective[Face] = Material.Value.RoomMaterial;
    }
    if (!Value.Room.RecommendedBallSet.IsEmpty())
    {
        FBoingPresetRecord Set;
        if (!Find(Value.Room.RecommendedBallSet, Set) || Set.Category != TEXT("ball-set")) return false;
    }
    Value.Surfaces = MoveTemp(Effective);
    return true;
}

bool FBoingPresetLibrary::PrepareWorking(FBoingPresetValue& Value) const
{
    if (!ValidLegacyValue(Value)) return false;
    if ((Value.Ball.AudioId != Working.Ball.AudioId || !Value.Ball.AudioOverride.IsSet())
        && !ResolveBallAudio(Value.Ball)) return false;
    // Applied effective surfaces survive shared preset edits until explicitly reloaded.
    auto EffectiveRoom = Value;
    if (!ResolveRoom(EffectiveRoom)) return false;
    if (Value.Room.Materials != Working.Room.Materials || Value.Surfaces != Working.Surfaces)
        Value.Surfaces = MoveTemp(EffectiveRoom.Surfaces);
    // A room-only structural change validates actual applied positions, including previously placed rows.
    if (Value.BallSet == Working.BallSet && Value.ResolvedBalls == Working.ResolvedBalls)
        return ValidWorkingRows(Value);
    return ResolveBallSet(Value.BallSet, Value.ResolvedBalls, Value.Room.Size) && ValidWorkingRows(Value);
}

void FBoingPresetLibrary::ApplyComponent(const FBoingPresetRecord& Record, FBoingPresetValue& Value) const
{
    const auto& Source = Record.Value.Settings;
    auto& Target = Value.Settings;
    if (Record.Category == TEXT("physics")) Target.Physics = Source.Physics;
    else if (Record.Category == TEXT("audio"))
    {
        Target.Audio = Source.Audio;
        Value.AudioProfile = Record.Value.AudioProfile;
    }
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
    else if (Record.Category == TEXT("ball-set")) Value.BallSet = Record.Value.BallSet;
    else if (Record.Category == TEXT("room"))
    {
        Value.Room = Record.Value.Room;
        Value.Surfaces = Record.Value.Surfaces;
    }
    else if (Record.Category == TEXT("room-material")) Value.RoomMaterial = Record.Value.RoomMaterial;
    else if (Record.Category == TEXT("lighting")) Value.Lighting = Record.Value.Lighting;
    else if (Record.Category == TEXT("camera"))
    {
        Value.Camera = Record.Value.EffectiveCamera();
        Value.bWide = Value.Camera.Mode == EBoingCameraMode::Wide;
    }
    else if (Record.Category == TEXT("visualization"))
    {
        Target.bDiagnostics = Source.bDiagnostics;
        Value.Visualization = Record.Value.Visualization;
    }
    else if (Record.Category == TEXT("display")) Value.Display = Record.Value.Display;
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
        {
            Value.Ball.MaterialId.Reset(); // An independent demo owns its resolved appearance.
            if (!ResolveRoom(Value) || !ResolveBallSet(Value.BallSet, Value.ResolvedBalls, Value.Room.Size)) return false;
        }
    }
    else
    {
        ApplyComponent(Record, Value);
        if (Record.Category == TEXT("room") && !ResolveRoom(Value)) return false;
        if (Record.Category == TEXT("ball-set"))
        {
            if (!ResolveBallSet(Value.BallSet, Value.ResolvedBalls, Value.Room.Size)) return false;
            // Directly loading Factory Original restores its authored sphere. Legacy
            // linked demos use the empty factory selection with their explicit Ball and Material.
            if (Record.Id == FactoryId(TEXT("ball-set")))
            {
                Value.Ball = {};
                Value.Material = {};
                Value.Settings.Physics.InitialVelocity = Boing::Parameters{}.StartVelocity;
                Value.Settings.Physics.AngularVelocity = Boing::Parameters{}.AngularVelocity;
            }
        }
    }
    if (!ResolveBallAudio(Value.Ball) || !ValidWorkingRows(Value)) return false;
    Out = MoveTemp(Value);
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
    return ResolveBallAudio(Value.Ball) && ResolveRoom(Value)
        && ResolveBallSet(Value.BallSet, Value.ResolvedBalls, Value.Room.Size) && ValidWorkingRows(Value);
}

TArray<FString> FBoingPresetLibrary::DifferentComponents(const TMap<FString, FString>& Links) const
{
    TArray<FString> Result;
    auto Composed = Working;
    const bool bComposed = Compose(Links, Composed);
    for (const FString& Category : RuntimeCategories())
    {
        if (Category == TEXT("demonstration")) continue;
        if (Category == TEXT("room") && (!bComposed || Composed.Room != Working.Room || Composed.Surfaces != Working.Surfaces))
        {
            Result.Add(Category);
            continue;
        }
        FBoingPresetRecord Chosen;
        auto Projected = Working;
        const FString* Id = Links.Find(Category);
        if (!Id || !Find(*Id, Chosen) || Chosen.Category != Category) { Result.Add(Category); continue; }
        if (Category == TEXT("ball-set"))
        {
            TArray<FBoingResolvedBall> Rows;
            if (!ResolveBallSet(Chosen.Value.BallSet, Rows, Working.Room.Size) || Rows != Working.ResolvedBalls) Result.Add(Category);
            continue;
        }
        ApplyComponent(Chosen, Projected);
        auto Ball = Chosen.Value.Ball;
        Ball.MaterialId = Working.Ball.MaterialId;
        if (Category == TEXT("ball") && !ResolveBallAudio(Ball)) { Result.Add(Category); continue; }
        if (*Id == FactoryId(TEXT("ball")))
        {
            Ball.Velocity = Working.Ball.Velocity;
            Ball.Angular = Working.Ball.Angular;
        }
        if ((Category == TEXT("room-material") && Projected.RoomMaterial != Working.RoomMaterial)
            || (Category == TEXT("lighting") && Projected.Lighting != Working.Lighting)
            || (Category == TEXT("ball") && Ball != Working.Ball)
            || (Category == TEXT("ball-material") && Projected.Material != Working.Material)
            || (Category == TEXT("audio") && Projected.AudioProfile != Working.AudioProfile)
            || (Category == TEXT("visualization") && Projected.Visualization != Working.Visualization)
            || (Category == TEXT("display") && Projected.Display != Working.Display)
            || (Category != TEXT("ball") && (Projected.EffectiveCamera() != Working.EffectiveCamera()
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
    if (Id == Screensaver.DemonstrationId || Id == Screensaver.PlaylistId)
        Names.Add(TEXT("Screensaver preferences"));
    return Names;
}

bool FBoingPresetLibrary::HasSelection(const FString& Id, const TCHAR* Category) const
{
    if (Id.IsEmpty()) return true;
    FBoingPresetRecord Found;
    return Find(Id, Found) && Found.Category == Category;
}

bool FBoingPresetLibrary::ValidatePlaylist(const FBoingPlaylist& Value) const
{
    return Value.IsValid() && !Value.Entries.ContainsByPredicate([this](const FBoingPlaylistEntry& Entry) {
        return !HasSelection(Entry.DemonstrationId, TEXT("demonstration"));
    });
}

bool FBoingPresetLibrary::Validate() const
{
    if (!ValidLegacyValue(Working) || !ValidWorkingRows(Working) || Records.Num() > MaxPresets
        || !Screensaver.IsValid() || !HasSelection(Screensaver.PlaylistId, PlaylistCategory)
        || !HasSelection(Screensaver.DemonstrationId, TEXT("demonstration"))) return false;
    TArray<FBoingResolvedBall> Rows;
    if (!ResolveBallSet(Working.BallSet, Rows, Working.Room.Size)) return false;
    auto WorkingRoom = Working;
    if (!ResolveRoom(WorkingRoom)) return false;
    TSet<FString> Ids, Names;
    for (const auto& Item : Records)
    {
        const FString NameKey = Item.Category + TEXT(":") + Item.Name.ToLower();
        const FString FactoryName = Item.Category == TEXT("demonstration") ? TEXT("modern original") : TEXT("factory default");
        const bool bProtectedName = FactoryIds(Item.Category).ContainsByPredicate([&](const FString& Id) {
            FBoingPresetRecord FactoryRecord;
            return Find(Id, FactoryRecord) && Item.Name.Equals(FactoryRecord.Name, ESearchCase::IgnoreCase);
        });
        // Versions through 5 permitted custom names that coincide with new factory labels.
        const bool bLegacyName = Item.Category == TEXT("audio") || Item.Category == TEXT("visualization");
        if ((bProtectedName && !bLegacyName) || !ValidId(Item.Id) || Ids.Contains(Item.Id) || !ValidName(Item.Name) || Item.Name.ToLower() == FactoryName
            || Names.Contains(NameKey) || !Categories().ContainsByPredicate([&](const FString& Category) {
                return Item.Category.Equals(Category, ESearchCase::CaseSensitive);
            }) || !ValidLegacyValue(Item.Value) || !Item.Value.ResolvedBalls.IsEmpty()
            || (!Item.Links.IsEmpty() && (Item.Category != TEXT("demonstration") || Item.Links.Num() != RuntimeCategories().Num() - 1)))
            return false;
        Ids.Add(Item.Id);
        Names.Add(NameKey);
    }
    for (const auto& Item : Records)
    {
        if (Item.Category == PlaylistCategory)
        {
            if (!ValidatePlaylist(Item.Playlist)) return false;
            continue;
        }
        if (Item.Playlist != FBoingPlaylist{}) return false;
        if (Item.Category == TEXT("ball"))
        {
            FBoingPresetRecord Material;
            if (!Find(Item.Value.Ball.MaterialId, Material) || Material.Category != TEXT("ball-material")) return false;
            auto Definition = Item.Value.Ball;
            if (!ResolveBallAudio(Definition)) return false;
        }
        if (Item.Category == TEXT("ball-set") || (Item.Category == TEXT("demonstration") && Item.Links.IsEmpty()))
        {
            const auto& Size = Item.Category == TEXT("ball-set") ? LargestRoom : Item.Value.Room.Size;
            if (!ResolveBallSet(Item.Value.BallSet, Rows, Size)) return false;
            if (Item.Category == TEXT("demonstration") && Rows.IsEmpty() && !Item.Value.Ball.Fits(Size)) return false;
            if (Item.Category == TEXT("demonstration") && Item.Value.BallSet.Instances.ContainsByPredicate([](const auto& Row) {
                return !Row.BallId.IsEmpty() || !Row.MaterialId.IsEmpty() || !Row.AudioId.IsEmpty()
                    || (Row.EmbeddedBall.IsSet() && !Row.EmbeddedBall->AudioId.IsEmpty());
            })) return false;
        }
        else if (Item.Value.BallSet != FBoingBallSet{}) return false;
        auto Scene = Item.Value;
        if (!ResolveRoom(Scene) || (!Item.Links.IsEmpty() && !Compose(Item.Links, Scene))) return false;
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
        if (Record.Category == PlaylistCategory)
            for (const auto& Entry : Record.Playlist.Entries) Pending.Add(Entry.DemonstrationId);
        if (Record.Category == TEXT("ball"))
        {
            Pending.Add(Record.Value.Ball.MaterialId);
            if (!Record.Value.Ball.AudioId.IsEmpty()) Pending.Add(Record.Value.Ball.AudioId);
        }
        if (Record.Category == TEXT("room"))
        {
            for (const auto& Reference : Record.Value.Room.Materials)
                if (!Reference.IsEmpty()) Pending.Add(Reference);
            if (!Record.Value.Room.RecommendedBallSet.IsEmpty()) Pending.Add(Record.Value.Room.RecommendedBallSet);
        }
        if (Record.Category == TEXT("ball-set"))
            for (const auto& Instance : Record.Value.BallSet.Instances)
            {
                if (!Instance.BallId.IsEmpty()) Pending.Add(Instance.BallId);
                if (!Instance.MaterialId.IsEmpty()) Pending.Add(Instance.MaterialId);
                if (!Instance.AudioId.IsEmpty()) Pending.Add(Instance.AudioId);
                if (Instance.EmbeddedBall.IsSet() && !Instance.EmbeddedBall->AudioId.IsEmpty())
                    Pending.Add(Instance.EmbeddedBall->AudioId);
            }
    }
    return Closure;
}

FString FBoingPresetLibrary::Encode(const FString& Selected, bool bPortableLibrary) const
{
    auto Doc = MakeShared<FJsonObject>();
    Doc->SetNumberField(TEXT("version"), CurrentLibraryVersion);
    Doc->SetStringField(TEXT("format"), Selected.IsEmpty()
        ? (bPortableLibrary ? TEXT("library-export") : TEXT("library")) : TEXT("bundle"));
    TArray<TSharedPtr<FJsonValue>> Entries;
    TSet<FString> Closure;
    if (Selected.IsEmpty())
    {
        if (!bPortableLibrary)
        {
            Doc->SetObjectField(TEXT("working"), EncodeValue(Working, true));
            Doc->SetObjectField(TEXT("screensaver"), Boing::ScreensaverValues::Encode(Screensaver));
        }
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
        Node->SetObjectField(TEXT("value"), Item.Category == PlaylistCategory
            ? Boing::ScreensaverValues::Encode(Item.Playlist) : EncodeValue(Item.Value));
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
    if (!Doc
        || !HasFields(*Doc, EJson::Number, {TEXT("version")})
        || !Doc->TryGetNumberField(TEXT("version"), Version)
        || Version < 1 || Version > CurrentLibraryVersion || Version != FMath::FloorToDouble(Version)
        || Doc->Values.Num() != ((bBundle || bPortableLibrary) ? 4 : Version >= 8 ? 6 : 5)
        || !Doc->TryGetStringField(TEXT("format"), Format)
        || !Format.Equals(bBundle ? TEXT("bundle") : bPortableLibrary ? TEXT("library-export") : TEXT("library"), ESearchCase::CaseSensitive)
        || !Doc->TryGetArrayField(TEXT("records"), Entries) || Entries->Num() > MaxPresets)
        return false;
    if (!bBundle && ((!bPortableLibrary && !DecodeValue(*Doc, TEXT("working"), Working, Version, true))
        || !DecodeIds(*Doc, TEXT("defaults"), Defaults)))
        return false;
    if (Version >= 8 && !bBundle && !bPortableLibrary)
    {
        const TSharedPtr<FJsonObject>* Preferences = nullptr;
        if (!Doc->TryGetObjectField(TEXT("screensaver"), Preferences)
            || !Boing::ScreensaverValues::Decode(**Preferences, Screensaver)) return false;
    }
    else if (Version < 8 && Defaults.Contains(PlaylistCategory)) return false;
    for (const auto& Entry : *Entries)
    {
        const TSharedPtr<FJsonObject>* Node = nullptr;
        FBoingPresetRecord Item;
        if (!Entry->TryGetObject(Node) || (*Node)->Values.Num() != 5
            || !(*Node)->TryGetStringField(TEXT("id"), Item.Id)
            || !(*Node)->TryGetStringField(TEXT("category"), Item.Category)
            || !(*Node)->TryGetStringField(TEXT("name"), Item.Name)
            || !DecodeIds(**Node, TEXT("links"), Item.Links))
            return false;
        if (Item.Category == PlaylistCategory)
        {
            const TSharedPtr<FJsonObject>* Playlist = nullptr;
            if (Version < 8 || !(*Node)->TryGetObjectField(TEXT("value"), Playlist)
                || !Boing::ScreensaverValues::Decode(**Playlist, Item.Playlist)) return false;
        }
        else if (!DecodeValue(**Node, TEXT("value"), Item.Value, Version)) return false;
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
        if (Version < 3)
        {
            if (Item.Category == TEXT("ball-set") || Item.Links.Contains(TEXT("ball-set"))) return false;
            if (Item.Category == TEXT("demonstration") && !Item.Links.IsEmpty())
                Item.Links.Add(TEXT("ball-set"), FactoryId(TEXT("ball-set")));
        }
        if (Version < 4)
        {
            for (const FString& Category : {FString(TEXT("room")), FString(TEXT("room-material")), FString(TEXT("lighting"))})
            {
                if (Item.Category == Category || Item.Links.Contains(Category)) return false;
                if (Item.Category == TEXT("demonstration") && !Item.Links.IsEmpty())
                    Item.Links.Add(Category, FactoryId(Category));
            }
        }
        if (Version < 7)
        {
            if (Item.Category == TEXT("display") || Item.Links.Contains(TEXT("display"))) return false;
            if (Item.Category == TEXT("demonstration") && !Item.Links.IsEmpty())
                Item.Links.Add(TEXT("display"), FactoryId(TEXT("display")));
        }
        Records.Add(MoveTemp(Item));
    }
    if (!Validate()) return false;
    if (!bBundle) return true;
    FBoingPresetRecord Root;
    if (!Doc->TryGetStringField(TEXT("selected"), Selected) || !Find(Selected, Root)
        || (Version < 8 && Root.Category == PlaylistCategory)) return false;
    const auto Closure = ClosureFor(Selected);
    for (const auto& Item : Records)
        if (!Closure.Contains(Item.Id)) return false;
    return true;
}

bool FBoingPresetLibrary::Commit(FBoingPresetLibrary&& Candidate)
{
    // An applied set owns its effective values. A removed or incompatible source
    // can leave those values editable as an independent working configuration.
    TArray<FBoingResolvedBall> CurrentRows;
    if (ValidWorkingRows(Candidate.Working) && !Candidate.ResolveBallSet(Candidate.Working.BallSet, CurrentRows, Candidate.Working.Room.Size))
        Candidate.Working.BallSet.Freeze(Candidate.Working.ResolvedBalls);
    // Removing an otherwise unused working reference keeps its last applied material value.
    FBoingPresetRecord Referenced;
    if (!Candidate.Working.Ball.AudioId.IsEmpty() && !Candidate.Find(Candidate.Working.Ball.AudioId, Referenced))
        Candidate.Working.Ball.AudioId.Reset();
    for (FString& Material : Candidate.Working.Room.Materials)
        if (!Material.IsEmpty() && !Candidate.Find(Material, Referenced)) Material.Reset();
    auto& Recommendation = Candidate.Working.Room.RecommendedBallSet;
    if (!Recommendation.IsEmpty() && !Candidate.Find(Recommendation, Referenced)) Recommendation.Reset();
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
    if (!PrepareWorking(Candidate.Working)) return Fail(TEXT("Invalid room, light, surface, or Ball Set configuration."));
    return Commit(MoveTemp(Candidate));
}

bool FBoingPresetLibrary::SaveScreensaver(const FBoingScreensaverPreferences& Value)
{
    if (!Value.IsValid() || !HasSelection(Value.PlaylistId, PlaylistCategory)
        || !HasSelection(Value.DemonstrationId, TEXT("demonstration")))
        return Fail(TEXT("Invalid screensaver preferences or missing source preset."));
    auto Candidate = *this;
    Candidate.Screensaver = Value;
    return Commit(MoveTemp(Candidate));
}

FString FBoingPresetLibrary::CreatePlaylist(const FString& Name, const FBoingPlaylist& Value)
{
    if (!ValidatePlaylist(Value))
    {
        Fail(TEXT("Enter at least one valid demonstration and valid playlist durations."));
        return {};
    }
    return Add({{}, PlaylistCategory, {}, {}, {}, Value}, Name);
}

bool FBoingPresetLibrary::UpdatePlaylist(const FString& Id, const FBoingPlaylist& Value)
{
    if (!ValidatePlaylist(Value))
        return Fail(TEXT("Enter at least one valid demonstration and valid playlist durations."));
    auto Candidate = *this;
    auto* Item = Candidate.Records.FindByPredicate([&](const auto& Record) { return Record.Id == Id; });
    if (!Item || Item->Category != PlaylistCategory)
        return Fail(TEXT("Choose an editable custom playlist. Factory playlists are protected."));
    Item->Playlist = Value;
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
    Item.Value.ResolvedBalls.Reset();
    ProjectSceneFields(Item);
    if (Item.Category != TEXT("ball-set") && (Item.Category != TEXT("demonstration") || !Item.Links.IsEmpty()))
        Item.Value.BallSet = {};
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
    if (Category == TEXT("demonstration") && Links.IsEmpty()) FreezeValue(Item.Value);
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
    ProjectSceneFields(*Item);
    Item->Value.BallSet = {};
    Item->Value.ResolvedBalls.Reset();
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
    FreezeValue(Item->Value);
    Item->Value.ResolvedBalls.Reset();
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
    if (Item->Category == PlaylistCategory) return Fail(TEXT("Use the playlist editor to save changes."));
    if (!Item->Links.IsEmpty()) return Fail(TEXT("Edit demonstration settings or select components explicitly."));
    if (Item->Category == TEXT("ball") && !WorkingMaterialIsNamed())
        return Fail(TEXT("Save the material under a name and load it before updating this ball."));
    Item->Value = Working;
    ProjectSceneFields(*Item);
    if (Item->Category == TEXT("demonstration")) FreezeValue(Item->Value);
    else if (Item->Category != TEXT("ball-set")) Item->Value.BallSet = {};
    Item->Value.ResolvedBalls.Reset();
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
    FreezeValue(Snapshot.Records.Last().Value);
    Snapshot.Records.Last().Value.ResolvedBalls.Reset();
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
        auto& Preferences = Candidate.Screensaver;
        const bool bMissingSource = !Candidate.HasSelection(Preferences.PlaylistId, PlaylistCategory)
            || !Candidate.HasSelection(Preferences.DemonstrationId, TEXT("demonstration"));
        if (bMissingSource)
        {
            Preferences.PlaylistId.Reset();
            Preferences.DemonstrationId.Reset();
            Preferences.bAutomatic = false;
        }
        if (!Commit(MoveTemp(Candidate))) return false;
        Message = bMissingSource
            ? TEXT("Restored presets and defaults. The prior screensaver source is missing, so automatic activation is off.")
            : TEXT("Restored custom presets and defaults. Working configuration retained.");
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
            if (Item.Category == PlaylistCategory)
                for (auto& Entry : Item.Playlist.Entries)
                    if (const FString* Id = Remap.Find(Entry.DemonstrationId)) Entry.DemonstrationId = *Id;
            if (Item.Category == TEXT("ball"))
            {
                if (const FString* Id = Remap.Find(Item.Value.Ball.MaterialId)) Item.Value.Ball.MaterialId = *Id;
                if (const FString* Id = Remap.Find(Item.Value.Ball.AudioId)) Item.Value.Ball.AudioId = *Id;
            }
            if (Item.Category == TEXT("room"))
            {
                for (auto& Reference : Item.Value.Room.Materials)
                    if (const FString* Id = Remap.Find(Reference)) Reference = *Id;
                if (const FString* Id = Remap.Find(Item.Value.Room.RecommendedBallSet)) Item.Value.Room.RecommendedBallSet = *Id;
            }
            if (Item.Category == TEXT("ball-set"))
                for (auto& Instance : Item.Value.BallSet.Instances)
                {
                    if (const FString* Id = Remap.Find(Instance.BallId)) Instance.BallId = *Id;
                    if (const FString* Id = Remap.Find(Instance.MaterialId)) Instance.MaterialId = *Id;
                    if (const FString* Id = Remap.Find(Instance.AudioId)) Instance.AudioId = *Id;
                    if (Instance.EmbeddedBall.IsSet())
                        if (const FString* Id = Remap.Find(Instance.EmbeddedBall->AudioId)) Instance.EmbeddedBall->AudioId = *Id;
                }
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
