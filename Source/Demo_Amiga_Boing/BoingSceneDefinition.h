// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Validated room, surface and lighting values shared by the scene and preset store.
#pragma once

#include "CoreMinimal.h"

class FJsonObject;

/** Stable indices of the five visible room surfaces. The camera-facing side is open. */
enum class EBoingSurface : uint8 { Floor, Ceiling, Back, Left, Right };

/** World-aligned surface patterns shared with the room material shader. */
enum class EBoingRoomPattern : uint8 { OriginalGrid, Checkerboard, Solid };

/** Linear colors and physical dimensions for the procedural room surface. */
struct FBoingRoomMaterial
{
    EBoingRoomPattern Pattern = EBoingRoomPattern::OriginalGrid;
    FVector2D CellSize{60.96, 60.96}; // Centimeters along the two tangential axes.
    FLinearColor Primary{0.78f, 0.78f, 0.78f};
    FLinearColor Secondary{0.15f, 0.15f, 0.15f};
    FLinearColor GridColor{0.15f, 0.15f, 0.15f};
    float GridSpacing = 60.96f;
    float GridWidth = 4.63296f; // Full stroke width in centimeters.
    bool bGridOverlay = false;
    float Metallic = 0;
    float Roughness = 0.95f;
    float Specular = 0.08f;
    float Reflection = 0; // Strength of the custom floor reflection.

    /** Validate visible and inactive settings before rendering or persistence. */
    bool IsValid() const;
    /** Evaluate checker parity in physical surface coordinates, before edge antialiasing. */
    bool IsSecondaryCell(const FVector2D& Position) const;
    /** Compare exact stored values, including inactive settings. */
    bool operator==(const FBoingRoomMaterial&) const = default;
};

/** Centered XY room with floor at Z = 0 and five independently assigned surfaces. */
struct FBoingRoomDefinition
{
    static constexpr int32 SurfaceCount = 5;
    static constexpr double MinimumSize = 400;
    static constexpr double MaximumSize = 5000;

    FVector Size{1219.2}; // X width, Y depth, Z height in centimeters.
    TArray<FString> Materials{FString(), FString(), FString(), FString(), FString()};
    FString RecommendedBallSet;

    /** Validate dimensions and assignment shape; the preset store checks target categories. */
    bool IsValid() const;
    /** Compare geometry and case-sensitive preset identities. */
    bool operator==(const FBoingRoomDefinition& Other) const;
};

/** Supported light component families and their stable serialized order. */
enum class EBoingLightType : uint8 { Point, Spot, Rect, Directional, Sky };

/** One editable runtime light with its own stable identity within an arrangement. */
struct FBoingLight
{
    int32 Id = 0;
    FString Name;
    EBoingLightType Type = EBoingLightType::Point;
    bool bEnabled = true;
    bool bCastShadows = true;
    FVector Position{0, 0, 800}; // Centimeters in the centered room frame.
    FVector Angles{-45, 0, 0}; // Pitch, yaw and roll in degrees.
    FLinearColor Color = FLinearColor::White;
    bool bUseTemperature = false;
    float Temperature = 6500; // Kelvin.
    float Intensity = 2500; // Lumens for local lights, lux for Directional, multiplier for Sky.
    float AttenuationRadius = 2000; // Local light range in centimeters.
    float SourceRadius = 30; // Point or spot emitter radius in centimeters.
    float SourceWidth = 300; // Rect emitter width in centimeters.
    float SourceHeight = 240; // Rect emitter height in centimeters.
    float InnerConeAngle = 20; // Spot half-angles in degrees.
    float OuterConeAngle = 45;

    /** Validate individual light identity, finite pose and photometric limits. */
    bool IsValid() const;
    /** Compare independently stored light values, including the name's display case. */
    bool operator==(const FBoingLight& Other) const;
};

/** Authored scene lighting or an ordered replacement with bounded runtime allocation. */
struct FBoingLighting
{
    static constexpr int32 MaxLights = 8;

    bool bAuthored = true;
    TArray<FBoingLight> Lights;

    /** Reject duplicate IDs, excess lights and more than one skylight. */
    bool IsValid() const;
    /** Compare arrangement mode and each identified light. */
    bool operator==(const FBoingLighting&) const = default;
};

namespace Boing::SceneDefinitions
{
inline constexpr int32 SurfaceCount = FBoingRoomDefinition::SurfaceCount;

/** Project a world position onto the two tangential axes of the selected surface. */
FVector2D SurfaceCoordinates(EBoingSurface Surface, const FVector& Position);

/** List factory IDs for room, room-material, or lighting in display order. */
const TArray<FString>& FactoryIds(const FString& Category);
/** Read one factory room, including any named material and recommended Ball Set references. */
bool FactoryRoom(const FString& Id, FString& Name, FBoingRoomDefinition& Value);
/** Return the embedded surface treatments used when a factory room has an empty assignment. */
bool FactoryRoomOverrides(const FString& Id, TArray<FBoingRoomMaterial>& Surfaces);
/** Read one factory room material by stable ID. */
bool FactoryMaterial(const FString& Id, FString& Name, FBoingRoomMaterial& Value);
/** Read one factory lighting arrangement by stable ID. */
bool FactoryLighting(const FString& Id, FString& Name, FBoingLighting& Value);

/** Serialize each complete validated scene value, including inactive controls. */
TSharedRef<FJsonObject> EncodeRoom(const FBoingRoomDefinition& Value);
TSharedRef<FJsonObject> EncodeRoomMaterial(const FBoingRoomMaterial& Value);
TSharedRef<FJsonObject> EncodeLighting(const FBoingLighting& Value);
/** Decode a complete scene value transactionally and reject malformed or invalid fields. */
bool DecodeRoom(const FJsonObject& Node, FBoingRoomDefinition& Value);
bool DecodeRoomMaterial(const FJsonObject& Node, FBoingRoomMaterial& Value);
bool DecodeLighting(const FJsonObject& Node, FBoingLighting& Value);
}
