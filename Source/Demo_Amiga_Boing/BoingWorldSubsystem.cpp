// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Binds the Boing simulation only to the gameplay copy of the approved map.
#include "BoingWorldSubsystem.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogBoingSimulation, Log, All);

namespace
{
/** Convert Unreal coordinates to the simulation's engine-independent representation. */
Boing::Vector ToSimulation(const FVector& Value)
{
    return {Value.X, Value.Y, Value.Z};
}

/** Find the unique mesh instance by package so cooked builds do not depend on editor labels. */
UStaticMeshComponent* FindBall(UWorld& World)
{
    const FName BallPackage(TEXT("/Game/Boing/Meshes/SM_BoingBall_UV128"));
    UStaticMeshComponent* Found = nullptr;
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
        if (It->GetLevel() == World.PersistentLevel && Mesh && Mesh->GetStaticMesh()
            && Mesh->GetStaticMesh()->GetOutermost()->GetFName() == BallPackage)
        {
            if (Found)
            {
                return nullptr;
            }
            Found = Mesh;
        }
    }
    return Found;
}

/** Resolve the floor by its material package in editor and cooked gameplay. */
UMaterialInstanceDynamic* CreateFloorReflection(UWorld& World, double Radius)
{
    const FName FloorPackage(TEXT("/Game/Boing/Materials/MI_BoingFloor"));
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
        UMaterialInterface* Material = Mesh ? Mesh->GetMaterial(0) : nullptr;
        if (It->GetLevel() == World.PersistentLevel && Material
            && Material->GetOutermost()->GetFName() == FloorPackage)
        {
            UMaterialInstanceDynamic* Instance = Mesh->CreateDynamicMaterialInstance(0);
            if (Instance)
            {
                Instance->SetScalarParameterValue(TEXT("Radius"), static_cast<float>(Radius));
            }
            return Instance;
        }
    }
    return nullptr;
}

/** Encode a world vector with no color-space conversion for material parameters. */
FLinearColor AsMaterialVector(const FVector& Vector)
{
    return FLinearColor(static_cast<float>(Vector.X), static_cast<float>(Vector.Y),
        static_cast<float>(Vector.Z));
}

/** Move the fixed camera back only as far as needed to fit the entire sphere envelope. */
void FrameMovement(UWorld& World, const Boing::CenterBounds& Bounds, double Radius)
{
    ACameraActor* Camera = nullptr;
    for (TActorIterator<ACameraActor> It(&World); It; ++It)
    {
        if (It->GetLevel() == World.PersistentLevel)
        {
            if (Camera)
            {
                UE_LOG(LogBoingSimulation, Warning, TEXT("Camera fit skipped: multiple persistent cameras"));
                return;
            }
            Camera = *It;
        }
    }
    UCameraComponent* CameraComponent = Camera ? Camera->FindComponentByClass<UCameraComponent>() : nullptr;
    if (!CameraComponent)
    {
        UE_LOG(LogBoingSimulation, Warning, TEXT("Camera fit skipped: no persistent camera"));
        return;
    }

    FMinimalViewInfo View;
    CameraComponent->GetCameraView(0, View);
    const FVector Forward = View.Rotation.Vector();
    const double TanX = FMath::Tan(FMath::DegreesToRadians(0.5 * View.FOV));
    const double TanY = TanX / View.AspectRatio;
    double Retreat = 0;
    for (int Corner = 0; Corner < 8; ++Corner)
    {
        const FVector Center(Corner & 1 ? Bounds.Max.X : Bounds.Min.X,
            Corner & 2 ? Bounds.Max.Y : Bounds.Min.Y, Corner & 4 ? Bounds.Max.Z : Bounds.Min.Z);
        const FVector Relative = View.Rotation.UnrotateVector(Center - View.Location);
        // For each frustum side, the distance from the center to the plane must exceed the radius.
        // A plane's linear expression over the box takes its minimum at a corner.
        const double Margin = Radius + 2;
        const double NeedX = (FMath::Abs(Relative.Y) + Margin * FMath::Sqrt(1 + TanX * TanX)) / TanX;
        const double NeedY = (FMath::Abs(Relative.Z) + Margin * FMath::Sqrt(1 + TanY * TanY)) / TanY;
        Retreat = FMath::Max(Retreat, FMath::Max(NeedX, NeedY) - Relative.X);
    }
    if (Retreat > 0)
    {
        Camera->AddActorWorldOffset(-Forward * Retreat);
    }
    UE_LOG(LogBoingSimulation, Display, TEXT("camera_retreat_cm=%.3f fov_x=%.3f aspect=%.6f"), Retreat, View.FOV, View.AspectRatio);
}
}

