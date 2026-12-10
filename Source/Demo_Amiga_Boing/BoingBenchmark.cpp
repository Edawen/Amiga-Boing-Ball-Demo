// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Sample live frames, summarize timings, and publish complete runtime benchmark files.
#include "BoingBenchmark.h"

#include "Dom/JsonObject.h"
#include "GeneralProjectSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RenderTimer.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    constexpr int32 SamplesPerSecondBudget = 512;
    constexpr int32 MaxTrials = 8;

    /** Collect an average without assigning a numeric value to an unavailable reading. */
    struct FOptionalMean
    {
        double Sum = 0;
        int32 Count = 0;

        /** Accept reported nonnegative and finite values only. */
        void Add(double Value)
        {
            if (FMath::IsFinite(Value) && Value >= 0)
            {
                Sum += Value;
                ++Count;
            }
        }

        /** An unset value means no provider supplied a usable sample. */
        TOptional<double> Get() const { return Count ? TOptional<double>(Sum / Count) : TOptional<double>(); }
    };

    /** Use a fractional rank across the inclusive endpoints of the sorted sample. */
    double Percentile(TConstArrayView<double> Sorted, double Fraction)
    {
        const double Rank = (Sorted.Num() - 1) * Fraction;
        const int32 Lower = FMath::FloorToInt(Rank);
        const int32 Upper = FMath::CeilToInt(Rank);
        return FMath::Lerp(Sorted[Lower], Sorted[Upper], Rank - Lower);
    }

    /** Take the reciprocal of the mean frame duration in the slow tail. */
    double LowFps(TConstArrayView<double> Sorted, double Fraction)
    {
        const int32 Count = FMath::CeilToInt(Sorted.Num() * Fraction);
        double Sum = 0;
        for (const double Frame : Sorted.Right(Count))
        {
            Sum += Frame;
        }
        return 1000.0 * Count / Sum;
    }

    /** Unreal's render timers use platform cycles. A zero reading is unavailable. */
    float Milliseconds(uint32 Cycles)
    {
        return Cycles ? static_cast<float>(FPlatformTime::ToMilliseconds(Cycles)) : -1;
    }

    /** Serialize missing readings explicitly instead of silently writing zero. */
    void SetOptional(FJsonObject& Object, const TCHAR* Key, TOptional<double> Value)
    {
        if (Value.IsSet())
        {
            Object.SetNumberField(Key, *Value);
        }
        else
        {
            Object.SetField(Key, MakeShared<FJsonValueNull>());
        }
    }

    /** Escape any metadata label according to CSV quoting rules. */
    FString CsvString(const FString& Value)
    {
        const FString Trimmed = Value.TrimStart();
        const bool bFormula = !Trimmed.IsEmpty() && FCString::Strchr(TEXT("=+-@"), Trimmed[0]);
        return (bFormula ? FString(TEXT("\"'")) : FString(TEXT("\"")))
            + Value.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"");
    }

    /** Omit unavailable numeric measurements from their CSV cells. */
    FString CsvNumber(double Value, int32 Digits = 6)
    {
        return FMath::IsFinite(Value) && Value >= 0 ? FString::Printf(TEXT("%.*f"), Digits, Value) : FString();
    }

    /** Make the automatic resolution policy explicit when the engine supplies no numeric scale. */
    FString ScaleCaption(double Scale)
    {
        return Scale > 0 ? FString::Printf(TEXT("%.1f%% configured scale"), Scale)
            : FString(TEXT("automatic scale"));
    }

    /** Encode a completed block of rows directly to the temporary output file. */
    bool WriteUtf8(IFileHandle& File, const FString& Block)
    {
        const FTCHARToUTF8 Encoded(*Block, Block.Len());
        return File.Write(reinterpret_cast<const uint8*>(Encoded.Get()), Encoded.Length());
    }
}

double FBoingBenchmark::DefaultSeconds(EBoingBenchmarkProfile InProfile)
{
    switch (InProfile)
    {
    case EBoingBenchmarkProfile::Standard: return 60;
    case EBoingBenchmarkProfile::Extended: return 300;
    default: return 15;
    }
}

