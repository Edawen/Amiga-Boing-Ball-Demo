// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Binds the Boing simulation only to the gameplay copy of the approved map.
#include "BoingWorldSubsystem.h"
#include "BoingAudioPlayback.h"
#include "BoingControls.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CineCameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "DynamicRHI.h"
#include "HAL/IConsoleManager.h"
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

/** Translate resolved definitions directly to the independent solver's native units. */
Boing::MultiParameters MultiParameters(const FVector& Room, const FBoingPresetValue& Value)
{
    Boing::MultiParameters Result;
    Result.RoomSize = ToSimulation(Room);
    const auto& Physics = Value.Settings.Physics;
    Result.Gravity = Physics.Gravity;
    for (const auto& Row : Value.ResolvedBalls)
    {
        const auto& Ball = Row.Ball;
        Result.Balls.push_back({Row.Id, Ball.Diameter / 2, Ball.EffectiveMassKg(), Physics.Restitution,
            ToSimulation(Ball.Position), ToSimulation(Ball.Velocity),
            Physics.Rotation ? ToSimulation(Ball.Angular) : Boing::Vector{}});
    }
    return Result;
}

/** Bind the already-qualified custom material graph on one private instance. */
void SetMaterialParameters(UMaterialInstanceDynamic& Material, const FBoingBallMaterial& Value)
{
    Material.SetScalarParameterValue(TEXT("Pattern"), static_cast<float>(Value.Pattern));
    Material.SetScalarParameterValue(TEXT("Longitude"), Value.Longitude);
    Material.SetScalarParameterValue(TEXT("Latitude"), Value.Latitude);
    Material.SetScalarParameterValue(TEXT("Metallic"), Value.Metallic);
    Material.SetScalarParameterValue(TEXT("Roughness"), Value.Roughness);
    Material.SetScalarParameterValue(TEXT("Specular"), Value.Specular);
    Material.SetScalarParameterValue(TEXT("Emissive"), Value.Emissive);
    Material.SetScalarParameterValue(TEXT("Coat"), Value.Coat);
    Material.SetScalarParameterValue(TEXT("CoatRoughness"), Value.CoatRoughness);
    Material.SetScalarParameterValue(TEXT("CapFraction"), Value.CapDegrees / 180);
    Material.SetScalarParameterValue(TEXT("PanelCount"), Value.Panels.Num());
    Material.SetVectorParameterValue(TEXT("Primary"), Value.Primary);
    Material.SetVectorParameterValue(TEXT("Secondary"), Value.Secondary);
    Material.SetVectorParameterValue(TEXT("North"), Value.North);
    Material.SetVectorParameterValue(TEXT("South"), Value.South);
    for (int32 I = 0; I < Value.Panels.Num(); ++I)
        Material.SetVectorParameterValue(*FString::Printf(TEXT("Panel%d"), I), Value.Panels[I]);
}

/** Move the fixed camera back only as far as needed to fit the entire sphere envelope. */
ACameraActor* FrameMovement(UWorld& World, const Boing::CenterBounds& Bounds, double Radius, const FVector& Room, FVector& AuthoredLocation)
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
    if (Room != FVector(1219.2) && Forward.Y > UE_SMALL_NUMBER)
        Retreat = FMath::Max(Retreat, (View.Location.Y + Room.Y / 2 + 20) / Forward.Y);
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
    auto Initial = Presets.Working;
    CustomScene.Bind(InWorld);
    BindCamera();
    if (!Presets.PrepareWorking(Initial) || !CanFrame(Initial) || !StageScene(Initial))
    {
        UE_LOG(LogBoingSimulation, Warning, TEXT("Saved scene could not start; using Modern Original for this session."));
        Initial = {};
        if (!StageScene(Initial)) return;
    }
    RoomSize = Initial.Room.Size;
    Presets.Working = MoveTemp(Initial);
    Preferences = Presets.Working.Settings;
    // The legacy solver needs a valid inactive state while a room-fitted Ball Set controls playback.
    const FVector InitialSingleRoom = Presets.Working.ResolvedBalls.IsEmpty() ? RoomSize : FVector(5000);
    if (!Mesh || !Simulation.Reset(GetSceneParameters(Presets.Working.Ball, InitialSingleRoom), Preferences.Physics))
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
    Display.Initialize(InWorld);
    if (Presets.Working.Display != FBoingDisplayProfile{})
        Display.Apply(InWorld, Presets.Working.Display, false);
    LiveCamera = Presets.Working.EffectiveCamera();
    bWideView = LiveCamera.Mode == EBoingCameraMode::Wide;
    Simulation.SetSpeed(Preferences.Speed);
    Rendering.Bind(InWorld, FloorReflection);
    CustomScene.Commit();
    ReportRoomState();
    Audio = MakeShared<FBoingAudioPlayback>();
    auto Effective = Presets.Working;
    if (Presets.PrepareWorking(Effective) && !Effective.ResolvedBalls.IsEmpty())
    {
        Boing::MultiPlayback Prepared;
        TArray<FPresentedBall> Staging;
        if (StageMulti(Effective, Prepared, Staging))
        {
            Presets.Working = MoveTemp(Effective);
            ActivateMulti(MoveTemp(Prepared), MoveTemp(Staging));
        }
        else
        {
            UE_LOG(LogBoingSimulation, Error, TEXT("Saved Ball Set failed to initialize: %s"), *Presets.Message);
        }
    }
    FitCamera();
    if (MultiBalls.IsEmpty())
    {
        PreviewAppearance(Presets.Working.Material);
        ApplyPose(*Mesh);
    }
    else
    {
        ApplyMultiRendering();
        ApplyMultiPose();
    }
    ConfigureAudio();
    SetVisualization(Presets.Working.Visualization);
    ReportSample(TEXT("begin"));
}

void UBoingWorldSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
    if (IsScreensaverActive()) ReportScreensaverEvidence(TEXT("end"));
    BeforeScreensaver.Reset();
    Screenshot.Cancel();
    Benchmark.Cancel();
    BeforeBenchmark.Reset();
    PendingDisplay.Reset();
    Display.Restore(InWorld);
    Controls.Reset();
    Audio.Reset();
    if (Ball.IsValid())
    {
        ReportSample(TEXT("end"));
        Ball.Reset();
    }
    Visualization.Reset();
    DestroyBalls(MultiBalls);
    CustomScene.Reset();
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
    if (Display.IsPending() && Display.Tick(*GetWorld()))
    {
        PendingDisplay.Reset();
        PreviewPlaylist.Reset();
        bScreensaverDisplayPreview = false;
        Presets.Message = Display.Message;
        FitCamera();
    }
    UpdateScreensaver();
    if (Benchmark.IsActive() && Benchmark.NeedsTrial())
        PrepareBenchmarkTrial();
    const bool bMulti = !MultiBalls.IsEmpty();
    if (bAdvancedCamera)
    {
        const double Aspect = CameraAspect();
        const auto Follow = FollowPosition();
        if (Aspect != LastCameraAspect || Follow != LastFollowPosition)
        {
            const uint64 Started = FPlatformTime::Cycles64();
            bCameraViewValid = PresentCamera(LiveCamera, Aspect, Follow);
            LastCameraUpdateMicroseconds = FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64() - Started) * 1000;
        }
    }
    const double Previous = GetSimulationSeconds();
    bool bAdvanced;
    {
        // Includes fixed-step scheduling and collision collection for the live frame.
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingPlaybackAdvance);
        const uint64 Started = FPlatformTime::Cycles64();
        bAdvanced = bMulti ? Multi.Advance(DeltaTime) : Simulation.Advance(DeltaTime);
        LastPlaybackMicroseconds = FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64() - Started) * 1000;
    }
    if (Visualization) ObserveVisualization(GetSimulationSeconds() != Previous);
    if (bMulti)
    {
        if (GetSimulationSeconds() != Previous)
        {
            ApplyMultiPose();
            Audio->PresentMulti(*GetWorld(), Multi.GetContacts(), Preferences.Audio);
        }
        if (!bAdvanced)
        {
            ReportMultiSample(TEXT("error"));
            if (Benchmark.IsActive())
            {
                Benchmark.Fail(TEXT("Multi-ball playback rejected an advance."));
                RestoreBenchmark();
                return;
            }
            DiagnosticText = NSLOCTEXT("Boing", "MultiPaused", "Ball Set paused after rejecting an advance. Reset to recover.");
        }
        else if (Preferences.bDiagnostics && Multi.GetRejectedSteps() == 0 && Multi.GetRejectedFrames() == 0)
        {
            const auto& S = Multi.GetState();
            if (FPlatformTime::Seconds() - DiagnosticsStart >= 0.25)
            {
                DiagnosticsStart = FPlatformTime::Seconds();
                DiagnosticText = FText::FromString(FString::Printf(TEXT("%d balls  %.3f s  Pending %.3f s\nOutside %llu  Overlap %llu"),
                    MultiBalls.Num(), S.Seconds, Multi.GetPendingSeconds(), OutOfBoundsSamples, OverlapSamples));
            }
        }
        if (GetSimulationSeconds() >= NextSample)
        {
            ReportMultiSample(TEXT("interval"));
            NextSample += 30;
        }
        if (Benchmark.IsActive()) UpdateBenchmark();
        return;
    }
    if (!bAdvanced)
    {
        UE_LOG(LogBoingSimulation, Error, TEXT("Boing stopped after rejecting a simulation frame"));
        ReportSample(TEXT("error"));
        if (Benchmark.IsActive())
        {
            Benchmark.Fail(TEXT("Single-ball playback rejected an advance."));
            RestoreBenchmark();
            return;
        }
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
    if (Benchmark.IsActive()) UpdateBenchmark();
}

Boing::Parameters UBoingWorldSubsystem::GetSceneParameters(const FBoingBallDefinition& Definition, const FVector& Size) const
{
    return {ToSimulation(Size), Definition.Diameter / 2, Gravity, ToSimulation(Definition.Position),
        ToSimulation(Definition.Velocity), Restitution, ToSimulation(Definition.Angular)};
}

void UBoingWorldSubsystem::PresentStructure(const FBoingBallDefinition& Definition)
{
    const FRotator Angles(Definition.Angles.Y, Definition.Angles.Z, Definition.Angles.X);
    InitialOrientation = Angles.Quaternion() * AuthoredOrientation;
    Ball->SetWorldScale3D(AuthoredScale * (Definition.Diameter / (2 * BallRadius)));
    if (FloorReflection) FloorReflection->SetScalarParameterValue(TEXT("Radius"), Definition.Diameter / 2);
}

void UBoingWorldSubsystem::BindCamera()
{
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
    {
        if (It->GetLevel() != GetWorld()->PersistentLevel || !It->GetCameraComponent()) continue;
        if (DemonstrationCamera.IsValid())
        {
            DemonstrationCamera.Reset();
            return;
        }
        DemonstrationCamera = *It;
    }
    if (auto* Camera = DemonstrationCamera.Get())
    {
        AuthoredCameraLocation = Camera->GetActorLocation();
        UCameraComponent* Lens = Camera->GetCameraComponent();
        Lens->GetCameraView(0, AuthoredCameraView);
        if (const auto* Cinema = Cast<UCineCameraComponent>(Lens))
        {
            AuthoredCropAspect = Cinema->CropSettings.AspectRatio;
            AuthoredFocalLength = Cinema->CurrentFocalLength;
        }
    }
}

