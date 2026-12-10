// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Editable and resolved sphere instances shared by presets and the native world.
#pragma once

#include "BoingBallDefinition.h"

/** Manual positions inherit from the Ball, while grid fills unpinned positions. */
enum class EBoingBallPlacement : uint8 { Manual, Grid };

/** A durable instance identity and local overrides of a named Ball and material. */
struct FBoingBallInstance
{
    uint64 Id = 0;
    FString Name;
    FString BallId = TEXT("factory:ball");
    FString MaterialId;
    FString AudioId;
    TOptional<double> Diameter;
    TOptional<double> MassKg;
    TOptional<double> Density;
    TOptional<FVector> Position;
    TOptional<FVector> Velocity;
    TOptional<FVector> Angles;
    TOptional<FVector> Angular;
    TOptional<FBoingBallDefinition> EmbeddedBall;
    TOptional<FBoingBallMaterial> EmbeddedMaterial;

    /** Compare exact display text, reference spelling and override presence. */
    bool operator==(const FBoingBallInstance& Other) const;
};

/** A fully resolved instance ready to pass to simulation and presentation. */
struct FBoingResolvedBall
{
    uint64 Id = 0;
    FString Name;
    FBoingBallDefinition Ball;
    FBoingBallMaterial Material;

    /** Compare effective values and exact display text. */
    bool operator==(const FBoingResolvedBall& Other) const;
};

/** Reusable set with presentation order distinct from the stable solver order. */
struct FBoingBallSet
{
    static constexpr int32 MaxBalls = 64;
    EBoingBallPlacement Placement = EBoingBallPlacement::Manual;
    uint32 Seed = 0;
    uint64 LastId = 0;
    TArray<FBoingBallInstance> Instances;

    /** Allocate an identity that survives reordering and is never reused after removal. */
    uint64 NextId();
    /** Verify the complete resolved layout against its room and other spheres. */
    static bool Fits(const TArray<FBoingResolvedBall>& Balls, const FVector& Room);
    /** Place unpinned rows deterministically, preserving stable ID order. */
    bool Layout(TArray<FBoingResolvedBall>& Balls, const FVector& Room) const;
    /** Embed the effective positions and values of an independent snapshot. */
    void Freeze(const TArray<FBoingResolvedBall>& Balls);

    bool operator==(const FBoingBallSet&) const = default;
};

namespace Boing::BallSets
{
/** Ordered factory identifiers with the exact original demonstration first. */
const TArray<FString>& FactoryIds();
/** Read a protected set by its exact stable ID. */
bool Factory(const FString& Id, FString& Name, FBoingBallSet& Set);
}
