// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TankType.generated.h"

/**
 * Which job a tank does in the facility.
 *
 * UENUM(BlueprintType) makes this a dropdown in the editor and a usable type in Blueprint
 * graphs. `enum class` (not plain `enum`) means you must write ETankType::Main, so the
 * names can't clash with anything else. `: uint8` keeps it one byte — Unreal requires
 * that for Blueprint-visible enums.
 *
 * The transfer rules (Main -> Mate, Main -> Sell, Mate -> Main once hatched) will key off
 * this in a later slice. Never reorder these entries: saved levels store the number,
 * not the name, so reordering silently turns a Sell tank into a Mate tank.
 */
UENUM(BlueprintType)
enum class ETankType : uint8
{
	Main UMETA(ToolTip = "The big tank in the main view. Fish start here."),
	Mate UMETA(ToolTip = "Breeding tank. Hatched fish can be pulled back to Main."),
	Sell UMETA(ToolTip = "Fish placed here are for sale and cannot be moved back."),
};