double UBoingWorldSubsystem::CameraAspect() const
{
    if (const auto* Client = GetWorld()->GetGameViewport(); Client && Client->Viewport)
    {
        const FIntPoint Size = Client->Viewport->GetSizeXY();
        if (Size.X > 0 && Size.Y > 0) return FMath::Clamp(static_cast<double>(Size.X) / Size.Y, 0.1, 10.0);
    }
    return AuthoredCameraView.AspectRatio;
}

TOptional<FVector> UBoingWorldSubsystem::FollowPosition() const
{
    if (LiveCamera.Mode != EBoingCameraMode::FollowBall || LiveCamera.FollowId == 0) return {};
    if (MultiBalls.IsEmpty())
    {
        if (LiveCamera.FollowId != 1) return {};
        const auto& P = Simulation.GetState().Position;
        return FVector(P.X, P.Y, P.Z);
    }
    for (const auto& State : Multi.GetState().Balls)
        if (State.Id == LiveCamera.FollowId) return FVector(State.Position.X, State.Position.Y, State.Position.Z);
    return {};
}

FBoingCameraProfile UBoingWorldSubsystem::DisplayCamera(const FBoingCameraProfile& Profile) const
{
    auto Result = Profile;
    if (Display.Requested.Aspect != EBoingDisplayAspect::Inherit)
        Result.bFourThree = Display.Requested.Aspect == EBoingDisplayAspect::ClassicFourThree;
    return Result;
}

bool UBoingWorldSubsystem::PresentCamera(const FBoingCameraProfile& Profile, double Aspect, TOptional<FVector> Follow)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingCameraPresentation);
    auto* Camera = DemonstrationCamera.Get();
    if (!Camera) return false;
    const auto View = Boing::Cameras::Plan(DisplayCamera(Profile), AuthoredCameraView, RoomSize, MinimumCameraRadius,
        MaximumCameraRadius, Aspect, Follow);
    if (!View) return false;
    auto* Lens = Camera->GetCameraComponent();
    Lens->SetProjectionMode(View->ProjectionMode);
    // Cine Camera recomputes the camera aspect from its crop before constructing each view.
    // Install the crop before setting FOV, since focal length depends on the cropped sensor width.
    if (auto* Cinema = Cast<UCineCameraComponent>(Lens))
    {
        if (Cinema->CropSettings.AspectRatio != View->AspectRatio)
        {
            FPlateCropSettings Crop;
            Crop.AspectRatio = View->AspectRatio;
            Cinema->SetCropSettings(Crop);
        }
    }
    else
    {
        Lens->SetAspectRatio(View->AspectRatio);
    }
    Lens->SetFieldOfView(View->FOV);
    Lens->SetConstraintAspectRatio(View->bConstrainAspectRatio);
    Lens->SetOrthoWidth(View->OrthoWidth);
    Lens->SetAutoCalculateOrthoPlanes(View->bAutoCalculateOrthoPlanes);
    Lens->bUpdateOrthoPlanes = View->bUpdateOrthoPlanes;
    Lens->SetOrthoNearClipPlane(View->OrthoNearClipPlane);
    Lens->SetOrthoFarClipPlane(View->OrthoFarClipPlane);
    Camera->SetActorLocationAndRotation(View->Location, View->Rotation);
    const auto Hidden = Boing::Cameras::OccludedSurfaces(View->Location, RoomSize);
    bool bChanged = false;
    for (int32 Index = 0; Index < 5; ++Index) bChanged |= Hidden[Index] != Cutaway[Index];
    if (bChanged)
    {
        Cutaway = Hidden;
        CustomScene.SetCameraCutaway(Cutaway);
    }
    LastCameraAspect = Aspect;
    LastFollowPosition = Follow;
    return true;
}

bool UBoingWorldSubsystem::MoveCamera(EBoingCameraGesture Gesture, double X, double Y)
{
    if (!bAdvancedCamera) return false;
    auto Candidate = LiveCamera;
    if (!Boing::Cameras::ApplyDrag(Candidate, X, Y, Gesture)
        || !PresentCamera(Candidate, CameraAspect(), FollowPosition())) return false;
    LiveCamera = Candidate;
    return true;
}

FTransform UBoingWorldSubsystem::GetDemonstrationView() const
{
    const auto* Camera = DemonstrationCamera.Get();
    return Camera ? Camera->GetActorTransform() : FTransform::Identity;
}