bool UBoingWorldSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBoingWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (UWorld::RemovePIEPrefix(InWorld.GetOutermost()->GetName(), nullptr) != TEXT("/Game/Boing/Maps/L_Boing"))
    {
        return;
    }

    UStaticMeshComponent* Mesh = FindBall(InWorld);
    const Boing::Parameters Parameters{ToSimulation(RoomSize), BallRadius, Gravity,
        ToSimulation(InitialPosition), ToSimulation(InitialVelocity), Restitution, ToSimulation(AngularVelocity)};
    if (!Mesh || !Simulation.Reset(Parameters))
    {
        UE_LOG(LogBoingSimulation, Error, TEXT("Boing requires one approved sphere mesh and valid simulation settings"));
        return;
    }

    InitialOrientation = Mesh->GetComponentQuat();
    Mesh->SetSimulatePhysics(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetMobility(EComponentMobility::Movable);
    Ball = Mesh;
    FloorReflection = CreateFloorReflection(InWorld, BallRadius);
    NextSample = 30;
    PresentedSamples = 0;
    OutOfBoundsSamples = 0;
    MaxPresentationError = 0;
    FrameMovement(InWorld, Simulation.GetBounds(), BallRadius);
    ApplyPose(*Mesh);
    ReportSample(TEXT("begin"));
}

void UBoingWorldSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
    if (Ball.IsValid())
    {
        ReportSample(TEXT("end"));
        Ball.Reset();
    }
    FloorReflection = nullptr;
    Super::OnWorldEndPlay(InWorld);
}

bool UBoingWorldSubsystem::IsTickable() const
{
    return Ball.IsValid();
}

TStatId UBoingWorldSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UBoingWorldSubsystem, STATGROUP_Tickables);
}

void UBoingWorldSubsystem::Tick(float DeltaTime)
{
    UStaticMeshComponent* Mesh = Ball.Get();
    if (!Mesh)
    {
        return;
    }
    if (!Simulation.AdvanceFrame(DeltaTime))
    {
        UE_LOG(LogBoingSimulation, Error, TEXT("Boing stopped after rejecting a simulation frame"));
        ReportSample(TEXT("error"));
        Ball.Reset();
        return;
    }
    ApplyPose(*Mesh);
    if (Simulation.GetState().Seconds >= NextSample)
    {
        ReportSample(TEXT("interval"));
        NextSample += 30;
    }
}

void UBoingWorldSubsystem::ApplyPose(UStaticMeshComponent& Mesh)
{
    const auto& State = Simulation.GetState();
    const auto& Q = State.Rotation;
    const FVector Position(State.Position.X, State.Position.Y, State.Position.Z);
    Mesh.SetWorldLocationAndRotation(Position,
        FQuat(Q.X, Q.Y, Q.Z, Q.W) * InitialOrientation, false, nullptr, ETeleportType::TeleportPhysics);
    UpdateFloorReflection(Mesh);
    const FVector Actual = Mesh.GetComponentLocation();
    const auto& Bounds = Simulation.GetBounds();
    constexpr double Tolerance = 1e-4;
    ++PresentedSamples;
    MaxPresentationError = FMath::Max(MaxPresentationError, FVector::Dist(Actual, Position));
    if (Actual.ContainsNaN() || Actual.X < Bounds.Min.X - Tolerance || Actual.X > Bounds.Max.X + Tolerance
        || Actual.Y < Bounds.Min.Y - Tolerance || Actual.Y > Bounds.Max.Y + Tolerance
        || Actual.Z < Bounds.Min.Z - Tolerance || Actual.Z > Bounds.Max.Z + Tolerance)
    {
        ++OutOfBoundsSamples;
    }
}

void UBoingWorldSubsystem::UpdateFloorReflection(const UStaticMeshComponent& Mesh) const
{
    if (!FloorReflection)
    {
        return;
    }

    const FQuat Orientation = Mesh.GetComponentQuat();
    FloorReflection->SetVectorParameterValue(TEXT("ReflectionBallCenter"),
        AsMaterialVector(Mesh.GetComponentLocation()));
    FloorReflection->SetVectorParameterValue(TEXT("ReflectionAxisX"), AsMaterialVector(Orientation.GetAxisX()));
    FloorReflection->SetVectorParameterValue(TEXT("ReflectionAxisY"), AsMaterialVector(Orientation.GetAxisY()));
    FloorReflection->SetVectorParameterValue(TEXT("ReflectionAxisZ"), AsMaterialVector(Orientation.GetAxisZ()));
}

void UBoingWorldSubsystem::ReportSample(const TCHAR* Phase) const
{
    const auto& S = Simulation.GetState();
    UE_LOG(LogBoingSimulation, Display,
        TEXT("phase=%s simulated_s=%.6f dropped_s=%.6f center_cm=(%.6f,%.6f,%.6f) quaternion=(%.6f,%.6f,%.6f,%.6f) impacts=(-X:%llu,+X:%llu,-Y:%llu,+Y:%llu,floor:%llu,ceiling:%llu) presented=%llu out_of_bounds=%llu max_position_error_cm=%.9f"),
        Phase, S.Seconds, S.DroppedSeconds, S.Position.X, S.Position.Y, S.Position.Z,
        S.Rotation.X, S.Rotation.Y, S.Rotation.Z, S.Rotation.W,
        static_cast<unsigned long long>(S.Impacts[0]), static_cast<unsigned long long>(S.Impacts[1]),
        static_cast<unsigned long long>(S.Impacts[2]), static_cast<unsigned long long>(S.Impacts[3]),
        static_cast<unsigned long long>(S.Impacts[4]), static_cast<unsigned long long>(S.Impacts[5]),
        static_cast<unsigned long long>(PresentedSamples), static_cast<unsigned long long>(OutOfBoundsSamples),
        MaxPresentationError);
}
