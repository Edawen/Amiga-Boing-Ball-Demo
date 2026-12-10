// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Verify educational values, recorded sample limits and prediction against production playback.
#include "BoingVisualization.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingVisualizationValuesTest, "Boing.Visualization.Values",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBoingVisualizationValuesTest::RunTest(const FString& Parameters)
{
    using namespace Boing::Visualization;
    const auto Values = Measure(2, 50, {10, 20, 200}, {300, 400, 0}, {0, 0, 10}, 980);
    TestTrue(TEXT("Translational energy converts centimeters to meters"), FMath::IsNearlyEqual(Values.Kinetic, 25.0));
    TestTrue(TEXT("Potential uses the world floor datum"), FMath::IsNearlyEqual(Values.Potential, 39.2));
    TestTrue(TEXT("Mechanical includes only translational terms"), FMath::IsNearlyEqual(Values.Mechanical(), 64.2));
    TestTrue(TEXT("Momentum is a vector, kg m/s"), Values.Momentum == FVector(6, 8, 0));
    TestTrue(TEXT("Rotation uses solid sphere inertia"), FMath::IsNearlyEqual(Values.Rotational, 10.0));
    TestTrue(TEXT("Normalized floor impulse is SI"), FMath::IsNearlyEqual(SingleImpulse(2, 300, 200), 10.0));
    TestTrue(TEXT("Gravity vector is acceleration, not force"), GravityVector(980) == FVector(0, 0, -9.8));

    auto Profile = Factory(TEXT("physics-laboratory"));
    Profile.BallId = TEXT("9007199254740993");
    const auto Node = Write(Profile);
    FBoingVisualizationProfile Decoded;
    TestTrue(TEXT("Read a factory-derived profile with stable text ID"), Read(*Node, Decoded));
    TestTrue(TEXT("Round-trip preserves color, settings and stable text ID"), Profile == Decoded);
    Node->SetNumberField(TEXT("sample_hz"), 1000);
    TestFalse(TEXT("Reject a sample frequency exceeding watermarks"), Read(*Node, Decoded));
    TestTrue(TEXT("Rejected imports preserve the applied value"), Profile == Decoded);
    TestFalse(TEXT("Modern Original visualization default is disabled"), Factory(TEXT("none")).IsEnabled());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingVisualizationHistoryTest, "Boing.Visualization.HistoryAndPrediction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBoingVisualizationHistoryTest::RunTest(const FString& Parameters)
{
    using namespace Boing::Visualization;
    FTrajectoryHistory History;
    History.Configure(3);
    for (int32 Index = 0; Index < 10; ++Index) History.Add({double(Index), 0, 0}, double(Index));
    TestEqual(TEXT("Samples occupy a fixed ring"), History.Num(), 3);
    TestEqual(TEXT("Ring retains real ordered tail"), History.At(0).X, 7.0);
    TestEqual(TEXT("Newest sample wins"), History.At(2).X, 9.0);
    History.DiscardBefore(8.5);
    TestEqual(TEXT("A real time window trims old observations even when undersampled"), History.Num(), 1);
    History.Reset();
    TestEqual(TEXT("Reset forgets recorded poses"), History.Num(), 0);
    TestTrue(TEXT("Expiry follows simulation time"), IsMarkerRecent(5.0, 6.0, 1.0));
    TestFalse(TEXT("Expired contacts are skipped"), IsMarkerRecent(5.0, 6.001, 1.0));
    TestFalse(TEXT("A previous run's contact cannot appear after reset"), IsMarkerRecent(5.0, 0.0, 1.0));

    Boing::Playback Original;
    TestTrue(TEXT("Create real original playback"), Original.Reset({}, {}));
    const auto Before = Original.GetState();
    TArray<FVector> Points;
    const auto Predicted = Predict(Original, 1.0, [&Points](uint64 Id, int32 Step, FVector Position) { Points.Add(Position); });
    TestEqual(TEXT("Prediction advances all one-second fixed steps"), Predicted, 120);
    TestTrue(TEXT("Prediction emits decimated samples"), Points.Num() > 1 && Points.Num() < Predicted);
    TestEqual(TEXT("Live single-ball time remains exactly unchanged"), Original.GetState().Seconds, Before.Seconds);
    TestEqual(TEXT("Live single-ball position remains exactly unchanged"), Original.GetState().Position.Z, Before.Position.Z);
    auto Reference = Original;
    Reference.SetPaused(true);
    for (int32 Count = 0; Count < Predicted; ++Count) TestTrue(TEXT("Reference step succeeds"), Reference.Step());
    TestEqual(TEXT("Last predicted position follows the actual copied solver"), Points.Last().Z, Reference.GetState().Position.Z);

    Boing::MultiParameters Settings;
    Settings.Balls.push_back({1, 30, 1, 1, {-100, 0, 100}, {300, 0, 0}, {}});
    Settings.Balls.push_back({2, 30, 1, 1, {100, 0, 100}, {-300, 0, 0}, {}});
    Boing::MultiPlayback Many;
    TestTrue(TEXT("Create real multi-ball playback"), Many.Reset(Settings));
    TSet<uint64> Observed;
    const auto MultiSteps = Predict(Many, 1.0, [&Observed](uint64 Id, int32 Step, FVector Position) { Observed.Add(Id); });
    TestTrue(TEXT("Prediction samples independent stable IDs"), MultiSteps == 120 && Observed.Contains(1) && Observed.Contains(2));
    TestEqual(TEXT("Live multi-ball playback remains unadvanced"), Many.GetState().Seconds, 0.0);
    TestEqual(TEXT("Large-set prediction budget clips horizon predictably"), PredictionSteps(2.0, 64), 5);

    FContactHistory Contacts;
    Contacts.Configure(true);
    Many.SetPaused(true);
    TOptional<FContactObservation> Pair;
    for (int32 Step = 0; Step < 120 && !Pair; ++Step)
    {
        if (!Many.Step()) break;
        for (const auto& Event : Many.GetContacts())
        {
            if (Event.BallB == 0) continue;
            Pair = ObserveContact(Event);
            TestEqual(TEXT("Event first stable ID survives conversion"), Pair->First, Event.BallA);
            TestEqual(TEXT("Event second stable ID survives conversion"), Pair->Second, Event.BallB);
            TestTrue(TEXT("Contact position comes from the calculated collision"), Pair->Position == FVector(
                Event.Contact.X, Event.Contact.Y, Event.Contact.Z));
            TestTrue(TEXT("Positive production pair impulse is converted to SI"), Pair->Impulse > 0
                && FMath::IsNearlyEqual(Pair->Impulse, Event.Impulse / 100));
        }
    }
    if (!TestTrue(TEXT("The colliding production fixture emitted a ball pair"), Pair.IsSet())) return false;
    Contacts.Add(*Pair);
    Contacts.Add(*Pair);
    TestEqual(TEXT("Repeated analytical sequence is consumed once"), Contacts.Num(), 1);
    Contacts.Expire(Pair->Seconds + 0.8, 0.75);
    TestEqual(TEXT("Capped presentation age expires the real pair"), Contacts.Num(), 0);
    Contacts.Add(*Pair);
    TestEqual(TEXT("Expiry cannot rearm a duplicate event"), Contacts.Num(), 0);

    for (int32 I = 1; I <= FContactHistory::Capacity + 3; ++I)
    {
        auto Later = *Pair;
        Later.Sequence += I;
        Later.Seconds += I * 0.001;
        Contacts.Add(Later);
    }
    TestEqual(TEXT("Event bursts occupy at most the fixed contact ring"), Contacts.Num(), FContactHistory::Capacity);
    TestEqual(TEXT("Bounded history discards the oldest events first"), Contacts.At(0).Sequence, Pair->Sequence + 4);
    Contacts.Configure(true);
    Contacts.Add(*Pair);
    TestEqual(TEXT("Reset accepts a new timeline from the initial sequence"), Contacts.Num(), 1);
    return true;
}
#endif
