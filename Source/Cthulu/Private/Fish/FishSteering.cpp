// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishSteering.h"

FVector FishSteering::ShrinkExtent(const FVector& Extent, float Margin)
{
	// ComponentMax clamps each axis separately, so a thin tank whose depth is smaller
	// than the margin collapses to a flat plane on that axis instead of going negative.
	return (Extent - FVector(Margin)).ComponentMax(FVector::ZeroVector);
}

FVector FishSteering::RandomPointInBox(const FVector& Extent, float Margin, FRandomStream& Stream)
{
	const FVector Inner = ShrinkExtent(Extent, Margin);

	return FVector(
		Stream.FRandRange(-Inner.X, Inner.X),
		Stream.FRandRange(-Inner.Y, Inner.Y),
		Stream.FRandRange(-Inner.Z, Inner.Z));
}

namespace
{
	// Closer than this (in cm) counts as "on the target". Half a millimetre: invisible,
	// but it stops floating-point noise from leaving a fish forever 0.0001 cm short.
	constexpr float ArriveTolerance = 0.05f;
}

FishSteering::FSteeringState FishSteering::Step(const FSteeringState& Current, const FVector& Target, const FSteeringParams& Params, float DeltaTime)
{
	if (DeltaTime <= 0.0f || Params.MaxSpeed <= 0.0f || Params.Acceleration <= 0.0f)
	{
		return Current;
	}

	const FVector ToTarget = Target - Current.Position;
	const float Distance = ToTarget.Size();
	if (Distance <= ArriveTolerance)
	{
		return { Target, FVector::ZeroVector };
	}

	// How fast do we WANT to be going? Normally MaxSpeed. But near the target, slower:
	// sqrt(2 * a * d) is the highest speed from which you can still brake to a stop
	// within distance d at deceleration a — the same physics as a car's stopping
	// distance. So the fish naturally eases in, and the braking point adapts to its
	// speed and acceleration without a separate "slow-down radius" to tune.
	const float BrakingSpeed = FMath::Sqrt(2.0f * Params.Acceleration * Distance);
	const float DesiredSpeed = FMath::Min(Params.MaxSpeed, BrakingSpeed);
	const FVector DesiredVelocity = ToTarget / Distance * DesiredSpeed;

	// Steer: move our velocity toward the desired one, but only by as much as the
	// acceleration allows this frame. This single limit is what makes turns curve
	// instead of snapping — the fish can't change direction instantly.
	const FVector Change = (DesiredVelocity - Current.Velocity).GetClampedToMaxSize(Params.Acceleration * DeltaTime);
	const FVector NewVelocity = (Current.Velocity + Change).GetClampedToMaxSize(Params.MaxSpeed);

	// Overshoot guard. If this frame's movement would carry the fish onto or past the
	// target (big frame hitch, or the very last frame of braking), land exactly on it
	// instead. The dot product measures how far the move goes TOWARD the target.
	const FVector Move = NewVelocity * DeltaTime;
	if (FVector::DotProduct(Move, ToTarget / Distance) >= Distance)
	{
		return { Target, FVector::ZeroVector };
	}

	return { Current.Position + Move, NewVelocity };
}

bool FishSteering::HasArrived(const FSteeringState& State, const FVector& Target)
{
	return State.Velocity.IsNearlyZero() && FVector::Dist(State.Position, Target) <= ArriveTolerance;
}

FishSteering::FSteeringState FishSteering::KeepInBox(const FSteeringState& State, const FVector& Extent, float Margin)
{
	const FVector Inner = ShrinkExtent(Extent, Margin);
	FSteeringState Result = State;

	// One axis at a time: a fish touching the top glass should still slide sideways
	// freely, so only the velocity component pointing INTO that wall is cancelled.
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		if (Result.Position[Axis] > Inner[Axis])
		{
			Result.Position[Axis] = Inner[Axis];
			Result.Velocity[Axis] = FMath::Min(Result.Velocity[Axis], 0.0f);
		}
		else if (Result.Position[Axis] < -Inner[Axis])
		{
			Result.Position[Axis] = -Inner[Axis];
			Result.Velocity[Axis] = FMath::Max(Result.Velocity[Axis], 0.0f);
		}
	}

	return Result;
}

bool FishSteering::UpdateFacing(bool bCurrentlyFacingRight, float RightSpeed, float Threshold)
{
	if (RightSpeed > Threshold)
	{
		return true;
	}
	if (RightSpeed < -Threshold)
	{
		return false;
	}
	return bCurrentlyFacingRight; // Inside the dead zone: keep whatever we had.
}

float FishSteering::RightwardSpeed(const FVector& Velocity, const FVector& CardRight)
{
	// GetSafeNormal: only the direction matters, and a zero vector stays zero instead of
	// dividing by zero.
	return FVector::DotProduct(Velocity, CardRight.GetSafeNormal());
}

float FishSteering::CardYaw(bool bFacingRight, bool bTextureFacesRight)
{
	// Facing the way the fish is drawn: show it as drawn. Otherwise: half a turn.
	return (bFacingRight == bTextureFacesRight) ? 0.0f : 180.0f;
}
