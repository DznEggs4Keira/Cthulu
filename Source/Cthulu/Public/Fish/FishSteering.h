// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/**
 * The maths of where fish can be and how they move. Plain functions, no actors, no world.
 *
 * Why plain functions instead of methods on AFish? Because these can be tested in
 * milliseconds without starting a game: feed in numbers, check the numbers that come out.
 * The actors just call into here. Slice 2 adds the steering (swim toward a target) maths.
 *
 * Everything here works in the tank's LOCAL space: a box centred on (0,0,0) with
 * half-size Extent. The aquarium converts to and from world space.
 *
 * CTHULU_API exports each function from the module so the test code can call it.
 */
namespace FishSteering
{
	/** Extent pulled in by Margin on every axis, never below zero. Keeps fish off the glass. */
	CTHULU_API FVector ShrinkExtent(const FVector& Extent, float Margin);

	/**
	 * A random point inside the box (half-size Extent, shrunk by Margin).
	 *
	 * Takes an FRandomStream rather than calling FMath::Rand: a stream started from the
	 * same seed always produces the same numbers, so tests get repeatable "random" points.
	 */
	CTHULU_API FVector RandomPointInBox(const FVector& Extent, float Margin, FRandomStream& Stream);
}
