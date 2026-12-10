// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validated physical and visual values for one independently configured sphere.
#pragma once

#include "CoreMinimal.h"
#include "BoingAudioPolicy.h"

/** Object-space patterns supported by the customizable sphere material. */
enum class EBoingBallPattern : uint8 { Solid, Checkerboard, Beach };

/** Linear base colors and physically based surface parameters. */
struct FBoingBallMaterial
{
    EBoingBallPattern Pattern = EBoingBallPattern::Checkerboard;
    FLinearColor Primary{0.38f, 0.006f, 0.008f};
    FLinearColor Secondary{0.92f, 0.92f, 0.88f};
    int32 Longitude = 12;
    int32 Latitude = 6;
    float Metallic = 0;
    float Roughness = 0.58f;
    float Specular = 0.12f;
    float Emissive = 0;
    float Coat = 0;
    float CoatRoughness = 0.15f;
    TArray<FLinearColor> Panels{FLinearColor::Red, FLinearColor::Yellow, FLinearColor(0, 0.55f, 1),
        FLinearColor::White, FLinearColor::Green, FLinearColor(1, 0.15f, 0)};
    FLinearColor North = FLinearColor::White;
    FLinearColor South = FLinearColor::White;
    float CapDegrees = 12;

    /** Validate every scalar and color before persistence or rendering. */
    bool IsValid() const;
    /** Identify the value that can reuse the untouched authored surface and approximate reflection. */
    bool IsOriginal() const;
    /** Compare exact stored values, including settings of currently inactive patterns. */
    bool operator==(const FBoingBallMaterial&) const = default;
};

/** Effective Audio component values that a portable Ball or Ball Set can embed. */
struct FBoingEmbeddedAudio
{
    Boing::AudioOptions Options;
    Boing::AudioProfile Profile;

    /** A captured override must satisfy the same rules as a named Audio component. */
    bool IsValid() const { return Options.IsValid() && Profile.IsValid(); }
    bool operator==(const FBoingEmbeddedAudio&) const = default;
};

class FJsonObject;
namespace Boing::EmbeddedAudio
{
/** Encode resolved preferences alongside the typed sound profile. */
TSharedRef<FJsonObject> Encode(const FBoingEmbeddedAudio& Audio);
/** Read exact types and both validated sets of audio values. */
bool Decode(const FJsonObject& Node, FBoingEmbeddedAudio& Audio);
}

/** One structural definition, expressed in centimeters, kilograms, degrees and radians per second. */
struct FBoingBallDefinition
{
    double Diameter = 243.84;
    double MassKg = 1;
    bool bUseDensity = false;
    double Density = 1000;
    FVector Position{0, 0, 400};
    FVector Velocity{400, 220, 1200};
    FVector Angles = FVector::ZeroVector;
    FVector Angular{0.9, 1.7, 0.45};
    FString MaterialId = TEXT("factory:ball-material");
    FString AudioId;
    TOptional<FBoingEmbeddedAudio> AudioOverride;

    /** Compare definition fields that can change the active numerical state. */
    bool HasSamePhysics(const FBoingBallDefinition& Other) const
    {
        return Diameter == Other.Diameter && MassKg == Other.MassKg && bUseDensity == Other.bUseDensity
            && Density == Other.Density && Position == Other.Position && Velocity == Other.Velocity
            && Angles == Other.Angles && Angular == Other.Angular;
    }

    /** Validate against the current centered XY room with floor Z = 0. */
    bool Fits(const FVector& Room) const;
    /** Convert density in kg/m³ and sphere volume in m³ into kilograms. */
    double EffectiveMassKg() const;
    /** Compare all definition fields for transactional editing. */
    bool operator==(const FBoingBallDefinition&) const = default;
};

/** Definitions and identifiers of protected ball material records. */
namespace Boing::BallMaterials
{
/** Ordered identifiers for the factory material picker. */
const TArray<FString>& FactoryIds();
/** Read a protected material by its exact stable ID. */
bool Factory(const FString& Id, FString& Name, FBoingBallMaterial& Material);
}

