// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Applies the Boing map's pawn-free player startup policy.
#include "BoingGameMode.h"

ABoingGameMode::ABoingGameMode()
{
    DefaultPawnClass = nullptr;
    SpectatorClass = nullptr;

    // Keep the controller in its viewing state so GameModeBase does not
    // attempt to restart it as a player that would need a possessed pawn.
    bStartPlayersAsSpectators = true;
}
