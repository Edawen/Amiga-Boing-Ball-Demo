// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Read previous preferences and write the current shortcut format.
#include "BoingDemoSettings.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
/** Write a three-component vector in Cartesian order. */
TArray<TSharedPtr<FJsonValue>> EncodeVector(const Boing::Vector& V)
{
    return {MakeShared<FJsonValueNumber>(V.X), MakeShared<FJsonValueNumber>(V.Y),
        MakeShared<FJsonValueNumber>(V.Z)};
}

/** Read exactly three JSON numbers. */
bool DecodeVector(const FJsonObject& Object, const TCHAR* Name, Boing::Vector& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Object.TryGetArrayField(Name, Values) && Values->Num() == 3
        && (*Values)[0]->TryGetNumber(Out.X) && (*Values)[1]->TryGetNumber(Out.Y)
        && (*Values)[2]->TryGetNumber(Out.Z);
}

/** Only replace inherited audio defaults with a fully valid audio object. */
Boing::AudioOptions DecodeAudio(const FJsonObject& Object)
{
    const TSharedPtr<FJsonObject>* Audio = nullptr;
    Boing::AudioOptions Value;
    if (Object.TryGetObjectField(TEXT("audio"), Audio) && Audio->IsValid()
        && (*Audio)->TryGetNumberField(TEXT("master"), Value.Master)
        && (*Audio)->TryGetNumberField(TEXT("bounce"), Value.Bounce)
        && (*Audio)->TryGetBoolField(TEXT("enabled"), Value.Enabled)
        && (*Audio)->TryGetBoolField(TEXT("muted"), Value.Muted)
        && (*Audio)->TryGetBoolField(TEXT("spatial"), Value.Spatial)
        && (*Audio)->TryGetBoolField(TEXT("front"), Value.Front)
        && Value.IsValid())
    {
        return Value;
    }
    return {};
}
}

bool FBoingDemoSettings::IsValid() const
{
    if (!Physics.IsValid() || !Audio.IsValid() || !Boing::Playback::IsSpeed(Speed) || Quality > EBoingQuality::Ultra
        || !(Scale >= 0.75 && Scale <= 1.50) || !(Opacity >= 0.65 && Opacity <= 1)
        || Keys.Num() != static_cast<int32>(EBoingAction::Count))
    {
        return false;
    }
    TSet<FKey> Unique;
    for (const FKey& Key : Keys)
    {
        if (!Key.IsValid() || Key.IsGamepadKey() || Key.IsMouseButton() || Key.IsAxis1D()
            || Key.IsAxis2D() || Key.IsAxis3D() || Key.IsModifierKey() || Unique.Contains(Key))
        {
            return false;
        }
        Unique.Add(Key);
    }
    return true;
}

FString FBoingDemoSettings::Encode() const
{
    check(IsValid());
    TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("version"), 3);
    TSharedRef<FJsonObject> AudioFields = MakeShared<FJsonObject>();
    AudioFields->SetNumberField(TEXT("master"), Audio.Master);
    AudioFields->SetNumberField(TEXT("bounce"), Audio.Bounce);
    AudioFields->SetBoolField(TEXT("enabled"), Audio.Enabled);
    AudioFields->SetBoolField(TEXT("muted"), Audio.Muted);
    AudioFields->SetBoolField(TEXT("spatial"), Audio.Spatial);
    AudioFields->SetBoolField(TEXT("front"), Audio.Front);
    Object->SetObjectField(TEXT("audio"), AudioFields);
    Object->SetNumberField(TEXT("gravity"), Physics.Gravity);
    Object->SetNumberField(TEXT("restitution"), Physics.Restitution);
    Object->SetArrayField(TEXT("initial_velocity"), EncodeVector(Physics.InitialVelocity));
    Object->SetArrayField(TEXT("angular_velocity"), EncodeVector(Physics.AngularVelocity));
    Object->SetBoolField(TEXT("rotation"), Physics.Rotation);
    Object->SetNumberField(TEXT("playback_speed"), Speed);
    Object->SetNumberField(TEXT("quality"), static_cast<uint8>(Quality));
    Object->SetBoolField(TEXT("shadows"), bShadows);
    Object->SetBoolField(TEXT("reflection"), bReflection);
    Object->SetBoolField(TEXT("diagnostics"), bDiagnostics);
    Object->SetNumberField(TEXT("ui_scale"), Scale);
    Object->SetNumberField(TEXT("ui_opacity"), Opacity);
    TArray<TSharedPtr<FJsonValue>> Bindings;
    for (const FKey& Key : Keys)
    {
        Bindings.Add(MakeShared<FJsonValueString>(Key.GetFName().ToString()));
    }
    Object->SetArrayField(TEXT("keys"), Bindings);
    FString Result;
    FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Result));
    return Result;
}