const TCHAR* FBoingBenchmark::ProfileName(EBoingBenchmarkProfile InProfile)
{
    switch (InProfile)
    {
    case EBoingBenchmarkProfile::Quick: return TEXT("Quick");
    case EBoingBenchmarkProfile::Standard: return TEXT("Standard");
    case EBoingBenchmarkProfile::Extended: return TEXT("Extended");
    case EBoingBenchmarkProfile::MultiBall: return TEXT("Multi-ball scaling");
    case EBoingBenchmarkProfile::Graphics: return TEXT("Graphics quality comparison");
    case EBoingBenchmarkProfile::Audio: return TEXT("Audio comparison");
    case EBoingBenchmarkProfile::Current: return TEXT("Current demonstration");
    default: return TEXT("Unknown");
    }
}

FBoingBenchmarkStatistics FBoingBenchmark::Analyze(TConstArrayView<FBoingBenchmarkFrame> Frames)
{
    FBoingBenchmarkStatistics Result;
    TArray<double> Sorted;
    Sorted.Reserve(Frames.Num());
    FOptionalMean Gpu, Game, Render, Simulation, Voices;
    double Sum = 0;
    for (const auto& Frame : Frames)
    {
        if (!FMath::IsFinite(Frame.FrameMilliseconds) || Frame.FrameMilliseconds <= 0)
        {
            continue;
        }
        Sorted.Add(Frame.FrameMilliseconds);
        Sum += Frame.FrameMilliseconds;
        Gpu.Add(Frame.GpuMilliseconds);
        Game.Add(Frame.GameMilliseconds);
        Render.Add(Frame.RenderMilliseconds);
        Simulation.Add(Frame.SimulationMilliseconds);
        Voices.Add(Frame.AudioVoices);
        if (Frame.AudioVoices >= 0)
        {
            Result.PeakAudioVoices = FMath::Max(Result.PeakAudioVoices.Get(0), Frame.AudioVoices);
        }
    }
    Result.FrameCount = Sorted.Num();
    if (!Sorted.IsEmpty())
    {
        Sorted.Sort();
        Result.AverageFps = 1000.0 * Sorted.Num() / Sum;
        Result.MedianMilliseconds = Percentile(Sorted, 0.5);
        Result.P95Milliseconds = Percentile(Sorted, 0.95);
        Result.P99Milliseconds = Percentile(Sorted, 0.99);
        Result.OnePercentLowFps = LowFps(Sorted, 0.01);
        Result.FivePercentLowFps = LowFps(Sorted, 0.05);
    }
    Result.GpuMilliseconds = Gpu.Get();
    Result.GameMilliseconds = Game.Get();
    Result.RenderMilliseconds = Render.Get();
    Result.SimulationMilliseconds = Simulation.Get();
    Result.MeanAudioVoices = Voices.Get();
    return Result;
}

bool FBoingBenchmark::Start(EBoingBenchmarkProfile InProfile, double MeasureSeconds, double SettleSeconds,
    int32 TrialCount, FString& Error)
{
    if (IsActive())
    {
        Error = TEXT("A benchmark is already in progress.");
        return false;
    }
    if (InProfile > EBoingBenchmarkProfile::Current || !FMath::IsFinite(MeasureSeconds)
        || MeasureSeconds < 1 || MeasureSeconds > 300 || !FMath::IsFinite(SettleSeconds)
        || SettleSeconds < 0 || SettleSeconds > 30 || TrialCount < 1 || TrialCount > MaxTrials)
    {
        Error = TEXT("Use 1 to 300 seconds of measurement, 0 to 30 seconds of settling, and 1 to 8 trials.");
        return false;
    }
    Profile = InProfile;
    RequestedMeasure = MeasureSeconds;
    RequestedSettle = SettleSeconds;
    TrialTotal = TrialCount;
    Capacity = FMath::CeilToInt(MeasureSeconds * SamplesPerSecondBudget) + 2;
    Started = FDateTime::UtcNow();
    RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Failure.Reset();
    Results.Reset(TrialCount);
    State = EState::WaitForTrial;
    RefreshStatus();
    Error.Reset();
    return true;
}

bool FBoingBenchmark::BeginTrial(FBoingBenchmarkTrial Trial, double NowSeconds, const FBoingBenchmarkCounters& Counters)
{
    if (!NeedsTrial() || !FMath::IsFinite(NowSeconds))
    {
        return false;
    }
    Pending = {};
    Pending.Trial = MoveTemp(Trial);
    Pending.Frames.Reserve(Capacity);
    Pending.ResidentBytesBefore = FPlatformMemory::GetStats().UsedPhysical;
    Origin = Counters;
    PhaseStart = NowSeconds;
    LastFrame = NowSeconds;
    State = EState::Settling;
    RefreshStatus();
    return true;
}

