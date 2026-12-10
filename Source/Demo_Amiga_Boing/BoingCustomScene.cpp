// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Implement reversible gameplay-only room and lighting replacement.
#include "BoingCustomScene.h"

#include "Camera/CameraTypes.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Light.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"
#include "UObject/Package.h"

FTransform Boing::RoomSurfaceTransform(EBoingSurface Surface, const FVector& Size)
{
    constexpr double HalfThickness = 1;
    constexpr double Thickness = 2 * HalfThickness;
    const FVector Half = Size / 2;
    FVector Center;
    FVector Dimensions;
    switch (Surface)
    {
    case EBoingSurface::Floor:
        Center = FVector(0, 0, -HalfThickness);
        Dimensions = FVector(Size.X, Size.Y, Thickness);
        break;
    case EBoingSurface::Ceiling:
        Center = FVector(0, 0, Size.Z + HalfThickness);
        Dimensions = FVector(Size.X, Size.Y, Thickness);
        break;
    case EBoingSurface::Back:
        Center = FVector(0, Half.Y + HalfThickness, Half.Z);
        Dimensions = FVector(Size.X, Thickness, Size.Z);
        break;
    case EBoingSurface::Left:
        Center = FVector(-Half.X - HalfThickness, 0, Half.Z);
        Dimensions = FVector(Thickness, Size.Y, Size.Z);
        break;
    case EBoingSurface::Right:
        Center = FVector(Half.X + HalfThickness, 0, Half.Z);
        Dimensions = FVector(Thickness, Size.Y, Size.Z);
        break;
    default:
        checkNoEntry();
        return FTransform::Identity;
    }
    return FTransform(FQuat::Identity, Center, Dimensions / 100);
}

TOptional<double> Boing::RequiredCameraRetreat(const FMinimalViewInfo& View, const FVector& CenterMin,
    const FVector& CenterMax, double Radius)
{
    if (View.ProjectionMode != ECameraProjectionMode::Perspective || !FMath::IsFinite(View.FOV)
        || View.FOV <= 0 || View.FOV >= 180 || !FMath::IsFinite(View.AspectRatio) || View.AspectRatio <= 0
        || View.Location.ContainsNaN() || View.Rotation.ContainsNaN() || !FMath::IsFinite(Radius) || Radius < 0
        || CenterMin.ContainsNaN() || CenterMax.ContainsNaN() || CenterMin.X > CenterMax.X
        || CenterMin.Y > CenterMax.Y || CenterMin.Z > CenterMax.Z)
    {
        return {};
    }
    const double TanX = FMath::Tan(FMath::DegreesToRadians(0.5 * View.FOV));
    const double TanY = TanX / View.AspectRatio;
    const double NearClip = View.GetFinalPerspectiveNearClipPlane();
    if (!FMath::IsFinite(NearClip) || NearClip < 0)
        return {};
    const double Margin = Radius + 2;
    double Retreat = 0;
    for (int32 Corner = 0; Corner < 8; ++Corner)
    {
        const FVector Center(Corner & 1 ? CenterMax.X : CenterMin.X,
            Corner & 2 ? CenterMax.Y : CenterMin.Y, Corner & 4 ? CenterMax.Z : CenterMin.Z);
        const FVector Relative = View.Rotation.UnrotateVector(Center - View.Location);
        // Each frustum plane reaches its minimum clearance from the box at a corner.
        const double NeedX = (FMath::Abs(Relative.Y) + Margin * FMath::Sqrt(1 + TanX * TanX)) / TanX;
        const double NeedY = (FMath::Abs(Relative.Z) + Margin * FMath::Sqrt(1 + TanY * TanY)) / TanY;
        const double NeedDepth = FMath::Max3(NeedX, NeedY, NearClip + Margin);
        Retreat = FMath::Max(Retreat, NeedDepth - Relative.X);
    }
    return FMath::IsFinite(Retreat) ? TOptional<double>(Retreat) : TOptional<double>();
}