bool FBoingDemoSettings::Decode(const FString& Text, FBoingDemoSettings& Out)
{
    TSharedPtr<FJsonObject> Object;
    FBoingDemoSettings Value;
    double Format = 0, QualityNumber = -1;
    const TArray<TSharedPtr<FJsonValue>>* Bindings = nullptr;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Object) || !Object.IsValid()
        || !Object->TryGetNumberField(TEXT("version"), Format) || (Format != 1 && Format != 2 && Format != 3)
        || !Object->TryGetNumberField(TEXT("gravity"), Value.Physics.Gravity)
        || !Object->TryGetNumberField(TEXT("restitution"), Value.Physics.Restitution)
        || !DecodeVector(*Object, TEXT("initial_velocity"), Value.Physics.InitialVelocity)
        || !DecodeVector(*Object, TEXT("angular_velocity"), Value.Physics.AngularVelocity)
        || !Object->TryGetBoolField(TEXT("rotation"), Value.Physics.Rotation)
        || !Object->TryGetNumberField(TEXT("playback_speed"), Value.Speed)
        || !Object->TryGetNumberField(TEXT("quality"), QualityNumber)
        || (QualityNumber != 0 && QualityNumber != 1 && QualityNumber != 2 && QualityNumber != 3)
        || !Object->TryGetBoolField(TEXT("shadows"), Value.bShadows)
        || !Object->TryGetBoolField(TEXT("reflection"), Value.bReflection)
        || !Object->TryGetBoolField(TEXT("diagnostics"), Value.bDiagnostics)
        || !Object->TryGetNumberField(TEXT("ui_scale"), Value.Scale)
        || !Object->TryGetNumberField(TEXT("ui_opacity"), Value.Opacity)
        || !Object->TryGetArrayField(TEXT("keys"), Bindings)
        || Bindings->Num() != (Format == 1 ? 5 : Format == 2 ? 6 : static_cast<int32>(EBoingAction::Count)))
    {
        return false;
    }
    Value.Quality = static_cast<EBoingQuality>(static_cast<uint8>(QualityNumber));
    Value.Keys.Reset();
    for (const auto& Binding : *Bindings)
    {
        FString Name;
        if (!Binding->TryGetString(Name) || Name.Len() > 64)
        {
            return false;
        }
        Value.Keys.Add(FKey(FName(*Name)));
    }
    if (Format == 1)
    {
        // Five old bindings cannot occupy all six migration choices.
        for (const FKey& Key : {EKeys::F4, EKeys::F6, EKeys::F7, EKeys::F8, EKeys::F9, EKeys::F10})
        {
            if (!Value.Keys.Contains(Key))
            {
                Value.Keys.Add(Key);
                break;
            }
        }
    }
    else
    {
        Value.Audio = DecodeAudio(*Object);
    }
    if (Format < 3)
    {
        // Preserve any historical custom action already using F12.
        for (const FKey& Key : {EKeys::F12, EKeys::F11, EKeys::F10, EKeys::F9, EKeys::F8,
            EKeys::F7, EKeys::F6, EKeys::F5})
        {
            if (!Value.Keys.Contains(Key))
            {
                Value.Keys.Add(Key);
                break;
            }
        }
    }
    if (!Value.IsValid())
    {
        return false;
    }
    Out = MoveTemp(Value);
    return true;
}

FBoingDemoSettings FBoingDemoSettings::Load(const FString& Path)
{
    FString Text;
    FBoingDemoSettings Value;
    if (IFileManager::Get().FileSize(*Path) <= 65536 && FFileHelper::LoadFileToString(Text, *Path))
    {
        Decode(Text, Value);
    }
    return Value;
}

bool FBoingDemoSettings::Save(const FString& Path) const
{
    if (!IsValid() || !IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true))
    {
        return false;
    }
    const FString Pending = Path + TEXT(".tmp");
    return FFileHelper::SaveStringToFile(Encode(), *Pending, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && IFileManager::Get().Move(*Path, *Pending, true, false);
}

FString FBoingDemoSettings::UserPath()
{
    // Cooked builds use the user's local app data even when the install is read-only.
    if (FPlatformProperties::RequiresCookedData())
    {
        return FPaths::Combine(FPlatformProcess::UserSettingsDir(),
            TEXT("Demo_Amiga_Boing/Saved/Config/BoingDemo.json"));
    }
    return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Config/BoingDemo.json"));
}

EBoingAction FBoingDemoSettings::FindAction(const FKey& Key, bool bEditing, bool bModified, bool bRepeat) const
{
    if (bModified || bRepeat) return EBoingAction::Count;

    const int32 Index = Keys.IndexOfByKey(Key);
    if (Index == INDEX_NONE) return EBoingAction::Count;
    const auto Action = static_cast<EBoingAction>(Index);
    // Escape may dismiss the panel while a field has focus. Remapped typing keys stay with the field.
    return !bEditing || (Key == EKeys::Escape && Action == EBoingAction::Close) ? Action : EBoingAction::Count;
}
