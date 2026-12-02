// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CthuluGameMode.generated.h"

/**
 * The rules of a play session in the facility level: which classes the engine creates
 * for the player when the level starts.
 *
 * Today it does one thing: no player body ("pawn") is spawned. The player is a pair of
 * eyes looking through fixed cameras at the tanks, not a character walking around.
 * Slice 3 adds our own PlayerController class here.
 *
 * Blueprint child: BP_GM_Facility, set as the GameMode Override in MMain's World Settings.
 * The main menu level keeps its own game mode.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class CTHULU_API ACthuluGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACthuluGameMode();
};
