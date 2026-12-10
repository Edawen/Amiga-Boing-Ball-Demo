// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Symmetric JSON representation for centimeter-scale physics and linear RGB.
#include "BoingBallJson.h"
#include "BoingSceneDefinition.h"
#include "Dom/JsonObject.h"

namespace
{
/** Write three components without color-space conversion or coordinate reordering. */
TArray<TSharedPtr<FJsonValue>> Triple(double X, double Y, double Z)
{
    return {MakeShared<FJsonValueNumber>(X), MakeShared<FJsonValueNumber>(Y), MakeShared<FJsonValueNumber>(Z)};
}

/** Read exactly three finite numbers. JSON strings are never numeric inputs. */
bool Triple(const TArray<TSharedPtr<FJsonValue>>& Values, FVector& Out)
{
    if (Values.Num() != 3) return false;
    for (int32 I = 0; I != 3; ++I)
    {
        if (Values[I]->Type != EJson::Number || !Values[I]->TryGetNumber(Out[I]) || !FMath::IsFinite(Out[I]))
            return false;
    }
    return true;
}

/** Read a named coordinate array. */
bool ReadCoordinates(const FJsonObject& Node, const TCHAR* Key, FVector& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Values;
    return Node.TryGetArrayField(Key, Values) && Triple(*Values, Out);
}

/** Read a strict numeric field without implicit string conversion. */
bool Number(const FJsonObject& Node, const TCHAR* Key, double& Out)
{
    const auto Field = Node.TryGetField(Key);
    return Field && Field->Type == EJson::Number && Field->TryGetNumber(Out) && FMath::IsFinite(Out);
}

/** Bounds-check before converting to an integer. */
bool Integer(const FJsonObject& Node, const TCHAR* Key, int32& Out, int32 Maximum)
{
    double Value;
    if (!Number(Node, Key, Value) || Value < 0 || Value > Maximum || Value != FMath::FloorToDouble(Value)) return false;
    Out = static_cast<int32>(Value);
    return true;
}

/** Read one representable surface scalar. */
bool Scalar(const FJsonObject& Node, const TCHAR* Key, float& Out)
{
    double Value;
    if (!Number(Node, Key, Value) || Value < 0 || Value > 45) return false;
    Out = static_cast<float>(Value);
    return true;
}

/** Validate color bounds before narrowing to float. */
bool Color(const FVector& Value, FLinearColor& Out)
{
    if (Value.GetMin() < 0 || Value.GetMax() > 1) return false;
    Out = FLinearColor(Value.X, Value.Y, Value.Z);
    return true;
}
}

TSharedRef<FJsonObject> Boing::BallJson::Encode(const FBoingBallDefinition& Data)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("diameter_cm"), Data.Diameter);
    Node->SetNumberField(TEXT("mass_kg"), Data.MassKg);
    Node->SetNumberField(TEXT("density_kg_m3"), Data.Density);
    Node->SetBoolField(TEXT("use_density"), Data.bUseDensity);
    Node->SetStringField(TEXT("material"), Data.MaterialId);
    if (!Data.AudioId.IsEmpty()) Node->SetStringField(TEXT("audio_id"), Data.AudioId);
    if (Data.AudioOverride.IsSet()) Node->SetObjectField(TEXT("audio"), Boing::EmbeddedAudio::Encode(*Data.AudioOverride));
    Node->SetArrayField(TEXT("position_cm"), Triple(Data.Position.X, Data.Position.Y, Data.Position.Z));
    Node->SetArrayField(TEXT("velocity_cm_s"), Triple(Data.Velocity.X, Data.Velocity.Y, Data.Velocity.Z));
    Node->SetArrayField(TEXT("orientation_deg"), Triple(Data.Angles.X, Data.Angles.Y, Data.Angles.Z));
    Node->SetArrayField(TEXT("angular_rad_s"), Triple(Data.Angular.X, Data.Angular.Y, Data.Angular.Z));
    return Node;
}

