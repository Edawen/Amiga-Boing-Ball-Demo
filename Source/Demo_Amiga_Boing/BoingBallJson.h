// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Strict JSON codec shared by working values and preset records.
#pragma once

#include "BoingBallDefinition.h"

class FJsonObject;

namespace Boing::BallJson
{
/** Encode the complete structural value and its optional working material identity. */
TSharedRef<FJsonObject> Encode(const FBoingBallDefinition& Data);
/** Encode all colors and shader parameters in linear space. */
TSharedRef<FJsonObject> Encode(const FBoingBallMaterial& Data);
/** Decode a structural value and reject invalid positions for the alpha.2 room. */
bool Decode(const FJsonObject& Node, FBoingBallDefinition& Data);
/** Decode and validate a material before it reaches the preset library or renderer. */
bool Decode(const FJsonObject& Node, FBoingBallMaterial& Data);
}
