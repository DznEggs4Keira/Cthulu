// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * The rules of tanks, as plain testable functions. AAquarium asks these instead of doing
 * the sums itself, so the rule lives in exactly one place.
 *
 * The cross-tank transfer rules (Main -> Mate, etc.) will be added here in a later slice.
 */
namespace AquariumRules
{
	/**
	 * How many of Requested new fish actually fit, given Capacity and CurrentCount.
	 * Never negative, never more than Requested.
	 * Example: capacity 10, holding 8, want 5  ->  2.
	 */
	CTHULU_API int32 NumFishThatFit(int32 CurrentCount, int32 Capacity, int32 Requested);
}
