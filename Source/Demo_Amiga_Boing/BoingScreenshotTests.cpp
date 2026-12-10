// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise the production filename generator and the transactional PNG writer.
#include "BoingScreenshot.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingScreenshotOutputTest, "Boing.Controls.ScreenshotOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** A disk transaction validates actual PNG bytes and protects previous output. */
bool FBoingScreenshotOutputTest::RunTest(const FString&)
{
    const FDateTime Time(2026, 12, 9, 12, 34, 56, 789);
    const FGuid Id(1, 2, 3, 4);
    const FString Stem = Boing::Screenshot::MakeStem(Time, TEXT("../Christmas / Ornaments"), Id);
    const FString Plain = Boing::Screenshot::MakeStem(Time, FString(), Id);
    TestTrue(TEXT("UTC names include milliseconds"), Stem.Contains(TEXT("20261209T123456789Z")));
    TestTrue(TEXT("A selected demo becomes a safe filename token"), Stem.Contains(TEXT("-Christmas-Ornaments-")));
    TestFalse(TEXT("A name cannot introduce path traversal"), Stem.Contains(TEXT("/")) || Stem.Contains(TEXT("..")));
    TestFalse(TEXT("The demo token can be omitted"), Plain.Contains(TEXT("Christmas")));
    TestNotEqual(TEXT("Identical timestamps have independent names"), Plain,
        Boing::Screenshot::MakeStem(Time, FString(), FGuid(1, 2, 3, 5)));

    const FString Root = FPaths::ProjectSavedDir() / TEXT("Automation");
    IFileManager& Files = IFileManager::Get();
    Files.MakeDirectory(*Root, true);
    const FString Image = Root / (Stem + TEXT("-") + FGuid::NewGuid().ToString() + TEXT(".png"));
    const FString Sidecar = FPaths::ChangeExtension(Image, TEXT("json"));
    FString Error;
    const TArray<FColor> Pixels = {FColor::Black, FColor::Red, FColor::Green, FColor::Blue};

    TestFalse(TEXT("Invalid buffer extent is rejected"), Boing::Screenshot::Write(
        Image, FIntPoint(4, 4), Pixels, TOptional<FString>(), Error));
    TestFalse(TEXT("Rejected capture leaves no final PNG"), Files.FileExists(*Image));
    const FString FixtureMetadata = TEXT("{\"width\":2,\"height\":2}");
    TestTrue(TEXT("A valid capture produces a verified PNG and its sidecar"),
        Boing::Screenshot::Write(Image, FIntPoint(2, 2), Pixels, TOptional<FString>(FixtureMetadata), Error));
    TestTrue(TEXT("Verified PNG exists"), Files.FileSize(*Image) > 8);
    FString Metadata;
    TestTrue(TEXT("Metadata is readable"), FFileHelper::LoadFileToString(Metadata, *Sidecar));
    TestEqual(TEXT("Metadata matches the supplied JSON"), Metadata, FixtureMetadata);
    TArray<uint8> Before, After;
    FFileHelper::LoadFileToArray(Before, *Image);
    TestFalse(TEXT("A file cannot silently be overwritten"), Boing::Screenshot::Write(
        Image, FIntPoint(2, 2), Pixels, TOptional<FString>(), Error));
    FFileHelper::LoadFileToArray(After, *Image);
    TestTrue(TEXT("Previous output bytes survive rejection"), Before == After);
    TestFalse(TEXT("A file cannot be used as the destination directory"), Boing::Screenshot::Write(
        Image / TEXT("invalid.png"), FIntPoint(2, 2), Pixels, TOptional<FString>(), Error));

    Files.Delete(*Image, false, false, true);
    Files.Delete(*Sidecar, false, false, true);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingScreenshotCoordinationTest, "Boing.Controls.ScreenshotCoordination",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify that a competing request is preserved, even when cancelling or destroying our idle service. */
bool FBoingScreenshotCoordinationTest::RunTest(const FString&)
{
    if (!TestFalse(TEXT("Automation begins without an outside screenshot request"), FScreenshotRequest::IsScreenshotRequested()))
        return false;

    if (!TestNotNull(TEXT("The editor engine is available"), GEngine)) return false;
    UGameViewportClient* NoViewport = NewObject<UGameViewportClient>(GEngine);
    FString Error;
    FBoingScreenshot Capture;
    TestFalse(TEXT("An idle service does not advertise feedback"), Capture.HasRecentFeedback());
    TestFalse(TEXT("No renderable viewport is rejected"), Capture.Request(*NoViewport, {}, TEXT("Modern Original"), 0, Error));
    TestTrue(TEXT("Failure goes back to the caller"), Error.Contains(TEXT("live game viewport")));
    TestFalse(TEXT("Invalid request leaves no pending service"), Capture.IsPending());
    TestTrue(TEXT("Recent failure is visible outside the panel"), Capture.HasRecentFeedback());

    const bool bPreviousScreenMessages = GAreScreenMessagesEnabled;
    FScreenshotRequest::RequestScreenshot(TEXT("Boing-Screenshot-Coordination-Test.png"), true, false);
    const FString ForeignFilename = FScreenshotRequest::GetFilename();
    ON_SCOPE_EXIT
    {
        FScreenshotRequest::Reset();
        GAreScreenMessagesEnabled = bPreviousScreenMessages;
    };

    TestFalse(TEXT("An existing engine request is rejected without replacing it"),
        Capture.Request(*NoViewport, {}, TEXT("Modern Original"), 0, Error));
    TestTrue(TEXT("Rejection identifies the conflict"), Error.Contains(TEXT("already in progress")));
    Capture.Cancel();
    TestTrue(TEXT("Cancellation leaves the foreign request queued"), FScreenshotRequest::IsScreenshotRequested());
    TestEqual(TEXT("Foreign request keeps its identity"), FScreenshotRequest::GetFilename(), ForeignFilename);
    return true;
}
#endif
