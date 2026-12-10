// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise scene values independently of the runtime actor and preset store.
#include "BoingSceneDefinition.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingRoomDefinitionTest, "Boing.Scene.RoomDefinition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingRoomMaterialTest, "Boing.Scene.MaterialPattern",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingLightingDefinitionTest, "Boing.Scene.LightingDefinition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Factory rooms resolve five independent assignments and preserve an optional recommendation. */
bool FBoingRoomDefinitionTest::RunTest(const FString&)
{
    using namespace Boing::SceneDefinitions;
    for (const auto& Id : FactoryIds(TEXT("room")))
    {
        FBoingRoomDefinition Room, Decoded;
        FString Name;
        if (!TestTrue(TEXT("Resolve immutable room definition"), FactoryRoom(Id, Name, Room))) return false;
        TestTrue(TEXT("Factory room supports five surfaces"), Room.IsValid());
        TestTrue(TEXT("Factory room survives JSON round trip"), DecodeRoom(*EncodeRoom(Room), Decoded) && Room == Decoded);
    }

    FBoingRoomDefinition Room;
    FString Name;
    if (!TestTrue(TEXT("Resolve checkered room"), FactoryRoom(TEXT("factory:checkered-room"), Name, Room))) return false;
    TestEqual(TEXT("Checkered floor references its named appearance"), Room.Materials[0], FString(TEXT("factory:red-white-room-material")));
    Room.Materials[3] = TEXT("factory:solid-room-material");
    Room.RecommendedBallSet = TEXT("factory:ornaments-set");
    Room.Size = FVector(1100, 1500, 1200);
    FBoingRoomDefinition Decoded;
    TestTrue(TEXT("Rectangular room preserves local assignments and a recommendation independently"),
        DecodeRoom(*EncodeRoom(Room), Decoded) && Decoded == Room);
    Room.Materials.Pop();
    TestFalse(TEXT("Room rejects a missing side assignment"), Room.IsValid());
    Room.Materials.AddDefaulted();
    Room.Size.Y = -1000;
    TestFalse(TEXT("Room rejects inverted bounds"), Room.IsValid());
    TArray<FBoingRoomMaterial> Surfaces;
    if (TestTrue(TEXT("Reflective room resolves the embedded floor treatment"),
        FactoryRoomOverrides(TEXT("factory:reflective-room"), Surfaces)))
    {
        TestEqual(TEXT("Every surface gets an independently embedded value"), Surfaces.Num(), SurfaceCount);
        if (Surfaces.Num() == SurfaceCount)
        {
            TestTrue(TEXT("Reflection is material-controlled on the reflective floor"), Surfaces[0].Reflection > 0.5f);
            TestEqual(TEXT("Floor reflection does not affect the ceiling"), Surfaces[1].Reflection, 0.0f);
        }
    }
    return true;
}

/** Rectangular checker cells alternate in fixed world dimensions on every tangent plane. */
bool FBoingRoomMaterialTest::RunTest(const FString&)
{
    using namespace Boing::SceneDefinitions;
    for (const auto& Id : FactoryIds(TEXT("room-material")))
    {
        FBoingRoomMaterial Material, Decoded;
        FString Name;
        TestTrue(TEXT("Every protected surface value round trips"),
            FactoryMaterial(Id, Name, Material) && DecodeRoomMaterial(*EncodeRoomMaterial(Material), Decoded)
            && Material == Decoded);
    }

    FBoingRoomMaterial Check;
    Check.Pattern = EBoingRoomPattern::Checkerboard;
    Check.CellSize = FVector2D(60, 120);
    TestFalse(TEXT("Origin cell is primary"), Check.IsSecondaryCell(FVector2D(30, 60)));
    TestTrue(TEXT("Horizontal neighbor uses physical cell width"), Check.IsSecondaryCell(FVector2D(90, 60)));
    TestTrue(TEXT("Vertical neighbor uses physical cell height"), Check.IsSecondaryCell(FVector2D(30, 180)));
    TestFalse(TEXT("Diagonal neighbor returns to primary"), Check.IsSecondaryCell(FVector2D(90, 180)));
    TestTrue(TEXT("Negative coordinates preserve parity"), Check.IsSecondaryCell(FVector2D(-30, 60)));
    TestTrue(TEXT("24-meter back-wall movement leaves XZ coordinates fixed"),
        SurfaceCoordinates(EBoingSurface::Back, FVector(90, 1300, 60))
            == SurfaceCoordinates(EBoingSurface::Back, FVector(90, -1100, 60)));
    TestTrue(TEXT("Side walls preserve vertical and depth spacing"),
        SurfaceCoordinates(EBoingSurface::Right, FVector(900, 90, 180)) == FVector2D(90, 180));
    TestTrue(TEXT("Floor and ceiling share horizontal alignment"),
        SurfaceCoordinates(EBoingSurface::Floor, FVector(90, 180, 0))
            == SurfaceCoordinates(EBoingSurface::Ceiling, FVector(90, 180, 2000)));
    const auto Malformed = EncodeRoomMaterial(Check);
    Malformed->SetStringField(TEXT("metallic"), TEXT("0"));
    FBoingRoomMaterial Decoded;
    TestFalse(TEXT("JSON rejects numeric strings and leaves the destination alone"),
        DecodeRoomMaterial(*Malformed, Decoded));
    TestTrue(TEXT("Failed material decode preserves the previous value"), Decoded == FBoingRoomMaterial{});
    Check.GridWidth = Check.GridSpacing;
    TestFalse(TEXT("Grid rejects a full-period stroke"), Check.IsValid());
    return true;
}

