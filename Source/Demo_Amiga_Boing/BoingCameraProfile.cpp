// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Serialize camera profiles and solve projections without touching world or simulation state.
#include "BoingCameraProfile.h"

#include "BoingCustomScene.h"
#include "Dom/JsonObject.h"

namespace
{
using FProfile = FBoingCameraProfile;

struct FFactoryCamera
{
    const TCHAR* Id;
    const TCHAR* Name;
    EBoingCameraMode Mode;
    FVector Angles;
};

const FFactoryCamera FactoryCameras[] =
{
    {TEXT("factory:camera"), TEXT("Original"), EBoingCameraMode::Original, FVector(-12, 90, 0)},
    {TEXT("factory:wide-camera"), TEXT("Wide"), EBoingCameraMode::Wide, FVector(-12, 90, 0)},
    {TEXT("factory:front-camera"), TEXT("Front"), EBoingCameraMode::Front, FVector(0, 90, 0)},
    {TEXT("factory:left-camera"), TEXT("Left Side"), EBoingCameraMode::LeftSide, FVector(0, 0, 0)},
    {TEXT("factory:right-camera"), TEXT("Right Side"), EBoingCameraMode::RightSide, FVector(0, 180, 0)},
    {TEXT("factory:overhead-camera"), TEXT("Overhead"), EBoingCameraMode::Overhead, FVector(-90, 90, 0)},
    {TEXT("factory:orbit-camera"), TEXT("Orbit"), EBoingCameraMode::Orbit, FVector(-24, 62, 0)},
    {TEXT("factory:auto-camera"), TEXT("Automatic Fit"), EBoingCameraMode::AutomaticFit, FVector(-12, 90, 0)}
};

/** Check a scalar or vector before projection or JSON conversion. */
bool InRange(double Value, double Min, double Max)
{
    return FMath::IsFinite(Value) && Value >= Min && Value <= Max;
}

bool InRange(const FVector& Value, double Limit)
{
    return !Value.ContainsNaN() && Value.GetAbsMax() <= Limit;
}

/** Read a JSON value using its actual type to reject implicit string or boolean coercion. */
bool Number(const FJsonObject& Node, const TCHAR* Key, double& Out)
{
    const auto Field = Node.TryGetField(Key);
    return Field && Field->Type == EJson::Number && Field->TryGetNumber(Out);
}

bool Boolean(const FJsonObject& Node, const TCHAR* Key, bool& Out)
{
    const auto Field = Node.TryGetField(Key);
    return Field && Field->Type == EJson::Boolean && Field->TryGetBool(Out);
}

/** Round-trip coordinate triples in Unreal axis order. */
TArray<TSharedPtr<FJsonValue>> Vector(const FVector& Value)
{
    return {MakeShared<FJsonValueNumber>(Value.X), MakeShared<FJsonValueNumber>(Value.Y),
        MakeShared<FJsonValueNumber>(Value.Z)};
}

bool Vector(const FJsonObject& Node, const TCHAR* Key, FVector& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Items;
    if (!Node.TryGetArrayField(Key, Items) || Items->Num() != 3)
        return false;
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const auto& Item = (*Items)[Index];
        if (!Item || Item->Type != EJson::Number || !Item->TryGetNumber(Out[Index]))
            return false;
    }
    return true;
}

/** Read an unsigned decimal ID without passing through JSON's double precision. */
bool FollowId(const FJsonObject& Node, uint64& Out)
{
    const auto Field = Node.TryGetField(TEXT("follow_id"));
    FString Digits;
    return Field && Field->Type == EJson::String && Field->TryGetString(Digits)
        && LexTryParseString(Out, *Digits) && Digits.Equals(LexToString(Out), ESearchCase::CaseSensitive);
}

/** Return the extrema of a center box inset by the sphere radius. */
FVector Corner(const FVector& Room, double Radius, int32 Index)
{
    return FVector((Index & 1 ? 1 : -1) * (Room.X / 2 - Radius),
        (Index & 2 ? 1 : -1) * (Room.Y / 2 - Radius), Index & 4 ? Room.Z - Radius : Radius);
}

/** Fit the exact near and side planes of an orthographic view. */
void FrameOrthographic(FMinimalViewInfo& View, const FVector& Room, double MinR, double MaxR, bool bFit)
{
    constexpr double Margin = 2;
    double Retreat = 0;
    double Width = View.OrthoWidth;
    double Far = View.OrthoNearClipPlane + 100;
    for (const double Radius : {MinR, MaxR})
    {
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const FVector Local = View.Rotation.UnrotateVector(Corner(Room, Radius, Index) - View.Location);
            const double Padding = Radius + Margin;
            if (bFit)
            {
                Retreat = FMath::Max(Retreat, View.OrthoNearClipPlane + Padding - Local.X);
                Width = FMath::Max3(Width, 2 * (FMath::Abs(Local.Y) + Padding),
                    2 * View.AspectRatio * (FMath::Abs(Local.Z) + Padding));
            }
            Far = FMath::Max(Far, Local.X + Padding);
        }
    }
    View.Location -= View.Rotation.Vector() * Retreat;
    View.OrthoWidth = static_cast<float>(Width);
    View.OrthoFarClipPlane = static_cast<float>(Far + Retreat);
}