namespace
{
constexpr const TCHAR* RoomMaterialPath = TEXT("/Game/Boing/Materials/Room/M_BoingRoomSurface.M_BoingRoomSurface");
constexpr const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
const FName RoomTag(TEXT("Boing.CustomRoom"));
const FName LightTag(TEXT("Boing.CustomLight"));

/** Limit authored actor discovery to the known room meshes in the cooked map. */
FName MaterialPackage(const UStaticMeshComponent* Mesh)
{
    UMaterialInterface* Material = Mesh ? Mesh->GetMaterial(0) : nullptr;
    const UMaterial* Base = Material ? Material->GetBaseMaterial() : nullptr;
    return Base ? Base->GetOutermost()->GetFName() : NAME_None;
}

/** Allocate a transient actor in the bound world without spawning collision probes. */
template <typename T>
T* SpawnTransient(UWorld& World, const FTransform& Transform, FName Tag)
{
    FActorSpawnParameters Parameters;
    Parameters.OverrideLevel = World.PersistentLevel;
    Parameters.ObjectFlags = RF_Transient;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    T* Actor = World.SpawnActor<T>(T::StaticClass(), Transform, Parameters);
    if (Actor)
    {
        Actor->Tags.Add(Tag);
        Actor->SetActorHiddenInGame(true);
        Actor->SetActorEnableCollision(false);
    }
    return Actor;
}

/** Set physical pattern dimensions and linear colors on a private surface instance. */
void ApplyMaterial(UMaterialInstanceDynamic& Material, const FBoingRoomMaterial& Value)
{
    Material.SetScalarParameterValue(TEXT("Pattern"), static_cast<float>(Value.Pattern));
    Material.SetScalarParameterValue(TEXT("CellWidth"), static_cast<float>(Value.CellSize.X));
    Material.SetScalarParameterValue(TEXT("CellDepth"), static_cast<float>(Value.CellSize.Y));
    Material.SetScalarParameterValue(TEXT("GridSpacing"), Value.GridSpacing);
    Material.SetScalarParameterValue(TEXT("GridWidth"), Value.GridWidth);
    Material.SetScalarParameterValue(TEXT("GridOverlay"), Value.bGridOverlay ? 1.f : 0.f);
    Material.SetScalarParameterValue(TEXT("Metallic"), Value.Metallic);
    Material.SetScalarParameterValue(TEXT("Roughness"), Value.Roughness);
    Material.SetScalarParameterValue(TEXT("Specular"), Value.Specular);
    Material.SetScalarParameterValue(TEXT("Reflection"), 0.f);
    Material.SetVectorParameterValue(TEXT("Primary"), Value.Primary);
    Material.SetVectorParameterValue(TEXT("Secondary"), Value.Secondary);
    Material.SetVectorParameterValue(TEXT("GridColor"), Value.GridColor);
}

/** Supply a neutral ambient source with no map capture or additional cooked asset. */
UTextureCube* MakeNeutralSky()
{
    constexpr int32 Extent = 16;
    UTextureCube* Cube = UTextureCube::CreateTransient(Extent, Extent);
    if (Cube)
    {
        Cube->SRGB = false;
        auto& Pixels = Cube->GetPlatformData()->Mips[0].BulkData;
        FMemory::Memset(Pixels.Lock(LOCK_READ_WRITE), 255, 6 * Extent * Extent * sizeof(FColor));
        Pixels.Unlock();
        Cube->UpdateResource();
    }
    return Cube;
}

/** Configure a physical light on an invisible actor before registering its render state. */
ULightComponentBase* BuildLight(AActor& Actor, const FBoingLight& Value)
{
    ULightComponentBase* Light = nullptr;
    switch (Value.Type)
    {
    case EBoingLightType::Point: Light = NewObject<UPointLightComponent>(&Actor); break;
    case EBoingLightType::Spot: Light = NewObject<USpotLightComponent>(&Actor); break;
    case EBoingLightType::Rect: Light = NewObject<URectLightComponent>(&Actor); break;
    case EBoingLightType::Directional: Light = NewObject<UDirectionalLightComponent>(&Actor); break;
    case EBoingLightType::Sky: Light = NewObject<USkyLightComponent>(&Actor); break;
    }
    if (!Light)
        return nullptr;

    Actor.AddInstanceComponent(Light);
    Actor.SetRootComponent(Light);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetVisibility(false);
    Light->SetCastShadows(Value.bCastShadows);
    Light->SetWorldLocationAndRotation(Value.Position, FRotator(Value.Angles.X, Value.Angles.Y, Value.Angles.Z));
    if (auto* Direct = Cast<ULightComponent>(Light))
    {
        if (auto* Local = Cast<ULocalLightComponent>(Light))
        {
            Local->SetIntensityUnits(ELightUnits::Lumens);
            Local->SetAttenuationRadius(Value.AttenuationRadius);
        }
        Direct->SetLightColor(Value.Color);
        Direct->SetUseTemperature(Value.bUseTemperature);
        Direct->SetTemperature(Value.Temperature);
        Direct->SetIntensity(Value.Intensity);
        Direct->ContactShadowLengthInWS = true;
        Direct->ContactShadowLength = 28;
        Direct->ContactShadowCastingIntensity = 0.72f;
    }
    if (auto* Point = Cast<UPointLightComponent>(Light))
        Point->SetSourceRadius(Value.SourceRadius);
    if (auto* Spot = Cast<USpotLightComponent>(Light))
    {
        Spot->SetInnerConeAngle(Value.InnerConeAngle);
        Spot->SetOuterConeAngle(Value.OuterConeAngle);
    }
    if (auto* Rect = Cast<URectLightComponent>(Light))
    {
        Rect->SetSourceWidth(Value.SourceWidth);
        Rect->SetSourceHeight(Value.SourceHeight);
    }
    if (auto* Sky = Cast<USkyLightComponent>(Light))
    {
        UTextureCube* Ambient = MakeNeutralSky();
        if (!Ambient)
            return nullptr;
        Sky->SourceType = SLS_SpecifiedCubemap;
        Sky->CubemapResolution = 32;
        Sky->SetCubemap(Ambient);
        Sky->SetLightColor(Value.bUseTemperature
            ? Value.Color * FLinearColor::MakeFromColorTemperature(Value.Temperature) : Value.Color);
        Sky->SetIntensity(Value.Intensity);
    }
    Light->RegisterComponent();
    return Light;
}
}