void UBoingWorldSubsystem::FitCamera()
{
    auto* Camera = DemonstrationCamera.Get();
    if (!Camera) return;
    double Smallest = Presets.Working.Ball.Diameter / 2;
    double Radius = Presets.Working.Ball.Diameter / 2;
    Boing::CenterBounds Bounds = Simulation.GetBounds();
    if (!MultiBalls.IsEmpty())
    {
        Smallest = MultiBalls[0].Radius;
        Radius = Smallest;
        for (const auto& Item : MultiBalls)
        {
            Smallest = FMath::Min(Smallest, Item.Radius);
            Radius = FMath::Max(Radius, Item.Radius);
        }
        // The smallest inset bounds all centers. The largest radius bounds every screen silhouette.
        Bounds = {{-RoomSize.X / 2 + Smallest, -RoomSize.Y / 2 + Smallest, Smallest},
            {RoomSize.X / 2 - Smallest, RoomSize.Y / 2 - Smallest, RoomSize.Z - Smallest}};
    }
    MinimumCameraRadius = Smallest;
    MaximumCameraRadius = Radius;
    bAdvancedCamera = !Boing::Cameras::UsesAuthoredView(DisplayCamera(LiveCamera));
    if (bAdvancedCamera)
    {
        bCameraViewValid = PresentCamera(LiveCamera, CameraAspect(), FollowPosition());
        return;
    }
    // Reinstall the exact authored lens and pose before using the historical movement fit.
    auto* Lens = Camera->GetCameraComponent();
    Lens->SetProjectionMode(AuthoredCameraView.ProjectionMode);
    if (auto* Cinema = Cast<UCineCameraComponent>(Lens))
    {
        if (Cinema->CropSettings.AspectRatio != AuthoredCropAspect)
        {
            FPlateCropSettings Crop;
            Crop.AspectRatio = AuthoredCropAspect;
            Cinema->SetCropSettings(Crop);
        }
        Cinema->SetCurrentFocalLength(AuthoredFocalLength);
    }
    else
    {
        Lens->SetFieldOfView(AuthoredCameraView.FOV);
        Lens->SetAspectRatio(AuthoredCameraView.AspectRatio);
    }
    Lens->SetConstraintAspectRatio(AuthoredCameraView.bConstrainAspectRatio);
    Lens->SetOrthoWidth(AuthoredCameraView.OrthoWidth);
    Lens->SetAutoCalculateOrthoPlanes(AuthoredCameraView.bAutoCalculateOrthoPlanes);
    Lens->bUpdateOrthoPlanes = AuthoredCameraView.bUpdateOrthoPlanes;
    Lens->SetOrthoNearClipPlane(AuthoredCameraView.OrthoNearClipPlane);
    Lens->SetOrthoFarClipPlane(AuthoredCameraView.OrthoFarClipPlane);
    Camera->SetActorLocationAndRotation(AuthoredCameraLocation, AuthoredCameraView.Rotation);
    for (int32 Index = 0; Index < 5; ++Index) Cutaway[Index] = false;
    CustomScene.SetCameraCutaway(Cutaway);
    DemonstrationCamera = FrameMovement(*GetWorld(), Bounds, Radius, RoomSize, AuthoredCameraLocation);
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
    if (Wide.IsSet())
    {
        Next.Camera = {};
        Next.Camera.Mode = *Wide ? EBoingCameraMode::Wide : EBoingCameraMode::Original;
        Next.bWide = *Wide;
    }
    return ApplyConfiguration(Next, bReset);
}

bool UBoingWorldSubsystem::ApplyBallSetPreset(const FString& PresetId)
{
    FBoingPresetRecord Record;
    FBoingPresetValue Resolved;
    if (!Presets.Find(PresetId, Record) || Record.Category != TEXT("ball-set") || !Presets.Resolve(PresetId, Resolved))
    {
        Presets.Message = TEXT("Choose a Ball Set with valid named components.");
        return false;
    }
    return ApplyConfiguration(Resolved, true);
}

bool UBoingWorldSubsystem::CanFrame(const FBoingPresetValue& Value) const
{
    if (!DemonstrationCamera.IsValid()) return false;
    const FMinimalViewInfo& View = AuthoredCameraView;

    double Smallest = Value.Ball.Diameter / 2;
    double Largest = Smallest;
    if (!Value.ResolvedBalls.IsEmpty())
    {
        Smallest = Largest = Value.ResolvedBalls[0].Ball.Diameter / 2;
        for (const auto& Row : Value.ResolvedBalls)
        {
            Smallest = FMath::Min(Smallest, Row.Ball.Diameter / 2);
            Largest = FMath::Max(Largest, Row.Ball.Diameter / 2);
        }
    }
    const auto& Size = Value.Room.Size;
    const auto Profile = Value.EffectivePresentationCamera();
    if (!Boing::Cameras::UsesAuthoredView(Profile))
        return Boing::Cameras::Plan(Profile, View, Size, Smallest, Largest, CameraAspect()).IsSet();
    const FVector Minimum{-Size.X / 2 + Smallest, -Size.Y / 2 + Smallest, Smallest};
    const FVector Maximum{Size.X / 2 - Smallest, Size.Y / 2 - Smallest, Size.Z - Smallest};
    const auto Retreat = Boing::RequiredCameraRetreat(View, Minimum, Maximum, Largest);
    return Retreat.IsSet() && *Retreat < 16000 && View.Rotation.Vector().Y > 0.1;
}

bool UBoingWorldSubsystem::StageScene(const FBoingPresetValue& Value)
{
    const FBoingPresetValue Factory;
    const bool bAuthored = Value.Room.Size == Factory.Room.Size && Value.Surfaces == Factory.Surfaces;
    FString Error;
    if (CustomScene.Prepare(*GetWorld(), Value.Room, bAuthored, Value.Surfaces, Value.Lighting, Error)) return true;
    Presets.Message = MoveTemp(Error);
    return false;
}

void UBoingWorldSubsystem::ReportRoomState() const
{
    const FIntPoint Resources = CustomScene.VisibleResourceCounts();
    UE_LOG(LogBoingSimulation, Display, TEXT("committed_room_cm=(%.3f,%.3f,%.3f) custom_meshes=%d custom_lights=%d"),
        RoomSize.X, RoomSize.Y, RoomSize.Z, Resources.X, Resources.Y);
}

bool UBoingWorldSubsystem::ApplyScenePreset(const FString& PresetId)
{
    FBoingPresetValue Value;
    FBoingPresetRecord Record;
    if (!Presets.Find(PresetId, Record) || !Presets.Resolve(PresetId, Value)) return false;
    return ApplyConfiguration(Value, Record.Category == TEXT("demonstration"), Record.Category == TEXT("camera")
        || Record.Category == TEXT("demonstration"));
}