/** Keep authored lenses and the historical extra 475 cm Wide retreat. */
TOptional<FMinimalViewInfo> FrameAuthored(const FBoingCameraProfile& Profile, const FMinimalViewInfo& Authored,
    const FVector& Room, double Radius)
{
    FMinimalViewInfo View = Authored;
    const auto Needed = Boing::RequiredCameraRetreat(View,
        FVector(-Room.X / 2 + Radius, -Room.Y / 2 + Radius, Radius),
        FVector(Room.X / 2 - Radius, Room.Y / 2 - Radius, Room.Z - Radius), Radius);
    if (!Needed.IsSet())
        return {};
    const FVector Forward = View.Rotation.Vector();
    double Retreat = *Needed;
    if (Room != FVector(1219.2) && Forward.Y > UE_SMALL_NUMBER)
        Retreat = FMath::Max(Retreat, (View.Location.Y + Room.Y / 2 + 20) / Forward.Y);
    if (Profile.Mode == EBoingCameraMode::Wide)
        Retreat += 475;
    View.Location -= Forward * Retreat;
    return View;
}
}

bool FBoingCameraProfile::IsValid() const
{
    return Mode <= EBoingCameraMode::Inspection && Projection <= EBoingCameraProjection::Orthographic
        && (bInspection || (Mode != EBoingCameraMode::FollowBall && Mode != EBoingCameraMode::Inspection))
        && InRange(Position, CoordinateLimit) && InRange(Angles, 180)
        && InRange(Target, CoordinateLimit) && InRange(Pan, CoordinateLimit)
        && InRange(Distance, MinimumDistance, MaximumDistance)
        && InRange(FOV, MinimumFOV, MaximumFOV)
        && InRange(OrthoWidth, MinimumDistance, MaximumDistance)
        && InRange(NearClip, MinimumNearClip, MaximumNearClip)
        && InRange(Sensitivity, MinimumSensitivity, MaximumSensitivity);
}

TArray<FString> Boing::Cameras::FactoryIds()
{
    TArray<FString> Ids;
    Ids.Reserve(UE_ARRAY_COUNT(FactoryCameras));
    for (const FFactoryCamera& Entry : FactoryCameras)
        Ids.Add(Entry.Id);
    return Ids;
}

bool Boing::Cameras::Factory(const FString& Id, FString& Name, FBoingCameraProfile& Value)
{
    for (const FFactoryCamera& Entry : FactoryCameras)
    {
        if (Id.Equals(Entry.Id, ESearchCase::CaseSensitive))
        {
            Name = Entry.Name;
            Value = FBoingCameraProfile{};
            Value.Mode = Entry.Mode;
            Value.Angles = Entry.Angles;
            if (Entry.Mode == EBoingCameraMode::Overhead)
                Value.Projection = EBoingCameraProjection::Orthographic;
            if (Entry.Mode == EBoingCameraMode::AutomaticFit)
            {
                Value.Distance = FProfile::MinimumDistance;
                Value.OrthoWidth = FProfile::MinimumDistance;
            }
            return true;
        }
    }
    return false;
}

TSharedRef<FJsonObject> Boing::Cameras::Encode(const FBoingCameraProfile& Value)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("mode"), static_cast<uint8>(Value.Mode));
    Node->SetNumberField(TEXT("projection"), static_cast<uint8>(Value.Projection));
    Node->SetBoolField(TEXT("inspection"), Value.bInspection);
    Node->SetBoolField(TEXT("four_three"), Value.bFourThree);
    Node->SetArrayField(TEXT("position_cm"), Vector(Value.Position));
    Node->SetArrayField(TEXT("angles_deg"), Vector(Value.Angles));
    Node->SetArrayField(TEXT("target_cm"), Vector(Value.Target));
    Node->SetArrayField(TEXT("pan_cm"), Vector(Value.Pan));
    Node->SetNumberField(TEXT("distance_cm"), Value.Distance);
    Node->SetNumberField(TEXT("fov_deg"), Value.FOV);
    Node->SetNumberField(TEXT("ortho_width_cm"), Value.OrthoWidth);
    Node->SetNumberField(TEXT("near_clip_cm"), Value.NearClip);
    Node->SetNumberField(TEXT("sensitivity"), Value.Sensitivity);
    Node->SetStringField(TEXT("follow_id"), LexToString(Value.FollowId));
    return Node;
}