void FBoingCustomScene::Bind(UWorld& World)
{
    Reset();
    BoundWorld = &World;
    const FName Grid(TEXT("/Game/Boing/Materials/M_RoomGrid"));
    const FName Floor(TEXT("/Game/Boing/Materials/M_BoingFloor"));
    const FName Surround(TEXT("/Game/Boing/Materials/M_BoingSurround"));
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        if (It->GetLevel() != World.PersistentLevel)
            continue;
        const FName Package = MaterialPackage(It->GetStaticMeshComponent());
        if (Package == Grid || Package == Floor || Package == Surround)
        {
            // The authored room has one mesh for each boundary plus a separate backdrop.
            const FVector Position = It->GetActorLocation();
            const int32 Index = Package == Surround ? 5 : Package == Floor ? 0
                : Position.Z > 1200 ? 1 : Position.Y > 600 ? 2 : Position.X < 0 ? 3 : 4;
            AuthoredMeshes.Add({*It, It->IsHidden(), It->GetActorEnableCollision(), Index});
        }
        if (Package == Surround)
            AuthoredBackdrop = *It;
    }
    const auto AddLight = [this, &World](const AActor& Actor, ULightComponentBase* Component)
    {
        if (Actor.GetLevel() == World.PersistentLevel && Component)
            AuthoredLights.Add({Component, Component->GetVisibleFlag()});
    };
    for (TActorIterator<ALight> It(&World); It; ++It)
        AddLight(**It, It->GetLightComponent());
    for (TActorIterator<ASkyLight> It(&World); It; ++It)
        AddLight(**It, It->GetLightComponent());
}

