// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Bounded, world-local educational lines and a noninteractive numerical summary.
#include "BoingVisualization.h"
#include "BoingPresetLibrary.h"

#include "Components/LineBatchComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
using namespace Boing::Visualization;
constexpr int32 HistoryLineBudget = 1536;
constexpr float TelemetryTextWidth = 385.0f;
constexpr double DrawPeriod = 1.0 / 30;
constexpr double TextPeriod = 0.25;

/** Copy a native observation's three doubles without applying a transform. */
FVector FromSimulation(const Boing::Vector& Value) { return FVector(Value.X, Value.Y, Value.Z); }

/** Describe the six positions in solver counter order. */
const TCHAR* FaceName(Boing::Boundary Face)
{
    constexpr const TCHAR* Names[] = {TEXT("-X wall"), TEXT("+X wall"), TEXT("front"), TEXT("back"), TEXT("floor"), TEXT("ceiling")};
    return Names[static_cast<uint8>(Face)];
}

/** Convert a stable ID to a short display string, preserving all bits. */
FString Identity(uint64 Id) { return Id == 0 ? FString(TEXT("original-single")) : LexToString(Id); }

/** Numerical body data and independently managed buffers for one stable identity. */
struct FTrack
{
    uint64 Id = 0;
    FString Label;
    double Radius = 0;
    double Mass = 0;
    bool bSelected = false;
    FVector Position = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    FVector Spin = FVector::ZeroVector;
    std::array<uint64, 6> Boundaries{};
    uint64 Pairs = 0;
    FTrajectoryHistory History;
    TArray<FVector, TInlineAllocator<32>> Forecast;
};

}

/** Private, lazily allocated engine presentation used only when a visualization is enabled. */
class FBoingVisualizationView
{
public:
    /** Store the applied value and bind production metadata without touching the solver. */
    FBoingVisualizationView(UWorld& InWorld, const FBoingVisualizationProfile& InProfile,
        const FBoingPresetValue& Value)
        : World(&InWorld), Profile(InProfile)
    {
        if (Profile.bHistory || Profile.bPrediction || Profile.bVelocity || Profile.bSpin || Profile.bGravity
            || IsTrackingContacts())
        {
            Batch.Reset(NewObject<ULineBatchComponent>(&InWorld, NAME_None, RF_Transient));
            Batch->PrimaryComponentTick.bStartWithTickEnabled = false;
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(false);
            Batch->bUseEditorCompositing = false;
            Batch->RegisterComponentWithWorld(&InWorld);
            Batch->SetComponentTickEnabled(false);
            Lines.Reserve(4096);
        }
        Reset(Value);
    }

    /** Release just this world-local presentation, including when switching to None. */
    ~FBoingVisualizationView()
    {
        if (auto* Viewport = OwnedViewport.Get(); Viewport && Overlay)
            Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
        if (Batch && Batch->IsRegistered()) Batch->DestroyComponent();
    }

