// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Define portable room-relative camera profiles and deterministic shot planning.
#pragma once

#include "Camera/CameraTypes.h"
#include "Containers/StaticArray.h"
#include "CoreMinimal.h"

class FJsonObject;

/** Authored, envelope-framed and deliberate inspection views. */
enum class EBoingCameraMode : uint8
{
    Original, Wide, Front, LeftSide, RightSide, Overhead, Orbit, AutomaticFit, FollowBall, Inspection
};

/** Projection stored independently of the orientation and framing policy. */
enum class EBoingCameraProjection : uint8 { Perspective, Orthographic };

/** Pointer deltas interpreted directly in pixels, independently of frame time. */
enum class EBoingCameraGesture : uint8 { Orbit, Pan, Dolly, FOV };

/** Reusable camera settings in centimeters and degrees. */
struct FBoingCameraProfile
{
    static constexpr double CoordinateLimit = 100000;
    static constexpr double MinimumDistance = 10;
    static constexpr double MaximumDistance = 100000;
    static constexpr double MinimumFOV = 15;
    static constexpr double MaximumFOV = 120;
    static constexpr double MinimumNearClip = 0.1;
    static constexpr double MaximumNearClip = 1000;
    static constexpr double MinimumSensitivity = 0.05;
    static constexpr double MaximumSensitivity = 10;

    EBoingCameraMode Mode = EBoingCameraMode::Original;
    EBoingCameraProjection Projection = EBoingCameraProjection::Perspective;
    bool bInspection = false;
    bool bFourThree = false;
    FVector Position = FVector(0, -1400, 600); // Absolute pose for Inspection.
    FVector Angles = FVector(-12, 90, 0); // Pitch, yaw, roll in Unreal axis order.
    FVector Target = FVector::ZeroVector; // Aim offset from the room or followed ball center.
    FVector Pan = FVector::ZeroVector; // World-space translation applied after the target offset.
    double Distance = 1600;
    double FOV = 55;
    double OrthoWidth = 1800;
    double NearClip = 10;
    double Sensitivity = 1;
    uint64 FollowId = 0;

    /** Check finite values, supported ranges and inspection requirements. */
    bool IsValid() const;

    /** Compare persisted values for presets and unsaved-edit detection. */
    bool operator==(const FBoingCameraProfile&) const = default;
};

namespace Boing::Cameras
{
/** Return the protected IDs in presentation order. */
TArray<FString> FactoryIds();

/** Resolve a protected camera by stable ID. Leave the outputs intact if it is unknown. */
bool Factory(const FString& Id, FString& Name, FBoingCameraProfile& Value);

/** Encode a full camera profile as a schema v5 component. */
TSharedRef<FJsonObject> Encode(const FBoingCameraProfile& Value);

/** Decode a full camera profile, preserving the destination on failure. */
bool Decode(const FJsonObject& Node, FBoingCameraProfile& Value);

/** Check whether this profile should use the historical authored camera and lens. */
bool UsesAuthoredView(const FBoingCameraProfile& Profile);

/** Frame the solver envelope, or use a deliberate inspection pose or tracked ball if requested. */
TOptional<FMinimalViewInfo> Plan(const FBoingCameraProfile& Profile, const FMinimalViewInfo& Authored,
    const FVector& Room, double MinR, double MaxR, double Aspect, TOptional<FVector> Follow = {});

/** Apply a finite pointer delta, with limits and projection-aware dolly. */
bool ApplyDrag(FBoingCameraProfile& Profile, double X, double Y, EBoingCameraGesture Gesture);

/** Flag camera-facing room surfaces in EBoingSurface order for visual opening. */
TStaticArray<bool, 5> OccludedSurfaces(const FVector& CameraPosition, const FVector& Room);
}