TSharedRef<FJsonObject> Boing::BallJson::Encode(const FBoingBallMaterial& Data)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("pattern"), static_cast<int32>(Data.Pattern));
    Node->SetNumberField(TEXT("longitude"), Data.Longitude);
    Node->SetNumberField(TEXT("latitude"), Data.Latitude);
    Node->SetNumberField(TEXT("metallic"), Data.Metallic);
    Node->SetNumberField(TEXT("roughness"), Data.Roughness);
    Node->SetNumberField(TEXT("specular"), Data.Specular);
    Node->SetNumberField(TEXT("emissive"), Data.Emissive);
    Node->SetNumberField(TEXT("coat"), Data.Coat);
    Node->SetNumberField(TEXT("coat_roughness"), Data.CoatRoughness);
    Node->SetNumberField(TEXT("cap_degrees"), Data.CapDegrees);
    Node->SetArrayField(TEXT("primary"), Triple(Data.Primary.R, Data.Primary.G, Data.Primary.B));
    Node->SetArrayField(TEXT("secondary"), Triple(Data.Secondary.R, Data.Secondary.G, Data.Secondary.B));
    Node->SetArrayField(TEXT("north"), Triple(Data.North.R, Data.North.G, Data.North.B));
    Node->SetArrayField(TEXT("south"), Triple(Data.South.R, Data.South.G, Data.South.B));
    TArray<TSharedPtr<FJsonValue>> Panels;
    for (const auto& Panel : Data.Panels) Panels.Add(MakeShared<FJsonValueArray>(Triple(Panel.R, Panel.G, Panel.B)));
    Node->SetArrayField(TEXT("panels"), MoveTemp(Panels));
    return Node;
}

bool Boing::BallJson::Decode(const FJsonObject& Node, FBoingBallDefinition& Data)
{
    const auto Density = Node.TryGetField(TEXT("use_density"));
    const bool bNamedAudio = Node.HasField(TEXT("audio_id"));
    const bool bEmbeddedAudio = Node.HasField(TEXT("audio"));
    if (bNamedAudio && (!Node.HasTypedField<EJson::String>(TEXT("audio_id"))
        || !Node.TryGetStringField(TEXT("audio_id"), Data.AudioId) || Data.AudioId.IsEmpty())) return false;
    if (bEmbeddedAudio)
    {
        FBoingEmbeddedAudio Effective;
        const TSharedPtr<FJsonObject>* Audio = nullptr;
        if (!Node.TryGetObjectField(TEXT("audio"), Audio) || !Boing::EmbeddedAudio::Decode(**Audio, Effective)) return false;
        Data.AudioOverride = Effective;
    }
    return Node.Values.Num() == 9 + bNamedAudio + bEmbeddedAudio && Density && Density->Type == EJson::Boolean
        && Node.TryGetBoolField(TEXT("use_density"), Data.bUseDensity)
        && Node.TryGetStringField(TEXT("material"), Data.MaterialId)
        && Number(Node, TEXT("diameter_cm"), Data.Diameter) && Number(Node, TEXT("mass_kg"), Data.MassKg)
        && Number(Node, TEXT("density_kg_m3"), Data.Density) && ReadCoordinates(Node, TEXT("position_cm"), Data.Position)
        && ReadCoordinates(Node, TEXT("velocity_cm_s"), Data.Velocity) && ReadCoordinates(Node, TEXT("orientation_deg"), Data.Angles)
        && ReadCoordinates(Node, TEXT("angular_rad_s"), Data.Angular) && Data.Fits(FVector(FBoingRoomDefinition::MaximumSize));
}

bool Boing::BallJson::Decode(const FJsonObject& Node, FBoingBallMaterial& Data)
{
    int32 Pattern;
    FVector Value;
    const TArray<TSharedPtr<FJsonValue>>* Panels;
    if (Node.Values.Num() != 15 || !Integer(Node, TEXT("pattern"), Pattern, 2)
        || !Integer(Node, TEXT("longitude"), Data.Longitude, 64) || !Integer(Node, TEXT("latitude"), Data.Latitude, 64)
        || !Scalar(Node, TEXT("metallic"), Data.Metallic) || !Scalar(Node, TEXT("roughness"), Data.Roughness)
        || !Scalar(Node, TEXT("specular"), Data.Specular) || !Scalar(Node, TEXT("emissive"), Data.Emissive)
        || !Scalar(Node, TEXT("coat"), Data.Coat) || !Scalar(Node, TEXT("coat_roughness"), Data.CoatRoughness)
        || !Scalar(Node, TEXT("cap_degrees"), Data.CapDegrees)
        || !ReadCoordinates(Node, TEXT("primary"), Value) || !Color(Value, Data.Primary)
        || !ReadCoordinates(Node, TEXT("secondary"), Value) || !Color(Value, Data.Secondary)
        || !ReadCoordinates(Node, TEXT("north"), Value) || !Color(Value, Data.North)
        || !ReadCoordinates(Node, TEXT("south"), Value) || !Color(Value, Data.South)
        || !Node.TryGetArrayField(TEXT("panels"), Panels) || Panels->Num() < 2 || Panels->Num() > 12) return false;

    Data.Pattern = static_cast<EBoingBallPattern>(Pattern);
    Data.Panels.Reset();
    for (const auto& Item : *Panels)
    {
        const TArray<TSharedPtr<FJsonValue>>* Components;
        FLinearColor Panel;
        if (!Item->TryGetArray(Components) || !Triple(*Components, Value) || !Color(Value, Panel)) return false;
        Data.Panels.Add(Panel);
    }
    return Data.IsValid();
}