bool FBoingBenchmark::Tick(double NowSeconds, const FBoingBenchmarkCounters& Counters)
{
    if (!FMath::IsFinite(NowSeconds) || NowSeconds <= LastFrame)
    {
        return false;
    }
    if (State == EState::Settling && NowSeconds - PhaseStart >= RequestedSettle)
    {
        // Start on a real frame boundary so the settle-to-sample crossing is excluded.
        Pending.SettledSeconds = NowSeconds - PhaseStart;
        Origin = Counters;
        PhaseStart = NowSeconds;
        LastFrame = NowSeconds;
        State = EState::Sampling;
        RefreshStatus();
        return false;
    }
    if (State != EState::Sampling)
    {
        return false;
    }
    if (Pending.Frames.Num() >= Capacity)
    {
        Fail(TEXT("The frame sample budget was exceeded. Try a lower frame-rate cap."));
        return true;
    }
    const float Gpu = GDynamicRHI ? Milliseconds(RHIGetGPUFrameCycles()) : -1;
    Pending.Frames.Add({(NowSeconds - LastFrame) * 1000, Gpu, Milliseconds(GGameThreadTime),
        Milliseconds(GRenderThreadTime), static_cast<float>(Counters.SimulationMilliseconds), Counters.AudioVoices});
    LastFrame = NowSeconds;
    if (NowSeconds - PhaseStart < RequestedMeasure)
    {
        return false;
    }
    CompleteTrial(NowSeconds, Counters);
    return true;
}

void FBoingBenchmark::CompleteTrial(double NowSeconds, const FBoingBenchmarkCounters& Counters)
{
    Pending.MeasuredSeconds = NowSeconds - PhaseStart;
    Pending.ResidentBytesAfter = FPlatformMemory::GetStats().UsedPhysical;
    if (Counters.Collisions < Origin.Collisions)
    {
        Fail(TEXT("Collision counters reset during the measured window."));
        return;
    }
    Pending.CollisionCount = Counters.Collisions - Origin.Collisions;
    if (Origin.DroppedSeconds >= 0 && Counters.DroppedSeconds >= Origin.DroppedSeconds
        && FMath::IsFinite(Counters.DroppedSeconds))
    {
        Pending.DroppedSeconds = Counters.DroppedSeconds - Origin.DroppedSeconds;
    }
    Pending.Statistics = Analyze(Pending.Frames);
    Results.Add(MoveTemp(Pending));
    State = Results.Num() == TrialTotal ? EState::Complete : EState::WaitForTrial;
    RefreshStatus();
}

void FBoingBenchmark::Cancel()
{
    if (IsActive())
    {
        Pending = {};
        State = EState::Cancelled;
        RefreshStatus();
    }
}

void FBoingBenchmark::Fail(const FString& Reason)
{
    if (State != EState::Idle)
    {
        Pending = {};
        Failure = Reason;
        State = EState::Failed;
        RefreshStatus();
    }
}

bool FBoingBenchmark::IsActive() const
{
    return State == EState::WaitForTrial || State == EState::Settling || State == EState::Sampling;
}

bool FBoingBenchmark::NeedsTrial() const
{
    return State == EState::WaitForTrial;
}

FText FBoingBenchmark::Status() const
{
    return StatusText;
}