bool Boing::Cameras::Decode(const FJsonObject& Node, FBoingCameraProfile& Value)
{
    FBoingCameraProfile Candidate;
    double Mode, Projection;
    if (Node.Values.Num() != 14 || !Number(Node, TEXT("mode"), Mode)
        || !InRange(Mode, 0, static_cast<uint8>(EBoingCameraMode::Inspection)) || Mode != FMath::FloorToDouble(Mode)
        || !Number(Node, TEXT("projection"), Projection)
        || !InRange(Projection, 0, static_cast<uint8>(EBoingCameraProjection::Orthographic))
        || Projection != FMath::FloorToDouble(Projection)
        || !Boolean(Node, TEXT("inspection"), Candidate.bInspection)
        || !Boolean(Node, TEXT("four_three"), Candidate.bFourThree)
        || !Vector(Node, TEXT("position_cm"), Candidate.Position)
        || !Vector(Node, TEXT("angles_deg"), Candidate.Angles)
        || !Vector(Node, TEXT("target_cm"), Candidate.Target)
        || !Vector(Node, TEXT("pan_cm"), Candidate.Pan)
        || !Number(Node, TEXT("distance_cm"), Candidate.Distance)
        || !Number(Node, TEXT("fov_deg"), Candidate.FOV)
        || !Number(Node, TEXT("ortho_width_cm"), Candidate.OrthoWidth)
        || !Number(Node, TEXT("near_clip_cm"), Candidate.NearClip)
        || !Number(Node, TEXT("sensitivity"), Candidate.Sensitivity)
        || !FollowId(Node, Candidate.FollowId))
        return false;
    Candidate.Mode = static_cast<EBoingCameraMode>(static_cast<uint8>(Mode));
    Candidate.Projection = static_cast<EBoingCameraProjection>(static_cast<uint8>(Projection));
    if (!Candidate.IsValid())
        return false;
    Value = Candidate;
    return true;
}

bool Boing::Cameras::UsesAuthoredView(const FBoingCameraProfile& Profile)
{
    if (Profile.Mode != EBoingCameraMode::Original && Profile.Mode != EBoingCameraMode::Wide)
        return false;
    FBoingCameraProfile Authored;
    Authored.Mode = Profile.Mode;
    Authored.Sensitivity = Profile.Sensitivity;
    return Profile == Authored;
}

TOptional<FMinimalViewInfo> Boing::Cameras::Plan(const FBoingCameraProfile& Profile, const FMinimalViewInfo& Authored,
    const FVector& Room, double MinR, double MaxR, double Aspect, TOptional<FVector> Follow)
{
    if (!Profile.IsValid() || !InRange(Room, FBoingRoomDefinition::MaximumSize)
        || Room.GetMin() < FBoingRoomDefinition::MinimumSize
        || !InRange(MinR, 0, MaxR) || !InRange(MaxR, MinR, Room.GetMin() / 2)
        || !InRange(Aspect, 0.1, 10))
        return {};
    if (UsesAuthoredView(Profile))
        return FrameAuthored(Profile, Authored, Room, MaxR);

    const bool bFollowMode = Profile.Mode == EBoingCameraMode::FollowBall;
    const bool bTracking = bFollowMode && Profile.FollowId != 0 && Follow.IsSet() && !Follow->ContainsNaN();
    const bool bFit = !Profile.bInspection || (bFollowMode && !bTracking);
    const bool bAbsolute = Profile.Mode == EBoingCameraMode::Inspection;
    const FVector RoomCenter(0, 0, Room.Z / 2);
    FMinimalViewInfo View = Authored;
    View.Rotation = FRotator(Profile.Angles.X, Profile.Angles.Y, Profile.Angles.Z);
    const FVector Forward = View.Rotation.Vector();
    const FVector Aim = (bTracking ? *Follow : RoomCenter) + Profile.Target + Profile.Pan;
    View.Location = bAbsolute ? Profile.Position + Profile.Pan : Aim - Forward * Profile.Distance;
    View.AspectRatio = Profile.bFourThree ? 4.f / 3.f : static_cast<float>(Aspect);
    View.bConstrainAspectRatio = true;
    View.FOV = static_cast<float>(Profile.FOV);
    View.DesiredFOV = View.FOV;
    View.PerspectiveNearClipPlane = static_cast<float>(Profile.NearClip);

    if (Profile.Projection == EBoingCameraProjection::Orthographic)
    {
        View.ProjectionMode = ECameraProjectionMode::Orthographic;
        View.bAutoCalculateOrthoPlanes = false;
        View.bUpdateOrthoPlanes = false;
        View.OrthoWidth = static_cast<float>(Profile.OrthoWidth);
        View.OrthoNearClipPlane = static_cast<float>(Profile.NearClip);
        FrameOrthographic(View, Room, MinR, MaxR, bFit);
    }
    else
    {
        View.ProjectionMode = ECameraProjectionMode::Perspective;
        if (bFit)
        {
            // For each signed frustum plane, clearance is affine in radius and each center-box axis.
            // Therefore the two endpoint boxes cover every permitted sphere and center.
            double Retreat = 0;
            for (const double Radius : {MinR, MaxR})
            {
                const auto Need = Boing::RequiredCameraRetreat(View, Corner(Room, Radius, 0),
                    Corner(Room, Radius, 7), Radius);
                if (!Need.IsSet())
                    return {};
                Retreat = FMath::Max(Retreat, *Need);
            }
            View.Location -= Forward * Retreat;
        }
    }
    return View;
}

