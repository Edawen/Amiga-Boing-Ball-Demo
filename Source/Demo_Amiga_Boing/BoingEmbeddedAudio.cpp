// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Portable JSON representation of a resolved ball audio override.
#include "BoingBallDefinition.h"
#include "BoingAudioProfile.h"
#include "Dom/JsonObject.h"

TSharedRef<FJsonObject> Boing::EmbeddedAudio::Encode(const FBoingEmbeddedAudio& Audio)
{
    auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("master"), Audio.Options.Master);
    Node->SetNumberField(TEXT("bounce"), Audio.Options.Bounce);
    Node->SetBoolField(TEXT("enabled"), Audio.Options.Enabled);
    Node->SetBoolField(TEXT("muted"), Audio.Options.Muted);
    Node->SetBoolField(TEXT("spatial"), Audio.Options.Spatial);
    Node->SetBoolField(TEXT("front"), Audio.Options.Front);
    Node->SetObjectField(TEXT("profile"), AudioProfiles::Encode(Audio.Profile));
    return Node;
}

bool Boing::EmbeddedAudio::Decode(const FJsonObject& Node, FBoingEmbeddedAudio& Audio)
{
    FBoingEmbeddedAudio Candidate;
    const TSharedPtr<FJsonObject>* Profile = nullptr;
    if (Node.Values.Num() != 7 || !Node.HasTypedField<EJson::Number>(TEXT("master"))
        || !Node.HasTypedField<EJson::Number>(TEXT("bounce"))
        || !Node.TryGetNumberField(TEXT("master"), Candidate.Options.Master)
        || !Node.TryGetNumberField(TEXT("bounce"), Candidate.Options.Bounce)
        || !Node.HasTypedField<EJson::Boolean>(TEXT("enabled"))
        || !Node.HasTypedField<EJson::Boolean>(TEXT("muted"))
        || !Node.HasTypedField<EJson::Boolean>(TEXT("spatial"))
        || !Node.HasTypedField<EJson::Boolean>(TEXT("front"))
        || !Node.TryGetBoolField(TEXT("enabled"), Candidate.Options.Enabled)
        || !Node.TryGetBoolField(TEXT("muted"), Candidate.Options.Muted)
        || !Node.TryGetBoolField(TEXT("spatial"), Candidate.Options.Spatial)
        || !Node.TryGetBoolField(TEXT("front"), Candidate.Options.Front)
        || !Node.TryGetObjectField(TEXT("profile"), Profile)
        || !AudioProfiles::Decode(**Profile, Candidate.Profile) || !Candidate.IsValid()) return false;
    Audio = Candidate;
    return true;
}
