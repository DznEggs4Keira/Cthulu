// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/**
 * The maths of where fish can be and how they move. Plain functions, no actors, no world.
 *
 * Why plain functions instead of methods on AFish? Because these can be tested in
 * milliseconds without starting a game: feed in numbers, check the numbers that come out.
 * The actors just call into here — UFishMovementComponent is the main caller.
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

	/** How a fish is allowed to move. Plain struct (not a USTRUCT): only C++ uses it. */
	struct FSteeringParams
	{
		/** Top speed, in cm per second. */
		float MaxSpeed = 30.0f;

		/**
		 * How fast velocity may change, in cm per second per second. This one number
		 * controls both how quickly a fish gets going and how wide its turns are:
		 * low = lazy, floaty fish; high = darting fish.
		 */
		float Acceleration = 60.0f;
	};

	/** Where a fish is and how it's moving, in tank-local space. */
	struct FSteeringState
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
	};

	/**
	 * Moves a fish one frame toward Target, "arrive" style: speed up toward MaxSpeed,
	 * then brake so it comes to rest exactly on the target. Never exceeds MaxSpeed,
	 * never changes velocity by more than Acceleration * DeltaTime in one frame, never
	 * overshoots. Once the fish has arrived, the result is exactly Target with zero velocity.
	 */
	CTHULU_API FSteeringState Step(const FSteeringState& Current, const FVector& Target, const FSteeringParams& Params, float DeltaTime);

	/** True if the fish is sitting on the target and stopped — i.e. Step has finished. */
	CTHULU_API bool HasArrived(const FSteeringState& State, const FVector& Target);

	/**
	 * Pushes a fish back inside the box (half-size Extent, shrunk by Margin) and cancels
	 * any velocity pointing out through a wall it touched. Targets are always inside the
	 * box, but a fish swinging wide around a turn could otherwise clip the glass.
	 */
	CTHULU_API FSteeringState KeepInBox(const FSteeringState& State, const FVector& Extent, float Margin);

	/**
	 * How fast a fish is moving to the RIGHT as seen through the camera (negative = moving
	 * left). CardRight is the direction of the card's right-hand edge, in the same space as
	 * Velocity.
	 *
	 * Why ask the card instead of assuming a tank axis? The designer already lines the card
	 * up in BP_Fish so it looks right through the camera — so the card's own X axis IS
	 * "screen right", however the tank happens to be rotated in the level. The dot product
	 * measures how much of the velocity points along that direction.
	 */
	CTHULU_API float RightwardSpeed(const FVector& Velocity, const FVector& CardRight);

	/**
	 * Which way the card should face, given its sideways speed (from RightwardSpeed).
	 *
	 * Uses a dead zone (the general idea is called "hysteresis"): the fish only changes
	 * facing once it moves sideways faster than Threshold. Without it, a fish swimming
	 * straight up would wobble between +0.01 and -0.01 sideways speed and flip every frame.
	 *
	 * Returns true for "facing right", false for "facing left".
	 */
	CTHULU_API bool UpdateFacing(bool bCurrentlyFacingRight, float RightSpeed, float Threshold);

	/**
	 * The yaw (degrees, around the vertical axis) the card needs so the fish points the
	 * way it's facing: 0 shows the texture as drawn, 180 shows its back — which, on a
	 * Two Sided material, is the same picture mirrored.
	 */
	CTHULU_API float CardYaw(bool bFacingRight, bool bTextureFacesRight);
}
