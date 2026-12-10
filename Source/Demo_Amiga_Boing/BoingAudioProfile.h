// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Typed factory profiles and strict JSON conversion for editor and preset workflows.
#pragma once

#include "BoingAudioPolicy.h"
#include "CoreMinimal.h"

class FJsonObject;

namespace Boing::AudioProfiles
{
/** Return the immutable acoustics associated with one factory sound bank. */
AudioProfile Factory(AudioBank Bank);
/** Return the stable lowercase serialization token of a supported bank. */
const TCHAR* BankName(AudioBank Bank);
/** Return the user-facing label of an analytical impact channel. */
const TCHAR* ImpactName(AudioImpact Type);
/** Serialize only portable data. Cooked asset paths are internal. */
TSharedRef<FJsonObject> Encode(const AudioProfile& Profile);
/** Decode a strict, complete profile without mutating Out on failure. */
bool Decode(const FJsonObject& Value, AudioProfile& Out);
}
