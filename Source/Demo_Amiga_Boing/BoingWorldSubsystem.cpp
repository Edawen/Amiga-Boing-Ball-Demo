// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Binds the Boing simulation only to the gameplay copy of the approved map.
#include "BoingWorldSubsystem.h"
#include "BoingAudioPlayback.h"
#include "BoingControls.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "DynamicRHI.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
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
ACameraActor* FrameMovement(UWorld& World, const Boing::CenterBounds& Bounds, double Radius, FVector& AuthoredLocation)
{
    ACameraActor* Camera = nullptr;
    for (TActorIterator<ACameraActor> It(&World); It; ++It)
    {
        if (It->GetLevel() == World.PersistentLevel)
        {
            if (Camera)
            {
                UE_LOG(LogBoingSimulation, Warning, TEXT("Camera fit skipped: multiple persistent cameras"));
                return nullptr;
            }
            Camera = *It;
        }
    }
    UCameraComponent* CameraComponent = Camera ? Camera->FindComponentByClass<UCameraComponent>() : nullptr;
    if (!CameraComponent)
    {
        UE_LOG(LogBoingSimulation, Warning, TEXT("Camera fit skipped: no persistent camera"));
        return nullptr;
    }

    AuthoredLocation = Camera->GetActorLocation();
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
    return Camera;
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
    Presets.Open(FBoingPresetLibrary::UserPath(), FBoingDemoSettings::UserPath());
    Preferences = Presets.Working.Settings;
    if (!Mesh || !Simulation.Reset(GetSceneParameters(Presets.Working.Ball), Preferences.Physics))
    {
        UE_LOG(LogBoingSimulation, Error, TEXT("Boing requires one approved sphere mesh and valid simulation settings"));
        return;
    }

    AuthoredOrientation = Mesh->GetComponentQuat();
    AuthoredScale = Mesh->GetComponentScale();
    AuthoredMaterial = Mesh->GetMaterial(0);
    Mesh->SetSimulatePhysics(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetMobility(EComponentMobility::Movable);
    Ball = Mesh;
    FloorReflection = CreateFloorReflection(InWorld, Presets.Working.Ball.Diameter / 2);
    PresentStructure(Presets.Working.Ball);
    NextSample = 30;
    PresentedSamples = 0;
    OutOfBoundsSamples = 0;
    MaxPresentationError = 0;
    bWideView = Presets.Working.bWide;
    FitCamera();
    Simulation.SetSpeed(Preferences.Speed);
    Rendering.Bind(InWorld, FloorReflection);
    PreviewAppearance(Presets.Working.Material);
    Audio = MakeShared<FBoingAudioPlayback>();
    ApplyPose(*Mesh);
    ReportSample(TEXT("begin"));
}

void UBoingWorldSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
    Controls.Reset();
    Audio.Reset();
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
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingWorldTick);
    UStaticMeshComponent* Mesh = Ball.Get();
    if (!Mesh)
    {
        return;
    }
    if (!Controls && GetWorld()->GetGameViewport())
    {
        if (auto* Player = GetWorld()->GetFirstPlayerController(); Player && Player->IsLocalController())
        {
            Controls = MakeShared<FBoingControls>(*this, *Player);
        }
    }
    const double Previous = Simulation.GetState().Seconds;
    bool bAdvanced;
    {
        // Includes fixed-step scheduling and collision collection for the live frame.
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingPlaybackAdvance);
        bAdvanced = Simulation.Advance(DeltaTime);
    }
    if (!bAdvanced)
    {
        UE_LOG(LogBoingSimulation, Error, TEXT("Boing stopped after rejecting a simulation frame"));
        ReportSample(TEXT("error"));
        Ball.Reset();
        return;
    }
    if (Simulation.GetState().Seconds != Previous)
    {
        ApplyPose(*Mesh);
        Audio->Present(*GetWorld(), Simulation.GetImpacts(), Preferences.Audio);
    }
    if (Preferences.bDiagnostics)
    {
        const double Now = FPlatformTime::Seconds();
        if (DiagnosticsStart == 0)
        {
            DiagnosticsStart = Now;
        }
        ++DiagnosticFrames;
        if (Now - DiagnosticsStart >= 0.25)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(BoingDiagnosticsUpdate);
            const double Frame = (Now - DiagnosticsStart) / DiagnosticFrames;
            const uint32 GPU = GDynamicRHI ? RHIGetGPUFrameCycles() : 0;
            const auto& S = Simulation.GetState();
            const auto& A = Preferences.Physics.AngularVelocity;
            const FString GpuText = GPU ? FString::Printf(TEXT("%.2f ms"),
                FPlatformTime::ToMilliseconds(GPU)) : TEXT("unavailable");
            DiagnosticText = FText::FromString(FString::Printf(
                TEXT("%.1f FPS    %.2f ms frame    GPU %s\nSim %.3f s    %s\nPosition %.1f, %.1f, %.1f cm\nVelocity %.1f, %.1f, %.1f cm/s\nSpin %.2f, %.2f, %.2f rad/s\n-X %llu   +X %llu   -Y %llu   +Y %llu\nFloor %llu   Ceiling %llu   Outside %llu"),
                1 / Frame, Frame * 1000, *GpuText, S.Seconds, FBoingRenderProfile::Name(Preferences.Quality),
                S.Position.X, S.Position.Y, S.Position.Z, S.Velocity.X, S.Velocity.Y, S.Velocity.Z,
                Preferences.Physics.Rotation ? A.X : 0, Preferences.Physics.Rotation ? A.Y : 0,
                Preferences.Physics.Rotation ? A.Z : 0,
                static_cast<unsigned long long>(S.Impacts[0]), static_cast<unsigned long long>(S.Impacts[1]),
                static_cast<unsigned long long>(S.Impacts[2]), static_cast<unsigned long long>(S.Impacts[3]),
                static_cast<unsigned long long>(S.Impacts[4]), static_cast<unsigned long long>(S.Impacts[5]),
                static_cast<unsigned long long>(OutOfBoundsSamples)));
            DiagnosticFrames = 0;
            DiagnosticsStart = Now;
        }
    }
    if (Simulation.GetState().Seconds >= NextSample)
    {
        ReportSample(TEXT("interval"));
        NextSample += 30;
    }
}