bool UBoingWorldSubsystem::ExportWorkingDemonstration(const FString& Path)
{
    return Ball.IsValid() && Presets.ExportWorking(Path);
}

bool UBoingWorldSubsystem::PreviewScene(FBoingPresetValue Value)
{
    if (Value.Room.Size != RoomSize || !Presets.PrepareWorking(Value) || !StageScene(Value)) return false;
    CustomScene.Preview();
    if (MultiBalls.IsEmpty()) PreviewAppearance(Presets.Working.Material);
    else ApplyMultiRendering();
    return true;
}

void UBoingWorldSubsystem::DiscardScenePreview()
{
    CustomScene.Discard();
    if (MultiBalls.IsEmpty()) PreviewAppearance(Presets.Working.Material);
    else ApplyMultiRendering();
}

bool UBoingWorldSubsystem::ApplyConfiguration(const FBoingPresetValue& Value, bool bReset, bool bReapplyCamera)
{
    return ApplyConfigurationInternal(Value, bReset, bReapplyCamera, false, false);
}

bool UBoingWorldSubsystem::ApplyConfigurationInternal(const FBoingPresetValue& Value, bool bReset,
    bool bReapplyCamera, bool bTemporary, bool bConfirmedDisplay)
{
    if (!bTemporary && (IsScreensaverActive() || Benchmark.IsActive() || Display.IsPending()))
    {
        Presets.Message = TEXT("Complete or cancel the benchmark or display preview first.");
        return false;
    }
    auto NextValue = Value;
    const auto& Next = NextValue.Settings;
    const auto& Linear = Next.Physics.InitialVelocity;
    const auto& Angular = Next.Physics.AngularVelocity;
    NextValue.Ball.Velocity = FVector(Linear.X, Linear.Y, Linear.Z);
    NextValue.Ball.Angular = FVector(Angular.X, Angular.Y, Angular.Z);
    if (!Ball.IsValid() || !Next.IsValid() || !Presets.PrepareWorking(NextValue))
    {
        Presets.Message = TEXT("Configuration rejected. Check values, referenced presets and nonoverlapping placement in the room.");
        return false;
    }
    const auto Camera = NextValue.EffectiveCamera();
    const bool bCameraChanged = bReapplyCamera || Camera != Presets.Working.EffectiveCamera()
        || NextValue.Display.Aspect != Presets.Working.Display.Aspect;
    const bool bDisplayChanged = NextValue.Display != Presets.Working.Display;
    const bool bRoomResize = NextValue.Room.Size != RoomSize;
    const bool bSceneChange = bRoomResize || NextValue.Surfaces != Presets.Working.Surfaces
        || NextValue.Lighting != Presets.Working.Lighting;
    if (!CanFrame(NextValue))
    {
        Presets.Message = TEXT("The room cannot be framed by the demonstration camera.");
        return false;
    }
    const bool bWasMulti = !MultiBalls.IsEmpty();
    const bool bWillBeMulti = !NextValue.ResolvedBalls.IsEmpty();
    // Audio overrides are presentation data. Editing them must leave the running solver intact.
    const auto& PreviousRows = Presets.Working.ResolvedBalls;
    bool bChangedSet = NextValue.ResolvedBalls.Num() != PreviousRows.Num();
    for (int32 Index = 0; !bChangedSet && Index < PreviousRows.Num(); ++Index)
    {
        const auto& New = NextValue.ResolvedBalls[Index];
        const auto& Old = PreviousRows[Index];
        bChangedSet = New.Id != Old.Id || !New.Ball.HasSamePhysics(Old.Ball) || New.Material != Old.Material;
    }
    bReset |= bRoomResize || bWasMulti != bWillBeMulti || bChangedSet || NextValue.Ball.Diameter != Presets.Working.Ball.Diameter
        || NextValue.Ball.Position != Presets.Working.Ball.Position || NextValue.Ball.Angles != Presets.Working.Ball.Angles;

    Boing::MultiPlayback Prepared;
    Boing::Playback Check;
    TArray<FPresentedBall> Staging;
    if (bWillBeMulti && bReset)
    {
        if (!StageMulti(NextValue, Prepared, Staging)) return false;
    }
    if (!bWillBeMulti)
    {
        if (!NextValue.Material.IsValid() || !NextValue.Ball.Fits(NextValue.Room.Size)
            || (bReset && !Check.Reset(GetSceneParameters(NextValue.Ball, NextValue.Room.Size), Next.Physics)))
        {
            Presets.Message = TEXT("Invalid parameters. Check diameter, initial placement and supported numerical ranges.");
            return false;
        }
        if (!NextValue.Material.IsOriginal() && !EnsureCustomMaterial()) return false;
    }

    if (bSceneChange && !StageScene(NextValue))
    {
        DestroyBalls(Staging);
        return false;
    }
    const bool bResize = bRoomResize || bWasMulti != bWillBeMulti || bChangedSet || NextValue.Ball.Diameter != Presets.Working.Ball.Diameter;
    if (!bTemporary && !bConfirmedDisplay && bDisplayChanged
        && Display.RequiresConfirmation(*GetWorld(), NextValue.Display))
    {
        DestroyBalls(Staging);
        if (bSceneChange) CustomScene.Discard();
        if (Display.Apply(*GetWorld(), NextValue.Display, true) && Display.IsPending())
        {
            PendingDisplay = NextValue;
            bPendingDisplayReset = bReset;
            bPendingDisplayCamera = bReapplyCamera;
            Presets.Message = TEXT("Review the new display in Display, then keep or revert it.");
            return false;
        }
        Presets.Message = Display.Message;
        return false;
    }
    if (!bTemporary && !Presets.SaveWorking(NextValue))
    {
        DestroyBalls(Staging);
        if (bSceneChange) CustomScene.Discard();
        return false;
    }
    if (bTemporary) Presets.Working = NextValue;
    if (bDisplayChanged && !bTemporary && !bConfirmedDisplay)
        Display.Apply(*GetWorld(), NextValue.Display, false);
    if (bSceneChange) CustomScene.Commit();
    RoomSize = NextValue.Room.Size;
    if (bSceneChange) ReportRoomState();
    const bool bPaused = IsPlaybackPaused();
    if (bWillBeMulti && bReset)
    {
        ActivateMulti(MoveTemp(Prepared), MoveTemp(Staging));
        Multi.SetPaused(bPaused);
    }
    else if (!bWillBeMulti)
    {
        if (bWasMulti) DestroyBalls(MultiBalls);
        Ball->SetVisibility(true);
        Simulation.SetPaused(bPaused);
        if (bReset) PresentStructure(NextValue.Ball);
    }
    if (bCameraChanged)
    {
        LiveCamera = Camera;
        bWideView = Camera.Mode == EBoingCameraMode::Wide;
    }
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
    ConfigureAudio();
    Simulation.SetSpeed(Preferences.Speed);
    Multi.SetSpeed(Preferences.Speed);
    if (bWillBeMulti)
    {
        ApplyMultiRendering();
        if (bReset)
        {
            NextSample = 30;
            PresentedSamples = OutOfBoundsSamples = OverlapSamples = 0;
            MaxPresentationError = 0;
            Audio->Reset();
            ApplyMultiPose();

        }
    }
    else
    {
        PreviewAppearance(NextValue.Material);
        if (bReset && !ResetPlayback()) return false;
    }
    if (bResize || bCameraChanged) FitCamera();
    if (VisualizationProfile != Presets.Working.Visualization)
        SetVisualization(Presets.Working.Visualization);
    else if (bWillBeMulti && bReset && Visualization)
        ClearVisualizationHistory();
    if (bWillBeMulti && bReset) ReportMultiSample(TEXT("reset"));
    return true;
}

