// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Exercise the production scheduler, idle timer, dismissal and audio policy on a virtual clock.

#include "BoingScreensaverPolicy.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace
{
/** Use distinct stable entry IDs and a mixture of global and per-entry durations. */
FBoingPlaylist ExamplePlaylist()
{
    FBoingPlaylist Playlist;
    Playlist.IntervalSeconds = 10;
    Playlist.Entries = {
        {TEXT("00000000000000000000000000000001"), TEXT("first"), {}},
        {TEXT("00000000000000000000000000000002"), TEXT("second"), 15.0},
        {TEXT("00000000000000000000000000000003"), TEXT("third"), {}}};
    return Playlist;
}

/** Convert no pending request to an empty string so a failed assertion never dereferences null. */
FString Pending(const FBoingScreensaverPolicy& Policy, double Now)
{
    const FString* Id = Policy.GetPendingDemonstration(Now);
    return Id ? *Id : FString();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingScreensaverActivationTest, "Boing.Screensaver.ActivationAndDismissal",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise the idle epoch, transaction guard, entry debounce and configurable input options. */
bool FBoingScreensaverActivationTest::RunTest(const FString&)
{
    FBoingScreensaverPolicy Policy;
    FBoingScreensaverPreferences Preferences;
    Preferences.DemonstrationId = TEXT("factory-demo");
    TestFalse(TEXT("Auto activation defaults off"), Policy.CanActivate(Preferences, 400, true, false));
    TestTrue(TEXT("Manual activation remains available"), Policy.CanActivate(Preferences, 400, false, false));
    Preferences.bAutomatic = true;
    TestFalse(TEXT("Uninitialized idle clock cannot activate"), Policy.CanActivate(Preferences, 400, true, false));
    Policy.ObserveActivity(100);
    Policy.ObserveActivity(99);
    TestFalse(TEXT("Earlier time cannot extend inactivity"), Policy.CanActivate(Preferences, 399.99, true, false));
    TestTrue(TEXT("Automatic activation at exact threshold"), Policy.CanActivate(Preferences, 400, true, false));
    TestFalse(TEXT("Pending transaction blocks automatic activation"), Policy.CanActivate(Preferences, 400, true, true));
    TestFalse(TEXT("Pending transaction blocks manual activation"), Policy.CanActivate(Preferences, 400, false, true));
    Policy.ObserveActivity(401);
    TestFalse(TEXT("Focused activity resets idle timer"), Policy.CanActivate(Preferences, 402, true, false));

    Preferences.bDismissKeyboard = false;
    Preferences.bDismissMouseButtons = false;
    TestTrue(TEXT("Enter with valid demonstration"), Policy.Start(Preferences, nullptr, 410, 3, FVector2D(95, 100)));
    TestFalse(TEXT("Cannot activate twice"), Policy.CanActivate(Preferences, 411, false, false));
    TestFalse(TEXT("Activation input cannot dismiss immediately"), Policy.ShouldDismiss(410.1, EBoingScreensaverInput::Escape));
    TestFalse(TEXT("Entry time pointer movement only establishes anchor"),
        Policy.ShouldDismiss(410.2, EBoingScreensaverInput::MouseMove, FVector2D(100, 100)));
    TestFalse(TEXT("Small movement does not dismiss"),
        Policy.ShouldDismiss(410.5, EBoingScreensaverInput::MouseMove, FVector2D(107, 107)));
    TestFalse(TEXT("Jitter does not accumulate"),
        Policy.ShouldDismiss(410.6, EBoingScreensaverInput::MouseMove, FVector2D(93, 93)));
    TestTrue(TEXT("Meaningful absolute movement dismisses"),
        Policy.ShouldDismiss(410.7, EBoingScreensaverInput::MouseMove, FVector2D(116, 100)));
    TestFalse(TEXT("Ordinary keyboard dismissal disabled"), Policy.ShouldDismiss(411, EBoingScreensaverInput::Keyboard));
    TestFalse(TEXT("Mouse-button dismissal disabled"), Policy.ShouldDismiss(411, EBoingScreensaverInput::MouseButton));
    TestTrue(TEXT("Escape is a recovery path even with keyboard dismissal disabled"),
        Policy.ShouldDismiss(411, EBoingScreensaverInput::Escape));
    TestTrue(TEXT("Explicit exit is always available while active"), Policy.ShouldDismiss(410, EBoingScreensaverInput::Explicit));
    Policy.Stop(412);
    TestFalse(TEXT("Dismissal rearms idle timer"), Policy.CanActivate(Preferences, 413, true, false));
    TestFalse(TEXT("Stopped mode no longer intercepts inputs"), Policy.ShouldDismiss(414, EBoingScreensaverInput::Escape));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingScreensaverScheduleTest, "Boing.Screensaver.PlaylistSchedule",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise wall-clock dwell, repeat and failed transactions without requiring a world or filesystem. */
bool FBoingScreensaverScheduleTest::RunTest(const FString&)
{
    FBoingScreensaverPreferences Preferences;
    FBoingPlaylist Playlist = ExamplePlaylist();
    FBoingScreensaverPolicy Policy;
    FBoingPlaylist Invalid = Playlist;
    Invalid.Entries[1].Id = Invalid.Entries[0].Id;
    TestFalse(TEXT("Reject duplicate entry identities before activation"), Policy.Start(Preferences, &Invalid, 100, 7));
    TestFalse(TEXT("Invalid playlist leaves policy inactive"), Policy.IsActive());
    TestTrue(TEXT("Activate repeat playlist"), Policy.Start(Preferences, &Playlist, 100, 7));
    TestEqual(TEXT("Request first entry immediately"), Pending(Policy, 100), FString(TEXT("first")));
    Policy.ReportTransition(101, true);
    TestTrue(TEXT("Dwell begins at transaction completion"), Pending(Policy, 110).IsEmpty());
    TestEqual(TEXT("Honor global interval"), Pending(Policy, 111), FString(TEXT("second")));
    Policy.ReportTransition(300, true);
    TestTrue(TEXT("Long frame does not skip per-entry dwell"), Pending(Policy, 314.99).IsEmpty());
    TestEqual(TEXT("Honor duration override"), Pending(Policy, 315), FString(TEXT("third")));
    Policy.ReportTransition(315, false);
    TestEqual(TEXT("Skip failed transaction without replacing ordinary scene"), Pending(Policy, 315), FString(TEXT("first")));
    Policy.ReportTransition(315, true);
    TestEqual(TEXT("Repeat after last entry"), Pending(Policy, 325), FString(TEXT("second")));
    Policy.ReportTransition(325, true);
    TestEqual(TEXT("Failed slot remains excluded across repeat"), Pending(Policy, 340), FString(TEXT("first")));
    Policy.Stop(340);

    Playlist.bRepeat = false;
    TestTrue(TEXT("Restart with a nonrepeating playlist"), Policy.Start(Preferences, &Playlist, 400, 7));
    Policy.ReportTransition(400, false);
    Policy.ReportTransition(400, false);
    Policy.ReportTransition(400, true);
    TestTrue(TEXT("Hold final scene after all entries attempted"), Policy.IsScheduleFinished() && Policy.IsActive());
    TestTrue(TEXT("No further requests on a completed schedule"), Pending(Policy, 1000).IsEmpty());
    TestEqual(TEXT("Track successful transitions"), Policy.SuccessfulTransitions(), 1);
    TestEqual(TEXT("Track failed transitions"), Policy.FailedTransitions(), 2);
    Policy.Stop(1000);

    Playlist.bRepeat = true;
    Playlist.bShuffle = true;
    FBoingScreensaverPolicy Matched;
    TestTrue(TEXT("Start shuffled repeat"), Policy.Start(Preferences, &Playlist, 1001, 51));
    TestTrue(TEXT("Start identical seed"), Matched.Start(Preferences, &Playlist, 1001, 51));
    TSet<FString> Entries;
    double Now = 1001;
    FString Last;
    for (int32 Index = 0; Index < Playlist.Entries.Num(); ++Index)
    {
        Last = Pending(Policy, Now);
        TestEqual(TEXT("Seeded order reproducible"), Last, Pending(Matched, Now));
        Entries.Add(Last);
        Policy.ReportTransition(Now, true);
        Matched.ReportTransition(Now, true);
        Now += 15;
    }
    TestEqual(TEXT("Shuffle consumes each slot once"), Entries.Num(), Playlist.Entries.Num());
    TestTrue(TEXT("Adjacent shuffled cycles avoid repeating the exact last slot"), Pending(Policy, Now) != Last);
    Policy.Stop(Now);
    TestTrue(TEXT("Start repeat to test total failure"), Policy.Start(Preferences, &Playlist, Now, 20));
    for (int32 Index = 0; Index < Playlist.Entries.Num(); ++Index)
    {
        Policy.ReportTransition(Now, false);
    }
    TestTrue(TEXT("All-broken repeat stops after one attempt per slot"), Policy.IsScheduleFinished());
    TestEqual(TEXT("Failed count remains bounded"), Policy.FailedTransitions(), Playlist.Entries.Num());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingScreensaverAudioTest, "Boing.Screensaver.TemporaryAudioPolicy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Check all gain policies and preserve original choices by construction. */
bool FBoingScreensaverAudioTest::RunTest(const FString&)
{
    FBoingScreensaverPreferences Preferences;
    Boing::AudioOptions Options;
    Options.Master = 0.5;
    Options.Bounce = 0.75;
    Options.Front = true;
    const auto Muted = FBoingScreensaverPolicy::ApplyAudioPolicy(Options, Preferences);
    TestTrue(TEXT("Default policy mutes collision output"), Muted.Muted);
    TestFalse(TEXT("Original options never mutate"), Options.Muted);
    Preferences.Audio = EBoingScreensaverAudio::Reduced;
    const auto Reduced = FBoingScreensaverPolicy::ApplyAudioPolicy(Options, Preferences);
    TestEqual(TEXT("Reduced master gain multiplier"), Reduced.Master, 0.125);
    TestEqual(TEXT("Impact gain multiplier unchanged"), Reduced.Bounce, Options.Bounce);
    TestTrue(TEXT("Front-boundary policy unchanged"), Reduced.Front);
    Preferences.Audio = EBoingScreensaverAudio::Original;
    TestTrue(TEXT("Original policy preserves the full chosen profile"),
        FBoingScreensaverPolicy::ApplyAudioPolicy(Options, Preferences) == Options);
    return true;
}
#endif
