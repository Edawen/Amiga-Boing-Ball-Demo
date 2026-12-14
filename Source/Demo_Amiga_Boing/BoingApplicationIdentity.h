// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Compiled identity shared by the UI, native window title and runtime exports.
#pragma once

#include "CoreMinimal.h"

namespace BoingApplicationIdentity
{
    inline constexpr TCHAR Product[] = TEXT("Amiga Boing");
    inline constexpr TCHAR Version[] = TEXT("1.1.0");
    inline constexpr TCHAR Organization[] = TEXT("Edward Teach Computing");
    inline constexpr TCHAR Copyright[] = TEXT("Copyright \u00a9 2026 Edward Teach Computing. All rights reserved.");

    /** Build the three lines shared by the About display and its regression test. */
    inline FText About()
    {
        return FText::FromString(FString::Printf(TEXT("%s %s\n%s\n%s"), Product, Version, Organization, Copyright));
    }
}
