// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
/** Alpha.4 library tests exercise named room dependencies and whole-scene application. */
#include "BoingPresetLibrary.h"
#include "BoingLegacyPresetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingRoomLibraryTest, "Boing.Controls.RoomLibrary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise active placements, graph closure, snapshot content and migration through the public library. */
bool FBoingRoomLibraryTest::RunTest(const FString&)
{
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Automation") / FGuid::NewGuid().ToString();
    FBoingPresetLibrary Library;
    Library.Open(Path + TEXT(".json"), {});
    FBoingPresetValue Resolved;
    if (!TestTrue(TEXT("Checkered factory room resolves"), Library.Resolve(TEXT("factory:checkered-room"), Resolved))) return false;
    TestTrue(TEXT("Named checkered surfaces resolve"), Resolved.Surfaces[0].Pattern == EBoingRoomPattern::Checkerboard);
    TestTrue(TEXT("Studio factory lighting resolves"), Library.Resolve(TEXT("factory:studio-lighting"), Resolved));
    TestEqual(TEXT("Studio lighting carries three hardware emitters"), Resolved.Lighting.Lights.Num(), 3);
    TestFalse(TEXT("Original lighting is protected"), Library.Remove(TEXT("factory:lighting")));

    FBoingPresetValue Work = Library.Working;
    Work.RoomMaterial.Pattern = EBoingRoomPattern::Solid;
    Work.RoomMaterial.Primary = FLinearColor::Blue;
    if (!TestTrue(TEXT("Save working room material"), Library.SaveWorking(Work))) return false;
    const FString Material = Library.Create(TEXT("room-material"), TEXT("Blue Check"));
    if (!TestFalse(TEXT("Save named room material"), Material.IsEmpty())) return false;
    Work = Library.Working;
    Work.Room.Size = FVector(1700, 1400, 1350);
    Work.Room.Materials[2] = Material;
    Work.Room.RecommendedBallSet = TEXT("factory:metallic-set");
    if (!TestTrue(TEXT("Apply the shared material to Back only"), Library.SaveWorking(Work))) return false;
    TestTrue(TEXT("Floor keeps its own color"), Library.Working.Surfaces[0].Primary != FLinearColor::Blue);
    TestTrue(TEXT("Back uses its reusable color"), Library.Working.Surfaces[2].Primary == FLinearColor::Blue);
    const FString Room = Library.Create(TEXT("room"), TEXT("Auditable Room"));
    if (!TestFalse(TEXT("Create named Room"), Room.IsEmpty())) return false;
    TestFalse(TEXT("Cannot remove referenced Material"), Library.Remove(Material));
    const FString Snapshot = Library.Create(TEXT("demonstration"), TEXT("Frozen Room"));
    if (!TestFalse(TEXT("Create independent snapshot"), Snapshot.IsEmpty())) return false;
    auto Links = FBoingPresetLibrary::FactoryLinks();
    Links[TEXT("room")] = Room;
    Links[TEXT("room-material")] = Material;
    const FString Linked = Library.Create(TEXT("demonstration"), TEXT("Linked Scene"), Links);
    if (!TestFalse(TEXT("Create linked demonstration"), Linked.IsEmpty())) return false;

    Work = Library.Working;
    Work.RoomMaterial.Primary = FLinearColor::Green;
    TestTrue(TEXT("Edit working material"), Library.SaveWorking(Work));
    TestFalse(TEXT("Shared update requires approval"), Library.Update(Material, false));
    TestTrue(TEXT("Approved update modifies only the named value"), Library.Update(Material, true));
    TestTrue(TEXT("Resolve linked scene"), Library.Resolve(Linked, Resolved));
    TestTrue(TEXT("Linked scene observes new color"), Resolved.Surfaces[2].Primary == FLinearColor::Green);
    TestTrue(TEXT("Resolve independent snapshot"), Library.Resolve(Snapshot, Resolved));
    TestTrue(TEXT("Snapshot preserves exact prior color"), Resolved.Surfaces[2].Primary == FLinearColor::Blue);
    TestTrue(TEXT("Snapshot has no surface links"), Resolved.Room.Materials[2].IsEmpty());

    Work = Library.Working;
    Work.Ball.Position = FVector(660, 0, 430);
    TestTrue(TEXT("Larger room permits a center outside original limits"), Library.SaveWorking(Work));
    Work.Room.Size.X = 1000;
    TestFalse(TEXT("Shrinking around a ball outside the inset is rejected"), Library.SaveWorking(Work));
    TestTrue(TEXT("Rejected change preserves room size"), Library.Working.Room.Size == FVector(1700, 1400, 1350));
    const FString Portable = Path + TEXT("-room-bundle.json");
    if (!TestTrue(TEXT("Export complete Room and custom material"), Library.Export(Room, Portable))) return false;
    FBoingPresetLibrary Destination;
    Destination.Open(Path + TEXT("-destination.json"), {});
    FBoingImportPreview Preview;
    if (!TestTrue(TEXT("Preview validates transitive transfer"),
        Destination.PreviewImport(Portable, EBoingImportMode::Bundle, Preview))) return false;
    TestTrue(TEXT("Commit complete dependency transfer"), Destination.ApplyImport(Preview, {}));
    TestTrue(TEXT("Imported material resolves"), Destination.Resolve(Room, Resolved));
    TestTrue(TEXT("Room load retains selected empty/default Ball Set"), Resolved.BallSet.Instances.IsEmpty());

    FBoingPresetLibrary Reloaded;
    Reloaded.Open(Path + TEXT(".json"), {});
    TestEqual(TEXT("Persistence decodes centers beyond the original bounds"), Reloaded.Working.Ball.Position.X, 660.0);

    const FString OldPath = Path + TEXT("-v3.json");
    const FString OldSource = Path + TEXT("-legacy-source.json");
    FBoingPresetLibrary Legacy;
    Legacy.Open(OldSource, {});
    const FString LegacySet = Legacy.Duplicate(TEXT("factory:metallic-set"), TEXT("Old set"));
    TestFalse(TEXT("Create legacy example with stable identity"), LegacySet.IsEmpty());
    TestTrue(TEXT("Assign the legacy default by ID"), Legacy.SetDefault(TEXT("ball-set"), LegacySet));
    FString Text;
    TSharedPtr<FJsonObject> Old;
    if (!FFileHelper::LoadFileToString(Text, *OldSource)
        || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Old)) return false;
    Old->SetNumberField(TEXT("version"), 3);
    Old->RemoveField(TEXT("screensaver"));
    auto StripScene = [](FJsonObject& Value) {
        Boing::TestFixtures::RemoveDisplay(Value);
        for (const TCHAR* Key : {TEXT("room"), TEXT("room_material"), TEXT("lighting"), TEXT("surfaces"), TEXT("camera"), TEXT("audio_profile"), TEXT("visualization")})
            Value.RemoveField(Key);
    };
    StripScene(*Old->GetObjectField(TEXT("working")));
    for (const auto& Row : Old->GetArrayField(TEXT("records")))
        StripScene(*Row->AsObject()->GetObjectField(TEXT("value")));
    if (!FJsonSerializer::Serialize(Old.ToSharedRef(), TJsonWriterFactory<>::Create(&Text))
        || !FFileHelper::SaveStringToFile(Text, *OldPath)) return false;
    FBoingPresetLibrary Migrated;
    Migrated.Open(OldPath, {});
    TestEqual(TEXT("Migrated Ball Set default retains its identity"), Migrated.DefaultId(TEXT("ball-set")), LegacySet);
    TestTrue(TEXT("Migrated working scene is exactly authored"), Migrated.Working.Room.Size == FVector(1219.2)
        && Migrated.Working.Lighting.bAuthored);
    return true;
}
#endif
