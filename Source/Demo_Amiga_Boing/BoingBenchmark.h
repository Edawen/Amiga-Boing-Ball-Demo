// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// World-local runtime benchmark measurement, statistics and portable reports.
#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"

/** Runtime benchmark configuration. The world owns trial-specific scene changes. */
enum class EBoingBenchmarkProfile : uint8
{
    Quick, Standard, Extended, MultiBall, Graphics, Audio, Current
};

/** Actual trial configuration after temporary settings and any device fallback. */
struct FBoingBenchmarkTrial
{
    FString Label;
    FString Demonstration;
    FString Quality;
    int32 SphereCount = 0;
    FIntPoint Resolution = FIntPoint::ZeroValue;
    double ScreenPercentage = -1; // Positive configured percentage, or the engine's automatic policy.
    double FrameRateLimit = 0;
    bool bVSync = false;
    bool bFixedPose = false;
    bool bAudioEnabled = true;
};

/** Observations from the simulation bridge, collected only for active benchmarks. */
struct FBoingBenchmarkCounters
{
    uint64 Collisions = 0;
    double DroppedSeconds = -1;
    double SimulationMilliseconds = -1;
    int32 AudioVoices = INDEX_NONE;
};

/** One measured frame. Negative optional measurements mean unavailable. */
struct FBoingBenchmarkFrame
{
    double FrameMilliseconds = 0;
    float GpuMilliseconds = -1;
    float GameMilliseconds = -1;
    float RenderMilliseconds = -1;
    float SimulationMilliseconds = -1;
    int32 AudioVoices = INDEX_NONE;
};

/** Whole-window time statistics and the mean of available optional readings. */
struct FBoingBenchmarkStatistics
{
    int32 FrameCount = 0;
    double AverageFps = 0;
    double MedianMilliseconds = 0;
    double P95Milliseconds = 0;
    double P99Milliseconds = 0;
    double OnePercentLowFps = 0;
    double FivePercentLowFps = 0;
    TOptional<double> GpuMilliseconds;
    TOptional<double> GameMilliseconds;
    TOptional<double> RenderMilliseconds;
    TOptional<double> SimulationMilliseconds;
    TOptional<double> MeanAudioVoices;
    TOptional<int32> PeakAudioVoices;
};

/** One completed trial plus its post-window statistics and in-memory frame rows. */
struct FBoingBenchmarkResult
{
    FBoingBenchmarkTrial Trial;
    FBoingBenchmarkStatistics Statistics;
    TArray<FBoingBenchmarkFrame> Frames;
    double MeasuredSeconds = 0;
    double SettledSeconds = 0;
    uint64 CollisionCount = 0;
    TOptional<double> DroppedSeconds;
    uint64 ResidentBytesBefore = 0;
    uint64 ResidentBytesAfter = 0;
};

/** Captures bounded frame samples and builds reports outside the measured window. */
class FBoingBenchmark
{
public:
    /** Return the proposed sample duration for one trial of the selected profile. */
    static double DefaultSeconds(EBoingBenchmarkProfile Profile);
    /** Return a portable label for the selected profile. */
    static const TCHAR* ProfileName(EBoingBenchmarkProfile Profile);
    /** Analyze already observed frame timings without querying engine state. */
    static FBoingBenchmarkStatistics Analyze(TConstArrayView<FBoingBenchmarkFrame> Frames);

    /** Validate bounds and request a configuration from the owning runtime. */
    bool Start(EBoingBenchmarkProfile InProfile, double MeasureSeconds, double SettleSeconds,
        int32 TrialCount, FString& Error);
    /** Record the applied configuration and reserve sample storage before settling. */
    bool BeginTrial(FBoingBenchmarkTrial Trial, double NowSeconds, const FBoingBenchmarkCounters& Counters);
    /** Accept one world frame and return true when the trial reaches its end. */
    bool Tick(double NowSeconds, const FBoingBenchmarkCounters& Counters);
    /** Stop immediately, keeping only previously completed trials. */
    void Cancel();
    /** Report a configuration, capture or restoration failure, preserving completed trials. */
    void Fail(const FString& Reason);
    /** Whether the owner must keep the run's temporary settings in place. */
    bool IsActive() const;
    /** Whether the owner needs to configure and begin another trial now. */
    bool NeedsTrial() const;
    /** Zero-based trial to configure, or number of successfully completed trials. */
    int32 TrialIndex() const { return Results.Num(); }
    /** Expose completed trials to the results UI. */
    const TArray<FBoingBenchmarkResult>& GetResults() const { return Results; }
    /** Whether there is at least one completed trial and no measurement underway. */
    bool IsExportAvailable() const { return !IsActive() && !Results.IsEmpty(); }
    /** Human-readable progress, last results or failure. */
    FText Status() const;
    /** Build a new standalone JSON summary or CSV frame table after sampling. */
    bool Export(const FString& Directory, bool bJson, FString& OutputPath, FString& Error) const;

private:
    enum class EState : uint8 { Idle, WaitForTrial, Settling, Sampling, Complete, Cancelled, Failed };

    /** Serialize metadata and per-trial result statistics to an already chosen filename. */
    bool WriteJson(const FString& Path) const;
    /** Stream frame rows to keep temporary serialization memory bounded. */
    bool WriteCsv(const FString& Path) const;
    /** Close the trial and analyze its measurements before requesting another configuration. */
    void CompleteTrial(double NowSeconds, const FBoingBenchmarkCounters& Counters);
    /** Rebuild the results text only when the benchmark changes phase. */
    void RefreshStatus();

    EState State = EState::Idle;
    EBoingBenchmarkProfile Profile = EBoingBenchmarkProfile::Quick;
    double RequestedMeasure = 0;
    double RequestedSettle = 0;
    int32 TrialTotal = 0;
    int32 Capacity = 0;
    double PhaseStart = 0;
    double LastFrame = 0;
    FDateTime Started;
    FString RunId;
    FString Failure;
    FText StatusText = FText::FromString(TEXT("Ready to benchmark."));
    FBoingBenchmarkResult Pending;
    FBoingBenchmarkCounters Origin;
    TArray<FBoingBenchmarkResult> Results;
};