Boing::Parameters UBoingWorldSubsystem::GetSceneParameters(const FBoingBallDefinition& Definition) const
{
    return {ToSimulation(RoomSize), Definition.Diameter / 2, Gravity, ToSimulation(Definition.Position),
        ToSimulation(Definition.Velocity), Restitution, ToSimulation(Definition.Angular)};
}

void UBoingWorldSubsystem::PresentStructure(const FBoingBallDefinition& Definition)
{
    const FRotator Angles(Definition.Angles.Y, Definition.Angles.Z, Definition.Angles.X);
    InitialOrientation = Angles.Quaternion() * AuthoredOrientation;
    Ball->SetWorldScale3D(AuthoredScale * (Definition.Diameter / (2 * BallRadius)));
    if (FloorReflection) FloorReflection->SetScalarParameterValue(TEXT("Radius"), Definition.Diameter / 2);
}

void UBoingWorldSubsystem::FitCamera()
{
    if (bCameraBound && DemonstrationCamera.IsValid())
        DemonstrationCamera->SetActorLocation(AuthoredCameraLocation);
    const double Radius = Presets.Working.Ball.Diameter / 2;
    DemonstrationCamera = FrameMovement(*GetWorld(), Simulation.GetBounds(), Radius, AuthoredCameraLocation);
    if (DemonstrationCamera.IsValid())
    {
        FittedLocation = DemonstrationCamera->GetActorLocation();
        bCameraBound = true;
        SetWideView(bWideView);
    }
}

bool UBoingWorldSubsystem::ApplyPreferences(const FBoingDemoSettings& Value, bool bReset, TOptional<bool> Wide)
{
    auto Next = Presets.Working;
    Next.Settings = Value;
    if (!bReset) Next.Settings.Physics = Preferences.Physics;
    Next.bWide = Wide.Get(bWideView);
    return ApplyConfiguration(Next, bReset);
}

