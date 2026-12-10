// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise protected demonstrations and portable composition through the preset library.
#include "BoingPresetLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingFactoryDemonstrationTest, "Boing.Controls.FactoryDemonstrations",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify explicit factory links, valid layouts and room-only application against active positions. */
bool FBoingFactoryDemonstrationTest::RunTest(const FString&)
{
    FBoingPresetLibrary Library;
    const TArray<FString> Expected{TEXT("factory:demonstration"), TEXT("factory:classic-amiga"),
        TEXT("factory:color-spectrum"), TEXT("factory:christmas-ornaments"),
        TEXT("factory:metallic-showcase"), TEXT("factory:physics-laboratory")};
    TestTrue(TEXT("Protected demonstrations are presented in order"),
        Library.FactoryIds(TEXT("demonstration")) == Expected);
    const auto Required = Library.FactoryLinks();
    for (const auto& Id : Expected)
    {
        FBoingPresetRecord Record;
        if (!TestTrue(*FString::Printf(TEXT("Find %s"), *Id), Library.Find(Id, Record))) continue;
        FBoingPresetValue Value;
        TestTrue(*FString::Printf(TEXT("Resolve %s"), *Id), Library.Resolve(Id, Value));
        if (Id != Expected[0])
        {
            TestEqual(TEXT("Complete explicit links"), Record.Links.Num(), Required.Num());
            for (const auto& Entry : Required)
            {
                FBoingPresetRecord Component;
                TestTrue(*Entry.Key, Library.Find(Record.Links.FindRef(Entry.Key), Component)
                    && Component.Category == Entry.Key);
            }
        }
        TestFalse(TEXT("Protected factory cannot be renamed"), Library.Rename(Id, TEXT("Renamed")));
        TestFalse(TEXT("Protected factory cannot be deleted"), Library.Remove(Id));
    }

    FBoingPresetValue Classic, Spectrum;
    if (TestTrue(TEXT("Resolve Classic"), Library.Resolve(Expected[1], Classic)))
    {
        TestTrue(TEXT("Classic has one red-and-white ball in a 4:3 front view"),
            Classic.ResolvedBalls.IsEmpty() && Classic.Material.IsOriginal()
                && Classic.Camera.Mode == EBoingCameraMode::Front && Classic.Camera.bFourThree);
        TestTrue(TEXT("Classic uses a flat depth path and centered audio"),
            Classic.Settings.Physics.InitialVelocity.Y == 0 && !Classic.Settings.Audio.Spatial
                && !Classic.Settings.bReflection);
    }
    if (TestTrue(TEXT("Resolve Color Spectrum"), Library.Resolve(Expected[2], Spectrum)))
    {
        TArray<FLinearColor> Colors;
        for (const auto& Ball : Spectrum.ResolvedBalls)
            if (Ball.Material.Pattern == EBoingBallPattern::Solid) Colors.AddUnique(Ball.Material.Primary);
        TestEqual(TEXT("Six solid spectrum colors"), Colors.Num(), 6);
    }
    FBoingPresetValue Laboratory;
    if (TestTrue(TEXT("Resolve Physics Laboratory"), Library.Resolve(Expected[5], Laboratory)))
    {
        TArray<double> Masses;
        for (const auto& Ball : Laboratory.ResolvedBalls) Masses.AddUnique(Ball.Ball.EffectiveMassKg());
        TestEqual(TEXT("Laboratory gives all three balls different masses"), Masses.Num(), 3);
        TestTrue(TEXT("Laboratory enables diagnostics with elastic restitution"),
            Laboratory.Settings.bDiagnostics && Laboratory.Settings.Physics.Restitution == 1.0);
    }

    FBoingPresetValue Christmas;
    if (!TestTrue(TEXT("Resolve Christmas"), Library.Resolve(Expected[3], Christmas))
        || !TestEqual(TEXT("Six active ornaments"), Christmas.ResolvedBalls.Num(), 6)) return false;
    FBoingPresetValue Studio;
    if (!TestTrue(TEXT("Resolve Metallic Showcase"), Library.Resolve(Expected[4], Studio))
        || !TestEqual(TEXT("Three active metals"), Studio.ResolvedBalls.Num(), 3)) return false;
    Library.Working = Christmas;
    FBoingPresetValue Enlarged;
    TestTrue(TEXT("A compatible room can be loaded alone"), Library.Resolve(TEXT("factory:reflective-room"), Enlarged));
    TestTrue(TEXT("Room selection leaves the active set and placed rows in place"),
        Enlarged.BallSet == Christmas.BallSet && Enlarged.ResolvedBalls == Christmas.ResolvedBalls);

    // The detached presentation's recommendation cannot substitute a new set on room-only load.
    const FVector Position(640, -300, 330);
    Studio.BallSet.Instances[0].Position = Position;
    if (!TestTrue(TEXT("Placed metal fits the larger studio"), Library.PrepareWorking(Studio))) return false;
    Library.Working = Studio;
    FBoingPresetRecord ChristmasRecord;
    if (!TestTrue(TEXT("Find linked Christmas room"), Library.Find(Expected[3], ChristmasRecord))) return false;
    auto Output = Christmas;
    TestFalse(TEXT("A smaller room must reject the incompatible placed metal"),
        Library.Resolve(ChristmasRecord.Links.FindRef(TEXT("room")), Output));
    TestTrue(TEXT("A rejected room leaves the output and active placements intact"),
        Output.Room == Christmas.Room && Output.ResolvedBalls == Christmas.ResolvedBalls
            && Library.Working.ResolvedBalls == Studio.ResolvedBalls);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingChristmasBundleTest, "Boing.Controls.ChristmasBundle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Transfer a linked Christmas copy through a standalone bundle and verify effective values. */
bool FBoingChristmasBundleTest::RunTest(const FString&)
{
    const FString Stem = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    const FString Source = Stem + TEXT("-source.json");
    const FString Target = Stem + TEXT("-target.json");
    const FString Bundle = Stem + TEXT("-christmas.json");
    FBoingPresetLibrary Original, Imported;
    Original.Open(Source, {});
    Imported.Open(Target, {});

    const FString Factory = TEXT("factory:christmas-ornaments");
    const FString Copy = Original.Duplicate(Factory, TEXT("Christmas Bundle"));
    FBoingPresetRecord Protected, Linked;
    FBoingPresetValue Christmas, Restored;
    FBoingImportPreview Preview;
    if (TestTrue(TEXT("Duplicate the protected demonstration"), !Copy.IsEmpty())
        && TestTrue(TEXT("Read protected links"), Original.Find(Factory, Protected))
        && TestTrue(TEXT("Resolve the source demonstration"), Original.Resolve(Copy, Christmas))
        && TestTrue(TEXT("Export the linked Christmas demonstration"), Original.Export(Copy, Bundle))
        && TestTrue(TEXT("Preview on a fresh library"), Imported.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview))
        && TestTrue(TEXT("Import transaction succeeds"), Imported.ApplyImport(Preview, {}))
        && TestTrue(TEXT("Imported demonstration preserves its identity"), Imported.Find(Copy, Linked))
        && TestTrue(TEXT("Resolve the imported demonstration"), Imported.Resolve(Copy, Restored)))
    {
        TestTrue(TEXT("References reuse the protected components"), Linked.Links.OrderIndependentCompareEqual(Protected.Links));
        TestEqual(TEXT("Six distinct ornaments are present"), Restored.ResolvedBalls.Num(), 6);
        TestTrue(TEXT("Stable IDs, sizes, colors and positions survive transfer"), Restored.ResolvedBalls == Christmas.ResolvedBalls);
        TestTrue(TEXT("Room, surfaces and lights survive transfer"),
            Restored.Room == Christmas.Room && Restored.Surfaces == Christmas.Surfaces && Restored.Lighting == Christmas.Lighting);
        TestEqual(TEXT("Playback, audio and rendering survive transfer"), Restored.Settings.Encode(), Christmas.Settings.Encode());
        TestTrue(TEXT("The complete camera profile survives transfer"), Restored.Camera == Christmas.Camera);
        TestTrue(TEXT("Import leaves the current demonstration in place"), Imported.Working.ResolvedBalls.IsEmpty());
    }

    for (const FString& File : {Source, Target, Bundle, Source + TEXT(".bak"), Target + TEXT(".bak")})
        IFileManager::Get().Delete(*File, false, true, true);
    return true;
}
#endif
