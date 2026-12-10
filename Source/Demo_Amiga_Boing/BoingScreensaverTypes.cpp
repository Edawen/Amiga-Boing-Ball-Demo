// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validate and serialize the portable values shared by the playlist editor and runtime.
#include "BoingScreensaverTypes.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
/** Bounds expressed in wall-clock seconds apply to both scheduling and inactivity. */
bool ValidDuration(double Seconds)
{
    return FMath::IsFinite(Seconds) && Seconds >= FBoingPlaylist::MinSeconds
        && Seconds <= FBoingPlaylist::MaxSeconds;
}

/** Stable entry IDs are canonical lowercase 32-character GUIDs. */
bool ValidEntryId(const FString& Id)
{
    FGuid Parsed;
    return Id.Equals(Id.ToLower(), ESearchCase::CaseSensitive)
        && FGuid::ParseExact(Id, EGuidFormats::Digits, Parsed) && Parsed.IsValid();
}

/** Inspect JSON types before extraction to avoid any coercion by Unreal's getters. */
const FJsonValue* Field(const FJsonObject& Object, const TCHAR* Key, EJson Type)
{
    const auto* Value = Object.Values.Find(Key);
    return Value && Value->IsValid() && (*Value)->Type == Type ? Value->Get() : nullptr;
}

/** Read a required number from a strict JSON field. */
bool ReadNumber(const FJsonObject& Object, const TCHAR* Key, double& Out)
{
    const FJsonValue* Value = Field(Object, Key, EJson::Number);
    return Value && Value->TryGetNumber(Out);
}

/** Read a required string from a strict JSON field. */
bool ReadString(const FJsonObject& Object, const TCHAR* Key, FString& Out)
{
    const FJsonValue* Value = Field(Object, Key, EJson::String);
    return Value && Value->TryGetString(Out);
}

/** Read a required boolean from a strict JSON field. */
bool ReadBool(const FJsonObject& Object, const TCHAR* Key, bool& Out)
{
    const FJsonValue* Value = Field(Object, Key, EJson::Boolean);
    return Value && Value->TryGetBool(Out);
}
}

bool FBoingScreensaverPreferences::IsValid() const
{
    return ValidDuration(IdleSeconds) && FMath::IsFinite(ReducedVolume)
        && ReducedVolume >= 0 && ReducedVolume <= 1
        && static_cast<uint8>(Audio) <= static_cast<uint8>(EBoingScreensaverAudio::Original)
        && Display.IsValid() && (DemonstrationId.IsEmpty() || PlaylistId.IsEmpty());
}

bool FBoingPlaylist::IsValid() const
{
    if (!ValidDuration(IntervalSeconds) || Entries.IsEmpty() || Entries.Num() > MaxEntries) return false;
    TSet<FString> Ids;
    for (const auto& Entry : Entries)
    {
        if (!ValidEntryId(Entry.Id) || Ids.Contains(Entry.Id) || Entry.DemonstrationId.IsEmpty()
            || (Entry.DurationSeconds.IsSet() && !ValidDuration(Entry.DurationSeconds.GetValue())))
            return false;
        Ids.Add(Entry.Id);
    }
    return true;
}

