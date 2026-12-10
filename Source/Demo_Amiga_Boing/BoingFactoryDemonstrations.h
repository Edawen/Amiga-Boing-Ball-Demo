// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Additional protected compositions and their reusable preset records.
#pragma once

#include "CoreMinimal.h"

struct FBoingPresetRecord;

namespace Boing::Demonstrations
{
/** Append these stable IDs after the established factories for this category. */
TArray<FString> FactoryIds(const FString& Category);

/** Read one additional protected record by its exact ID. */
bool Factory(const FString& Id, FBoingPresetRecord& Out);
}
