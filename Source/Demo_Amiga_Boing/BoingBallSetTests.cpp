// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Verify ordered placement and preset transactions through the production interfaces.
#include "BoingPresetLibrary.h"
#include "BoingLegacyPresetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBallSetTest, "Boing.Controls.BallSets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBallSetPortableTest, "Boing.Controls.BallSetPortable",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
/** Move a generated pre-Ball Set library back to the exact alpha.2 document shape. */
bool WriteAlpha2(const FString& Source, const FString& Destination, FString& Written)
{
    FString Text;
    TSharedPtr<FJsonObject> Document;
    if (!FFileHelper::LoadFileToString(Text, *Source)
        || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Document)) return false;
    Document->SetNumberField(TEXT("version"), 2);
    Document->RemoveField(TEXT("screensaver"));
    const auto& Working = Document->GetObjectField(TEXT("working"));
    Boing::TestFixtures::RemoveDisplay(*Working);
    for (const TCHAR* Field : {TEXT("room"), TEXT("room_material"), TEXT("lighting"), TEXT("surfaces"), TEXT("camera"), TEXT("audio_profile"), TEXT("visualization")})
        Working->RemoveField(Field);
    Working->RemoveField(TEXT("ball_set"));
    Working->RemoveField(TEXT("resolved_balls"));
    for (const auto& Row : Document->GetArrayField(TEXT("records")))
    {
        const auto& Record = Row->AsObject();
        Boing::TestFixtures::RemoveDisplay(*Record->GetObjectField(TEXT("value")));
        for (const TCHAR* Field : {TEXT("ball_set"), TEXT("room"), TEXT("room_material"), TEXT("lighting"), TEXT("surfaces"), TEXT("camera"), TEXT("audio_profile"), TEXT("visualization")})
            Record->GetObjectField(TEXT("value"))->RemoveField(Field);
        for (const TCHAR* Field : {TEXT("ball-set"), TEXT("room"), TEXT("room-material"), TEXT("lighting"), TEXT("display")})
            Record->GetObjectField(TEXT("links"))->RemoveField(Field);
    }
    return FJsonSerializer::Serialize(Document.ToSharedRef(), TJsonWriterFactory<>::Create(&Written))
        && FFileHelper::SaveStringToFile(Written, *Destination);
}
}

/** Verify solver order, independent snapshots and whole-set validation. */
bool FBoingBallSetTest::RunTest(const FString&)
{
    const FString Stem = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    const FString Source = Stem + TEXT("-source.json");
    const FString Target = Stem + TEXT("-target.json");
    const FString Bundle = Stem + TEXT("-bundle.json");
    FBoingPresetLibrary Library;
    Library.Open(Source, {});
    for (const auto& Id : FBoingPresetLibrary::FactoryIds(TEXT("ball-set")))
    {
        FBoingPresetValue Factory;
        TestTrue(TEXT("Every protected Ball Set resolves"), Library.Resolve(Id, Factory));
        TestEqual(TEXT("Only Factory Original uses the original single-ball path"), Factory.ResolvedBalls.IsEmpty(),
            Id == FBoingPresetLibrary::FactoryId(TEXT("ball-set")));
        TestFalse(TEXT("Factory example cannot be updated"), Library.Update(Id, true));
    }
    auto Working = Library.Working;
    Working.BallSet.Placement = EBoingBallPlacement::Grid;
    Working.BallSet.Seed = 631;
    for (int32 Index = 0; Index < FBoingBallSet::MaxBalls; ++Index)
    {
        FBoingBallInstance& Instance = Working.BallSet.Instances.AddDefaulted_GetRef();
        Instance.Id = Working.BallSet.NextId();
        Instance.Name = FString::Printf(TEXT("Sphere %d"), Index + 1);
        Instance.Diameter = 90;
    }
    if (!TestTrue(TEXT("Resolve 64 small spheres"), Library.PrepareWorking(Working))) return false;
    const auto Ordered = Working.ResolvedBalls;
    Working.BallSet.Instances.Swap(0, Working.BallSet.Instances.Num() - 1);
    TestTrue(TEXT("Resolve reordered display"), Library.PrepareWorking(Working));
    TestTrue(TEXT("Rendering and solver rows retain identity and placement"), Ordered == Working.ResolvedBalls);
    TestTrue(TEXT("Save complete set"), Library.SaveWorking(Working));
    const FString Set = Library.Create(TEXT("ball-set"), TEXT("Personal set"));
    TestFalse(TEXT("Create reusable Ball Set"), Set.IsEmpty());
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("ball-set")] = Set;
    const FString Demo = Library.Create(TEXT("demonstration"), TEXT("Personal demo"), Links);
    TestFalse(TEXT("Create linked demo using Ball Set"), Demo.IsEmpty());
    TestTrue(TEXT("Set is a dependency"), Library.Dependents(Set).Contains(TEXT("Personal demo")));
    TestTrue(TEXT("Freeze linked demonstration"), Library.MakeIndependent(Demo));
    TestTrue(TEXT("Snapshot no longer depends on the set"), Library.Dependents(Set).IsEmpty());
    TestTrue(TEXT("Export snapshot"), Library.Export(Demo, Bundle));
    FBoingPresetLibrary Imported;
    Imported.Open(Target, {});
    FBoingImportPreview Preview;
    TestTrue(TEXT("Preview independent bundle"), Imported.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview));
    TestEqual(TEXT("Snapshot closure contains one demonstration"), Preview.IncomingCount, 1);
    TestTrue(TEXT("Import independent bundle"), Imported.ApplyImport(Preview, {}));
    FBoingPresetValue Resolved;
    TestTrue(TEXT("Resolve imported snapshot"), Imported.Resolve(Demo, Resolved));
    TestTrue(TEXT("Snapshot retains every resolved sphere"), Resolved.ResolvedBalls == Ordered);

    auto Overlapping = Working;
    Overlapping.BallSet.Instances[0].Position = FVector(0, 0, 200);
    Overlapping.BallSet.Instances[1].Position = FVector(0, 0, 200);
    TestFalse(TEXT("Reject pinned overlapping rows transactionally"), Library.SaveWorking(Overlapping));
    TestTrue(TEXT("Failed edit leaves previous working state"), Library.Working.ResolvedBalls == Ordered);
    auto Renamed = Working;
    Renamed.BallSet.Instances[0].Name = Renamed.BallSet.Instances[0].Name.ToLower();
    TestTrue(TEXT("A case-only instance rename remains an applicable edit"), Library.PrepareWorking(Renamed));
    TestTrue(TEXT("Resolved rows retain exact display case"),
        Renamed.ResolvedBalls.Last().Name.Equals(TEXT("sphere 64"), ESearchCase::CaseSensitive));
    auto DuplicateId = Working;
    DuplicateId.BallSet.Instances[0].Id = DuplicateId.BallSet.Instances[1].Id;
    TestFalse(TEXT("Reject duplicate instance identity"), Library.PrepareWorking(DuplicateId));
    auto OverLimit = Working;
    auto& Extra = OverLimit.BallSet.Instances.AddDefaulted_GetRef();
    Extra.Id = OverLimit.BallSet.NextId();
    Extra.Name = TEXT("One too many");
    TestFalse(TEXT("Reject an instance beyond the ceiling"), Library.PrepareWorking(OverLimit));
    for (const FString& Path : {Source, Target, Bundle, Source + TEXT(".bak"), Target + TEXT(".bak")})
        IFileManager::Get().Delete(*Path, false, true, true);
    return true;
}

