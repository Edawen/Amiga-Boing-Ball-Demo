// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Runtime bridge from the analytical simulation to the existing Boing level.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BoingSimulation.h"
#include "BoingWorldSubsystem.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Owns one simulation per playing Boing world and presents its pose on the authored mesh. */
UCLASS(Config=Game)
class UBoingWorldSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    /** Bind live actors and write the initial pose at the start of play. */
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    /** Log the final session sample and release the live mesh reference. */
    virtual void OnWorldEndPlay(UWorld& InWorld) override;

    /** Advance the simulation once for each rendered world frame. */
    virtual void Tick(float DeltaTime) override;

    /** Tick only while a live Boing mesh is bound. */
    virtual bool IsTickable() const override;

    /** Name the bridge's update in Unreal profiling. */
    virtual TStatId GetStatId() const override;

protected:
    /** Restrict creation to gameplay worlds, including PIE. */
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
    /** Present position and rotation without a second collision solver. */
    void ApplyPose(UStaticMeshComponent& Mesh);

    /** Send the rendered transform to the floor without advancing the solver. */
    void UpdateFloorReflection(const UStaticMeshComponent& Mesh) const;

    /** Record elapsed time, accumulated contacts and the current pose in the Unreal log. */
    void ReportSample(const TCHAR* Phase) const;

    UPROPERTY(Config)
    FVector RoomSize = FVector(1219.2, 1219.2, 1219.2);

    UPROPERTY(Config)
    double BallRadius = 121.92;

    UPROPERTY(Config)
    double Gravity = 980.0;

    UPROPERTY(Config)
    FVector InitialPosition = FVector(0, 0, 400);

    UPROPERTY(Config)
    FVector InitialVelocity = FVector(400, 220, 1200);

    UPROPERTY(Config)
    double Restitution = 1.0;

    UPROPERTY(Config)
    FVector AngularVelocity = FVector(0.9, 1.7, 0.45);

    Boing::Simulation Simulation;
    TWeakObjectPtr<UStaticMeshComponent> Ball;

    /** Materials in separate PIE worlds must never share a mutable pose. */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> FloorReflection;
    FQuat InitialOrientation = FQuat::Identity;
    double NextSample = 30;
    uint64 PresentedSamples = 0;
    uint64 OutOfBoundsSamples = 0;
    double MaxPresentationError = 0;
};
