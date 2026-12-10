// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Check the production quality mapping and its authored restoration policy.
#include "BoingRendering.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoingQualityTests, "Boing.Rendering.QualityProfiles",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Verify the profiles that are applied to post-processing and the exact authored restore path. */
bool FBoingQualityTests::RunTest(const FString&)
{
    const auto Low = FBoingRenderProfile::For(EBoingQuality::Low);
    const auto Medium = FBoingRenderProfile::For(EBoingQuality::Medium);
    const auto High = FBoingRenderProfile::For(EBoingQuality::High);
    const auto Ultra = FBoingRenderProfile::For(EBoingQuality::Ultra);
    TestTrue(TEXT("Low explicitly uses screen-space reflections"), Low.bScreenSpace);
    TestFalse(TEXT("Medium retains Lumen reflections"), Medium.bScreenSpace);
    TestTrue(TEXT("High increases Lumen detail and roughness coverage"), High.SceneDetail > Medium.SceneDetail
        && High.TraceRoughness > Medium.TraceRoughness);
    TestFalse(TEXT("High still applies explicit values"), High.bUseAuthored);
    TestTrue(TEXT("Ultra restores authored post-processing"), Ultra.bUseAuthored);
    return true;
}
#endif