bool UBoingWorldSubsystem::ApplyConfiguration(const FBoingPresetValue& Value, bool bReset)
{
    auto NextValue = Value;
    const auto& Next = NextValue.Settings;
    const auto& Linear = Next.Physics.InitialVelocity;
    const auto& Angular = Next.Physics.AngularVelocity;
    NextValue.Ball.Velocity = FVector(Linear.X, Linear.Y, Linear.Z);
    NextValue.Ball.Angular = FVector(Angular.X, Angular.Y, Angular.Z);
    bReset |= NextValue.Ball.Diameter != Presets.Working.Ball.Diameter
        || NextValue.Ball.Position != Presets.Working.Ball.Position || NextValue.Ball.Angles != Presets.Working.Ball.Angles;
    Boing::Playback Check;
    if (!Ball.IsValid() || !Next.IsValid() || !NextValue.Material.IsValid() || !NextValue.Ball.Fits(RoomSize)
        || (bReset && !Check.Reset(GetSceneParameters(NextValue.Ball), Next.Physics)))
    {
        Presets.Message = TEXT("Invalid parameters. Check diameter, initial placement and supported numerical ranges.");
        return false;
    }
    if (!NextValue.Material.IsOriginal() && !EnsureCustomMaterial()) return false;
    const bool bResize = NextValue.Ball.Diameter != Presets.Working.Ball.Diameter;
    if (!Presets.SaveWorking(NextValue)) return false;
    if (bReset) PresentStructure(NextValue.Ball);
    bWideView = NextValue.bWide;
    if (!bResize) SetWideView(bWideView);
    if (Preferences.bDiagnostics != Next.bDiagnostics)
    {
        DiagnosticsStart = 0;
        DiagnosticFrames = 0;
        DiagnosticText = FText::GetEmpty();
    }
    if (!Next.Audio.Enabled || Next.Audio.Muted || Next.Audio.Master == 0 || Next.Audio.Bounce == 0
        || Next.Audio.Spatial != Preferences.Audio.Spatial)
    {
        Audio->Stop();
    }
    Preferences = Next;
    Simulation.SetSpeed(Preferences.Speed);
    PreviewAppearance(NextValue.Material);
    if (bReset && !ResetPlayback()) return false;
    if (bResize) FitCamera();
    return true;
}

bool UBoingWorldSubsystem::EnsureCustomMaterial()
{
    if (CustomMaterial) return true;
    auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Boing/Materials/Ball/M_BoingBallCustom.M_BoingBallCustom"));
    if (Base) CustomMaterial = UMaterialInstanceDynamic::Create(Base, this);
    if (!CustomMaterial) Presets.Message = TEXT("The customizable ball material is unavailable.");
    return CustomMaterial != nullptr;
}

bool UBoingWorldSubsystem::PreviewAppearance(const FBoingBallMaterial& Value)
{
    if (!Ball.IsValid() || !Value.IsValid()) return false;
    const bool bOriginal = Value.IsOriginal();
    if (!bOriginal)
    {
        if (!EnsureCustomMaterial()) return false;
        CustomMaterial->SetScalarParameterValue(TEXT("Pattern"), static_cast<float>(Value.Pattern));
        CustomMaterial->SetScalarParameterValue(TEXT("Longitude"), Value.Longitude);
        CustomMaterial->SetScalarParameterValue(TEXT("Latitude"), Value.Latitude);
        CustomMaterial->SetScalarParameterValue(TEXT("Metallic"), Value.Metallic);
        CustomMaterial->SetScalarParameterValue(TEXT("Roughness"), Value.Roughness);
        CustomMaterial->SetScalarParameterValue(TEXT("Specular"), Value.Specular);
        CustomMaterial->SetScalarParameterValue(TEXT("Emissive"), Value.Emissive);
        CustomMaterial->SetScalarParameterValue(TEXT("Coat"), Value.Coat);
        CustomMaterial->SetScalarParameterValue(TEXT("CoatRoughness"), Value.CoatRoughness);
        CustomMaterial->SetScalarParameterValue(TEXT("CapFraction"), Value.CapDegrees / 180);
        CustomMaterial->SetScalarParameterValue(TEXT("PanelCount"), Value.Panels.Num());
        CustomMaterial->SetVectorParameterValue(TEXT("Primary"), Value.Primary);
        CustomMaterial->SetVectorParameterValue(TEXT("Secondary"), Value.Secondary);
        CustomMaterial->SetVectorParameterValue(TEXT("North"), Value.North);
        CustomMaterial->SetVectorParameterValue(TEXT("South"), Value.South);
        for (int32 I = 0; I < Value.Panels.Num(); ++I)
            CustomMaterial->SetVectorParameterValue(*FString::Printf(TEXT("Panel%d"), I), Value.Panels[I]);
    }
    Ball->SetMaterial(0, bOriginal ? AuthoredMaterial.Get() : CustomMaterial.Get());
    auto Effective = Preferences;
    Effective.bReflection &= bOriginal;
    Rendering.Apply(Effective, !bOriginal && Value.Metallic >= 0.75f && Value.Roughness <= 0.22f);
    return true;
}

