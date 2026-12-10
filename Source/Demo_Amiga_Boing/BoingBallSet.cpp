// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Deterministic bounded placement and protected Ball Set examples.
#include "BoingBallSet.h"

namespace
{
/** Test physical overlap; exact contact is a valid starting configuration. */
bool Clears(const FBoingBallDefinition& Ball, const TArray<FBoingResolvedBall>& Others)
{
    return !Others.ContainsByPredicate([&](const FBoingResolvedBall& Other)
    {
        const double Separation = (Ball.Diameter + Other.Ball.Diameter) / 2;
        return FVector::DistSquared(Ball.Position, Other.Ball.Position) < FMath::Square(Separation);
    });
}

/** Hash the seed and identity using unsigned arithmetic with defined wraparound. */
uint64 Mix(uint64 Value)
{
    Value = (Value ^ (Value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    Value = (Value ^ (Value >> 27)) * 0x94d049bb133111ebULL;
    return Value ^ (Value >> 31);
}

/** Place one sphere on a bounded centered lattice, scanning lower levels first. */
bool Place(FBoingResolvedBall& Row, const TArray<FBoingResolvedBall>& Placed, const FVector& Room, uint32 Seed)
{
    auto& Ball = Row.Ball;
    Ball.Position = FVector(0, 0, Room.Z / 2);
    if (!Ball.Fits(Room)) return false;
    // Keep a small clearance to avoid relying on rounding at contact. A capped lattice
    // bounds the work even at the smallest allowed diameter.
    const double Step = Ball.Diameter + 0.01;
    const auto Cells = [Step](double Span) { return FMath::Clamp(FMath::FloorToInt((Span + 0.01) / Step), 1, 32); };
    const int32 XCount = Cells(Room.X), YCount = Cells(Room.Y), ZCount = Cells(Room.Z);
    const int32 PlaneCount = XCount * YCount;
    const uint64 Hash = Mix(Row.Id ^ (static_cast<uint64>(Seed) << 32));
    const int32 Start = static_cast<int32>(Hash % PlaneCount);
    const int32 Direction = (Hash & (1ULL << 48)) ? -1 : 1;
    for (int32 Z = 0; Z < ZCount; ++Z)
    {
        for (int32 Offset = 0; Offset < PlaneCount; ++Offset)
        {
            const int32 Cell = (Start + PlaneCount + Direction * Offset) % PlaneCount;
            Ball.Position = FVector(Step * ((Cell % XCount) - (XCount - 1) / 2.0),
                Step * ((Cell / XCount) - (YCount - 1) / 2.0), Ball.Diameter / 2 + Step * Z);
            if (Ball.Fits(Room) && Clears(Ball, Placed)) return true;
        }
    }
    return false;
}
}

bool FBoingBallInstance::operator==(const FBoingBallInstance& Other) const
{
    return Id == Other.Id && Name.Equals(Other.Name, ESearchCase::CaseSensitive)
        && BallId.Equals(Other.BallId, ESearchCase::CaseSensitive)
        && MaterialId.Equals(Other.MaterialId, ESearchCase::CaseSensitive)
        && AudioId.Equals(Other.AudioId, ESearchCase::CaseSensitive)
        && Diameter == Other.Diameter && MassKg == Other.MassKg && Density == Other.Density
        && Position == Other.Position && Velocity == Other.Velocity && Angles == Other.Angles && Angular == Other.Angular
        && EmbeddedBall == Other.EmbeddedBall && EmbeddedMaterial == Other.EmbeddedMaterial;
}

bool FBoingResolvedBall::operator==(const FBoingResolvedBall& Other) const
{
    return Id == Other.Id && Name.Equals(Other.Name, ESearchCase::CaseSensitive)
        && Ball == Other.Ball && Material == Other.Material;
}

uint64 FBoingBallSet::NextId()
{
    for (const auto& Instance : Instances) LastId = FMath::Max(LastId, Instance.Id);
    return LastId < TNumericLimits<uint64>::Max() ? ++LastId : 0;
}

bool FBoingBallSet::Fits(const TArray<FBoingResolvedBall>& Balls, const FVector& Room)
{
    if (Balls.Num() > MaxBalls) return false;
    TArray<FBoingResolvedBall> Earlier;
    uint64 Last = 0;
    TSet<FString> Names;
    for (const auto& Instance : Balls)
    {
        const FString LowerName = Instance.Name.ToLower();
        if (Instance.Id <= Last || LowerName.IsEmpty() || LowerName.Len() > 80
            || LowerName != LowerName.TrimStartAndEnd() || Names.Contains(LowerName)
            || !Instance.Ball.Fits(Room) || !Instance.Material.IsValid() || !Clears(Instance.Ball, Earlier)) return false;
        for (TCHAR C : Instance.Name)
            if (C < 32 || C == 127) return false;
        Last = Instance.Id;
        Names.Add(LowerName);
        Earlier.Add(Instance);
    }
    return true;
}

bool FBoingBallSet::Layout(TArray<FBoingResolvedBall>& Balls, const FVector& Room) const
{
    if (Placement == EBoingBallPlacement::Manual) return Fits(Balls, Room);
    if (Placement != EBoingBallPlacement::Grid) return false;
    TSet<uint64> Pins;
    for (const auto& Instance : Instances)
        if (Instance.Position.IsSet()) Pins.Add(Instance.Id);
    TArray<FBoingResolvedBall> Placed;
    for (const auto& Ball : Balls)
        if (Pins.Contains(Ball.Id)) Placed.Add(Ball);
    if (!Fits(Placed, Room)) return false;
    for (auto& Ball : Balls)
    {
        if (Pins.Contains(Ball.Id)) continue;
        if (!Place(Ball, Placed, Room, Seed)) return false;
        Placed.Add(Ball);
    }
    return Fits(Balls, Room);
}

void FBoingBallSet::Freeze(const TArray<FBoingResolvedBall>& Balls)
{
    Placement = EBoingBallPlacement::Manual;
    Seed = 0;
    for (auto& Instance : Instances)
    {
        const auto* Resolved = Balls.FindByPredicate([&](const auto& Row) { return Row.Id == Instance.Id; });
        if (!Resolved) continue;
        Instance = {};
        Instance.Id = Resolved->Id;
        Instance.Name = Resolved->Name;
        Instance.BallId.Reset();
        Instance.EmbeddedBall = Resolved->Ball;
        Instance.EmbeddedMaterial = Resolved->Material;
    }
}

const TArray<FString>& Boing::BallSets::FactoryIds()
{
    static const TArray<FString> Ids{TEXT("factory:ball-set"), TEXT("factory:checkerboard-set"),
        TEXT("factory:metallic-set"), TEXT("factory:beach-set"), TEXT("factory:ornaments-set")};
    return Ids;
}

bool Boing::BallSets::Factory(const FString& Id, FString& Name, FBoingBallSet& Set)
{
    const int32 Index = FactoryIds().IndexOfByPredicate([&](const FString& Known) {
        return Id.Equals(Known, ESearchCase::CaseSensitive);
    });
    if (Index == INDEX_NONE) return false;
    static const TCHAR* Names[]{TEXT("Factory Original"), TEXT("Checkerboard"), TEXT("Metallic"), TEXT("Beach"), TEXT("Ornaments")};
    Name = Names[Index];
    Set = {};
    if (Index == 0) return true;

    const int32 Count = Index == 4 ? 6 : 3;
    const TCHAR* Metals[]{TEXT("factory:chrome"), TEXT("factory:gold"), TEXT("factory:silver")};
    const FLinearColor OrnamentColors[]{{0.48f, 0.008f, 0.028f}, {0.008f, 0.36f, 0.08f},
        {0.83f, 0.44f, 0.013f}, {0.035f, 0.20f, 0.74f}, {0.56f, 0.11f, 0.46f}, {0.87f, 0.89f, 0.93f}};
    const FVector Positions[]{{0, -300, 330}, {0, 0, 520}, {0, 300, 350},
        {300, -300, 500}, {300, 0, 260}, {300, 300, 530}};
    for (int32 I = 0; I < Count; ++I)
    {
        auto& Row = Set.Instances.AddDefaulted_GetRef();
        Row.Id = Set.NextId();
        Row.Name = FString::Printf(TEXT("%s %d"), *Name, I + 1);
        Row.Diameter = 160.0 + 20.0 * I;
        Row.Position = Positions[I];
        Row.Velocity = FVector(320 - 110 * I, 340 - 135 * I, 760 + 36 * I);
        Row.Angular = FVector(0.9 + 0.3 * I, 1.7 - 0.3 * I, 0.45 + 0.2 * I);
        if (Index == 2) Row.MaterialId = Metals[I];
        if (Index == 3) Row.MaterialId = TEXT("factory:beach-ball");
        if (Index == 4)
        {
            FString MaterialName;
            FBoingBallMaterial Ornament;
            Boing::BallMaterials::Factory(TEXT("factory:glossy-ornament"), MaterialName, Ornament);
            Ornament.Primary = OrnamentColors[I];
            Row.EmbeddedMaterial = Ornament;
        }
    }
    return true;
}