bool UBoingWorldSubsystem::EnsureCustomMaterial()
{
    if (CustomMaterial) return true;
    CustomMaterialBase = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Boing/Materials/Ball/M_BoingBallCustom.M_BoingBallCustom"));
    if (CustomMaterialBase) CustomMaterial = UMaterialInstanceDynamic::Create(CustomMaterialBase, this);
    if (!CustomMaterial) Presets.Message = TEXT("The customizable ball material is unavailable.");
    return CustomMaterial != nullptr;
}

bool UBoingWorldSubsystem::PreviewAppearance(const FBoingBallMaterial& Value)
{
    if (!Ball.IsValid() || !Value.IsValid()) return false;
    if (!MultiBalls.IsEmpty())
    {
        Presets.Message = TEXT("Choose the instance material in Ball Set and apply the set to preview it.");
        return false;
    }
    const bool bOriginal = Value.IsOriginal();
    if (!bOriginal)
    {
        if (!EnsureCustomMaterial()) return false;
        SetMaterialParameters(*CustomMaterial, Value);
    }
    Ball->SetMaterial(0, bOriginal ? AuthoredMaterial.Get() : CustomMaterial.Get());
    auto Effective = Preferences;
    Effective.bReflection &= bOriginal && CustomScene.UsesAuthoredRoomAndLights();
    CustomScene.ApplyRenderOptions(Preferences.bShadows, Preferences.bReflection);
    Rendering.Apply(Effective, CustomScene.IsCustomReflectionEnabled()
        || (!bOriginal && Value.Metallic >= 0.75f && Value.Roughness <= 0.22f));
    return true;
}

void UBoingWorldSubsystem::TogglePlayback()
{
    const bool bPause = !IsPlaybackPaused();
    if (MultiBalls.IsEmpty()) Simulation.SetPaused(bPause);
    else Multi.SetPaused(bPause);
    if (Audio && bPause) Audio->Stop();
}

bool UBoingWorldSubsystem::ResetPlayback()
{
    if (!MultiBalls.IsEmpty())
    {
        if (!Multi.Reset(MultiParameters(RoomSize, Presets.Working))) return false;
        if (Visualization) ClearVisualizationHistory();
        NextSample = 30;
        Audio->Reset();
        PresentedSamples = OutOfBoundsSamples = OverlapSamples = 0;
        MaxPresentationError = 0;
        DiagnosticText = FText::GetEmpty();
        ApplyMultiPose();
        ReportMultiSample(TEXT("reset"));
        return true;
    }
    if (!Ball.IsValid() || !Simulation.Reset(GetSceneParameters(Presets.Working.Ball, RoomSize), Preferences.Physics))
    {
        return false;
    }
    if (Visualization) ClearVisualizationHistory();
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
    if (!MultiBalls.IsEmpty())
    {
        if (!Multi.Step()) return false;
        if (Visualization) ObserveVisualization(true);
        ApplyMultiPose();
        Audio->PresentMulti(*GetWorld(), Multi.GetContacts(), Preferences.Audio);
        return true;
    }
    if (!Ball.IsValid() || !Simulation.Step())
    {
        return false;
    }
    if (Visualization) ObserveVisualization(true);
    ApplyPose(*Ball.Get());
    Audio->Present(*GetWorld(), Simulation.GetImpacts(), Preferences.Audio);
    return true;
}

bool UBoingWorldSubsystem::TestAudio()
{
    return TestImpactAudio(Boing::AudioImpact::Floor);
}

bool UBoingWorldSubsystem::TestImpactAudio(Boing::AudioImpact Impact)
{
    return Audio && Audio->Preview(*GetWorld(), Preferences.Audio, Impact);
}