namespace Boing::ScreensaverValues
{
TSharedRef<FJsonObject> Encode(const FBoingScreensaverPreferences& Value)
{
    auto Object = MakeShared<FJsonObject>();
    Object->SetBoolField(TEXT("automatic"), Value.bAutomatic);
    Object->SetBoolField(TEXT("hide_diagnostics"), Value.bHideDiagnostics);
    Object->SetBoolField(TEXT("dismiss_keyboard"), Value.bDismissKeyboard);
    Object->SetBoolField(TEXT("dismiss_mouse_movement"), Value.bDismissMouseMovement);
    Object->SetBoolField(TEXT("dismiss_mouse_buttons"), Value.bDismissMouseButtons);
    Object->SetNumberField(TEXT("idle_seconds"), Value.IdleSeconds);
    Object->SetNumberField(TEXT("reduced_volume"), Value.ReducedVolume);
    Object->SetNumberField(TEXT("audio"), static_cast<uint8>(Value.Audio));
    Object->SetStringField(TEXT("demonstration"), Value.DemonstrationId);
    Object->SetStringField(TEXT("playlist"), Value.PlaylistId);
    Object->SetObjectField(TEXT("display"), Boing::Display::Encode(Value.Display));
    return Object;
}

TSharedRef<FJsonObject> Encode(const FBoingPlaylist& Value)
{
    auto Object = MakeShared<FJsonObject>();
    Object->SetNumberField(TEXT("interval_seconds"), Value.IntervalSeconds);
    Object->SetBoolField(TEXT("repeat"), Value.bRepeat);
    Object->SetBoolField(TEXT("shuffle"), Value.bShuffle);
    TArray<TSharedPtr<FJsonValue>> Entries;
    Entries.Reserve(Value.Entries.Num());
    for (const auto& Entry : Value.Entries)
    {
        auto Node = MakeShared<FJsonObject>();
        Node->SetStringField(TEXT("id"), Entry.Id);
        Node->SetStringField(TEXT("demonstration"), Entry.DemonstrationId);
        if (Entry.DurationSeconds.IsSet()) Node->SetNumberField(TEXT("duration_seconds"), Entry.DurationSeconds.GetValue());
        Entries.Add(MakeShared<FJsonValueObject>(Node));
    }
    Object->SetArrayField(TEXT("entries"), Entries);
    return Object;
}

bool Decode(const FJsonObject& Object, FBoingScreensaverPreferences& Out)
{
    FBoingScreensaverPreferences Candidate;
    const TSharedPtr<FJsonObject>* Display = nullptr;
    double Audio = 0;
    if (Object.Values.Num() != 11
        || !ReadBool(Object, TEXT("automatic"), Candidate.bAutomatic)
        || !ReadBool(Object, TEXT("hide_diagnostics"), Candidate.bHideDiagnostics)
        || !ReadBool(Object, TEXT("dismiss_keyboard"), Candidate.bDismissKeyboard)
        || !ReadBool(Object, TEXT("dismiss_mouse_movement"), Candidate.bDismissMouseMovement)
        || !ReadBool(Object, TEXT("dismiss_mouse_buttons"), Candidate.bDismissMouseButtons)
        || !ReadNumber(Object, TEXT("idle_seconds"), Candidate.IdleSeconds)
        || !ReadNumber(Object, TEXT("reduced_volume"), Candidate.ReducedVolume)
        || !ReadNumber(Object, TEXT("audio"), Audio) || (Audio != 0 && Audio != 1 && Audio != 2)
        || !ReadString(Object, TEXT("demonstration"), Candidate.DemonstrationId)
        || !ReadString(Object, TEXT("playlist"), Candidate.PlaylistId)
        || !Object.TryGetObjectField(TEXT("display"), Display) || !Boing::Display::Decode(**Display, Candidate.Display))
        return false;
    Candidate.Audio = static_cast<EBoingScreensaverAudio>(static_cast<uint8>(Audio));
    if (!Candidate.IsValid()) return false;
    Out = MoveTemp(Candidate);
    return true;
}

bool Decode(const FJsonObject& Object, FBoingPlaylist& Out)
{
    FBoingPlaylist Candidate;
    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    if (Object.Values.Num() != 4
        || !Object.TryGetArrayField(TEXT("entries"), Entries) || Entries->Num() > FBoingPlaylist::MaxEntries
        || !ReadNumber(Object, TEXT("interval_seconds"), Candidate.IntervalSeconds)
        || !ReadBool(Object, TEXT("repeat"), Candidate.bRepeat)
        || !ReadBool(Object, TEXT("shuffle"), Candidate.bShuffle)) return false;
    for (const auto& Item : *Entries)
    {
        const TSharedPtr<FJsonObject>* Node = nullptr;
        FBoingPlaylistEntry Entry;
        if (!Item->TryGetObject(Node) || !ReadString(**Node, TEXT("id"), Entry.Id)
            || !ReadString(**Node, TEXT("demonstration"), Entry.DemonstrationId)) return false;
        const bool bHasDuration = (*Node)->HasField(TEXT("duration_seconds"));
        if ((*Node)->Values.Num() != (bHasDuration ? 3 : 2)) return false;
        if (bHasDuration)
        {
            double Duration = 0;
            if (!ReadNumber(**Node, TEXT("duration_seconds"), Duration)) return false;
            Entry.DurationSeconds = Duration;
        }
        Candidate.Entries.Add(MoveTemp(Entry));
    }
    if (!Candidate.IsValid()) return false;
    Out = MoveTemp(Candidate);
    return true;
}
}