/** Serialize a full arrangement and reject invalid resource, identity and cone bounds. */
bool FBoingLightingDefinitionTest::RunTest(const FString&)
{
    using namespace Boing::SceneDefinitions;
    for (const auto& Id : FactoryIds(TEXT("lighting")))
    {
        FBoingLighting Lighting, Decoded;
        FString Name;
        TestTrue(TEXT("Every protected light arrangement round trips"),
            FactoryLighting(Id, Name, Lighting) && DecodeLighting(*EncodeLighting(Lighting), Decoded)
                && Lighting == Decoded);
    }

    FBoingLighting Lighting;
    Lighting.bAuthored = false;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        auto& Light = Lighting.Lights.AddDefaulted_GetRef();
        Light.Id = 10 + Index;
        Light.Name = FString::Printf(TEXT("Light %d"), Index);
        Light.Type = static_cast<EBoingLightType>(Index);
        Light.Intensity = Light.Type == EBoingLightType::Sky ? 0.65f : 100;
        Light.Position = FVector(200, -300, 850);
        Light.Angles = FVector(-35, 90, 0);
        Light.bEnabled = Index != 1;
        Light.bCastShadows = Index == 2;
        Light.bUseTemperature = Index == 3;
        Light.Temperature = 3900;
        Light.Color = FLinearColor(1, 0.5f, 0.1f);
    }
    FBoingLighting Decoded;
    if (!TestTrue(TEXT("Mixed enabled and disabled lights preserve type, photometry and pose"),
        DecodeLighting(*EncodeLighting(Lighting), Decoded) && Lighting == Decoded)) return false;
    Decoded.Lights[0].Name.ToLowerInline();
    TestFalse(TEXT("A case-only light rename remains visible to transaction comparison"), Lighting == Decoded);

    auto Invalid = Lighting;
    Invalid.Lights[1].Id = Invalid.Lights[0].Id;
    TestFalse(TEXT("Duplicate light identity is rejected"), Invalid.IsValid());
    Invalid = Lighting;
    Invalid.Lights[0].Type = EBoingLightType::Sky;
    Invalid.Lights[0].Intensity = 1;
    TestFalse(TEXT("Competing skylights are rejected"), Invalid.IsValid());
    Invalid = Lighting;
    Invalid.Lights[1].InnerConeAngle = 60;
    Invalid.Lights[1].OuterConeAngle = 30;
    TestFalse(TEXT("Inverted spot cone is rejected even when disabled"), Invalid.IsValid());
    Invalid = Lighting;
    for (int32 Index = Invalid.Lights.Num(); Index <= FBoingLighting::MaxLights; ++Index)
    {
        auto& Light = Invalid.Lights.AddDefaulted_GetRef();
        Light.Id = 10 + Index;
        Light.Name = FString::Printf(TEXT("Light %d"), Index);
    }
    TestFalse(TEXT("Light array exceeding runtime budget is rejected"), Invalid.IsValid());
    return true;
}
#endif
