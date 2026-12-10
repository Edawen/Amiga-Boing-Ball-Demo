// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Keep portable sound identifiers and validated profile defaults independent of Unreal asset paths.
#include "BoingAudioProfile.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include <cmath>

namespace Boing::AudioProfiles
{
namespace
{
constexpr const TCHAR* BankTokens[] = {
    TEXT("original"), TEXT("retro"), TEXT("soft"), TEXT("metallic"), TEXT("bells"), TEXT("silent")
};
constexpr const TCHAR* ImpactLabels[] = {
    TEXT("Floor"), TEXT("Wall"), TEXT("Ceiling"), TEXT("Ball pair"), TEXT("Front boundary")
};
static_assert(UE_ARRAY_COUNT(BankTokens) == static_cast<int32>(AudioBank::Count));
static_assert(UE_ARRAY_COUNT(ImpactLabels) == static_cast<int32>(AudioImpact::Count));

/** Find one exact token so casing changes cannot silently substitute a sound. */
bool ReadBank(const FString& Token, AudioBank& Out)
{
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(BankTokens); ++Index)
    {
        if (Token.Equals(BankTokens[Index], ESearchCase::CaseSensitive))
        {
            Out = static_cast<AudioBank>(Index);
            return true;
        }
    }
    return false;
}

/** Read a JSON number without Unreal's string or Boolean coercion. */
bool ReadNumber(const FJsonObject& Value, const TCHAR* Key, double& Out)
{
    const auto Field = Value.TryGetField(Key);
    return Field && Field->Type == EJson::Number && Value.TryGetNumberField(Key, Out);
}
}

AudioProfile Factory(AudioBank Bank)
{
    AudioProfile Value;
    if (Bank >= AudioBank::Original && Bank < AudioBank::Count) Value.Sounds.fill(Bank);
    switch (Bank)
    {
        case AudioBank::Retro: Value.PitchVariation = 0.045; Value.Threshold = 35; break;
        case AudioBank::Soft: Value.Pitch = 0.9; Value.Threshold = 35; Value.FullSpeed = 1600; break;
        case AudioBank::Metallic: Value.PitchVariation = 0.07; Value.Threshold = 45; break;
        case AudioBank::Bells: Value.PitchVariation = 0.11; Value.Threshold = 45; Value.FullSpeed = 1600; break;
        default: break;
    }
    return Value;
}

const TCHAR* BankName(AudioBank Bank)
{
    return Bank >= AudioBank::Original && Bank < AudioBank::Count
        ? BankTokens[static_cast<int32>(Bank)] : TEXT("");
}

const TCHAR* ImpactName(AudioImpact Type)
{
    return Type >= AudioImpact::Floor && Type < AudioImpact::Count
        ? ImpactLabels[static_cast<int32>(Type)] : TEXT("");
}

TSharedRef<FJsonObject> Encode(const AudioProfile& Profile)
{
    auto Node = MakeShared<FJsonObject>();
    TArray<TSharedPtr<FJsonValue>> Sounds;
    for (const auto Bank : Profile.Sounds) Sounds.Add(MakeShared<FJsonValueString>(BankName(Bank)));
    Node->SetArrayField(TEXT("sounds"), MoveTemp(Sounds));
    Node->SetNumberField(TEXT("pitch"), Profile.Pitch);
    Node->SetNumberField(TEXT("pitch_variation"), Profile.PitchVariation);
    Node->SetNumberField(TEXT("inner_radius"), Profile.InnerRadius);
    Node->SetNumberField(TEXT("falloff"), Profile.Falloff);
    Node->SetNumberField(TEXT("threshold"), Profile.Threshold);
    Node->SetNumberField(TEXT("full_speed"), Profile.FullSpeed);
    Node->SetNumberField(TEXT("voices"), Profile.Voices);
    return Node;
}

bool Decode(const FJsonObject& Value, AudioProfile& Out)
{
    AudioProfile Candidate;
    const TArray<TSharedPtr<FJsonValue>>* Sounds = nullptr;
    double Voices = 0;
    if (Value.Values.Num() != 8 || !Value.TryGetArrayField(TEXT("sounds"), Sounds)
        || Sounds->Num() != static_cast<int32>(Candidate.Sounds.size())
        || !ReadNumber(Value, TEXT("pitch"), Candidate.Pitch)
        || !ReadNumber(Value, TEXT("pitch_variation"), Candidate.PitchVariation)
        || !ReadNumber(Value, TEXT("inner_radius"), Candidate.InnerRadius)
        || !ReadNumber(Value, TEXT("falloff"), Candidate.Falloff)
        || !ReadNumber(Value, TEXT("threshold"), Candidate.Threshold)
        || !ReadNumber(Value, TEXT("full_speed"), Candidate.FullSpeed)
        || !ReadNumber(Value, TEXT("voices"), Voices) || !(Voices >= 1 && Voices <= AudioProfile::MaxVoices)
        || Voices != std::trunc(Voices)) return false;
    Candidate.Voices = static_cast<int>(Voices);
    for (int32 Index = 0; Index < Sounds->Num(); ++Index)
    {
        const auto& Item = (*Sounds)[Index];
        FString Token;
        if (!Item || Item->Type != EJson::String || !Item->TryGetString(Token)
            || !ReadBank(Token, Candidate.Sounds[Index])) return false;
    }
    if (!Candidate.IsValid()) return false;
    Out = Candidate;
    return true;
}
}
