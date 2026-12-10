// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Editor regressions for the real portable sound-bank codec and validation rules.
#include "BoingAudioProfile.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingAudioProfilesTest, "Boing.Audio.ProfileData",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise all protected settings and strict decoding of a custom profile. */
bool FBoingAudioProfilesTest::RunTest(const FString&)
{
    using namespace Boing;
    for (int32 Index = 0; Index < static_cast<int32>(AudioBank::Count); ++Index)
    {
        const auto Bank = static_cast<AudioBank>(Index);
        const auto Factory = AudioProfiles::Factory(Bank);
        AudioProfile RoundTrip;
        TestTrue(AudioProfiles::BankName(Bank), Factory.IsValid()
            && AudioProfiles::Decode(*AudioProfiles::Encode(Factory), RoundTrip) && RoundTrip == Factory);
    }

    auto Custom = AudioProfiles::Factory(AudioBank::Bells);
    Custom.Sounds[0] = AudioBank::Soft;
    Custom.Sounds[4] = AudioBank::Silent;
    Custom.Voices = 2;
    Custom.InnerRadius = 500;
    auto Json = AudioProfiles::Encode(Custom);
    AudioProfile Before;
    TestTrue(TEXT("Independent impact customization survives transfer"), AudioProfiles::Decode(*Json, Before)
        && Before == Custom);

    Json->SetNumberField(TEXT("voices"), 2.5);
    TestFalse(TEXT("Fractional voices are rejected"), AudioProfiles::Decode(*Json, Before));
    TestTrue(TEXT("Rejected values preserve the caller's profile"), Before == Custom);
    Json->SetNumberField(TEXT("voices"), 2);
    Json->SetStringField(TEXT("full_speed"), TEXT("1600"));
    TestFalse(TEXT("String coercion is rejected"), AudioProfiles::Decode(*Json, Before));
    Json = AudioProfiles::Encode(Custom);
    Json->SetNumberField(TEXT("pitch"), 1.99);
    TestFalse(TEXT("Reject pitch ranges exceeding the supported endpoint"), AudioProfiles::Decode(*Json, Before));
    return true;
}
#endif
