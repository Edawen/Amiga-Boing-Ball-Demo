// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Factory alpha.5 themes built from the same reusable records as user demonstrations.
#include "BoingFactoryDemonstrations.h"
#include "BoingPresetLibrary.h"

#include <initializer_list>

namespace
{
/** Use stable IDs shared by the definitions and the components that reference them. */
constexpr TCHAR ClassicCameraId[] = TEXT("factory:classic-camera");
constexpr TCHAR ClassicGridId[] = TEXT("factory:classic-grid");
constexpr TCHAR GarlandRoomId[] = TEXT("factory:garland-room");
constexpr TCHAR GarlandWallsId[] = TEXT("factory:garland-walls");
constexpr TCHAR GarlandFloorId[] = TEXT("factory:garland-floor");
constexpr TCHAR OrnamentsSetId[] = TEXT("factory:ornaments-set");
constexpr TCHAR SpectrumSetId[] = TEXT("factory:spectrum-set");
constexpr TCHAR LaboratorySetId[] = TEXT("factory:laboratory-set");

/** Set instance-specific launch and appearance while reusing the factory Ball definition. */
FBoingBallInstance& AddBall(FBoingBallSet& Set, const TCHAR* Name, double Diameter,
    const FVector& Position, const FVector& Velocity)
{
    const uint64 Id = Set.NextId();
    auto& Ball = Set.Instances.AddDefaulted_GetRef();
    Ball.Id = Id;
    Ball.Name = Name;
    Ball.Diameter = Diameter;
    Ball.Position = Position;
    Ball.Velocity = Velocity;
    return Ball;
}

/** Build the six colors as individual spheres with distinct starting paths. */
void SpectrumBalls(FBoingPresetRecord& Record)
{
    struct FColorBall
    {
        const TCHAR* Name;
        FLinearColor Color;
        FVector Position;
        FVector Velocity;
    };
    const FColorBall Balls[]{
        {TEXT("Red"),    {0.78f, 0.015f, 0.030f}, {-375, -180, 325}, { 290,  130, 540}},
        {TEXT("Orange"), {0.90f, 0.210f, 0.015f}, {-245,  160, 650}, { 180, -230, 320}},
        {TEXT("Yellow"), {0.88f, 0.690f, 0.025f}, { -60, -230, 485}, { 120,  300, 690}},
        {TEXT("Green"),  {0.020f, 0.64f, 0.090f}, {  85,  170, 315}, {-190, -290, 580}},
        {TEXT("Blue"),   {0.025f, 0.21f, 0.850f}, { 260, -140, 670}, {-240,  225, 430}},
        {TEXT("Violet"), {0.40f, 0.025f, 0.670f}, { 400,  145, 465}, {-320, -170, 720}}
    };
    auto& Set = Record.Value.BallSet;
    for (const FColorBall& Entry : Balls)
    {
        auto& Ball = AddBall(Set, Entry.Name, 166.0, Entry.Position, Entry.Velocity);
        FBoingBallMaterial Material;
        Material.Pattern = EBoingBallPattern::Solid;
        Material.Primary = Entry.Color;
        Material.Roughness = 0.43f;
        Ball.EmbeddedMaterial = MoveTemp(Material);
    }
}

/** Start two unequal masses on a shared axis and a third on a crossing path. */
void LaboratoryBalls(FBoingPresetRecord& Record)
{
    auto& Set = Record.Value.BallSet;
    auto& Light = AddBall(Set, TEXT("Light 1 kg"), 140.0, {-360, 0, 520}, {540, 0, 240});
    Light.MassKg = 1.0;
    Light.MaterialId = TEXT("factory:beach-ball");
    auto& Heavy = AddBall(Set, TEXT("Heavy 8 kg"), 250.0, {260, 0, 520}, {-220, 0, 240});
    Heavy.MassKg = 8.0;
    Heavy.MaterialId = TEXT("factory:gold");
    auto& Cross = AddBall(Set, TEXT("Crossing 3 kg"), 190.0, {0, 340, 300}, {80, -560, 390});
    Cross.MassKg = 3.0;
    Cross.MaterialId = TEXT("factory:matte-solid");
}

/** Point at the current factory of every operational category before applying theme choices. */
void Choose(FBoingPresetRecord& Record, std::initializer_list<TPair<const TCHAR*, const TCHAR*>> Overrides)
{
    Record.Links = FBoingPresetLibrary::FactoryLinks();
    for (const auto& Override : Overrides)
        Record.Links.Add(Override.Key, Override.Value);
}

/** One stable identity, its display name, and the function that sets owned values. */
struct FFactoryDefinition
{
    const TCHAR* Category;
    const TCHAR* Id;
    const TCHAR* Name;
    void (*Configure)(FBoingPresetRecord&);
};

const FFactoryDefinition Definitions[]{
    {TEXT("demonstration"), TEXT("factory:classic-amiga"), TEXT("Classic Amiga"), [](FBoingPresetRecord& Record)
    {
        Choose(Record, {
            {TEXT("camera"), ClassicCameraId}, {TEXT("room"), TEXT("factory:classic-room")},
            {TEXT("room-material"), ClassicGridId}, {TEXT("physics"), TEXT("factory:classic-motion")},
            {TEXT("audio"), TEXT("factory:audio-retro")}, {TEXT("rendering"), TEXT("factory:classic-rendering")}
        });
    }},
    {TEXT("demonstration"), TEXT("factory:color-spectrum"), TEXT("Color Spectrum"), [](FBoingPresetRecord& Record)
    {
        Choose(Record, {
            {TEXT("ball-set"), SpectrumSetId}, {TEXT("room"), TEXT("factory:solid-room")},
            {TEXT("room-material"), TEXT("factory:solid-room-material")}, {TEXT("lighting"), TEXT("factory:studio-lighting")},
            {TEXT("camera"), TEXT("factory:auto-camera")}
        });
    }},
    {TEXT("demonstration"), TEXT("factory:christmas-ornaments"), TEXT("Christmas Ornaments"), [](FBoingPresetRecord& Record)
    {
        Choose(Record, {
            {TEXT("ball-set"), OrnamentsSetId}, {TEXT("room"), GarlandRoomId},
            {TEXT("room-material"), GarlandFloorId}, {TEXT("lighting"), TEXT("factory:festive-lighting")},
            {TEXT("physics"), TEXT("factory:ornament-motion")}, {TEXT("audio"), TEXT("factory:audio-bells")},
            {TEXT("camera"), TEXT("factory:auto-camera")}
        });
    }},
    {TEXT("demonstration"), TEXT("factory:metallic-showcase"), TEXT("Metallic Showcase"), [](FBoingPresetRecord& Record)
    {
        Choose(Record, {
            {TEXT("ball-set"), TEXT("factory:metallic-set")}, {TEXT("room"), TEXT("factory:reflective-room")},
            {TEXT("room-material"), TEXT("factory:solid-room-material")}, {TEXT("lighting"), TEXT("factory:studio-lighting")},
            {TEXT("camera"), TEXT("factory:auto-camera")}, {TEXT("audio"), TEXT("factory:audio-metallic")}
        });
    }},
    {TEXT("demonstration"), TEXT("factory:physics-laboratory"), TEXT("Physics Laboratory"), [](FBoingPresetRecord& Record)
    {
        Choose(Record, {
            {TEXT("ball-set"), LaboratorySetId}, {TEXT("physics"), TEXT("factory:laboratory-motion")},
            {TEXT("visualization"), TEXT("factory:visualization-physics-laboratory")}, {TEXT("camera"), TEXT("factory:wide-camera")}
        });
    }},
    {TEXT("ball-set"), SpectrumSetId, TEXT("Spectrum"), SpectrumBalls},
    {TEXT("ball-set"), LaboratorySetId, TEXT("Laboratory Collisions"), LaboratoryBalls},
    {TEXT("room"), TEXT("factory:classic-room"), TEXT("Classic Room"), [](FBoingPresetRecord& Record)
    {
        auto& Room = Record.Value.Room;
        Room.Size = FVector(1360, 760, 1020);
        Room.Materials.Init(ClassicGridId, FBoingRoomDefinition::SurfaceCount);
    }},
    {TEXT("room"), GarlandRoomId, TEXT("Garland Room"), [](FBoingPresetRecord& Record)
    {
        auto& Room = Record.Value.Room;
        Room.Size = FVector(1360, 1280, 1190);
        Room.Materials.Init(GarlandWallsId, FBoingRoomDefinition::SurfaceCount);
        Room.Materials[static_cast<int32>(EBoingSurface::Floor)] = GarlandFloorId;
        Room.RecommendedBallSet = OrnamentsSetId;
    }},
    {TEXT("room-material"), ClassicGridId, TEXT("Classic Grid"), [](FBoingPresetRecord& Record)
    {
        auto& Material = Record.Value.RoomMaterial;
        Material.Primary = {0.46f, 0.43f, 0.55f};
        Material.GridColor = {0.17f, 0.08f, 0.26f};
        Material.GridSpacing = 85.0f;
        Material.GridWidth = 3.0f;
    }},
    {TEXT("room-material"), GarlandWallsId, TEXT("Evergreen Grid"), [](FBoingPresetRecord& Record)
    {
        auto& Material = Record.Value.RoomMaterial;
        Material.Primary = {0.032f, 0.095f, 0.061f};
        Material.GridColor = {0.23f, 0.16f, 0.063f};
        Material.GridSpacing = 85.0f;
        Material.GridWidth = 2.0f;
        Material.Roughness = 0.81f;
    }},
    {TEXT("room-material"), GarlandFloorId, TEXT("Festive Tile"), [](FBoingPresetRecord& Record)
    {
        auto& Material = Record.Value.RoomMaterial;
        Material.Pattern = EBoingRoomPattern::Checkerboard;
        Material.Primary = {0.17f, 0.025f, 0.035f};
        Material.Secondary = {0.11f, 0.16f, 0.13f};
        Material.CellSize = FVector2D(170.0, 170.0);
        Material.Roughness = 0.28f;
        Material.Specular = 0.55f;
        Material.Reflection = 0.65f;
    }},
    {TEXT("physics"), TEXT("factory:classic-motion"), TEXT("Classic Motion"), [](FBoingPresetRecord& Record)
    {
        auto& Physics = Record.Value.Settings.Physics;
        Physics.Gravity = 980.0;
        Physics.Restitution = 0.96;
        Physics.InitialVelocity = {390.0, 0.0, 860.0};
        Physics.AngularVelocity = {0.0, 1.65, 0.0};
    }},
    {TEXT("physics"), TEXT("factory:ornament-motion"), TEXT("Ornament Motion"), [](FBoingPresetRecord& Record)
    {
        auto& Physics = Record.Value.Settings.Physics;
        Physics.Gravity = 850.0;
        Physics.Restitution = 0.88;
    }},
    {TEXT("physics"), TEXT("factory:laboratory-motion"), TEXT("Laboratory Motion"), [](FBoingPresetRecord& Record)
    {
        auto& Physics = Record.Value.Settings.Physics;
        Physics.Restitution = 1.0;
    }},
    {TEXT("audio"), TEXT("factory:classic-audio"), TEXT("Classic Bounce"), [](FBoingPresetRecord& Record)
    {
        Record.Value.Settings.Audio.Spatial = false;
    }},
    {TEXT("audio"), TEXT("factory:ornament-audio"), TEXT("Ornament Bounce"), [](FBoingPresetRecord& Record)
    {
        Record.Value.Settings.Audio.Master = 0.65;
        Record.Value.Settings.Audio.Bounce = 0.45;
    }},
    {TEXT("rendering"), TEXT("factory:classic-rendering"), TEXT("Classic Matte"), [](FBoingPresetRecord& Record)
    {
        Record.Value.Settings.bReflection = false;
    }},
    {TEXT("camera"), ClassicCameraId, TEXT("Classic 4:3 Front"), [](FBoingPresetRecord& Record)
    {
        FString FrontName;
        Boing::Cameras::Factory(TEXT("factory:front-camera"), FrontName, Record.Value.Camera);
        Record.Value.Camera.bFourThree = true;
    }},
    {TEXT("visualization"), TEXT("factory:laboratory-diagnostics"), TEXT("Laboratory Diagnostics"), [](FBoingPresetRecord& Record)
    {
        Record.Value.Settings.bDiagnostics = true;
    }}
};
}

TArray<FString> Boing::Demonstrations::FactoryIds(const FString& Category)
{
    TArray<FString> Ids;
    for (const auto& Definition : Definitions)
        if (Category.Equals(Definition.Category, ESearchCase::CaseSensitive)) Ids.Add(Definition.Id);
    return Ids;
}

bool Boing::Demonstrations::Factory(const FString& Id, FBoingPresetRecord& Out)
{
    for (const auto& Definition : Definitions)
    {
        if (!Id.Equals(Definition.Id, ESearchCase::CaseSensitive)) continue;
        Out = {Id, Definition.Category, Definition.Name, {}, {}};
        Definition.Configure(Out);
        return true;
    }
    return false;
}
