// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Keep historical automation fixtures in the exact pre-Display JSON shape.
#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "Dom/JsonObject.h"

namespace Boing::TestFixtures
{
/** Convert a new preference row to the six-binding version stored by earlier libraries. */
inline void RemoveScreenshotBinding(FJsonObject& Settings)
{
    Settings.SetNumberField(TEXT("version"), 2);
    auto Keys = Settings.GetArrayField(TEXT("keys"));
    if (Keys.Num() == 7) Keys.Pop();
    Settings.SetArrayField(TEXT("keys"), Keys);
}

/** Remove the version-7 additions before applying milestone-specific fixture changes. */
inline void RemoveDisplay(FJsonObject& Value)
{
    Value.RemoveField(TEXT("display"));
    RemoveScreenshotBinding(*Value.GetObjectField(TEXT("settings")));
}
}
#endif
