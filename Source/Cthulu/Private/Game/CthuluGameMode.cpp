// Copyright Cthulu. All Rights Reserved.

#include "Game/CthuluGameMode.h"

ACthuluGameMode::ACthuluGameMode()
{
	// With no pawn class the engine skips spawning a body for the player. The view
	// comes from a camera actor in the level with "Auto Activate for Player" = Player 0.
	DefaultPawnClass = nullptr;
}