void FBoingBenchmark::RefreshStatus()
{
    if (IsActive())
    {
        if (State == EState::WaitForTrial)
        {
            StatusText = FText::FromString(FString::Printf(TEXT("Preparing trial %d of %d."), Results.Num() + 1, TrialTotal));
            return;
        }
        const auto& Trial = Pending.Trial;
        StatusText = FText::FromString(FString::Printf(
            TEXT("%s trial %d of %d. %s (%s)\n%d x %d, %s, %s, %d balls.\n%.1f s requested settling, %.1f s requested measurement."),
            State == EState::Settling ? TEXT("Settling") : TEXT("Measuring"), Results.Num() + 1, TrialTotal,
            *Trial.Label, Trial.bFixedPose ? TEXT("fixed pose") : TEXT("moving"), Trial.Resolution.X, Trial.Resolution.Y,
            *ScaleCaption(Trial.ScreenPercentage), *Trial.Quality, Trial.SphereCount, RequestedSettle, RequestedMeasure));
        return;
    }
    FString Message = State == EState::Complete ? TEXT("Benchmark complete.")
        : State == EState::Cancelled ? TEXT("Benchmark cancelled.") : Failure;
    for (const auto& Result : Results)
    {
        const auto& Stats = Result.Statistics;
        const auto OptionalTiming = [](TOptional<double> Value, int32 Digits = 2)
        {
            return Value.IsSet() ? FString::Printf(TEXT("%.*f ms"), Digits, *Value) : FString(TEXT("unavailable"));
        };
        const FString Voices = Stats.PeakAudioVoices.IsSet()
            ? FString::Printf(TEXT("%.1f mean, %d peak"), *Stats.MeanAudioVoices, *Stats.PeakAudioVoices)
            : FString(TEXT("unavailable"));
        const FString Dropped = Result.DroppedSeconds.IsSet()
            ? FString::Printf(TEXT("%.4f s"), *Result.DroppedSeconds) : FString(TEXT("unavailable"));
        const FString Memory = Result.ResidentBytesBefore && Result.ResidentBytesAfter
            ? FString::Printf(TEXT("%.1f to %.1f MiB"), Result.ResidentBytesBefore / 1048576.0, Result.ResidentBytesAfter / 1048576.0)
            : FString(TEXT("unavailable"));
        const FString Limit = Result.Trial.FrameRateLimit > 0
            ? FString::Printf(TEXT("%.0f FPS"), Result.Trial.FrameRateLimit) : FString(TEXT("uncapped"));
        Message += FString::Printf(TEXT("\n%s (%s) | %d frames in %.2f s after %.2f s settling\n")
            TEXT("%s | %d x %d, %s | %s | %d balls | %s | VSync %s\n")
            TEXT("%.2f FPS | 1%% low %.2f | 5%% low %.2f\n")
            TEXT("Median %.2f ms | P95 %.2f ms | P99 %.2f ms\n")
            TEXT("GPU %s | Game %s | Render %s | Simulation %s\n")
            TEXT("%llu collisions | dropped %s | tracked voices %s | resident %s"),
            *Result.Trial.Label, Result.Trial.bFixedPose ? TEXT("fixed pose") : TEXT("moving"),
            Stats.FrameCount, Result.MeasuredSeconds, Result.SettledSeconds, *Result.Trial.Demonstration,
            Result.Trial.Resolution.X, Result.Trial.Resolution.Y, *ScaleCaption(Result.Trial.ScreenPercentage),
            *Result.Trial.Quality, Result.Trial.SphereCount, *Limit, Result.Trial.bVSync ? TEXT("on") : TEXT("off"),
            Stats.AverageFps, Stats.OnePercentLowFps, Stats.FivePercentLowFps, Stats.MedianMilliseconds, Stats.P95Milliseconds,
            Stats.P99Milliseconds, *OptionalTiming(Stats.GpuMilliseconds), *OptionalTiming(Stats.GameMilliseconds),
            *OptionalTiming(Stats.RenderMilliseconds), *OptionalTiming(Stats.SimulationMilliseconds, 3), Result.CollisionCount,
            *Dropped, *Voices, *Memory);
    }
    StatusText = FText::FromString(MoveTemp(Message));
}