/** Exercise migration and dependency remapping through local and portable documents. */
bool FBoingBallSetPortableTest::RunTest(const FString&)
{
    const FString Stem = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    const FString Source = Stem + TEXT("-source.json");
    const FString Legacy = Stem + TEXT("-alpha2.json");
    const FString Target = Stem + TEXT("-target.json");
    const FString Bundle = Stem + TEXT("-bundle.json");
    FBoingPresetLibrary Library;
    Library.Open(Source, {});
    auto Working = Library.Working;
    Working.Material.Roughness = 0.21f;
    TestTrue(TEXT("Stage custom material"), Library.SaveWorking(Working));
    const FString Material = Library.Create(TEXT("ball-material"), TEXT("Studio surface"));
    TestTrue(TEXT("Resolve named material into working"), Library.Resolve(Material, Working));
    TestTrue(TEXT("Apply named working material"), Library.SaveWorking(Working));
    const FString Ball = Library.Create(TEXT("ball"), TEXT("Studio sphere"));
    TestTrue(TEXT("Resolve named Ball into working"), Library.Resolve(Ball, Working));
    TestTrue(TEXT("Apply named Ball"), Library.SaveWorking(Working));
    TestTrue(TEXT("Set legacy named default"), Library.SetDefault(TEXT("ball"), Ball));
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("ball")] = Ball;
    Links[TEXT("ball-material")] = Material;
    const FString LegacyDemo = Library.Create(TEXT("demonstration"), TEXT("Studio legacy"), Links);
    FString LegacyBytes;
    if (!TestTrue(TEXT("Write alpha.2 fixture"), WriteAlpha2(Source, Legacy, LegacyBytes))) return false;

    FBoingPresetLibrary Migrated;
    Migrated.Open(Legacy, {});
    TestEqual(TEXT("Migration retains named Ball default"), Migrated.DefaultId(TEXT("ball")), Ball);
    FBoingPresetRecord Record;
    TestTrue(TEXT("Migration retains linked demonstration identity"), Migrated.Find(LegacyDemo, Record));
    TestEqual(TEXT("Migration supplies the original set link"), Record.Links.FindRef(TEXT("ball-set")),
        FBoingPresetLibrary::FactoryId(TEXT("ball-set")));
    FBoingPresetValue Resolved;
    TestTrue(TEXT("Migrated link resolves"), Migrated.Resolve(LegacyDemo, Resolved));
    TestEqual(TEXT("Migration retains named appearance"), Resolved.Material.Roughness, 0.21f);
    TestTrue(TEXT("Migration retains single-ball path"), Resolved.ResolvedBalls.IsEmpty());
    FString Readback;
    TestTrue(TEXT("Read unopened-for-save alpha.2 primary"), FFileHelper::LoadFileToString(Readback, *Legacy));
    TestEqual(TEXT("Opening alpha.2 leaves the primary intact"), Readback, LegacyBytes);
    TestTrue(TEXT("Next save upgrades migrated library"), Migrated.SaveWorking(Migrated.Working));
    TestTrue(TEXT("Read migration backup"), FFileHelper::LoadFileToString(Readback, *(Legacy + TEXT(".bak"))));
    TestEqual(TEXT("Upgrade backs up exact alpha.2 bytes"), Readback, LegacyBytes);

    for (int32 Index = 0; Index < 2; ++Index)
    {
        auto& Instance = Working.BallSet.Instances.AddDefaulted_GetRef();
        Instance.Id = Working.BallSet.NextId();
        Instance.Name = FString::Printf(TEXT("Studio %d"), Index + 1);
        Instance.BallId = Ball;
        if (Index == 1) Instance.MaterialId = Material;
        Instance.Position = FVector(0, Index == 0 ? -250 : 250, 400);
    }
    TestTrue(TEXT("Apply manually positioned named Balls"), Library.SaveWorking(Working));
    const FString Set = Library.Create(TEXT("ball-set"), TEXT("Studio pair"));
    Links[TEXT("ball-set")] = Set;
    const FString Demo = Library.Create(TEXT("demonstration"), TEXT("Studio pair demo"), Links);
    TestTrue(TEXT("Transitive dependency reports linked demonstration"),
        Library.Dependents(Material).Contains(TEXT("Studio pair demo")));
    TestTrue(TEXT("Export transitive Ball Set bundle"), Library.Export(Demo, Bundle));
    const auto AppliedRows = Library.Working.ResolvedBalls;
    auto SurfaceEdit = Library.Working;
    SurfaceEdit.Material.Roughness = 0.36f;
    TestTrue(TEXT("Stage an updated appearance"), Library.SaveWorking(SurfaceEdit));
    TestTrue(TEXT("Explicit update changes the shared material"), Library.Update(Material, true));
    FBoingPresetLibrary Reopened;
    Reopened.Open(Source, {});
    TestTrue(TEXT("Reopening retains the last applied rows"), Reopened.Working.ResolvedBalls == AppliedRows);
    TestTrue(TEXT("Reloading the named set resolves edited dependencies"), Reopened.Resolve(Set, Resolved));
    if (TestEqual(TEXT("Reloaded set has two rows"), Resolved.ResolvedBalls.Num(), 2))
        TestEqual(TEXT("Reload uses new named material"), Resolved.ResolvedBalls[0].Material.Roughness, 0.36f);

    FBoingPresetLibrary Imported;
    Imported.Open(Target, {});
    const FString LocalMaterial = Imported.Create(TEXT("ball-material"), TEXT("Studio surface"));
    FBoingImportPreview Preview;
    TestTrue(TEXT("Preview linked Ball Set bundle"), Imported.PreviewImport(Bundle, EBoingImportMode::Bundle, Preview));
    TestEqual(TEXT("Custom closure contains material, ball, set and demonstration"), Preview.IncomingCount, 4);
    TestTrue(TEXT("Resolve incoming material conflict"), Imported.ApplyImport(Preview, {{Material, EBoingConflictChoice::KeepExisting}}));
    TestTrue(TEXT("Imported linked set resolves"), Imported.Resolve(Demo, Resolved));
    if (TestEqual(TEXT("Two rows resolved"), Resolved.ResolvedBalls.Num(), 2))
    {
        TestEqual(TEXT("Inherited material follows remapped Ball dependency"), Resolved.ResolvedBalls[0].Material.Roughness, 0.58f);
        TestEqual(TEXT("Explicit row material follows remapped identity"), Resolved.ResolvedBalls[1].Material.Roughness, 0.58f);
    }
    TestTrue(TEXT("Imported set record remains editable"), Imported.Find(Set, Record));
    if (TestEqual(TEXT("Imported set has two instances"), Record.Value.BallSet.Instances.Num(), 2))
        TestEqual(TEXT("Explicit reference remapped in the stored instance"), Record.Value.BallSet.Instances[1].MaterialId, LocalMaterial);
    auto Larger = Imported.Working;
    Larger.Ball.Diameter = 600;
    TestTrue(TEXT("Stage a larger single Ball"), Imported.SaveWorking(Larger));
    TestFalse(TEXT("Shared update that would overlap named Ball Set is transactional"), Imported.Update(Ball, true));
    TestTrue(TEXT("Previously accepted linked set still resolves"), Imported.Resolve(Demo, Resolved));

    for (const FString& Path : {Source, Legacy, Target, Bundle, Source + TEXT(".bak"), Legacy + TEXT(".bak"), Target + TEXT(".bak")})
        IFileManager::Get().Delete(*Path, false, true, true);
    return true;
}
#endif
