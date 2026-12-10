// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Stage and present transient room surfaces and lights in the gameplay world.
#pragma once

#include "BoingSceneDefinition.h"
#include "Misc/Optional.h"

class AActor;
class AStaticMeshActor;
class ULightComponentBase;
class UMaterialInstanceDynamic;
class UWorld;
struct FMinimalViewInfo;

namespace Boing
{
/** Place a 100 cm source cube with its inward face on the selected solver plane. */
FTransform RoomSurfaceTransform(EBoingSurface Surface, const FVector& Size);

/** Calculate how far a fixed perspective view must retreat to contain all allowed sphere centers. */
TOptional<double> RequiredCameraRetreat(const FMinimalViewInfo& View, const FVector& CenterMin,
    const FVector& CenterMax, double Radius);
}

/** Own transient gameplay actors and restore the authored scene on exit or discard. */
class FBoingCustomScene
{
public:
    /** Capture the original gameplay-world handles before any scene overrides. */
    void Bind(UWorld& World);

    /** Stage hidden room and light replacements, preserving the visible scene on failure. */
    bool Prepare(UWorld& World, const FBoingRoomDefinition& Room, bool bAuthoredRoom,
        TConstArrayView<FBoingRoomMaterial> Materials, const FBoingLighting& Lighting, FString& Error);

    /** Show the staged replacement temporarily. */
    void Preview();

    /** Adopt the staged replacement and destroy the previous custom actors. */
    void Commit();

    /** Destroy the staged actors and restore the previously committed scene. */
    void Discard();

    /** Restore original room and lighting and release all transient actors and handles. */
    void Reset();

    /** Combine global rendering preferences with the visible scene's individual settings. */
    void ApplyRenderOptions(bool bShadows, bool bReflection);

    /** Return whether the visible custom floor opts in to scene reflections. */
    bool IsCustomReflectionEnabled() const;

    /** Return whether both visible scene categories use the authored gameplay actors. */
    bool UsesAuthoredRoomAndLights() const;

    /** Open camera-facing surfaces in the currently visible room, leaving collision unchanged. */
    void SetCameraCutaway(const TStaticArray<bool, 5>& Hidden);

    /** Report visible custom resources as mesh and light counts for qualification. */
    FIntPoint VisibleResourceCounts() const;

private:
    struct FAuthoredMesh
    {
        TWeakObjectPtr<AActor> Actor;
        bool bHidden = false;
        bool bCollision = false;
        int32 SurfaceIndex = 5; // The backdrop follows the rear wall.
    };

    struct FAuthoredLight
    {
        TWeakObjectPtr<ULightComponentBase> Component;
        bool bVisible = false;
    };

    struct FRuntimeLight
    {
        TWeakObjectPtr<AActor> Actor;
        TWeakObjectPtr<ULightComponentBase> Component;
        bool bCastShadows = false;
    };

    struct FScene
    {
        bool bAuthoredRoom = true;
        bool bAuthoredLighting = true;
        TArray<TWeakObjectPtr<AActor>> RoomActors;
        TArray<FRuntimeLight> Lights;
        TWeakObjectPtr<UMaterialInstanceDynamic> FloorMaterial;
        float FloorReflection = 0;

        /** Toggle rendering of staged geometry and light components together. */
        void SetVisible(bool bVisible);
        /** Destroy all actors owned by this scene. */
        void Destroy();
    };

    /** Synchronize the authored actors with the independently selected room and lighting. */
    void ShowAuthored(const FScene& Scene);
    /** Resolve the currently visible scene for rendering and reflection. */
    const FScene& VisibleScene() const;
    /** Apply the retained global preferences to the visible scene. */
    void ApplyVisibleOptions() const;

    /** Apply the camera mask to authored or staged presentation meshes only. */
    void ApplyCameraCutaway() const;
    TStaticArray<bool, 5> CameraCutaway {InPlace, false};
    TWeakObjectPtr<UWorld> BoundWorld;
    TArray<FAuthoredMesh> AuthoredMeshes;
    TArray<FAuthoredLight> AuthoredLights;
    TWeakObjectPtr<AStaticMeshActor> AuthoredBackdrop;
    FScene Active;
    TOptional<FScene> Staged;
    bool bPreviewing = false;
    bool bShadowsEnabled = true;
    bool bReflectionEnabled = true;
};