void UBoingWorldSubsystem::ConfigureAudio()
{
    if (!Audio) return;
    const auto& Working = Presets.Working;
    std::vector<Boing::BallAudioOverride> Overrides;
    if (MultiBalls.IsEmpty())
    {
        if (const auto& Local = Working.Ball.AudioOverride; Local.IsSet())
            Overrides.push_back({1, Local->Options, Local->Profile});
    }
    else
    {
        for (const auto& Row : Working.ResolvedBalls)
            if (const auto& Local = Row.Ball.AudioOverride; Local.IsSet())
                Overrides.push_back({Row.Id, Local->Options, Local->Profile});
    }
    Audio->Configure(Working.AudioProfile, Overrides);
}

bool UBoingWorldSubsystem::SetWideView(bool bEnabled)
{
    if (auto* Camera = DemonstrationCamera.Get())
    {
        if (bAdvancedCamera)
        {
            LiveCamera = {};
            LiveCamera.Mode = bEnabled ? EBoingCameraMode::Wide : EBoingCameraMode::Original;
            bWideView = bEnabled;
            FitCamera();
            return true;
        }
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

void UBoingWorldSubsystem::SetVisualization(const FBoingVisualizationProfile& Value)
{
    if (!Value.IsValid() || (Value == VisualizationProfile && (Visualization || !Value.IsEnabled()))) return;
    VisualizationProfile = Value;
    Visualization.Reset();
    if (VisualizationProfile.IsEnabled() && Ball.IsValid())
    {
        Visualization = MakeUnique<FBoingVisualization>(*GetWorld(), VisualizationProfile, Presets.Working);
        ObserveVisualization(false);
    }
}

TArray<TPair<FString, FString>> UBoingWorldSubsystem::GetVisualizationBalls() const
{
    TArray<TPair<FString, FString>> Items;
    if (MultiBalls.IsEmpty())
    {
        if (Ball.IsValid()) Items.Emplace(TEXT("original-single"), TEXT("Original Ball"));
    }
    else
    {
        for (const auto& Row : Presets.Working.ResolvedBalls) Items.Emplace(LexToString(Row.Id), Row.Name);
    }
    return Items;
}

FText UBoingWorldSubsystem::GetPhysicsTelemetry() const
{
    return Visualization ? Visualization->GetSummary() : FText::GetEmpty();
}

void UBoingWorldSubsystem::ClearVisualizationHistory()
{
    if (Visualization) Visualization->Reset(Presets.Working);
}

int32 UBoingWorldSubsystem::GetVisualizationHistorySamples() const
{
    return Visualization ? Visualization->GetHistorySamples() : 0;
}

int64 UBoingWorldSubsystem::GetVisualizationHistoryBytes() const
{
    return Visualization ? static_cast<int64>(Visualization->GetHistoryBytes()) : 0;
}

int32 UBoingWorldSubsystem::GetVisualizationContactCount() const
{
    return Visualization ? Visualization->GetContactCount() : 0;
}

void UBoingWorldSubsystem::ObserveVisualization(bool bNewContacts)
{
    if (MultiBalls.IsEmpty()) Visualization->Observe(Simulation, Presets.Working, bNewContacts);
    else Visualization->Observe(Multi, Presets.Working, bNewContacts);
}

void UBoingWorldSubsystem::ReportVisualization() const
{
    if (Visualization)
        UE_LOG(LogBoingSimulation, Display, TEXT("visualization samples=%d history_bytes=%lld contacts=%d"),
            GetVisualizationHistorySamples(), GetVisualizationHistoryBytes(), GetVisualizationContactCount());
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
    if (!MultiBalls.IsEmpty())
    {
        ReportMultiSample(Phase);
        return;
    }
    ReportVisualization();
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
bool UBoingWorldSubsystem::StageMulti(const FBoingPresetValue& Value, Boing::MultiPlayback& Playback,
    TArray<FPresentedBall>& Staging)
{
    if (!Playback.Reset(MultiParameters(Value.Room.Size, Value)))
    {
        Presets.Message = TEXT("The Ball Set does not fit. Check sizes, initial placement and overlapping balls.");
        return false;
    }
    Staging.Reserve(Value.ResolvedBalls.Num());
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags |= RF_Transient;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for (const auto& Row : Value.ResolvedBalls)
    {
        auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Row.Ball.Position, FRotator::ZeroRotator, Spawn);
        if (!Actor)
        {
            DestroyBalls(Staging);
            Presets.Message = TEXT("Could not create every sphere in the Ball Set.");
            return false;
        }
        const double Radius = Row.Ball.Diameter / 2;
        const FVector& Angles = Row.Ball.Angles;
        const FQuat Orientation = FRotator(Angles.Y, Angles.Z, Angles.X).Quaternion() * AuthoredOrientation;
        Staging.Add({Row.Id, Actor, Orientation, Radius});
        Actor->SetActorHiddenInGame(true);
        Actor->SetActorEnableCollision(false);
        Actor->Tags.Add(FName(TEXT("BoingBallInstance")));
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Ball->GetStaticMesh());
        Mesh->SetSimulatePhysics(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetWorldScale3D(AuthoredScale * (Radius / BallRadius));
        if (Row.Material.IsOriginal())
        {
            Mesh->SetMaterial(0, AuthoredMaterial);
        }
        else if (EnsureCustomMaterial())
        {
            // Attach the MID to its component. Rebuild or destruction releases that instance.
            auto* Instance = Mesh->CreateDynamicMaterialInstance(0, CustomMaterialBase);
            if (!Instance)
            {
                DestroyBalls(Staging);
                Presets.Message = TEXT("Could not assign an independent material to each sphere.");
                return false;
            }
            SetMaterialParameters(*Instance, Row.Material);
        }
        else
        {
            DestroyBalls(Staging);
            return false;
        }
    }
    // The solver and presentation use deterministic lookup by identity, independent of the UI row order.
    Staging.Sort([](const auto& A, const auto& B) { return A.Id < B.Id; });
    return true;
}

void UBoingWorldSubsystem::DestroyBalls(TArray<FPresentedBall>& Balls)
{
    for (const auto& Item : Balls)
        if (auto* Actor = Item.Actor.Get())
        {
            Actor->SetActorHiddenInGame(true);
            Actor->Destroy();
        }
    Balls.Reset();
}

void UBoingWorldSubsystem::ActivateMulti(Boing::MultiPlayback&& Playback, TArray<FPresentedBall>&& Staging)
{
    DestroyBalls(MultiBalls);
    Ball->SetVisibility(false);
    Multi = MoveTemp(Playback);
    Multi.SetSpeed(Preferences.Speed);
    MultiBalls = MoveTemp(Staging);
    for (const auto& Item : MultiBalls)
        if (auto* Actor = Item.Actor.Get()) Actor->SetActorHiddenInGame(false);
}

void UBoingWorldSubsystem::ApplyMultiRendering()
{
    auto Effective = Preferences;
    Effective.bReflection = false;
    const bool bPolishedMetal = Presets.Working.ResolvedBalls.ContainsByPredicate([](const auto& Item) {
        return Item.Material.Metallic >= 0.75f && Item.Material.Roughness <= 0.22f;
    });
    CustomScene.ApplyRenderOptions(Preferences.bShadows, Preferences.bReflection);
    Rendering.Apply(Effective, bPolishedMetal || CustomScene.IsCustomReflectionEnabled());
}

void UBoingWorldSubsystem::ApplyMultiPose()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BoingApplyMultiPose);
    const auto& States = Multi.GetState().Balls;
    check(States.size() == static_cast<size_t>(MultiBalls.Num()));
    constexpr double Tolerance = 1e-4;
    for (int32 I = 0; I < MultiBalls.Num(); ++I)
    {
        const auto& Item = MultiBalls[I];
        const auto& S = States[I];
        check(Item.Id == S.Id);
        auto* Actor = Item.Actor.Get();
        if (!Actor)
        {
            ++OutOfBoundsSamples;
            continue;
        }
        const FVector Position(S.Position.X, S.Position.Y, S.Position.Z);
        const auto& Q = S.Rotation;
        Actor->SetActorLocationAndRotation(Position, FQuat(Q.X, Q.Y, Q.Z, Q.W) * Item.Orientation,
            false, nullptr, ETeleportType::TeleportPhysics);
        const FVector Actual = Actor->GetActorLocation();
        ++PresentedSamples;
        MaxPresentationError = FMath::Max(MaxPresentationError, FVector::Dist(Actual, Position));
        if (Actual.ContainsNaN() || FMath::Abs(Actual.X) > RoomSize.X / 2 - Item.Radius + Tolerance
            || FMath::Abs(Actual.Y) > RoomSize.Y / 2 - Item.Radius + Tolerance
            || Actual.Z < Item.Radius - Tolerance || Actual.Z > RoomSize.Z - Item.Radius + Tolerance)
            ++OutOfBoundsSamples;
        for (int32 Other = 0; Other < I; ++Other)
            if (const auto* OtherActor = MultiBalls[Other].Actor.Get())
            {
                const double Margin = Item.Radius + MultiBalls[Other].Radius - Tolerance;
                if (FVector::DistSquared(Actual, OtherActor->GetActorLocation()) < Margin * Margin) ++OverlapSamples;
            }
    }
}

