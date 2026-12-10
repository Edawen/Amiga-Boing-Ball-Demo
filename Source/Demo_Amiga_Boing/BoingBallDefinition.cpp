// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Numerical validation and immutable single-ball material data.
#include "BoingBallDefinition.h"
#include "Algo/AllOf.h"

namespace
{
/** Inclusive limits also reject infinity and NaN. */
bool Between(double Value, double Min, double Max) { return Value >= Min && Value <= Max; }

/** Validate three independent components with a symmetric limit. */
bool Bounded(const FVector& Value, double Limit)
{
    return Between(Value.X, -Limit, Limit) && Between(Value.Y, -Limit, Limit) && Between(Value.Z, -Limit, Limit);
}

/** Prevent hidden channels or out-of-range radiometric parameters from entering the library. */
bool Color(const FLinearColor& Value)
{
    return Between(Value.R, 0, 1) && Between(Value.G, 0, 1) && Between(Value.B, 0, 1) && Value.A == 1;
}
}

bool FBoingBallMaterial::IsValid() const
{
    return static_cast<uint8>(Pattern) <= static_cast<uint8>(EBoingBallPattern::Beach)
        && Color(Primary) && Color(Secondary) && Color(North) && Color(South)
        && Longitude >= 2 && Longitude <= 64 && Longitude % 2 == 0 && Latitude >= 2 && Latitude <= 64
        && Between(Metallic, 0, 1) && Between(Roughness, 0, 1) && Between(Specular, 0, 1)
        && Between(Emissive, 0, 4) && Between(Coat, 0, 1) && Between(CoatRoughness, 0, 1)
        && Between(CapDegrees, 0, 45) && Panels.Num() >= 2 && Panels.Num() <= 12
        && Algo::AllOf(Panels, Color);
}

bool FBoingBallMaterial::IsOriginal() const { return *this == FBoingBallMaterial{}; }

double FBoingBallDefinition::EffectiveMassKg() const
{
    const double RadiusM = Diameter / 200;
    return bUseDensity ? Density * (4.0 / 3.0) * UE_DOUBLE_PI * RadiusM * RadiusM * RadiusM : MassKg;
}

bool FBoingBallDefinition::Fits(const FVector& Room) const
{
    const double Radius = Diameter / 2;
    return Between(Diameter, 10, 600) && Diameter < Room.GetMin()
        && Between(MassKg, 0.001, 1000000) && Between(Density, 1, 50000)
        && Bounded(Velocity, 5000) && Bounded(Angles, 360) && Bounded(Angular, 20)
        && Between(Position.X, -Room.X / 2 + Radius, Room.X / 2 - Radius)
        && Between(Position.Y, -Room.Y / 2 + Radius, Room.Y / 2 - Radius)
        && Between(Position.Z, Radius, Room.Z - Radius);
}

const TArray<FString>& Boing::BallMaterials::FactoryIds()
{
    static const TArray<FString> Ids{TEXT("factory:ball-material"), TEXT("factory:chrome"), TEXT("factory:gold"),
        TEXT("factory:silver"), TEXT("factory:beach-ball"), TEXT("factory:glossy-ornament"), TEXT("factory:matte-solid")};
    return Ids;
}

bool Boing::BallMaterials::Factory(const FString& Id, FString& Name, FBoingBallMaterial& Material)
{
    const int32 Index = FactoryIds().IndexOfByPredicate([&](const FString& Known) {
        return Id.Equals(Known, ESearchCase::CaseSensitive);
    });
    if (Index == INDEX_NONE) return false;
    static const TCHAR* Names[]{TEXT("Original Checkerboard"), TEXT("Chrome"), TEXT("Gold"), TEXT("Silver"),
        TEXT("Beach Ball"), TEXT("Glossy Ornament"), TEXT("Matte Solid")};
    Name = Names[Index];
    Material = {};
    if (Index == 0) return true;

    Material.Pattern = Index == 4 ? EBoingBallPattern::Beach : EBoingBallPattern::Solid;
    Material.Specular = 0.5f;
    switch (Index)
    {
    case 1: Material.Primary = {0.83f, 0.84f, 0.85f}; Material.Metallic = 1; Material.Roughness = 0.03f; break;
    case 2: Material.Primary = {1, 0.71f, 0.29f}; Material.Metallic = 1; Material.Roughness = 0.10f; break;
    case 3: Material.Primary = {0.95f, 0.93f, 0.89f}; Material.Metallic = 1; Material.Roughness = 0.18f; break;
    case 4: Material.Roughness = 0.22f; break;
    case 5: Material.Primary = {0.48f, 0.008f, 0.028f}; Material.Metallic = 0.32f;
        Material.Roughness = 0.20f; Material.Coat = 0.78f; break;
    case 6: Material.Primary = {0.05f, 0.24f, 0.63f}; Material.Roughness = 0.82f; Material.Specular = 0.22f; break;
    }
    return true;
}

