// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Test the same measurement lifecycle and report writer used for runtime benchmarks.
#include "BoingBenchmark.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBenchmarkStatisticsTest, "Boing.Benchmark.Statistics",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Known frame times establish interpolated quantiles, elapsed FPS and slow-tail FPS. */
bool FBoingBenchmarkStatisticsTest::RunTest(const FString&)
{
    TArray<FBoingBenchmarkFrame> Samples;
    Samples.Add({10, 3});
    Samples.Add({20});
    Samples.Add({30, 5});
    Samples.Add({40});
    Samples.Add({0, 99});
    const FBoingBenchmarkStatistics Result = FBoingBenchmark::Analyze(Samples);
    TestEqual(TEXT("Invalid frame excluded"), Result.FrameCount, 4);
    TestEqual(TEXT("Elapsed FPS"), Result.AverageFps, 40.0);
    TestEqual(TEXT("Median"), Result.MedianMilliseconds, 25.0);
    TestTrue(TEXT("Interpolated P95"), FMath::IsNearlyEqual(Result.P95Milliseconds, 38.5));
    TestTrue(TEXT("Interpolated P99"), FMath::IsNearlyEqual(Result.P99Milliseconds, 39.7));
    TestEqual(TEXT("Slowest one-percent FPS"), Result.OnePercentLowFps, 25.0);
    TestEqual(TEXT("GPU averages only observed values"), Result.GpuMilliseconds.Get(-1), 4.0);
    TestFalse(TEXT("Unobserved render-thread time unavailable"), Result.RenderMilliseconds.IsSet());
    TestEqual(TEXT("Extended default"), FBoingBenchmark::DefaultSeconds(EBoingBenchmarkProfile::Extended), 300.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingBenchmarkLifecycleTest, "Boing.Benchmark.LifecycleAndReports",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Run a virtual clock through settling, sampling, cancellation and portable exports. */
bool FBoingBenchmarkLifecycleTest::RunTest(const FString&)
{
    FBoingBenchmark Benchmark;
    FString Error;
    TestFalse(TEXT("Reject invalid measurement length"), Benchmark.Start(EBoingBenchmarkProfile::Quick, 0.1, 1, 1, Error));
    TestFalse(TEXT("Reject negative settling"), Benchmark.Start(EBoingBenchmarkProfile::Quick, 1, -1, 1, Error));
    TestTrue(TEXT("Start two trials"), Benchmark.Start(EBoingBenchmarkProfile::Audio, 1, 1, 2, Error));
    TestFalse(TEXT("Cannot restart while active"), Benchmark.Start(EBoingBenchmarkProfile::Quick, 15, 1, 1, Error));
    TestTrue(TEXT("Configuration requested at index zero"), Benchmark.NeedsTrial() && Benchmark.TrialIndex() == 0);
    FBoingBenchmarkTrial Trial;
    Trial.Label = TEXT("A, \"B\"");
    TestTrue(TEXT("Begin trial"), Benchmark.BeginTrial(Trial, 100, {15, 0.125}));
    TestFalse(TEXT("Ignore settling"), Benchmark.Tick(100.25, {18, 0.25}));
    TestFalse(TEXT("Transition to measured window"), Benchmark.Tick(101, {20, 0.5}));
    TestFalse(TEXT("Collect first frame"), Benchmark.Tick(101.5, {23, 0.625}));
    TestTrue(TEXT("Close first trial"), Benchmark.Tick(102, {26, 0.75}));
    if (!TestEqual(TEXT("Retain completed trial"), Benchmark.GetResults().Num(), 1))
    {
        return false;
    }
    const auto& Result = Benchmark.GetResults()[0];
    TestEqual(TEXT("Settling count excluded"), Result.CollisionCount, uint64(6));
    TestEqual(TEXT("Settling dropped time excluded"), Result.DroppedSeconds.Get(-1), 0.25);
    TestEqual(TEXT("Two measured frames"), Result.Statistics.FrameCount, 2);
    TestTrue(TEXT("Indices independent of trial labels"), Benchmark.NeedsTrial() && Benchmark.TrialIndex() == 1);
    FString Output;
    TestFalse(TEXT("Cannot export during run"), Benchmark.Export(FPaths::ProjectSavedDir(), true, Output, Error));
    Benchmark.Cancel();
    TestFalse(TEXT("Cancel ends active phase"), Benchmark.IsActive());
    TestTrue(TEXT("Completed data is still exportable"), Benchmark.IsExportAvailable());

    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), FGuid::NewGuid().ToString());
    FString First;
    FString Second;
    FString Csv;
    TestTrue(TEXT("Write JSON"), Benchmark.Export(Directory, true, First, Error));
    TestTrue(TEXT("Repeat JSON export"), Benchmark.Export(Directory, true, Second, Error));
    TestNotEqual(TEXT("Each report path is unique"), First, Second);
    TestTrue(TEXT("Write CSV"), Benchmark.Export(Directory, false, Csv, Error));
    FString Data;
    TSharedPtr<FJsonObject> Object;
    TestTrue(TEXT("JSON present"), FFileHelper::LoadFileToString(Data, *First));
    TestTrue(TEXT("JSON parse"), FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data), Object));
    if (Object.IsValid())
    {
        TestEqual(TEXT("Aborted report records cancellation"), Object->GetStringField(TEXT("status")), FString(TEXT("cancelled")));
        TestEqual(TEXT("Expected profile"), Object->GetStringField(TEXT("profile")), FString(TEXT("Audio comparison")));
        const auto& ParsedTrial = Object->GetArrayField(TEXT("trials"))[0]->AsObject();
        TestTrue(TEXT("Automatic internal scale is unavailable as a numeric measurement"),
            ParsedTrial->TryGetField(TEXT("screen_percentage"))->IsNull());
    }
    TestTrue(TEXT("CSV present"), FFileHelper::LoadFileToString(Data, *Csv));
    TestTrue(TEXT("CSV labels escaped"), Data.Contains(TEXT("\"A, \"\"B\"\"\"")));
    TestFalse(TEXT("Reject a file masquerading as directory"), Benchmark.Export(First, true, Output, Error));
    Benchmark.Fail(TEXT("Restoration failed"));
    TestTrue(TEXT("Restoration failure remains visible after cancellation"), Benchmark.Status().ToString().StartsWith(TEXT("Restoration failed")));
    TestTrue(TEXT("Restoration failure preserves completed results"), Benchmark.IsExportAvailable());
    IFileManager::Get().DeleteDirectory(*Directory, false, true);
    return true;
}
#endif