void UBoingWorldSubsystem::ReportMultiSample(const TCHAR* Phase) const
{
    ReportVisualization();
    if (bAdvancedCamera)
        UE_LOG(LogBoingSimulation, Display, TEXT("camera_mode=%d valid=%d update_us=%.3f"),
            static_cast<int32>(LiveCamera.Mode), bCameraViewValid && !GetDemonstrationView().ContainsNaN(),
            LastCameraUpdateMicroseconds);

    std::array<uint64, 6> Bounds{};
    uint64 TotalPairs = 0;
    for (const auto& State : Multi.GetState().Balls)
    {
        for (int32 I = 0; I < 6; ++I) Bounds[I] += State.BoundaryImpacts[I];
        TotalPairs += State.PairImpacts;
    }
    UE_LOG(LogBoingSimulation, Display,
        TEXT("multi phase=%s balls=%d simulated_s=%.6f pending_s=%.6f dropped_s=0 rejected_steps=%llu rejected_frames=%llu pair_tests=%llu pair_impacts=%llu impacts=(-X:%llu,+X:%llu,-Y:%llu,+Y:%llu,floor:%llu,ceiling:%llu) presented=%llu out_of_bounds=%llu overlaps=%llu max_position_error_cm=%.9f"),
        Phase, MultiBalls.Num(), Multi.GetState().Seconds, Multi.GetPendingSeconds(),
        Multi.GetRejectedSteps(), Multi.GetRejectedFrames(), Multi.GetPairTests(), TotalPairs / 2,
        Bounds[0], Bounds[1], Bounds[2], Bounds[3], Bounds[4], Bounds[5], PresentedSamples,
        OutOfBoundsSamples, OverlapSamples, MaxPresentationError);
}

double UBoingWorldSubsystem::GetSimulationSeconds() const
{
    return MultiBalls.IsEmpty() ? Simulation.GetState().Seconds : Multi.GetState().Seconds;
}

bool UBoingWorldSubsystem::IsPlaybackPaused() const
{
    return MultiBalls.IsEmpty() ? Simulation.IsPaused() : Multi.IsPaused();
}
