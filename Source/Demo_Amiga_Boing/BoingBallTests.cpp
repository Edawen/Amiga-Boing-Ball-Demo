// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Production structural validation and portable single-ball library behavior.
#include "BoingPresetLibrary.h"
#include "BoingLegacyPresetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBallDefinitionTest, "Boing.Controls.BallDefinition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Compare the real ball validation with the production solver's radius and reset behavior. */
bool FBoingBallDefinitionTest::RunTest(const FString&)
{
    constexpr double Room = 1219.2;
    FBoingBallDefinition Ball;
    TestTrue(TEXT("Factory fits"), Ball.Fits(FVector(Room)));
    Ball.Diameter = 200;
    Ball.Position = FVector(509.6, -509.6, 100);
    TestTrue(TEXT("Tangency is allowed on either side and at the floor"), Ball.Fits(FVector(Room)));
    Ball.Position.Z -= 0.001;
    TestFalse(TEXT("Placement through floor is invalid"), Ball.Fits(FVector(Room)));
    Ball.Position.Z = 100;
    Ball.Diameter = 9.99;
    TestFalse(TEXT("Below minimum diameter"), Ball.Fits(FVector(Room)));
    Ball.Diameter = 600.01;
    TestFalse(TEXT("Above maximum diameter"), Ball.Fits(FVector(Room)));
    Ball.Diameter = std::numeric_limits<double>::infinity();
    TestFalse(TEXT("Infinite diameter"), Ball.Fits(FVector(Room)));
    Ball.Diameter = 200;
    Ball.MassKg = std::numeric_limits<double>::quiet_NaN();
    TestFalse(TEXT("Non-finite mass"), Ball.Fits(FVector(Room)));
    Ball.MassKg = 4;
    TestEqual(TEXT("Direct mass"), Ball.EffectiveMassKg(), 4.);
    Ball.bUseDensity = true;
    TestTrue(TEXT("Mass of one-metre radius sphere in kg"),
        FMath::IsNearlyEqual(Ball.EffectiveMassKg(), 4188.79020478639, 1e-9));
    Ball.Position.X = 0;
    Boing::Playback Playback;
    Boing::Parameters Scene{{Room, Room, Room}, Ball.Diameter / 2, 980, {0, 0, 100}, {}, 1, {}};
    Boing::PhysicsOptions Options;
    Options.InitialVelocity = {};
    TestTrue(TEXT("Valid variable-radius reset"), Playback.Reset(Scene, Options));
    TestEqual(TEXT("Floor offset equals radius"), Playback.GetBounds().Min.Z, 100.);
    TestEqual(TEXT("Side offset equals radius"), Playback.GetBounds().Max.X, 509.6);
    TestTrue(TEXT("One runtime playback step"), Playback.Advance(1. / 120));
    Scene.Radius = 75;
    Scene.StartPosition.Z = 75;
    TestTrue(TEXT("Safe structural reset"), Playback.Reset(Scene, Options));
    TestEqual(TEXT("Elapsed time reset"), Playback.GetState().Seconds, 0.);
    TestEqual(TEXT("Updated contact bound"), Playback.GetBounds().Min.Z, 75.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBallLibraryTest, "Boing.Controls.BallLibrary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise v1 migration and v2 dependency behavior through actual saved JSON documents. */
bool FBoingBallLibraryTest::RunTest(const FString&)
{
    const FString Stem = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    const FString Main = Stem + TEXT(".json");
    const FString Target = Stem + TEXT(".target");
    const FString Bundle = Stem + TEXT(".bundle.json");
    const FBoingDemoSettings Settings;
    const auto LegacyValue = [](const FBoingDemoSettings& Value) {
        TSharedPtr<FJsonObject> Preferences;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Value.Encode()), Preferences);
        Boing::TestFixtures::RemoveScreenshotBinding(*Preferences);
        const auto Entry = MakeShared<FJsonObject>();
        Entry->SetBoolField(TEXT("wide"), false);
        Entry->SetObjectField(TEXT("settings"), Preferences);
        FString Text;
        FJsonSerializer::Serialize(Entry, TJsonWriterFactory<>::Create(&Text));
        return Text;
    };
    const FString V1 = TEXT("{\"version\":1,\"format\":\"library\",\"defaults\":{},\"records\":[],\"working\":")
        + LegacyValue(Settings) + TEXT("}");
    TestTrue(TEXT("Write alpha.1 document"), FFileHelper::SaveStringToFile(V1, *Main));
    FBoingPresetLibrary A, B;
    A.Open(Main, {});
    TestTrue(TEXT("Version 1 restores original material"), A.Working.Material.IsOriginal());
    TestEqual(TEXT("Version 1 restores authored diameter"), A.Working.Ball.Diameter, 243.84);

    const FString LegacyPath = Stem + TEXT(".legacy-linked");
    auto LegacyPhysics = Settings;
    LegacyPhysics.Physics.InitialVelocity = {777, 220, 1200};
    const FString LegacyId = TEXT("9d6ae8c8826844fea1ad8f220d7ebd0e");
    const FString PhysicsId = TEXT("9d6ae8c8826844fea1ad8f220d7ebd0f");
    const FString LegacyLinked = TEXT("{\"version\":1,\"format\":\"library\",\"defaults\":{},\"working\":")
        + LegacyValue(Settings)
        + TEXT(",\"records\":[{\"id\":\"") + PhysicsId + TEXT("\",\"category\":\"physics\",\"name\":\"Legacy Physics\",\"value\":")
        + LegacyValue(LegacyPhysics)
        + TEXT(",\"links\":{}},{\"id\":\"") + LegacyId + TEXT("\",\"category\":\"demonstration\",\"name\":\"Legacy Demo\",\"value\":")
        + LegacyValue(Settings)
        + TEXT(",\"links\":{\"physics\":\"") + PhysicsId + TEXT("\",\"camera\":\"factory:camera\",")
        + TEXT("\"rendering\":\"factory:rendering\",\"audio\":\"factory:audio\",\"visualization\":\"factory:visualization\"}}]}");
    TestTrue(TEXT("Write linked alpha.1 document"), FFileHelper::SaveStringToFile(LegacyLinked, *LegacyPath));
    FBoingPresetLibrary Migrated;
    FBoingPresetValue LegacyResolved;
    Migrated.Open(LegacyPath, {});
    TestTrue(TEXT("Resolve migrated link"), Migrated.Resolve(LegacyId, LegacyResolved));
    TestEqual(TEXT("Legacy physics still supplies velocity"), LegacyResolved.Settings.Physics.InitialVelocity.X, 777.);
    TestTrue(TEXT("Migrated appearance is authored checkerboard"), LegacyResolved.Material.IsOriginal());

    const auto FactoryMaterials = FBoingPresetLibrary::FactoryIds(TEXT("ball-material"));
    TestEqual(TEXT("Seven protected surfaces"), FactoryMaterials.Num(), 7);
    for (const auto& Id : FactoryMaterials)
    {
        FBoingPresetRecord Record;
        TestTrue(TEXT("Protected material resolves"), A.Find(Id, Record));
        TestTrue(TEXT("Factory surface valid"), Record.Value.Material.IsValid());
        TestFalse(TEXT("Protected material update rejected"), A.Update(Id, true));
        TestFalse(TEXT("Protected material removal rejected"), A.Remove(Id));
        TestFalse(TEXT("Protected material rename rejected"), A.Rename(Id, TEXT("Other"), true));
    }
    const FString Material = A.Duplicate(TEXT("factory:beach-ball"), TEXT("Custom Beach"));
    FBoingPresetValue Value;
    TestTrue(TEXT("Load duplicated beach material"), A.Resolve(Material, Value));
    Value.Material.Panels[0] = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("BA2FC7")));
    Value.Material.CapDegrees = 16;
    Value.Ball.Diameter = 155;
    Value.Ball.Position.Z = 260;
    TestTrue(TEXT("Apply custom colors and structural values"), A.SaveWorking(Value));
    TestTrue(TEXT("Reject unsaved material reference"), A.Create(TEXT("ball"), TEXT("Mismatch")).IsEmpty());
    TestTrue(TEXT("Update named material with colors"), A.Update(Material, false));
    const FString Ball = A.Create(TEXT("ball"), TEXT("Studio Ball"));
    if (!TestFalse(TEXT("Create custom ball"), Ball.IsEmpty())) return false;
    TestFalse(TEXT("Cannot delete material used by a ball"), A.Remove(Material));
    TestTrue(TEXT("Select differing user default"), A.SetDefault(TEXT("ball-material"), TEXT("factory:chrome")));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("ball")] = Ball;
    Links[TEXT("ball-material")] = Material;
    const FString Demo = A.Create(TEXT("demonstration"), TEXT("Studio"), Links);
    TestFalse(TEXT("Create explicitly linked demonstration"), Demo.IsEmpty());
    const FString Snapshot = A.Duplicate(Demo, TEXT("Frozen"));
    TestTrue(TEXT("Freeze resolved ball and material"), A.MakeIndependent(Snapshot));
    TestTrue(TEXT("Export ball material closure"), A.Export(Ball, Bundle));

    B.Open(Target, {});
    FBoingImportPreview Preview;
    TestTrue(TEXT("Preview complete two-record closure"), B.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview));
    TestEqual(TEXT("Ball and material included"), Preview.IncomingCount, 2);
    TestTrue(TEXT("Import entire closure"), B.ApplyImport(Preview, {}));
    TestTrue(TEXT("Round-trip named ball"), B.Resolve(Ball, Value));
    TestEqual(TEXT("Round-trip diameter"), Value.Ball.Diameter, 155.);
    TestEqual(TEXT("Round-trip custom panel"), Value.Material.Panels[0].ToFColorSRGB().ToHex(), FString(TEXT("BA2FC7FF")));
    TestTrue(TEXT("Plan a conflicting import"), B.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview));
    TMap<FString, EBoingConflictChoice> Copy;
    for (const auto& Conflict : Preview.Conflicts) Copy.Add(Conflict.IncomingId, EBoingConflictChoice::ImportAsNew);
    TestTrue(TEXT("Copy both conflicted dependencies"), B.ApplyImport(Preview, Copy));
    const auto* NewBall = B.Records.FindByPredicate([&](const auto& Row) { return Row.Category == TEXT("ball") && Row.Id != Ball; });
    if (TestNotNull(TEXT("Copied ball exists"), NewBall))
        TestNotEqual(TEXT("Copied ball refers to copied material"), NewBall->Value.Ball.MaterialId, Material);

    TestTrue(TEXT("Resolve original linked ball"), A.Resolve(Demo, Value));
    TestEqual(TEXT("Retained material ID bypasses user default"), Value.Ball.MaterialId, Material);
    Value.Material.CapDegrees = 8;
    TestTrue(TEXT("Apply alternate cap"), A.SaveWorking(Value));
    TestFalse(TEXT("Shared material requires confirmation"), A.Update(Material, false));
    TestTrue(TEXT("Confirmed shared edit"), A.Update(Material, true));
    TestTrue(TEXT("Linked demo sees new cap"), A.Resolve(Demo, Value));
    TestEqual(TEXT("Updated cap"), Value.Material.CapDegrees, 8.f);
    TestTrue(TEXT("Snapshot resolves without material reference"), A.Resolve(Snapshot, Value));
    TestEqual(TEXT("Snapshot cap frozen"), Value.Material.CapDegrees, 16.f);
    TestTrue(TEXT("Snapshot is independent"), Value.Ball.MaterialId.IsEmpty());
    Value.Material.Longitude = 11;
    TestFalse(TEXT("Odd checker width rejected"), A.SaveWorking(Value));
    Value.Material.Longitude = 12;
    Value.Material.Roughness = std::numeric_limits<float>::infinity();
    TestFalse(TEXT("Invalid renderer parameter rejected"), A.SaveWorking(Value));
    TestTrue(TEXT("Damage primary for backup recovery"), FFileHelper::SaveStringToFile(TEXT("{bad"), *Main));
    FBoingPresetLibrary Recovered;
    Recovered.Open(Main, {});
    TestTrue(TEXT("Valid v2 backup retains custom ball"), Recovered.Resolve(Ball, Value));
    for (const auto& File : {Main, Target, Bundle, LegacyPath, Main + TEXT(".bak"), Target + TEXT(".bak")})
        IFileManager::Get().Delete(*File, false, true, true);
    return true;
}
#endif