    /** Change only the line batch scene proxy visibility and keep its pending observations. */
    void SetCaptureSuppressed(bool bSuppressed)
    {
        if (Batch) Batch->SetVisibility(!bSuppressed);
        if (Overlay) Overlay->SetVisibility(bSuppressed ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    }

    /** Rebuild track metadata and clear trails, forecasts, contacts and clocks. */
    void Reset(const FBoingPresetValue& Value)
    {
        Tracks.Reset();
        Slots.Reset();
        Tracks.Reserve(FMath::Max(1, Value.ResolvedBalls.Num()));
        if (Value.ResolvedBalls.IsEmpty())
            AddTrack(0, TEXT("Original Ball"), Value.Ball);
        else
            for (const auto& Ball : Value.ResolvedBalls) AddTrack(Ball.Id, Ball.Name, Ball.Ball);
        Tracks.Sort([](const auto& A, const auto& B) { return A.Id < B.Id; });
        for (int32 I = 0; I < Tracks.Num(); ++I) Slots.Add(Tracks[I].Id, I);
        Contacts.Configure(IsTrackingContacts());
        NextSample = 0;
        LastObservedSeconds = -1;
        LastPredictedSeconds = -1;
        NextDraw = NextForecast = NextText = 0;
        HorizonShown = 0;
        bDrawPending = false;
        bTextPending = false;
        if (Batch) Batch->Flush();
        Summary = FText::GetEmpty();
        if (Text) Text->SetText(Summary);
    }

    /** Preserve only analytic single-ball positions, exact impulses and authored spin. */
    void Observe(const Boing::Playback& Live, const FBoingPresetValue& Value, bool bNewContacts)
    {
        const auto& State = Live.GetState();
        if (bNewContacts && IsTrackingContacts() && Tracks[0].bSelected)
        {
            for (const auto& Event : Live.GetImpacts())
                Contacts.Add(ObserveContact(Event, Tracks[0].Mass));
        }
        Update(State.Seconds, Value, [&]
        {
            FTrack& Ball = Tracks[0];
            Ball.Position = FromSimulation(State.Position);
            Ball.Velocity = FromSimulation(State.Velocity);
            Ball.Spin = Value.Settings.Physics.Rotation ? FromSimulation(Value.Settings.Physics.AngularVelocity) : FVector::ZeroVector;
            for (int32 Face = 0; Face < 6; ++Face) Ball.Boundaries[Face] = State.Impacts[Face];
        }, [&Live, this] { return Forecast(Live); });
    }

    /** Preserve production pairs and room contacts, including sequence and both stable IDs. */
    void Observe(const Boing::MultiPlayback& Live, const FBoingPresetValue& Value, bool bNewContacts)
    {
        const auto& State = Live.GetState();
        if (bNewContacts && IsTrackingContacts())
        {
            for (const auto& Event : Live.GetContacts())
            {
                if (IsSelected(Event.BallA) || (Event.BallB && IsSelected(Event.BallB)))
                    Contacts.Add(ObserveContact(Event));
            }
        }
        Update(State.Seconds, Value, [&]
        {
            for (const auto& StateBall : State.Balls)
            {
                if (const int32* Index = Slots.Find(StateBall.Id))
                {
                    auto& Ball = Tracks[*Index];
                    Ball.Position = FromSimulation(StateBall.Position);
                    Ball.Velocity = FromSimulation(StateBall.Velocity);
                    Ball.Spin = FromSimulation(StateBall.AngularVelocity);
                    for (int32 Face = 0; Face < 6; ++Face) Ball.Boundaries[Face] = StateBall.BoundaryImpacts[Face];
                    Ball.Pairs = StateBall.PairImpacts;
                }
            }
        }, [&Live, this] { return Forecast(Live); });
    }

    /** Count actual retained trail samples across active selected balls. */
    int32 SampleCount() const
    {
        int32 Total = 0;
        for (const auto& Track : Tracks) Total += Track.History.Num();
        return Total;
    }

    /** Return measured heap reservation for history and marker arrays. */
    SIZE_T HistoryBytes() const
    {
        SIZE_T Bytes = Contacts.GetAllocatedSize();
        for (const auto& Track : Tracks) Bytes += Track.History.GetAllocatedSize();
        return Bytes;
    }

    FText Summary;
    /** Return the number of recent contacts used by the overlay. */
    int32 ContactCount() const { return Contacts.Num(); }

private:
    /** Allocate history for selected tracks only and distinguish original-single from instance zero. */
    void AddTrack(uint64 Id, const FString& Name, const FBoingBallDefinition& Definition)
    {
        auto& Track = Tracks.AddDefaulted_GetRef();
        Track.Id = Id;
        Track.Label = Name;
        Track.Radius = Definition.Diameter / 2;
        Track.Mass = Definition.EffectiveMassKg();
        Track.bSelected = Profile.BallId.IsEmpty() || Profile.BallId.Equals(Identity(Id), ESearchCase::CaseSensitive);
        if (Track.bSelected && Profile.bHistory)
            Track.History.Configure(1 + FMath::CeilToInt(Profile.HistorySeconds * Profile.SampleHertz));
    }

    /** Query the committed selection in constant time for actual contact IDs. */
    bool IsSelected(uint64 Id) const
    {
        const int32* Index = Slots.Find(Id);
        return Index && Tracks[*Index].bSelected;
    }

    /** Measure contacts only if a presentation feature consumes their data. */
    bool IsTrackingContacts() const { return Profile.bContacts || Profile.bNormals || Profile.bImpulse; }

    /** Schedule samples on simulation time, geometry at most at 30 Hz and HUD/prediction at 4 Hz. */
    template<typename PoseFn, typename PredictionFn>
    void Update(double Seconds, const FBoingPresetValue& Value, PoseFn&& ReadPose, PredictionFn&& PredictPose)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BoingEducationalVisualization);
        BindOverlay(Value);
        if (Seconds == LastObservedSeconds && !bDrawPending && !bTextPending) return;
        const double Now = FPlatformTime::Seconds();
        if (Seconds != LastObservedSeconds)
        {
            LastObservedSeconds = Seconds;
            ReadPose();
            if (Profile.bHistory)
            {
                const bool bRecord = Seconds + 1e-9 >= NextSample;
                for (auto& Track : Tracks)
                {
                    if (!Track.bSelected) continue;
                    if (bRecord) Track.History.Add(Track.Position, Seconds);
                    Track.History.DiscardBefore(Seconds - Profile.HistorySeconds - 1e-9);
                }
                if (bRecord) NextSample = (FMath::FloorToDouble(Seconds * Profile.SampleHertz + 1e-9) + 1) / Profile.SampleHertz;
            }
            Contacts.Expire(Seconds, Profile.MarkerSeconds);
            bDrawPending = Batch.IsValid();
            bTextPending = true;
        }
        if (Profile.bPrediction && (Now >= NextForecast || LastPredictedSeconds < 0) && Seconds != LastPredictedSeconds)
        {
            HorizonShown = PredictPose() * Boing::Playback::FixedStep;
            LastPredictedSeconds = Seconds;
            NextForecast = Now + TextPeriod;
            bDrawPending = true;
        }
        if (Batch && bDrawPending && Now >= NextDraw)
        {
            Draw(Value.Settings.Physics.Gravity);
            NextDraw = Now + DrawPeriod;
            bDrawPending = false;
        }
        if (bTextPending && Now >= NextText)
        {
            UpdateSummary(Seconds, Value.Settings.Physics.Gravity);
            NextText = Now + TextPeriod;
            bTextPending = false;
        }
    }

    /** Mount the lower-right readout with an independent heading and a wrapped, stable text column. */
    void BindOverlay(const FBoingPresetValue& Value)
    {
        if (!Overlay)
        {
            auto* CurrentWorld = World.Get();
            auto* Viewport = CurrentWorld ? CurrentWorld->GetGameViewport() : nullptr;
            if (!Viewport) return;
            OwnedViewport = Viewport;
            Overlay = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
                + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(14)
                [SAssignNew(Scaler, SDPIScaler)
                    [SAssignNew(Border, SBorder).Padding(FMargin(16, 12)).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                        [SNew(SBox).WidthOverride(TelemetryTextWidth)
                            [SNew(SVerticalBox)
                                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 7)
                                [SNew(STextBlock).Text(FText::FromString(TEXT("Physics telemetry")))
                                    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 17))
                                    .ColorAndOpacity(FLinearColor(0.78f, 0.89f, 1.0f))]
                                + SVerticalBox::Slot().AutoHeight()
                                [SAssignNew(Text, STextBlock).Text(Summary)
                                    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 14))
                                    .ColorAndOpacity(FLinearColor::White).WrapTextAt(TelemetryTextWidth)
                                    .LineHeightPercentage(1.15f)]]]]];
            Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 39);
        }
        if (OldScale != Value.Settings.Scale)
        {
            OldScale = Value.Settings.Scale;
            Scaler->SetDPIScale(static_cast<float>(OldScale));
        }
        if (OldOpacity != Value.Settings.Opacity)
        {
            OldOpacity = Value.Settings.Opacity;
            Border->SetBorderBackgroundColor(FLinearColor(0.020f, 0.032f, 0.052f, 0.35 + OldOpacity * 0.63));
        }
    }

    /** Decimate a new read-only prediction and retain only the user-selected trajectories. */
    template<typename TPlayback> int32 Forecast(const TPlayback& Live)
    {
        for (auto& Track : Tracks) Track.Forecast.Reset();
        return Predict(Live, Profile.PredictionSeconds, [this](uint64 Id, int32, FVector Point)
        {
            if (const int32* Index = Slots.Find(Id); Index && Tracks[*Index].bSelected) Tracks[*Index].Forecast.Add(Point);
        });
    }

    /** Queue a presentation line on top of room occlusion so depth never suggests a false contact. */
    void Line(FVector Start, FVector End, FColor Color, bool bTrajectory = false)
    {
        if (!Start.Equals(End, 0.01))
        {
            const float Width = static_cast<float>(Profile.LineWidth);
            if (bTrajectory)
            {
                // Keep the profile color and dash spacing. The dark casing separates both from bright grid cells.
                Lines.Emplace(Start, End, FLinearColor(0.015f, 0.022f, 0.035f), -1.0f, FMath::Max(2.5f, Width) + 2.0f, SDPG_Foreground);
            }
            Lines.Emplace(Start, End, FLinearColor(Color), -1.0f, bTrajectory ? FMath::Max(2.5f, Width) : Width, SDPG_Foreground);
        }
    }

    /** Draw a finite arrow with a 3D head. The displacement is already in centimeters. */
    void Arrow(FVector Start, FVector Along, FColor Color)
    {
        const double Length = Along.Size();
        if (Length <= 0.1) return;
        const FVector Direction = Along / Length;
        const FVector End = Start + Along;
        const double Head = FMath::Clamp(Length * 0.27, 3.0, 18.0);
        const FVector Cross = FVector::CrossProduct(Direction,
            FMath::Abs(Direction.Z) < .85 ? FVector::UpVector : FVector::RightVector).GetSafeNormal() * (Head * .55);
        const FVector Base = End - Direction * Head;
        Line(Start, End, Color);
        Line(End, Base + Cross, Color);
        Line(End, Base - Cross, Color);
    }

    /** Batch actual trajectories, dashed forecast, vectors and contact observations in one component. */
    void Draw(double Gravity)
    {
        Lines.Reset();
        int32 Selected = 0;
        for (const auto& Track : Tracks) Selected += Track.bSelected;
        const int32 MaxSegments = HistoryLineBudget / FMath::Max(Selected, 1);
        bool bDrewGravity = false;
        for (const auto& Track : Tracks)
        {
            if (!Track.bSelected) continue;
            const int32 Count = Track.History.Num();
            const int32 Stride = FMath::Max(1, FMath::DivideAndRoundUp(Count - 1, MaxSegments));
            for (int32 From = 0; From + 1 < Count; From += Stride)
                Line(Track.History.At(From), Track.History.At(FMath::Min(From + Stride, Count - 1)), Profile.HistoryColor, true);
            for (int32 I = 1; I < Track.Forecast.Num(); ++I)
                Line(Track.Forecast[I - 1], FMath::Lerp(Track.Forecast[I - 1], Track.Forecast[I], 0.55), Profile.PredictionColor, true);
            if (Profile.bVelocity)
                Arrow(Track.Position, (Track.Velocity * (0.22 * Profile.VectorScale)).GetClampedToMaxSize(320), Profile.VelocityColor);
            if (Profile.bSpin)
                Arrow(Track.Position, (Track.Spin * (38 * Profile.VectorScale)).GetClampedToMaxSize(280), Profile.SpinColor);
            if (Profile.bGravity && !bDrewGravity)
            {
                Arrow(Track.Position + FVector(Track.Radius * 0.8, 0, 0),
                    (GravityVector(Gravity) * (12 * Profile.VectorScale)).GetClampedToMaxSize(280), Profile.GravityColor);
                bDrewGravity = true;
            }
        }
        for (int32 I = 0; I < Contacts.Num(); ++I)
        {
            const auto& Contact = Contacts.At(I);
            if (Profile.bContacts)
            {
                for (const FVector Axis : {FVector::ForwardVector, FVector::RightVector, FVector::UpVector})
                    Line(Contact.Position - 11 * Axis, Contact.Position + 11 * Axis, Profile.ContactColor);
            }
            if (Profile.bNormals)
                Arrow(Contact.Position, Contact.Normal * FMath::Clamp(75 * Profile.VectorScale, 15.0, 220.0), Profile.NormalColor);
            if (Profile.bImpulse)
            {
                // Offset the impulse arrow sideways slightly to make matching directions legible.
                const FVector Side = FVector::CrossProduct(Contact.Normal,
                    FMath::Abs(Contact.Normal.Z) < .85 ? FVector::UpVector : FVector::RightVector).GetSafeNormal();
                Arrow(Contact.Position + 10 * Side,
                    Contact.Normal * FMath::Min(200.0, 2 * Contact.Impulse * Profile.VectorScale), Profile.ImpulseColor);
            }
        }
        Batch->BatchedLines = Lines;
        Batch->UpdateBounds();
        Batch->MarkRenderStateDirty();
    }

    /** Present one selected body, an optional system total, and the latest actual contact. */
    void UpdateSummary(double Seconds, double Gravity)
    {
        FString Output = FString::Printf(TEXT("Simulation time   %.2f s"), Seconds);
        const auto* Selected = Tracks.FindByPredicate([](const auto& Track) { return Track.bSelected; });
        if (!Selected)
            Output += TEXT("\nSelected ball is absent from this set.");
        else
        {
            Output += FString::Printf(TEXT("\n%s  [%s]"), *Selected->Label.Left(25), *Identity(Selected->Id));
            if (Profile.bHistory || Profile.bPrediction)
            {
                Output += TEXT("\n");
                if (Profile.bHistory) Output += TEXT("Solid: recorded motion");
                if (Profile.bHistory && Profile.bPrediction) Output += TEXT("\n");
                if (Profile.bPrediction) Output += FString::Printf(TEXT("Dashed: forecast %.2f s"), HorizonShown);
            }
            if (Profile.bVelocity || Profile.bSpin || Profile.bGravity)
            {
                Output += TEXT("\n");
                if (Profile.bVelocity) Output += FString::Printf(TEXT("|v| %.2f m/s  "), Selected->Velocity.Size() * 0.01);
                if (Profile.bSpin) Output += FString::Printf(TEXT("|spin| %.2f rad/s  "), Selected->Spin.Size());
                if (Profile.bGravity) Output += FString::Printf(TEXT("g %.2f m/s^2"), GravityVector(Gravity).Z);
            }
            if (Profile.bEnergy)
            {
                const auto Section = [](const TCHAR* Name, const FEnergyMomentum& Terms)
                {
                    return FString::Printf(TEXT("\n\n%s energy (J)\nKinetic %.2f   Potential %.2f\nMechanical %.2f   Spin %.2f\nMomentum (%.2f, %.2f, %.2f) kg m/s"),
                        Name, Terms.Kinetic, Terms.Potential, Terms.Mechanical(), Terms.Rotational,
                        Terms.Momentum.X, Terms.Momentum.Y, Terms.Momentum.Z);
                };
                Output += Section(TEXT("Ball"), Measure(Selected->Mass, Selected->Radius, Selected->Position,
                    Selected->Velocity, Selected->Spin, Gravity));
                if (Tracks.Num() > 1)
                {
                    FEnergyMomentum Total;
                    for (const auto& Track : Tracks)
                    {
                        const auto Terms = Measure(Track.Mass, Track.Radius, Track.Position, Track.Velocity, Track.Spin, Gravity);
                        Total.Kinetic += Terms.Kinetic;
                        Total.Potential += Terms.Potential;
                        Total.Rotational += Terms.Rotational;
                        Total.Momentum += Terms.Momentum;
                    }
                    Output += Section(TEXT("System"), Total);
                }
            }
            if (Profile.bCounters)
            {
                const auto& Counts = Selected->Boundaries;
                Output += FString::Printf(TEXT("\n\nWall hits (-/+)  X %llu/%llu   Y %llu/%llu   Z %llu/%llu\nBall-pair hits   %llu"),
                    Counts[0], Counts[1], Counts[2], Counts[3], Counts[4], Counts[5], Selected->Pairs);
            }
            if (Profile.bContacts && Contacts.Num())
            {
                Output += FString::Printf(TEXT("\nRecent contacts (%d)"), Contacts.Num());
                for (int32 I = Contacts.Num() - 1; I >= FMath::Max(Contacts.Num() - 2, 0); --I)
                {
                    const auto& Contact = Contacts.At(I);
                    const FString Other = Contact.Second ? Identity(Contact.Second) : FString(FaceName(Contact.Face));
                    Output += FString::Printf(TEXT("\n%s / %s: %.2f > %.2f m/s, %.2f N s"),
                        *Identity(Contact.First), *Other, Contact.Incoming, Contact.Outgoing, Contact.Impulse);
                }
            }
        }
        Summary = FText::FromString(MoveTemp(Output));
        if (Text) Text->SetText(Summary);
    }

    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<UGameViewportClient> OwnedViewport;
    TStrongObjectPtr<ULineBatchComponent> Batch;
    TSharedPtr<SOverlay> Overlay;
    TSharedPtr<SDPIScaler> Scaler;
    TSharedPtr<SBorder> Border;
    TSharedPtr<STextBlock> Text;
    const FBoingVisualizationProfile Profile;
    TArray<FTrack> Tracks;
    TMap<uint64, int32> Slots;
    TArray<FBatchedLine> Lines;
    FContactHistory Contacts;
    bool bDrawPending = false;
    bool bTextPending = false;
    double NextSample = 0;
    double NextText = 0;
    double NextDraw = 0;
    double NextForecast = 0;
    double LastObservedSeconds = -1;
    double LastPredictedSeconds = -1;
    double HorizonShown = 0;
    double OldScale = -1;
    double OldOpacity = -1;
};

FBoingVisualization::FBoingVisualization(UWorld& World, const FBoingVisualizationProfile& Profile,
    const FBoingPresetValue& Value) : View(MakeUnique<FBoingVisualizationView>(World, Profile, Value)) {}

FBoingVisualization::~FBoingVisualization() = default;

void FBoingVisualization::Reset(const FBoingPresetValue& Value) { View->Reset(Value); }

void FBoingVisualization::Observe(const Boing::Playback& Live, const FBoingPresetValue& Value, bool bNewContacts)
{
    View->Observe(Live, Value, bNewContacts);
}

void FBoingVisualization::Observe(const Boing::MultiPlayback& Live, const FBoingPresetValue& Value, bool bNewContacts)
{
    View->Observe(Live, Value, bNewContacts);
}

void FBoingVisualization::SetCaptureSuppressed(bool bSuppressed)
{
    View->SetCaptureSuppressed(bSuppressed);
}

const FText& FBoingVisualization::GetSummary() const { return View->Summary; }
int32 FBoingVisualization::GetHistorySamples() const { return View->SampleCount(); }
SIZE_T FBoingVisualization::GetHistoryBytes() const { return View->HistoryBytes(); }
int32 FBoingVisualization::GetContactCount() const { return View->ContactCount(); }
