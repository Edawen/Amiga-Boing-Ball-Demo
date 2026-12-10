// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validated serialization of independently reusable educational presentation settings.
#include "BoingVisualization.h"

#include "Dom/JsonObject.h"

namespace
{
struct FSwitchField { const TCHAR* Name; bool FBoingVisualizationProfile::* Member; };
constexpr FSwitchField SwitchFields[] = {
    {TEXT("history"), &FBoingVisualizationProfile::bHistory}, {TEXT("prediction"), &FBoingVisualizationProfile::bPrediction},
    {TEXT("velocity"), &FBoingVisualizationProfile::bVelocity}, {TEXT("spin"), &FBoingVisualizationProfile::bSpin},
    {TEXT("gravity"), &FBoingVisualizationProfile::bGravity}, {TEXT("normals"), &FBoingVisualizationProfile::bNormals},
    {TEXT("impulse"), &FBoingVisualizationProfile::bImpulse}, {TEXT("contacts"), &FBoingVisualizationProfile::bContacts},
    {TEXT("energy"), &FBoingVisualizationProfile::bEnergy}, {TEXT("counters"), &FBoingVisualizationProfile::bCounters}
};

struct FNumberField { const TCHAR* Name; double FBoingVisualizationProfile::* Member; double Min; double Max; };
constexpr FNumberField NumberFields[] = {
    {TEXT("history_seconds"), &FBoingVisualizationProfile::HistorySeconds, 0.25, 10.0},
    {TEXT("sample_hz"), &FBoingVisualizationProfile::SampleHertz, 4.0, 30.0},
    {TEXT("prediction_seconds"), &FBoingVisualizationProfile::PredictionSeconds, 0.1, 2.0},
    {TEXT("vector_scale"), &FBoingVisualizationProfile::VectorScale, 0.1, 5.0},
    {TEXT("line_width"), &FBoingVisualizationProfile::LineWidth, 1.0, 8.0},
    {TEXT("marker_seconds"), &FBoingVisualizationProfile::MarkerSeconds, 0.1, 3.0}
};

struct FColorField { const TCHAR* Name; FColor FBoingVisualizationProfile::* Member; };
constexpr FColorField ColorFields[] = {
    {TEXT("history_color"), &FBoingVisualizationProfile::HistoryColor},
    {TEXT("prediction_color"), &FBoingVisualizationProfile::PredictionColor},
    {TEXT("velocity_color"), &FBoingVisualizationProfile::VelocityColor},
    {TEXT("spin_color"), &FBoingVisualizationProfile::SpinColor},
    {TEXT("gravity_color"), &FBoingVisualizationProfile::GravityColor},
    {TEXT("normal_color"), &FBoingVisualizationProfile::NormalColor},
    {TEXT("impulse_color"), &FBoingVisualizationProfile::ImpulseColor},
    {TEXT("contact_color"), &FBoingVisualizationProfile::ContactColor}
};

/** Decimal text retains all stable-ID bits that a JSON double would round. */
bool HasValidSelection(const FString& Text)
{
    if (Text.IsEmpty() || Text.Equals(TEXT("original-single"), ESearchCase::CaseSensitive)) return true;
    uint64 Number = 0;
    return Text.Len() <= 20 && LexTryParseString(Number, *Text) && Number != 0
        && Text.Equals(LexToString(Number), ESearchCase::CaseSensitive);
}
}

bool FBoingVisualizationProfile::IsValid() const
{
    if (!HasValidSelection(BallId)) return false;
    for (const auto& Field : NumberFields)
    {
        const double Number = this->*Field.Member;
        if (!FMath::IsFinite(Number) || Number < Field.Min || Number > Field.Max) return false;
    }
    for (const auto& Field : ColorFields)
        if ((this->*Field.Member).A != 255) return false;
    return true;
}

bool FBoingVisualizationProfile::IsEnabled() const
{
    for (const auto& Field : SwitchFields)
        if (this->*Field.Member) return true;
    return false;
}

FBoingVisualizationProfile Boing::Visualization::Factory(const FString& Id)
{
    FBoingVisualizationProfile Value;
    FString Mode = Id;
    Mode.RemoveFromStart(TEXT("factory:visualization-"), ESearchCase::CaseSensitive);
    if (Mode == TEXT("motion"))
        Value.bVelocity = Value.bSpin = Value.bGravity = true;
    else if (Mode == TEXT("trajectories"))
        Value.bHistory = Value.bPrediction = true;
    else if (Mode == TEXT("collision-analysis"))
        Value.bNormals = Value.bImpulse = Value.bContacts = Value.bCounters = true;
    else if (Mode == TEXT("energy-momentum"))
        Value.bEnergy = Value.bCounters = true;
    else if (Mode == TEXT("physics-laboratory"))
    {
        Value.bHistory = Value.bPrediction = Value.bVelocity = Value.bSpin = Value.bGravity = true;
        Value.bNormals = Value.bImpulse = Value.bContacts = Value.bEnergy = Value.bCounters = true;
        Value.HistorySeconds = 2.5;
        Value.PredictionSeconds = 0.75;
    }
    return Value;
}

TSharedRef<FJsonObject> Boing::Visualization::Write(const FBoingVisualizationProfile& Value)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetStringField(TEXT("ball_id"), Value.BallId);
    for (const auto& Field : SwitchFields) Node->SetBoolField(Field.Name, Value.*Field.Member);
    for (const auto& Field : NumberFields) Node->SetNumberField(Field.Name, Value.*Field.Member);
    for (const auto& Field : ColorFields) Node->SetStringField(Field.Name, (Value.*Field.Member).ToHex().Left(6));
    return Node;
}

bool Boing::Visualization::Read(const FJsonObject& Node, FBoingVisualizationProfile& Out)
{
    FBoingVisualizationProfile Value;
    if (!Node.TryGetStringField(TEXT("ball_id"), Value.BallId)) return false;
    for (const auto& Field : SwitchFields)
        if (!Node.TryGetBoolField(Field.Name, Value.*Field.Member)) return false;
    for (const auto& Field : NumberFields)
        if (!Node.TryGetNumberField(Field.Name, Value.*Field.Member)) return false;
    for (const auto& Field : ColorFields)
    {
        FString Hex;
        if (!Node.TryGetStringField(Field.Name, Hex) || Hex.Len() != 6) return false;
        for (const TCHAR Digit : Hex)
            if (!FChar::IsHexDigit(Digit)) return false;
        Value.*Field.Member = FColor::FromHex(Hex);
    }
    if (!Value.IsValid()) return false;
    Out = MoveTemp(Value);
    return true;
}