void UBoingWorldSubsystem::TogglePlayback()
{
    Simulation.SetPaused(!Simulation.IsPaused());
    if (Audio && Simulation.IsPaused()) Audio->Stop();
}

bool UBoingWorldSubsystem::ResetPlayback()
{
    if (!Ball.IsValid() || !Simulation.Reset(GetSceneParameters(Presets.Working.Ball), Preferences.Physics))
    {
        return false;
    }
    NextSample = 30;
    Audio->Reset();
    PresentedSamples = OutOfBoundsSamples = 0;
    MaxPresentationError = 0;
    ApplyPose(*Ball.Get());
    ReportSample(TEXT("reset"));
    return true;
}

bool UBoingWorldSubsystem::StepPlayback()
{
    if (!Ball.IsValid() || !Simulation.Step())
    {
        return false;
    }
    ApplyPose(*Ball.Get());
    Audio->Present(*GetWorld(), Simulation.GetImpacts(), Preferences.Audio);
    return true;
}

bool UBoingWorldSubsystem::TestAudio()
{
    return Audio && Audio->Preview(*GetWorld(), Preferences.Audio);
}

bool UBoingWorldSubsystem::SetWideView(bool bEnabled)
{
    if (auto* Camera = DemonstrationCamera.Get())
    {
        // A retreat along the same optical axis increases clearance to every frustum plane.
        Camera->SetActorLocation(FittedLocation - Camera->GetActorForwardVector() * (bEnabled ? 475 : 0));
        bWideView = bEnabled;
        return true;
    }
    return false;
}

FText UBoingWorldSubsystem::GetDiagnostics() const
{
    return DiagnosticText.IsEmpty() ? NSLOCTEXT("Boing", "Measuring", "Measuring frame timing…") : DiagnosticText;
}

void UBoingWorldSubsystem::ApplyPose(UStaticMeshComponent& Mesh)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingApplyPose);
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
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingReportSample);
    const auto& S = Simulation.GetState();
    UE_LOG(LogBoingSimulation, Display,
        TEXT("phase=%s simulated_s=%.6f dropped_s=%.6f center_cm=(%.6f,%.6f,%.6f) quaternion=(%.6f,%.6f,%.6f,%.6f) impacts=(-X:%llu,+X:%llu,-Y:%llu,+Y:%llu,floor:%llu,ceiling:%llu) presented=%llu out_of_bounds=%llu max_position_error_cm=%.9f"),
        Phase, S.Seconds, Simulation.GetDroppedSeconds(), S.Position.X, S.Position.Y, S.Position.Z,
        S.Rotation.X, S.Rotation.Y, S.Rotation.Z, S.Rotation.W,
        static_cast<unsigned long long>(S.Impacts[0]), static_cast<unsigned long long>(S.Impacts[1]),
        static_cast<unsigned long long>(S.Impacts[2]), static_cast<unsigned long long>(S.Impacts[3]),
        static_cast<unsigned long long>(S.Impacts[4]), static_cast<unsigned long long>(S.Impacts[5]),
        static_cast<unsigned long long>(PresentedSamples), static_cast<unsigned long long>(OutOfBoundsSamples),
        MaxPresentationError);
}
