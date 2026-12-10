// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise reusable camera data and framing against the actual projection planes.
#include "BoingCameraProfile.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingCameraProfileDataTest, "Boing.Camera.ProfileData",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Protect factory lookup, exact stable IDs, and transactional profile decoding. */
bool FBoingCameraProfileDataTest::RunTest(const FString&)
{
    const auto Ids = Boing::Cameras::FactoryIds();
    TestEqual(TEXT("Eight envelope-safe factory cameras"), Ids.Num(), 8);
    for (const FString& Id : Ids)
    {
        FString Name;
        FBoingCameraProfile Value;
        TestTrue(TEXT("Factory camera resolves"), Boing::Cameras::Factory(Id, Name, Value));
        TestTrue(TEXT("Factory camera is valid and safe"), Value.IsValid() && !Value.bInspection);
    }
    FBoingCameraProfile Source;
    Source.Mode = EBoingCameraMode::FollowBall;
    Source.bInspection = true;
    Source.FollowId = 18446744073709551615ull;
    Source.Pan = FVector(4, 5, 6);
    Source.Angles = FVector(-15, 95, 1);
    const auto Node = Boing::Cameras::Encode(Source);
    FBoingCameraProfile Decoded;
    TestTrue(TEXT("Full unsigned ID and profile survive round trip"),
        Boing::Cameras::Decode(*Node, Decoded) && Decoded == Source);
    Node->SetStringField(TEXT("follow_id"), TEXT("18446744073709551616"));
    TestFalse(TEXT("Overflowing ID is rejected"), Boing::Cameras::Decode(*Node, Decoded));
    TestTrue(TEXT("Failed decode preserves destination"), Decoded == Source);
    Node->SetStringField(TEXT("follow_id"), TEXT("8"));
    Node->SetStringField(TEXT("fov_deg"), TEXT("45"));
    TestFalse(TEXT("Lens setting requires a JSON number"), Boing::Cameras::Decode(*Node, Decoded));
    Source.bInspection = false;
    TestFalse(TEXT("Follow is an inspection mode"), Source.IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingCameraEnvelopeTest, "Boing.Camera.Envelope",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Test tangent-sphere clearance against independent plane equations at both radius limits. */
bool FBoingCameraEnvelopeTest::RunTest(const FString&)
{
    FBoingCameraProfile Profile;
    Profile.Mode = EBoingCameraMode::Orbit;
    Profile.Angles = FVector(-34, 116, 13);
    Profile.Distance = 10;
    Profile.OrthoWidth = 10;
    Profile.Pan = FVector(80, 60, 40);
    const FVector Room(400, 2600, 5000);
    for (const auto Projection : {EBoingCameraProjection::Perspective, EBoingCameraProjection::Orthographic})
    {
        Profile.Projection = Projection;
        for (const double Aspect : {3.0 / 4.0, 4.0 / 3.0, 16.0 / 9.0, 21.0 / 9.0})
        {
            const auto View = Boing::Cameras::Plan(Profile, FMinimalViewInfo{}, Room, 15, 190, Aspect);
            if (!TestTrue(TEXT("Valid asymmetric room yields a view"), View.IsSet()))
                return false;
            const double TanX = FMath::Tan(FMath::DegreesToRadians(0.5 * View->FOV));
            const double TanY = TanX / View->AspectRatio;
            for (const double Radius : {15.0, 100.0, 190.0})
            {
                for (int32 Corner = 0; Corner < 8; ++Corner)
                {
                    const FVector Center((Corner & 1 ? 1 : -1) * (Room.X / 2 - Radius),
                        (Corner & 2 ? 1 : -1) * (Room.Y / 2 - Radius), Corner & 4 ? Room.Z - Radius : Radius);
                    const FVector P = View->Rotation.UnrotateVector(Center - View->Location);
                    if (Projection == EBoingCameraProjection::Perspective)
                    {
                        TestTrue(TEXT("Perspective sphere clears all planes"),
                            P.X * TanX - FMath::Abs(P.Y) >= Radius * FMath::Sqrt(1 + TanX * TanX)
                            && P.X * TanY - FMath::Abs(P.Z) >= Radius * FMath::Sqrt(1 + TanY * TanY)
                            && P.X >= View->GetFinalPerspectiveNearClipPlane() + Radius);
                    }
                    else
                    {
                        TestTrue(TEXT("Orthographic sphere clears all planes"),
                            FMath::Abs(P.Y) + Radius <= View->OrthoWidth / 2
                            && FMath::Abs(P.Z) + Radius <= View->OrthoWidth / (2 * View->AspectRatio)
                            && P.X - Radius >= View->OrthoNearClipPlane && P.X + Radius <= View->OrthoFarClipPlane);
                    }
                }
            }
        }
    }
    Profile.bFourThree = true;
    const auto Classic = Boing::Cameras::Plan(Profile, FMinimalViewInfo{}, Room, 15, 190, 16.0 / 9.0);
    TestTrue(TEXT("4:3 request constrains a widescreen viewport"),
        Classic.IsSet() && Classic->bConstrainAspectRatio && Classic->AspectRatio == 4.f / 3.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingCameraFollowTest, "Boing.Camera.FollowAndGestures",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Confirm stable follow shifts the view without changing its orientation, and missing targets frame the room. */
bool FBoingCameraFollowTest::RunTest(const FString&)
{
    FBoingCameraProfile Follow;
    Follow.Mode = EBoingCameraMode::FollowBall;
    Follow.bInspection = true;
    Follow.FollowId = 27;
    Follow.Distance = 350;
    const FVector Room(1200);
    const FMinimalViewInfo Authored;
    const auto A = Boing::Cameras::Plan(Follow, Authored, Room, 75, 150, 1.5, FVector(0, 0, 300));
    const auto B = Boing::Cameras::Plan(Follow, Authored, Room, 75, 150, 1.5, FVector(10, 20, 330));
    const auto Missing = Boing::Cameras::Plan(Follow, Authored, Room, 75, 150, 1.5);
    if (!TestTrue(TEXT("Follow and fallback views resolve"), A.IsSet() && B.IsSet() && Missing.IsSet()))
        return false;
    TestTrue(TEXT("View translates by the tracked ball displacement"),
        (B->Location - A->Location).Equals(FVector(10, 20, 30), 1e-6) && A->Rotation.Equals(B->Rotation));
    TestTrue(TEXT("Missing target frames the room at a greater distance"),
        FVector::Dist(Missing->Location, FVector(0, 0, Room.Z / 2)) > Follow.Distance);
    const auto Start = Follow;
    TestTrue(TEXT("Orbit accepts pointer deltas"), Boing::Cameras::ApplyDrag(Follow, 20, -12, EBoingCameraGesture::Orbit));
    TestTrue(TEXT("Orbit changes angles without switching tracked ID"),
        Follow.Angles != Start.Angles && Follow.FollowId == Start.FollowId);
    TestTrue(TEXT("Dolly changes distance"), Boing::Cameras::ApplyDrag(Follow, 0, -20, EBoingCameraGesture::Dolly)
        && Follow.Distance < Start.Distance);
    return true;
}
#endif