bool FBoingCustomScene::Prepare(UWorld& World, const FBoingRoomDefinition& Room, bool bAuthoredRoom,
    TConstArrayView<FBoingRoomMaterial> Materials, const FBoingLighting& Lighting, FString& Error)
{
    Error.Reset();
    if (BoundWorld.Get() != &World || !Room.IsValid() || !Lighting.IsValid()
        || (bAuthoredRoom && Room.Size != FBoingRoomDefinition{}.Size)
        || Materials.Num() != FBoingRoomDefinition::SurfaceCount
        || Materials.ContainsByPredicate([](const FBoingRoomMaterial& Material) { return !Material.IsValid(); }))
    {
        Error = TEXT("Invalid room, surface assignments, or lighting arrangement.");
        return false;
    }

    FScene Candidate;
    Candidate.bAuthoredRoom = bAuthoredRoom;
    Candidate.bAuthoredLighting = Lighting.bAuthored;
    const auto Fail = [&Candidate, &Error](const TCHAR* Message)
    {
        Candidate.Destroy();
        Error = Message;
        return false;
    };
    if (!bAuthoredRoom)
    {
        UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, RoomMaterialPath);
        UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
        if (!Parent || !Cube)
            return Fail(TEXT("The custom room material or source geometry could not be loaded."));
        for (int32 Index = 0; Index < Materials.Num(); ++Index)
        {
            const auto Surface = static_cast<EBoingSurface>(Index);
            AStaticMeshActor* Actor = SpawnTransient<AStaticMeshActor>(World, Boing::RoomSurfaceTransform(Surface, Room.Size), RoomTag);
            if (!Actor)
                return Fail(TEXT("A custom room surface could not be created."));
            Candidate.RoomActors.Add(Actor);
            UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if (!Mesh->SetStaticMesh(Cube))
                return Fail(TEXT("The custom room source geometry could not be assigned."));
            UMaterialInstanceDynamic* Instance = Mesh->CreateDynamicMaterialInstance(0, Parent);
            if (!Instance)
                return Fail(TEXT("A custom room material instance could not be created."));
            ApplyMaterial(*Instance, Materials[Index]);
            if (Surface == EBoingSurface::Floor)
            {
                Candidate.FloorMaterial = Instance;
                Candidate.FloorReflection = Materials[Index].Reflection;
            }
        }

        if (const auto* Source = AuthoredBackdrop.Get())
        {
            FTransform Transform = Source->GetActorTransform();
            // Keep the backdrop in the same place relative to the rear wall of deeper rooms.
            Transform.AddToTranslation(FVector(0, (Room.Size.Y - 1219.2) / 2, (Room.Size.Z - 1219.2) / 2));
            AStaticMeshActor* Actor = SpawnTransient<AStaticMeshActor>(World, Transform, RoomTag);
            if (!Actor)
                return Fail(TEXT("The custom room backdrop could not be created."));
            Candidate.RoomActors.Add(Actor);
            UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(false);
            Mesh->SetAffectDynamicIndirectLighting(false);
            Mesh->SetAffectDistanceFieldLighting(false);
            Mesh->SetVisibleInRayTracing(false);
            Mesh->SetStaticMesh(Source->GetStaticMeshComponent()->GetStaticMesh());
            Mesh->SetMaterial(0, Source->GetStaticMeshComponent()->GetMaterial(0));
        }
    }
    if (!Lighting.bAuthored)
    {
        for (const FBoingLight& Value : Lighting.Lights)
        {
            if (!Value.bEnabled)
                continue;
            AActor* Actor = SpawnTransient<AActor>(World, FTransform::Identity, LightTag);
            if (!Actor)
                return Fail(TEXT("A custom light actor could not be created."));
            Actor->Tags.Add(FName(*FString::Printf(TEXT("Boing.LightId.%d"), Value.Id)));
            ULightComponentBase* Component = BuildLight(*Actor, Value);
            Candidate.Lights.Add({Actor, Component, Value.bCastShadows});
            if (!Component)
                return Fail(TEXT("A custom light component could not be created."));
        }
    }
    Discard();
    Staged.Emplace(MoveTemp(Candidate));
    return true;
}

void FBoingCustomScene::Preview()
{
    if (Staged.IsSet() && !bPreviewing)
    {
        Active.SetVisible(false);
        ShowAuthored(*Staged);
        Staged->SetVisible(true);
        bPreviewing = true;
        ApplyCameraCutaway();
        ApplyVisibleOptions();
    }
}

void FBoingCustomScene::Commit()
{
    if (Staged.IsSet())
    {
        Preview();
        Active.Destroy();
        Active = MoveTemp(*Staged);
        Staged.Reset();
        bPreviewing = false;
    }
}

void FBoingCustomScene::Discard()
{
    if (Staged.IsSet())
    {
        Staged->Destroy();
        Staged.Reset();
        if (bPreviewing)
        {
            bPreviewing = false;
            ShowAuthored(Active);
            Active.SetVisible(true);
            ApplyCameraCutaway();
            ApplyVisibleOptions();
        }
    }
}