bool FBoingBenchmark::Export(const FString& Directory, bool bJson, FString& OutputPath, FString& Error) const
{
    OutputPath.Reset();
    if (!IsExportAvailable())
    {
        Error = TEXT("Complete a benchmark before exporting.");
        return false;
    }
    const FString Base = FPlatformProperties::RequiresCookedData()
        ? FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("Demo_Amiga_Boing/Saved/Benchmarks"))
        : FPaths::ProjectSavedDir() / TEXT("Benchmarks");
    const FString DataPath = Directory.TrimStartAndEnd();
    const FString Absolute = DataPath.IsEmpty() ? FPaths::ConvertRelativePathToFull(Base)
        : FPaths::ConvertRelativePathToFull(FPaths::ConvertRelativePathToFull(Base), DataPath);
    if (!FPaths::ValidatePath(Absolute))
    {
        Error = TEXT("The benchmark output directory is invalid.");
        return false;
    }
    IFileManager& Files = IFileManager::Get();
    if (!Files.DirectoryExists(*Absolute) && !Files.MakeDirectory(*Absolute, true))
    {
        Error = TEXT("The benchmark output directory could not be created.");
        return false;
    }
    const FString Name = TEXT("Boing-Benchmark-") + Started.ToString(TEXT("%Y%m%dT%H%M%S")) + TEXT("Z-")
        + FGuid::NewGuid().ToString(EGuidFormats::Digits) + (bJson ? TEXT(".json") : TEXT(".csv"));
    const FString FinalPath = FPaths::Combine(Absolute, Name);
    const FString TempPath = FinalPath + TEXT(".partial");
    if (Files.FileExists(*FinalPath) || Files.FileExists(*TempPath))
    {
        Error = TEXT("The generated report filename is already in use. Retry the export.");
        return false;
    }
    if (!(bJson ? WriteJson(TempPath) : WriteCsv(TempPath)) ||
        !Files.Move(*FinalPath, *TempPath, false, false, false, true))
    {
        Files.Delete(*TempPath, false, true, true);
        Error = TEXT("The benchmark report could not be written. Check available space and folder access.");
        return false;
    }
    OutputPath = FinalPath;
    Error.Reset();
    return true;
}