bool Boing::Cameras::ApplyDrag(FBoingCameraProfile& Profile, double X, double Y, EBoingCameraGesture Gesture)
{
    if (!Profile.IsValid() || !FMath::IsFinite(X) || !FMath::IsFinite(Y) || (X == 0 && Y == 0)
        || Gesture > EBoingCameraGesture::FOV
        || (Y == 0 && (Gesture == EBoingCameraGesture::Dolly || Gesture == EBoingCameraGesture::FOV)))
        return false;
    FBoingCameraProfile Candidate = Profile;
    if (UsesAuthoredView(Candidate))
        Candidate.Mode = EBoingCameraMode::Orbit;
    X = FMath::Clamp(X, -1000.0, 1000.0) * Candidate.Sensitivity;
    Y = FMath::Clamp(Y, -1000.0, 1000.0) * Candidate.Sensitivity;
    const FRotator Rotation(Candidate.Angles.X, Candidate.Angles.Y, Candidate.Angles.Z);
    switch (Gesture)
    {
    case EBoingCameraGesture::Orbit:
        Candidate.Angles.X = FMath::Clamp(Candidate.Angles.X + 0.25 * Y, -90.0, 90.0);
        Candidate.Angles.Y = FRotator::NormalizeAxis(Candidate.Angles.Y + 0.25 * X);
        break;
    case EBoingCameraGesture::Pan:
    {
        const double Span = Candidate.Projection == EBoingCameraProjection::Orthographic
            ? Candidate.OrthoWidth : Candidate.Distance;
        Candidate.Pan = (Candidate.Pan
            + Rotation.RotateVector(FVector(0, -X, Y)) * (Span / 800)).BoundToCube(FProfile::CoordinateLimit);
        break;
    }
    case EBoingCameraGesture::Dolly:
    {
        const double Factor = FMath::Exp(FMath::Clamp(0.012 * Y, -4.0, 4.0));
        if (Candidate.Projection == EBoingCameraProjection::Orthographic)
            Candidate.OrthoWidth = FMath::Clamp(Candidate.OrthoWidth * Factor,
                FProfile::MinimumDistance, FProfile::MaximumDistance);
        else
        {
            const double Distance = FMath::Clamp(Candidate.Distance * Factor,
                FProfile::MinimumDistance, FProfile::MaximumDistance);
            if (Candidate.Mode == EBoingCameraMode::Inspection)
                Candidate.Position = (Candidate.Position + Rotation.Vector() * (Candidate.Distance - Distance))
                    .BoundToCube(FProfile::CoordinateLimit);
            Candidate.Distance = Distance;
        }
        break;
    }
    case EBoingCameraGesture::FOV:
        if (Candidate.Projection == EBoingCameraProjection::Orthographic)
            return false;
        Candidate.FOV = FMath::Clamp(Candidate.FOV + 0.15 * Y, FProfile::MinimumFOV, FProfile::MaximumFOV);
        break;
    }
    if (Candidate == Profile)
        return false;
    Profile = Candidate;
    return true;
}

TStaticArray<bool, 5> Boing::Cameras::OccludedSurfaces(const FVector& CameraPosition, const FVector& Room)
{
    TStaticArray<bool, 5> Result;
    Result[static_cast<int32>(EBoingSurface::Floor)] = CameraPosition.Z < 0;
    Result[static_cast<int32>(EBoingSurface::Ceiling)] = CameraPosition.Z > Room.Z;
    Result[static_cast<int32>(EBoingSurface::Back)] = CameraPosition.Y > Room.Y / 2;
    Result[static_cast<int32>(EBoingSurface::Left)] = CameraPosition.X < -Room.X / 2;
    Result[static_cast<int32>(EBoingSurface::Right)] = CameraPosition.X > Room.X / 2;
    return Result;
}
