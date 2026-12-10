// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Verify that runtime room transforms and camera fitting agree with the simulation envelope.
#include "BoingCustomScene.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingRuntimeRoomTest, "Boing.Scene.RuntimeRoomGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** A non-square room should place all visible faces on the solver's independent bounds. */
bool FBoingRuntimeRoomTest::RunTest(const FString&)
{
    const FVector Size(1400, 2200, 900);
    const FVector InnerFace[]{
        FVector(0, 0, 50), FVector(0, 0, -50), FVector(0, -50, 0),
        FVector(50, 0, 0), FVector(-50, 0, 0)
    };
    const FVector ExpectedCenters[]{
        FVector(0, 0, 0), FVector(0, 0, 900), FVector(0, 1100, 450),
        FVector(-700, 0, 450), FVector(700, 0, 450)
    };
    const FVector ExpectedDimensions[]{
        FVector(1400, 2200, 2), FVector(1400, 2200, 2), FVector(1400, 2, 900),
        FVector(2, 2200, 900), FVector(2, 2200, 900)
    };
    for (int32 Index = 0; Index < FBoingRoomDefinition::SurfaceCount; ++Index)
    {
        const FTransform Transform = Boing::RoomSurfaceTransform(static_cast<EBoingSurface>(Index), Size);
        TestTrue(FString::Printf(TEXT("Inner face %d lies on its solver plane"), Index),
            Transform.TransformPosition(InnerFace[Index]).Equals(ExpectedCenters[Index], 1e-6));
        TestTrue(FString::Printf(TEXT("Face %d spans the solver dimensions"), Index),
            (Transform.GetScale3D() * 100).Equals(ExpectedDimensions[Index], 1e-6));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingCameraRetreatTest, "Boing.Scene.RuntimeRoomFrustum",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Check all separating frustum planes against the complete sphere envelope. */
bool FBoingCameraRetreatTest::RunTest(const FString&)
{
    FMinimalViewInfo View;
    View.Location = FVector(0, -1000, 500);
    View.Rotation = FRotator(0, 90, 0);
    View.FOV = 65;
    View.AspectRatio = 16.f / 9.f;
    constexpr double Radius = 120;
    const FVector Min(-550, -850, 120);
    const FVector Max(550, 850, 880);
    const auto Retreat = Boing::RequiredCameraRetreat(View, Min, Max, Radius);
    if (!TestTrue(TEXT("A crossing envelope requires positive retreat"), Retreat.IsSet() && *Retreat > 0))
        return false;
    const double TanX = FMath::Tan(FMath::DegreesToRadians(0.5 * View.FOV));
    const double TanY = TanX / View.AspectRatio;
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const FVector Center(Index & 1 ? Max.X : Min.X, Index & 2 ? Max.Y : Min.Y, Index & 4 ? Max.Z : Min.Z);
        const FVector Relative = View.Rotation.UnrotateVector(Center - View.Location) + FVector(*Retreat, 0, 0);
        const double SideDistance = (Relative.X * TanX - FMath::Abs(Relative.Y)) / FMath::Sqrt(1 + TanX * TanX);
        const double VerticalDistance = (Relative.X * TanY - FMath::Abs(Relative.Z)) / FMath::Sqrt(1 + TanY * TanY);
        TestTrue(TEXT("Sphere fits against every perspective plane"),
            SideDistance >= Radius && VerticalDistance >= Radius
            && Relative.X - View.GetFinalPerspectiveNearClipPlane() >= Radius);
    }
    View.AspectRatio = 0;
    TestFalse(TEXT("Degenerate projection is rejected"), Boing::RequiredCameraRetreat(View, Min, Max, Radius).IsSet());
    return true;
}
#endif