void FBoingCustomScene::Reset()
{
    Discard();
    Active.Destroy();
    ShowAuthored(Active);
    AuthoredMeshes.Reset();
    AuthoredLights.Reset();
    AuthoredBackdrop.Reset();
    BoundWorld.Reset();
}

void FBoingCustomScene::SetCameraCutaway(const TStaticArray<bool, 5>& Hidden)
{
    CameraCutaway = Hidden;
    ApplyCameraCutaway();
}

void FBoingCustomScene::ApplyCameraCutaway() const
{
    const auto& Scene = VisibleScene();
    const auto Hidden = [this](int32 Index) { return CameraCutaway[Index < 5 ? Index : 2]; };
    if (Scene.bAuthoredRoom)
    {
        for (const auto& Entry : AuthoredMeshes)
            if (auto* Actor = Entry.Actor.Get()) Actor->SetActorHiddenInGame(Entry.bHidden || Hidden(Entry.SurfaceIndex));
        return;
    }
    for (int32 Index = 0; Index < Scene.RoomActors.Num(); ++Index)
        if (auto* Actor = Scene.RoomActors[Index].Get()) Actor->SetActorHiddenInGame(Hidden(Index));
}

void FBoingCustomScene::ApplyRenderOptions(bool bShadows, bool bReflection)
{
    bShadowsEnabled = bShadows;
    bReflectionEnabled = bReflection;
    ApplyVisibleOptions();
}

bool FBoingCustomScene::IsCustomReflectionEnabled() const
{
    return bReflectionEnabled && VisibleScene().FloorReflection > 0 && VisibleScene().FloorMaterial.IsValid();
}

bool FBoingCustomScene::UsesAuthoredRoomAndLights() const
{
    const FScene& Scene = VisibleScene();
    return Scene.bAuthoredRoom && Scene.bAuthoredLighting;
}

FIntPoint FBoingCustomScene::VisibleResourceCounts() const
{
    const auto& Scene = VisibleScene();
    return {Scene.RoomActors.Num(), Scene.Lights.Num()};
}

void FBoingCustomScene::FScene::SetVisible(bool bVisible)
{
    for (const auto& Handle : RoomActors)
        if (auto* Actor = Handle.Get())
            Actor->SetActorHiddenInGame(!bVisible);
    for (const auto& Entry : Lights)
    {
        if (auto* Actor = Entry.Actor.Get())
            Actor->SetActorHiddenInGame(!bVisible);
        if (auto* Light = Entry.Component.Get())
            Light->SetVisibility(bVisible);
    }
}

void FBoingCustomScene::FScene::Destroy()
{
    for (const auto& Handle : RoomActors)
        if (auto* Actor = Handle.Get())
            Actor->Destroy();
    for (const auto& Entry : Lights)
        if (auto* Actor = Entry.Actor.Get())
            Actor->Destroy();
    *this = FScene{};
}

void FBoingCustomScene::ShowAuthored(const FScene& Scene)
{
    for (const auto& Entry : AuthoredMeshes)
    {
        if (auto* Actor = Entry.Actor.Get())
        {
            Actor->SetActorHiddenInGame(Entry.bHidden || !Scene.bAuthoredRoom);
            if (Actor->GetActorEnableCollision() != (Entry.bCollision && Scene.bAuthoredRoom))
                Actor->SetActorEnableCollision(Entry.bCollision && Scene.bAuthoredRoom);
        }
    }
    for (const auto& Entry : AuthoredLights)
        if (auto* Light = Entry.Component.Get())
            Light->SetVisibility(Entry.bVisible && Scene.bAuthoredLighting);
}

const FBoingCustomScene::FScene& FBoingCustomScene::VisibleScene() const
{
    return bPreviewing ? *Staged : Active;
}

void FBoingCustomScene::ApplyVisibleOptions() const
{
    const FScene& Scene = VisibleScene();
    for (const auto& Entry : Scene.Lights)
        if (auto* Light = Entry.Component.Get())
            Light->SetCastShadows(Entry.bCastShadows && bShadowsEnabled);
    if (auto* Floor = Scene.FloorMaterial.Get())
        Floor->SetScalarParameterValue(TEXT("Reflection"), bReflectionEnabled ? Scene.FloorReflection : 0.f);
}