bool FBoingBenchmark::WriteJson(const FString& Path) const
{
    const auto Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("schema"), 1);
    Root->SetStringField(TEXT("run_id"), RunId);
    Root->SetStringField(TEXT("started_utc"), Started.ToIso8601());
    Root->SetStringField(TEXT("application_version"), GetDefault<UGeneralProjectSettings>()->ProjectVersion);
    Root->SetStringField(TEXT("engine_version"), FEngineVersion::Current().ToString());
    Root->SetStringField(TEXT("profile"), ProfileName(Profile));
    Root->SetStringField(TEXT("status"), State == EState::Complete ? TEXT("complete")
        : State == EState::Cancelled ? TEXT("cancelled") : TEXT("failed"));
    Root->SetNumberField(TEXT("requested_measurement_seconds"), RequestedMeasure);
    Root->SetNumberField(TEXT("requested_settling_seconds"), RequestedSettle);
    Root->SetNumberField(TEXT("planned_trials"), TrialTotal);
    TArray<TSharedPtr<FJsonValue>> JsonTrials;
    for (const auto& Value : Results)
    {
        const auto Trial = MakeShared<FJsonObject>();
        const auto& Config = Value.Trial;
        Trial->SetStringField(TEXT("label"), Config.Label);
        Trial->SetStringField(TEXT("demonstration"), Config.Demonstration);
        Trial->SetStringField(TEXT("quality"), Config.Quality);
        Trial->SetStringField(TEXT("motion"), Config.bFixedPose ? TEXT("fixed") : TEXT("moving"));
        Trial->SetNumberField(TEXT("sphere_count"), Config.SphereCount);
        Trial->SetNumberField(TEXT("output_width"), Config.Resolution.X);
        Trial->SetNumberField(TEXT("output_height"), Config.Resolution.Y);
        SetOptional(*Trial, TEXT("screen_percentage"), Config.ScreenPercentage > 0
            ? TOptional<double>(Config.ScreenPercentage) : TOptional<double>());
        Trial->SetNumberField(TEXT("fps_cap"), Config.FrameRateLimit);
        Trial->SetBoolField(TEXT("vsync_enabled"), Config.bVSync);
        Trial->SetBoolField(TEXT("audio_enabled"), Config.bAudioEnabled);
        Trial->SetNumberField(TEXT("actual_settling_seconds"), Value.SettledSeconds);
        Trial->SetNumberField(TEXT("actual_measurement_seconds"), Value.MeasuredSeconds);
        Trial->SetNumberField(TEXT("collisions"), static_cast<double>(Value.CollisionCount));
        SetOptional(*Trial, TEXT("dropped_simulation_seconds"), Value.DroppedSeconds);
        SetOptional(*Trial, TEXT("resident_bytes_before"), Value.ResidentBytesBefore
            ? TOptional<double>(static_cast<double>(Value.ResidentBytesBefore)) : TOptional<double>());
        SetOptional(*Trial, TEXT("resident_bytes_after"), Value.ResidentBytesAfter
            ? TOptional<double>(static_cast<double>(Value.ResidentBytesAfter)) : TOptional<double>());
        const auto& Stats = Value.Statistics;
        Trial->SetNumberField(TEXT("frames"), Stats.FrameCount);
        Trial->SetNumberField(TEXT("average_fps"), Stats.AverageFps);
        Trial->SetNumberField(TEXT("median_frame_ms"), Stats.MedianMilliseconds);
        Trial->SetNumberField(TEXT("p95_frame_ms"), Stats.P95Milliseconds);
        Trial->SetNumberField(TEXT("p99_frame_ms"), Stats.P99Milliseconds);
        Trial->SetNumberField(TEXT("one_percent_low_fps"), Stats.OnePercentLowFps);
        Trial->SetNumberField(TEXT("five_percent_low_fps"), Stats.FivePercentLowFps);
        SetOptional(*Trial, TEXT("mean_gpu_ms"), Stats.GpuMilliseconds);
        SetOptional(*Trial, TEXT("mean_game_thread_ms"), Stats.GameMilliseconds);
        SetOptional(*Trial, TEXT("mean_render_thread_ms"), Stats.RenderMilliseconds);
        SetOptional(*Trial, TEXT("mean_simulation_ms"), Stats.SimulationMilliseconds);
        SetOptional(*Trial, TEXT("mean_audio_voices"), Stats.MeanAudioVoices);
        SetOptional(*Trial, TEXT("peak_audio_voices"), Stats.PeakAudioVoices.IsSet()
            ? TOptional<double>(*Stats.PeakAudioVoices) : TOptional<double>());
        JsonTrials.Add(MakeShared<FJsonValueObject>(Trial));
    }
    Root->SetArrayField(TEXT("trials"), JsonTrials);
    FString Data;
    const auto Writer = TJsonWriterFactory<>::Create(&Data);
    return FJsonSerializer::Serialize(Root, Writer)
        && FFileHelper::SaveStringToFile(Data, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

bool FBoingBenchmark::WriteCsv(const FString& Path) const
{
    TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*Path));
    if (!File)
    {
        return false;
    }
    FString Block =
        TEXT("run_id,application_version,engine_version,profile,trial,label,demonstration,motion,")
        TEXT("spheres,output_width,output_height,screen_percentage,quality,vsync,fps_cap,audio_enabled,")
        TEXT("settled_seconds,measured_seconds,frame,frame_ms,gpu_ms,game_thread_ms,render_thread_ms,simulation_ms,audio_voices\r\n");
    const FString Prefix = FString::Printf(TEXT("%s,%s,%s,%s,"), *RunId,
        *CsvString(GetDefault<UGeneralProjectSettings>()->ProjectVersion),
        *CsvString(FEngineVersion::Current().ToString()), *CsvString(ProfileName(Profile)));
    for (int32 TrialIndex = 0; TrialIndex < Results.Num(); ++TrialIndex)
    {
        const auto& Result = Results[TrialIndex];
        const auto& Config = Result.Trial;
        const FString TrialPrefix = Prefix + FString::Printf(TEXT("%d,%s,%s,%s,%d,%d,%d,%s,%s,%d,%.3f,%d,%.6f,%.6f,"),
            TrialIndex + 1, *CsvString(Config.Label), *CsvString(Config.Demonstration),
            Config.bFixedPose ? TEXT("fixed") : TEXT("moving"), Config.SphereCount, Config.Resolution.X,
            Config.Resolution.Y, *CsvNumber(Config.ScreenPercentage, 4), *CsvString(Config.Quality), Config.bVSync,
            Config.FrameRateLimit, Config.bAudioEnabled, Result.SettledSeconds, Result.MeasuredSeconds);
        for (int32 FrameIndex = 0; FrameIndex < Result.Frames.Num(); ++FrameIndex)
        {
            const auto& Frame = Result.Frames[FrameIndex];
            Block += TrialPrefix;
            Block += FString::Printf(TEXT("%d,%.6f,%s,%s,%s,%s,%s\r\n"),
                FrameIndex + 1, Frame.FrameMilliseconds, *CsvNumber(Frame.GpuMilliseconds),
                *CsvNumber(Frame.GameMilliseconds), *CsvNumber(Frame.RenderMilliseconds),
                *CsvNumber(Frame.SimulationMilliseconds), *CsvNumber(Frame.AudioVoices, 0));
            if (Block.Len() >= 64 * 1024)
            {
                if (!WriteUtf8(*File, Block))
                {
                    return false;
                }
                Block.Reset();
            }
        }
    }
    return WriteUtf8(*File, Block) && File->Flush(true);
}
