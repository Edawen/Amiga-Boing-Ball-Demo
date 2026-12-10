// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Declares the pawn-free gameplay policy for the Boing demonstration.
#pragma once

#include "GameFramework/GameModeBase.h"
#include "BoingGameMode.generated.h"

/**
 * Runs Boing as a fixed-camera demonstration.
 *
 * The framework creates the standard player controller to host the local view.
 * The authored camera auto-activates for Player 0. Ball motion belongs to the
 * world subsystem and requires neither player input nor pawn possession.
 */
UCLASS()
class DEMO_AMIGA_BOING_API ABoingGameMode final : public AGameModeBase
{
    GENERATED_BODY()

public:
    /** Configure both the player and spectator paths to leave the controller pawn-free. */
    ABoingGameMode();
};
